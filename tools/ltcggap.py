"""Where harness matches are lost in the whole-program link: per file and per subsystem.

usage: python tools/ltcggap.py [--progress build/progress_full.log] [--ltcg build/ltcgfull.log] [-n 20]

Compares a full tools/progress.py log (per-function harness) with a tools/ltcgfull.py log (all of src/ linked
together with LTCG). A function that matches in its harness but not in the whole-program link has a cross-file
problem: a stand-in that differs from the real callee, a caller that doesn't exist in the harness, inlining
budget, or an unresolved external (ltcgfull links with /FORCE).
"""
import argparse
import collections
import re


def load(path, rx):
    d = {}
    for line in open(path, encoding="utf-8", errors="replace"):
        m = re.match(rx, line)
        if m:
            k = m.group(1).replace(chr(92), "/")
            k = k[4:] if k.startswith("src/") else k
            d[k] = (int(m.group(2)), int(m.group(3)))
    return d


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--progress", default="build/progress_full.log")
    ap.add_argument("--ltcg", default="build/ltcgfull.log")
    ap.add_argument("-n", type=int, default=20)
    a = ap.parse_args()
    h = load(a.progress, r"(\S+\.cpp)\s+(\d+)/(\d+)\s+matched")
    w = load(a.ltcg, r"(\S+\.cpp)\s+(\d+)/(\d+)\s+match in whole")
    th, tw = sum(v[0] for v in h.values()), sum(w.get(k, (0, 0))[0] for k in h)
    print(f"harness {th} matched; whole-program {tw} of those files' functions ({100 * tw / max(th, 1):.0f}%)")
    gap = sorted(((h[k][0] - w.get(k, (0, 0))[0], k) for k in h), reverse=True)
    for g, k in gap[:a.n]:
        print(f"  {g:4} lost  {k:48} harness {h[k][0]:3}  whole {w.get(k, (0, 0))[0]:3}")
    sh, sw = collections.Counter(), collections.Counter()
    for k in h:
        s = k.split("/")[0]
        sh[s] += h[k][0]
        sw[s] += w.get(k, (0, 0))[0]
    print("by subsystem (whole/harness): " + ", ".join(f"{s} {sw[s]}/{sh[s]}" for s in sorted(sh, key=lambda s: -sh[s])))
    zero = sorted(k for k in h if h[k][0] and not w.get(k, (0, 0))[0])
    print(f"{len(zero)} files with harness matches but none in the whole-program link")


if __name__ == "__main__":
    main()
