"""Find false function starts in the vetted start list, mechanically.

usage: python tools/falsestarts.py [--remove]   (--remove drops only the mid-instruction ones)

Batch agents kept finding starts that sit mid-function or mid-instruction, one per batch. Such a start
truncates the previous function in the harness, so it can never match. This checks every start in
config/function_starts_vtable_agent.csv that lies in the game code range:

  The address is flagged when nothing references it (no direct call/jmp target, no 32-bit pointer to it
  anywhere in the image: vtables, tables, push imm) AND the previous function's real extent, computed
  with the harness's flow-following disassembly (branches, jump tables, tail calls), runs past it:
    mid-instruction         the extent steps over the address;
    inside prev (boundary)  an instruction starts there, but it is inside the previous function.

Platform-neutral apart from the XBE reader and the x86 decoder.
"""
import os
import struct
import sys

import capstone

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
CSV = os.path.join(ROOT, "config", "function_starts_vtable_agent.csv")
GAME = (0x11000, 0x1CF05E)
TERM = {"ret", "retf", "jmp", "int3", "nop", "hlt"}


def main():
    x = Xbe(repo_paths.orig("default.xbe"))
    lines = open(CSV).read().splitlines()
    starts = sorted(int(l, 16) for l in lines[1:] if l.strip())
    game = [s for s in starts if GAME[0] <= s < GAME[1]]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = False

    # references: direct branch targets in .text, and any dword equal to the address anywhere
    text = x.section("." + "text") if hasattr(x, "section") else None
    tva = text["va"]
    tb = x.section_bytes(".text")
    targets = set()
    for ins in md.disasm(tb, tva):
        if ins.mnemonic in ("call", "jmp") or ins.mnemonic.startswith("j"):
            op = ins.op_str
            if op.startswith("0x"):
                try:
                    targets.add(int(op, 16))
                except ValueError:
                    pass
    dwords = set()
    for s in x.sections:
        b = x.d[s["raw"]:s["raw"] + s["rsize"]]
        for o in range(0, len(b) - 3):
            v = struct.unpack_from("<I", b, o)[0]
            if GAME[0] <= v < GAME[1]:
                dwords.add(v)

    import harness
    bad = []
    for i, (prev, cur) in enumerate(zip(game, game[1:])):
        if cur in targets or cur in dwords:
            continue                        # referenced: a real entry point
        nxt = game[i + 2] if i + 2 < len(game) else GAME[1]
        # the previous function's real extent (follows branches and jump tables), ignoring cur as a bound
        ins = harness.func_insns(x.read_va(prev, min(nxt - prev + 64, 0x4000)), prev, nxt)
        if not ins:
            continue
        last = ins[-1]
        end = last.address + last.size
        if end <= cur:
            continue                        # prev ends at or before cur: cur can be real
        inside = any(k.address == cur for k in ins)
        if inside:
            # int3 padding that no instruction of prev covers sits right before cur: prev ended there and only
            # reaches cur by a tail jump, so cur is a real function (0x932B0, 0x19BF30: `ret; int3...`, then
            # called/jumped to). The linear .text pass above misses some real call sites after data, so this
            # padding test is what catches them. Ghidra's mid-instruction artefacts also follow a 0xCC byte, but
            # theirs is part of an instruction (push 0x3ecccccd), which `covered` rules out.
            covered = set()
            for k in ins:
                if k.mnemonic != "int3":    # the decoder walks padding as int3 instructions; that's not code
                    covered.update(range(k.address, k.address + k.size))
            if x.read_va(cur - 1, 1) == b"\xcc" and (cur - 1) not in covered:
                continue
        bad.append((cur, "inside prev (boundary)" if inside else "mid-instruction", prev))

    for va, why, prev in bad:
        print(f"0x{va:08x}  {why:28}  (inside the function starting 0x{prev:08x})")
    print(f"\n{len(bad)} suspect starts of {len(game)} in the game range", file=sys.stderr)
    if "--remove" in sys.argv and bad:
        # only the unambiguous category: "inside prev (boundary)" can be a shared tail that prev
        # jumps into, so those are reported for review, not removed
        drop = {v for v, why, _ in bad if why == "mid-instruction"}
        keep = [lines[0]] + [l for l in lines[1:] if not l.strip() or int(l, 16) not in drop]
        open(CSV, "w").write("\n".join(keep) + "\n")
        print(f"removed {len(drop)} from {os.path.relpath(CSV, ROOT)}", file=sys.stderr)


if __name__ == "__main__":
    main()
