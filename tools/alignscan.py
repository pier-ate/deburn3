"""Stack-alignment scan of the original XBE (esc5; docs/research/ltcg-conventions.md R7b).

Under /LTCG, VC 7.1 keeps the stack 8- (or 16-) aligned across parts of the call graph. A function
in that "alignment mode" assumes its *frame base* (entry esp + 4 + its incoming stack-argument bytes)
is 8-aligned, and keeps esp 8-aligned *before pushing the outgoing arguments* of the calls it
aligns. The visible symptoms are a dead `push ecx` / `pop ecx` pad, a non-tail final call,
`sub esp,0xc` for an 8-byte local, an EBP frame without `and esp` (8-aligned local, aligned entry)
or, in a function that cannot trust its entry, `push ebp; mov ebp,esp; and esp,-8`.

For each function this tool simulates esp along the control flow and reports, for every call,
whether esp is aligned at that call under the "aligned entry" assumption (or relative to the
`and esp` of a realigning function):

    python tools/alignscan.py 0x877D0 [0x...]          # one line per function + its calls
    python tools/alignscan.py 0x877D0 --callers        # also the callers' alignment at their calls
    python tools/alignscan.py --all --csv out.csv      # every function (for statistics)

Columns: kind = realign8 / realign16 (`and esp`), ebp8 (EBP frame, no `and`), plain;
args = own incoming stack bytes; pad = a `push ecx` in the prologue that is popped again;
calls = A (aligned) / m (misaligned) / ? (unknown argument size, e.g. a virtual call with stack args).
mode = ALIGNED if every known call is aligned and at least one call needs it, MIS if some call
is misaligned, '-' for leaves. A function is "in alignment mode" when mode=ALIGNED *and* its
calls would be misaligned without the pad (see `parity`: the esp parity of the unpadded body).
"""
import argparse
import os
import sys

import capstone
from capstone import x86

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
import harness  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True

_xbe = None
_starts = None
_insn_cache = {}
_ret_cache = {}


def xbe():
    global _xbe
    if _xbe is None:
        _xbe = Xbe(repo_paths.orig("default.xbe"))
    return _xbe


def starts():
    global _starts
    if _starts is None:
        _starts = harness.original_function_starts()
    return _starts


def next_start(va):
    import bisect
    s = starts()
    i = bisect.bisect_right(s, va)
    return s[i] if i < len(s) else None


def insns(va):
    if va not in _insn_cache:
        try:
            code = xbe().read_va(va, 8192)
        except Exception:
            _insn_cache[va] = []
            return []
        _insn_cache[va] = harness.func_insns(code, va, next_start(va), limit=8192)
    return _insn_cache[va]


def ret_pop(va):
    """Bytes the function pops with `ret N` (0 for caller-pop), None if no ret found."""
    if va not in _ret_cache:
        r = None
        for i in insns(va):
            if i.mnemonic == "ret":
                r = i.operands[0].imm if i.operands else 0
                break
        _ret_cache[va] = r
    return _ret_cache[va]


def imm_op(i, k=1):
    return i.operands[k].imm if len(i.operands) > k and i.operands[k].type == x86.X86_OP_IMM else None


def is_reg(op, reg):
    return op.type == x86.X86_OP_REG and op.reg == reg


def simulate(va):
    """Walk the CFG tracking esp. Returns dict with kind, calls [(site, target|None, depth, realigned, cleanup)],
    pad flag. depth = bytes below the entry esp (or below the `and esp` point when realigned) at the call."""
    ins = insns(va)
    if not ins:
        return None
    by_addr = {i.address: k for k, i in enumerate(ins)}
    kind = "plain"
    ebp_depth = None
    realign = 0
    pad = False
    # prologue: push ebp / mov ebp,esp / and esp,-N
    for k in range(min(4, len(ins))):
        i = ins[k]
        if i.mnemonic == "and" and is_reg(i.operands[0], x86.X86_REG_ESP):
            realign = (-imm_op(i)) & 0xFFFFFFFF
    if len(ins) > 1 and ins[0].mnemonic == "push" and ins[0].op_str == "ebp" and ins[1].mnemonic == "mov" \
            and ins[1].op_str == "ebp, esp":
        kind = "realign%d" % realign if realign else "ebp8"
    elif realign:
        kind = "realign%d" % realign
    # pad: a `push ecx` among the first instructions (before any ecx write) that is not an argument push
    # and whose slot is never addressed (else it is a 4-byte local, e.g. 0x722C0's `mode`)
    pad_at = None
    for k in range(min(6, len(ins))):
        i = ins[k]
        if i.mnemonic == "push" and i.op_str == "ecx":
            nxt = ins[k + 1] if k + 1 < len(ins) else None
            if nxt is not None and nxt.mnemonic != "call":
                pad, pad_at = True, i.address
            break
        if i.mnemonic == "call":
            break
        regs_w = i.regs_access()[1]
        if x86.X86_REG_ECX in regs_w or x86.X86_REG_CX in regs_w or x86.X86_REG_CL in regs_w:
            break
    calls = []
    seen = {}
    pad_slot = None
    work = [(0, 0, False, None)]          # (index, depth, realigned, ebp_depth)
    while work:
        k, d, ra, ebd = work.pop()
        while 0 <= k < len(ins):
            i = ins[k]
            if i.address in seen:
                break
            seen[i.address] = (d, ra)
            m = i.mnemonic
            ops = i.operands
            if pad_at is not None and i.address == pad_at:
                pad_slot = (d + 4, ra)
            if pad and pad_slot is not None and ra == pad_slot[1]:
                for o in ops:
                    if o.type == x86.X86_OP_MEM and o.mem.base == x86.X86_REG_ESP and o.mem.index == 0                             and 0 <= o.mem.disp - d + pad_slot[0] <= 3:
                        pad = False
            if m == "push":
                d += 4
            elif m == "pop":
                if ops and is_reg(ops[0], x86.X86_REG_EBP) and False:
                    pass
                d -= 4
            elif m == "pushfd" or m == "pushal":
                d += 4 if m == "pushfd" else 32
            elif m == "sub" and ops and is_reg(ops[0], x86.X86_REG_ESP) and imm_op(i) is not None:
                d += imm_op(i)
            elif m == "add" and ops and is_reg(ops[0], x86.X86_REG_ESP) and imm_op(i) is not None:
                d -= imm_op(i)
            elif m == "and" and ops and is_reg(ops[0], x86.X86_REG_ESP):
                ra, d = True, 0
            elif m == "mov" and len(ops) == 2 and is_reg(ops[0], x86.X86_REG_EBP) and is_reg(ops[1], x86.X86_REG_ESP):
                ebd = (d, ra)
            elif m == "mov" and len(ops) == 2 and is_reg(ops[0], x86.X86_REG_ESP) and is_reg(ops[1], x86.X86_REG_EBP):
                if ebd is not None:
                    d, ra = ebd
            elif m == "lea" and ops and is_reg(ops[0], x86.X86_REG_ESP):
                mm = ops[1].mem
                if mm.base == x86.X86_REG_ESP and mm.index == 0:
                    d -= mm.disp
                elif mm.base == x86.X86_REG_EBP and ebd is not None and mm.index == 0:
                    d, ra = ebd[0] - mm.disp, ebd[1]
            elif m == "leave":
                if ebd is not None:
                    d, ra = ebd
                d -= 4
            elif m == "call":
                tgt = ops[0].imm if ops[0].type == x86.X86_OP_IMM else None
                cleanup = None
                for j in range(k + 1, min(k + 6, len(ins))):
                    nxt = ins[j]
                    if nxt.mnemonic == "add" and is_reg(nxt.operands[0], x86.X86_REG_ESP):
                        cleanup = imm_op(nxt)
                        break
                    if nxt.mnemonic in ("push", "pop", "call", "ret", "leave") or nxt.mnemonic.startswith("j") \
                            or x86.X86_REG_ESP in nxt.regs_access()[1]:
                        break
                calls.append((i.address, tgt, d, ra, cleanup))
                if tgt is not None:
                    rp = ret_pop(tgt)
                    if rp:
                        d -= rp
            elif m == "ret":
                break
            elif m.startswith("j"):
                if ops and ops[0].type == x86.X86_OP_IMM:
                    t = ops[0].imm
                    if t in by_addr:
                        if m == "jmp":
                            k = by_addr[t]
                            continue
                        work.append((by_addr[t], d, ra, ebd))
                    elif m == "jmp":
                        # tail call: counts as a call at depth d with the return address reused
                        calls.append((i.address, t, d, ra, "tail"))
                        break
                else:
                    if m == "jmp":
                        # jump table: follow its targets
                        if ops and ops[0].type == x86.X86_OP_MEM and ops[0].mem.scale == 4:
                            base = ops[0].mem.disp
                            o = 0
                            while True:
                                try:
                                    t = int.from_bytes(xbe().read_va(base + o, 4), "little")
                                except Exception:
                                    break
                                if t not in by_addr:
                                    break
                                work.append((by_addr[t], d, ra, ebd))
                                o += 4
                        break
            k += 1
    return {"kind": kind, "pad": pad, "calls": calls, "ret": ret_pop(va)}


_args_cache = {}


def incoming_args(va, callers_index=None):
    """The function's own stack-argument bytes: `ret N` if callee-pop, else the callers' cleanup."""
    r = ret_pop(va)
    if r:
        return r
    if callers_index and va in callers_index:
        cl = [c for (_, c) in callers_index[va] if isinstance(c, int)]
        if cl:
            return max(set(cl), key=cl.count)
    return 0


def call_args(tgt, cleanup):
    if isinstance(cleanup, int):
        return cleanup
    if cleanup == "tail":
        return None
    if tgt is None:
        return None
    rp = ret_pop(tgt)
    if rp is None:
        return None
    return rp            # 0 for caller-pop with no `add esp` after the call (no stack args, or popped later)


def analyse(va, callers_index=None, mod=8):
    s = simulate(va)
    if s is None:
        return None
    argsF = incoming_args(va, callers_index)
    res = []
    for site, tgt, d, ra, cleanup in s["calls"]:
        if cleanup == "tail":
            res.append((site, tgt, "T"))
            continue
        a = call_args(tgt, cleanup)
        if a is None:
            res.append((site, tgt, "?"))
            continue
        if ra:
            ok = (a - d) % mod == 0
        else:
            ok = (a - d - 4 - argsF) % mod == 0
        res.append((site, tgt, "A" if ok else "m"))
    flags = [r[2] for r in res if r[2] in "Am"]
    mode = "-" if not flags else ("ALIGNED" if all(f == "A" for f in flags) else ("MIS" if all(f == "m" for f in flags) else "MIXED"))
    return {"va": va, "kind": s["kind"], "pad": s["pad"], "args": argsF, "calls": res, "mode": mode}


def build_callers_index():
    idx = {}
    for f in starts():
        if not (0x11000 <= f < 0x2CC200):
            continue
        s = simulate(f)
        if not s:
            continue
        for site, tgt, d, ra, cleanup in s["calls"]:
            if tgt is not None:
                idx.setdefault(tgt, []).append((f, cleanup))
    return idx


_cidx_cache = None


def callers_index_cached():
    """build_callers_index(), cached in build/alignscan_callers.json (about 30 s to rebuild)."""
    global _cidx_cache
    if _cidx_cache is None:
        import json
        path = os.path.join(ROOT, "build", "alignscan_callers.json")
        if os.path.exists(path):
            raw = json.load(open(path))
            _cidx_cache = {int(k): [tuple(x) for x in v] for k, v in raw.items()}
        else:
            _cidx_cache = build_callers_index()
            os.makedirs(os.path.dirname(path), exist_ok=True)
            json.dump({str(k): v for k, v in _cidx_cache.items()}, open(path, "w"))
    return _cidx_cache


ALIGN_W_KINDS = ("ebp8", "realign8", "realign16")   # realign16 counts only if it also holds an 8-aligned object


def hint(va):
    """One-line R7b alignment hint for ctxpack/convprobe (docs/research/ltcg-conventions.md R7b), or None."""
    cidx = callers_index_cached()
    r = analyse(va, cidx)
    if r is None or not r["calls"] and r["kind"] == "plain" and not r["pad"]:
        return None
    callees = sorted({t for _, t, c in r["calls"] if t and c == "A"})
    wcallees = []
    for t in callees:
        st = simulate(t)
        if st and st["kind"] in ALIGN_W_KINDS:
            wcallees.append("%#x(%s)" % (t, st["kind"]))
    callers = sorted({c for c, _ in cidx.get(va, [])})
    cmodes = []
    for c in callers[:6]:
        rc = analyse(c, cidx)
        if rc:
            here = ",".join(x[2] for x in rc["calls"] if x[1] == va)
            cmodes.append("%#x %s%s at-call=%s" % (c, rc["kind"], "+pad" if rc["pad"] else "", here))
    who = ("; callers: " + "; ".join(cmodes)) if cmodes else "; no direct callers (virtual/callback)"
    wc = (" Callees with an 8-aligned frame (give their stand-ins ALIGN_NEED()): " + ", ".join(wcallees) + ".") if wcallees else ""
    k = r["kind"]
    if k.startswith("realign"):
        n = k[len("realign"):]
        return ("`and esp,-%s` frame: entry not aligned (R7b). It holds a live aligned local, or it is a provider "
                "(>= 4 of: its own aligned object + direct callees holding one; ALIGN_NEED() in those stand-ins, "
                "CONV_ALIGN_NEED() for a deleted own temporary). Do not call it from an aligned context "
                "(provider HarnessEntry); ALIGN_UNTRUSTED_CALL if needed.%s mode=%s%s" % (n, wc, r["mode"], who))
    if k == "ebp8" or r["pad"]:
        what = "EBP frame without `and esp` (an 8-aligned local)" if k == "ebp8" else "dead `push ecx` pad / non-tail calls"
        return ("%s: entry-aligned (R7b). Needs an aligned caller: call it directly from a provider (ALIGN_PROVIDER() "
                "in HarnessEntry or a noinline helper, harness/common/align.h), and it pads only for callees holding an "
                "8-aligned object (ALIGN_NEED() in their stand-ins, or CONV_ALIGN_NEED() in a src callee).%s mode=%s%s"
                % (what, wc, r["mode"], who))
    if r["mode"] == "MIS" and wcallees:
        return ("calls aligned-frame callees misaligned: not entry-aligned (R7b); keep it away from providers.%s%s"
                % (wc, who))
    return None


def fmt(r):
    calls = " ".join("%s:%s" % (("%x" % t) if t else "ind", c) for _, t, c in r["calls"])
    return "0x%06X %-9s args=%-2d pad=%-3s mode=%-7s calls: %s" % (r["va"], r["kind"], r["args"],
                                                                 "yes" if r["pad"] else "no", r["mode"], calls)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("vas", nargs="*")
    ap.add_argument("--callers", action="store_true", help="also show each direct caller")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--csv")
    ap.add_argument("--hint", action="store_true", help="print the R7b harness hint (as ctxpack does)")
    args = ap.parse_args()
    cidx = build_callers_index() if (args.callers or args.all) else None
    if args.all:
        out = open(args.csv, "w") if args.csv else sys.stdout
        out.write("va,kind,pad,args,mode,ncalls,nA,nm,callers\n")
        for f in starts():
            if not (0x11000 <= f < 0x2CC200):
                continue
            r = analyse(f, cidx)
            if r is None:
                continue
            nA = sum(1 for c in r["calls"] if c[2] == "A")
            nm = sum(1 for c in r["calls"] if c[2] == "m")
            ncallers = len(cidx.get(f, []))
            out.write("0x%06X,%s,%d,%d,%s,%d,%d,%d,%d\n" % (f, r["kind"], r["pad"], r["args"], r["mode"],
                                                          len(r["calls"]), nA, nm, ncallers))
        return
    if args.hint:
        for a in args.vas:
            print("%s: %s" % (a, hint(int(a, 16)) or "-"))
        return
    for a in args.vas:
        va = int(a, 16)
        r = analyse(va, cidx)
        if r is None:
            print("0x%06X: no code" % va)
            continue
        print(fmt(r))
        if args.callers and cidx:
            # (esc697) a call-site entry can carry None beside an int (a VA without a callers row): sort by a
            # total key instead of comparing (int, None) tuples
            for (c, cl) in sorted(set(cidx.get(va, [])), key=lambda t: (t[0], t[1] is not None, t[1] or 0)):
                rc = analyse(c, cidx)
                if rc is None:
                    continue
                here = [x[2] for x in rc["calls"] if x[1] == va]
                print("    caller 0x%06X %-9s mode=%-7s pad=%-3s at-this-call=%s" % (c, rc["kind"], rc["mode"],
                      "yes" if rc["pad"] else "no", ",".join(here)))


if __name__ == "__main__":
    main()
