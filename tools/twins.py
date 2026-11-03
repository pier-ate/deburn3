"""Twins: functions not matching yet whose instructions are identical to a MATCHing function's.

usage: python tools/twins.py [--min-ops 8] [--shape] [--try [--limit 20] [--timeout 180]] [--va 0x..]

Copy-pasted code and one inline expanded in many callers compile to the same instructions at different
addresses. For every MATCH function (build/progress.json) this lists the functions that don't match yet
(NONMATCHING, or not attempted: no // FUNCTION block) with the same instruction sequence, using
tools/lookalike.py's per-instruction shapes (cached in build/lookalike/ops.json) as the index:
  exact  = same instructions with image addresses (globals, callees) masked: registers, displacements and
           immediates all equal. The matched source should fit with only the names changed.
  shape  = (with --shape) same mnemonics and operand kinds only; offsets or constants differ.
  nm-exact / nm-shape = a group of twins none of which matches yet (match_va is the group's first member):
           the fix for one should fit the others.
Measured 2026-11-03 (3297/4249 attempted functions matching): no NONMATCHING function has an exact or shape
twin among the MATCHes any more at >= 8 instructions (every such group was matched long ago); 3 groups of two
NONMATCHING twins remain.

--try: for each exact pair whose twin has a source block (NONMATCHING), build the twin's harness with the
matched function's body in place of the twin's (parameter names mapped by position) in a copy under
build/twins/ (src/ is never edited) and report the score (0 = MATCH, harness evidence for that function only).
Bounded by --limit (default 20) and a per-build --timeout (seconds, default 180; each build runs in a child
process). Output: build/reports/twins.tsv.
"""
import argparse
import collections
import csv
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness  # noqa: E402
import lookalike  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
OUT = os.path.join(ROOT, "build", "reports", "twins.tsv")
WORK = os.path.join(ROOT, "build", "twins")


def progress_path():
    """build/progress.json of this tree, else of the input root (a worktree without its own progress run)."""
    p = os.path.join(ROOT, "build", "progress.json")
    if os.path.exists(p):
        return p
    q = os.path.join(repo_paths.INPUT_ROOT, "build", "progress.json")
    return q if os.path.exists(q) else None


def statuses():
    """({va: 'MATCH' | 'NONMATCHING'}, {va: tu}) from build/progress.json; tu = 'subsystem/file' (no .cpp)."""
    p = progress_path()
    if not p:
        return {}, {}
    files = json.load(open(p))["files"]
    st, tu = {}, {}
    for f, r in files.items():
        name = f.replace("\\", "/")[:-4] if f.endswith(".cpp") else f.replace("\\", "/")
        for v, res in r.get("results", {}).items():
            st[int(v, 16)] = "MATCH" if res == "MATCH" else "NONMATCHING"
            tu[int(v, 16)] = name
    return st, tu


def split_tus():
    """[(start, end, path)] from config/tu_split.csv (for the TU of a function nobody attempted yet)."""
    p = os.path.join(ROOT, "config", "tu_split.csv")
    out = []
    if os.path.exists(p):
        for r in csv.DictReader(open(p, encoding="utf-8")):
            try:
                out.append((int(r["start_va"], 16), int(r["end_va"], 16), r["provisional_path"]))
            except (ValueError, KeyError):
                pass
    return out


def tu_of(va, tus, split):
    if va in tus:
        return tus[va]
    for lo, hi, path in split:
        if lo <= va < hi:
            return path[4:-4] if path.startswith("src/") and path.endswith(".cpp") else path
    return "?"


NUM = re.compile(r"0x[0-9a-fA-F]+|\b\d+\b")


def masked(ins_list, img):
    """Instruction texts with in-function branch targets relative and image addresses masked."""
    if not ins_list:
        return ()
    lo, hi = ins_list[0].address, ins_list[-1].address + ins_list[-1].size

    def sub(m):
        v = int(m.group(), 0)
        return "#" if img[0] <= v < img[1] else m.group()
    return tuple(NUM.sub(sub, harness.text(i, lo, hi)) for i in ins_list)


def find_pairs(ops, status, min_ops=8, shape=False, exact_of=None):
    """[(twin va, match va, level)] for every not-matching function whose shape sequence equals a MATCH's;
    `exact_of(va)` gives the masked instruction key (level 'exact' when equal, else 'shape' if asked)."""
    groups = collections.defaultdict(list)
    for va, o in ops.items():
        if len(o) >= min_ops:
            groups[tuple(o)].append(va)
    out = []
    for vas in groups.values():
        if len(vas) < 2:
            continue
        matched = sorted(v for v in vas if status.get(v) == "MATCH")
        if not matched:
            # twins of which none matches yet: one fix should fit all (level nm-exact / nm-shape)
            rest = sorted(vas)
            for t in rest[1:]:
                same = exact_of is not None and exact_of(t) == exact_of(rest[0])
                if same or shape or exact_of is None:
                    out.append((t, rest[0], "nm-exact" if same else "nm-shape"))
            continue
        for t in sorted(v for v in vas if status.get(v) != "MATCH"):
            best = None
            if exact_of is not None:
                kt = exact_of(t)
                best = next((m for m in matched if exact_of(m) == kt), None)
            if best is not None:
                out.append((t, best, "exact"))
            elif shape or exact_of is None:
                out.append((t, matched[0], "shape"))
    return out


# ------------------------------------------------------------------------------------------------ --try

def rename_params(body, src_params, dst_params):
    """Rename the matched body's parameter names to the twin's, by position (word boundaries; two passes
    through placeholders so swapped names don't collide)."""
    pairs = [(a[1], b[1]) for a, b in zip(src_params, dst_params) if a[1] and b[1] and a[1] != b[1]]
    for k, (a, _) in enumerate(pairs):
        body = re.sub(r"(?<![\w.>])%s\b" % re.escape(a), f"__twin_param_{k}__", body)
    for k, (_, b) in enumerate(pairs):
        body = body.replace(f"__twin_param_{k}__", b)
    return body


def substituted_text(twin_tu, twin_va, match_tu, match_va):
    """The twin TU's text with the twin function's body replaced by the matched function's (or None, why)."""
    from permuter import annotation
    from permuter_core.source import Func
    tsrc = os.path.join(ROOT, "src", twin_tu + ".cpp")
    msrc = os.path.join(ROOT, "src", match_tu + ".cpp")
    if not os.path.exists(tsrc) or not os.path.exists(msrc):
        return None, "no-src"
    ttext = open(tsrc, encoding="utf-8", newline="").read()
    mtext = open(msrc, encoding="utf-8", newline="").read()
    try:
        tf = Func(ttext, annotation(ttext, twin_va).end())
        mf = Func(mtext, annotation(mtext, match_va).end())
    except (SystemExit, Exception) as e:  # noqa: BLE001
        return None, f"no-body ({str(e)[:40]})"
    body = rename_params(mf.body, mf.signature()[0], tf.signature()[0])
    return tf.with_body(body), None


def try_one(twin_tu, twin_va, match_tu, match_va):
    """Child process: print 'SCORE <n>' or 'FAIL <why>'."""
    import permuter
    text, why = substituted_text(twin_tu, twin_va, match_tu, match_va)
    if text is None:
        print(f"FAIL {why}")
        return
    ad = permuter.B3Adapter(twin_tu, twin_va)
    wdir = os.path.join(WORK, f"{twin_va:#x}")
    try:
        ad.setup(wdir)
        sc = ad.evaluate(text, os.path.join(wdir, "w"))[0]
    except permuter.BuildFailed as e:
        print("FAIL build: " + str(e).strip().splitlines()[-1][:120] if str(e).strip() else "FAIL build")
        return
    except SystemExit as e:
        print(f"FAIL {str(e)[:120]}")
        return
    print(f"SCORE {sc}")


def run_try(twin_tu, twin_va, match_tu, match_va, timeout):
    cmd = [sys.executable, os.path.abspath(__file__), "--_one", twin_tu, f"{twin_va:#x}", match_tu, f"{match_va:#x}"]
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return "TIMEOUT", ""
    line = next((l for l in reversed(r.stdout.splitlines()) if l.startswith(("SCORE", "FAIL"))), "")
    if line.startswith("SCORE"):
        sc = int(line.split()[1])
        return ("MATCH" if sc == 0 else "differs"), str(sc)
    return "FAIL", (line[5:] or (r.stderr.strip().splitlines() or ["?"])[-1])[:120]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--min-ops", type=int, default=lookalike.MIN_OPS, help="skip functions shorter than this (8)")
    ap.add_argument("--shape", action="store_true", help="also list shape-only twins (offsets/constants differ)")
    ap.add_argument("--va", action="append", default=[], help="only pairs whose twin or match is this VA")
    ap.add_argument("--try", dest="try_", action="store_true", help="build each exact twin with the matched body")
    ap.add_argument("--limit", type=int, default=20, help="--try: at most this many builds (20)")
    ap.add_argument("--timeout", type=float, default=180, help="--try: seconds per build (180)")
    ap.add_argument("--out", default=OUT)
    ap.add_argument("--_one", nargs=4, help=argparse.SUPPRESS)
    a = ap.parse_args()
    if a._one:
        tt, tv, mt, mv = a._one
        return try_one(tt, int(tv, 16), mt, int(mv, 16))

    ops = lookalike.load_ops()
    status, tus = statuses()
    if not status:
        sys.exit("no build/progress.json (run tools/progress.py)")
    orig = Xbe(repo_paths.orig("default.xbe"))
    img = (orig.base, orig.base + orig.hdr["size_image"])
    starts = lookalike.game_starts()
    nxt = dict(zip(starts, starts[1:] + [lookalike.GAME[1]]))
    cache = {}

    def exact_of(va):
        if va not in cache:
            e = nxt.get(va)
            cache[va] = masked(harness.func_insns(harness.orig_code(orig, va, e), va, e), img)
        return cache[va]
    pairs = find_pairs(ops, status, a.min_ops, a.shape, exact_of)
    if a.va:
        want = {int(v, 16) for v in a.va}
        pairs = [p for p in pairs if p[0] in want or p[1] in want]
    src = lookalike.sources()
    split = split_tus()
    rows = []
    tries = 0
    for t, m, level in pairs:
        ttu, mtu = tu_of(t, tus, split), tu_of(m, tus, split)
        loc = f"{src[m][0]}:{src[m][1] + 1}" if m in src else "?"
        res, score = "", ""
        if a.try_ and level in ("exact", "nm-exact"):
            if status.get(t) != "NONMATCHING" or t not in src:
                res = "no-src"
            elif tries < a.limit:
                tries += 1
                res, score = run_try(ttu, t, mtu, m, a.timeout)
                print(f"  try {t:#x} <- {m:#x}: {res} {score}", flush=True)
            else:
                res = "over-limit"
        rows.append((f"{t:#x}", status.get(t, "-"), ttu, f"{m:#x}", mtu, loc, level, len(ops[t]), res, score))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="") as f:
        f.write("twin_va\ttwin_status\ttwin_tu\tmatch_va\tmatch_tu\tmatch_source\tlevel\tinsns\ttry\tscore\n")
        for r in rows:
            f.write("\t".join(map(str, r)) + "\n")
    ex = [r for r in rows if r[6] == "exact"]
    nm = sum(r[6].startswith("nm-") for r in rows)
    print(f"{len(rows)} twin pairs ({len(ex)} exact twins of a MATCH: {sum(r[1] == 'NONMATCHING' for r in ex)} "
          f"NONMATCHING, {sum(r[1] == '-' for r in ex)} not attempted; {nm} in groups with no MATCH)"
          + (f"; --try: {tries} builds, "
          f"{sum(r[8] == 'MATCH' for r in rows)} MATCH" if a.try_ else ""))
    for r in rows[:40]:
        print(f"  {r[6]:8} {r[0]:>9} {r[1]:11} {r[2]:30} <- {r[3]:>9} {r[4]} {r[5]}  ({r[7]} insns)"
              f"{'  ' + r[8] + ' ' + r[9] if r[8] else ''}")
    print(f"wrote {os.path.relpath(a.out, ROOT)}")


if __name__ == "__main__":
    main()
