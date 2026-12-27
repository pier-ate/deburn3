"""constdiff.py (esc349, promoted in esc360): which constants a commit changed in each function body it touched.

For every src/**/*.cpp a commit changed, each `// FUNCTION: 0x<va>` body with a line inside a diff hunk is compared
with the same body in the commit's parent, as multisets of constants:
  FLOAT  float literals (rounded to f32, then 5 decimals) and g_k<addr> pool reads (the value at <addr> in the XBE);
  INT    integer literals > 1 (decimal or hex; the digits of float literals are removed first).
Comments are stripped. A body whose text changed but whose constants did not prints `same-consts`.

Use it after an import or a big rewrite (esc349: the decompdecomp import commits) to find a dropped or changed
constant: a float the old body had and the new one lost is the first thing to check when a function got worse.
It reads git history only (`git show <rev>:<file>`, `git show -U0 <rev>`), never the work tree or any build.

usage:
    python tools/constdiff.py <rev> [<rev> ...]           # e.g. ec53a703 cc2987a5
    python tools/constdiff.py --revs-file commits.txt      # one `<sha> [label]` per line (esc349's commits.txt)
    python tools/constdiff.py <rev> --va 0x169D70 --changed-only
Prints `va  tu  label  FLOAT old-only [...] new-only [...]  INT old-only [...] new-only [...]` (or same-consts).
"""
import argparse
import os
import re
import struct
import subprocess
import sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import constalias  # noqa: E402
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
ANN = re.compile(r"^\s*//\s*FUNCTION:\s*0x([0-9A-Fa-f]+)", re.M)
HUNK = re.compile(r"^@@ -\d+(?:,\d+)? \+(\d+)(?:,(\d+))? @@", re.M)
FLOAT_LIT = re.compile(r"(?<![\w.])(\d+\.\d*(?:[eE][-+]?\d+)?|\.\d+(?:[eE][-+]?\d+)?|\d+[eE][-+]?\d+)[fF]?")
POOL = re.compile(r"\bg_k([0-9A-Fa-f]{6})\b")
INT_LIT = re.compile(r"(?<![\w.])(0x[0-9A-Fa-f]+|\d+)(?![\w.])")


def strip_comments(s):
    s = re.sub(r"/\*.*?\*/", " ", s, flags=re.S)
    return re.sub(r"//[^\n]*", " ", s)


def body(text, va):
    """The comment-stripped text from va's FUNCTION annotation to the next one (None if va isn't annotated)."""
    ms = list(ANN.finditer(text))
    for i, m in enumerate(ms):
        if int(m.group(1), 16) == va:
            end = ms[i + 1].start() if i + 1 < len(ms) else len(text)
            return strip_comments(text[m.start():end])
    return None


def f32(v):
    return struct.unpack("<f", struct.pack("<f", v))[0]


def consts(s, pool_value=None):
    """(float Counter, int Counter) of a comment-stripped body. pool_value(addr) -> float or None for g_k<addr>."""
    fl, it = Counter(), Counter()
    for m in FLOAT_LIT.finditer(s):
        fl[round(f32(float(m.group(1))), 5)] += 1
    for m in POOL.finditer(s):
        v = pool_value(int(m.group(1), 16)) if pool_value else None
        if v is not None:
            fl[round(v, 5)] += 1
    s2 = POOL.sub(" ", FLOAT_LIT.sub(" ", s))
    for m in INT_LIT.finditer(s2):
        v = int(m.group(1), 0)
        if v > 1:
            it[v] += 1
    return fl, it


def changed_functions(new_text, diff):
    """VAs whose body (annotation line up to the next annotation) holds a line added/changed in the -U0 diff."""
    owner, cur = {}, None
    for i, line in enumerate(new_text.splitlines(), 1):
        a = ANN.match(line)
        if a:
            cur = int(a.group(1), 16)
        owner[i] = cur
    out = []
    for h in HUNK.finditer(diff):
        start, n = int(h.group(1)), int(h.group(2) or 1)
        for ln in range(start, start + max(n, 1)):   # n == 0: a pure deletion after line `start`
            va = owner.get(ln)
            if va is not None and va not in out:
                out.append(va)
    return out


def git(*args):
    return subprocess.run(["git", *args], capture_output=True, text=True, encoding="utf-8", errors="replace",
                          cwd=ROOT).stdout


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("revs", nargs="*")
    ap.add_argument("--revs-file", help="one `<sha> [label]` per line")
    ap.add_argument("--va", nargs="*", default=[], help="only these function VAs")
    ap.add_argument("--changed-only", action="store_true", help="omit same-consts rows")
    a = ap.parse_args()
    revs = [(r, r) for r in a.revs]
    if a.revs_file:
        for line in open(a.revs_file, encoding="utf-8"):
            p = line.split()
            if p:
                revs.append((p[0], p[1] if len(p) > 1 else p[0]))
    if not revs:
        ap.error("give at least one revision")
    want = {int(v, 16) for v in a.va}

    from xbe import Xbe
    from xbedata import read
    x = Xbe(repo_paths.orig("default.xbe"))

    def pool_value(addr):
        try:
            b, _ = read(x, addr, 4)
        except SystemExit:
            return None
        return struct.unpack("<f", b)[0]

    cache = {}

    def show(rev, f):
        if (rev, f) not in cache:
            cache[rev, f] = constalias.expand(git("show", "%s:%s" % (rev, f)))      # kDegToRad -> g_k3A1248 (today's names)
        return cache[rev, f]

    for sha, label in revs:
        files = [f for f in git("show", "--name-only", "--format=", sha).splitlines()
                 if f.startswith("src/") and f.endswith(".cpp")]
        for f in files:
            new_text = show(sha, f)
            for va in changed_functions(new_text, git("show", "-U0", "--format=", sha, "--", f)):
                if want and va not in want:
                    continue
                nb, ob = body(new_text, va), body(show(sha + "^", f), va)
                if nb is None or ob is None or re.sub(r"\s+", "", nb) == re.sub(r"\s+", "", ob):
                    continue
                (fo, io), (fn, inn) = consts(ob, pool_value), consts(nb, pool_value)
                tu = f[4:-4]
                if set(fo) ^ set(fn) or set(io) ^ set(inn):
                    print("0x%X\t%s\t%s\tFLOAT old-only %s new-only %s\tINT old-only %s new-only %s" % (
                        va, tu, label, sorted(set(fo) - set(fn)), sorted(set(fn) - set(fo)),
                        [hex(v) for v in sorted(set(io) - set(inn))], [hex(v) for v in sorted(set(inn) - set(io))]))
                elif not a.changed_only:
                    print("0x%X\t%s\t%s\tsame-consts" % (va, tu, label))


if __name__ == "__main__":
    main()
