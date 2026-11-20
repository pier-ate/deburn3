"""List out-of-line helpers whose callers keep scratch registers alive across the call (RULES R6e).

A COMDAT copy of a header inline is treated by its LTCG callers as clobbering every scratch register
(R6b). A plain function's callers know its real clobber set, so they may keep EDX/ECX/XMMn alive across
the call. A small, many-caller function that the source models as a header inline (HEADER_INLINE marker, or
a name the user passes) and whose callers keep scratch registers across it is therefore a *second
definition*: a plain function with the inline's body (esc39: CgsSoundParams 0x1CD180).

For every callee in build/map/calls.csv (size <= --max-size, callers >= --min-callers) this prints:
  va size callers keep  name  [HI=src file of a HEADER_INLINE marker]  regs kept (count)
where `keep` = caller functions with at least one call site after which a scratch register the callee does
not write is read before being written (linear scan, stops at the next call/ret/jmp).

  python tools/dualhelpers.py                 # HEADER_INLINE copies + any callee with keep >= 1
  python tools/dualhelpers.py --all           # every callee in range
  python tools/dualhelpers.py --va 0x11640 -v # one helper, per call site
"""
import argparse
import csv
import glob
import os
import re
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import convprobe as cp  # noqa: E402
from capstone import x86  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEST_WRITE = {"movss", "cvtsi2ss", "sqrtss", "rsqrtss", "rcpss", "cvtsd2ss", "cvtss2sd", "movsd"}
SCRATCH = ["ecx", "edx"] + [f"xmm{i}" for i in range(8)]


def header_inlines():
    out = {}
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        lines = open(f, encoding="utf-8", errors="replace").read().splitlines()
        for k, ln in enumerate(lines):
            m = re.match(r"\s*//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)", ln)
            if m and k + 1 < len(lines) and lines[k + 1].startswith("HEADER_INLINE"):
                out[int(m.group(1), 16)] = os.path.relpath(f, ROOT).replace("\\", "/")
    return out


def symbols():
    out = {}
    with open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8") as fh:
        for row in csv.reader(fh):
            if row and row[0].startswith("0x"):
                out[int(row[0], 16)] = row[1]
    return out


def kept_after(img, caller, site, clob):
    """Scratch registers (not in clob) read after the call at `site` before any write."""
    ins = img.func(caller)
    idx = next((k for k, i in enumerate(ins) if i.address == site), None)
    if idx is None:
        return set()
    written, kept = set(), set()
    for i in ins[idx + 1: idx + 41]:
        rd, wr = cp.regs_rw(i)
        ops = i.operands
        if i.mnemonic == "push":
            rd = set()                  # `push ecx` reserves a stack slot (no value read)
        elif i.mnemonic in DEST_WRITE and ops and ops[0].type == x86.X86_OP_REG:
            rd = rd - {cp.PARENT.get(i.reg_name(ops[0].reg))}   # scalar ops merge into dest; not a use
        for r in rd:
            if r in SCRATCH and r not in clob and r not in written:
                kept.add(r)
        written |= wr
        if i.mnemonic in ("call", "ret") or i.mnemonic == "jmp":
            break
    return kept


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--max-size", type=lambda s: int(s, 0), default=0x140)
    ap.add_argument("--min-callers", type=int, default=2)
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--va", type=lambda s: int(s, 0))
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()

    sizes = {}
    with open(repo_paths.build_map("functions.csv")) as fh:
        for row in csv.DictReader(fh):
            sizes[int(row["va"], 16)] = int(row["size"])
    sites = defaultdict(list)
    with open(repo_paths.build_map("calls.csv")) as fh:
        for row in csv.DictReader(fh):
            sites[int(row["callee_va"], 16)].append((int(row["caller_va"], 16), int(row["site_va"], 16)))
    hi, sym = header_inlines(), symbols()
    img = cp.xbe_image()

    for t in sorted(sites):
        if a.va is not None and t != a.va:
            continue
        callers = {c for c, _ in sites[t]}
        if a.va is None and (sizes.get(t, 1 << 30) > a.max_size or len(callers) < a.min_callers):
            continue
        clob = cp.clobbers(img, t)
        keep = defaultdict(set)
        for c, s in sites[t]:
            k = kept_after(img, c, s, clob)
            if k:
                keep[c] |= k
        if not (a.all or a.va is not None or t in hi or keep):
            continue
        regs = defaultdict(int)
        for ks in keep.values():
            for r in ks:
                regs[r] += 1
        print(f"{t:#08x} {sizes.get(t, 0):#5x} callers={len(callers):3d} keep={len(keep):3d}  "
              f"{sym.get(t, '?')}" + (f"  [HI {hi[t]}]" if t in hi else "") + "  "
              + " ".join(f"{r}:{n}" for r, n in sorted(regs.items())))
        if a.v:
            for c in sorted(callers):
                print(f"      {c:#08x} {sym.get(c, '')} kept={' '.join(sorted(keep.get(c, ()))) or '-'}")


if __name__ == "__main__":
    main()
