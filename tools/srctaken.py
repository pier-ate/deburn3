"""(g4) Globals whose address OUR source takes while the game's image never does.

LTCG marks a global address-taken when any code of the program takes its address BEFORE inlining: one
`template <class T> __forceinline T ReadValue(const T &v)` called with a global in one function is an escape for the
whole program (proved in the harness on corona: one such read of g_breakerRandScale in another function turned
0x184BE0, 0x183140 and 0x186030 from 0 to 6; the same read without the reference changes nothing). This tool finds
those places: every src TU is compiled alone with /Od /Ob0 (nothing inlined, no /GL) to an assembly listing, and each
`OFFSET FLAT:<global>` in a function is an address taken by that function. Crossed with build/reports/esctaken.tsv
(run tools/esctaken.py first): only globals the image does not take (`no`, `no?`) are reported.

usage: python tools/srctaken.py [tu-substr ..] [--taken no,no?] [--jobs 2] [--out build/reports/srctaken.tsv]
Columns: global, addr, taken (the image), tu, function (the decorated name of the function or inline helper that holds
the address-taking code), n. ~1-2 s per TU, listings in a deleted build/srctaken_* directory; src/ is only read.
A row is a lead: write the read without the reference (by value, or a plain expression), score the TU, then relink.
Tests: tools/test_srctaken.py.
"""
import argparse
import collections
import csv
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
FLAGS = ["/Od", "/Ob0", "/G6", "/GF", "/Gy", "/arch:SSE"]
PROC = re.compile(r"^(\S+)\s+PROC\b")
END = re.compile(r"^\S+\s+ENDP\b")
OFF = re.compile(r"OFFSET FLAT:(\?\w+@@3[^\s,\]+]*|_g_\w+)")


def scan_listing(lines):
    """Counter {(global identifier, function symbol): n} of the address-taken globals of one /FA listing."""
    out, fn = collections.Counter(), ""
    for line in lines:
        m = PROC.match(line)
        if m:
            fn = m.group(1)
            continue
        if END.match(line):
            fn = ""
            continue
        if fn:
            for s in OFF.findall(line.split(";")[0]):
                n = re.match(r"\?(\w+)@@", s)
                out[(n.group(1) if n else s[1:], fn)] += 1
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("tu", nargs="*")
    ap.add_argument("--taken", default="no,no?")
    ap.add_argument("--jobs", type=int, default=2)
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "srctaken.tsv"))
    a = ap.parse_args(argv)
    import xdk
    tsv = os.path.join(ROOT, "build", "reports", "esctaken.tsv")
    if not os.path.exists(tsv):
        sys.exit("srctaken: run tools/esctaken.py first (build/reports/esctaken.tsv)")
    want = set(a.taken.split(","))
    info = {}
    for r in csv.DictReader(open(tsv, encoding="utf-8"), delimiter="\t"):
        if r["global"] and r["taken"] in want:
            info[r["global"]] = (r["addr"], r["taken"])
    srcs = [s for s in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True))
            if "_variant_" not in s and "eaonline" not in s and
            (not a.tu or any(t in s.replace("\\", "/") for t in a.tu))]
    incs = ["/I" + os.path.join(ROOT, "include"), "/I" + os.path.join(ROOT, "harness")]
    work = tempfile.mkdtemp(prefix="srctaken_", dir=os.path.join(ROOT, "build"))

    def one(k):
        s = srcs[k]
        asm = os.path.join(work, "%d.asm" % k)
        try:
            p = xdk.run("cl", ["/nologo", "/c", *FLAGS, *incs, "/FA", "/Fa" + asm, "/Fo" + os.path.join(work, "%d.obj" % k),
                               s], capture_output=True, text=True, timeout=120)
        except subprocess.TimeoutExpired:
            return s, None, "timeout"
        if not os.path.exists(asm) or p.returncode:
            return s, None, (p.stdout or "?").strip().splitlines()[-1][:160]
        c = scan_listing(open(asm, encoding="latin-1"))
        os.remove(asm)
        return s, c, ""

    rows, failed = [], 0
    try:
        with ThreadPoolExecutor(max(1, a.jobs)) as ex:
            for s, c, err in ex.map(one, range(len(srcs))):
                rel = os.path.relpath(s, os.path.join(ROOT, "src")).replace("\\", "/")
                if c is None:
                    failed += 1
                    print("FAILED", rel, err)
                    continue
                for (g, fn), n in sorted(c.items()):
                    if g in info:
                        rows.append([g, info[g][0], info[g][1], rel, fn, n])
    finally:
        shutil.rmtree(work, ignore_errors=True)
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    rows.sort()
    with open(a.out, "w", newline="", encoding="utf-8") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["global", "addr", "taken", "tu", "function", "n"])
        w.writerows(rows)
    print("%d TUs (%d failed), %d globals the image does not take have their address taken in our source (%d rows) -> %s" % (
        len(srcs), failed, len({r[0] for r in rows}), len(rows), os.path.relpath(a.out, ROOT)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
