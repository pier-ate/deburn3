"""Load-use fill finder (esc281; esc277 observation 2: 0x1318F0, 0x18440, 0x186D50, 0x9EE60).

The pattern: the game puts one independent instruction X between a load and the load's first use, we issue the
use right after the load (or the other way round):

    game                     ours
    mov  esi,[eax+0x40]      mov  esi,[eax+0x40]      L  writes register r (a load, or with --any any writer)
    lea  ebx,[edi+0x28]      add  esi,0x1060          U  reads r (an ALU use, a dependent load [r+k], a store of r)
    add  esi,0x1060          lea  ebx,[edi+0x28]      X  reads and writes neither r nor anything U touches

All three instructions must agree between the sides (`exact`: as harness.py compares them, image addresses masked;
`loose`: stack-slot or register differences inside the triple). Direction `FILL` = the game fills the load-use gap
and ours does not (the esc277 rows), `REV` = ours fills and the game does not. Reported per finding:

  va, tu, score (harness score, as --score), diffrows (mismatching aligned rows of the whole function, harness
  --show kinds), only (the function's diff rows are all explained by load-fill triples: 2 rows per triple),
  dir, match level, offset, the game's and our triples, lkind (load source: stack/global/ptr/reg), xkind (what X is:
  load/store/lea/alu/const/sse/fpu/push/...), whether X is a memory store and whether U/L are memory accesses
  (alias questions), the nearest call on our side within --window instructions (signed distance, callee symbol,
  `src` = defined in the TU's own object case.obj (a real body), `drv` = a harness driver object (a stand-in, or a
  real body a driver includes), `ind` = an indirect call, `pin` when the driver pins it (harness/common/pin.h)) and
  the nearest call on the game's side (distance, VA, config/symbols.csv name).

What decides the order (esc281 experiments, build/agent_esc281/e1.cpp, e2.cpp; VC7.1 /O2 /G6 list scheduler):
  * an ALU use of a load (`mov r,[m]; add r,k`) has latency in the scheduler's model: it fills the gap with any
    ready independent instruction by itself, in either source order (e2 Al_*, e1 LUX/XLU);
  * a STORE or PUSH of the loaded register, and a dependent load/store through it ([r+k]), get no latency: U and
    X are then both ready and tie, and the tie goes to the IL (source statement) order. The game's `L X U` means
    X's statement came first: `v = -v; *p = g_minus;` gives `mov dx,[g]; neg; mov [p],dx`, the reverse order
    `mov dx,[g]; mov [p],dx; neg` (e1 NegA/NegB; 0x81BB0 197 -> 136, 0x88CF0, 0x96FE0, 0x787C0 146 -> 140);
  * memory dependences: a load X is not hoisted above a store U through a pointer that may point at X's object.
    LTCG thinks it may when the object is address-taken (a driver escape array) or when the stand-in that
    produced the pointer returns that object's address (0x18CBC0's `*GetOnlineMemHooks() = g_defaultMemHooks`:
    pipelined only with both fixed, 703 -> 698; audioengine 0x1C9600 MATCHes that way);
  * register reuse (RA before the final schedule) blocks a fill: the loose triples with different registers are
    mostly that (the game's X writes a register ours still needs), a register-allocation difference, not order.
  `hint` column: `alias` (X and U both access non-stack memory, one a store: check escapes and the stand-in's
  returned pointer first), `order` (U is a store/push/deref: write X's statement before L's), `ready` (U is an
  ALU use: the scheduler would have filled had X been ready, so look for what X waits on in ours: a register
  ours still holds, a store it may alias, a call boundary; 0x18440 / 0x1318F0 are of this kind and unexplained).

usage: python tools/loadfill.py [--va 0x1318F0 ...] [--tu SUBSTR ...] [--any] [--window 24] [--loose] [-v]
Reads the last harness builds (build/harness/src__*/case.dll + case.map, as tools/fieldcheck.py does) and
build/progress.json for the NONMATCHING set; no compile. Writes build/reports/loadfill.tsv and prints a summary
(counts per direction / lkind / xkind / nearest-call class, then the functions, `only` first).
`--dir DIR --src FILE --va VA` checks one function against another harness build dir (scratch experiments).
"""
import argparse
import collections
import csv
import json
import os
import re
import sys

import capstone

sys.path.insert(0, os.path.dirname(__file__))
import datacheck  # noqa: E402
import fieldcheck  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
X86 = capstone.x86
LOADS = re.compile(r"^(mov|movzx|movsx|movss|movsd|movaps|movups|movd|movq|cvtsi2ss|cvtss2sd|cvtsd2ss|lea)$")
SUB = dict(fieldcheck.SUBREG)
SUB.update({f"xmm{k}": f"xmm{k}" for k in range(8)})
BRANCH = lambda i: i.mnemonic == "call" or i.mnemonic.startswith("j") or i.mnemonic.startswith("ret")


def regs(ins):
    try:
        r, w = ins.regs_access()
    except capstone.CsError:
        return set(), set()
    f = lambda s: {SUB.get(ins.reg_name(x), ins.reg_name(x)) for x in s}
    return f(r), f(w)


def mem(ins):
    return fieldcheck.mem_op(ins)


def is_store(ins):
    return bool(ins.operands) and ins.operands[0].type == X86.X86_OP_MEM and ins.mnemonic not in ("cmp", "test") \
        or ins.mnemonic in ("push",) or ins.mnemonic.startswith("stos") or ins.mnemonic.startswith("movs") and \
        not ins.mnemonic.startswith("movss") and not ins.mnemonic.startswith("movsx") and not ins.mnemonic.startswith("movsd")


def lkind(ins):
    m = mem(ins)
    if m is None:
        return "reg"
    b = fieldcheck.regname(ins, m.mem.base)
    if b in ("esp", "ebp"):
        return "stack"
    if not b and not m.mem.index:
        return "global"
    return "ptr"


def xkind(ins):
    mn = ins.mnemonic
    m = mem(ins)
    if mn == "push":
        return "push"
    if mn == "lea":
        return "lea"
    if mn.startswith("f"):
        return "fpu"
    if re.search(r"(ss|sd|ps|pd)$", mn) or mn.startswith("cvt") or "xmm" in ins.op_str:
        return "sse-" + ("store" if m is not None and ins.operands[0].type == X86.X86_OP_MEM else
                         "load" if m is not None else "op")
    if m is not None:
        return "store" if ins.operands[0].type == X86.X86_OP_MEM and mn not in ("cmp", "test") else \
            ("load" if mn in ("mov", "movzx", "movsx") else "alu-mem")
    if mn == "mov" and len(ins.operands) == 2 and ins.operands[1].type == X86.X86_OP_IMM:
        return "const"
    if mn == "xor" and len(ins.operands) == 2 and ins.op_str.split(",")[0] == ins.op_str.split(", ")[-1]:
        return "const"
    if mn == "mov":
        return "copy"
    return "alu"


def ukind(U, r):
    """How U uses r: `store` (r is the data of a memory store or a push: the VC7.1 scheduler gives the load
    no latency towards it, so U and X tie and the IL (source) order decides: esc281 e1/e2), `deref` (r is a base or
    index of U's memory operand: a dependent load/store), `alu` (anything else: a true load-use latency, which the
    scheduler fills by itself when X is ready)."""
    m = mem(U)
    if m is not None and (fieldcheck.regname(U, m.mem.base) and SUB.get(fieldcheck.regname(U, m.mem.base)) == r or
                          fieldcheck.regname(U, m.mem.index) and SUB.get(fieldcheck.regname(U, m.mem.index)) == r):
        return "deref"
    if U.mnemonic == "push" or (m is not None and U.operands[0].type == X86.X86_OP_MEM and
                                U.mnemonic in ("mov", "movss", "movsd", "movaps", "movups", "movd", "movq")):
        return "store"
    return "alu"


def triple_ok(L, X, U, any_writer):
    """L writes r, U reads r, X touches neither r nor U's registers: a legal L/X/U <-> L/U/X reorder."""
    if BRANCH(L) or BRANCH(X) or BRANCH(U):
        return None
    if not L.operands or L.operands[0].type != X86.X86_OP_REG:
        return None
    if not any_writer and not (LOADS.match(L.mnemonic) and mem(L) is not None):
        return None
    r = SUB.get(L.reg_name(L.operands[0].reg), L.reg_name(L.operands[0].reg))
    ur, uw = regs(U)
    xr, xw = regs(X)
    if r not in ur:
        return None
    if r in xr or r in xw or (xw & (ur | uw)) or (uw & xr):
        return None
    return r


def call_info(insns, k, window, side, syms_rev=None, objs=None, pins=None, gnames=None):
    """Nearest call to instruction k within window: (distance, description)."""
    best = None
    for d in range(0, window + 1):
        for kk in (k - d, k + 2 + d) if d else (k,):
            if 0 <= kk < len(insns) and insns[kk].mnemonic == "call":
                best = (kk - k, insns[kk])
                break
        if best:
            break
    if not best:
        return "", ""
    dist, ins = best
    op = ins.operands[0] if ins.operands else None
    if op is None or op.type != X86.X86_OP_IMM:
        return str(dist), f"ind {ins.op_str}"
    t = op.imm
    if side == "game":
        return str(dist), f"{t:#x} {gnames.get(t, '?')}"
    name = syms_rev.get(t, "?")
    obj = objs.get(name, "?")
    cls = "src" if obj == "case.obj" else "drv" if obj.startswith("case") else obj
    short = re.match(r"^\?(\w+)@(\w+)?", name)
    keys = [name.lstrip("_")]
    if short:
        keys = [short.group(1)] + ([f"{short.group(2)}_{short.group(1)}"] if short.group(2) else [])
    pinned = any(any(p.endswith("pin_" + key) or ("pin_" + key + "@") in p for key in keys) for p in pins)
    return str(dist), f"{cls}{' pin' if pinned else ''} {name}"


def map_objs(mapf):
    objs, pins = {}, []
    for line in open(mapf, errors="replace"):
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S+)\s*$", line)
        if m:
            objs[m.group(1)] = m.group(3).split(":")[-1]
            if "harness_pin_" in m.group(1):
                pins.append(m.group(1))
    return objs, pins


def game_names():
    out = {}
    p = os.path.join(ROOT, "config", "symbols.csv")
    for row in csv.reader(open(p, encoding="utf-8", errors="replace")):
        if row and row[0].startswith("0x"):
            try:
                out[int(row[0], 16)] = row[1]
            except ValueError:
                pass
    return out


def analyse(o, n, orig_img, new_img, any_writer=False, loose=False):
    o_lo, o_hi = o[0].address, o[-1].address + o[-1].size
    n_lo, n_hi = n[0].address, n[-1].address + n[-1].size
    a = [harness.text(i, o_lo, o_hi) for i in o]
    b = [harness.text(i, n_lo, n_hi) for i in n]
    key = lambda t: harness.NUM.sub("#", fieldcheck.REGMASK.sub("R", t))

    def lvl(x, y, sx, sy):
        k = harness._kind(x, y, sx, sy, orig_img, new_img)
        return 2 if k in (" ", "e") else 1 if k in ("r", "s") else 0

    out = []
    for dirn, P, Q, pa, qa in (("FILL", o, n, a, b), ("REV", n, o, b, a)):
        idx = collections.defaultdict(list)
        for j, t in enumerate(qa):
            idx[key(t)].append(j)
        used = set()
        for i in range(len(P) - 2):
            r = triple_ok(P[i], P[i + 1], P[i + 2], any_writer)
            if r is None:
                continue
            if dirn == "REV" and any(abs(f["oj"] - i) <= 2 for f in out):
                continue                    # the same place already read as a FILL (a mis-paired loose triple)
            best = None
            for j in idx.get(key(pa[i]), ()):
                if j + 2 >= len(Q) or j in used:
                    continue        # each site of the other side pairs once (two game copies vs one merged copy)
                l0 = lvl(pa[i], qa[j], 0, 0)
                l1 = lvl(pa[i + 2], qa[j + 1], 0, 0)
                l2 = lvl(pa[i + 1], qa[j + 2], 0, 0)
                if not (l0 and l1 and l2):
                    continue
                if lvl(pa[i + 1], qa[j + 1], 0, 0):
                    continue            # not a swap
                m = min(l0, l1, l2)
                pos = abs(i / len(P) - j / len(Q))
                cand = (-m, pos, j, m)
                if best is None or cand < best:
                    best = cand
            if best is None or best[1] > 0.25:
                continue
            j, m = best[2], best[3]
            used.add(j)
            gi, oj = (i, j) if dirn == "FILL" else (j, i)
            X, U = P[i + 1], P[i + 2]
            xs, us = is_store(X), ukind(U, r) == "store" and U.mnemonic != "push"
            alias = (mem(X) is not None and mem(U) is not None and "lea" not in (X.mnemonic, U.mnemonic)
                     and (xs or us) and lkind(X) != "stack"
                     and lkind(U) != "stack")
            uk = ukind(U, r)
            hint = ("alias" if alias else "order" if uk in ("store", "deref") else "ready")
            out.append(dict(dir=dirn, level="exact" if m == 2 else "loose", gi=gi, oj=oj, reg=r, hint=hint,
                            game=" ; ".join(a[gi:gi + 3]), ours=" ; ".join(b[oj:oj + 3]),
                            lkind=lkind(P[i]), xkind=xkind(P[i + 1]), xstore=is_store(P[i + 1]),
                            umem=ukind(P[i + 2], r), x=pa[i + 1]))
    rows = harness.diff_rows(o, n, a, b, orig_img, new_img)
    ndiff = sum(1 for r in rows if r[0] != " ")
    return out, ndiff


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--va", nargs="*", default=[])
    ap.add_argument("--tu", nargs="*", default=[])
    ap.add_argument("--any", action="store_true", help="L may be any register writer, not only a load")
    ap.add_argument("--loose", action="store_true", help="keep loose (stack/register-differing) triples in the summary")
    ap.add_argument("--window", type=int, default=24)
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "loadfill.tsv"))
    ap.add_argument("--dir")
    ap.add_argument("--src")
    ap.add_argument("--ctx", type=int, default=0, help="print N instructions of context around each site")
    ap.add_argument("-v", "--verbose", action="store_true")
    a = ap.parse_args()
    want = {int(v, 0) for v in a.va}
    ledger = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    tus = ledger.get("files") or ledger
    orig = Xbe(repo_paths.orig("default.xbe"))
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    starts = harness.original_function_starts()
    gnames = game_names()
    jobs = []
    if a.dir:
        jobs.append((a.src, a.dir, want))
    else:
        for rel, entry in sorted(tus.items()):
            if not isinstance(entry, dict) or "results" not in entry:
                continue
            if a.tu and not any(f in rel.replace("\\", "/") for f in a.tu):
                continue
            bad = {int(k, 16) for k, v in entry["results"].items() if v != "MATCH" and v != "symbol not found"}
            if want:
                bad &= want
            if bad:
                jobs.append((rel, os.path.join(ROOT, "build", "harness", "src__" + os.path.splitext(rel)[0]
                                               .replace("\\", "__").replace("/", "__")), bad))
    found, nfun = [], 0
    for rel, outdir, bad in jobs:
        dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
        if not os.path.exists(dll) or not os.path.exists(mapf):
            continue
        img = datacheck.Image(dll, mapf)
        try:
            _, targets = datacheck.tu_targets(rel.replace("/", os.sep) if not os.path.isabs(rel) else rel)
        except (SystemExit, Exception):  # noqa: BLE001
            continue
        syms = harness.map_symbols(mapf)
        rev = {v: k for k, v in syms.items()}
        objs, pins = map_objs(mapf)
        new_starts = sorted(set(syms.values()))
        _, tva, text = harness.pe_text(dll)
        new_img = (img.base, img.base + 0x1000000)
        for va_s, name in targets:
            va = int(va_s, 16)
            if bad and va not in bad:
                continue
            sva = fieldcheck.resolve_symbol(name, syms)
            if sva is None:
                continue
            o, n = fieldcheck.function_pair(orig, va, starts, text, tva, syms, new_starts, sva)
            if not o or not n:
                continue
            nfun += 1
            fs, ndiff = analyse(o, n, orig_img, new_img, a.any, a.loose)
            if not a.loose:
                fs = [f for f in fs if f["level"] == "exact"]
            if not fs:
                continue
            sc = harness.score(o, n, orig_img, new_img) if len(o) * len(n) <= 4_000_000 else None
            for f in fs:
                f["ncall"] = call_info(n, f["oj"], a.window, "ours", rev, objs, pins)
                f["gcall"] = call_info(o, f["gi"], a.window, "game", gnames=gnames)
                if a.ctx:
                    print(f"--- {va:#x} {rel} {f['dir']} game +{f['gi']} / ours +{f['oj']}")
                    for k in range(-a.ctx, a.ctx + 3):
                        gi, oj = f["gi"] + k, f["oj"] + k
                        g = f"{o[gi].mnemonic} {o[gi].op_str}" if 0 <= gi < len(o) else ""
                        u = f"{n[oj].mnemonic} {n[oj].op_str}" if 0 <= oj < len(n) else ""
                        print(f"  {'>' if 0 <= k < 3 else ' '} {g:52.52} | {u}")
            nfill = sum(1 for f in fs if f["dir"] in ("FILL", "REV"))
            found.append(dict(va=va, tu=rel, score=sc, ndiff=ndiff, only=ndiff <= 2 * nfill, fs=fs))
    found.sort(key=lambda f: (not f["only"], f["ndiff"], f["va"]))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as fh:
        fh.write("va\ttu\tscore\tdiffrows\tonly\tdir\tlevel\toffset\treg\tlkind\txkind\txstore\tukind\thint\t"
                 "ourcall_dist\tourcall\tgamecall_dist\tgamecall\tgame\tours\n")
        for F in found:
            for f in F["fs"]:
                fh.write(f"{F['va']:#x}\t{F['tu']}\t{F['score']}\t{F['ndiff']}\t{int(F['only'])}\t{f['dir']}\t"
                         f"{f['level']}\t+{f['gi']}\t{f['reg']}\t{f['lkind']}\t{f['xkind']}\t{int(f['xstore'])}\t"
                         f"{f['umem']}\t{f['hint']}\t{f['ncall'][0]}\t{f['ncall'][1]}\t{f['gcall'][0]}\t{f['gcall'][1]}\t"
                         f"{f['game']}\t{f['ours']}\n")
    allf = [f for F in found for f in F["fs"]]
    c = lambda k: dict(collections.Counter(k(f) for f in allf).most_common())
    print(f"{nfun} functions checked; {len(found)} with a load-fill triple ({sum(F['only'] for F in found)} where "
          f"the triples explain every diff row); {len(allf)} triples; wrote {os.path.relpath(a.out, ROOT)}")
    print("  dir", c(lambda f: f["dir"]))
    print("  lkind", c(lambda f: f["dir"] + ":" + f["lkind"]))
    print("  xkind", c(lambda f: f["dir"] + ":" + f["xkind"]))
    print("  ukind", c(lambda f: f["dir"] + ":" + f["umem"]))
    print("  hint", c(lambda f: f["dir"] + ":" + f["hint"]))
    print("  ourcall", c(lambda f: f["dir"] + ":" + (f["ncall"][1].split(" ")[0] + (" pin" if " pin " in f["ncall"][1] else "")
                                                      if f["ncall"][1] else "none")))
    for F in found[:None if a.verbose else 40]:
        f = F["fs"][0]
        print(f"{F['va']:#010x} {F['tu']} score={F['score']} diff={F['ndiff']}{' ONLY' if F['only'] else ''} "
              f"n={len(F['fs'])} {f['dir']} {f['game']}  ||  {f['ours']}  call {f['ncall'][0]}:{f['ncall'][1]}")


if __name__ == "__main__":
    main()
