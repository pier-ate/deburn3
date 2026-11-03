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

  ABSFIELD (esc389) an absolute data operand (`[abs]`, `[idx*s + abs]`, or an immediate address `push/mov r, abs`)
          whose object is the same on both sides but the offset differs: ours is resolved to `symbol + offset`
          through the harness map, the symbol to its game address (config/symbols.csv and `// 0x...` comments via
          datacheck.expected_addresses; the TU's own src file overrides, its drivers only fill missing names), and
          that + offset is compared with the game's operand. harness.py masks these addresses, so the rows score as
          equal: 0x87DE0 / 0x87600 read g_frontEndRequest.m_1c where the game reads +0xC8 / +0x24.
  ABSSYM  (esc389) the same, but the game's operand lies in another known object (nearest symbols.csv/comment
          address at or below it): a wrong global, or a wrong array index past the object (g_promptButtons[0] for
          [7] is ABSFIELD; g_hudBarTexture 0x46093C for 0x464658 is ABSSYM).
          Not compared: literals/strings/vtables (FLOAT, datacheck), our symbols with no known game address, offsets
          past a known size, game .rdata constants equal to ours (a named const vs the pool), and rows with a FLOAT
          finding. Extra hidden classes (shown with --all): `static` = a large offset into an object of unknown
          size far from the game's operand, or a game object the TU defines that our map does not name (maps list
          no statics: function-local statics land after the previous symbol); `ea-same` for an immediate pointer
          whose accesses reach the same fields from another anchor (anchor_same); `swap` for an exchanged access
          (the multiset test), on identical-register rows only when it is not a 2-cycle (alignment drift over a run
          of similar accesses) or when a neighbouring exchanged row has the same register operand (commutative sums,
          x87 product chains), or when the game accesses our object within 3 instructions. `shift` (visible): two or
          more findings with the same delta, a wrong index or a mis-annotated object. The detail ends with [new]
          (neither object occurs on the other side: the strongest signature), [both], or which side has the other's.
          --abs (= --kinds ABSFIELD ABSSYM) lists only these; --no-abs skips them.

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


DECL_ADDR = re.compile(r"^((?:static\s+|extern\s+)?[A-Za-z_][^;]*);\s*//\s*(.*)$")
COMMENT_ADDR = re.compile(r"\b(?:0x)?0*([0-9A-Fa-f]{5,6})\b")


def decl_addresses(line):
    """[(identifier, va)] of one file-scope declaration line with an address comment: `T name; // 0x...`, also
    `T a, b, c; // 0xA / 0xB / 0xC` (one address per declarator, else nothing)."""
    m = DECL_ADDR.match(line)
    if not m or "(" in re.sub(r"\{[^}]*\}|\[[^\]]*\]", "", m.group(1).split("=")[0]):
        return []                                   # a function declaration / prototype
    decl = m.group(1)
    while True:                                     # drop initialisers' nested braces and brackets
        d2 = re.sub(r"\{[^{}]*\}|\[[^\[\]]*\]|\([^()]*\)", "", decl)
        if d2 == decl:
            break
        decl = d2
    names = []
    for part in decl.split(","):
        part = part.split("=")[0].strip()
        mm = re.search(r"([A-Za-z_]\w*)\s*$", part)
        if not mm:
            return []
        names.append(mm.group(1))
    if re.match(r"\s*(?:0x)?[0-9A-Fa-f]+\s*(?:-ish|\?|~)", m.group(2)) or m.group(2).lstrip().startswith(("~", "near", "about")):
        return []                                   # an approximate address
    addrs = [int(x, 16) for x in COMMENT_ADDR.findall(m.group(2).split("(")[0]) if re.search(r"\d", x)]
    if not addrs or (len(names) > 1 and len(addrs) != len(names)):
        return []
    return list(zip(names, addrs if len(names) > 1 else addrs[:1]))


def file_addresses(files):
    """(esc389) {identifier: game va} from the file-scope `T name; // 0x...` lines of a TU's own files (src + its
    drivers): they win over the tree-wide map, where one identifier (a file static, a driver stand-in) can carry
    another TU's address."""
    out = {}
    for f in files or ():
        try:
            lines = open(f, encoding="utf-8", errors="replace").read().split("\n")
        except OSError:
            continue
        for line in lines:
            if line[:1] in (" ", "\t", "/", "#", "}", "{"):
                continue
            for name, va in decl_addresses(line):
                if datacheck.DATA_RANGE[0] <= va < datacheck.DATA_RANGE[1]:
                    out[name] = va
    return out


class AbsMap:
    """(esc389) Absolute data operands, ours and the game's, as `object + offset`.

    Ours: the harness map's nearest data symbol at or below the address (datacheck.Image.resolve) and that symbol's
    game address (datacheck.expected_addresses: config/symbols.csv, `// 0x...` comments in src/ and include/,
    overridden by the TU's own files). The game's: the nearest known object at or below the address (the same map,
    reversed). `img` needs resolve/next_symbol/before/text (datacheck.Image); tests pass a stand-in."""

    def __init__(self, img, exp=None, sizes=None, local=None):
        self.img = img
        self.exp = dict(datacheck.expected_addresses() if exp is None else exp)
        self.exp.update(local or {})
        self.local = set(local or ())
        self.orig = None            # the game Xbe, for same_constant
        self.hints = {}             # (game va, our va) -> 'static' (see verdict)
        self.sizes = datacheck.sizes() if sizes is None else sizes
        rev = {}
        for k, v in sorted(self.exp.items()):
            rev.setdefault(v, k)
        self.rev = sorted(rev.items())
        self.rev_va = [v for v, _ in self.rev]

    def ours(self, b):
        """(name, offset, game va it stands for) of our address b, or None (literal, string, vtable, unknown)."""
        if self.img.text[0] <= b < self.img.text[1]:
            return None
        sym, off = self.img.resolve(b)
        if sym is None or sym.startswith(("__real@", "??_C@", "??_7", "__xmm@", "__mask@")):
            return None
        name = datacheck.ident(sym)
        if name is None or name not in self.exp:
            return None
        size = self.sizes.get(name)
        if size and off >= size:
            return None             # past our object: an unlisted static LTCG placed after it (maps list no statics)
        if not size and off >= datacheck.BIG_OFFSET:
            return None             # the same, size unknown
        return name, off, self.exp[name] + off

    def game(self, a):
        """(name, offset) of the nearest known game object at or below a (within 0x4000), or (None, 0)."""
        import bisect
        i = bisect.bisect_right(self.rev_va, a) - 1
        if i < 0 or a - self.rev[i][0] >= 0x4000:
            return None, 0
        return self.rev[i][1], a - self.rev[i][0]

    def explained(self, a, b):
        """datacheck.check's exceptions: `array - k` of the next object, an earlier object + offset (a stand-in array
        declared smaller than the game's ran into the next harness global)."""
        nxt = self.img.next_symbol(b)
        if nxt and nxt[0] - b <= 0x20:
            n = datacheck.ident(nxt[1])
            if n in self.exp and self.exp[n] - (nxt[0] - b) == a:
                return True
        return any(self.exp.get(datacheck.ident(s)) is not None and self.exp[datacheck.ident(s)] + (b - sa) == a
                   for sa, s in self.img.before(b, 8))

    def same_constant(self, a, b, size):
        """Game operand in .rdata (read-only constants) and ours a read-only object with the same bytes: the same
        constant from another place (a named const vs the LTCG pool), not a wrong object. Needs orig (set by main)."""
        if self.orig is None or not RDATA[0] <= a < RDATA[1] or size not in (1, 2, 4, 8, 16):
            return False
        if not getattr(self.img, "readonly", lambda v: False)(b):
            return False
        try:
            og = self.orig.read_va(a, size)
        except ValueError:
            return False
        return og == self.img.read(b, size)

    def key(self, b):
        """Comparable key of our address (for the swap multiset): ('A', the game va it stands for)."""
        r = self.ours(b)
        return ("A", r[2]) if r else None

    def verdict(self, a, b):
        """(kind, detail) for the game address a against our address b, or None when they agree or cannot be
        compared. ABSFIELD: our symbol is the game's object, another offset; ABSSYM: another object."""
        if not datacheck.DATA_RANGE[0] <= a < datacheck.DATA_RANGE[1]:
            return None
        r = self.ours(b)
        if r is None:
            return None
        name, off, want = r
        if want == a or self.explained(a, b):
            return None
        base = self.exp[name]
        size = self.sizes.get(name)
        gname, goff = self.game(a)
        # datacheck's WRONG? rule: a large offset into an object of unknown size, far from the game's operand, is
        # usually a static (function-local or file-scope) the map does not list, placed after `name`: `static`.
        # So is a game operand whose object the TU itself defines with an address but our map does not name.
        sure = off == 0 or (size and off < size) or abs(a - want) <= 0x100
        exact = gname is not None and goff == 0
        if not sure and not (exact and gname in self.img.names):
            self.hints[(a, want)] = "static"
        elif gname is not None and gname != name and gname in self.local and gname not in self.img.names:
            self.hints[(a, want)] = "static"
        if gname == name or (size and base <= a < base + size) or (gname is None and 0 <= a - base < 0x1000):
            return "ABSFIELD", f"{name}+{off:#x} vs game +{a - base:#x} (orig {a:#x}, ours = {want:#x})"
        g = f"{gname}+{goff:#x}" if gname else "?"
        return "ABSSYM", f"{name}+{off:#x} = {want:#x} vs game {g} (orig {a:#x})"


def abs_operands(ins, img_range):
    """Absolute image addresses an instruction uses: [(kind, address, index scale)] with kind 'M' for a memory
    operand with no base register (an index is allowed: `[eax*4 + table]`), 'I' for an immediate (`push offset g_x`,
    `mov ecx, offset g_x`)."""
    out = []
    if ins.mnemonic == "call" or ins.mnemonic.startswith("j"):
        return out
    for o in ins.operands:
        if o.type == X86.X86_OP_MEM and not o.mem.base:
            v = o.mem.disp & 0xFFFFFFFF
            if img_range[0] <= v < img_range[1]:
                out.append(("M", v, o.mem.scale if o.mem.index else 0))
        elif o.type == X86.X86_OP_IMM:
            v = o.imm & 0xFFFFFFFF
            if img_range[0] <= v < img_range[1]:
                out.append(("I", v, 0))
    return out


def classify_abs(oi, ni, absmap, orig_img, new_img):
    """(esc389) ABSFIELD / ABSSYM findings for one aligned pair of the same mnemonic and operand shape."""
    if absmap is None:
        return []
    ao, an = abs_operands(oi, orig_img), abs_operands(ni, new_img)
    if len(ao) != len(an):
        return []
    out = []
    for (ko, a, so), (kn, b, sn) in zip(ao, an):
        if ko != kn or so != sn:
            continue
        if absmap.same_constant(a, b, mem_op(oi).size if ko == "M" else 8):
            # (an immediate: the address of a const object, e.g. a function-local `static const CgsID` that our map
            # does not list, passed by pointer: 0x151B70 kLoopSoundId vs 0x39CB38; 8 equal bytes)
            continue        # the same constant read from another const object (g_k3A1248 vs the pool): FLOAT's domain
        v = absmap.verdict(a, b)
        if v:
            out.append((v[0], v[1], ("A", a), absmap.key(b)))
    return out


ABS_KINDS = ("ABSFIELD", "ABSSYM")
RDATA = (0x36B7C0, 0x3B2360)        # the game's .rdata (its constants: named const objects + the LTCG float pool)


def reg_operand(ins):
    """The operand text of an instruction other than its memory/immediate address operand (`xmm1` of
    `movss [A], xmm1`, `ecx` of `add ecx, [A]`), or None."""
    parts = [p.strip() for p in ins.op_str.split(",")]
    regs = [p for p in parts if "[" not in p and not p.startswith("0x") and not p.isdigit()]
    if not regs and ins.mnemonic in ("fadd", "fmul"):
        return "st0"                # x87 `fmul [A]` ... `fmul [B]`: the product chain on st(0) (0x115130)
    return regs[0] if len(regs) == 1 else None


def anchor_eas(insns, k, val, window=60):
    """(esc389) Effective addresses reached through the register that instruction k loads with the absolute value
    `val` (`mov ecx, 0x731FC4`, `lea`, `add edi, imm`): {(address, index scale)} of the memory operands based on it in
    the next `window` instructions, following add/sub imm and inc/dec, until it is overwritten (or a call clobbers
    it). Linear like track(); None when the instruction does not load a full register."""
    ins = insns[k]
    if not ins.operands or ins.operands[0].type != X86.X86_OP_REG:
        return None
    r = ins.reg_name(ins.operands[0].reg)
    if r not in GPR or r in STACK_REGS:
        return None
    off, eas = 0, set()
    for x in insns[k + 1:k + 1 + window]:
        if x.mnemonic == "ret":
            break
        for o in x.operands:
            if o.type == X86.X86_OP_MEM and o.mem.base and x.reg_name(o.mem.base) == r:
                eas.add((val + off + sdisp(o.mem.disp), o.mem.scale if o.mem.index else 0))
        if x.mnemonic == "call":
            if r in ("eax", "ecx", "edx"):
                break
            continue
        ops = x.operands
        if ops and ops[0].type == X86.X86_OP_REG and SUBREG.get(x.reg_name(ops[0].reg)) == r:
            if x.mnemonic in ("add", "sub") and len(ops) == 2 and ops[1].type == X86.X86_OP_IMM:
                off += sdisp(ops[1].imm) * (1 if x.mnemonic == "add" else -1)
                continue
            if x.mnemonic in ("inc", "dec"):
                off += 1 if x.mnemonic == "inc" else -1
                continue
            if x.mnemonic in ("cmp", "test", "push"):
                continue
            break
    return eas


def anchor_same(o, i, n, j, a, want):
    """A pointer register loaded with another address of the same object whose accesses land on the same fields
    (an induction variable anchored on another member: 0x1643B0 `mov ecx, &c[0].e[1]` against `&c[0].e[0]`)."""
    eo, en = anchor_eas(o, i, a), anchor_eas(n, j, want)
    if not eo or not en:
        return False
    common = len(eo & en)
    return common * 2 >= min(len(eo), len(en))


def abs_postpass(findings, absx, deltas, o):
    """(esc389) Second look at the ABS findings of one function.
    1. Exchanged accesses on identical-register rows are kept (two stored values / loaded operands exchanged in the
       source: real), unless another such row within 6 game instructions uses the same register operand: then the
       two are one commutative order (`mov ecx,[A]; add ecx,[B]` against `[B]`/`[A]`: 0x81BB0) or two stores of one
       register exchanged (0x2EF90 g_blurTune+8/+0xC): `swap`.
    2. Two or more findings with the same non-zero delta (game va - the game va ours stands for) that are not
       otherwise explained are labelled `shift` (still listed): either a wrong array index (every field of the
       element moves alike: g_promptButtons[0] for [7] in 0x72600, two rows of +0x38, a behaviour bug) or an object
       declared at the wrong address / with a shifted layout (0x13B480: g_engineLayerCfg, g_skidGroup,
       g_wheelSlipScale all +4, 40 rows); summarised per symbol on stdout."""
    out = list(findings)
    for k, i in absx.items():
        r = reg_operand(o[i])
        if r and any(k2 != k and abs(i2 - i) <= 6 and reg_operand(o[i2]) == r for k2, i2 in absx.items()):
            f = out[k]
            out[k] = f[:5] + ("swap",)
    live = collections.Counter(d for k, d in deltas.items() if d and out[k][5] in ("hi", "lo", "near"))
    for k, d in deltas.items():
        f = out[k]
        if d and f[5] in ("hi", "lo", "near") and live[d] >= 2:
            out[k] = f[:5] + ("shift",)
    return out


def classify(oi, ni, orig, img, orig_img, new_img, maxdelta, absmap=None):
    """Findings for one aligned pair with the same mnemonic: [(kind, detail)]."""
    out = []
    if oi.mnemonic in ("call",) or oi.mnemonic.startswith("j"):
        return out
    shape = lambda i: [(o.type, o.size) for o in i.operands]
    if shape(oi) != shape(ni):
        return out      # a store paired with a load, a byte op with a dword op: not the same access
    out.extend(classify_abs(oi, ni, absmap, orig_img, new_img))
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
    if any(f[0] == "FLOAT" for f in out):
        out = [f for f in out if f[0] not in ABS_KINDS]     # a constant read: FLOAT already compares the values
    return out


def all_keys(insns, read, img_range, text_range, absf=None):
    """Multiset of the comparable operands of a whole function (displacements, immediates, float literal bits),
    keyed like classify's findings. A finding whose game operand also occurs on our side (and vice versa) is only
    a reordering/swap of the same operands (two loads exchanged by the scheduler), not a wrong field.
    `absf(address)` -> key or None adds the absolute data operands as ('A', game va) (esc389)."""
    c = collections.Counter()
    for i in insns:
        if i.mnemonic == "call" or i.mnemonic.startswith("j"):
            continue
        if absf is not None:
            for _, v, _ in abs_operands(i, img_range):
                k = absf(v)
                if k is not None:
                    c[k] += 1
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


def analyse(o, n, orig, img, orig_img, new_img, maxdelta, use_ea=True, absmap=None):
    """(findings, other) for one function. findings: [(offset, kind, detail, orig text, our text, conf)]; conf is
    hi/lo (see the module doc), `swap` when the same operand values occur on both sides (a reorder), `rebase` or
    `ea-same` (the same effective address reached through another base register value)."""
    def rd_o(a, k):
        try:
            return orig.read_va(a, k)
        except ValueError:
            return None
    co = all_keys(o, rd_o, orig_img, None, (lambda v: ("A", v)) if absmap else None)
    cn = all_keys(n, img.read, new_img, None, absmap.key if absmap else None)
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

    absx = {}                       # finding index -> exchanged on an identical-register row (see below)
    o_abs_at = collections.defaultdict(list)    # game absolute address -> instruction indices using it
    n_key_at = collections.defaultdict(list)    # ('A', game va ours stands for) -> our instruction indices
    if absmap:
        for k, ins in enumerate(o):
            for _, v, _ in abs_operands(ins, orig_img):
                o_abs_at[v].append(k)
        for k, ins in enumerate(n):
            for _, v, _ in abs_operands(ins, new_img):
                kk = absmap.key(v)
                if kk:
                    n_key_at[kk].append(k)
    pos_o = {i: r for r, (i, j, _) in enumerate(rows) if i is not None}
    pos_n = {j: r for r, (i, j, _) in enumerate(rows) if j is not None}
    deltas_abs = {}                 # finding index -> game va - the game va ours stands for

    def add(i, j, fs, conf, same_regs=False):
        for kind, detail, ok, nk in fs:
            if kind in ABS_KINDS:
                # esc389: the game's object also accessed by ours and ours by the game's = an exchanged access
                # (scheduler order, or two exchanged source operands); on an identical-register row it stays unless
                # a neighbouring exchanged row has the same register operand (commutative order: below)
                exch = not (co[ok] > cn[ok] and cn[nk] > co[nk])
                hint = absmap.hints.get((ok[1], nk[1]))
                c = hint or ("swap" if exch and not same_regs else conf)
                if not hint and nk and any(x.type == X86.X86_OP_IMM and x.imm & 0xFFFFFFFF == ok[1] for x in o[i].operands) \
                        and anchor_same(o, i, n, j, ok[1], nk[1]):
                    c = "ea-same"
                if exch and same_regs and not hint:
                    # a source swap is a 2-cycle: the row where the game uses our object is aligned with one where
                    # ours uses the game's (0xE3F20-like). Otherwise the alignment drifted by a row over a run of
                    # similar accesses (0x13B480's table of `mov [esi], &field` stores: every pair one field apart)
                    cyc = any(pos_n.get(l) == pos_o.get(k) for k in o_abs_at.get(nk[1], ()) for l in n_key_at.get(ok, ()))
                    if not cyc:
                        c = "swap"
                    else:
                        absx[len(findings)] = i
                # the game accesses our object within 3 instructions of this one: two neighbouring loads in the
                # other order whose partner our map cannot name (0xA0BF0 `[0x4A1D4C]`/`[0x5729A8]` around an add)
                if c in ("hi", "lo", "near") and not hint and nk and any(abs(k - i) <= 3 for k in o_abs_at.get(nk[1], ())):
                    c = "swap"
                # where else each side's object occurs: `new` = the game's address never occurs in ours and ours
                # never in the game (the 0x87DE0 signature: a field read only by one side); `both` = each occurs on
                # the other side too (a CSE / reload difference more often than a wrong field)
                detail += " [new]" if not cn[ok] and not co[nk] else " [both]" if cn[ok] and co[nk] else \
                    " [ours elsewhere in game]" if co[nk] else " [game's elsewhere in ours]"
                findings.append((o[i].address - o_lo, kind, detail, a[i], b[j], c))
                pairs.append((i, j))
                deltas_abs[len(findings) - 1] = (ok[1] - nk[1]) if nk else 0
                continue
            # esc308: on a row whose registers are identical the exchanged constant lands where the game's does, so
            # it is not a scheduler swap (0xE3F20's k*19/k*38 stored to each other's field were hidden as `swap`)
            c = conf if same_regs or (co[ok] > cn[ok] and cn[nk] > co[nk]) else "swap"
            findings.append((o[i].address - o_lo, kind, detail, a[i], b[j], c))
            pairs.append((i, j))

    for r, (i, j, kd) in enumerate(rows):
        if i is None or j is None or o[i].mnemonic != n[j].mnemonic:
            continue
        fs = classify(o[i], n[j], orig, img, orig_img, new_img, maxdelta, absmap)
        if kd in OK:
            # esc308: rows the diff calls equal mask their literal addresses, so only a FLOAT finding can come from
            # them (displacements and immediates agree); a swapped pair of constants scores the same as the right one.
            # esc389: the same for absolute data operands (0x87DE0 read g_frontEndRequest+0x1C on an equal row)
            fs = [f for f in fs if f[0] in ("FLOAT", "ABSFIELD", "ABSSYM")]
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
            fs = classify(o[i], n[j], orig, img, orig_img, new_img, maxdelta, absmap)
            if fs and (best is None or abs(r2 - r) < best[0]):
                best = (abs(r2 - r), j, fs)
        if best:
            used_n.add(best[1])
            used_o.add(i)
            add(i, best[1], best[2], "near")
    if deltas_abs:
        findings = abs_postpass(findings, absx, deltas_abs, o)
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


def abs_sets(o, n, absmap, orig_img, new_img, loose=False):
    """(esc391) Direct absolute data reads/writes (`[abs]`, no index, no immediates) of one function as SETS of game
    addresses, regardless of alignment: ours mapped through absmap (symbol + offset -> game address). Returns
    [(object, game_only offsets, ours_only offsets)] for every game object both sides touch whose offset sets differ.
    The paired ABSFIELD rows mispair in long functions (0xF9CE0 g_feBoxPts: every game address is also written by
    ours); a game-only offset next to an ours-only one in the same object is what a wrong field looks like."""
    # grouped by OUR object (its game address from the map); the game's addresses are attributed to every one of our
    # objects whose span (known size, else up to the largest offset ours uses + 0x40) contains them, so a nested
    # known name in the game map (g_fe_463C98 inside g_frontEndRequest) does not split the comparison
    lo, hi = datacheck.DATA_RANGE
    gaddr = set()
    for ins in o:
        for kind, v, sc in abs_operands(ins, orig_img):
            if kind == "M" and not sc and lo <= v < hi:
                gaddr.add(v)
    objs = {}
    for ins in n:
        for kind, v, sc in abs_operands(ins, new_img):
            if kind != "M" or sc:
                continue
            r = absmap.ours(v)
            if r:
                objs.setdefault(r[0], set()).add(r[1])
    out = []
    for name in sorted(objs):
        base, mine = absmap.exp[name], objs[name]
        span = absmap.sizes.get(name) or max(mine) + 0x40
        theirs = {a - base for a in gaddr if 0 <= a - base < span}
        g, m = theirs - mine, mine - theirs
        if (g and m) or (loose and (g or m)):
            out.append((name, sorted(g), sorted(m)))
    return out


def main_absset(a, jobs, orig, orig_img, starts):
    rows, nfun = [], [0]
    for rel, outdir, _, bad in jobs:
        dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
        if not os.path.exists(dll) or not os.path.exists(mapf):
            continue
        try:
            img = datacheck.Image(dll, mapf)
            files, targets = datacheck.tu_targets(rel.replace("/", os.sep))
        except (SystemExit, Exception):  # noqa: BLE001
            continue
        local = file_addresses(files[1:])
        local = {k: v for k, v in local.items() if k not in datacheck.expected_addresses()}
        local.update(file_addresses(files[:1]))
        absmap = AbsMap(img, local=local)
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
            if o and n:
                nfun[0] += 1
                for base, g, m in abs_sets(o, n, absmap, orig_img, new_img, a.loose):
                    rows.append((va, rel.replace("\\", "/"), base, g, m))
    out = os.path.join(ROOT, "build", "reports", "absset.tsv")
    with open(out, "w", encoding="utf-8") as fh:
        fh.write("va\ttu\tobject\tgame_only\tours_only\n")
        for va, rel, base, g, m in rows:
            line = "%#x\t%s\t%s\t%s\t%s" % (va, rel, base, " ".join("+%#x" % x for x in g), " ".join("+%#x" % x for x in m))
            fh.write(line + "\n")
            print(line)
    print("%d functions, %d object rows -> %s" % (nfun[0], len(rows), os.path.relpath(out, ROOT)))


ARG_WIN = 16


def _arg_norm(v, img_range):
    """An immediate as a comparable constant: addresses of the image (masked by the harness) become 'A'."""
    v &= 0xFFFFFFFF
    return "A" if img_range[0] <= v < img_range[1] else v


def _arg_window(ins, k, npush, img_range):
    """Constants set up in the straight-line window before ins[k] (a call or a jmp into the call's window):
    `push imm` (up to npush; a push of a register counts as a position) and the closest register immediates
    (mov r,imm / mov r8,imm / xor r,r / or r,-1). Returns (Counter of values with addresses dropped, the pushes in
    argument order: value, 'A' or None for a non-constant push)."""
    out, seen, plist = collections.Counter(), set(), []
    j = k - 1
    while j >= 0 and k - j <= ARG_WIN:
        i = ins[j]
        m = i.mnemonic
        if m in ("call", "ret", "jmp") or m.startswith("j"):
            break
        ops = i.op_str
        if m == "push":
            if len(plist) < npush:
                mm = re.fullmatch(r"(-?0x[0-9a-f]+|\d+)", ops)
                v = _arg_norm(int(mm.group(1), 0), img_range) if mm else None
                if v is not None and v != "A":
                    out[v] += 1
                plist.append(v)
            j -= 1
            continue
        try:
            _, wr = i.regs_access()
            w = {i.reg_name(r) for r in wr} - {"esp", "eflags"}
        except Exception:  # noqa: BLE001
            w = set()
        imm = None
        mm = re.fullmatch(r"(e[a-d]x|e[sd]i|ebp|[a-d]l), (-?0x[0-9a-f]+|\d+)", ops)
        if m == "mov" and mm:
            imm = (mm.group(1), int(mm.group(2), 0))
        elif m == "xor":
            mm = re.fullmatch(r"(\w+), (\w+)", ops)
            if mm and mm.group(1) == mm.group(2):
                imm = (mm.group(1), 0)
        elif m == "or":
            mm = re.fullmatch(r"(e\w\w), (0xffffffff|-1)", ops)
            if mm:
                imm = (mm.group(1), -1)
        if imm and imm[0] not in seen:
            v = _arg_norm(imm[1], img_range)
            if v != "A":
                out[v] += 1
        seen |= w
        j -= 1
    return out, plist


def call_consts(ins, k, npush, img_range):
    """(esc393) Constant arguments of the direct call ins[k]: (value Counter, pushes or None). The Counter pools the
    call's own window and the window of every `jmp` that lands inside it (tail-merged argument set-ups:
    `push a / jmp L` ... `push b / L: call`), pushes and register immediates together, so a callee whose convention
    differs between the game and our stand-in (stack vs register args) still compares. The pushes (argument order)
    are given only when no arm merges in."""
    lo = k
    while lo > 0 and k - lo < ARG_WIN and not (ins[lo - 1].mnemonic in ("call", "ret", "jmp")
                                               or ins[lo - 1].mnemonic.startswith("j")):
        lo -= 1
    a0, a1 = ins[lo].address, ins[k].address
    c, plist = _arg_window(ins, k, npush, img_range)
    for j, i in enumerate(ins):
        if j != k and i.mnemonic == "jmp" and i.operands and i.operands[0].type == capstone.x86.X86_OP_IMM \
                and a0 <= i.operands[0].imm <= a1:
            c.update(_arg_window(ins, j, npush, img_range)[0])
            plist = None
    return c, plist


def arg_diffs(gsites, osites):
    """(esc393) Paired call sites of ONE callee in one function: gsites/osites = [(site, (Counter, pushes))] in address
    order. Sites whose constants (and push order) occur on the other side are dropped (block order may differ); the
    rest pair in order. A pair is reported when BOTH sides have a constant the other lacks, or, same constants, when
    both have the same number of pushes and a position holds two different constants (`F(1, false)` for the game's
    `F(0, true)`): [(gsite, osite, game_only, ours_only)] (for the order case the two push lists)."""
    def key(c):
        # the push order only matters (and only keys) when a site pushes two or more constants
        order = tuple(v for v in (c[1] or ()) if isinstance(v, int))
        return tuple(sorted(c[0].items(), key=str)), order if len(order) >= 2 else None

    def rest(mine, other):
        pool = collections.Counter(key(c) for _, c in other)
        out = []
        for s, c in mine:
            if pool[key(c)]:
                pool[key(c)] -= 1
            else:
                out.append((s, c))
        return out
    out = []
    for (gs, (gc, gp)), (os_, (oc, op)) in zip(rest(gsites, osites), rest(osites, gsites)):
        g, o = gc - oc, oc - gc
        if g and o:
            out.append((gs, os_, sorted(g, key=str), sorted(o, key=str)))
        elif not g and not o and gp is not None and op is not None and len(gp) == len(op) and any(
                isinstance(x, int) and isinstance(y, int) and x != y for x, y in zip(gp, op)):
            out.append((gs, os_, ["order"] + list(gp), ["order"] + list(op)))
    return out


def main_args(a, jobs, orig_img):
    """(esc393) --args: constant call arguments per paired call site (callee mapped by name, as retslot.py)."""
    import callsiteaudit as ca
    import retslot as rs
    cs = ca.new_cs()
    game = ca.Game(cs)
    names = rs.build_names()
    rows, nfun = [], 0
    for rel, outdir, _, bad in jobs:
        tu = rel.replace("\\", "/")
        if not os.path.exists(os.path.join(ROOT, "src", tu)):
            continue
        dll = ca.Dll(tu, outdir)
        if not dll.ok:
            continue
        new_img = (dll.tva & ~0xFFFFFF, (dll.tva & ~0xFFFFFF) + 0x1000000)   # not 0x2000000: sound ids 0x12F79E00
        ann = ca.annotated(tu)
        local = {va: (deco, name) for va, deco, name, _ in ann}
        for va, deco, name, _ in ann:
            if bad is not None and va not in bad:
                continue
            n, sym = dll.count(deco, name)
            if n is None:
                continue
            oins, gins = dll.func_ins(cs, sym), game.func_ins(va)
            if not oins or not gins:
                continue
            nfun += 1
            calls = lambda ins: [(k, i.operands[0].imm) for k, i in enumerate(ins)
                                 if i.mnemonic == "call" and i.bytes[0] == 0xE8 and i.operands]
            gcalls, ocalls = calls(gins), calls(oins)
            tmap = {}
            for t in {t for _, t in gcalls}:
                cands = ([local[t]] if t in local else []) + list(names.get(t, []))
                for de, nm in cands:
                    sy = rs.resolve(dll, de, nm)
                    if sy:
                        tmap[dll.syms[sy]] = t
                        break
            gby, oby = collections.defaultdict(list), collections.defaultdict(list)
            for k, t in gcalls:
                gby[t].append(k)
            for k, t in ocalls:
                if t in tmap:
                    oby[tmap[t]].append(k)
            for t, gks in gby.items():
                oks = oby.get(t, [])
                if not oks or len(oks) != len(gks):
                    continue                 # unpaired, or inlined/merged differently: order pairing unreliable
                npush = game.argbytes(t) // 4
                gs = [(gins[k].address, call_consts(gins, k, npush, orig_img)) for k in gks]
                os_ = [(oins[k].address, call_consts(oins, k, npush, new_img)) for k in oks]
                for g_site, o_site, g, o in arg_diffs(gs, os_):
                    rows.append((va, tu, t, rs.pretty(t, names), g_site, o_site, g, o))
    out = os.path.join(ROOT, "build", "reports", "argcheck.tsv")
    fmt = lambda vs: " ".join(hex(v) if isinstance(v, int) else str(v) for v in vs)
    with open(out, "w", encoding="utf-8") as fh:
        fh.write("va\ttu\tcallee\tcallee_name\tgame_site\tours_site\tgame_only\tours_only\n")
        for va, tu, t, nm, gsite, osite, g, o in rows:
            line = "%#x\t%s\t%#x\t%s\t%#x\t%#x\t%s\t%s" % (va, tu, t, nm, gsite, osite, fmt(g), fmt(o))
            fh.write(line + "\n")
            print(line)
    print("%d functions, %d call-site rows in %d functions -> %s"
          % (nfun, len(rows), len({r[0] for r in rows}), os.path.relpath(out, ROOT)))


def undecorate(sym):
    """A plain C++ name for a decorated map symbol (enough to look it up in symbols.csv): `?Draw@CFoo@@QAEXXZ` ->
    `CFoo::Draw`, `??0CFoo@@..` -> `CFoo::CFoo`, `??1CFoo@@..` -> `CFoo::~CFoo`, `_Func@8` / `_Func` -> `Func`."""
    if sym.startswith("??0") or sym.startswith("??1"):
        m = re.match(r"\?\?[01]([^@]+)((?:@[^@]+)*)@@", sym)
        if not m:
            return None
        owner = [m.group(1)] + [p for p in m.group(2).split("@") if p]
        cls = owner[0]
        return "::".join(reversed(owner)) + "::" + ("~" if sym[2] == "1" else "") + cls
    if sym.startswith("?"):
        m = re.match(r"\?([^@?]+)((?:@[^@]+)*)@@", sym)
        if not m:
            return None
        parts = [m.group(1)] + [p for p in m.group(2).split("@") if p]
        return "::".join(reversed(parts))
    if sym.startswith("@"):                      # fastcall @Func@8
        return sym[1:].split("@")[0]
    if sym.startswith("_"):
        return sym[1:].split("@")[0]
    return sym


CODE_CTX = ("push", "store", "reg", "call", "cmp", "other")
CODE_HI = 0x36B7C0                  # code sections (game .text + the XDK sections) end where .rdata starts
PROTO_ADDR = re.compile(r"([A-Za-z_][\w:~]*)[ \t]*\([^;{\n]*\)[ \t]*(?:const[ \t]*)?;[ \t]*//[ \t]*(?:0x)?0*([0-9A-Fa-f]{5,6})\b")


def code_names():
    """(esc406) game code VA -> [(deco, name)] from config/symbols.csv (function kinds), every `// FUNCTION: 0x..`
    annotation in src/ (with the definition's name) and prototypes with an address comment in include/ and src/
    (`void HudDrawBar(CHudSprite *, void *);  // 0x00048430`: not every callback has a symbols.csv row)."""
    import callsiteaudit as ca
    import csv
    import glob
    names = collections.defaultdict(list)
    p = os.path.join(ROOT, "config", "symbols.csv")
    for r in csv.DictReader(open(p, newline="", encoding="utf-8", errors="replace")):
        try:
            v = int(r["address"], 16)
        except (ValueError, KeyError):
            continue
        if v < CODE_HI and r.get("kind") in ("func", "function", "method", "code"):
            names[v].append(("", r["name"]))
    # function ENDS come from the start lists plus our FUNCTION annotations only: symbols.csv has ps2map rows
    # inside functions (0xA1C90 SetupTableData is mid-0xA1AC0) and prototype comments can cite any VA
    code_names.reliable = set()
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        tu = os.path.relpath(f, os.path.join(ROOT, "src")).replace("\\", "/")
        try:
            for va, deco, name, _ in ca.annotated(tu):
                code_names.reliable.add(va)
                if name and (deco, name) not in names[va]:
                    names[va].append((deco, name))
        except Exception:  # noqa: BLE001
            pass
    for f in glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True) + \
            glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        try:
            txt = open(f, encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        for m in PROTO_ADDR.finditer(txt):
            v = int(m.group(2), 16)
            if 0x11000 <= v < CODE_HI and ("", m.group(1)) not in names[v]:
                names[v].append(("", m.group(1)))
    return names


def code_refs(ins, code_of, table_of, call_key=None):
    """(esc406) Code addresses one function's listing uses as DATA (not E8/E9 call targets): a callback pushed as an
    argument, stored into a struct field (`sprite->draw = F`: `mov [reg+k], imm`), loaded into a register, compared,
    or called through memory. `code_of(v)` -> comparable key of an immediate that is a function address (the game
    VA, or `?sym` for our symbol with no known game address), else None; `table_of(b)` -> (key, label) when the
    dword at absolute address b is a function pointer in the game (a `const` table entry: g_2dTextDraw[1] =
    0x1C2110), else None. `call_key(target)` maps a direct call target to a comparable callee key.
    Returns [dict(form 'D' direct / 'T' table load, key, label, ctx, site, slot)], slot = a pairing key: ('push',
    callee, n-th site of that callee, argument position) or ('store', displacement)."""
    out = []
    calls = [k for k, i in enumerate(ins) if i.mnemonic == "call" and i.operands
             and i.operands[0].type == X86.X86_OP_IMM]
    nth = collections.Counter()
    callinfo = {}
    for k in calls:
        t = call_key(ins[k].operands[0].imm) if call_key else ins[k].operands[0].imm
        callinfo[k] = (t, nth[t])
        nth[t] += 1

    def push_slot(j):
        pos = 0
        for k in range(j + 1, min(len(ins), j + ARG_WIN + 1)):
            m = ins[k].mnemonic
            if m == "call":
                if k in callinfo:
                    t, n = callinfo[k]
                    return ("push", t, n, pos)
                return None
            if m == "ret" or m.startswith("j"):
                return None
            if m == "push":
                pos += 1
        return None

    for j, i in enumerate(ins):
        m = i.mnemonic
        if m.startswith("j") or m == "ret" or (m == "call" and i.operands and i.operands[0].type == X86.X86_OP_IMM):
            continue
        ctx = ("push" if m == "push" else "call" if m == "call" else "cmp" if m in ("cmp", "test") else
               "store" if m == "mov" and i.operands and i.operands[0].type == X86.X86_OP_MEM else
               "reg" if m in ("mov", "lea") else "other")
        for n, o in enumerate(i.operands):
            ref = None
            if o.type == X86.X86_OP_IMM:
                if m not in ("push", "mov", "cmp"):
                    continue        # `add edi, 0x363C0` (0x1A4710) is an offset that happens to be a function VA
                key = code_of(o.imm & 0xFFFFFFFF)
                if key is not None:
                    ref = ("D", key, key if isinstance(key, str) else "%#x" % key)
            elif o.type == X86.X86_OP_MEM and not o.mem.base and not o.mem.index and o.size == 4 \
                    and not (ctx == "store" and n == 0):
                t = table_of(o.mem.disp & 0xFFFFFFFF)
                if t is not None:
                    ref = ("T", t[0], t[1])
            if ref is None:
                continue
            slot = None
            if ctx == "push":
                slot = push_slot(j)
            elif ctx == "store":
                mo = i.operands[0]
                if mo.mem.base and i.reg_name(mo.mem.base) not in STACK_REGS:
                    slot = ("store", sdisp(mo.mem.disp))
            out.append(dict(form=ref[0], key=ref[1], label=ref[2], ctx=ctx, site=i.address, slot=slot))
    return out


def slot_operands(ins, call_key=None):
    """(esc406) Every push before a direct call and every non-stack store, by the slot code_refs uses -> [op text]
    in address order (to say what ours has where the game passes or stores a callback: `0`, a register, ...)."""
    out = collections.defaultdict(list)
    nth = collections.Counter()
    pend = []
    for k, i in enumerate(ins):
        m = i.mnemonic
        if m == "push":
            pend.append(i)
        elif m == "call" and i.operands and i.operands[0].type == X86.X86_OP_IMM:
            t = call_key(i.operands[0].imm) if call_key else i.operands[0].imm
            for pos, p in enumerate(reversed(pend[-ARG_WIN:])):
                out[("push", t, nth[t], pos)].append(p.op_str)
            nth[t] += 1
            pend = []
        elif m == "ret" or m.startswith("j") or m == "call":
            pend = []
        elif m == "mov" and i.operands and i.operands[0].type == X86.X86_OP_MEM:
            mo = i.operands[0]
            if mo.mem.base and i.reg_name(mo.mem.base) not in STACK_REGS and mo.size == 4:
                out[("store", sdisp(mo.mem.disp))].append(i.op_str.split(",", 1)[1].strip())
    return out


def code_diffs(grefs, orefs, oslots=None, hidden=None):
    """(esc406) Compare the code references of the game (grefs) and ours (orefs), as multisets:
      same form and key on both sides     -> fine;
      same key, direct on one side and a table load on the other -> TABLE (same function, other form: a matching
                                             lead, or a table that holds another function in the harness);
    the rest pair by slot (same callee site + argument position, or same store displacement), then by context in
    address order:
      DIFF     another function (`/T` when either side is a table load: esc404's g_2dTextDraw[1] = Draw2DTextShadowA
               where the game pushes Draw2DTextB);
      UNNAMED  ours is a function with no known game address (a driver stub), the game's is not;
      MISSING  the game uses a function ours does not (`ours` = what our listing has at the same slot: `0` = a
               callback our harness constant-folded, esc404);
      EXTRA    ours uses a function the game does not.
    Leftovers whose function the other side also uses in the same form are dropped (a count difference), and so
    are those `hidden(ref, 'g'|'o')` says are used inside a callee the other side calls (inline vs call).
    -> [(kind, game ref or None, our ref or None, note)]."""
    g, o = list(grefs), list(orefs)
    rows = []

    def take(pred_pairs):
        for gi in list(g):
            for oi in o:
                if pred_pairs(gi, oi):
                    g.remove(gi)
                    o.remove(oi)
                    yield gi, oi
                    break

    list(take(lambda a, b: a["form"] == b["form"] and a["key"] == b["key"]))
    for a, b in take(lambda a, b: a["key"] == b["key"]):
        rows.append(("TABLE", a, b, ""))
    # a count difference is register reuse (`mov esi, offset F` stored twice) or a helper inlined once more on one
    # side, not another function: drop leftovers whose function (in the same form) the other side also uses
    gk = {(r["form"], r["key"]) for r in grefs}
    ok = {(r["form"], r["key"]) for r in orefs}
    g = [r for r in g if (r["form"], r["key"]) not in ok]
    o = [r for r in o if (r["form"], r["key"]) not in gk]
    if hidden is not None:
        # (inline vs call) the function is used inside a callee the other side calls instead of expanding it
        g = [r for r in g if not hidden(r, "g")]
        o = [r for r in o if not hidden(r, "o")]

    def kind(a, b):
        if isinstance(b["key"], str) and not isinstance(a["key"], str):
            return "UNNAMED"
        return "DIFF/T" if "T" in (a["form"], b["form"]) else "DIFF"
    for a, b in take(lambda a, b: a["slot"] is not None and a["slot"] == b["slot"]):
        rows.append((kind(a, b), a, b, "slot"))
    for a, b in take(lambda a, b: a["ctx"] == b["ctx"] and a["slot"] is None and b["slot"] is None):
        rows.append((kind(a, b), a, b, "order"))
    used = collections.Counter()
    for a in g:
        note = ""
        if oslots is not None and a["slot"] is not None and oslots.get(a["slot"]):
            lst = oslots[a["slot"]]
            op = lst[min(used[a["slot"]], len(lst) - 1)]
            used[a["slot"]] += 1
            if a["form"] == "D" and isinstance(a["key"], int) and op == "%#x" % a["key"]:
                continue    # ours has the same integer there: a constant that equals a function VA (0x22F60 0x20800)
            note = "ours: " + op
        # NULL: ours passes/stores the constant 0 at the same slot (esc404: a harness `const` table of zeros
        # folded g_2dTextDraw[1] to `push 0` where the game pushes Draw2DTextB)
        rows.append(("NULL" if note in ("ours: 0", "ours: 0x0") else "MISSING", a, None, note))
    for b in o:
        rows.append(("EXTRA", None, b, ""))
    return rows


def main_codeargs(a, jobs, orig, orig_img, starts):
    """(esc406) --codeargs: code addresses used as data (callbacks pushed, stored into fields, table entries)."""
    import callsiteaudit as ca
    import retslot as rs
    cs = ca.new_cs()
    game = ca.Game(cs)
    names = code_names()
    byname = collections.defaultdict(set)
    for va_, lst in names.items():
        for _, nm in lst:
            byname[nm].add(va_)
    startset = set(starts) | set(names)
    import bisect
    gsorted = sorted(set(starts) | code_names.reliable)      # function ends (not the prototype-comment VAs)
    exp_all = datacheck.expected_addresses()

    def game_ptr(b):
        try:
            v = int.from_bytes(orig.read_va(b, 4), "little")
        except (ValueError, Exception):  # noqa: BLE001
            return None
        return v if v in startset else None

    inner_cache = {}

    def game_inner(fva, depth=2):
        """Functions the game function fva uses as data or through table loads, and (depth) in its callees."""
        if (fva, depth) in inner_cache:
            return inner_cache[(fva, depth)]
        inner_cache[(fva, depth)] = set()
        ins = game.func_ins(fva)
        k = bisect.bisect_right(gsorted, fva)
        end = gsorted[k] if k < len(gsorted) else 1 << 32
        out = set()
        for i in ins:
            if i.address >= end:
                break
            for o in i.operands:
                if o.type == X86.X86_OP_IMM:
                    v = o.imm & 0xFFFFFFFF
                    if i.mnemonic == "call" and depth > 1 and v in startset:
                        out |= game_inner(v, depth - 1)
                    elif v in startset and not i.mnemonic.startswith("j") and i.mnemonic != "call":
                        out.add(v)
                elif o.type == X86.X86_OP_MEM and not o.mem.base and not o.mem.index:
                    p = game_ptr(o.mem.disp & 0xFFFFFFFF)
                    if p is not None:
                        out.add(p)
        inner_cache[(fva, depth)] = out
        return out

    def game_trivial(fva):
        """`mov eax, ecx; ret`: an empty constructor (identical-folded; only the vector ctor iterator takes it)."""
        ins = game.func_ins(fva)[:2]
        return len(ins) == 2 and ins[0].mnemonic == "mov" and ins[0].op_str == "eax, ecx" and ins[1].mnemonic == "ret"

    def is_ctor(key):
        p = key.lstrip("?").split("::")
        return len(p) >= 2 and p[-1] == p[-2]

    def gname(v):
        return rs.pretty(v, names) if isinstance(v, int) else v

    rows, nfun = [], 0
    for rel, outdir, _, bad in jobs:
        tu = rel.replace("\\", "/")
        if not os.path.exists(os.path.join(ROOT, "src", tu)):
            continue
        dll = ca.Dll(tu, outdir)
        if not dll.ok:
            continue
        mapf = os.path.join(outdir, "case.map")
        try:
            img = datacheck.Image(os.path.join(outdir, "case.dll"), mapf)
            files, _ = datacheck.tu_targets(rel.replace("/", os.sep))
        except (SystemExit, Exception):  # noqa: BLE001
            continue
        local = file_addresses(files[1:])
        local = {k: v for k, v in local.items() if k not in exp_all}
        local.update(file_addresses(files[:1]))
        absmap = AbsMap(img, local=local)
        ann = ca.annotated(tu)
        olocal = {va_: (deco, name) for va_, deco, name, _ in ann}
        textlo, texthi = dll.tva, dll.tva + len(dll.text)
        ostarts = {v for v in dll.rev if textlo <= v < texthi}
        osorted = sorted(ostarts)
        sym2game = {}
        for va_, deco, name, _ in ann:
            sy = rs.resolve(dll, deco, name)
            if sy:
                sym2game[dll.syms[sy]] = va_

        def our_key(v, sym2game=sym2game, ostarts=ostarts):
            if v not in ostarts:
                return None
            if v in sym2game:
                return sym2game[v]
            sy = dll.rev[v]
            nm = undecorate(sy)
            cands = byname.get(nm, set()) & startset if nm else set()
            if len(cands) == 1:
                sym2game[v] = next(iter(cands))
            else:
                sym2game[v] = "?" + (nm or sy)
            return sym2game[v]

        def our_table(b, absmap=absmap):
            r = absmap.ours(b)
            if r is None:
                return None
            v = game_ptr(r[2])
            return (v, "%s+%#x" % (r[0], r[1])) if v is not None else None

        def game_table(b):
            v = game_ptr(b)
            return (v, "[%#x]" % b) if v is not None else None
        for va, deco, name, _ in ann:
            if bad is not None and va not in bad:
                continue
            n, sym = dll.count(deco, name)
            if n is None:
                continue
            oins, gins = dll.func_ins(cs, sym), game.func_ins(va)
            # clip both listings at the next function start (disasm_func stops only at int3: packed game functions
            # and our adjacent stand-ins ran on into their neighbours' callbacks)
            gend = gsorted[bisect.bisect_right(gsorted, va)] if bisect.bisect_right(gsorted, va) < len(gsorted) else 1 << 32
            gins = [i for i in gins if i.address < gend]
            if oins:
                o0 = oins[0].address
                k = bisect.bisect_right(osorted, o0)
                oend = osorted[k] if k < len(osorted) else 1 << 32
                oins = [i for i in oins if i.address < oend]
            if not oins or not gins:
                continue
            nfun += 1
            # map our direct call targets through the game VAs of the callees the game calls (as --args), then names
            # (and every function the game uses as data, direct or through a table entry)
            gtargets = set()
            for i in gins:
                for o in i.operands:
                    if o.type == X86.X86_OP_IMM and (o.imm & 0xFFFFFFFF) in startset:
                        gtargets.add(o.imm & 0xFFFFFFFF)
                    elif o.type == X86.X86_OP_MEM and not o.mem.base and not o.mem.index:
                        p = game_ptr(o.mem.disp & 0xFFFFFFFF)
                        if p is not None:
                            gtargets.add(p)
            for t in gtargets:
                for de, nm in ([olocal[t]] if t in olocal else []) + list(names.get(t, [])):
                    sy = rs.resolve(dll, de, nm)
                    if sy:
                        if not isinstance(sym2game.get(dll.syms[sy]), int):
                            sym2game[dll.syms[sy]] = t
                        break
            gck = lambda t: t
            ock = lambda t, f=our_key: f(t) if f(t) is not None else t
            grefs = code_refs(gins, lambda v: v if v in startset and v != va else None, game_table, gck)
            orefs = code_refs(oins, lambda v, f=our_key, s=dll.syms.get(sym): f(v) if v != s else None,
                              our_table, ock)
            if not grefs and not orefs:
                continue
            # the eh vector constructor iterator's element ctor: the game pushes ONE identical-folded trivial body
            # (0x1A9C40 `mov eax,ecx; ret` for every CVec2/CVec4 array), ours each class's own (unnamed) ctor
            trivial = {r["key"] for r in grefs + orefs if isinstance(r["key"], int) and game_trivial(r["key"])}
            if trivial:     # (ours may have no iterator at all: a POD array, 0x134D0's SBtArrow note)
                grefs = [r for r in grefs if r["key"] not in trivial]
                orefs = [r for r in orefs if r["key"] not in trivial]
                orefs = [r for r in orefs if not (isinstance(r["key"], str) and is_ctor(r["key"]))]
            gcallees = {i.operands[0].imm for i in gins if i.mnemonic == "call" and i.bytes[0] == 0xE8}
            ocallees = {our_key(i.operands[0].imm) for i in oins if i.mnemonic == "call" and i.bytes[0] == 0xE8}
            ocallees = {c for c in ocallees if isinstance(c, int)}

            def hidden(r, side, gcallees=gcallees, ocallees=ocallees):
                if not isinstance(r["key"], int):
                    return False
                return any(r["key"] in game_inner(c) for c in (ocallees if side == "g" else gcallees))
            def defined(t):
                return any(rs.resolve(dll, de, nm) for de, nm in ([olocal[t]] if t in olocal else []) + names.get(t, []))
            for kind, gr, orf, note in code_diffs(grefs, orefs, slot_operands(oins, ock), hidden):
                if kind == "MISSING" and isinstance(gr["key"], int) and not defined(gr["key"]):
                    # the harness never defines the function (/FORCE:UNRESOLVED: our store/push holds 0), so its
                    # reference cannot be seen; check the source by hand
                    kind = "UNDEF"
                rows.append((va, tu, kind, gr, orf, note))
    out = os.path.join(ROOT, "build", "reports", "codeargs.tsv")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    desc = lambda r: "" if r is None else "%s %s%s %s@%#x" % (
        r["label"], "" if r["form"] == "D" else "(table " + gname(r["key"]) + ") ",
        gname(r["key"]) if r["form"] == "D" else "", r["ctx"], r["site"])
    kinds = collections.Counter()
    with open(out, "w", encoding="utf-8") as fh:
        fh.write("va\ttu\tkind\tgame\tours\tnote\n")
        for va, tu, kind, gr, orf, note in rows:
            kinds[kind] += 1
            line = "%#x\t%s\t%s\t%s\t%s\t%s" % (va, tu, kind, desc(gr), desc(orf), note)
            fh.write(line + "\n")
            if a.verbose or kind not in ("EXTRA",):
                print(line)
    print("%d functions, %d rows in %d functions %s -> %s"
          % (nfun, len(rows), len({r[0] for r in rows}), dict(kinds), os.path.relpath(out, ROOT)))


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
    ap.add_argument("--no-abs", action="store_true", help="skip the ABSFIELD/ABSSYM check of absolute data operands")
    ap.add_argument("--abs", action="store_true", help="only the ABSFIELD/ABSSYM findings (same as --kinds ABSFIELD ABSSYM)")
    ap.add_argument("--absset", action="store_true",
                    help="(esc391) per function and game object, the [abs] offsets only one side touches, regardless "
                         "of alignment -> build/reports/absset.tsv")
    ap.add_argument("--loose", action="store_true",
                    help="with --absset: also objects where only one side has extra offsets")
    ap.add_argument("--args", action="store_true",
                    help="(esc393) constant call arguments (push imm + register immediates, tail-merged arms pooled) "
                         "per call site paired by callee and order, game vs ours -> build/reports/argcheck.tsv")
    ap.add_argument("--codeargs", action="store_true",
                    help="(esc406) code addresses used as data: callbacks pushed or stored into fields, function "
                         "pointers loaded from const tables, game vs ours (DIFF, DIFF/T, TABLE, UNNAMED, MISSING, "
                         "EXTRA) -> build/reports/codeargs.tsv")
    ap.add_argument("--matches", action="store_true",
                    help="check the MATCH functions instead of the NONMATCHING ones (tool sanity: expect no rows)")
    ap.add_argument("--kinds", nargs="*", default=[], help="only these finding kinds (FIELD FIELDR IMM FLOAT ABSFIELD ABSSYM)")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "fieldcheck.tsv"))
    ap.add_argument("--top", type=int, default=40, help="functions listed on stdout")
    ap.add_argument("-v", "--verbose", action="store_true", help="print every finding row")
    ap.add_argument("--dir", help="harness build dir to use instead of the last build (with --va and --src)")
    ap.add_argument("--src", help="with --dir: the src file (rel to src/ or path) whose targets to look up")
    a = ap.parse_args()
    if a.abs:
        a.kinds = list(a.kinds) + ["ABSFIELD", "ABSSYM"]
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
            if a.matches:
                bad = {int(k, 16) for k, v in entry["results"].items() if v == "MATCH"}
            else:
                bad = {int(k, 16) for k, v in entry["results"].items() if v != "MATCH" and v != "symbol not found"}
            if want:
                bad &= want
            if not bad:
                continue
            outdir = os.path.join(ROOT, "build", "harness",
                                  "src__" + os.path.splitext(rel)[0].replace("\\", "__").replace("/", "__"))
            jobs.append((rel, outdir, None, bad))
    if a.absset:
        return main_absset(a, jobs, orig, orig_img, starts)
    if a.args:
        return main_args(a, jobs, orig_img)
    if a.codeargs:
        return main_codeargs(a, jobs, orig, orig_img, starts)
    funcs, nfun = [], 0
    shifts = collections.Counter()      # our symbol -> ABS findings classed `shift` (esc389)
    for rel, outdir, _, bad in jobs:
        dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
        if not os.path.exists(dll) or not os.path.exists(mapf):
            continue
        img = datacheck.Image(dll, mapf)
        try:
            files, targets = datacheck.tu_targets(rel.replace("/", os.sep) if not os.path.isabs(rel) else rel)
        except (SystemExit, Exception):  # noqa: BLE001
            continue
        # the TU's own src file overrides the tree-wide map; its drivers only fill names the map lacks (a driver's
        # `CRaceState g_raceState; // 0x0073A1D0-ish` must not move the real 0x73A184: 0x118410)
        local = file_addresses(files[1:])
        local = {k: v for k, v in local.items() if k not in datacheck.expected_addresses()}
        local.update(file_addresses(files[:1]))
        absmap = None if a.no_abs else AbsMap(img, local=local)
        if absmap:
            absmap.orig = orig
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
            fs, other = analyse(o, n, orig, img, orig_img, new_img, a.maxdelta, not a.no_ea, absmap)
            if a.kinds:
                fs = [f for f in fs if f[1] in a.kinds]
            # `shift` stays visible: a wrong array index moves every field of the element by the same delta
            # (esc389: g_promptButtons[0] for [7] in 0x72600/0x72810, both rows shifted by 0x38)
            hidden = ("swap", "rebase", "ea-same", "static")
            for f in fs:
                if f[1] in ABS_KINDS and f[5] == "shift":
                    shifts[re.match(r"(\S+?)\+", f[2]).group(1)] += 1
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
    if shifts:
        print("ABS `shift` rows (a wrong index or a mis-annotated object) per symbol: "
              + ", ".join(f"{k} {v}" for k, v in shifts.most_common(12)))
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
