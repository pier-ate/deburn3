"""List NONMATCHING functions that are candidates for rule R3f (esc45).

usage: python tools/r3fscan.py [--all]

R3f: when a function uses a parameter itself AND passes it to a callee that takes it directly in ESI/EDI/EBX, the
game receives it in EAX and copies it in the prologue (`push esi; mov esi,eax`). If our build receives it directly
in that register instead, the fault is usually the callee's convention in our build, not this function.

This scans the original XBE: for each NONMATCHING function in build/progress.json it looks at the first 8
instructions for a `mov esi|edi|ebx, eax` before any call. With build/progress/equiv.json it keeps only the ones
equiv.py rates "different (convention)" (unless --all), i.e. where our boundary also differs. Output: va, size, TU,
the copy instruction. Feed the list to a batch that fixes the callee stand-in/declaration conventions.
"""
import json
import os
import struct
import sys

import capstone

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from repo_paths import orig  # noqa: E402


def load_xbe():
    d = open(orig("default.xbe"), "rb").read()
    base = struct.unpack_from("<I", d, 0x104)[0]
    nsec, secha = struct.unpack_from("<II", d, 0x11C)
    secs = [struct.unpack_from("<IIIII", d, secha - base + i * 56)[1:] for i in range(nsec)]

    def read(va, n):
        for sva, vsz, raw, rsz in secs:
            if sva <= va < sva + rsz:
                o = raw + va - sva
                return d[o:o + min(n, sva + rsz - va)]
        return b""
    return read


def main():
    read = load_xbe()
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    conv = None
    ep = os.path.join(ROOT, "build", "progress", "equiv.json")
    if "--all" not in sys.argv and os.path.exists(ep):
        conv = {int(e["va"], 16) for l in json.load(open(ep)).values() for e in l
                if e.get("level") == "different" and e.get("reason") == "convention"}
    rows = []
    for tu, e in prog.items():
        for va_s, st in (e.get("results") or {}).items():
            if st == "MATCH":
                continue
            va = int(va_s, 16)
            if conv is not None and va not in conv:
                continue
            for i, ins in enumerate(md.disasm(read(va, 48), va)):
                if i >= 8 or ins.mnemonic in ("call", "jmp", "ret") or ins.mnemonic.startswith("j"):
                    break
                if ins.mnemonic == "mov" and ins.op_str in ("esi, eax", "edi, eax", "ebx, eax"):
                    rows.append((va, tu, f"{ins.mnemonic} {ins.op_str}"))
                    break
    for va, tu, what in sorted(rows):
        print(f"{va:#010x}  {tu:45s}  {what}")
    print(f"{len(rows)} candidates", file=sys.stderr)


if __name__ == "__main__":
    main()
