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

--data [--trace] [--link build/mvp_NN]: the same for absolute DATA references (globals). Read only the "ours only:" lines
(a global ours references that the original doesn't); "original only:" is mostly float/string literals ours can't map.
--trace prints both ordered reference lists and, per ours-only address, our raw VA and the map symbol it follows.
Artefact classes the check drops (dataaudit1, docs/research/mvp-link.md), so what remains is worth reading:
  1. an offset past the end of a src-defined global (its extent is the original's gap to the next symbols.csv row), which
     was a static/header variable (kRandScale, kScreenWidth copies) placed after it;
  2. an immediate that merely equals a data address (0x5C3A78, 0x400000, 0x2A002A) and is the same immediate in the original;
  3. the same original symbol reached on both sides, only the addressing differs (the original indexes, ours folded the
     index into an absolute operand: GetCarId/PickCar g_carIds);
  4. functions.csv sizes are truncated at some branches, so the original's extent is recomputed by control flow;
  5. aliases of one address that map to different originals no longer break the "is it mapped" test (merged ranges).
Still reported but harmless (check by eye): an original that INLINES a callee which ours calls out of line (or the reverse),
e.g. CNetSession::FindSlot in Func_2B4C0 / Func_E59A0 (ours passes &g_netSession, the original reads 0x5A3180/0x5A3400
directly) and g_feTexDict.Free in C_vt_003AB5B0::Release. Real bugs found this way: an array [2] of instances that are not
sizeof apart (HUD widget pairs), two symbols.csv rows with one name (g_feTextLimit), a struct field one byte off.
"""
import argparse
import bisect
import csv
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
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
    ap.add_argument("--data", action="store_true",
                    help="check absolute DATA references (globals) instead of code targets: ours are mapped back to "
                         "original VAs through the map's _d_<va> blob symbols and config/symbols.csv names "
                         "(rounds 89 and 93 found harness-MATCH functions storing to the wrong global)")
    ap.add_argument("--trace", action="store_true", help="with --data: also print both ordered reference lists of each flagged function")
    ap.add_argument("--link", default=MVP, help="MVP link dir (default build/mvp)")
    a = ap.parse_args()
    link = os.path.join(ROOT, a.link) if not os.path.isabs(a.link) else a.link
    mapf = os.path.join(link, "default.map")
    S = Symbols(mapf, os.path.join(link, "default.exe"), os.path.join(link, "default.xbe"))
    ours_x, orig_x = Xbe(os.path.join(link, "default.xbe")), Xbe(repo_paths.orig("default.xbe"))
    rsyms = harness.map_symbols(mapf)
    objof = ltcgfull.map_objects(mapf)
    sizes = {int(r["va"], 16): int(r["size"]) for r in csv.DictReader(open(repo_paths.build_map("functions.csv")))}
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
    for r in csv.DictReader(open(os.path.join(link, "traps.csv"))):
        if r["va"] and r["symbol"] in S.by_name:
            back.setdefault(S.by_name[r["symbol"]], int(r["va"], 16))

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True

    if a.data:
        # original data VA by name (config/symbols.csv), then our data symbols -> original VA
        orig_by_name = {}
        for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8", errors="replace")):
            if r.get("kind") == "data" and r["address"].startswith("0x"):
                orig_by_name.setdefault(r["name"], int(r["address"], 16))
        csv_addrs = sorted({int(r["address"], 16) for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8", errors="replace"))
                            if r["address"].startswith("0x") and int(r["address"], 16) >= 0x2CC200})
        csv_set = set(csv_addrs)
        dlimit = {}
        dstarts, dmap = [], {}      # our symbol start -> original VA of that symbol
        for (name, _), va in zip(S.names, S.addrs):
            m = re.match(r"_d_([0-9a-f]{8})$", name)
            o = int(m.group(1), 16) if m else None
            if o is None:
                m = re.match(r"\?([A-Za-z_]\w*)@@3", name)      # a decorated global: ?g_name@@3...
                o = orig_by_name.get(m.group(1)) if m else None
            if o is not None:
                dmap[va] = o
                dstarts.append(va)
                if not name.startswith("_d_"):
                    # a src-defined global: its extent is the ORIGINAL's gap to the next symbols.csv row (our map has no
                    # sizes, and statics/pool entries placed after it would otherwise be attributed to it at a bogus offset)
                    k = bisect.bisect_right(csv_addrs, o)
                    dlimit[va] = (csv_addrs[k] - o) if k < len(csv_addrs) else 4
        dstarts.sort()
        TEXT_END = 0x2CC200

        def data_back(t):
            """Our absolute data address -> original VA (symbol + offset), or None if we can't map it."""
            i = bisect.bisect_right(dstarts, t) - 1
            if i < 0:
                return None
            s = dstarts[i]
            # only within the symbol: stop at the next map symbol of any kind
            j = bisect.bisect_right(S.addrs, s)
            if j < len(S.addrs) and t >= S.addrs[j]:
                return None
            if t - s >= dlimit.get(s, 1 << 30):
                return None
            return dmap[s] + (t - s)

        # the original ranges ours can map: each data symbol's original VA + its size in our map
        oranges = []
        for s in dstarts:
            j = bisect.bisect_right(S.addrs, s)
            size = (S.addrs[j] - s) if j < len(S.addrs) else 4
            size = min(size, dlimit.get(s, 1 << 30))
            oranges.append((dmap[s], dmap[s] + max(size, 1)))
        oranges.sort()
        merged = []                 # union: aliases of one address map to different originals, which broke a plain bisect
        for lo_, hi_ in oranges:
            if merged and lo_ <= merged[-1][1]:
                merged[-1][1] = max(merged[-1][1], hi_)
            else:
                merged.append([lo_, hi_])
        oranges = merged
        ostarts = [r[0] for r in oranges]
        osyms = sorted(set(dmap.values()) | csv_set)

        def orig_mapped(t):
            i = bisect.bisect_right(ostarts, t) - 1
            return i >= 0 and t < oranges[i][1]

    rawof = {}

    def extent(x, va):
        """Byte length of the function at va by control flow: run to a ret/jmp that no forward branch passes."""
        end, pc = va, va
        for ins in md.disasm(x.read_va(va, 0x3000), va):
            pc = ins.address + ins.size
            if ins.mnemonic == "int3":
                return ins.address - va
            if (ins.mnemonic[0] == "j" or ins.mnemonic == "loop") and ins.operands and ins.operands[0].type == capstone.x86.X86_OP_IMM:
                t = ins.operands[0].imm & 0xFFFFFFFF
                if va < t < va + 0x3000:
                    end = max(end, t)
            if ins.mnemonic in ("ret", "jmp") and pc > end:
                return pc - va
        return pc - va

    def loose_refs(x, va, size):
        """Every displacement/immediate in the data range, whatever the addressing (indexed, base+disp, absolute)."""
        out = set()
        for ins in md.disasm(x.read_va(va, size), va):
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_MEM:
                    t = op.mem.disp & 0xFFFFFFFF
                elif op.type == capstone.x86.X86_OP_IMM and ins.mnemonic not in ("call", "jmp") and ins.mnemonic[0] != "j":
                    t = op.imm & 0xFFFFFFFF
                else:
                    continue
                if TEXT_END <= t < 0x800000:
                    out.add(t)
        return out

    def orig_imms(x, va, size):
        return {op.imm & 0xFFFFFFFF for ins in md.disasm(x.read_va(va, size), va) for op in ins.operands
                if op.type == capstone.x86.X86_OP_IMM}

    def osym(t):
        """Start of the original symbol (symbols.csv / blob) containing t."""
        i = bisect.bisect_right(osyms, t) - 1
        return osyms[i] if i >= 0 else None

    def drefs(x, va, size, ours):
        """Absolute data addresses a function reads, writes or takes the address of."""
        out = []
        for ins in md.disasm(x.read_va(va, size), va):
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_MEM and op.mem.base == 0 and op.mem.index == 0:
                    t = op.mem.disp & 0xFFFFFFFF
                elif op.type == capstone.x86.X86_OP_IMM and ins.mnemonic not in ("call", "jmp") and ins.mnemonic[0] != "j":
                    t = op.imm & 0xFFFFFFFF
                else:
                    continue
                if ours:
                    raw = t
                    t = data_back(t)
                    if t is None:
                        continue
                    rawof[t] = raw
                elif not (TEXT_END <= t < 0x800000):
                    continue
                out.append(t)
        return out

    def refs(x, va, size, ours):
        if a.data:
            return drefs(x, va, size, ours)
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
        if a.data and osz:
            osz = max(osz, extent(orig_x, ova))     # functions.csv sizes are truncated at some branches (OnQuit 0x2BC40: 21 of 68 bytes)
        i = bisect.bisect_right(S.addrs, our)
        nsz = (S.addrs[i] - our) if i < len(S.addrs) else 0x100
        if not osz or nsz <= 0:
            continue
        funcs_cur = (ova,)
        r_orig = refs(orig_x, ova, osz, False)
        r_ours = refs(ours_x, our, min(nsz, osz * 4), True)
        checked += 1
        so, su = set(r_orig), set(r_ours)
        # only compare targets that the other side could have mapped: ours maps a subset of the code/data
        if a.data:
            so = {t for t in so if orig_mapped(t)}
            # artefact 1: a non-pointer immediate that happens to equal an original address (ours kept it verbatim, so the
            # raw value is the same on both sides; QueryFreeSpace 0x5C3A78, HasGameInvites 0x400000, GetCupType 0x6E3455)
            oraw = set(r_orig) | orig_imms(orig_x, ova, osz)     # also immediates outside the data range (0x2A002A, a wchar pair)
            su0 = set(su)
            su = {v for v in su if v in so or rawof.get(v) not in oraw}
            # artefact 2: an ours reference past the first word of a src-defined global that lives in a src object (not the
            # data/rdata blob objects): it is a static/header variable (kRandScale, ...) the map doesn't name
            # artefact 3: the same symbol is reached on both sides, only the addressing differs (the original indexes or
            # adds to a base register, ours folded a constant index into an absolute operand; GetCarId, PickCar, ...)
            lo_syms = {osym(t) for t in loose_refs(orig_x, ova, osz)}
            su = {v for v in su if v in so or osym(v) not in lo_syms}

            def _static(v):
                k = bisect.bisect_right(S.addrs, rawof[v]) - 1
                return S.addrs[k] != rawof[v] and S.names[k][1] not in ("data.obj", "rdata.obj", "mvp_stubs.obj")
            su = {v for v in su if not _static(v)} | (su0 & so)
        else:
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
            if a.trace and a.data and su - so:
                print("    orig order:    " + " ".join(f"{v:x}" for v in r_orig if orig_mapped(v)))
                print("    ours order:    " + " ".join(f"{v:x}" for v in r_ours))
                for v in sorted(su - so):
                    k = bisect.bisect_right(S.addrs, rawof[v]) - 1
                    print(f"      ours-only {v:#x} = our {rawof[v]:#x} after map symbol {S.names[k][0]} ({S.names[k][1]}) {rawof[v] - S.addrs[k]:+#x}")
    print(f"checked {checked} functions; {bad} with a different callee/function-pointer set")


if __name__ == "__main__":
    main()
