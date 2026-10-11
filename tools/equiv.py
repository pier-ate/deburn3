"""Equivalence levels for NONMATCHING functions: a "port-ready" measure beside the harness match count.

The harness (tools/harness.py) says MATCH or differs. Many functions that differ are still the same program:
the same instructions with other registers, or two independent instructions swapped. This classifies each
harness-differing function (original vs our harness-compiled code) into a level:

  exact     harness MATCH (the DLL was rebuilt since build/progress.json said otherwise).
  regalloc  same instructions in the same order; registers differ by one consistent bijective renaming
            (ESP/EBP fixed, x87 st(i) fixed, XMM renamed within XMM, GPR sub-registers renamed with their
            parent and kind), addresses masked but mapped 1:1 as the harness does, encodings may differ.
  names     as regalloc/reorder, but the 1:1 address mapping breaks (a callee or global maps to two
            addresses). Each conflicting pair is resolved to an original VA through our symbols (src
            FUNCTION annotations, stand-in comments/names like Func_167CE0 or g_752D80, config/symbols.csv):
            same original address = proved; otherwise it is listed in `unverified`.
  reorder   same instructions, different order inside basic blocks, accepted only when the per-block
            dataflow graphs are isomorphic under the renaming (every register/flags/memory/x87 input comes
            from the corresponding producer or from block entry; stores, calls and x87 ops keep their order,
            loads don't cross them; the same last writer of every resource at block exit; every branch to
            the corresponding block).
  different anything else, with a reason kind: constant, branch, call, count, convention, operand, other.
  missing   our build lacks the function (symbol not found or ambiguous in the harness map).

LTCG caveat (mandatory): under /LTCG a register difference at the function boundary is a calling-convention
difference that changes the callers. A renaming is accepted only if it fixes every register the original
reads on entry (own must-defined analysis plus tools/convprobe.py's reg-in/xmm-in, which follows registers
forwarded to callees), every return register the original's callers read after the call (EAX unless every
direct caller provably ignores it; EDX/XMM0 when a caller reads them), and maps the set of registers the
function clobbers (writes without saving) onto itself. convprobe's conventions must also agree.

Only the final full-link SHA-1 proves anything; this is a behaviour measure for the MVP build and the PC port.

usage:
  python tools/equiv.py <tu-substring>...            per-function level lines for matching TUs
  python tools/equiv.py --all [--jobs N]             every TU with non-matching functions; writes
                                                     build/progress/equiv.json and prints totals
  --rebuild   always rebuild the TUs' harness DLLs (into build/equiv/build/)
  --show      print the per-function detail (first mismatch, renaming)

DLL source: build/equiv/build/<tu>/ when its stamp matches the TU's input hash (tools/progress.py's), else
build/harness/<tu>/ when its case.dll is newer than every input file, else a fresh harness build into
build/equiv/build/<tu>/ (never into build/harness/, which other runs share).
"""
import argparse
import bisect
import concurrent.futures
import contextlib
import csv
import glob
import io
import json
import os
import re
import sys
import time

import capstone
from capstone import x86

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness  # noqa: E402

ROOT = harness.ROOT
OUT_JSON = os.path.join(ROOT, "build", "progress", "equiv.json")
EQ_DIR = os.path.join(ROOT, "build", "equiv")
md = harness.md

# ---------------------------------------------------------------------------------------------------------------
# registers

GPR32 = ["eax", "ecx", "edx", "ebx", "esi", "edi"]          # renameable general registers
XMM = [f"xmm{i}" for i in range(8)]
RENAMEABLE = set(GPR32) | set(XMM)
CALLEE_SAVED = {"ebx", "esi", "edi", "ebp"}
REG_INFO = {}                                                 # name -> (parent, kind)
for _p, _subs in {"eax": ("ax", "al", "ah"), "ecx": ("cx", "cl", "ch"), "edx": ("dx", "dl", "dh"),
                  "ebx": ("bx", "bl", "bh"), "esi": ("si", None, None), "edi": ("di", None, None),
                  "ebp": ("bp", None, None), "esp": ("sp", None, None)}.items():
    REG_INFO[_p] = (_p, "32")
    REG_INFO[_subs[0]] = (_p, "16")
    if _subs[1]:
        REG_INFO[_subs[1]] = (_p, "lo8")
        REG_INFO[_subs[2]] = (_p, "hi8")
for _x in XMM:
    REG_INFO[_x] = (_x, "128")


def parent(r):
    if r in REG_INFO:
        return REG_INFO[r][0]
    if r in ("eflags", "flags"):
        return "flags"
    return r


def rclass(r):
    return "x" if r.startswith("xmm") else "g"


PARTIAL_FLAGS = {"inc", "dec", "rcl", "rcr", "rol", "ror", "bt", "bts", "btr", "btc"}
COUNT_SHIFTS = {"shl", "shr", "sar", "sal", "shld", "shrd"}
STRING_OPS = re.compile(r"^(rep\w* )?(movs|stos|lods|scas|cmps)")
ALL_LIVE = set(GPR32) | {"esp", "ebp"} | set(XMM) | {"fpu"}


class Insn:
    """One decoded instruction, normalised for comparison."""
    __slots__ = ("addr", "size", "mn", "ops", "regs_r", "regs_w", "res_r", "res_w", "kind", "target", "tidx",
                 "table", "idx", "text")

    def __repr__(self):
        return f"<{self.idx}:{self.addr:#x} {self.text}>"


def _decode_one(ins):
    n = Insn()
    n.addr, n.size, n.mn, n.text = ins.address, ins.size, ins.mnemonic, f"{ins.mnemonic} {ins.op_str}"
    n.target = n.tidx = n.table = None
    ops = []
    for op in ins.operands:
        if op.type == x86.X86_OP_REG:
            ops.append(("reg", ins.reg_name(op.reg), op.size))
        elif op.type == x86.X86_OP_IMM:
            ops.append(("imm", op.imm & 0xFFFFFFFF, op.size))
        elif op.type == x86.X86_OP_MEM:
            m = op.mem
            ops.append(("mem", ins.reg_name(m.segment) if m.segment else None, ins.reg_name(m.base) if m.base else None,
                        ins.reg_name(m.index) if m.index else None, m.scale, m.disp & 0xFFFFFFFF, op.size,
                        op.access))
        else:
            ops.append(("?",))
    n.ops = ops
    try:
        r, w = ins.regs_access()
    except capstone.CsError:
        r, w = [], []
    rr = [ins.reg_name(x) for x in r]
    ww = [ins.reg_name(x) for x in w]
    n.regs_r = sorted({x for x in rr if x not in ("eip", "fpsw", "eflags", "flags")})
    n.regs_w = sorted({x for x in ww if x not in ("eip", "fpsw", "eflags", "flags")})
    mn = ins.mnemonic
    # kind
    is_jump = mn.startswith("j") or mn.startswith("loop")
    imm_target = bool(ins.operands) and ins.operands[0].type == x86.X86_OP_IMM
    if mn == "call":
        n.kind = "call"
    elif mn == "ret":
        n.kind = "ret"
    elif mn == "jmp":
        n.kind = "jmp" if imm_target else "ijmp"
    elif is_jump:
        n.kind = "jcc"
    else:
        n.kind = None
    if n.kind in ("call", "jmp", "jcc") and imm_target:
        n.target = ins.operands[0].imm & 0xFFFFFFFF
    # dataflow resources
    res_r = {parent(x) for x in rr if x not in ("eip", "fpsw")}
    res_w = {parent(x) for x in ww if x not in ("eip", "fpsw")}
    for x in ww:                                  # a sub-register write keeps the rest of its parent
        if x in REG_INFO and REG_INFO[x][1] in ("16", "lo8", "hi8"):
            res_r.add(REG_INFO[x][0])
    if len(ops) == 2 and mn in ("xor", "sub", "pxor", "xorps", "xorpd") and ops[0] == ops[1] and ops[0][0] == "reg":
        res_r.discard(parent(ops[0][1]))          # zeroing idiom: no input
    if "flags" in res_w and (mn in PARTIAL_FLAGS or (mn in COUNT_SHIFTS and any(o[0] == "reg" and o[1] == "cl" for o in ops))):
        res_r.add("flags")                        # partial / conditional flag writers keep the others
    mem_r = any(o[0] == "mem" and o[7] & capstone.CS_AC_READ for o in ops if mn != "lea" and not mn.startswith("nop"))
    mem_w = any(o[0] == "mem" and o[7] & capstone.CS_AC_WRITE for o in ops if mn != "lea" and not mn.startswith("nop"))
    if mn in ("push", "pushal", "pushfd", "pushf") or STRING_OPS.match(mn) and mn.lstrip("rep ").startswith(("movs", "stos")):
        mem_w = True
    if mn in ("pop", "popal", "popfd", "popf", "ret", "leave") or STRING_OPS.match(mn):
        mem_r = True
    if mem_r or mem_w:
        res_r.add("mem")
    if mem_w:
        res_w.add("mem")                          # stores read the previous store: they stay in order
    if mn.startswith("f") and mn not in ("femms",):
        res_r.add("fpu")
        res_w.add("fpu")                          # x87 is a stack: keep all x87 ops in order
    if n.kind == "call" or (n.kind in ("jmp", "ijmp")):
        # an out-of-line callee: may read any register (LTCG custom conventions) and memory, may write the
        # scratch set; a jmp leaving the function (tail call) is a call + ret. In-function jmps are fixed below.
        res_r |= ALL_LIVE | {"mem"}
        res_w |= {"eax", "ecx", "edx", "flags", "fpu", "mem"} | set(XMM)
    if n.kind == "ret":
        res_r |= ALL_LIVE | {"mem"}
    n.res_r, n.res_w = res_r, res_w
    return n


def decode(insns, read=None):
    """Normalise a capstone instruction list (one function). `read(va, n)` lets jump tables be followed."""
    out = [_decode_one(i) for i in insns]
    if not out:
        return out
    by_addr = {n.addr: k for k, n in enumerate(out)}
    lo, hi = out[0].addr, out[-1].addr + out[-1].size
    for k, n in enumerate(out):
        n.idx = k
        if n.target is not None and n.kind in ("jmp", "jcc"):
            if n.target in by_addr:
                n.tidx = by_addr[n.target]
                if n.kind == "jmp":                # an in-function jmp transfers nothing
                    n.res_r, n.res_w = set(), set()
            elif lo <= n.target < hi:
                n.tidx = ("mid", n.target - lo)
            elif n.kind == "jcc":              # a conditional tail call: a call + ret on that path
                n.res_r = n.res_r | ALL_LIVE | {"mem"}
        if n.kind == "ijmp" and read is not None and n.ops and n.ops[0][0] == "mem":
            _, seg, base, index, scale, disp = n.ops[0][:6]
            if scale == 4 and base is None and index is not None and lo < disp < lo + 0x8000:
                tab = []
                try:
                    data = read(disp, 4 * 512)
                except Exception:
                    data = b""
                for o in range(0, len(data) - 3, 4):
                    t = int.from_bytes(data[o:o + 4], "little")
                    if t not in by_addr:
                        break
                    tab.append(by_addr[t])
                if tab:
                    n.table = tab
                    n.res_r, n.res_w = {parent(index), "mem"}, set()
    return out


# ---------------------------------------------------------------------------------------------------------------
# renaming

class Sigma:
    """A partial bijection orig register -> new register (parents)."""
    __slots__ = ("f", "b")

    def __init__(self, f=None, b=None):
        self.f, self.b = dict(f or {}), dict(b or {})

    def copy(self):
        return Sigma(self.f, self.b)

    def bind(self, a, c):
        """Bind parent a -> c; False on conflict. Non-renameable registers must be equal."""
        if a not in RENAMEABLE or c not in RENAMEABLE:
            return a == c
        if rclass(a) != rclass(c):
            return False
        if self.f.get(a, c) != c or self.b.get(c, a) != a:
            return False
        self.f[a] = c
        self.b[c] = a
        return True

    def map(self, r):
        return self.f.get(r, r)

    def moved(self):
        return {a: c for a, c in self.f.items() if a != c}


class Mismatch(Exception):
    def __init__(self, kind, msg):
        super().__init__(msg)
        self.kind = kind


def in_img(v, img):
    return img[0] <= v < img[1]


def _num(a, c, pairs, oimg, nimg, kind):
    if a == c and not (in_img(a, oimg) and in_img(c, nimg)):
        return
    if in_img(a, oimg) and in_img(c, nimg):
        pairs.append((a, c))
        return
    raise Mismatch(kind, f"{a:#x} vs {c:#x}")


def _reg(sig, a, c):
    if a is None or c is None:
        if a != c:
            raise Mismatch("operand", f"{a} vs {c}")
        return
    ia, ic = REG_INFO.get(a), REG_INFO.get(c)
    if ia and ic:
        if ia[1] != ic[1] or not sig.bind(ia[0], ic[0]):
            why = f" (already {ia[0]}->{sig.f[ia[0]]})" if ia[0] in sig.f else \
                f" (already {sig.b[ic[0]]}->{ic[0]})" if ic[0] in sig.b else ""
            raise Mismatch("operand", f"{a} vs {c}{why}")
    elif a != c:
        raise Mismatch("operand", f"{a} vs {c}")


def insn_equiv(o, n, sig, oimg, nimg):
    """Check o ~ n under sig (extended in place). Returns the address pairs. Raises Mismatch."""
    pairs = []
    if o.mn != n.mn:
        kind = "call" if "call" in (o.kind, n.kind) else "branch" if (o.kind or n.kind) else "other"
        raise Mismatch(kind, f"{o.text} vs {n.text}")
    if o.kind in ("call", "jmp", "jcc") and o.target is not None:
        if n.target is None:
            raise Mismatch("call" if o.kind == "call" else "branch", f"{o.text} vs {n.text}")
        if o.tidx is not None or n.tidx is not None:
            if o.tidx != n.tidx:
                raise Mismatch("branch", f"{o.text} -> #{o.tidx} vs {n.text} -> #{n.tidx}")
        else:
            _num(o.target, n.target, pairs, oimg, nimg, "call" if o.kind == "call" else "branch")
    else:
        if len(o.ops) != len(n.ops):
            raise Mismatch("operand", f"{o.text} vs {n.text}")
        for a, c in zip(o.ops, n.ops):
            if a[0] != c[0]:
                raise Mismatch("operand", f"{o.text} vs {n.text}")
            if a[0] == "reg":
                _reg(sig, a[1], c[1])
            elif a[0] == "imm":
                _num(a[1], c[1], pairs, oimg, nimg, "constant")
            elif a[0] == "mem":
                if a[1] != c[1] or a[4] != c[4] or a[6] != c[6]:
                    raise Mismatch("operand", f"{o.text} vs {n.text}")
                _reg(sig, a[2], c[2])
                _reg(sig, a[3], c[3])
                _num(a[5], c[5], pairs, oimg, nimg, "operand")
        if o.table is not None or n.table is not None:
            if o.table != n.table:
                raise Mismatch("branch", f"jump table {o.table} vs {n.table}")
    # implicit registers (cdq's EDX, rep movsd's ESI/EDI/ECX, mul's EDX:EAX) are fixed by the opcode: a register
    # used only implicitly must map to itself, and the whole read/write sets must correspond under the renaming
    for ra, rc in ((o.regs_r, n.regs_r), (o.regs_w, n.regs_w)):
        pa, pc = {parent(x) for x in ra}, {parent(x) for x in rc}
        for x in sorted(pa):
            if x in RENAMEABLE and x not in sig.f and not sig.bind(x, x):
                raise Mismatch("operand", f"implicit {x}: {o.text} vs {n.text}")
        if {sig.map(x) for x in pa} != pc:
            raise Mismatch("operand", f"register sets {o.text} vs {n.text}")
    return pairs


def aligned(o, n, oimg, nimg):
    """Same order: (sigma, pairs). Raises Mismatch at the first difference."""
    if len(o) != len(n):
        # still find a first mismatch for the reason, but the verdict is count
        sig, k = Sigma(), 0
        try:
            for k in range(min(len(o), len(n))):
                insn_equiv(o[k], n[k], sig, oimg, nimg)
        except Mismatch as e:
            raise Mismatch("count", f"{len(o)} vs {len(n)} instructions; first difference #{k}: {e}")
        raise Mismatch("count", f"{len(o)} vs {len(n)} instructions")
    sig, pairs = Sigma(), []
    for k in range(len(o)):
        try:
            pairs += insn_equiv(o[k], n[k], sig, oimg, nimg)
        except Mismatch as e:
            raise Mismatch(e.kind, f"#{k}: {e}")
    return sig, pairs


# ---------------------------------------------------------------------------------------------------------------
# basic blocks and the dataflow (reorder) check

def leaders(ins):
    L = {0}
    for k, n in enumerate(ins):
        if n.kind in ("jmp", "jcc", "ijmp", "ret") and k + 1 < len(ins):
            L.add(k + 1)
        if isinstance(n.tidx, int):
            L.add(n.tidx)
        if n.table:
            L.update(n.table)
    return sorted(L)


def blocks(ins):
    L = leaders(ins) + [len(ins)]
    return [(L[i], L[i + 1]) for i in range(len(L) - 1)]


def producers(block):
    """Per instruction: {resource: producer local index or None (block entry)}; and last writers."""
    last, out = {}, []
    for k, n in enumerate(block):
        out.append({r: last.get(r) for r in n.res_r})
        for r in n.res_w:
            last[r] = k
    return out, last


def _rmap(sig, r):
    return sig.map(r) if r in RENAMEABLE else r


STEP_CAP = 200000


def match_block(ob, nb, sig, oimg, nimg, steps):
    """Find a permutation of nb matching ob's dataflow graph. Returns (pi, sig, pairs) or None."""
    po, lo = producers(ob)
    pn, ln = producers(nb)
    m = len(ob)
    cand_key = lambda x: (x.mn, tuple(op[0] for op in x.ops))
    pi, used = [None] * m, [False] * m

    def rec(k, sig, pairs):
        if k == m:
            # same last writer of every resource at block exit
            for r, w in lo.items():
                if r in RENAMEABLE and r not in sig.f:
                    return None
                if ln.get(_rmap(sig, r)) != pi[w]:
                    return None
            if len(ln) != len(lo):
                return None
            return list(pi), sig, pairs
        o = ob[k]
        for j in range(m):
            if used[j] or cand_key(nb[j]) != cand_key(o):
                continue
            steps[0] += 1
            if steps[0] > STEP_CAP:
                return None
            s2 = sig.copy()
            try:
                pr = insn_equiv(o, nb[j], s2, oimg, nimg)
            except Mismatch:
                continue
            if len(po[k]) != len(pn[j]):
                continue
            ok = True
            for r, p in po[k].items():
                rr = _rmap(s2, r)
                if rr not in pn[j] or pn[j][rr] != (None if p is None else pi[p]):
                    ok = False
                    break
            if not ok:
                continue
            pi[k], used[j] = j, True
            res = rec(k + 1, s2, pairs + pr)
            if res is not None:
                return res
            pi[k], used[j] = None, False
        return None

    return rec(0, sig, [])


def reorder(o, n, oimg, nimg):
    """Blockwise dataflow-isomorphism. Returns (sigma, pairs) or raises Mismatch."""
    if len(o) != len(n):
        raise Mismatch("count", f"{len(o)} vs {len(n)} instructions")
    bo, bn = blocks(o), blocks(n)
    if bo != bn:
        raise Mismatch("branch", "basic-block structure differs")
    sig, pairs, steps = Sigma(), [], [0]
    for (a, b) in bo:
        r = match_block(o[a:b], n[a:b], sig, oimg, nimg, steps)
        if r is None:
            raise Mismatch("other" if steps[0] > STEP_CAP else "operand",
                           f"block #{a}-#{b - 1}: no dataflow-isomorphic order")
        _, sig, pr = r
        pairs += pr
    return sig, pairs


# ---------------------------------------------------------------------------------------------------------------
# convention (the LTCG boundary)

def successors(ins, blks):
    start = {a: i for i, (a, b) in enumerate(blks)}
    out = []
    for i, (a, b) in enumerate(blks):
        last = ins[b - 1]
        s = []
        if last.kind not in ("jmp", "ijmp", "ret") and i + 1 < len(blks):
            s.append(i + 1)
        if isinstance(last.tidx, int) and last.tidx in start:
            s.append(start[last.tidx])
        if last.table:
            s += [start[t] for t in last.table if t in start]
        out.append(s)
    return out


def local_reg_in(ins):
    """Renameable registers read before being defined on some path from the entry. Pushes of callee-saved
    registers are saves, not reads; calls define the scratch registers but read nothing here (forwarded
    arguments come from convprobe)."""
    if not ins:
        return set()
    blks = blocks(ins)
    succ = successors(ins, blks)
    ALL = set(RENAMEABLE)
    din = [set() if i == 0 else set(ALL) for i in range(len(blks))]
    inputs = set()
    for _ in range(len(blks) + 2):
        changed = False
        for i, (a, b) in enumerate(blks):
            d = set(din[i])
            for n in ins[a:b]:
                reads = set() if n.kind in ("call", "jmp", "ijmp", "ret") else \
                    {r for r in n.res_r if r in RENAMEABLE}
                if n.mn == "push" and n.ops and n.ops[0][0] == "reg" and parent(n.ops[0][1]) in CALLEE_SAVED:
                    reads = set()
                inputs |= reads - d
                if n.kind == "call":
                    d |= {"eax", "ecx", "edx"} | set(XMM)
                else:
                    d |= {r for r in n.res_w if r in RENAMEABLE}
            for s in succ[i]:
                nd = din[s] & d
                if nd != din[s]:
                    din[s] = nd
                    changed = True
        if not changed:
            break
    return inputs


def clobbered(ins, callee_conv=None):
    """(own, callees): renameable registers the function writes and doesn't save (push ... pop), and what its
    callees clobber (callee_conv's clobber set, else the scratch set EAX/ECX/EDX/XMM). The callees are the
    same on both sides, so only `own` is renamed."""
    w, cw = set(), set()
    pushed, popped = set(), set()
    for n in ins:
        if n.kind == "call" or (n.kind in ("jmp", "jcc") and n.tidx is None) or (n.kind == "ijmp" and not n.table):
            info = callee_conv(n.target) if callee_conv and n.target is not None else None
            cw |= {r for r in (info[1] if info else {"eax", "ecx", "edx"} | set(XMM)) if r in RENAMEABLE}
            continue
        w |= {r for r in n.res_w if r in RENAMEABLE}
        if n.mn in ("push", "pop") and n.ops and n.ops[0][0] == "reg":
            (pushed if n.mn == "push" else popped).add(parent(n.ops[0][1]))
    saved = pushed & popped
    return w - saved, cw - saved


def convention_check(o, sig, fixed_extra=(), ret_live=None, callee_conv=None):
    """None if the renaming keeps the function boundary, else a message. callee_conv(orig target or None) ->
    (reg_in, clobbers) of an original callee, or None if unknown: the registers a callee reads must not be
    renamed (they are its arguments), and a register renamed onto one the callee clobbers must not be one the
    callee preserves (it may be live across the call). Unknown and indirect callees fix ECX and EDX (an
    indirect call uses a declared convention: thiscall/fastcall)."""
    fixed = local_reg_in(o) | set(fixed_extra)
    if ret_live is None:
        ret_live = {"eax"}
    fixed |= set(ret_live)
    if callee_conv is not None:
        for n in o:
            is_call = n.kind == "call" or (n.kind in ("jmp", "jcc") and n.tidx is None) or \
                (n.kind == "ijmp" and not n.table)
            if not is_call:
                continue
            info = callee_conv(n.target) if n.target is not None else None
            if info is None:
                fixed |= {"ecx", "edx"}
                continue
            reg_in, clob = info
            fixed |= set(reg_in)
            for r, c in sig.moved().items():
                if r not in clob and c in clob:
                    return f"{r}->{c} across call {n.text}: the callee clobbers {c} but preserves {r}"
    for r in sorted(fixed):
        if r in RENAMEABLE and (sig.f.get(r, r) != r or sig.b.get(r, r) != r):
            return f"boundary register {r} renamed ({r}->{sig.f.get(r, '?')}, {sig.b.get(r, '?')}->{r})"
    own, callees = clobbered(o, callee_conv)
    if {sig.map(r) for r in own} | callees != own | callees:
        return "clobber set changes: " + ",".join(f"{r}->{sig.map(r)}" for r in sorted(own) if sig.map(r) != r)
    return None


# ---------------------------------------------------------------------------------------------------------------
# the classifier

def classify(o_raw, n_raw, oimg, nimg, *, read_o=None, read_n=None, conv_o=None, conv_n=None, ret_live=None,
             resolve=None, harness_ok=None, callee_conv=None):
    """Level of our function n_raw against the original o_raw (capstone instruction lists).
    conv_o/conv_n: tools/convprobe.py analyse() results (optional); ret_live: return registers the original's
    callers read (None = conservative EAX); resolve(new_addr) -> original VA or None; callee_conv: see
    convention_check (None = callees not checked, for synthetic tests).
    Returns dict(level, reason, detail, unverified)."""
    if harness_ok is None:
        with contextlib.redirect_stdout(io.StringIO()):
            harness_ok = harness.compare(o_raw, n_raw, oimg, nimg, False)
    if harness_ok:
        return dict(level="exact", reason="", detail="", unverified=[])
    o, n = decode(o_raw, read_o), decode(n_raw, read_n)
    conv_msg = None
    if conv_o and conv_n:
        import convprobe
        if not convprobe.same_conv(conv_o, conv_n):
            conv_msg = f"convprobe: {convprobe.fmt_conv(conv_o)}  vs  {convprobe.fmt_conv(conv_n)}"
    level = None
    try:
        sig, pairs = aligned(o, n, oimg, nimg)
        level = "regalloc"
    except Mismatch as e:
        first = e
        try:
            sig, pairs = reorder(o, n, oimg, nimg)
            level = "reorder"
        except Mismatch:
            pass
    if level is None:
        if conv_msg:
            return dict(level="different", reason="convention", detail=conv_msg + f"; {first}", unverified=[])
        return dict(level="different", reason=first.kind, detail=str(first), unverified=[])
    extra = set()
    if conv_o:
        extra = {r for r in conv_o["reg_in"] + conv_o["xmm_in"] if r in RENAMEABLE}
    msg = convention_check(o, sig, extra, ret_live, callee_conv)
    if msg or conv_msg:
        return dict(level="different", reason="convention", detail=msg or conv_msg, unverified=[])
    # addresses: wrong callees (resolved) are different; a broken 1:1 mapping is the names level
    wrong = []
    if resolve:
        calls = {(a.target, b.target) for a, b in zip(o, n) if a.kind == "call"} if level == "regalloc" else set()
        for a, c in sorted(set(pairs)):
            r = resolve(c)
            if r is not None and r != a and (a, c) in calls:
                wrong.append(f"call orig {a:#x} -> ours resolves to {r:#x}")
    if wrong:
        return dict(level="different", reason="call", detail="; ".join(wrong), unverified=[])
    fatal, _ = harness.mapping_conflicts(pairs)
    detail = (f"renaming {sig.moved()}" if sig.moved() else "") if level == "regalloc" else f"reordered; renaming {sig.moved()}"
    if fatal:
        bad = set()
        fwd, back = {}, {}
        for a, c in pairs:
            fwd.setdefault(a, set()).add(c)
            back.setdefault(c, set()).add(a)
        for a, cs in fwd.items():
            for c in cs:
                if len(cs) > 1 or len(back[c]) > 1:
                    r = resolve(c) if resolve else None
                    if r != a:
                        bad.add(f"orig {a:#x} ~ ours {c:#x}" + (f" (resolves to {r:#x})" if r is not None else ""))
        return dict(level="names", reason="", detail=detail + "; mapping conflicts: " + "; ".join(sorted(set(fatal))[:4]),
                    unverified=sorted(bad))
    return dict(level=level, reason="", detail=detail, unverified=[])


# ---------------------------------------------------------------------------------------------------------------
# return registers the original's callers read (call-site scan of the original)

def _callers_index():
    path = os.path.join(EQ_DIR, "callers.json")
    xbe_path = os.path.join(ROOT, "orig", "default.xbe")
    stamp = f"{os.path.getsize(xbe_path)}/{os.stat(xbe_path).st_mtime_ns}"
    try:
        d = json.load(open(path))
        if d.get("stamp") == stamp:
            return {int(k): v for k, v in d["callers"].items()}
    except (OSError, ValueError):
        pass
    from xbe import Xbe
    x = Xbe(xbe_path)
    lo, hi = 0x11000, 0x2CC200
    code = x.read_va(lo, hi - lo)
    cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    idx, off = {}, 0
    while off < len(code):
        last = off
        for a, size, mn, op in cs.disasm_lite(code[off:], lo + off):
            last = a - lo + size
            if mn == "call" and op.startswith("0x"):
                idx.setdefault(int(op, 16), []).append(a + size)
        off = last if last > off else off + 1
    os.makedirs(EQ_DIR, exist_ok=True)
    tmp = path + f".{os.getpid()}.tmp"
    json.dump({"stamp": stamp, "callers": {str(k): v for k, v in idx.items()}}, open(tmp, "w"))
    os.replace(tmp, path)
    return idx


_CALLERS = None


def return_live(xbe, va):
    """{eax, edx, xmm0} subset that some direct caller of va reads after the call. EAX is live unless every
    direct caller provably writes it before reading (no callers = unknown = live)."""
    global _CALLERS
    if _CALLERS is None:
        _CALLERS = _callers_index()
    sites = _CALLERS.get(va, [])
    if not sites:
        return {"eax"}
    live = set()
    for s in sites[:40]:
        state = {}                        # reg -> True (read first) / False (written first)
        try:
            code = xbe.read_va(s, 64)
        except Exception:
            live.add("eax")
            continue
        for ins in md.disasm(code, s):
            n = _decode_one(ins)
            if n.kind is not None:        # control flow: EAX undecided = live (a ret passes it through)
                break
            reads = {parent(x) for x in n.regs_r}
            if n.mn in ("xor", "sub", "pxor", "xorps") and len(n.ops) == 2 and n.ops[0] == n.ops[1]:
                reads = set()
            writes = {parent(x) for x in n.regs_w}
            for r in ("eax", "edx", "xmm0"):
                if r not in state:
                    if r in reads:
                        state[r] = True
                    elif r in writes:
                        state[r] = False
            if len(state) == 3:
                break
        state.setdefault("eax", True)
        live |= {r for r, v in state.items() if v}
    return live


# ---------------------------------------------------------------------------------------------------------------
# resolving our addresses to original VAs

_HINTS = None
# a column-0 comment starting with the address, then (after more comment lines) a column-0 definition
DEF_HINT = re.compile(r"^//[ \t]*0x(?P<va>[0-9A-Fa-f]{5,8})\b[^\n]*\n(?://[^\n]*\n)*(?P<decl>[A-Za-z_][^\n{;/#=]*\()", re.M)
GLOBAL_HINT = re.compile(r"^[^\n/(]*?\b(?P<name>[A-Za-z_]\w*)\s*(?:\[[^\]\n]*\])*\s*(?:=[^;\n]*)?;\s*//\s*0x(?P<va>[0-9A-Fa-f]{5,8})\b", re.M)
IMG = (0x10000, 0x800000)


def _hints():
    """(symbol substring, original VA) from src FUNCTION annotations, harness stand-in comments and globals."""
    global _HINTS
    if _HINTS is not None:
        return _HINTS
    out = []
    files = sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True))
    hfiles = sorted(glob.glob(os.path.join(ROOT, "harness", "**", "*.cpp"), recursive=True)) + \
        sorted(glob.glob(os.path.join(ROOT, "harness", "**", "*.h"), recursive=True))
    for f in files:
        try:
            with contextlib.redirect_stdout(io.StringIO()):
                out += [(s, int(v, 16), "src") for v, s in harness.find_targets([f])]
        except SystemExit:
            pass
    for f in files + hfiles:
        text = open(f, encoding="utf-8", errors="replace").read()
        for m in DEF_HINT.finditer(text):
            va = int(m.group("va"), 16)
            if not IMG[0] <= va < IMG[1]:
                continue
            try:
                h = harness.symbol_hint(m.group("decl"))
            except ValueError:
                h = None
            if h and len(h) > 4:
                out.append((h, va, "hint"))
        for m in GLOBAL_HINT.finditer(text):
            va = int(m.group("va"), 16)
            if IMG[0] <= va < IMG[1]:
                out.append((f"?{m.group('name')}@@", va, "hint"))
    _HINTS = out
    return out


_SYMCSV = None


def _symcsv():
    global _SYMCSV
    if _SYMCSV is None:
        seen = {}
        p = os.path.join(ROOT, "config", "symbols.csv")
        if os.path.exists(p):
            for r in csv.DictReader(open(p, encoding="utf-8", errors="replace")):
                try:
                    seen.setdefault(r["name"], set()).add(int(r["address"], 16))
                except (ValueError, KeyError, TypeError):
                    pass
        _SYMCSV = {k: next(iter(v)) for k, v in seen.items() if len(v) == 1}
    return _SYMCSV


def demangle_head(sym):
    """'?Update@CFlowCamera@@...' -> ('Update', 'CFlowCamera::Update'); C names as they are."""
    if sym.startswith("??_7"):
        m = re.match(r"\?\?_7([^@]+)@", sym)
        return (m.group(1), m.group(1) + "::`vftable'") if m else (sym, sym)
    if sym.startswith("?"):
        m = re.match(r"\?([^@?]+)@((?:[^@]+@)*)@", sym)
        if m:
            scopes = [s for s in m.group(2).split("@") if s]
            return m.group(1), "::".join(scopes[::-1] + [m.group(1)])
    s = sym.lstrip("_")
    s = s.split("@")[0]
    return s, s


def make_resolver(syms):
    """resolve(new addr) -> original VA (or None) for one harness DLL's map symbols."""
    by_addr = {}
    for s, v in syms.items():
        by_addr.setdefault(v, []).append(s)
    addrs = sorted(by_addr)
    hints = _hints()
    symcsv = _symcsv()
    cache = {}

    def name_va(s):
        if s in cache:
            return cache[s]
        vals = {va for h, va, src in hints if h in s and src == "src"}
        if not vals:
            vals = {va for h, va, src in hints if h in s}
        if not vals:
            head, qual = demangle_head(s)
            m = re.search(r"_([0-9A-Fa-f]{5,8})$", head)
            if m and IMG[0] <= int(m.group(1), 16) < IMG[1]:
                vals = {int(m.group(1), 16)}
            elif qual in symcsv:
                vals = {symcsv[qual]}
        cache[s] = next(iter(vals)) if len(vals) == 1 else None
        return cache[s]

    def resolve(addr):
        i = bisect.bisect_right(addrs, addr) - 1
        if i < 0:
            return None
        base = addrs[i]
        off = addr - base
        if off > 0x400:
            return None
        vals = {name_va(s) for s in by_addr[base]} - {None}
        if len(vals) != 1:
            return None
        return next(iter(vals)) + off

    return resolve


# ---------------------------------------------------------------------------------------------------------------
# per-TU driver

_W = {}


def _worker_init():
    if _W:
        return _W
    from xbe import Xbe
    import convprobe
    x = Xbe(os.path.join(ROOT, "orig", "default.xbe"))
    _W.update(xbe=x, starts=harness.original_function_starts(), oimg=(x.base, x.base + x.hdr["size_image"]),
              cimg=convprobe.xbe_image())
    sizes = {}
    p = os.path.join(ROOT, "build", "map", "functions.csv")
    if os.path.exists(p):
        for r in csv.DictReader(open(p)):
            try:
                sizes[int(r["va"], 16)] = int(r["size"])
            except (ValueError, KeyError):
                pass
    _W["sizes"] = sizes
    return _W


def tu_name(src_abs):
    rel = os.path.relpath(src_abs, ROOT)
    return os.path.splitext(rel)[0].replace(os.sep, "__").replace("/", "__")


def get_dll(src_abs, rebuild=False):
    """(dll, map, source) for a TU: a fresh cached build, a fresh build/harness one, or a new build."""
    import progress
    _, files = progress.tu_files(src_abs)
    name = tu_name(src_abs)
    mine = os.path.join(EQ_DIR, "build", name)
    h = progress.Hasher()
    tu_hash, _ = h.tu_hash(src_abs, progress.global_hash())
    stamp = os.path.join(mine, "stamp.json")
    if not rebuild:
        try:
            if json.load(open(stamp)).get("hash") == tu_hash and os.path.exists(os.path.join(mine, "case.dll")):
                return os.path.join(mine, "case.dll"), os.path.join(mine, "case.map"), "cached"
        except (OSError, ValueError):
            pass
        shared = os.path.join(ROOT, "build", "harness", name)
        dll = os.path.join(shared, "case.dll")
        if os.path.exists(dll):
            inputs = list(h.closure(files)) + [os.path.join(ROOT, p) for p in progress.GLOBAL_INPUTS]
            newest = max((os.path.getmtime(p) for p in inputs if os.path.exists(p)), default=0)
            if os.path.getmtime(dll) > newest and os.path.exists(os.path.join(shared, "case.map")):
                return dll, os.path.join(shared, "case.map"), "build/harness"
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            dll, mapf = harness.build([os.path.abspath(f) for f in files], progress.FLAGS, mine)
    except SystemExit as e:
        return None, str(e)[-1500:], "error"
    json.dump({"hash": tu_hash, "time": time.time()}, open(stamp, "w"))
    return dll, mapf, "built"


def run_tu(rel, vas, rebuild=False, show=False):
    """Classify the given original VAs of one TU (rel: path under src/). Returns (rel, rows, log)."""
    import convprobe
    W = _worker_init()
    src = os.path.join(ROOT, "src", rel)
    import progress
    _, files = progress.tu_files(src)
    dll, mapf, how = get_dll(src, rebuild)
    log = []
    if dll is None:
        log.append(f"  build failed: {mapf.strip().splitlines()[-1] if mapf.strip() else ''}")
        return rel, [dict(va=f"{v:#010x}", size=W["sizes"].get(v, 0), level="missing", reason="build",
                          unverified=[]) for v in vas], log, how
    base, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    new_starts = sorted(set(syms.values()))
    nimg = (base, base + 0x1000000)
    oimg = W["oimg"]
    x = W["xbe"]
    with contextlib.redirect_stdout(io.StringIO()):
        try:
            targets = harness.find_targets(files)
        except SystemExit:
            targets = []
    names = {}
    for v, s in targets:
        names.setdefault(int(v, 16), s)
    resolve = make_resolver(syms)
    dimg = None
    rows = []
    cimg = W["cimg"]

    def callee_conv(t):
        """An original callee's (reg_in, clobbers), from tools/convprobe.py on the original image."""
        if not cimg.lo <= t < cimg.hi:
            return None
        with contextlib.redirect_stdout(io.StringIO()):
            c = convprobe.analyse(cimg, t)
            if c is None:
                return None
            return set(c["reg_in"]) | set(c["xmm_in"]), convprobe.clobbers(cimg, t)

    def read_n(va, k):
        o = va - tva
        if not 0 <= o < len(text):
            raise ValueError(hex(va))
        return text[o:o + k]

    for va in vas:
        name = names.get(va)
        size = W["sizes"].get(va, 0)
        cand = [s for s in syms if name and name in s]
        if len(cand) > 1 and name in syms:
            cand = [name]
        if len(cand) != 1:
            rows.append(dict(va=f"{va:#010x}", size=size, level="missing",
                             reason="not found" if not cand else "ambiguous", unverified=[]))
            continue
        sva = syms[cand[0]]
        o_end = next((f for f in W["starts"] if f > va), None)
        n_end = next((v for v in new_starts if v > sva), None)
        o = harness.func_insns(harness.orig_code(x, va, o_end), va, o_end)
        n = harness.func_insns(text[sva - tva:], sva, n_end)
        if o:
            size = o[-1].address + o[-1].size - va
        if not o or not n:
            rows.append(dict(va=f"{va:#010x}", size=size, level="different", reason="other", unverified=[],
                             detail="no code"))
            continue
        try:
            with contextlib.redirect_stdout(io.StringIO()):
                ok = harness.compare(o, n, oimg, nimg, False)
            conv_o = conv_n = None
            if not ok:
                if dimg is None:
                    dimg, _ = convprobe.dll_image(dll, mapf)
                    # convprobe caches by id(img): keep every image alive so a later TU's image can't reuse
                    # a freed id and read another DLL's cached conventions
                    W.setdefault("keep", []).append(dimg)
                with contextlib.redirect_stdout(io.StringIO()):
                    conv_o = convprobe.analyse(W["cimg"], va)
                    conv_n = convprobe.analyse(dimg, sva)
            r = classify(o, n, oimg, nimg, read_o=x.read_va, read_n=read_n, conv_o=conv_o, conv_n=conv_n,
                         ret_live=None if ok else return_live(x, va), resolve=resolve, harness_ok=ok,
                         callee_conv=callee_conv)
        except Exception as e:  # noqa: BLE001 - one odd function must not lose the TU
            r = dict(level="different", reason="other", detail=f"classifier error: {type(e).__name__}: {e}",
                     unverified=[])
        rows.append(dict(va=f"{va:#010x}", size=size, level=r["level"], reason=r["reason"],
                         unverified=r["unverified"], detail=r.get("detail", ""), symbol=cand[0]))
    return rel, rows, log, how


def _run_tu_star(a):
    try:
        return run_tu(*a)
    except Exception as e:  # noqa: BLE001
        return a[0], [dict(va=f"{v:#010x}", size=0, level="missing", reason=f"error {type(e).__name__}",
                           unverified=[]) for v in a[1]], [f"  error: {e}"], "error"


LEVELS = ["exact", "regalloc", "names", "reorder", "different", "missing"]


def fmt_row(r, show):
    tail = r["reason"] or ""
    if r["level"] == "names":
        tail = f"{len(r['unverified'])} unverified" if r["unverified"] else "proved"
    s = f"  {r['va']} {r['level']:<9} {tail:<12} {r['size']:>6}  {r.get('symbol', '')}"
    if show and r.get("detail"):
        s += f"\n      {r['detail']}"
    if show and r["unverified"]:
        s += "".join(f"\n      unverified: {u}" for u in r["unverified"][:8])
    return s


def totals(result):
    cnt = {k: [0, 0] for k in LEVELS + ["names-unverified"]}
    reasons = {}
    for rows in result.values():
        for r in rows:
            lvl = r["level"]
            if lvl == "names" and r["unverified"]:
                lvl = "names-unverified"
            cnt[lvl][0] += 1
            cnt[lvl][1] += r["size"]
            if r["level"] == "different":
                reasons.setdefault(r["reason"], [0, 0])
                reasons[r["reason"]][0] += 1
                reasons[r["reason"]][1] += r["size"]
    return cnt, reasons


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("tus", nargs="*", help="TU path substrings (under src/)")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--rebuild", action="store_true")
    ap.add_argument("--show", action="store_true")
    ap.add_argument("--json", default=None, help=f"output file (default with --all: {os.path.relpath(OUT_JSON, ROOT)})")
    a = ap.parse_args()
    if not a.all and not a.tus:
        ap.error("give TU substrings or --all")
    ledger = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    work = []
    for rel, e in sorted(ledger.items()):
        relu = rel.replace("\\", "/")
        if not a.all and not any(t.replace("\\", "/") in relu for t in a.tus):
            continue
        vas = sorted(int(v, 16) for v, s in e.get("results", {}).items() if s != "MATCH")
        if vas:
            work.append((rel, vas, a.rebuild, a.show))
    if not work:
        sys.exit("no TU with non-matching functions selected")
    _callers_index()                      # build the call-site index once, before the workers
    result, t0 = {}, time.time()
    done = 0
    if a.jobs > 1 and len(work) > 1:
        ex = concurrent.futures.ProcessPoolExecutor(a.jobs)
        it = (f.result() for f in concurrent.futures.as_completed([ex.submit(_run_tu_star, w) for w in work]))
    else:
        ex = None
        it = (_run_tu_star(w) for w in work)
    for rel, rows, log, how in it:
        done += 1
        result[rel.replace("\\", "/")] = rows
        print(f"{rel.replace(chr(92), '/')} ({how}) [{done}/{len(work)} {time.time() - t0:.0f}s]", flush=True)
        for line in log:
            print(line)
        for r in rows:
            print(fmt_row(r, a.show), flush=True)
    if ex:
        ex.shutdown()
    cnt, reasons = totals(result)
    print("\nlevel              functions     bytes")
    for k in ["exact", "regalloc", "names", "names-unverified", "reorder", "different", "missing"]:
        print(f"  {k:<16} {cnt[k][0]:>9} {cnt[k][1]:>9}")
    ready = [sum(cnt[k][i] for k in ("exact", "regalloc", "names", "reorder")) for i in (0, 1)]
    tot = [sum(v[i] for v in cnt.values()) for i in (0, 1)]
    print(f"  port-ready       {ready[0]:>9} {ready[1]:>9}   (of {tot[0]} functions, {tot[1]} bytes)")
    if reasons:
        print("different by reason: " + ", ".join(f"{k} {v[0]} ({v[1]} B)" for k, v in sorted(reasons.items(), key=lambda kv: -kv[1][0])))
    out = a.json or (OUT_JSON if a.all else None)
    if out:
        old = {}
        if not a.all and os.path.exists(out):
            try:
                old = json.load(open(out))
            except ValueError:
                old = {}
        old.update({k: [{kk: r[kk] for kk in ("va", "size", "level", "reason", "unverified", "detail") if kk in r}
                        for r in v] for k, v in result.items()})
        os.makedirs(os.path.dirname(out), exist_ok=True)
        json.dump(old, open(out, "w"), indent=1)
        print(f"wrote {os.path.relpath(out, ROOT)}")


if __name__ == "__main__":
    main()
