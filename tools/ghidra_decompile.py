"""Dump Ghidra's decompiler output for game functions, grouped by source file (TU).

usage: python tools/ghidra_decompile.py [--lo 0x11000 --hi 0x1CF05E] [--out build/decomp]

Writes build/decomp/<provisional_path>.c per TU (from config/tu_split.csv), each holding,
for every function in the TU in address order: a header comment (address, size, callers
with their call-site addresses) followed by Ghidra's pseudo-C. This lets subagents
work on decompilation without opening the single-process Ghidra project.
"""
import argparse
import csv
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from ghidra_env import ROOT, addr, open_program  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--lo", default="0x11000")
    ap.add_argument("--hi", default="0x1CF05E")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "decomp"))
    ap.add_argument("--timeout", type=int, default=60)
    a = ap.parse_args()
    lo, hi = int(a.lo, 16), int(a.hi, 16)
    tus = [r for r in csv.DictReader(open(os.path.join(ROOT, "config", "tu_split.csv"))) if int(r["n_funcs"] or 0)]
    spans = [(int(r["start_va"], 16), int(r["end_va"], 16), r["provisional_path"]) for r in tus]

    def tu_of(va):
        for s, e, p in spans:
            if s <= va < e:
                return p
        return "src/unassigned.cpp"

    with open_program() as (flat, program):
        from ghidra.app.decompiler import DecompInterface, DecompileOptions
        from ghidra.util.task import ConsoleTaskMonitor
        di = DecompInterface()
        di.setOptions(DecompileOptions())
        di.openProgram(program)
        fm = program.getFunctionManager()
        mon = ConsoleTaskMonitor()
        by_tu = {}
        n = fails = 0
        for f in fm.getFunctions(True):
            va = f.getEntryPoint().getOffset()
            if not lo <= va < hi:
                continue
            callers = []
            for ref in program.getReferenceManager().getReferencesTo(f.getEntryPoint()):
                if ref.getReferenceType().isCall():
                    callers.append(ref.getFromAddress().getOffset())
            res = di.decompileFunction(f, a.timeout, mon)
            if res is not None and res.decompileCompleted():
                code = res.getDecompiledFunction().getC()
            else:
                fails += 1
                code = f"/* decompilation failed: {res.getErrorMessage() if res else 'no result'} */\n"
            hdr = (f"/* ==== {f.getName()} @ {va:#010x}  size {f.getBody().getNumAddresses():#x}"
                   f"  callers {len(callers)}: {', '.join(hex(c) for c in sorted(callers)[:12])}"
                   f"{' ...' if len(callers) > 12 else ''} ==== */\n")
            by_tu.setdefault(tu_of(va), []).append((va, hdr + code))
            n += 1
            if n % 500 == 0:
                print(f"  {n} functions...", flush=True)
        for path, items in by_tu.items():
            out = os.path.join(a.out, path.replace("src/", "", 1)).replace(".cpp", ".c")
            os.makedirs(os.path.dirname(out), exist_ok=True)
            with open(out, "w", encoding="utf-8", newline="\n") as fh:
                fh.write(f"/* Ghidra pseudo-C for TU {path} (reference only; not source) */\n\n")
                for _, text in sorted(items):
                    fh.write(text + "\n")
        print(f"decompiled {n} functions into {len(by_tu)} files under {a.out}; {fails} failed")


if __name__ == "__main__":
    main()
