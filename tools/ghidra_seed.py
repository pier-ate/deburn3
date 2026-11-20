"""Add functions and names that auto-analysis misses, then let Ghidra re-analyse.

usage: python tools/ghidra_seed.py

1. Pointer-reached functions: every dword in .rdata/.data that points into
   .text at a plausible function start (16-byte aligned, or preceded by
   int3/nop/ret padding) gets a function. This recovers virtual methods,
   callbacks and the .CRT$XCU dynamic initialisers.
2. Extra seeds from config/seeds.csv (address,note).
3. Library names: build/map/libhits.csv (from tools/libmatch.py --symbols)
   entries that occur exactly once are applied as names, unless the
   function already has a non-default name.
4. Names from config/symbols.csv (confidence other than 'guess').
"""
import csv
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
from ghidra_env import ROOT, addr, open_program  # noqa: E402
from xbe import Xbe  # noqa: E402

PAD = (0xCC, 0x90, 0xC3)


def pointer_targets(x):
    text = x.section(".text")
    lo, hi = text["va"], text["va"] + text["rsize"]
    out = set()
    for sec in (".rdata", ".data"):
        b = x.section_bytes(sec)
        for o in range(0, len(b) - 3, 4):
            v = struct.unpack_from("<I", b, o)[0]
            if not lo <= v < hi:
                continue
            prev = x.read_va(v - 1, 1)[0]
            if v % 16 == 0 or prev in PAD or (v >= 2 and x.read_va(v - 3, 3)[0] == 0xC2):  # also after 'ret imm16'
                out.add(v)
    return out


def main():
    x = Xbe(repo_paths.orig("default.xbe"))
    seeds = pointer_targets(x)
    seeds_csv = os.path.join(ROOT, "config", "seeds.csv")
    if os.path.exists(seeds_csv):
        seeds |= {int(r["address"], 16) for r in csv.DictReader(open(seeds_csv))}
    print(f"{len(seeds)} candidate function starts from data pointers and seeds")

    names = {}
    hits = repo_paths.build_map("libhits.csv")
    if os.path.exists(hits):
        for r in csv.DictReader(open(hits)):
            if r["occurrences"] == "1":
                names[int(r["address"], 16)] = r["symbol"]
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"))):
        if r["kind"] == "func" and r["confidence"] != "guess":
            names[int(r["address"], 16)] = r["name"]

    with open_program() as (flat, program):
        from ghidra.app.cmd.disassemble import DisassembleCommand
        from ghidra.app.cmd.function import CreateFunctionCmd
        from ghidra.program.model.symbol import SourceType
        from ghidra.util.task import TaskMonitor
        fm = program.getFunctionManager()
        listing = program.getListing()
        tx = program.startTransaction("seed functions")
        created = renamed = 0
        try:
            for va in sorted(seeds):
                a = addr(program, va)
                if fm.getFunctionAt(a):
                    continue
                if listing.getInstructionAt(a) is None:
                    if listing.getDefinedDataContaining(a) is not None:
                        continue
                    DisassembleCommand(a, None, True).applyTo(program, TaskMonitor.DUMMY)
                if listing.getInstructionAt(a) is None:
                    continue
                if fm.getFunctionContaining(a) is not None:
                    continue  # inside another function: likely a jump target, not a start
                if CreateFunctionCmd(a).applyTo(program, TaskMonitor.DUMMY):
                    created += 1
            st = program.getSymbolTable()
            for va, name in names.items():
                f = fm.getFunctionAt(addr(program, va))
                if f is None or f.getSymbol().getSource() != SourceType.DEFAULT:
                    continue
                safe = "".join(c if c.isalnum() or c in "_?@$:" else "_" for c in name)
                try:
                    f.setName(safe, SourceType.IMPORTED)
                    renamed += 1
                except Exception as e:  # duplicate names etc.
                    print(f"  could not name {va:#x} {safe}: {e}")
        finally:
            program.endTransaction(tx, True)
        print(f"created {created} functions, named {renamed}")
        from ghidra.app.plugin.core.analysis import AutoAnalysisManager
        tx = program.startTransaction("re-analyse")
        try:
            mgr = AutoAnalysisManager.getAnalysisManager(program)
            mgr.reAnalyzeAll(None)
            mgr.startAnalysis(TaskMonitor.DUMMY)
        finally:
            program.endTransaction(tx, True)
        print("re-analysis done;", fm.getFunctionCount(), "functions")


if __name__ == "__main__":
    main()
