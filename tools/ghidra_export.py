"""Export function and reference data from the analysed Ghidra project.

usage: python tools/ghidra_export.py [outdir]   (default build/map)

Writes:
  functions.csv   va, size, name, source (user/analysis/imported/default), section, n_callers, n_callees, thunk
  calls.csv       caller_va, callee_va, call_site_va
  datarefs.csv    func_va, target_va, target_section, ref_type
"""
import csv
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from ghidra_env import ROOT, open_program  # noqa: E402


def main():
    outdir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "build", "map")
    os.makedirs(outdir, exist_ok=True)
    with open_program() as (flat, program):
        from ghidra.program.model.symbol import SourceType  # noqa: F401  (needs a started JVM)
        mem = program.getMemory()
        fm = program.getFunctionManager()
        rm = program.getReferenceManager()
        listing = program.getListing()

        def block(a):
            b = mem.getBlock(a)
            return b.getName() if b else "?"

        funcs = list(fm.getFunctions(True))
        with open(os.path.join(outdir, "functions.csv"), "w", newline="") as f_out, \
             open(os.path.join(outdir, "calls.csv"), "w", newline="") as c_out, \
             open(os.path.join(outdir, "datarefs.csv"), "w", newline="") as d_out:
            fw, cw, dw = csv.writer(f_out), csv.writer(c_out), csv.writer(d_out)
            fw.writerow(["va", "size", "name", "source", "section", "n_callers", "n_callees", "thunk"])
            cw.writerow(["caller_va", "callee_va", "site_va"])
            dw.writerow(["func_va", "target_va", "target_section", "ref_type"])
            for fn in funcs:
                ep = fn.getEntryPoint()
                body = fn.getBody()
                size = body.getNumAddresses()
                sym = fn.getSymbol()
                callers = fn.getCallingFunctions(None)
                callees = fn.getCalledFunctions(None)
                fw.writerow([f"{ep.getOffset():#010x}", size, fn.getName(), str(sym.getSource()),
                             block(ep), callers.size(), callees.size(), int(fn.isThunk())])
                for ins in listing.getInstructions(body, True):
                    site = ins.getAddress()
                    for ref in ins.getReferencesFrom():
                        to = ref.getToAddress()
                        if not to.isMemoryAddress():
                            continue
                        rt = ref.getReferenceType()
                        if rt.isCall():
                            callee = fm.getFunctionAt(to)
                            if callee:
                                cw.writerow([f"{ep.getOffset():#010x}", f"{to.getOffset():#010x}",
                                             f"{site.getOffset():#010x}"])
                        elif rt.isData():
                            dw.writerow([f"{ep.getOffset():#010x}", f"{to.getOffset():#010x}", block(to), str(rt)])
        print(f"exported {len(funcs)} functions to {outdir}")


if __name__ == "__main__":
    main()
