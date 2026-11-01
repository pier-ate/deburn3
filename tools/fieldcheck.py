"""Wrong-field finder for NONMATCHING functions (esc197/esc198/esc200 found such bugs by reading `!i` rows).

tools/harness.py masks only relocated addresses, so a displacement that differs by a few bytes ([esi+0x700] vs
[esi+0x720], [eax+8] vs [eax]), a different integer immediate, or a different float literal is a *semantic*
error (wrong member, wrong matrix row, 5.0f for 1.0f), not a scheduling problem. This tool aligns the game's and
our instructions exactly as harness.diff_rows does (difflib over mnemonics), and over the aligned pairs of the
same mnemonic reports:

  FIELD   memory operands with the same base register (and index/scale shape) whose displacement differs by at
          most --maxdelta (default 0x1000). Stack operands (esp/ebp bases: frame layout) and absolute addresses
          (data objects: tools/datacheck.py) are excluded.
  FIELDR  the same, but the base (or index) register differs too: also a regalloc difference, so weaker evidence.
  IMM     different integer immediate in mov/push/cmp/add/sub/and/or/test/imul/xor (not a relocated address, not a
          stack adjustment of esp).
  FLOAT   a float/double literal operand (the game's LTCG pool 0x3B1684-0x3B2354; ours in the harness DLL's data)
          whose value differs. Both values are printed. Since esc308 also any game operand in the initialised
          .rdata/.data (named const objects such as 0x3A5594 = 19.0f), as long as ours is in a read-only section
          (outside the pool), and also on rows the diff calls equal / regalloc (their literal addresses are masked,
          so 0xE3F20's two constants stored to each other's field scored the same as the right body).
          tools/datacheck.py --nonmatching runs the full data-operand check (globals, strings, literals) on these.

Per function: `other` = rows that differ in some other way (different/missing/extra/moved instructions, other
operand differences) and `flagged` = findings. Functions whose only non-register differences are the findings come
first (other == 0, the cheapest wins), then by fewer `other`, then more findings. `conf`: `hi` when a neighbouring
aligned pair agrees (exactly or by registers only); `lo` when it does not (a mis-pairing in a heavily different
function is the main source of false positives: read these with the diff open); `near` for a pair difflib did not
align (an extra instruction shifted the alignment) found within 8 rows by a second pass; `swap` (hidden unless
--swaps, counted into `other`) when the game's operand value also occurs elsewhere in our function and ours in the
game's, i.e. the two loads were merely exchanged by the scheduler (0x127CC0: eight such rows); `rebase` (hidden the
same way) for two or more FIELDR rows with the same delta (a sub-object base folded into `lea esi,[edi+0x30]` on
one side only: 0xA7FF0; counted over non-`swap` rows only, so a real wrong row sharing a delta with a swap row
stays visible: 0x128C30); `ea-same` (hidden the same way) when the *effective address* is the same on both sides:
esc204 found that 14 of 15 rows were one field reached through another base register value (a loop pointer anchored
on a different member, an `add eax,8` scheduled earlier, `lea ebx,[edi+0xa0]` formed before/after the store).
track() follows each general register linearly through the listing as (root, constant offset): `lea r,[s+k]`,
`mov r,s`, `add|sub r,imm`, `inc|dec r` keep the root, `lea r,[b+i*s+k]` and `add r,s2` make a sum root, anything
else starts a new root. Roots of the two sides correspond when both are entry values of the same register or both are
defined by instructions that read alike (registers and image addresses masked) within 12 aligned rows. A finding is
`ea-same` when the roots (and the index roots) correspond and base state + displacement are equal, or when each
side's address occurs among the other side's accesses with the same operation (two stores exchanged: 0x4BFC0, and the
`swap` check in EA terms). A `lea` row whose pointer value is shifted by d is `ea-same` when a memory row proved
ea-same with a base shifted by the same d (0xFE520's `lea [edi+0x30816]` vs `[edi+0x30814]`). An address-differs
verdict ('diff') is not shown separately; roots that cannot be matched (a popped register against a load: 0x10EFB0)
leave the finding visible. The scan ignores control flow, so in a big function with many branches the offsets
accumulate over both arms: a wrongly *hidden* row needs both sides to drift alike, a wrongly *shown* one is the
normal case. `--no-ea` turns the filter off, `--all` (same as `--swaps`) shows every hidden class.
Operand shapes (kinds and sizes) must agree, so a store is never paired with a load.

usage: python tools/fieldcheck.py [--va 0x128C30 ...] [--tu SUBSTR ...] [--maxdelta 0x400] [--min-conf hi] [-v]
       [--swaps | --all] [--no-ea]
Uses the last harness builds (build/harness/src__*/case.dll + case.map) and build/progress.json to find the
NONMATCHING functions; no compile. Writes build/reports/fieldcheck.tsv (one row per finding) and prints a summary.
`--dll DIR --va VA --src FILE` checks one function against an arbitrary harness build dir (used to validate old versions).
"""
import argparse
import collections
import os
import re
import sys
from difflib import SequenceMatcher

import capstone

sys.path.insert(0, os.path.dirname(__file__))
import datacheck  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
X86 = capstone.x86
STACK_REGS = ("esp", "ebp")
IMM_MNEM = {"mov", "push", "cmp", "add", "sub", "and", "or", "xor", "test", "imul"}
FLOAT_MNEM = re.compile(r"^(f(?!i|st|ld[cz1lp]|xch|chs|abs|sqrt)\w*|\w+s[sd])$")
FLOAT_MNEM_EXTRA = re.compile(r"^(cvtss2sd|cvtsd2ss|cvtsi2s[sd]|cvtt?s[sd]2si|movss|movsd|movaps|movups)$")


def sdisp(d):
    d &= 0xFFFFFFFF
    return d - (1 << 32) if d & 0x80000000 else d


def regname(ins, r):
    return ins.reg_name(r) if r else None


def mem_op(ins):
    for o in ins.operands:
        if o.type == X86.X86_OP_MEM:
            return o
    return None


def imm_ops(ins):
    """Immediates, masked to the instruction's operand size (so `cmp word [x], 0xffff` equals `-1`)."""
    size = ins.operands[0].size if ins.operands else 4
    mask = (1 << (8 * size)) - 1 if size in (1, 2, 4) else 0xFFFFFFFF
    return [o.imm & mask for o in ins.operands if o.type == X86.X86_OP_IMM]


def classify(oi, ni, orig, img, orig_img, new_img, maxdelta):
    """Findings for one aligned pair with the same mnemonic: [(kind, detail)]."""
    out = []
    if oi.mnemonic in ("call",) or oi.mnemonic.startswith("j"):
        return out
    shape = lambda i: [(o.type, o.size) for o in i.operands]
    if shape(oi) != shape(ni):
        return out      # a store paired with a load, a byte op with a dword op: not the same access
    om, nm = mem_op(oi), mem_op(ni)
    if om is not None and nm is not None:
        ob, nb = regname(oi, om.mem.base), regname(ni, nm.mem.base)
        oidx, nidx = regname(oi, om.mem.index), regname(ni, nm.mem.index)
        od, nd = om.mem.disp, nm.mem.disp
        o_abs = orig_img[0] <= (od & 0xFFFFFFFF) < orig_img[1] and not ob
        n_abs = new_img[0] <= (nd & 0xFFFFFFFF) < new_img[1] and not nb
        if o_abs and n_abs and not oidx and not nidx:
            # a literal: compare values when the game reads its float pool
            a, b = od & 0xFFFFFFFF, nd & 0xFFFFFFFF
            size = om.size
            # esc308: any game operand in initialised .rdata/.data (0xE3F20 read 19 and 38 from 0x3A5594/0x399654,
            # outside the pool); outside the pool our side must be read-only (a stand-in variable's value is arbitrary)
            in_pool = datacheck.FLOAT_POOL[0] <= a < datacheck.FLOAT_POOL[1]
            if (FLOAT_MNEM.match(oi.mnemonic) or FLOAT_MNEM_EXTRA.match(oi.mnemonic)) and size in (4, 8) \
                    and datacheck.DATA_INIT[0] <= a < datacheck.DATA_INIT[1] and not img.text[0] <= b < img.text[1] \
                    and (in_pool or img.readonly(b)):
                try:
                    og = int.from_bytes(orig.read_va(a, size), "little")
                except ValueError:
                    og = None
                nbits = img.read(b, size)
                ng = int.from_bytes(nbits, "little") if nbits else None
                if og is not None and ng is not None and og != ng:
                    import struct
                    f = "<f" if size == 4 else "<d"
                    out.append(("FLOAT", f"{struct.unpack(f, og.to_bytes(size, 'little'))[0]:.9g} vs "
                                         f"{struct.unpack(f, ng.to_bytes(size, 'little'))[0]:.9g} (orig {a:#x})",
                                ("F", og), ("F", ng)))
        elif not o_abs and not n_abs and ob not in STACK_REGS and nb not in STACK_REGS and od != nd \
                and (bool(oidx) == bool(nidx)) and om.mem.scale == nm.mem.scale and (ob or oidx) and (nb or nidx):
            od_s, nd_s = sdisp(od), sdisp(nd)
            if abs(od_s - nd_s) <= maxdelta:
                kind = "FIELD" if (ob == nb and oidx == nidx) else "FIELDR"
                out.append((kind, f"disp {od_s:#x} vs {nd_s:#x} (delta {nd_s - od_s:+#x})",
                            ("D", od_s, bool(oidx)), ("D", nd_s, bool(nidx))))
    if oi.mnemonic in IMM_MNEM:
        oim, nim = imm_ops(oi), imm_ops(ni)
        if len(oim) == 1 and len(nim) == 1 and oim != nim:
            a, b = oim[0], nim[0]
            dst = oi.operands[0]
            is_esp = dst.type == X86.X86_OP_REG and oi.reg_name(dst.reg) == "esp"
            addr = orig_img[0] <= a < orig_img[1] or new_img[0] <= b < new_img[1]
            if not is_esp and not addr:
                out.append(("IMM", f"{a:#x} vs {b:#x}", ("I", a), ("I", b)))
    return out


def all_keys(insns, read, img_range, text_range):
    """Multiset of the comparable operands of a whole function (displacements, immediates, float literal bits),
    keyed like classify's findings. A finding whose game operand also occurs on our side (and vice versa) is only
    a reordering/swap of the same operands (two loads exchanged by the scheduler), not a wrong field."""
    c = collections.Counter()
    for i in insns:
        if i.mnemonic == "call" or i.mnemonic.startswith("j"):
            continue
        m = mem_op(i)
        if m is not None:
            b, ix, d = regname(i, m.mem.base), regname(i, m.mem.index), m.mem.disp
            if not b and not ix:
                a = d & 0xFFFFFFFF
                if i.mnemonic and (FLOAT_MNEM.match(i.mnemonic) or FLOAT_MNEM_EXTRA.match(i.mnemonic)) and m.size in (4, 8):
                    bits = read(a, m.size)
                    if bits is not None:
                        c[("F", int.from_bytes(bits, "little"))] += 1
            elif b not in STACK_REGS and not (img_range[0] <= (d & 0xFFFFFFFF) < img_range[1] and not b):
                c[("D", sdisp(d), bool(ix))] += 1
        if i.mnemonic in IMM_MNEM:
            v = imm_ops(i)
            if len(v) == 1 and not img_range[0] <= v[0] < img_range[1]:
                c[("I", v[0])] += 1
    return c


DEBUG = False
GPR = ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp")
SUBREG = {"ax": "eax", "al": "eax", "ah": "eax", "bx": "ebx", "bl": "ebx", "bh": "ebx", "cx": "ecx", "cl": "ecx",
          "ch": "ecx", "dx": "edx", "dl": "edx", "dh": "edx", "si": "esi", "di": "edi", "bp": "ebp", "sp": "esp"}
SUBREG.update({r: r for r in GPR})
REGMASK = re.compile(r"\b(e?[abcd]x|e?[sd]i|e?[sb]p|[abcd][lh]|xmm\d)\b")


def norm(t):
    """An instruction's text with registers and image-sized absolute addresses masked (same operation, same shape)."""
    return re.sub(r"0x[0-9a-f]{5,}", "A", REGMASK.sub("R", t))


def track(insns):
    """Base-register derivations, linear over the listing: the state of every general register *before* each
    instruction as (root, offset), where a root is the register's value at entry (('E', reg)) or the instruction
    that last wrote it by anything but `lea r,[s+k]` / `mov r,s` / `add|sub r,imm` / `inc|dec r` (('D', index, reg)),
    and offset the constant added to that root since. Control flow is ignored (an if/else's two adds both count);
    that is enough to see that two addressing forms of one pointer have the same effective address."""
    state = {r: (("E", r), 0) for r in GPR}
    before = []
    for k, i in enumerate(insns):
        before.append(dict(state))
        m, ops = i.mnemonic, i.operands
        if m == "call":
            for r in ("eax", "ecx", "edx"):
                state[r] = (("D", k, r), 0)
            continue
        dst = SUBREG.get(i.reg_name(ops[0].reg)) if ops and ops[0].type == X86.X86_OP_REG else None
        full = dst is not None and i.reg_name(ops[0].reg) == dst
        if m == "lea" and full and ops[1].type == X86.X86_OP_MEM:
            b, ix = regname(i, ops[1].mem.base), regname(i, ops[1].mem.index)
            if b in state and not ix:
                state[dst] = (state[b][0], state[b][1] + sdisp(ops[1].mem.disp))
                continue
            if b in state and ix in state:      # base + index*scale: a sum root, so `add r,s` and `lea r,[r+s+k]` agree
                state[dst] = (("S", state[b][0], state[ix][0], state[ix][1], ops[1].mem.scale),
                              state[b][1] + sdisp(ops[1].mem.disp))
                continue
        elif m == "add" and full and len(ops) == 2 and ops[1].type == X86.X86_OP_REG and i.reg_name(ops[1].reg) in state \
                and dst in state:
            s2 = state[i.reg_name(ops[1].reg)]
            state[dst] = (("S", state[dst][0], s2[0], s2[1], 1), state[dst][1])
            continue
        elif m == "mov" and full and len(ops) == 2 and ops[1].type == X86.X86_OP_REG and i.reg_name(ops[1].reg) in state:
            state[dst] = state[i.reg_name(ops[1].reg)]
            continue
        elif m in ("add", "sub") and full and len(ops) == 2 and ops[1].type == X86.X86_OP_IMM:
            v = sdisp(ops[1].imm)
            state[dst] = (state[dst][0], state[dst][1] + (v if m == "add" else -v))
            continue
        elif m in ("inc", "dec") and full:
            state[dst] = (state[dst][0], state[dst][1] + (1 if m == "inc" else -1))
            continue
        try:
            written = i.regs_access()[1]
        except capstone.CsError:
            written = ()
        for r in written:
            p = SUBREG.get(i.reg_name(r))
            if p:
                state[p] = (("D", k, p), 0)
    return before


class EA:
    """Effective-address comparison between the game's and our listing (see track())."""

    def __init__(self, o, n, a, b, rows):
        self.o, self.n, self.a, self.b = o, n, a, b
        self.so, self.sn = track(o), track(n)
        self.pos_o, self.pos_n = {}, {}
        for r, (i, j, _) in enumerate(rows):
            if i is not None:
                self.pos_o[i] = r
            if j is not None:
                self.pos_n[j] = r

    def ea(self, ins, st):
        """(root, total offset, index key) of the memory operand, or None when its base is not tracked."""
        m = mem_op(ins)
        if m is None:
            return None
        b, ix = regname(ins, m.mem.base), regname(ins, m.mem.index)
        if b not in st or (ix and ix not in st):
            return None
        return st[b][0], st[b][1] + sdisp(m.mem.disp), (st[ix] + (m.mem.scale,) if ix else None)

    def corr(self, ro, rn):
        """Do the game's root `ro` and ours `rn` denote the same value? Entry roots of one register do; a defined
        root does when both defining instructions read alike (registers masked) within a few rows of each other."""
        if ro[0] != rn[0]:
            return False
        if ro[0] == "E":
            return ro[1] == rn[1]
        if ro[0] == "S":
            return ro[3] == rn[3] and ro[4] == rn[4] and self.corr(ro[1], rn[1]) and self.corr(ro[2], rn[2])
        i, j = ro[1], rn[1]
        if self.o[i].mnemonic != self.n[j].mnemonic or abs(self.pos_o[i] - self.pos_n[j]) > 12:
            return False
        return norm(self.a[i]) == norm(self.b[j])

    def verdict(self, i, j):
        """('same'|'diff'|None, base offset difference, pointer difference) for one aligned pair."""
        eo, en = self.ea(self.o[i], self.so[i]), self.ea(self.n[j], self.sn[j])
        if eo is None or en is None or not self.corr(eo[0], en[0]):
            return None, 0, 0
        if (eo[2] is None) != (en[2] is None) or (eo[2] and (not self.corr(eo[2][0], en[2][0]) or eo[2][1:] != en[2][1:])):
            return None, 0, 0
        mo, mn = mem_op(self.o[i]), mem_op(self.n[j])
        bo, bn = self.so[i][regname(self.o[i], mo.mem.base)][1], self.sn[j][regname(self.n[j], mn.mem.base)][1]
        if eo[1] == en[1]:
            return "same", bn - bo, 0
        if self.occurs(self.n, self.sn, eo, self.o[i], True) and self.occurs(self.o, self.so, en, self.n[j], False):
            return "same", bn - bo, en[1] - eo[1]       # the two accesses were exchanged (stores/loads reordered)
        return "diff", bn - bo, en[1] - eo[1]

    def occurs(self, insns, states, want, like, want_is_orig):
        """Does `insns` (the other side) access effective address `want` (a (root, total, index) of the opposite
        side) with the same operation shape as `like`?"""
        for ins, st in zip(insns, states):
            if ins.mnemonic != like.mnemonic or [o.size for o in ins.operands] != [o.size for o in like.operands]:
                continue
            e = self.ea(ins, st)
            if e is None or e[1] != want[1] or (e[2] is None) != (want[2] is None):
                continue
            ro, rn = (want[0], e[0]) if want_is_orig else (e[0], want[0])
            if self.corr(ro, rn) and (e[2] is None or (e[2][1:] == want[2][1:] and (
                    self.corr(want[2][0], e[2][0]) if want_is_orig else self.corr(e[2][0], want[2][0])))):
                return True
        return False


def analyse(o, n, orig, img, orig_img, new_img, maxdelta, use_ea=True):
    """(findings, other) for one function. findings: [(offset, kind, detail, orig text, our text, conf)]; conf is
    hi/lo (see the module doc), `swap` when the same operand values occur on both sides (a reorder), `rebase` or
    `ea-same` (the same effective address reached through another base register value)."""
    def rd_o(a, k):
        try:
            return orig.read_va(a, k)
        except ValueError:
            return None
    co = all_keys(o, rd_o, orig_img, None)
    cn = all_keys(n, img.read, new_img, None)
    o_lo, o_hi = o[0].address, o[-1].address + o[-1].size
    n_lo, n_hi = n[0].address, n[-1].address + n[-1].size
    a = [harness.text(i, o_lo, o_hi) for i in o]
    b = [harness.text(i, n_lo, n_hi) for i in n]
    sm = SequenceMatcher(None, [i.mnemonic for i in o], [i.mnemonic for i in n], autojunk=False)
    findings, other, pairs = [], 0, []
    rows = []                      # (orig index or None, our index or None, kind): the aligned listing
    for op, a0, a1, b0, b1 in sm.get_opcodes():
        if op == "equal":
            for i, j in zip(range(a0, a1), range(b0, b1)):
                rows.append((i, j, harness._kind(a[i], b[j], o[i].size, n[j].size, orig_img, new_img)))
        else:
            for k in range(max(a1 - a0, b1 - b0)):
                rows.append((a0 + k if a0 + k < a1 else None, b0 + k if b0 + k < b1 else None, "x"))
    OK = (" ", "e", "r", "s")
    flagged = set()                 # row positions that produced a finding
    used_o, used_n = set(), set()

    def add(i, j, fs, conf, same_regs=False):
        for kind, detail, ok, nk in fs:
            # esc308: on a row whose registers are identical the exchanged constant lands where the game's does, so
            # it is not a scheduler swap (0xE3F20's k*19/k*38 stored to each other's field were hidden as `swap`)
            c = conf if same_regs or (co[ok] > cn[ok] and cn[nk] > co[nk]) else "swap"
            findings.append((o[i].address - o_lo, kind, detail, a[i], b[j], c))
            pairs.append((i, j))

    for r, (i, j, kd) in enumerate(rows):
        if i is None or j is None or o[i].mnemonic != n[j].mnemonic:
            continue
        fs = classify(o[i], n[j], orig, img, orig_img, new_img, maxdelta)
        if kd in OK:
            # esc308: rows the diff calls equal mask their literal addresses, so only a FLOAT finding can come from
            # them (displacements and immediates agree); a swapped pair of constants scores the same as the right one
            fs = [f for f in fs if f[0] == "FLOAT"]
        if fs:
            nb = [rows[x][2] for x in (r - 1, r + 1) if 0 <= x < len(rows) and rows[x][0] is not None and rows[x][1] is not None]
            add(i, j, fs, "hi" if any(x in OK for x in nb) else "lo", kd in (" ", "e"))
            flagged.add(r)
            used_o.add(i)
            used_n.add(j)
    # second chance: an orig instruction and one of ours of the same mnemonic that difflib did not pair (an extra
    # or missing instruction between them shifted the alignment: the `lea eax,[esi+0xa4]` vs `[esi+0xac]` of 0xDD850)
    window = 8
    cand_o = [(r, i) for r, (i, j, kd) in enumerate(rows) if i is not None and r not in flagged and (j is None or kd not in OK)]
    cand_n = [(r, j) for r, (i, j, kd) in enumerate(rows) if j is not None and r not in flagged and (i is None or kd not in OK)]
    for r, i in cand_o:
        best = None
        for r2, j in cand_n:
            if j in used_n or abs(r2 - r) > window or n[j].mnemonic != o[i].mnemonic:
                continue
            fs = classify(o[i], n[j], orig, img, orig_img, new_img, maxdelta)
            if fs and (best is None or abs(r2 - r) < best[0]):
                best = (abs(r2 - r), j, fs)
        if best:
            used_n.add(best[1])
            used_o.add(i)
            add(i, best[1], best[2], "near")
    # FIELDR rows that all move by the same delta are a rebased base register (the game addresses a sub-object
    # through `lea esi,[edi+0x30]`, we through edi, or vice versa): addressing form, not a wrong field.
    # Effective addresses: per finding, the base register's tracked value on each side. Equal totals = the same
    # field reached another way (`ea-same`); a proven difference (the roots correspond, the totals do not) keeps
    # the finding out of the `rebase` heuristic below (0x128C30's two matrix rows share a delta and are a real bug).
    ver = [(None, 0, 0)] * len(findings)
    if use_ea and findings:
        ea = EA(o, n, a, b, rows)
        ver = [ea.verdict(i, j) if f[1] in ("FIELD", "FIELDR") else (None, 0, 0) for f, (i, j) in zip(findings, pairs)]
        if DEBUG:
            for f, (i, j), v in zip(findings, pairs, ver):
                for ro, rn in ((ea.ea(o[i], ea.so[i]), ea.ea(n[j], ea.sn[j])),):
                    if ro and rn and ro[2] and rn[2] and ro[2][0][0] == "D" and rn[2][0][0] == "D":
                        print("  idx defs:", a[ro[2][0][1]], "|", b[rn[2][0][1]], ea.pos_o[ro[2][0][1]], ea.pos_n[rn[2][0][1]])
                    if ro and rn and ro[0][0] == "D" and rn[0][0] == "D":
                        print("  root defs:", a[ro[0][1]], "|", b[rn[0][1]], ea.pos_o[ro[0][1]], ea.pos_n[rn[0][1]])
                print("  dbg", f[3], "|", f[4], v, ea.ea(o[i], ea.so[i]), ea.ea(n[j], ea.sn[j]))
        # a `lea r,[b+k]` row shifts a pointer value: explained when a memory row proved ea-same through the same shift
        shifts = {v[1] for f, v in zip(findings, ver) if v[0] == "same" and not f[3].startswith("lea")}
        ver = [("same", v[1], v[2]) if (v[0] in ("same", "diff") and f[3].startswith("lea") and v[2] in shifts)
               else v for f, v in zip(findings, ver)]
    # Only rows that are not `swap` count towards a shared delta: 0x128C30's real wrong row shares its delta with a
    # swap-classed row (the pre-esc205 rule counted both and hid it).
    deltas = collections.Counter(re.search(r"delta ([+-]0x[0-9a-f]+)", f[2]).group(1)
                                 for f, v in zip(findings, ver) if f[1] == "FIELDR" and f[5] != "swap" and v[0] != "same")
    findings = [(f[0], f[1], f[2], f[3], f[4],
                 "ea-same" if v[0] == "same" else
                 "rebase" if f[1] == "FIELDR" and f[5] != "swap"
                 and deltas[re.search(r"delta ([+-]0x[0-9a-f]+)", f[2]).group(1)] >= 2 else f[5])
                for f, v in zip(findings, ver)]
    # `other`: rows that differ in some way that is neither agreement, regalloc/stack-slot nor a finding
    other = sum(1 for r, (i, j, kd) in enumerate(rows)
                if not (i is not None and j is not None and kd in OK) and r not in flagged
                and not (i is not None and i in used_o) and not (j is not None and j in used_n))
    return findings, other


def function_pair(orig, va, starts, text, tva, syms, new_starts, sva):
    o_end = next((f for f in starts if f > va), None)
    o = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
    n = harness.func_insns(text[sva - tva:], sva, next((v for v in new_starts if v > sva), None))
    return o, n


def resolve_symbol(name, syms):
    cand = [s for s in syms if name in s]
    if len(cand) > 1 and name in syms:
        cand = [name]
    return syms[cand[0]] if len(cand) == 1 else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--va", nargs="*", default=[], help="only these function VAs")
    ap.add_argument("--tu", nargs="*", default=[], help="only TUs whose src path contains one of these")
    ap.add_argument("--maxdelta", type=lambda s: int(s, 0), default=0x1000)
    ap.add_argument("--min-conf", choices=("lo", "hi"), default="lo")
    ap.add_argument("--swaps", action="store_true", help="also keep findings hidden as swap / rebase / ea-same")
    ap.add_argument("--all", action="store_true", help="same as --swaps (every hidden class, ea-same included)")
    ap.add_argument("--no-ea", action="store_true", help="skip the effective-address filter (the pre-esc205 behaviour)")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "fieldcheck.tsv"))
    ap.add_argument("--top", type=int, default=40, help="functions listed on stdout")
    ap.add_argument("-v", "--verbose", action="store_true", help="print every finding row")
    ap.add_argument("--dir", help="harness build dir to use instead of the last build (with --va and --src)")
    ap.add_argument("--src", help="with --dir: the src file (rel to src/ or path) whose targets to look up")
    a = ap.parse_args()
    want = {int(v, 0) for v in a.va}
    import json
    ledger = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    tus = ledger.get("files") or ledger
    orig = Xbe(repo_paths.orig("default.xbe"))
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    starts = harness.original_function_starts()
    jobs = []   # (rel, outdir, files-or-None, set of VAs or None)
    if a.dir:
        jobs.append((a.src, a.dir, None, want))
    else:
        for rel, entry in sorted(tus.items()):
            if not isinstance(entry, dict) or "results" not in entry:
                continue
            if a.tu and not any(f in rel.replace("\\", "/") for f in a.tu):
                continue
            bad = {int(k, 16) for k, v in entry["results"].items() if v != "MATCH" and v != "symbol not found"}
            if want:
                bad &= want
            if not bad:
                continue
            outdir = os.path.join(ROOT, "build", "harness",
                                  "src__" + os.path.splitext(rel)[0].replace("\\", "__").replace("/", "__"))
            jobs.append((rel, outdir, None, bad))
    funcs, nfun = [], 0
    for rel, outdir, _, bad in jobs:
        dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
        if not os.path.exists(dll) or not os.path.exists(mapf):
            continue
        img = datacheck.Image(dll, mapf)
        try:
            _, targets = datacheck.tu_targets(rel.replace("/", os.sep) if not os.path.isabs(rel) else rel)
        except (SystemExit, Exception):  # noqa: BLE001
            continue
        syms = harness.map_symbols(mapf)
        new_starts = sorted(set(syms.values()))
        _, tva, text = harness.pe_text(dll)
        new_img = (img.base, img.base + 0x1000000)
        for va_s, name in targets:
            va = int(va_s, 16)
            if bad and va not in bad:
                continue
            sva = resolve_symbol(name, syms)
            if sva is None:
                continue
            o, n = function_pair(orig, va, starts, text, tva, syms, new_starts, sva)
            if not o or not n:
                continue
            nfun += 1
            fs, other = analyse(o, n, orig, img, orig_img, new_img, a.maxdelta, not a.no_ea)
            hidden = ("swap", "rebase", "ea-same")
            other += sum(1 for f in fs if f[5] in hidden)     # a swapped/rebased operand is a schedule/addressing difference
            if not (a.swaps or a.all):
                fs = [f for f in fs if f[5] not in hidden]
            if a.min_conf == "hi":
                fs = [f for f in fs if f[5] == "hi"]
            if not fs:
                continue
            sc = None
            if len(o) * len(n) <= 4_000_000:
                sc = harness.score(o, n, orig_img, new_img)
            funcs.append(dict(va=va, tu=rel, score=sc, other=other, findings=fs, nins=len(o)))
    funcs.sort(key=lambda f: (f["other"], -len([x for x in f["findings"] if x[5] == "hi"]), -len(f["findings"])))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as fh:
        fh.write("va\ttu\tscore\tother\tconf\tkind\toffset\tdetail\tgame\tours\n")
        for f in funcs:
            for off, kind, detail, t1, t2, conf in f["findings"]:
                fh.write(f"{f['va']:#x}\t{f['tu']}\t{f['score']}\t{f['other']}\t{conf}\t{kind}\t+{off:#x}\t{detail}\t{t1}\t{t2}\n")
    nk = {}
    for f in funcs:
        for x in f["findings"]:
            nk[x[1]] = nk.get(x[1], 0) + 1
    print(f"{nfun} functions checked; {len(funcs)} flagged; findings by kind {nk}; "
          f"{sum(1 for f in funcs if f['other'] == 0)} with other == 0; wrote {os.path.relpath(a.out, ROOT)}")
    for f in funcs[:a.top if not a.verbose else None]:
        kinds = {}
        for x in f["findings"]:
            kinds[x[1]] = kinds.get(x[1], 0) + 1
        ex = f["findings"][0]
        print(f"{f['va']:#010x} {f['tu']} score={f['score']} other={f['other']} "
              f"{' '.join(f'{k}x{v}' for k, v in sorted(kinds.items()))} [{ex[5]}] +{ex[0]:#x} {ex[3]} | {ex[4]}  ({ex[2]})")
        if a.verbose:
            for off, kind, detail, t1, t2, conf in f["findings"]:
                print(f"      {kind:6} {conf} +{off:#x}  {t1} | {t2}  ({detail})")


if __name__ == "__main__":
    main()
