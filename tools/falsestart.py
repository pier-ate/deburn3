"""Candidate false function starts in the game range: a start that the previous function's code falls into (its
last instruction before the start is not ret/jmp/int3/nop), that is no call/jmp rel32 target and that no absolute
pointer anywhere in the XBE names. 2026-10-15: 14 such starts (all right after an SSE `..., xmm4` instruction) were
tails of the function before and were dropped from config/function_starts_vtable_agent.csv (docs/research/
supervisor.md). Conservative: a tail that the parent jumps into (0x93500 inside 0x932B0) is not flagged.
usage: python tools/falsestart.py"""
import glob
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
import capstone  # noqa: E402
import harness  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
GAME = (0x11000, 0x1CF05E)


def main():
    x = Xbe(repo_paths.orig("default.xbe"))
    starts = [s for s in harness.original_function_starts() if GAME[0] <= s < GAME[1]]
    text = x.read_va(0x11000, 0x2CC200 - 0x11000)
    blob = open(repo_paths.orig("default.xbe"), "rb").read()
    targets = {0x11000 + i + 5 + struct.unpack_from("<i", text, i + 1)[0]
               for i in range(len(text) - 5) if text[i] in (0xE8, 0xE9)}
    ptrs = {v for v in (struct.unpack_from("<I", blob, i)[0] for i in range(len(blob) - 3)) if GAME[0] <= v < GAME[1]}
    attempted = {}
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        for m in re.finditer(r"//\s*FUNCTION:\s*0x([0-9a-fA-F]+)([^\n]*)",
                             open(f, encoding="utf-8", errors="replace").read()):
            attempted[int(m.group(1), 16)] = "NONMATCHING" not in m.group(2)
    label = lambda v: {True: "MATCH", False: "NONMATCHING"}.get(attempted.get(v), "unattempted")
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    for prev, s in zip(starts, starts[1:]):
        if s in targets or s in ptrs:
            continue
        last, end = None, prev
        for ins in md.disasm(x.read_va(prev, s - prev), prev):
            last, end = ins, ins.address + ins.size
        if last is None or end != s or last.mnemonic.startswith(("ret", "jmp", "int3", "nop")):
            continue
        print(f"{s:#08x} prev {prev:#08x} [{label(prev)}] last '{last.mnemonic} {last.op_str}' -> {label(s)}")


if __name__ == "__main__":
    main()
