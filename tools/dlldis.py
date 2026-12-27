"""Disassemble a function of a harness DLL by map-symbol substring (esc606).

usage: python tools/dlldis.py <harness build dir | TU substring> <symbol-substring> [count]

The build dir is build/harness/<case>/ (holds case.dll + case.map); a bare TU substring such as `flow/crasheventtitle`
picks the first build/harness/src__* directory containing it. Prints up to three matching symbols, `count`
instructions each (default 60). Use it to read a stand-in's real convention: a stand-in that has no `// 0x`
address in the harness is in neither standinaudit.py's table nor harness.py's `conv` lines (flow/crasheventtitle's
Func_1E3D0 stand-in came out flag=AL, region=ECX, record on the stack against its comment).
"""
import os
import re
import struct
import sys

from capstone import Cs, CS_ARCH_X86, CS_MODE_32

BASE = 0x10000000


def find_dir(arg):
    if os.path.isfile(os.path.join(arg, "case.map")):
        return arg
    root = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "build", "harness")
    for name in sorted(os.listdir(root)):
        if name.startswith("src__") and arg.replace("/", "__") in name:
            return os.path.join(root, name)
    sys.exit("no harness build dir for %r" % arg)


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    d = find_dir(sys.argv[1])
    sub = sys.argv[2]
    n = int(sys.argv[3]) if len(sys.argv) > 3 else 60
    cands = []
    for line in open(os.path.join(d, "case.map"), errors="replace").read().splitlines():
        p = line.split()
        if len(p) >= 3 and sub in p[1] and re.fullmatch(r"[0-9a-fA-F]{8}", p[2]):
            cands.append((int(p[2], 16), p[1]))
    dll = open(os.path.join(d, "case.dll"), "rb").read()
    pe = struct.unpack_from("<I", dll, 0x3C)[0]
    nsec = struct.unpack_from("<H", dll, pe + 6)[0]
    opt = struct.unpack_from("<H", dll, pe + 20)[0]
    secs = []
    for i in range(nsec):
        vs, va, rs, rp = struct.unpack_from("<IIII", dll, pe + 24 + opt + i * 40 + 8)
        secs.append((va, vs, rp))
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    for va, name in cands[:3]:
        rva = va - BASE
        off = next((rp + rva - sva for sva, vs, rp in secs if sva <= rva < sva + vs), None)
        if off is None:
            continue
        print("==", name, hex(va))
        for k, ins in enumerate(md.disasm(dll[off:off + 8000], va)):
            if k >= n:
                break
            print("  %08x  %s %s" % (ins.address, ins.mnemonic, ins.op_str))
    if not cands:
        sys.exit("no symbol containing %r in %s" % (sub, d))


if __name__ == "__main__":
    main()
