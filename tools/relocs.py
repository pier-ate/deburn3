"""Recover relocations for default.xbe (needed to delink blobs into symbol-linked objects).

usage: python tools/relocs.py [--out build/map/relocs.csv]

Code: every function in build/map/functions.csv is disassembled (capstone,
linear within the function's extent up to the next function start). Each
immediate or displacement field whose value lies inside the image becomes a
DIR32 relocation; each rel32 call/jmp/jcc whose target lies outside the
function becomes a REL32 relocation. Jump tables (dword arrays of in-function
addresses following `jmp [reg*4+table]`) are recorded as DIR32 too.

Data: every 4-byte-aligned dword in .rdata/.data/.data1 and the library data
sections whose value points into the image is a DIR32 candidate.

Columns: site_va, type (DIR32|REL32), target_va, kind (code|data|jumptable), confidence.
Confidence 'low' marks values that are in range but don't land on a function start, a
section start, or a datum the code references, i.e. likely plain integers. A false
relocation is harmless while the layout is identical; it matters only for the PC port.
"""
import argparse
import bisect
import csv
import os
import struct
import sys

import capstone
from capstone import x86

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def exceptions():
    """{site: value} of config/not_relocs.csv: numbers that only look like addresses (rwl). They stay out of relocs.csv; tools/rwlink.py also leaves them out
    of a relocs.csv written before the row was added."""
    with open(os.path.join(ROOT, "config", "not_relocs.csv"), encoding="utf-8") as f:
        return {int(r["site"], 16): int(r["value"], 16) for r in csv.DictReader(f)}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "map", "relocs.csv"))
    a = ap.parse_args()
    x = Xbe(repo_paths.orig("default.xbe"))
    lo, hi = x.base, x.base + x.hdr["size_image"]
    code_secs = [s for s in x.sections if s["name"] in (".text", "XMV", "DSOUND", "WMADEC", "XONLINE", "XNET",
                                                           "D3D", "XGRPH", "XPP")]
    funcs = sorted(int(r["va"], 16) for r in csv.DictReader(open(repo_paths.build_map("functions.csv"))))
    fset = set(funcs)
    referenced = {int(r["target_va"], 16) for r in csv.DictReader(open(repo_paths.build_map("datarefs.csv")))}
    sec_starts = {s["va"] for s in x.sections}

    def sec_end(va):
        for s in x.sections:
            if s["va"] <= va < s["va"] + s["rsize"]:
                return s["va"] + s["rsize"]
        return va

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    rows, seen, never = [], set(), exceptions()

    def add(site, typ, tgt, kind, conf):
        if site not in seen and never.get(site) != tgt:
            seen.add(site)
            rows.append((site, typ, tgt, kind, conf))

    for i, f in enumerate(funcs):
        if not any(s["va"] <= f < s["va"] + s["rsize"] for s in code_secs):
            continue
        end = funcs[i + 1] if i + 1 < len(funcs) else sec_end(f)
        end = min(end, sec_end(f))
        code = x.read_va(f, end - f)
        for ins in md.disasm(code, f):
            grp = ins.groups
            is_branch = x86.X86_GRP_JUMP in grp or x86.X86_GRP_CALL in grp
            for op in ins.operands:
                if op.type == x86.X86_OP_IMM and is_branch and ins.size >= 5 and ins.bytes[0] in (0xE8, 0xE9, 0x0F):
                    t = op.imm & 0xFFFFFFFF
                    if not f <= t < end:
                        add(ins.address + ins.size - 4, "REL32", t, "code", "high")
                elif op.type == x86.X86_OP_IMM and ins.imm_offset and ins.imm_size == 4:
                    v = op.imm & 0xFFFFFFFF
                    if lo <= v < hi:
                        conf = "high" if (v in fset or v in referenced or v in sec_starts) else "low"
                        add(ins.address + ins.imm_offset, "DIR32", v, "code", conf)
                elif op.type == x86.X86_OP_MEM and ins.disp_offset and ins.disp_size == 4:
                    v = op.mem.disp & 0xFFFFFFFF
                    if lo <= v < hi:
                        add(ins.address + ins.disp_offset, "DIR32", v, "code", "high")
                        # jump table: jmp [reg*4 + table] inside this function
                        if ins.mnemonic == "jmp" and op.mem.scale == 4 and f <= v < end + 0x1000:
                            o = v
                            while o + 4 <= end + 0x1000:
                                t = struct.unpack_from("<I", x.read_va(o, 4))[0]
                                if not f <= t < end:
                                    break
                                add(o, "DIR32", t, "jumptable", "high")
                                o += 4

    for s in x.sections:
        if s["name"] in (".rdata", ".data", ".data1", "DOLBY", "XON_RD") or s in code_secs:
            b = x.d[s["raw"]:s["raw"] + s["rsize"]]
            for o in range(0, len(b) - 3, 4):
                site = s["va"] + o
                if site in seen:
                    continue
                v = struct.unpack_from("<I", b, o)[0]
                if lo <= v < hi:
                    if s in code_secs:
                        continue  # code sections were handled by disassembly
                    conf = "high" if (v in fset or v in referenced or v in sec_starts) else "low"
                    add(site, "DIR32", v, "data", conf)

    rows.sort()
    with open(a.out, "w", newline="") as fh:
        w = csv.writer(fh)
        w.writerow(["site_va", "type", "target_va", "kind", "confidence"])
        for site, typ, tgt, kind, conf in rows:
            w.writerow([f"{site:#010x}", typ, f"{tgt:#010x}", kind, conf])
    from collections import Counter
    print(Counter((r[1], r[3], r[4]) for r in rows))


if __name__ == "__main__":
    main()
