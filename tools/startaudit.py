"""Classify suspect function starts: is each VA a real function entry or a false start?

usage: python tools/startaudit.py [--file list.txt] [--unattempted] [--emit-not-functions]

For each VA (from --file, one 0x<va> per line, or with --unattempted the progress map's unattempted functions that
are not in the work queue), it reports:
  mid-ins   the VA falls inside an instruction when the bytes are disassembled linearly from the previous function
            start in build/map/functions.csv: not a function start (Ghidra artefact);
  ptr       on an instruction boundary and the VA appears as a dword somewhere in the XBE (vtable/callback): real;
  called    on a boundary and the target of a direct call/jmp: real;
  boundary  on a boundary, never referenced: unclear (dead code, or the tail of the previous function).
--emit-not-functions prints the mid-ins ones in config/not_functions.txt form (address, then the evidence).
"""
import bisect
import csv
import json
import os
import struct
import sys

import capstone

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from repo_paths import orig  # noqa: E402

xbe = open(orig("default.xbe"), "rb").read()
base = struct.unpack_from("<I", xbe, 0x104)[0]
nsec, secha = struct.unpack_from("<II", xbe, 0x11C)
secs = [struct.unpack_from("<IIIII", xbe, secha - base + i * 56)[1:] for i in range(nsec)]
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def off(va):
    for sva, vsz, raw, rsz in secs:
        if sva <= va < sva + rsz:
            return raw + va - sva
    return None


fns = sorted((int(r["va"], 16), int(r["size"])) for r in csv.DictReader(open(os.path.join(ROOT, "build", "map", "functions.csv"))))
starts = [s for s, _ in fns]

# direct call/jmp targets in .text
sva, vsz, raw, rsz = secs[0]
text = xbe[raw:raw + rsz]
called = set()
for i in range(len(text) - 5):
    if text[i] in (0xE8, 0xE9):
        called.add(sva + i + 5 + struct.unpack_from("<i", text, i + 1)[0])


def classify(va):
    i = bisect.bisect_left(starts, va) - 1
    if i < 0:
        return "boundary", ""
    prev = starts[i]
    o = off(prev)
    covering = None
    for ins in md.disasm(xbe[o:o + (va - prev) + 16], prev):
        if ins.address == va:
            break
        if ins.address < va < ins.address + ins.size:
            covering = ins
            break
        if ins.address > va:
            break
    if covering is not None:
        return "mid-ins", f"inside `{covering.mnemonic} {covering.op_str}` at {covering.address:#x}"
    if va in called:
        return "called", ""
    if struct.pack("<I", va) in xbe:
        return "ptr", ""
    return "boundary", ""


def unattempted():
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import progressmap
    d, game, _, _ = progressmap.load_data()
    status, _, _ = progressmap.classify(d, game)
    return sorted(va for va, s in status.items() if s == "unattempted")


def main():
    if "--file" in sys.argv:
        vas = [int(l.split()[0], 16) for l in open(sys.argv[sys.argv.index("--file") + 1]) if l.strip() and not l.startswith("#")]
    else:
        vas = unattempted()
    known = {int(l.split()[0], 16) for l in open(os.path.join(ROOT, "config", "not_functions.txt")) if l.strip() and not l.startswith("#")}
    out = []
    for va in vas:
        if va in known:
            continue
        k, why = classify(va)
        out.append((va, k, why))
    if "--emit-not-functions" in sys.argv:
        for va, k, why in out:
            if k == "mid-ins":
                print(f"0x{va:08X}  no callers, starts mid-instruction: {why} (tools/startaudit.py)")
        return
    for va, k, why in out:
        print(f"{va:#010x}  {k:8s}  {why}")
    from collections import Counter
    print(Counter(k for _, k, _ in out), file=sys.stderr)


if __name__ == "__main__":
    main()
