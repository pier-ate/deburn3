"""Rank undecompiled functions by how many whole-program losses they would help: the "hot absent neighbours".

usage: python tools/hotlist.py [-n 30] [--vas]

A function that matches in its own harness (build/progress.json) but not in the whole-program link
(build/ltcgfull/ltcgfull.json) is usually missing context: a direct caller or callee that isn't decompiled yet
(docs/research/ltcgfull-gap.md: 85% of the gap). This counts, for every undecompiled game function, how many such
lost functions it borders in the original's direct call graph (cached in build/callgraph.json), and prints the
ranking. --vas prints a comma-separated VA list for `VAS=... tools/mkbatch.py`.
"""
import argparse
import collections
import json
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
import capstone  # noqa: E402
import harness  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
GAME = (0x11000, 0x1CF05E)


def callgraph():
    path = os.path.join(ROOT, "build", "callgraph.json")
    if os.path.exists(path):
        return {int(k): set(v) for k, v in json.load(open(path)).items()}
    orig = Xbe(repo_paths.orig("default.xbe"))
    starts = [s for s in harness.original_function_starts() if GAME[0] <= s < GAME[1]]
    callees = {}
    for i, s in enumerate(starts):
        e = starts[i + 1] if i + 1 < len(starts) else GAME[1]
        out = set()
        for ins in harness.func_insns(orig.read_va(s, min(0x4000, e - s + 64)), s, e):
            if ins.mnemonic in ("call", "jmp") and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
                t = ins.operands[0].imm
                if GAME[0] <= t < GAME[1] and not s <= t < e:
                    out.add(t)
        callees[s] = out
    json.dump({k: sorted(v) for k, v in callees.items()}, open(path, "w"))
    return callees


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-n", type=int, default=30)
    ap.add_argument("--vas", action="store_true")
    a = ap.parse_args()
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    harness_ok = {int(v, 16) for f in prog.values() for v, r in f["results"].items() if r == "MATCH"}
    annotated = {int(v, 16) for f in prog.values() for v in f["results"]}
    whole = json.load(open(os.path.join(ROOT, "build", "ltcgfull", "ltcgfull.json")))["files"]
    whole_ok = {int(v, 16) for f in whole.values() for v, r in f.items() if r == "MATCH"}
    lost = harness_ok - whole_ok
    callees = callgraph()
    callers = collections.defaultdict(set)
    for f, cs in callees.items():
        for c in cs:
            callers[c].add(f)
    score = collections.Counter()
    for f in lost:
        for n in callees.get(f, set()) | callers.get(f, set()):
            if n not in annotated:
                score[n] += 1
    top = score.most_common(a.n)
    if a.vas:
        print(",".join(f"{v:#x}" for v, _ in top))
        return
    print(f"{len(lost)} functions match in their harness but not in the whole-program link; "
          f"{len(score)} undecompiled neighbours")
    sizes = {}
    fcsv = repo_paths.build_map("functions.csv")
    if os.path.exists(fcsv):
        import csv
        sizes = {int(r["va"], 16): int(r["size"]) for r in csv.DictReader(open(fcsv))}
    for v, c in top:
        print(f"  {v:#08x}  borders {c:3} lost  size {sizes.get(v, 0):#6x}")


if __name__ == "__main__":
    main()
