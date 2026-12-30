"""Sweep the LTCG inliner threshold (-inlT) of one TU's harness and score every function at each setting.

usage: python tools/tsweep.py <tu-substring | 0x<va>> [--t 56,57,58,60,64] [--fcsw 20] [--extra "/FORCE:UNRESOLVED"]
                              [--jobs 4] [--log FILE] [--keep]

The TU's sources are compiled once (/GL; the threshold is a link-time setting), then linked once per threshold
with `/d2:"-inlT<n> -inlfcsw<fcsw>"` in place of the driver's own /d2: (the `// HARNESS-LINK:` lines' other flags,
e.g. /FORCE:UNRESOLVED, stay), plus one baseline link with the driver's flags unchanged (column `drv`). Every
target of the TU (its `// FUNCTION:` annotations) is scored per link (harness.score: 0 = MATCH). Output: one
line per threshold with the matched count, the MATCHes lost and gained against `drv` and the NONMATCHING
functions that got better/worse, then a table of every function that is not the same at all settings.

Builds go to build/tsweep/<tu>/ (removed afterwards unless --keep), so the last progress.py build in
build/harness/ that the audit tools read is left alone. A MATCH here is harness evidence only.

Rule this serves (esc419, docs/research/ltcg-matching.md "esc419"): keep a driver at T56; when a NONMATCHING
function's harness build calls a header inline out of line that the game's copy expands (tools/inlcmp.py), try
T57/T58 (then 60/64) and keep the lowest that expands it, only if no MATCH in the TU is lost and no other
NONMATCHING score gets worse. The boundary T57/T58 cuts both ways (corona needs >= 58, ai/aiplanner <= 57).
(Promoted from build/agent_esc419/tsweep.py, tools1104b.)
"""
import argparse
import glob
import os
import re
import shutil
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness  # noqa: E402
import repo_paths  # noqa: E402
from scratchfiles import is_variant_scratch  # noqa: E402

ROOT = harness.ROOT
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"


def find_tu(key):
    """src path for a TU path substring or a `0x<va>` FUNCTION annotation."""
    srcs = [p for p in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True) if not is_variant_scratch(p)]
    if re.fullmatch(r"0x[0-9a-fA-F]+", key):
        rx = re.compile(r"//\s*FUNCTION:\s*0x0*%x\b" % int(key, 16), re.I)
        hits = [p for p in srcs if rx.search(open(p, encoding="utf-8", errors="replace").read())]
    else:
        k = key.replace("\\", "/").removeprefix("src/").removesuffix(".cpp")
        hits = [p for p in srcs if k in os.path.relpath(p, ROOT).replace("\\", "/")]
        exact = [p for p in hits if os.path.relpath(p, os.path.join(ROOT, "src")).replace("\\", "/")[:-4] == k]
        hits = exact or hits
    if len(hits) != 1:
        sys.exit(f"{key}: {'no' if not hits else len(hits)} src files match" +
                 ("" if len(hits) < 2 else ": " + ", ".join(os.path.relpath(h, ROOT) for h in hits[:6])))
    return hits[0]


def tu_cases(src):
    rel = os.path.relpath(src, os.path.join(ROOT, "src"))
    base = os.path.join(ROOT, "harness", os.path.splitext(rel)[0])
    drv = base + ".drv.cpp"
    extras = [e for e in sorted(glob.glob(base + ".*.cpp")) if e != drv]
    return os.path.splitext(rel)[0].replace("\\", "/"), [src] + ([drv] if os.path.exists(drv) else []) + extras


def link_extra(cases, setting, fcsw, extra):
    """Linker flags for one setting: the driver's HARNESS-LINK flags, its /d2: replaced unless setting is 'drv'."""
    saved = os.environ.pop("HARNESS_LINKFLAGS", None)
    try:
        base = harness.link_flags(cases)
    finally:
        if saved is not None:
            os.environ["HARNESS_LINKFLAGS"] = saved
    if setting != "drv":
        base = [f for f in base if not f.lower().startswith("/d2:")] + [f"/d2:-inlT{setting} -inlfcsw{fcsw}"]
    return base + [f for f in extra if f not in base]


def compile_all(cases, outdir):
    os.makedirs(outdir, exist_ok=True)
    return [harness.compile_obj(c, FLAGS.replace("/GL", "") if ".nogl." in os.path.basename(c) else FLAGS,
                                os.path.join(outdir, f"case{i}.obj" if i else "case.obj"))
            for i, c in enumerate(cases)]


class Scorer:
    def __init__(self):
        self.orig = harness.Xbe(repo_paths.orig("default.xbe"))
        self.starts = harness.original_function_starts()
        self.oimg = (self.orig.base, self.orig.base + self.orig.hdr["size_image"])
        self._o = {}

    def orig_ins(self, va):
        if va not in self._o:
            end = next((f for f in self.starts if f > va), None)
            self._o[va] = harness.func_insns(harness.orig_code(self.orig, va, end), va, end)
        return self._o[va]

    def score_dll(self, dll, mapf, targets):
        """{va: score or None (symbol missing)}; 0 only for a MATCH."""
        base, tva, text = harness.pe_text(dll)
        syms = harness.map_symbols(mapf)
        new_starts = sorted(set(syms.values()))
        nimg = (base, base + 0x1000000)
        out = {}
        for v, name in targets:
            va = int(v, 16)
            cand = [s for s in syms if name in s]
            if len(cand) > 1 and name in syms:
                cand = [name]
            if len(cand) != 1:
                out[va] = None
                continue
            sva = syms[cand[0]]
            o = self.orig_ins(va)
            n = harness.func_insns(text[sva - tva:], sva, next((x for x in new_starts if x > sva), None))
            ok = harness.compare(o, n, self.oimg, nimg, False, quiet=True)
            out[va] = 0 if ok else max(1, harness.score(o, n, self.oimg, nimg))
        return out


def summarise(settings, results):
    """Lines comparing every setting's {va: score} with results['drv']."""
    base = results["drv"]
    lines = []
    for s in settings:
        r = results.get(s)
        if r is None:
            lines.append(f"T={s}: link failed")
            continue
        m = sum(1 for v in r.values() if v == 0)
        lost = sorted(va for va, v in base.items() if v == 0 and r.get(va) != 0)
        gained = sorted(va for va, v in r.items() if v == 0 and base.get(va) != 0)
        better = sorted(va for va, v in r.items() if v and base.get(va) and v < base[va])
        worse = sorted(va for va, v in r.items() if v and base.get(va) and v > base[va])
        lines.append(f"T={s}: {m}/{len(r)} matched"
                     + (f"  LOST {' '.join('%#x' % v for v in lost)}" if lost else "")
                     + (f"  gained {' '.join('%#x' % v for v in gained)}" if gained else "")
                     + (f"  better {' '.join('%#x:%s->%s' % (v, base[v], r[v]) for v in better)}" if better else "")
                     + (f"  worse {' '.join('%#x:%s->%s' % (v, base[v], r[v]) for v in worse)}" if worse else ""))
    return lines


def table(settings, results):
    cols = [s for s in settings if results.get(s) is not None]
    vas = sorted(results["drv"])
    rows = ["va        " + "".join(f"{('T' + s) if s != 'drv' else 'drv':>7}" for s in cols)]
    for va in vas:
        vals = [results[s].get(va) for s in cols]
        if len(set(vals)) > 1:
            rows.append(f"{va:#08x}  " + "".join(f"{'-' if v is None else v:>7}" for v in vals))
    return rows


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("tu", help="TU path substring under src/ (e.g. fx/effectsmanager) or 0x<va> of one of its functions")
    ap.add_argument("--t", default="56,57,58,60,64", help="comma-separated -inlT values (default 56,57,58,60,64)")
    ap.add_argument("--fcsw", type=int, default=20, help="-inlfcsw passed with every -inlT (default 20, the drivers')")
    ap.add_argument("--extra", default="", help="extra linker flags for every link, e.g. /FORCE:UNRESOLVED")
    ap.add_argument("--jobs", type=int, default=4, help="parallel links (default 4)")
    ap.add_argument("--log", help="also append the summary to this file")
    ap.add_argument("--keep", action="store_true", help="keep build/tsweep/<tu>/")
    a = ap.parse_args(argv)
    src = find_tu(a.tu)
    rel, cases = tu_cases(src)
    targets = harness.find_targets([src])
    ts = [t.strip() for t in a.t.split(",") if t.strip()]
    settings = ["drv"] + [t for t in ts if t != "drv"]
    root = os.path.join(ROOT, "build", "tsweep", rel.replace("/", "__"))
    extra = a.extra.split() if a.extra else []
    try:
        objs = compile_all(cases, os.path.join(root, "obj"))
    except harness.BuildError as e:
        sys.exit(f"{rel}: compile failed\n{e}")
    scorer = Scorer()

    def one(s):
        out = os.path.join(root, f"T{s}")
        os.makedirs(out, exist_ok=True)
        try:
            dll, mapf = harness.link_dll(objs, harness.build_support(out), FLAGS, out, link_extra(cases, s, a.fcsw, extra))
        except harness.BuildError as e:
            print(f"T={s}: link failed: {str(e).strip().splitlines()[-1:]}", file=sys.stderr)
            return s, None
        return s, (dll, mapf)

    try:
        with ThreadPoolExecutor(max(1, a.jobs)) as ex:   # links in parallel; scoring (capstone) in this thread
            links = dict(ex.map(one, settings))
        results = {s: (scorer.score_dll(*l, targets) if l else None) for s, l in links.items()}
    finally:
        if not a.keep:
            shutil.rmtree(root, ignore_errors=True)
    if results.get("drv") is None:
        sys.exit(f"{rel}: the baseline link failed")
    lines = [f"# {rel} ({len(targets)} functions), fcsw {a.fcsw}{' extra ' + a.extra if a.extra else ''}"]
    lines += summarise(settings, results) + [""] + table(settings, results)
    print("\n".join(lines))
    if a.log:
        with open(a.log, "a", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
