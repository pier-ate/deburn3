"""Make Ghidra's function list in the LTCG regions match a vetted function-start set.

usage: python tools/ghidra_fixstarts.py [config/function_starts_vtable_agent.csv]

Within game, RenderWare and initialiser code (the 16-byte-aligned LTCG regions,
where the start set was rebuilt from alignment, padding, call targets and
vtable slots):
  1. delete Ghidra functions whose entry isn't in the set (fragments split at
     branch targets or loop heads, and false starts);
  2. create a function at every start in the set that lacks one;
  3. recompute every function body there, so parents absorb deleted fragments;
then re-run auto-analysis. Library regions are left alone.
"""
import csv
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from ghidra_env import ROOT, addr, open_program  # noqa: E402

REGIONS = [(0x11000, 0x1CF05E), (0x1D7030, 0x20F9AE), (0x257580, 0x2CC200)]


def inside(va):
    return any(lo <= va < hi for lo, hi in REGIONS)


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "config", "function_starts_vtable_agent.csv")
    starts = {int(r["va"], 16) for r in csv.DictReader(open(path))}
    starts = {s for s in starts if inside(s)}
    with open_program() as (flat, program):
        from ghidra.app.cmd.disassemble import DisassembleCommand
        from ghidra.app.cmd.function import CreateFunctionCmd
        from ghidra.app.plugin.core.analysis import AutoAnalysisManager
        from ghidra.util.task import TaskMonitor
        fm = program.getFunctionManager()
        listing = program.getListing()
        tx = program.startTransaction("fix function starts")
        deleted = created = fixed = 0
        try:
            for f in list(fm.getFunctions(True)):
                va = f.getEntryPoint().getOffset()
                if inside(va) and va not in starts:
                    fm.removeFunction(f.getEntryPoint())
                    deleted += 1
            for va in sorted(starts):
                a = addr(program, va)
                if fm.getFunctionAt(a):
                    continue
                parent = fm.getFunctionContaining(a)
                pe = parent.getEntryPoint() if parent is not None else None
                if pe is not None:
                    fm.removeFunction(pe)  # child first, then the parent, whose body then stops at the child
                if listing.getInstructionAt(a) is None:
                    DisassembleCommand(a, None, True).applyTo(program, TaskMonitor.DUMMY)
                if CreateFunctionCmd(a).applyTo(program, TaskMonitor.DUMMY):
                    created += 1
                if pe is not None:
                    CreateFunctionCmd(pe).applyTo(program, TaskMonitor.DUMMY)
            # Repair starts still lacking a function: Ghidra put a false data pointer over the code, or
            # disassembled the area at a wrong byte offset (overlapping instructions). Clear up to the
            # next vetted start, disassemble at the real entry, create it, and re-create the parent.
            ordered = sorted(starts)
            repaired = 0
            for i, va in enumerate(ordered):
                a = addr(program, va)
                if fm.getFunctionAt(a):
                    continue
                parent = fm.getFunctionContaining(a)
                pe = parent.getEntryPoint() if parent is not None else None
                if pe is not None:
                    fm.removeFunction(pe)
                cu = listing.getCodeUnitContaining(a)
                lo = cu.getMinAddress() if cu is not None else a
                nxt = ordered[i + 1] if i + 1 < len(ordered) else va + 0x10
                listing.clearCodeUnits(lo, addr(program, nxt - 1), False)
                DisassembleCommand(a, None, True).applyTo(program, TaskMonitor.DUMMY)
                if lo != a:
                    DisassembleCommand(lo, None, True).applyTo(program, TaskMonitor.DUMMY)
                if CreateFunctionCmd(a).applyTo(program, TaskMonitor.DUMMY):
                    repaired += 1
                if pe is not None:
                    CreateFunctionCmd(pe).applyTo(program, TaskMonitor.DUMMY)
            print(f"repaired {repaired}")
            for va in sorted(starts):
                f = fm.getFunctionAt(addr(program, va))
                if f is not None and CreateFunctionCmd.fixupFunctionBody(program, f, TaskMonitor.DUMMY):
                    fixed += 1
        finally:
            program.endTransaction(tx, True)
        print(f"deleted {deleted}, created {created}, bodies recomputed {fixed}")
        tx = program.startTransaction("re-analyse")
        try:
            mgr = AutoAnalysisManager.getAnalysisManager(program)
            mgr.reAnalyzeAll(None)
            mgr.startAnalysis(TaskMonitor.DUMMY)
        finally:
            program.endTransaction(tx, True)
        missing = [s for s in starts if fm.getFunctionAt(addr(program, s)) is None]
        print(f"after re-analysis: {fm.getFunctionCount()} functions; {len(missing)} vetted starts without a function",
              [hex(m) for m in sorted(missing)[:10]])


if __name__ == "__main__":
    main()
