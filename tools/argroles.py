"""argroles: which value goes in which argument of a call, game vs our last harness build (crossed arguments).

Front-end drafts that MATCH or nearly match in the harness passed arguments in the wrong roles: SetupPanelEx 0xFAD30
got the panel's size as its anchor (C_vt_003AB520::Select 0xEAA10), FeSetPulseRect / CFeFlashSprite::Init had anchor
and size crossed at six sites of 0xDB4E0, FeListUpdate 0xEC2E0 pushed every bar's position as its size, and
C_vt_003AB520::Setup 0xE9DA0 allocated the tab labels on `m_layer` where the game has `m_layer + 1` (`inc eax`).
harness.py cannot see these: it masks addresses (the global a vector was built from), and two CVec2 locals passed by
address differ only in which stack slot each register points at, which the score treats as layout (`!s`) or misses
entirely when the slots' contents were swapped with the names.

This tool describes every argument of every direct call by where its VALUE comes from, on both sides, and compares
the descriptions role by role (a role = an argument register of the callee's convention, an XMM argument register,
or a stack argument slot +4, +8, ..):

  value tokens  `I:5` integer immediate, `F:0.5` float constant (.rdata pool / literal, compared by value), `A:0x571bd0`
                a global (ours: harness map symbol -> game address via symbols.csv / `// 0x` comments, as
                fieldcheck.py --abs; unknown = dropped), `M+0x30` field load, `L+0x30` field address, `in:esi`
                entry register, `arg+8` incoming stack argument, `ret` a call's result, `+1` / `-4` an add / inc /
                dec on the way, `op:mulss` arithmetic.
  stack slots   the address of a local (`lea ecx,[esp+0x20]`) is described by what the function stored into the
                slot before the call (`S0:A:0x571bd0`, `S4:op:mulss`, ..; 16 bytes), esp tracked linearly through
                pushes / sub / add esp / callee-pop calls / `and esp` (aligned frames) / ebp frames. A pushed stack
                argument is a store to the slot it lands in, so pushes and `mov [esp+k]` set-ups compare alike.

Sites are paired per callee (callee mapped by name as fieldcheck.py --args): in order when both sides call it equally
often, else greedily by similarity. Per paired site:

  CROSS   two roles whose values are exchanged: game r1 ~ ours r2 and game r2 ~ ours r1 (multiset Jaccard >= 0.6
          each, and clearly better than the straight assignment), game r1 and r2 different. The esc-era bugs above.
  ADJ     one role whose value tokens agree except an add/inc/dec constant: `m_layer` vs `m_layer + 1`.
  DIFF    (--all) a role whose values share nothing (both sides informative): wrong field / constant, or noise.

Column conv: SAME when the game callee's convention (tools/convprobe.py) equals our build's callee, else DIFF (roles
are compared by name, so a crossed register pair may be a convention difference: check `harness.py --show`'s conv
lines). Column status: the function's progress.json result (MATCH rows are the hidden kind: the harness says done).
A CROSS row whose two roles are both stack slots / pointer-sized locals is the strongest; ADJ rows on CFeTexDict::Alloc
(0x1C6850, layer = EAX) are the layer bug.

usage: python tools/argroles.py [--tu S ..] [--va 0x.. ..] [--callee 0x.. ..] [--all] [--out F] [-v]
Reads the last harness builds (build/harness/src__*/case.dll + case.map) and build/progress.json; no compile; every
TU (MATCH and NONMATCHING). Writes build/reports/argroles.tsv. ~1 min tree-wide.
"""
import argparse
import collections
import json
import os
import struct
import sys

import capstone
from capstone import x86

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import convprobe as cp  # noqa: E402
import datacheck  # noqa: E402
import fieldcheck as fc  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
GPR32 = ("eax", "ecx", "edx", "ebx", "esi", "edi", "ebp")
VOLATILE = {"eax", "ecx", "edx"}
SUB = {"al": "eax", "ah": "eax", "ax": "eax", "cl": "ecx", "ch": "ecx", "cx": "ecx", "dl": "edx", "dh": "edx",
       "dx": "edx", "bl": "ebx", "bh": "ebx", "bx": "ebx", "si": "esi", "di": "edi", "bp": "ebp", "sp": "esp"}
XMMARITH = {"addss", "subss", "mulss", "divss", "minss", "maxss", "sqrtss", "addps", "subps", "mulps", "divps",
            "andps", "orps", "xorps", "unpcklps", "shufps", "minps", "maxps", "rcpss", "rsqrtss", "andnps"}
XMMMOV = {"movss", "movaps", "movups", "movlps", "movq", "movsd", "movhps", "movd"}
BACK = 120          # instructions searched back for a register's definition / a slot's store
CAP = 24            # tokens per value
# helpers whose CVec2 anchor / pivot / size (or layer) arguments drafts crossed: counted in the summary
FOCUS = [(0xFAD30, "CFeSpriteSetup::SetupPanelEx"), (0xFA780, "CFeSpriteSetup::SetupPanel"),
         (0xFB810, "CFeSpriteSetup::SetupBar"), (0xB52A0, "CFeBarSprite::Setup"), (0xB6ED0, "CFeTallySprite::Setup"),
         (0xD7610, "CFeFlashSprite::Init"), (0xD7E00, "FeSetPulseRect"), (0x1C18A0, "CFeSpriteDef::SetupRect"),
         (0x1C32C0, "CFeSpriteDef::SetupAnchoredRect"), (0x1C5E70, "CFeSpriteDef::SetupScaledRect"),
         (0x1C5F40, "SetupGradientRect"), (0x1C6850, "CFeTexDict::Alloc")]
SLOT_BYTES = 8     # bytes of a local passed by address that describe it (a CVec2; more picks up its neighbours)


def parent(n):
    return SUB.get(n, n)


def is_jump(i):
    return i.mnemonic.startswith("j")


def imm_target(i):
    if i.operands and i.operands[0].type == x86.X86_OP_IMM:
        return i.operands[0].imm & 0xFFFFFFFF
    return None


class Side:
    """One side (the game or our DLL): images, address classification, callee-pop bytes."""

    def __init__(self, img, kind, orig=None, dimg=None, absmap=None):
        self.img, self.kind, self.orig, self.dimg, self.absmap = img, kind, orig, dimg, absmap

    def code(self, a):
        return self.img.lo <= a < self.img.hi

    def addr_token(self, a, size=4, floatload=False):
        """Token for an absolute data address: a constant by value (read-only data), a global by game address."""
        a &= 0xFFFFFFFF
        if self.kind == "game":
            if self.code(a):
                return None
            if fc.RDATA[0] <= a < fc.RDATA[1]:
                try:
                    b = self.orig.read_va(a, 4)
                except ValueError:
                    return "A:%#x" % a
                return value_token(b, floatload)
            if datacheck.DATA_RANGE[0] <= a < datacheck.DATA_RANGE[1]:
                return "A:%#x" % a
            return None if a < 0x10000 else "A:%#x" % a
        if self.code(a) or self.dimg is None:
            return None
        if self.dimg.readonly(a):
            sym, _ = self.dimg.resolve(a)
            if sym is None or not datacheck.ident(sym) or datacheck.ident(sym) not in self.absmap.exp:
                b = self.dimg.read(a, 4)
                return value_token(b, floatload) if b else None
        r = self.absmap.ours(a) if self.absmap else None
        return "A:%#x" % r[2] if r else None

    def pop_bytes(self, target):
        try:
            return self.img.ret_bytes(target)
        except Exception:  # noqa: BLE001
            return None


def value_token(b, floatload):
    v = struct.unpack("<I", b)[0]
    if floatload:
        f = struct.unpack("<f", b)[0]
        return "F:%.6g" % f
    return "K:%#x" % v


def imm_token(v, side, size=4):
    v &= 0xFFFFFFFF
    if side.kind == "game":
        if 0x10000 <= v < 0x800000:
            return side.addr_token(v) if not side.code(v) else None
    else:
        base = side.img.lo & ~0xFFFFFF
        if base <= v < base + 0x1000000:
            return side.addr_token(v)
    # float-looking dwords stored into float slots are compared as floats by the caller (see store_src)
    return "I:%d" % (v - (1 << 32) if v & 0x80000000 and v > 0xFFFF0000 else v)


class Func:
    """A function's instructions with a linear esp model and its stack stores."""

    def __init__(self, ins, side):
        self.ins, self.side = ins, side
        self.idx = {i.address: k for k, i in enumerate(ins)}
        self.delta = []           # (epoch, delta) of esp BEFORE each instruction
        self.ebp = None
        self.ebpd = []            # ebp's canonical (epoch, delta) before each instruction, or None
        self.stores = []          # (k, (epoch, addr), size)
        epoch, d, ebp = 0, 0, None
        tmap = {}
        body = None
        prev_uncond = False
        pending = 0
        for k, i in enumerate(ins):
            if prev_uncond:
                if i.address in tmap:
                    epoch, d = tmap[i.address]
                elif body is not None:
                    epoch, d = body
            elif i.address in tmap and tmap[i.address] != (epoch, d):
                pass                                    # fall-through wins
            self.delta.append((epoch, d))
            self.ebpd.append(ebp)
            m = i.mnemonic
            ops = i.operands
            prev_uncond = m in ("jmp", "ret") and not (m == "jmp" and ops and ops[0].type == x86.X86_OP_MEM
                                                       and ops[0].mem.index)
            if body is None and m not in ("push", "sub", "mov", "and") :
                body = (epoch, d)
            if is_jump(i):
                t = imm_target(i)
                if t is not None:
                    tmap.setdefault(t, (epoch, d))
                if m == "jmp" and ops and ops[0].type == x86.X86_OP_MEM:
                    prev_uncond = True
                continue
            if m == "push":
                d -= 4
                pending += 1
                self.stores.append((k, (epoch, d), 4))
                continue
            if m == "pop":
                d += 4
                pending = max(0, pending - 1)      # `pop ebp` of an early-return epilogue: ebp stays the frame
                continue
            if m == "call":
                t = imm_target(i)
                n = self.side.pop_bytes(t) if t is not None and self.side.code(t) else None
                if n is None:
                    nxt = ins[k + 1] if k + 1 < len(ins) else None
                    caller_pop = nxt is not None and nxt.mnemonic == "add" and nxt.op_str.startswith("esp,")
                    n = 0 if caller_pop else 4 * pending
                d += n
                pending = 0
                continue
            if len(ops) == 2 and ops[0].type == x86.X86_OP_REG and i.reg_name(ops[0].reg) == "esp":
                if m in ("sub", "add") and ops[1].type == x86.X86_OP_IMM:
                    d += -ops[1].imm if m == "sub" else ops[1].imm
                    if m == "add":
                        pending = 0
                elif m == "and":
                    epoch, d = epoch + 1, 0
                    body = None
                elif m in ("mov", "lea"):
                    epoch, d = epoch + 100, 0           # epilogue: esp from ebp
                continue
            if m == "mov" and len(ops) == 2 and ops[0].type == x86.X86_OP_REG and i.reg_name(ops[0].reg) == "ebp" \
                    and ops[1].type == x86.X86_OP_REG and i.reg_name(ops[1].reg) == "esp":
                ebp = (epoch, d)
                continue
            if m == "ret":
                continue
            for o in ops:
                if o.type == x86.X86_OP_MEM and (o.access & capstone.CS_AC_WRITE):
                    a = self.canon(k, o)
                    if a is not None:
                        self.stores.append((k, a, self.store_size(i, o)))
                    break

    @staticmethod
    def store_size(i, o):
        if i.mnemonic in ("movaps", "movups"):
            return 16
        if i.mnemonic in ("movlps", "movq", "movsd") or i.mnemonic.startswith("fst") and o.size == 8:
            return 8
        return o.size or 4

    def canon(self, k, o):
        """(epoch, canonical address) of a stack memory operand at instruction k, else None."""
        if o.type != x86.X86_OP_MEM or o.mem.index:
            return None
        b = self.ins[k].reg_name(o.mem.base) if o.mem.base else None
        if b == "esp":
            e, d = self.delta[k]
            return e, d + o.mem.disp
        if b == "ebp" and self.ebpd[k] is not None:
            e, d = self.ebpd[k]
            return e, d + o.mem.disp
        return None

    def last_store(self, k, addr, size=4):
        """Index of the last store before k that writes canonical address addr (one size-aligned piece)."""
        e, a = addr
        best = None
        for sk, (se, sa), ss in self.stores:
            if sk >= k:
                break
            if se == e and sa <= a < sa + ss and k - sk <= 4 * BACK:
                best = (sk, a - sa)
        return best


class Describer:
    def __init__(self, f):
        self.f, self.side = f, f.side
        self.cut = 0                # index of the call being described (slot contents are read up to it)

    # ----------------------------------------------------------------- registers
    def reg_def(self, k, reg):
        """(index of the last instruction before k writing reg, crossed_call) or (None, crossed_call)."""
        crossed = False
        for j in range(k - 1, max(-1, k - 1 - BACK), -1):
            i = self.f.ins[j]
            if i.mnemonic == "call":
                if reg in VOLATILE or reg.startswith("xmm"):
                    return j, True
                crossed = True
                continue
            if is_jump(i) or i.mnemonic == "ret":
                if i.mnemonic in ("jmp", "ret"):
                    return None, crossed
                continue
            try:
                _, w = i.regs_access()
            except capstone.CsError:
                continue
            if any(parent(i.reg_name(r)) == reg for r in w):
                return j, crossed
        return None, crossed

    def offset_tok(self, v):
        """An added constant: [] for 0, an address token for an array base (`add eax, offset g_x`), else +v."""
        if v == 0:
            return []
        if abs(v) > 0xFFFF:
            t = imm_token(v, self.side)
            return [t] if t and not t.startswith("I:") else ["A?"]
        return ["%+d" % v]

    def reg(self, k, reg, depth):
        if depth <= 0:
            return ["?"]
        j, _ = self.reg_def(k, reg)
        if j is None:
            # an XMM value from before a jump: its register is allocation noise, not a parameter
            return ["in:xmm" if reg.startswith("xmm") else "in:" + reg]
        i = self.f.ins[j]
        m, ops = i.mnemonic, i.operands
        if m == "call":
            return ["ret"]
        if m in ("xor", "xorps", "pxor", "sub") and len(ops) == 2 and ops[0].type == ops[1].type == x86.X86_OP_REG \
                and ops[0].reg == ops[1].reg:
            return ["F:0" if reg.startswith("xmm") else "I:0"]
        if m == "or" and len(ops) == 2 and ops[1].type == x86.X86_OP_IMM and ops[1].imm in (-1, 0xFFFFFFFF):
            return ["I:-1"]
        if m in ("inc", "dec"):
            return self.reg(j, reg, depth) + ["+1" if m == "inc" else "-1"]
        if m in ("add", "sub") and len(ops) == 2 and ops[1].type == x86.X86_OP_IMM:
            v = ops[1].imm if m == "add" else -ops[1].imm
            return self.reg(j, reg, depth) + self.offset_tok(v)
        if m == "lea":
            mo = ops[1]
            b = i.reg_name(mo.mem.base) if mo.mem.base else None
            if b in ("esp", "ebp") and not mo.mem.index:
                a = self.f.canon(j, mo)
                return self.slot(k, a, depth) if a else ["S?"]
            if b and not mo.mem.index:
                if parent(b) == reg:                    # lea eax,[eax+4]: an add
                    return self.reg(j, reg, depth) + self.offset_tok(mo.mem.disp)
                return ["L%+#x" % mo.mem.disp] + self.reg(j, parent(b), depth - 1)[:4]
            return ["op:lea"]
        if m in ("mov", "movzx", "movsx", "movd") or m in XMMMOV:
            src = ops[1]
            if src.type == x86.X86_OP_IMM:
                t = imm_token(src.imm, self.side)
                return [t] if t else ["code"]
            if src.type == x86.X86_OP_REG:
                return self.reg(j, parent(i.reg_name(src.reg)), depth)
            return self.mem(j, src, depth, floatload=reg.startswith("xmm") or m in XMMMOV)
        if m.startswith("cvt"):
            src = ops[1]
            inner = self.reg(j, parent(i.reg_name(src.reg)), depth - 1) if src.type == x86.X86_OP_REG \
                else self.mem(j, src, depth - 1, floatload=m.startswith("cvtss"))
            return ["op:" + m] + inner
        if m in XMMARITH or m in ("imul", "shl", "sar", "shr", "and", "or", "add", "sub", "neg", "not"):
            out = ["op:" + m]
            if m not in ("sqrtss", "rcpss", "rsqrtss") and len(ops) == 2:
                out += self.reg(j, reg, depth - 1)
            if len(ops) >= 2:
                src = ops[1]
                if src.type == x86.X86_OP_REG:
                    out += self.reg(j, parent(i.reg_name(src.reg)), depth - 1)
                elif src.type == x86.X86_OP_MEM:
                    out += self.mem(j, src, depth - 1, floatload=m in XMMARITH)
                elif src.type == x86.X86_OP_IMM:
                    out.append("I:%d" % src.imm)
            return out
        return ["op:" + m]

    # ----------------------------------------------------------------- memory
    def mem(self, k, o, depth, floatload=False):
        mo = o.mem
        b = self.f.ins[k].reg_name(mo.base) if mo.base else None
        if b is None and not mo.index:
            t = self.side.addr_token(mo.disp, o.size, floatload)
            return [t] if t else ["A?"]
        if b is None:
            t = self.side.addr_token(mo.disp, o.size, floatload)
            return ["tab:" + (t or "A?")]
        if b in ("esp", "ebp") and not mo.index:
            a = self.f.canon(k, o)
            if a is None:
                return ["S?"]
            body = self.f.delta[0]
            if a[0] == body[0] and a[1] > 0:
                return ["arg%+d" % a[1]]
            st = self.f.last_store(k, a)
            if st is None:
                return ["S?"]
            return self.stored(st[0], st[1], depth - 1)
        return ["M%+#x" % mo.disp]

    def stored(self, sk, off, depth):
        """Value a store instruction wrote (off = byte offset into a wide store)."""
        if depth <= 0:
            return ["?"]
        i = self.f.ins[sk]
        m, ops = i.mnemonic, i.operands
        if m == "push":
            src = ops[0]
            if src.type == x86.X86_OP_IMM:
                t = imm_token(src.imm, self.side)
                if t and t.startswith("I:") and abs(src.imm) > 0xFFFF:
                    t = "F:%.6g" % struct.unpack("<f", struct.pack("<I", src.imm & 0xFFFFFFFF))[0]
                return [t] if t else ["code"]
            if src.type == x86.X86_OP_REG:
                return self.reg(sk, parent(i.reg_name(src.reg)), depth)
            return self.mem(sk, src, depth)
        if m.startswith("f"):
            return ["x87"]
        if len(ops) < 2:
            return ["op:" + m]
        src = ops[1]
        if src.type == x86.X86_OP_IMM:
            v = src.imm & 0xFFFFFFFF
            if v and (v > 0xFFFF and v < 0xFFFF0000):
                return ["F:%.6g" % struct.unpack("<f", struct.pack("<I", v))[0]]
            t = imm_token(src.imm, self.side)
            return [t] if t else ["code"]
        if src.type == x86.X86_OP_REG:
            r = parent(i.reg_name(src.reg))
            toks = self.reg(sk, r, depth)
            if off and m in ("movaps", "movups", "movlps", "movq"):
                toks = ["lane%d" % (off // 4)] + toks
            return toks
        return ["op:" + m]

    def slot(self, k, a, depth):
        """Tokens of a local passed by address: what was stored at +0, +4, +8, +12 before k."""
        out = []
        e, base = a
        body = self.f.delta[0]
        if e == body[0] and base > 0:
            return ["argp%+d" % base]
        for off in range(0, SLOT_BYTES, 4):
            # the local's contents when the callee runs: stores after the `lea` / `push` count (0xDBE9A stores
            # SUiPanel::Init's origin and scale after pushing their addresses)
            st = self.f.last_store(max(k, self.cut), (e, base + off))
            if st is None:
                continue
            out += ["S%d:%s" % (off, t) for t in self.stored(st[0], st[1], depth - 1)[:6]]
        return out or ["S:empty"]

    # ----------------------------------------------------------------- call arguments
    def args(self, k, conv):
        """{role: tokens} of the call at k for convention conv (convprobe dict)."""
        out = {}
        self.cut = k
        for r in conv["reg_in"]:
            if r in GPR32 and r not in ("ebp",):
                out[r] = self.reg(k, r, 3)[:CAP]
        for r in conv.get("xmm_in", ()):
            out[r] = self.reg(k, r, 3)[:CAP]
        e, d = self.f.delta[k]
        for o in cp.arg_slots(conv):
            st = self.f.last_store(k, (e, d + o - 4))
            if st is None:
                out["s%+d" % o] = ["?"]
                continue
            # a pushed value (an address of a local: what the local holds at the call)
            out["s%+d" % o] = self.stored(st[0], st[1], 3)[:CAP]
        self.cut = 0
        return out


def unknown(t):
    t = t.split(":", 1)[1] if t[:1] == "S" and t[1:2].isdigit() else t
    return t in ("A?", "?", "S?", "code")


_BODY = {}


def body_kind(gimg, t, oimg, ot):
    """'body' when our DLL's callee has the game callee's instruction shape (mnemonic sequence ratio >= 0.9): then a
    register means the same parameter on both sides; else 'standin' (a driver stand-in whose registers may be
    assigned in another order: register crossings there are leads only; stack positions still follow the
    declaration)."""
    key = (id(oimg), t, ot)
    if key not in _BODY:
        from difflib import SequenceMatcher
        g = [i.mnemonic for i in gimg.func(t)]
        o = [i.mnemonic for i in oimg.func(ot)]
        r = SequenceMatcher(None, g, o, autojunk=False).ratio() if g and o and len(g) * len(o) < 4_000_000 else 0
        _BODY[key] = "body" if r >= 0.9 else "standin"
    return _BODY[key]


def sim(a, b):
    a = collections.Counter(t for t in a if not unknown(t))
    b = collections.Counter(t for t in b if not unknown(t))
    if not a or not b:
        return None
    inter = sum((a & b).values())
    union = sum((a | b).values())
    return inter / union if union else None


ADJ_T = lambda t: len(t) > 1 and t[0] in "+-" and t[1:].isdigit()   # noqa: E731


def known(t):
    return any(not unknown(x) and x != "S:empty" for x in t)


def informative(t):
    return any(x not in ("A?", "?", "S?", "code", "ret", "S:empty") and not x.startswith("in:") for x in t)


def compare(g, o):
    """Findings for one paired call site: [(kind, roles, game tokens, our tokens)]."""
    roles = [r for r in g if r in o]
    out = []
    used = set()
    for x in range(len(roles)):
        for y in range(x + 1, len(roles)):
            r1, r2 = roles[x], roles[y]
            g1, g2, o1, o2 = g[r1], g[r2], o[r1], o[r2]
            if not (known(g1) and known(g2) and known(o1) and known(o2)):
                continue
            if not (informative(g1) or informative(g2)):
                continue
            s12, s21, s11, s22 = sim(g1, o2), sim(g2, o1), sim(g1, o1), sim(g2, o2)
            if None in (s12, s21, s11, s22):
                continue
            sg = sim(g1, g2)
            # both ways (hi when each >= 0.6), or one way exact while neither straight assignment shares anything
            # (0xDC0B9: the game's zero vector came from xmm6 = 0 of an earlier block, ours from a literal)
            two = min(s12, s21) >= 0.34 and s12 + s21 >= s11 + s22 + 0.5
            one = max(s12, s21) >= 0.8 and max(s11, s22) < 0.2
            if (two or one) and (sg is None or sg < 0.6):
                conf = "hi" if two and min(s12, s21) >= 0.6 else "lo"
                out.append(("CROSS", "%s<>%s" % (r1, r2), "%s | %s" % (fmt(g1), fmt(g2)),
                            "%s | %s" % (fmt(o1), fmt(o2)), conf))
                used |= {r1, r2}
    for r in roles:
        if r in used:
            continue
        gt, ot = g[r], o[r]
        ga = sorted(t for t in gt if ADJ_T(t))
        oa = sorted(t for t in ot if ADJ_T(t))
        gr = [t for t in gt if not ADJ_T(t) and not unknown(t)]
        orr = [t for t in ot if not ADJ_T(t) and not unknown(t)]
        if ga != oa and informative(gr) and collections.Counter(gr) == collections.Counter(orr):
            out.append(("ADJ", r, fmt(gt), fmt(ot), "hi"))
        elif informative(gt) and informative(ot) and sim(gt, ot) == 0:
            out.append(("DIFF", r, fmt(gt), fmt(ot), "lo"))
    return out


def fmt(t):
    return " ".join(t[:12]) + (" .." if len(t) > 12 else "")


def site_score(g, o):
    s = [sim(g[r], o[r]) for r in g if r in o]
    s = [x for x in s if x is not None]
    return sum(s) / len(s) if s else 0.0


def pair_sites(gs, os_):
    """[(gsite, osite)] pairs: in order when the counts agree, else greedy by similarity (>= 0.5)."""
    if len(gs) == len(os_):
        return list(zip(gs, os_))
    cand = sorted(((site_score(g[1], o[1]), a, b) for a, g in enumerate(gs) for b, o in enumerate(os_)), reverse=True)
    ua, ub, out = set(), set(), []
    for s, a, b in cand:
        if s < 0.5:
            break
        if a in ua or b in ub:
            continue
        ua.add(a)
        ub.add(b)
        out.append((gs[a], os_[b]))
    return sorted(out, key=lambda p: p[0][0])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--tu", nargs="*", default=[])
    ap.add_argument("--va", nargs="*", default=[])
    ap.add_argument("--callee", nargs="*", default=[])
    ap.add_argument("--all", action="store_true", help="also DIFF rows")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "argroles.tsv"))
    ap.add_argument("-v", "--verbose", action="store_true", help="print every compared site's roles")
    ap.add_argument("--dir", help="a harness build dir (case.dll + case.map) to check instead of the last builds")
    ap.add_argument("--file", help="with --dir: the source file that build compiled (a scratch copy of a src TU); "
                                   "its FUNCTION annotations name the functions")
    a = ap.parse_args()
    want = {int(v, 16) for v in a.va}
    wantc = {int(v, 16) for v in a.callee}
    import callsiteaudit as ca
    import retslot as rs
    ledger = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    tus = ledger.get("files") or ledger
    orig = Xbe(repo_paths.orig("default.xbe"))
    gimg = cp.xbe_image()
    gside = Side(gimg, "game", orig=orig)
    names = rs.build_names()
    # every src FUNCTION annotation too (a callee another TU defines, not in symbols.csv: SetupRect 0x1C18A0)
    for rel in tus:
        tu_ = rel.replace("\\", "/")
        if os.path.exists(os.path.join(ROOT, "src", tu_)):
            try:
                for va_, deco_, name_, _ in ca.annotated(tu_):
                    names[va_].append((deco_, name_))
            except Exception:  # noqa: BLE001
                pass
    rows, nfun, nsite = [], 0, 0
    per_callee = collections.Counter()
    game_sites = collections.Counter()
    allres = {}
    for entry in tus.values():
        if isinstance(entry, dict):
            for k, v in (entry.get("results") or {}).items():
                allres[int(k, 16)] = v
    jobs = []
    if a.dir:
        rel = os.path.relpath(os.path.abspath(a.file), os.path.join(ROOT, "src")).replace("\\", "/")
        jobs.append((rel, None, os.path.abspath(a.dir)))
    else:
        for rel, entry in sorted(tus.items()):
            if isinstance(entry, dict) and "results" in entry:
                tu = rel.replace("\\", "/")
                jobs.append((tu, {int(k, 16): v for k, v in entry["results"].items()},
                             os.path.join(ROOT, "build", "harness", "src__" + os.path.splitext(tu)[0].replace("/", "__"))))
    for tu, res, outdir in jobs:
        rel = tu
        if not a.dir and a.tu and not any(f in tu for f in a.tu):
            continue
        if not os.path.exists(os.path.join(ROOT, "src", tu)):
            continue
        if res is None:
            res = collections.defaultdict(lambda: "scratch")
        dllf, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
        if not (os.path.exists(dllf) and os.path.exists(mapf)):
            continue
        try:
            dimg = datacheck.Image(dllf, mapf)
            oimg, syms = cp.dll_image(dllf, mapf)
        except Exception:  # noqa: BLE001
            continue
        try:
            files, _ = datacheck.tu_targets(rel)
        except (SystemExit, Exception):  # noqa: BLE001
            files = [os.path.join(ROOT, "src", rel)]
        local = fc.file_addresses(files[1:])
        local = {k: v for k, v in local.items() if k not in datacheck.expected_addresses()}
        local.update(fc.file_addresses(files[:1]))
        absmap = fc.AbsMap(dimg, local=local)
        oside = Side(oimg, "ours", dimg=dimg, absmap=absmap)

        class _D:
            pass
        dd = _D()
        dd.syms = syms
        ann = ca.annotated(tu)
        localn = {va: (deco, name) for va, deco, name, _ in ann}
        for va, deco, name, _ in ann:
            if want and va not in want:
                continue
            st = "scratch" if a.dir else res.get(va)
            if st is None or st == "symbol not found":
                continue
            sym = rs.resolve(dd, deco, name)
            if not sym:
                continue
            gins = gimg.func(va)
            oins = oimg.func(syms[sym])
            if not gins or not oins:
                continue
            nfun += 1
            gf, of = Func(gins, gside), Func(oins, oside)
            gcalls = [(k, i.operands[0].imm) for k, i in enumerate(gins) if i.mnemonic == "call" and i.bytes[0] == 0xE8]
            ocalls = [(k, i.operands[0].imm) for k, i in enumerate(oins) if i.mnemonic == "call" and i.bytes[0] == 0xE8]
            for _, t in gcalls:
                game_sites[t] += 1
            tmap = {}
            for t in {t for _, t in gcalls}:
                if wantc and t not in wantc:
                    continue
                for de, nm in ([localn[t]] if t in localn else []) + list(names.get(t, [])):
                    sy = rs.resolve(dd, de, nm)
                    if sy:
                        tmap[syms[sy]] = t
                        break
            if not tmap:
                continue
            gd, od = Describer(gf), Describer(of)
            gby, oby = collections.defaultdict(list), collections.defaultdict(list)
            for k, t in gcalls:
                if t in tmap.values():
                    gby[t].append(k)
            for k, t in ocalls:
                if t in tmap:
                    oby[(tmap[t], t)].append(k)
            ourt = {}
            for (t, ot), ks in oby.items():
                ourt.setdefault(t, (ot, []))[1].extend(ks)
            for t, gks in gby.items():
                if t not in ourt:
                    continue
                ot, oks = ourt[t]
                gc, oc = cp.analyse(gimg, t), cp.analyse(oimg, ot)
                if not gc or not oc:
                    continue
                same = cp.same_conv(gc, oc)
                gs = [(gins[k].address, gd.args(k, gc)) for k in gks]
                os_ = [(oins[k].address, od.args(k, oc)) for k in sorted(oks)]
                for (gsa, g), (osa, o) in pair_sites(gs, os_):
                    nsite += 1
                    per_callee[t] += 1
                    if a.verbose:
                        print("%#x %s -> %#x site %#x: game %s | ours %s" % (va, tu, t, gsa, g, o))
                    for kind, roles, gt, otk, conf in compare(g, o):
                        if kind == "DIFF" and not a.all:
                            continue
                        # the callee's own harness result: a MATCHing callee with the same convention proves the
                        # registers mean the same parameters on both sides
                        cst = {"MATCH": "/callee-MATCH"}.get(allres.get(t), "")
                        cst += "/" + body_kind(gimg, t, oimg, ot)
                        rows.append((kind, conf, va, tu, st, t, rs.pretty(t, names), gsa, osa, roles,
                                     ("SAME" if same else "DIFF") + cst, gt, otk))
    order = {"CROSS": 0, "ADJ": 1, "DIFF": 2}
    rows.sort(key=lambda r: (order[r[0]], r[1] != "hi", not r[10].startswith("SAME"), r[3], r[2], r[7]))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as fh:
        fh.write("kind\tconf\tva\ttu\tstatus\tcallee\tcallee_name\tgame_site\tours_site\troles\tconv\tgame\tours\n")
        for r in rows:
            fh.write("%s\t%s\t%#x\t%s\t%s\t%#x\t%s\t%#x\t%#x\t%s\t%s\t%s\t%s\n" % r)
    kinds = collections.Counter(r[0] + "/" + r[1] for r in rows)
    for r in rows:
        if r[0] != "DIFF":
            print("%-5s %-2s %#08x %-40s %-9s -> %#08x %-28s site %#x roles %-10s conv %s\n      game: %s\n      ours: %s"
                  % (r[0], r[1], r[2], r[3], r[4], r[5], r[6][:28], r[7], r[9], r[10], r[11], r[12]))
    print("front-end setup helpers: game call sites in the checked functions / paired with ours / rows")
    for t, nm in FOCUS:
        nrow = sum(1 for r in rows if r[5] == t and r[0] != "DIFF")
        print("  %#08x %-34s %4d / %4d / %d" % (t, nm, game_sites[t], per_callee[t], nrow))
    print("%d functions, %d paired call sites; %s -> %s" % (nfun, nsite, dict(kinds), os.path.relpath(a.out, ROOT)))


if __name__ == "__main__":
    main()
