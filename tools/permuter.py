"""Source permuter for NONMATCHING functions: random source mutations plus hill-climbing against the LTCG
harness. No model calls; runs unattended.

usage:
  python tools/permuter.py <tu> <va> [--time 600] [--iters N] [--jobs N] [--seed S] [--apply]
  python tools/permuter.py --all-nonmatching [--max-size 0x200] [--time-per 300] [--jobs N] [--apply]
  python tools/permuter.py --list-mutations

  <tu>  src/world/trafficsystem.cpp, world/trafficsystem or just trafficmodels (if unique)
  <va>  the function's `// FUNCTION:` address

In the spirit of decomp-permuter (github.com/simonlindholm/decomp-permuter). The generic core (C/C++ statement
tree, mutators, search) is tools/permuter_core/; this file is the Burnout 3 adapter: each candidate is compiled
and linked the way tools/progress.py does it (the TU plus harness/<tu>.drv.cpp and harness/<tu>.*.cpp, /GL and
/LTCG) and scored with harness.score() (weighted instruction edit distance, 0 = MATCH).

Each worker (a separate process, so the Python work of the variants runs in parallel) compiles its own copy of the TU in build/permuter/<tu>__<va>/w<N>/, with the TU's directory on
the include path so its quoted #includes still resolve. The driver and stand-in objects and the CRT stub
library are built once per run and shared. src/ is never written, except by --apply on an exact MATCH: the
function body is replaced (comments inside that body are lost), NONMATCHING is dropped from the annotation,
and the TU is re-checked with the full harness; if any function that matched before no longer does (or the
target doesn't), the file is restored.

Outputs in build/permuter/<tu>__<va>/: best.cpp (the full TU with the best variant), match.cpp (on a match),
best.diff.txt (harness side-by-side for the best), history.csv, log.txt, result.json. Batch mode also writes
build/permuter/summary.csv. A match is per-function harness evidence only.
"""
import argparse
import csv
import glob
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
import harness  # noqa: E402
from permuter_core import MUTATORS, Adapter, BuildFailed, Options, Search  # noqa: E402
from permuter_core import semantics  # noqa: E402
from permuter_core.source import Func  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
UNINIT_FLAG = " /w14701"
OUT = os.path.join(ROOT, "build", "permuter")


class capture_tool_output:
    """Collect the stdout+stderr of every successful harness.xdk.run (cl / link) inside the block into `logs`:
    harness.compile_obj and link_dll keep a tool's output only on failure, and the semantic guard reads the
    uninitialised-local warnings. (Each permuter worker is a single-threaded process, so swapping the module
    attribute for the block is safe.)"""

    def __init__(self, logs):
        self.logs = logs

    def __enter__(self):
        self.real = harness.xdk.run
        logs, real = self.logs, self.real

        def run(*a, **kw):
            r = real(*a, **kw)
            logs.append((getattr(r, "stdout", "") or "") + (getattr(r, "stderr", "") or ""))
            return r
        harness.xdk.run = run
        return self

    def __exit__(self, *exc):
        harness.xdk.run = self.real
        return False


def resolve_tu(arg):
    a = arg.replace("\\", "/")
    a = a[len("src/"):] if a.startswith("src/") else a
    a = a[:-4] if a.endswith(".cpp") else a
    if os.path.exists(os.path.join(ROOT, "src", a + ".cpp")):
        return a
    hits = glob.glob(os.path.join(ROOT, "src", "**", os.path.basename(a) + ".cpp"), recursive=True)
    if len(hits) == 1:
        return os.path.relpath(hits[0], os.path.join(ROOT, "src"))[:-4].replace("\\", "/")
    raise SystemExit(f"cannot resolve TU {arg!r}: {len(hits)} candidates")


def annotation(text, va):
    m = re.search(r"//\s*FUNCTION:\s*0x0*%x\b[^\n]*" % va, text, re.I)
    if not m:
        raise SystemExit(f"no // FUNCTION: {va:#x} annotation")
    return m


class B3Adapter(Adapter):
    """Burnout 3 harness: MSVC 7.1 /GL + /LTCG DLL with the TU's driver and stand-ins, scored against the XBE."""

    fixed_statements = (r"CONV_",)          # include/core/conv.h pins: no code, keep in place

    def __init__(self, tu, va):
        self.tu, self.va = tu, va
        self.name = f"{tu} {va:#x}"
        self.src = os.path.normpath(os.path.join(ROOT, "src", tu + ".cpp"))
        base = os.path.normpath(os.path.join(ROOT, "harness", tu))
        drv = base + ".drv.cpp"
        extras = sorted(glob.glob(base + ".*.cpp"))
        self.others = ([drv] if os.path.exists(drv) else []) + [e for e in extras if e != drv]
        self.symbol = next((n for v, n in harness.find_targets([self.src]) if int(v, 16) == va), None)
        if self.symbol is None:
            raise SystemExit(f"{va:#x}: not a FUNCTION target of {self.src}")
        self.include_dir = os.path.dirname(self.src)

    def source(self):
        return open(self.src, encoding="utf-8", newline="").read()

    def anchor(self, text):
        end = annotation(text, self.va).end()
        brace = text.find("{", end)
        if re.search(r"//\s*FUNCTION:", text[end:brace if brace >= 0 else len(text)]):
            # e.g. `HEADER_INLINE(...)`: the body lives in a header, and the next body in the TU belongs to
            # another function
            raise SystemExit(f"{self.va:#x}: no body follows its annotation (defined in a header or by a macro)")
        return end

    def type_sources(self):
        return glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True) + [self.src]

    def setup(self, outdir):
        common = os.path.join(outdir, "common")
        os.makedirs(common, exist_ok=True)
        try:
            self.support = harness.build_support(common)
            # *.nogl.cpp stand-ins without /GL, as harness.py builds them (perm2: built with /GL, cameratuning's
            # 0x160080 scored 54 here against 4 in progress.py, and a variant "improved" it to 4 by luck)
            self.other_objs = [harness.compile_obj(f, FLAGS.replace("/GL", "") if ".nogl." in os.path.basename(f)
                                                   else FLAGS, os.path.join(common, f"case{i + 1}.obj"))
                               for i, f in enumerate(self.others)]
        except harness.BuildError as e:
            raise SystemExit(f"driver/stand-ins fail to build:\n{e}")
        # `// HARNESS-LINK:` lines (e.g. the /d2:-inlT<n> inline budget, esc9) apply to every variant's link
        self.link_extra = harness.link_flags([self.src] + list(self.others))
        self.attach()

    def attach(self):
        """The original function's instructions (capstone objects, so not pickled to the worker processes: each
        one rebuilds them here; the shared objects and CRT stub library were built once by setup())."""
        orig = Xbe(harness.repo_paths.orig("default.xbe"))     # (a worktree reads the main checkout's orig/)
        starts = harness.original_function_starts()
        va = self.va
        o_end = next((f for f in starts if f > va), None)
        self.orig_ins = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
        self.orig_img = (orig.base, orig.base + orig.hdr["size_image"])

    def __getstate__(self):
        st = dict(self.__dict__)
        st.pop("orig_ins", None)
        return st

    def evaluate(self, text, workdir, show=False):
        os.makedirs(workdir, exist_ok=True)
        src = os.path.join(workdir, os.path.basename(self.src))
        for attempt in range(20):     # a virus scanner or a lingering cl.exe can hold the file for a moment
            try:
                with open(src, "w", encoding="utf-8", newline="") as f:
                    f.write(text)
                break
            except PermissionError:
                time.sleep(0.1 * (attempt + 1))
        else:
            raise BuildFailed(f"cannot write {src}")
        t0 = time.perf_counter()
        logs = []
        try:
            with capture_tool_output(logs):
                # /w14701: C4701 (may be used uninitialised) at level 1, for the semantic guard; warnings don't
                # change code generation (with /GL both C4700 and C4701 come from the link step)
                # ea3e: a non-/GL library TU (tools/srcsets.py, src/eaonline/) compiles without /GL, as in harness.py
                # (the copy in workdir has lost the path srcsets keys on: decide from self.src)
                tu_flags = FLAGS.replace("/GL", "") if harness.srcsets.is_nogl_src(self.src) else FLAGS
                obj = harness.compile_obj(src, tu_flags + UNINIT_FLAG, os.path.join(workdir, "case.obj"),
                                          extra_includes=[self.include_dir])
                t1 = time.perf_counter()
                # link order as tools/progress.py: the TU first, then the driver, then the other stand-ins
                dll, mapf = harness.link_dll([obj] + self.other_objs, self.support, FLAGS, workdir,
                                           getattr(self, "link_extra", ()))
        except harness.BuildError as e:
            raise BuildFailed(str(e))
        t2 = time.perf_counter()
        base, tva, code = harness.pe_text(dll)
        syms = harness.map_symbols(mapf)
        cand = [s for s in syms if self.symbol in s]
        if len(cand) > 1:   # a name that is a prefix of another (_LobbyApiOnce / _LobbyApiOnceHandler): take the exact one
            exact = [s for s in cand if s in (self.symbol, "_" + self.symbol.lstrip("_"))]
            cand = exact or cand
        if len(cand) != 1:
            raise BuildFailed(f"symbol {self.symbol}: {len(cand)} candidates")
        sva = syms[cand[0]]
        starts = sorted(set(syms.values()))
        n = harness.func_insns(code[sva - tva:], sva, next((v for v in starts if v > sva), None))
        new_img = (base, base + 0x1000000)
        sc = harness.score(self.orig_ins, n, self.orig_img, new_img)
        sig = None
        try:
            f = Func(text, self.anchor(text))
            lines = (text.count("\n", 0, f.body_start) + 1, text.count("\n", 0, f.body_end) + 1)
            warn = semantics.uninit_warnings("\n".join(logs), os.path.basename(src), *lines)
            sig = semantics.signature(n, semantics.resolver(syms), *new_img, warnings=warn)
        except Exception:  # noqa: BLE001 - the guard must never cost a variant its score
            sig = None
        t3 = time.perf_counter()
        diff = None
        if show:
            import contextlib
            import io
            buf = io.StringIO()
            with contextlib.redirect_stdout(buf):
                ok = harness.compare(self.orig_ins, n, self.orig_img, new_img, True)
            diff = buf.getvalue() + f"{'MATCH' if ok else 'differs'}  score {sc}\n"
        return sc, {"compile": t1 - t0, "link": t2 - t1, "score": t3 - t2}, diff, sig

    def dp_header(self):
        """perm2: the project headers the TU includes (recursively), then the TU without function bodies."""
        import permuter_dp
        return permuter_dp.tu_header(self.src, [os.path.join(ROOT, "include"), os.path.join(ROOT, "src"), ROOT])

    def semantic_check(self, orig, text):
        """esc587: '' when the function built from `text` (a match's full TU) has the same call order and data
        references as the one built from `orig` (the current src TU), else the reject/flag reason. Both are built
        in build/permuter/_applycheck/ (setup() first if this adapter hasn't run a search)."""
        wd = os.path.join(OUT, "_applycheck", f"{self.tu.replace('/', '__')}__{self.va:#x}")
        from permuter_core.search import mask_count
        from permuter_core.source import parse_body
        try:
            if mask_count(parse_body(Func(text, self.anchor(text)).body)) > \
                    mask_count(parse_body(Func(orig, self.anchor(orig)).body)):
                return "reject mask: a new & 0xFF.. mask"
        except Exception:  # noqa: BLE001 - an unparsable body: the binary check below still runs
            pass
        try:
            if not hasattr(self, "support"):
                self.setup(os.path.join(wd, "s"))
            if not hasattr(self, "orig_ins"):
                self.attach()
            base = self.evaluate(orig, os.path.join(wd, "orig"))[3]
            mine = self.evaluate(text, os.path.join(wd, "match"))[3]
        except (BuildFailed, SystemExit) as e:
            return f"cannot build for the check: {str(e)[:200]}"
        if base is None or mine is None:
            return "no signature (disassembly failed)"
        v = semantics.compare(base, mine)
        return f"{v[0]} {v[1]}: {v[2]}" if v else ""

    def apply(self, text, say):
        """Write the matching body to src/<tu>.cpp (annotation without NONMATCHING), re-check the TU with the
        harness, and restore the file if anything that matched before (or the target) doesn't match."""
        import progress
        orig = self.source()
        # the match's body inside the current TU (a stored match.cpp's other functions may be stale)
        why = self.semantic_check(orig, Func(orig, self.anchor(orig)).with_body(Func(text, self.anchor(text)).body))
        if why:
            say(f"--apply: refused, the match differs from src/{self.tu}.cpp in what the score masks ({why}); "
                "review it by hand")
            return False
        before = progress.run_one(self.src)[1]
        body = Func(text, self.anchor(text)).body
        if "\r\n" in orig:  # keep a CRLF file CRLF (match.cpp bodies are LF; m23 found mixed endings)
            body = body.replace("\r\n", "\n").replace("\n", "\r\n")
        m = annotation(orig, self.va)
        f = Func(orig, m.end())
        new = f.with_body(body)
        ann = re.sub(r"\s*\(NONMATCHING[^)]*\)?.*$", "", m.group())
        new = new[:m.start()] + ann + new[m.end():]
        with open(self.src, "w", encoding="utf-8", newline="") as fh:
            fh.write(new)
        _, after, err = progress.run_one(self.src)[:3]
        lost = sorted(v for v, r in before.items() if r == "MATCH" and after.get(v) != "MATCH")
        if err or lost or after.get(self.va) != "MATCH":
            with open(self.src, "w", encoding="utf-8", newline="") as fh:
                fh.write(orig)
            why = (f"regressed {', '.join(f'{v:#x}' for v in lost)}" if lost else "build error" if err
                   else "target not MATCH in the full TU run")
            say(f"--apply: restored src/{self.tu}.cpp ({why})")
            return False
        n_b = sum(r == "MATCH" for r in before.values())
        n_a = sum(r == "MATCH" for r in after.values())
        say(f"--apply: wrote src/{self.tu}.cpp; TU {n_b}/{len(before)} -> {n_a}/{len(after)} matched, no regressions")
        return True


def outdir_for(tu, va, out=None):
    return os.path.join(out or OUT, f"{tu.replace('/', '__')}__{va:#x}")


def nonmatching_targets(max_size):
    """(size, va, tu) of every live `// FUNCTION: ... NONMATCHING` annotation in src/, smallest first."""
    sizes = {}
    fcsv = repo_paths.build_map("functions.csv")
    if os.path.exists(fcsv):
        sizes = {int(r["va"], 16): int(r["size"]) for r in csv.DictReader(open(fcsv))}
    out = []
    for p in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        text = open(p, encoding="utf-8", errors="replace").read()
        live = re.sub(r"^#if 0\b.*?^#endif", "", text, flags=re.S | re.M)
        for m in re.finditer(r"//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)[^\n]*NONMATCHING", live):
            va = int(m.group(1), 16)
            sz = sizes.get(va, 1 << 30)
            if sz <= max_size:
                out.append((sz, va, os.path.relpath(p, os.path.join(ROOT, "src"))[:-4].replace("\\", "/")))
    return sorted(out)


def known_scores(scores_file, out):
    """{va: latest known harness score}: scores_file (build/reports/scores.tsv, `score va size tu`, from
    build/scoreall.py), overridden by best scores this permuter recorded in <out>/summary.csv and turns.csv."""
    sc = {}
    if scores_file and os.path.exists(scores_file):
        for line in open(scores_file, encoding="utf-8"):
            p = line.split("\t")
            if len(p) >= 2 and p[0].strip().isdigit():
                sc[int(p[1], 16)] = int(p[0])
    for name in ("summary.csv", "turns.csv"):
        path = os.path.join(out, name)
        if os.path.exists(path):
            for r in csv.DictReader(open(path, newline="")):
                if (r.get("best_score") or "").strip().isdigit() and not r.get("error"):
                    sc[int(r["va"], 16)] = min(sc.get(int(r["va"], 16), 1 << 30), int(r["best_score"]))
    return sc


def insn_counts(vas):
    """{va: instruction count of the original function} (capstone over the XBE, function starts as the harness)."""
    orig = Xbe(harness.repo_paths.orig("default.xbe"))
    starts = harness.original_function_starts()
    out = {}
    for va in vas:
        end = next((f for f in starts if f > va), None)
        try:
            out[va] = len(harness.func_insns(harness.orig_code(orig, va, end), va, end))
        except Exception:  # noqa: BLE001 - an address the harness can't cut: leave it out
            pass
    return out


# What one differing instruction costs in harness.score() units, roughly: operand 1, address mapping 2, mnemonic 3,
# insert/delete 4. decompdecomp's rule `best_score <= 6% of n_insns x 100` is in its asm-differ-style units (~100 per
# differing instruction), i.e. "about 6% of the instructions differ"; in ours that is near x n_insns x SCORE_UNIT.
SCORE_UNIT = 2


def near_targets(targets, near, max_insns, scores_file, out):
    """decompdecomp's candidate rule (perm2): keep functions whose latest known score is at most `near` x n_insns x
    SCORE_UNIT (about that fraction of the instructions differ) and that have at most max_insns instructions,
    closest first (by score / (n_insns x SCORE_UNIT))."""
    sc = known_scores(scores_file, out)
    vas = [va for _, va, _ in targets if va in sc and sc[va] > 0]
    n = insn_counts(vas)
    keep = []
    for sz, va, tu in targets:
        if va in n and n[va] <= max_insns and 0 < sc[va] <= near * n[va] * SCORE_UNIT:
            keep.append((sc[va] / (n[va] * SCORE_UNIT), sz, va, tu, sc[va], n[va]))
    keep.sort()
    return keep


def turn_batch(a, opts, targets, out):
    """--turn S --max-turns N (perm2, decompdecomp's rotation): every candidate gets a turn of S seconds, then the
    next one; up to N rounds, each turn starting from the function's best so far (its best.cpp body put into the
    current src/<tu>.cpp), until it matches. State and resume in <out>/turns.csv."""
    cols = ["va", "tu", "size", "n_insns", "start_score", "best_score", "turns", "matched", "iterations",
            "compile_failures", "seconds", "dp", "dp_built", "dp_improved", "error", "semantic_rejects", "semantic"]
    path = os.path.join(out, "turns.csv")
    rows = {}
    if os.path.exists(path):
        rows = {int(r["va"], 16): r for r in csv.DictReader(open(path, newline=""))}
    for ratio, sz, va, tu, s, n in targets:
        rows.setdefault(va, dict(va=f"{va:#x}", tu=tu, size=sz, n_insns=n, start_score=s, best_score=s, turns=0,
                                 matched="no", iterations=0, compile_failures=0, seconds=0, error=""))
    order = [va for _, _, va, _, _, _ in targets]

    def save():
        with open(path, "w", newline="") as f:
            w = csv.DictWriter(f, cols, extrasaction="ignore")
            w.writeheader()
            w.writerows(rows[v] for v in order + [v for v in rows if v not in order])

    for rnd in range(a.max_turns):
        todo = [va for va in order if rows[va]["matched"] != "yes" and not rows[va]["error"]
                and int(rows[va]["turns"]) <= rnd and int(rows[va]["turns"]) < a.max_turns]
        if not todo:
            break
        print(f"round {rnd + 1}/{a.max_turns}: {len(todo)} functions, {a.turn:.0f}s each")
        for va in todo:
            r0 = rows[va]
            tu = r0["tu"]
            od = outdir_for(tu, va, a.out)
            try:
                ad = B3Adapter(tu, va)
                text = None
                bp = os.path.join(od, "best.cpp")
                if int(r0["turns"]) > 0 and os.path.exists(bp):   # carry the best body into the current TU
                    cur = ad.source()
                    bt = open(bp, encoding="utf-8", newline="").read()
                    text = Func(cur, ad.anchor(cur)).with_body(Func(bt, ad.anchor(bt)).body)
                r = Search(ad, od, opts, text=text).run()
            except (SystemExit, ValueError) as e:
                r = dict(error=str(e)[:200])
            except Exception as e:  # noqa: BLE001 - one function's failure must not end the batch
                r = dict(error=f"{type(e).__name__}: {e}"[:200])
            first = int(r0["turns"]) == 0
            r0["turns"] = int(r0["turns"]) + 1
            if r.get("error"):
                r0["error"] = r["error"]
            if first and r.get("start_score") is not None:      # (the scores file may be stale)
                r0["start_score"] = r0["best_score"] = r["start_score"]
            if r.get("best_score") is not None:
                r0["best_score"] = min(int(r0["best_score"]), int(r["best_score"]))
            r0["matched"] = "yes" if r.get("matched") else r0["matched"]
            for k in ("iterations", "compile_failures", "seconds", "dp_built", "dp_improved", "semantic_rejects"):
                r0[k] = round(float(r0.get(k) or 0) + float(r.get(k) or 0), 1)
            r0["dp"] = r.get("dp", r0.get("dp", ""))
            r0["semantic"] = r.get("semantic", r0.get("semantic", ""))
            save()
    print(f"{sum(r['matched'] == 'yes' for r in rows.values())}/{len(rows)} matched; {path}")


def tidy_only(a, tu, va, opts):
    """--tidy FILE: run the tidy pass on a stored match and print the before/after diff. The function body of
    FILE replaces the body in the current src/<tu>.cpp (the TU that is built), so a match.cpp whose other
    functions are stale still builds."""
    import difflib
    ad = B3Adapter(tu, va)
    srch = Search(ad, outdir_for(tu, va, a.out or os.path.join(ROOT, "build", "permuter_tidy")), opts)
    mtext = open(a.tidy, encoding="utf-8", newline="").read()
    mine = Func(mtext, ad.anchor(mtext)).body
    raw = srch.func.with_body(mine)
    if a.orig == "none":
        orig = None
    elif a.orig:
        ot = open(a.orig, encoding="utf-8", newline="").read()
        orig = Func(ot, ad.anchor(ot)).body
    else:
        orig = srch.func.body
    ad.setup(srch.outdir)
    t0 = time.time()
    text, rep = srch.tidy_text(raw, orig)
    body = Func(text, srch.anchor_pos).body
    print(f"tidy: {rep['status']}, {len(rep['edits'])} edits, {rep['builds']} builds, {time.time() - t0:.0f}s")
    for kind, d in rep["edits"]:
        print(f"  {kind}: {d}")
    print("--- before / +++ after")
    print("".join(difflib.unified_diff(mine.splitlines(True), body.splitlines(True), "before", "after", n=2)) or "(no change)")
    sc = srch.ad.evaluate(text, os.path.join(srch.outdir, "w_check"))[0]
    print(f"score after tidy: {sc}")
    srch.write("tidied.cpp", text)
    srch.write("tidied.body.txt", body)
    return 0 if sc == 0 else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0], formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("tu", nargs="?")
    ap.add_argument("va", nargs="?")
    ap.add_argument("--time", type=float, default=600, help="seconds for one function (default 600)")
    ap.add_argument("--iters", type=int, default=0, help="also stop after this many evaluated variants")
    # 2026-10-15 on an idle 24-thread machine (0xD0890, 60 s each): 3 workers 8.8 variants/s, 6 12.1, 12 15.2, 24 16.2
    ap.add_argument("--jobs", type=int, default=min(12, os.cpu_count() or 4),
                    help="parallel workers (default min(12, cpu_count): more adds little)")
    ap.add_argument("--priority", choices=("below", "normal"), default="below",
                    help="process priority (default below normal, inherited by the workers and their cl/link: the "
                         "permuter takes idle CPU without slowing agents' harness runs)")
    ap.add_argument("--seed", type=int)
    ap.add_argument("--apply", action="store_true", help="write an exact MATCH back into src/ (re-checked, restored on regression)")
    ap.add_argument("--restart", type=int, default=40, help="non-improving steps before a worker restarts from the best (40)")
    ap.add_argument("--restart-orig", type=float, default=0.5,
                    help="probability a restart starts from the original body instead of the best pool (0.5; 0 = "
                         "always the best pool, the old behaviour)")
    ap.add_argument("--sideways", type=float, default=0.02,
                    help="probability of accepting a strictly worse variant in a worker (0.02; 0 = off)")
    ap.add_argument("--weights", help="override mutation weights, name=w,name=w (0 disables; see --list-mutations)")
    ap.add_argument("--cleanup", type=float, default=-1,
                    help="seconds for the shrink phase after an improvement (default: 25%% of --time, 20-120s; 0 = off)")
    ap.add_argument("--report-every", type=float, default=30, help="seconds between progress lines")
    ap.add_argument("--all-nonmatching", action="store_true", help="batch over every NONMATCHING function, smallest first")
    ap.add_argument("--max-size", default="0x200", help="batch: largest function size (functions.csv), default 0x200")
    ap.add_argument("--vas-file", help="batch: only the VAs (0x..) found in this file, in its order (e.g. a near-miss "
                    "ranking); still limited to NONMATCHING functions <= --max-size")
    ap.add_argument("--time-per", type=float, default=300, help="batch: seconds per function (default 300)")
    ap.add_argument("--out", help="output directory (default build/permuter)")
    ap.add_argument("--no-precheck", action="store_true", help="build every variant (skip the static checks)")
    ap.add_argument("--no-adapt", action="store_true", help="fixed mutator weights (no adaptive re-weighting)")
    ap.add_argument("--apply-matches", action="store_true",
                    help="apply the exact matches recorded in summary.csv (no new search; regression-checked)")
    ap.add_argument("--skip", nargs="*", default=[], metavar="TU-SUBSTRING",
                    help="with --apply-matches: leave these TUs alone (e.g. ones a batch agent is editing)")
    ap.add_argument("--no-tidy", action="store_true", help="don't run the tidy pass on an exact match")
    ap.add_argument("--tidy", metavar="FILE", help="tidy pass only: FILE holds a matching function (a stored match.cpp); "
                    "its body is built inside the current src/<tu>.cpp and tidied toward the original (see --orig)")
    ap.add_argument("--orig", help="with --tidy: a source file whose body is the reference (default: the current "
                    "src/<tu>.cpp); 'none' = generic normalisations only")
    ap.add_argument("--list-mutations", action="store_true")
    ap.add_argument("--gen", choices=("own", "dp", "mix"), default="mix",
                    help="variant source (perm2): own = our mutators (tools/permuter_core), dp = decomp-permuter's "
                         "randomizer (tools/permuter_gen.py in its venv: $B3_DECOMP_PERMUTER or decompdecomp's "
                         "toolchain folder), mix = alternate batches of both (default); dp/mix fall back to own when "
                         "decomp-permuter is missing or can't read the function")
    # 16, not decompdecomp's 64: one of our variants takes ~3 s to judge (decompdecomp's well under 1 s), so a batch of
    # 64 kept a worker on one base (start or best) for ~3 minutes
    ap.add_argument("--dp-batch", type=int, default=16, help="variants per decomp-permuter batch (each batch from the "
                    "start body or the best, alternately; --gen mix interleaves them one for one with ours), default 16")
    ap.add_argument("--near", type=float, help="batch (implies --all-nonmatching): only functions whose latest known "
                    "score <= this fraction of n_insns x 2 (2 ~ one differing instruction in harness.score units; "
                    "decompdecomp: 0.06 of n_insns x 100 in its units), closest first; scores from "
                    "--scores, overridden by this permuter's summary.csv/turns.csv")
    ap.add_argument("--max-insns", type=int, default=400, help="with --near: largest function in instructions (400)")
    ap.add_argument("--scores", default=os.path.join(ROOT, "build", "reports", "scores.tsv"),
                    help="with --near: score file (build/scoreall.py's scores.tsv)")
    ap.add_argument("--turn", type=float, help="batch: rotate in turns of this many seconds per function (decompdecomp: "
                    "60) instead of one --time-per slot; each turn continues from the function's best.cpp")
    ap.add_argument("--max-turns", type=int, default=4, help="with --turn: rounds over the candidates (4)")
    ap.add_argument("--no-semantic", action="store_true",
                    help="switch the semantic guard off (esc587: by default a variant whose call order or data "
                         "references differ from the base build is rejected, since the score masks them; "
                         "--apply / --apply-matches re-check regardless)")
    ap.add_argument("--dp-fail-batches", type=int, default=3,
                    help="--gen dp|mix: a worker drops decomp-permuter after this many batches in a row with no "
                         "variant built (3)")
    a = ap.parse_args()
    if a.near is not None:
        a.all_nonmatching = True
        if a.max_size == "0x200" and "--max-size" not in sys.argv:
            a.max_size = "0x10000"         # --max-insns limits instead
    if a.priority == "below" and os.name == "nt":
        # Before this, a permuter running beside an agent round averaged 2.6 variants/s over 506 runs (12.5 s
        # cycles) against 16/s alone, and slowed the agents' harness runs just as much.
        import ctypes
        k32 = ctypes.windll.kernel32
        k32.SetPriorityClass(k32.GetCurrentProcess(), 0x4000)   # BELOW_NORMAL_PRIORITY_CLASS
    if a.list_mutations:
        for k, (f, w) in MUTATORS.items():
            print(f"{k:16} {w:3}  {f.__doc__}")
        return
    opts = Options(time=a.time_per if a.all_nonmatching else a.time, iters=a.iters, jobs=a.jobs, seed=a.seed,
                   restart=a.restart, weights=a.weights, report_every=a.report_every, apply=a.apply,
                   cleanup=a.cleanup, precheck=not a.no_precheck, adapt=not a.no_adapt, tidy=not a.no_tidy,
                   restart_orig=a.restart_orig, sideways=a.sideways, gen=a.gen, dp_batch=a.dp_batch,
                   semantic=not a.no_semantic, dp_fail_batches=a.dp_fail_batches)
    if a.all_nonmatching:
        targets = nonmatching_targets(int(a.max_size, 0))
        if a.vas_file:                  # only these VAs, in the file's order (e.g. a near-miss ranking)
            order = [int(t, 16) for line in open(a.vas_file) for t in line.split() if re.fullmatch(r"0x[0-9a-fA-F]+", t)]
            byva = {va: (sz, va, tu) for sz, va, tu in targets}
            targets = [byva[va] for va in dict.fromkeys(order) if va in byva]
        out = a.out or OUT
        os.makedirs(out, exist_ok=True)
        if a.near is not None or a.turn:
            near = near_targets(targets, a.near if a.near is not None else 1e9, a.max_insns, a.scores, out)
            if a.vas_file:              # keep the file's order
                pos = {va: i for i, (_, va, _) in enumerate(targets)}
                near.sort(key=lambda t: pos[t[2]])
            print(f"{len(near)} NONMATCHING functions" + (f" with score <= {a.near:g} x n_insns x {SCORE_UNIT}" if a.near else "")
                  + f", <= {a.max_insns} instructions")
            for ratio, sz, va, tu, s, n in near[:40]:
                print(f"  {va:#8x} {tu:40} score {s:4} / {n} insns ({ratio * 100:.2f}%)")
            if a.turn:
                opts.time = a.turn
                turn_batch(a, opts, near, out)
                return
            targets = [(sz, va, tu) for _, sz, va, tu, _, _ in near]
        print(f"{len(targets)} NONMATCHING functions <= {a.max_size}, {a.time_per:.0f}s each")
        cols = ["va", "tu", "size", "start_score", "best_score", "matched", "iterations", "compile_failures",
                "seconds", "error", "dp", "dp_built", "dp_improved", "semantic_rejects", "semantic"]
        rows = []
        summ = os.path.join(out, "summary.csv")
        if os.path.exists(summ):        # resume: keep finished rows, skip their functions
            rows = list(csv.DictReader(open(summ, newline="")))
        done = {int(r["va"], 16) for r in rows}
        for sz, va, tu in targets:
            if va in done:
                continue
            try:
                r = Search(B3Adapter(tu, va), outdir_for(tu, va, a.out), opts).run()
            except (SystemExit, ValueError) as e:
                r = dict(error=str(e)[:200])
            except Exception as e:          # any other per-function failure (an OSError in batch 9) must not end
                r = dict(error=f"{type(e).__name__}: {e}"[:200])   # the unattended batch: record it and move on
            r.update(va=f"{va:#x}", tu=tu, size=sz, matched="yes" if r.get("matched") else "no")
            rows.append(r)
            with open(os.path.join(out, "summary.csv"), "w", newline="") as f:
                w = csv.DictWriter(f, cols, extrasaction="ignore")
                w.writeheader()
                w.writerows(rows)
        print(f"{sum(r['matched'] == 'yes' for r in rows)}/{len(rows)} matched; build/permuter/summary.csv")
        return
    if a.apply_matches:
        # apply stored exact matches (match.cpp from earlier runs) without searching again; each is
        # re-checked with the TU's harness and restored on any regression
        summ = os.path.join(a.out or OUT, "summary.csv")
        for r in csv.DictReader(open(summ, newline="")):
            if r["matched"] != "yes" or r.get("error"):
                continue
            if r.get("semantic"):
                print(f"{r['tu']} {r['va']}: refused (semantic guard: {r['semantic']})")
                continue
            va, tu = int(r["va"], 16), r["tu"]
            if any(k in tu for k in a.skip):
                print(f"{tu} {va:#x}: skipped (--skip)")
                continue
            mp = os.path.join(outdir_for(tu, va, a.out), "match.cpp")
            if not os.path.exists(mp):
                continue
            ad = B3Adapter(tu, va)
            if "NONMATCHING" not in annotation(ad.source(), va).group():
                print(f"{tu} {va:#x}: already applied")
                continue
            ad.apply(open(mp, encoding="utf-8").read(), lambda m: print(f"{tu} {va:#x}: {m}"))
        return
    if not a.tu or not a.va:
        ap.error("give <tu> <va>, --all-nonmatching, --apply-matches or --list-mutations")
    tu = resolve_tu(a.tu)
    va = int(a.va, 16)
    if a.tidy:
        sys.exit(tidy_only(a, tu, va, opts))
    r = Search(B3Adapter(tu, va), outdir_for(tu, va, a.out), opts).run()
    sys.exit(0 if r.get("matched") else 1)


if __name__ == "__main__":
    main()
