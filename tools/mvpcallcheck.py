"""Callee/function-pointer identity check for decompiled functions, against the MVP link (tools/mvplink.py).

The harness masks addresses when it diffs, so a function that calls (or stores the address of) the WRONG
function still reports MATCH when both callees share a convention. mvp_loop7 found two such bugs on the title
screen: Draw2DTextA 0x1C2080 called the rectangle list 0x1C7430 instead of the strip 0x1C7710, and
CFeSprite::SetImage 0x1C19A0 stored Draw2DSprite 0x1C1930 instead of Draw2DImage 0x1C1A60.

For every `// FUNCTION:` in src/ that the MVP map resolves, this disassembles our copy (build/mvp/default.xbe) and
the original, collects the code addresses each one references (call/jmp rel32 targets and imm32 operands that point
into a function), maps ours back to original VAs (src functions by their FUNCTION annotation, `_f_<va>` blob code,
trap stubs by traps.csv), and reports the functions whose sets differ. Library/unmapped targets are ignored.

    python tools/mvpcallcheck.py [--only <path-substring>] [--all]   (default: only annotated MATCH functions)
"""
import argparse
import bisect
import csv
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(__file__))
import capstone  # noqa: E402
import harness  # noqa: E402
import ltcgfull  # noqa: E402
from xbe import Xbe  # noqa: E402
from xemurun import Symbols  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MVP = os.path.join(ROOT, "build", "mvp")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--all", action="store_true", help="NONMATCHING functions too")
    a = ap.parse_args()
    mapf = os.path.join(MVP, "default.map")
    S = Symbols(mapf, os.path.join(MVP, "default.exe"), os.path.join(MVP, "default.xbe"))
    ours_x, orig_x = Xbe(os.path.join(MVP, "default.xbe")), Xbe(os.path.join(ROOT, "orig", "default.xbe"))
    rsyms = harness.map_symbols(mapf)
    objof = ltcgfull.map_objects(mapf)
    sizes = {int(r["va"], 16): int(r["size"]) for r in csv.DictReader(open(os.path.join(ROOT, "build", "map", "functions.csv")))}
    fstarts = sorted(sizes)

    # our VA -> original VA
    back = {}
    funcs = []          # (orig va, our va, name, src, matching)
    for src in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)):
        if os.path.basename(src).startswith("_"):
            continue
        text = open(src, encoding="utf-8", errors="replace").read()
        nm = {int(m.group(1), 16) for m in re.finditer(r"//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)[^\n]*NONMATCHING", text)}
        for va_s, name in harness.find_targets([src]):
            cand = ltcgfull._pick(rsyms, objof, name, src)
            if len(cand) != 1 or cand[0] not in S.by_name:
                continue
            ova, our = int(va_s, 16), S.by_name[cand[0]]
            back.setdefault(our, ova)
            funcs.append((ova, our, cand[0], src, ova not in nm))
    for (name, _), va in zip(S.names, S.addrs):
        m = re.match(r"_f_([0-9a-f]{8})$", name)
        if m:
            back.setdefault(va, int(m.group(1), 16))
    for r in csv.DictReader(open(os.path.join(MVP, "traps.csv"))):
        if r["va"] and r["symbol"] in S.by_name:
            back.setdefault(S.by_name[r["symbol"]], int(r["va"], 16))

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True

    def refs(x, va, size, ours):
        out = []
        code = x.read_va(va, size)
        for ins in md.disasm(code, va):
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_IMM:
                    t = op.imm & 0xFFFFFFFF
                elif op.type == capstone.x86.X86_OP_MEM and op.mem.base == 0 and op.mem.index == 0 \
                        and ins.mnemonic in ("call", "jmp"):
                    continue
                else:
                    continue
                if ours:
                    t = back.get(t)
                    if t is None:
                        continue
                elif t not in sizes:
                    continue
                if t == funcs_cur[0]:       # recursion / own address
                    continue
                out.append(t)
        return out

    bad = 0
    checked = 0
    for ova, our, name, src, matching in funcs:
        if a.only and a.only not in src.replace("\\", "/"):
            continue
        if not matching and not a.all:
            continue
        osz = sizes.get(ova)
        i = bisect.bisect_right(S.addrs, our)
        nsz = (S.addrs[i] - our) if i < len(S.addrs) else 0x100
        if not osz or nsz <= 0:
            continue
        funcs_cur = (ova,)
        r_orig = refs(orig_x, ova, osz, False)
        r_ours = refs(ours_x, our, min(nsz, osz * 4), True)
        checked += 1
        so, su = set(r_orig), set(r_ours)
        # only compare targets that the other side could have mapped: ours maps a subset of the code
        known = set(back.values())
        so &= known
        if so != su:
            bad += 1
            rel = os.path.relpath(src, ROOT).replace("\\", "/")
            print(f"{ova:#010x} {'MATCH' if matching else 'NONMATCHING'} {rel} {name}")
            if so - su:
                print("    original only: " + " ".join(f"{v:#x}" for v in sorted(so - su)))
            if su - so:
                print("    ours only:     " + " ".join(f"{v:#x}" for v in sorted(su - so)))
    print(f"checked {checked} functions; {bad} with a different callee/function-pointer set")


if __name__ == "__main__":
    main()
