"""Finds what differs first: plays a scene with the 32-bit and the 64-bit build, writes the game's memory (0x3B2360..0x759000) at given steps
and lists the variables that differ in a dump and were equal in the one before.

usage: python port/x64/dumpdiff.py SCENE "SCRIPT LINE" STEP [STEP ..] [--all N] [--a EXE]
SCRIPT LINE: the (last) line of the expanded scene script before which the dumps go; STEP: g_frameCount (compare.py prints it as `steps`).
"""
import bisect
import concurrent.futures
import csv
import os
import struct
import sys

import compare

LOW, HIGH = 0x3B2360, 0x759000
porttest = compare.porttest


def names():
    with open(os.path.join(compare.ROOT, "config", "symbols.csv"), encoding="utf-8") as f:
        rows = sorted((int(r["address"], 16), r["name"]) for r in csv.DictReader(f) if r["kind"] != "func")
    return [r[0] for r in rows], [r[1] for r in rows]


def run(scene, line, steps, exes):
    cfg = porttest.load_config()
    s = [s for s in cfg["scene"] if s["name"] == scene][0]
    lines = porttest.expand_script(s["script"], cfg["macros"])
    at = max(i for i, x in enumerate(lines) if x.split("#")[0].strip() == line)
    extra = [y for n in steps for y in (f"wait steps>={n}", f"dump {n}")]
    s["script"] = "\n".join(lines[:at] + extra + lines[at:])
    porttest.load_config = lambda: cfg
    dirs = {k: os.path.join(compare.ROOT, "build", "port64", "dump", k) for k in exes}
    with concurrent.futures.ThreadPoolExecutor(2) as ex:
        for k, r in [(k, ex.submit(compare.play, scene, e, dirs[k], "1", 100, {})) for k, e in exes.items()]:
            print(k, r.result()["status"], r.result()["seconds"], "s")
    return dirs


def main():
    args, limit = sys.argv[1:], 60
    exes = {"a": compare.newest32(), "b": os.path.join(compare.ROOT, "build", "port64", "deburn3_x64.exe")}
    for o in ("--all", "--a"):
        if o in args:
            i = args.index(o)
            if o == "--all":
                limit = int(args[i + 1])
            else:
                exes["a"] = os.path.abspath(args[i + 1])
            del args[i:i + 2]
    steps = [int(x) for x in args[2:]]
    dirs = run(args[0], args[1], steps, exes)
    vas, syms = names()
    n = (HIGH - LOW) // 4
    before = None
    for st in steps:
        a, b = (struct.unpack(f"<{n}I", open(os.path.join(dirs[k], f"dump_{st}.bin"), "rb").read()[:n * 4]) for k in "ab")
        diff = {i for i in range(n) if a[i] != b[i]}
        new = sorted(diff - before) if before is not None else []
        print(f"step {st}: {len(diff)} of {n} dwords differ, {len(new)} new")
        for i in new[:limit]:
            va = LOW + i * 4
            j = bisect.bisect_right(vas, va) - 1
            fa, fb = (struct.unpack("<f", struct.pack("<I", x[i]))[0] for x in (a, b))
            print(f"  {va:08X} {syms[j]}+{va - vas[j]:#x}: {a[i]:08X} {b[i]:08X}  {fa:.9g} {fb:.9g}")
        before = diff


if __name__ == "__main__":
    main()
