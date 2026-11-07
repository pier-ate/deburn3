"""convprobe: report the calling convention LTCG gave a function (or the original game used).

A function's convention is read off its machine code:
  * reg-in   registers read before they are written on some path from the entry (argument registers);
             pushes of EBX/ESI/EDI/EBP that are popped again are saves, not reads; a call defines what the
             callee clobbers (its unsaved writes, transitively: __aulldvrm writes EBX); `esi(fwd 0x..)` =
             never read here, only left untouched for a direct callee that reads it;
  * stack    stack slots above the return address that the body reads ([esp+4] = first stack argument);
  * ret N    callee-pop bytes (`ret 8` = the callee pops 8 bytes);
  * xmm-in   XMM registers read before written (float arguments).
Call sites show which value lands in which register: for each `call` the slice of instructions since the
previous call/label that set an argument register or push a stack argument (last push = [esp+4]).

usage:
  python tools/convprobe.py xbe 0x4E300 [0x146E0 ...] [--callers N] [--dis x]
  python tools/convprobe.py falsestarts      (listed function starts that lie inside another function)
  python tools/convprobe.py build a.cpp [b.cpp ...] [--sym SUBSTR ...] [--callers N]
          [--flags "/O2 ..."] [--out DIR] [--target 0xVA=SUBSTR ...] [--dis SUBSTR]
  python tools/convprobe.py match src/x/y.cpp harness/x/y.drv.cpp [stand-ins.cpp ...]
          [--target 0xVA=SUBSTR ...] [--sym SUBSTR ...] [--callers N] [--show]

`xbe` reports the original's convention for each VA (`--callers N`: N call sites with their argument
set-up; `--dis x`: the disassembly).
`build` compiles the files with /GL like tools/harness.py (each file its own object, /I include and harness,
the same CRT stubs), links a DLL with /LTCG into build/agent_conv/probe/<first file> (or --out) and
reports every symbol matching --sym. `--target 0xVA=SUBSTR` puts the original's convention next to the
build's. `--dis SUBSTR` also prints the disassembly of that symbol.
`match` is tools/harness.py's comparison (same targets, same masking) built into build/agent_conv/match/,
printing each differing target's convention (orig vs build) and, for every `--target 0xVA=SUBSTR`, a
SAME/DIFF line comparing a *stand-in's* convention with the original it stands in for. Check the stand-ins
first: a target can't match while a callee's convention differs.

Known limits: the analysis is per function and conservative. `maybe[ecx]` marks a prologue `push ecx`
(a 4-byte stack reservation or a spill of ECX). Stack offsets read after calls through unknown function
pointers can be off (the probe assumes the callee popped what was pushed for it); `[check]` therefore
compares only the argument area (`ret N` bytes for callee-pop functions). A function with no `ret`
(never returns) is shown as `no ret (noreturn?)`; declare it `__declspec(noreturn)`.
"""
import argparse
import os
import re
import struct
import sys

import capstone
from capstone import x86

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import harness  # noqa: E402
from xbe import Xbe  # noqa: E402

FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True

GPR = ["eax", "ecx", "edx", "ebx", "esi", "edi", "ebp"]
SAVED = {"ebx", "esi", "edi", "ebp"}
PARENT = {}
for r in GPR + ["esp"]:
    PARENT[r] = r
for full, subs in {"eax": "ax al ah", "ecx": "cx cl ch", "edx": "dx dl dh", "ebx": "bx bl bh",
                   "esi": "si", "edi": "di", "ebp": "bp", "esp": "sp"}.items():
    for s in subs.split():
        PARENT[s] = full
for i in range(8):
    PARENT[f"xmm{i}"] = f"xmm{i}"
TRACKED = GPR + [f"xmm{i}" for i in range(8)]
XMM_SET = {f"xmm{i}" for i in range(8)}
CLOBBER_ON_CALL = {"eax", "ecx", "edx"} | XMM_SET


class Image:
    """Code image: read(va, n), function starts (sorted), a name per start.

    robust=True (the XBE, whose start list comes from analysis and can hold false starts): a function's
    extent is not cut at a "next start" its own code runs into. If the linear disassembly crosses the next
    start, or a branch targets a non-start address at/after it, that start is inside this function: it
    is recorded in `false_starts[va]` and the next one is tried. `window[va]` keeps the start-list window
    (what tools/harness.py compares) so callers can warn when the two differ."""

    def __init__(self, read, starts, names, lo, hi, robust=False):
        self.read, self.starts, self.names, self.lo, self.hi = read, starts, names, lo, hi
        self.robust = robust
        self.start_set = set(starts)
        self.false_starts, self.window = {}, {}
        self._cache = {}

    def next_start(self, va):
        import bisect
        i = bisect.bisect_right(self.starts, va)
        return self.starts[i] if i < len(self.starts) else None

    def func(self, va):
        if va not in self._cache:
            try:
                code = self.read(va, 0x4000)
            except ValueError:
                self._cache[va] = []
                return []
            end = self.next_start(va)
            ins = harness.func_insns(code, va, end)
            self.window[va] = end
            skipped = []
            while self.robust and ins and end is not None and len(skipped) < 8:
                last = ins[-1].address + ins[-1].size
                inside = last > end
                if not inside:
                    for i in ins:
                        if i.mnemonic.startswith("j") and i.operands and i.operands[0].type == x86.X86_OP_IMM:
                            t = i.operands[0].imm
                            if t >= end and t not in self.start_set and t < end + 0x4000:
                                inside = True
                                break
                if not inside:
                    break
                skipped.append(end)
                end = self.next_start(end)
                ins = harness.func_insns(code, va, end)
            if skipped:
                self.false_starts[va] = skipped
            self._cache[va] = ins
        return self._cache[va]

    def ret_bytes(self, va):
        """Callee-pop bytes of a function (0 for caller-pop), or None if unknown."""
        rets = [i for i in self.func(va) if i.mnemonic == "ret"]
        if not rets:
            return None
        r = rets[0]
        return r.operands[0].imm if r.operands else 0


def xbe_image():
    xb = Xbe(harness.repo_paths.orig("default.xbe"))
    starts = harness.original_function_starts()
    return Image(xb.read_va, starts, {}, 0x11000, 0x2CC200, robust=True)


def dll_image(dll, mapf):
    base, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    names = {}
    for s, v in syms.items():
        names.setdefault(v, s)

    def read(va, n):
        o = va - tva
        if not 0 <= o < len(text):
            raise ValueError(hex(va))
        return text[o:o + n]
    return Image(read, sorted(set(v for v in syms.values() if tva <= v < tva + len(text))), names, tva, tva + len(text)), syms


def regs_rw(ins):
    try:
        r, w = ins.regs_access()
    except capstone.CsError:
        return set(), set()
    rd = {PARENT.get(ins.reg_name(x)) for x in r} - {None}
    wr = {PARENT.get(ins.reg_name(x)) for x in w} - {None}
    ops = ins.operands
    # zeroing idioms read nothing
    if ins.mnemonic in ("xor", "sub", "sbb", "pxor", "xorps") and len(ops) == 2 and \
            ops[0].type == x86.X86_OP_REG and ops[1].type == x86.X86_OP_REG and ops[0].reg == ops[1].reg:
        rd.discard(PARENT.get(ins.reg_name(ops[0].reg)))
    # `or r32,-1` / `and r32,0` set the register to a constant (esc77: 0x155330 starts `or ecx,-1`; it was
    # reported as reading ECX)
    if ins.mnemonic in ("or", "and") and len(ops) == 2 and ops[0].type == x86.X86_OP_REG and ops[0].size == 4 \
            and ops[1].type == x86.X86_OP_IMM and (ops[1].imm & 0xFFFFFFFF) == (0xFFFFFFFF if ins.mnemonic == "or" else 0):
        rd.discard(PARENT.get(ins.reg_name(ops[0].reg)))
    # partial writes (mov al, x) keep the rest of the register: treat as read+write only for 8/16-bit
    return rd, wr


_ANALYSING = set()
_CONV = {}


def analyse(img, va):
    """Convention of the function at va: dict(reg_in, xmm_in, stack, ret, n_ins). Registers that are only
    forwarded to a direct callee count as read (the callee's own reg-in, followed recursively)."""
    key = (id(img), va)
    if key in _CONV:
        return _CONV[key]
    if va in _ANALYSING:
        return None
    _ANALYSING.add(va)
    try:
        _CONV[key] = r = _analyse(img, va)
    finally:
        _ANALYSING.discard(va)
    return r


_CLOB = {}


def is_pad(i):
    """Alignment padding that reads and writes nothing: `lea r,[r]` (any size encoding) and `mov r,r`."""
    ops = i.operands
    if i.mnemonic == "lea" and len(ops) == 2 and ops[1].type == x86.X86_OP_MEM and ops[1].mem.base == ops[0].reg \
            and not ops[1].mem.index and ops[1].mem.disp == 0:
        return True
    return (i.mnemonic == "mov" and len(ops) == 2 and ops[0].type == x86.X86_OP_REG and ops[1].type == x86.X86_OP_REG
            and ops[0].reg == ops[1].reg)


def clobbers(img, va):
    """Registers a function may leave changed: GPRs it (or a direct callee, transitively) writes without a
    push/pop save, plus EAX/ECX/EDX/XMM for indirect or out-of-image calls. A LTCG caller relies on the
    rest surviving (RULES R6), e.g. __aulldvrm (CRT) returns its remainder in EBX:ECX."""
    key = (id(img), va)
    if key in _CLOB:
        return _CLOB[key]
    # esc603: the harness links naked CRT stubs (`mov eax,7; ret 16`) for the 64-bit divide helpers, so their
    # real EBX:ECX remainder write is invisible in a harness DLL; by name, they clobber what the real ones do
    # (CgsIDToString 0x1AECC0 read EBX after `call __aulldvrm` and was reported as taking EBX/EDX)
    # (the same holds for every 64-bit helper's EDX:EAX result: CgsIDFromString 0x1AEAA0 read EDX after the
    # `mov eax,7` __allmul stub and was reported as taking EDX)
    crt = img.names.get(va, "").lstrip("_")
    if crt in ("aulldvrm", "alldvrm"):
        _CLOB[key] = {"eax", "ecx", "edx", "ebx"}
        return _CLOB[key]
    if crt in ("allmul", "alldiv", "aulldiv", "allrem", "aullrem", "allshl", "allshr", "aullshr"):
        _CLOB[key] = {"eax", "ecx", "edx"}
        return _CLOB[key]
    _CLOB[key] = set(CLOBBER_ON_CALL)   # recursion guard: assume the usual scratch set
    ins = img.func(va)
    pushed = {i.op_str for i in ins if i.mnemonic == "push"}
    popped = {i.op_str for i in ins if i.mnemonic == "pop"}
    out = set()
    for i in ins:
        _, wr = regs_rw(i)
        if not is_pad(i):
            # esc607: `lea ebx,[ebx]` loop padding is no write (AllocTrailMemory 0x380D0 has one; it made
            # CB3EffectsManager::Construct 0x17E8A0's EBX `this`, read after that call, look clobbered: regs[-])
            out |= wr
        if i.mnemonic == "call":
            t = i.operands[0].imm if i.operands and i.operands[0].type == x86.X86_OP_IMM else None
            out |= clobbers(img, t) if t is not None and img.lo <= t < img.hi and t != va else set(CLOBBER_ON_CALL)
        elif i.mnemonic == "jmp" and i.operands and i.operands[0].type == x86.X86_OP_IMM:
            t = i.operands[0].imm
            if img.lo <= t < img.hi and not (va <= t < ins[-1].address + ins[-1].size):
                out |= clobbers(img, t)   # tail call
            elif not (img.lo <= t < img.hi):
                out |= CLOBBER_ON_CALL    # tail call out of the image
        elif i.mnemonic == "jmp" and i.operands and not (i.operands[0].type == x86.X86_OP_MEM and i.operands[0].mem.index
                                                         and i.operands[0].mem.scale == 4):
            # esc365: an indirect tail call (`mov eax,[g_fp]; jmp eax`, the pinned Touch stand-ins) clobbers like
            # an indirect call; a jump table (`jmp [reg*4+tbl]`) does not
            out |= CLOBBER_ON_CALL
    saved = (pushed & popped & SAVED)
    out = {r for r in out if r in TRACKED and r != "esp" and r not in saved}
    _CLOB[key] = out
    return out


def _caller_pops(ins, k, pushed):
    """For an unknown (indirect / out-of-image) callee at ins[k]: True if the caller cleans the `pushed`
    argument bytes itself, i.e. `add esp, pushed` follows directly or later in the same straight-line run
    (before the next call/ret/jmp). esc365: a harness stand-in's `push 0; call [g_fp]; mov ..,[esp+8]; ..;
    add esp,4` (Draw2DRects 0x1C7430's stand-in) read +8/+C/+10 for +4/+8/+C."""
    if not pushed:
        return True
    for x in ins[k + 1:k + 24]:
        if x.mnemonic == "add" and x.op_str.startswith("esp,") and x.operands[1].type == x86.X86_OP_IMM:
            return x is ins[k + 1] or x.operands[1].imm == pushed
        if x.mnemonic in ("call", "ret", "jmp", "push", "pop") or x.op_str.startswith("esp,"):
            return False
    return False


def _push_reserve(ins, k, window=4, depth=2):
    """True if `push r32` at ins[k] only reserves a stack slot: a following instruction (before any other esp
    change or [esp] read) overwrites the whole dword at [esp]. esc365: 0x1CBA60 `push ecx; mov ecx,[esi+0x16C];
    movss [esp],xmm0; push ecx; call 0x1F9460` (a float argument) read as an ECX param.
    esc609: a conditional jump right after the reserve is followed on both arms (each must overwrite the slot
    within 8 instructions): CSoundMgr::ApplyOptions 0x135350 `push ecx; je L; movsx..; ..; movss [esp],xmm0`
    on both arms (the float argument of 0x135740) was reported regs[eax ecx ebx]."""
    for j in range(k + 1, min(k + 1 + window, len(ins))):
        x = ins[j]
        if x.mnemonic.startswith("j") and x.mnemonic != "jmp" and depth and x.operands \
                and x.operands[0].type == x86.X86_OP_IMM:
            tgt = next((n for n, y in enumerate(ins) if y.address == x.operands[0].imm), None)
            return tgt is not None and _push_reserve(ins, j, 8, depth - 1) and _push_reserve(ins, tgt - 1, 8, depth - 1)
        if x.mnemonic in ("push", "pop", "call", "ret") or x.mnemonic.startswith("j") or x.op_str.startswith("esp,"):
            return False
        for idx, op in enumerate(x.operands):
            if op.type != x86.X86_OP_MEM or x.reg_name(op.mem.base) != "esp":
                continue
            if idx == 0 and op.mem.disp == 0 and not op.mem.index and op.size == 4 and (op.access & 2) \
                    and not (op.access & 1):
                return True
            if op.mem.disp < 4:
                return False    # the pushed value is read
    return False


def _analyse(img, va):
    ins = img.func(va)
    if not ins:
        return None
    by_addr = {i.address: k for k, i in enumerate(ins)}
    pops = {ins_.op_str for ins_ in ins if ins_.mnemonic == "pop"}
    # successors
    succ = []
    for k, i in enumerate(ins):
        s = []
        m = i.mnemonic
        is_imm = bool(i.operands) and i.operands[0].type == x86.X86_OP_IMM
        if m == "jmp" and not is_imm and i.operands[0].type == x86.X86_OP_MEM and i.operands[0].mem.index                 and i.operands[0].mem.scale == 4 and not i.operands[0].mem.base:
            tbl = i.operands[0].mem.disp & 0xFFFFFFFF  # jump table: follow entries inside the function
            try:
                raw = img.read(tbl, 4 * 256)
            except ValueError:
                raw = b""
            for n in range(len(raw) // 4):
                t = struct.unpack_from("<I", raw, 4 * n)[0]
                if t not in by_addr:
                    break
                s.append(by_addr[t])
        elif m == "ret" or (m == "jmp" and not is_imm):
            pass
        elif m.startswith("j") and is_imm:
            t = i.operands[0].imm
            if t in by_addr:
                s.append(by_addr[t])
            if m != "jmp" and k + 1 < len(ins):
                s.append(k + 1)
        elif k + 1 < len(ins):
            s.append(k + 1)
        succ.append(s)
    # forward must-defined analysis + esp tracking (entry: esp delta 0, [esp] = return address)
    ALL = frozenset(TRACKED)
    defined = [None] * len(ins)
    delta = [None] * len(ins)
    ebpd = [None] * len(ins)
    defined[0], delta[0], ebpd[0] = frozenset(), 0, None
    reg_in, stack, maybe = set(), set(), set()
    why = {}   # register -> (address of the first read, callee it is only forwarded to or None)
    pushes_since_call = [0] * len(ins)
    work = [0]
    while work:
        k = work.pop()
        i = ins[k]
        d, dl, eb, psc = set(defined[k]), delta[k], ebpd[k], pushes_since_call[k]
        rd, wr = regs_rw(i)
        m = i.mnemonic
        # esc365: the prologue also covers an aligned frame (`push ebp; mov ebp,esp; and esp,-16; push ecx`):
        # the `push ecx` after `and esp` (0x174740, 0x2A5D0, 0x72A30) reserves a slot, it is not an ECX param
        prologue = all(x.mnemonic == "push" or x.op_str == "ebp, esp" and x.mnemonic == "mov"
                       or x.mnemonic in ("and", "sub") and x.op_str.startswith("esp, ")
                       and x.operands[1].type == x86.X86_OP_IMM for x in ins[:k])
        save = False   # a register save / slot reserve: not an argument push (esc365: pushes_since_call)
        if m == "push" and i.operands[0].type == x86.X86_OP_REG and i.op_str not in d:
            if i.op_str in SAVED and (i.op_str in pops or prologue):
                rd = set()  # save of a callee-saved register
                save = True
            elif prologue and (i.op_str in ("eax", "ecx", "edx") and all(x.mnemonic == "push" for x in ins[:k])
                               or i.op_str == "ecx" and k and (ins[k - 1].mnemonic == "and" or ins[k - 1].op_str
                                                               in ("ebp, esp", "ecx"))):
                # after a frame set-up only `push ecx` directly after `and esp` (MSVC's 4-byte reserve):
                # `sub esp,0xc; push eax` (0x5A390, 0x108EF0) or `..; push eax; push ecx` (0x59D20) are argument
                # pushes of register params
                maybe.add(i.op_str)  # `push ecx` = reserve 4 bytes, or a spill of an argument register
                rd = set()
                save = True
            elif _push_reserve(ins, k):
                rd = set()  # `push ecx; movss [esp],xmm0`: an argument slot reserved, the value is overwritten
        if m == "lea" and len(i.operands) == 2 and i.operands[1].type == x86.X86_OP_MEM \
                and i.operands[1].mem.base == i.operands[0].reg and not i.operands[1].mem.index \
                and i.operands[1].mem.disp == 0:
            rd, wr = set(), set()  # lea ecx,[ecx]: alignment padding (esc603: it must not DEFINE ecx either:
            # FeWrapLine 0x1C1060's stand-in starts its loop with `lea ecx,[ecx]` before reading its ECX
            # param, and the probe reported regs[edx edi] for a callee that does take ECX)
        if m == "mov" and len(i.operands) == 2 and i.operands[0].type == x86.X86_OP_REG                 and i.operands[1].type == x86.X86_OP_REG and i.operands[0].reg == i.operands[1].reg:
            rd, wr = set(), set()  # mov edi,edi: alignment padding
        fwd, callee = set(), None
        if m in ("call", "jmp") and i.operands and i.operands[0].type == x86.X86_OP_IMM:
            t = i.operands[0].imm
            if img.lo <= t < img.hi and t != va and (m == "call" or t not in by_addr):
                sub = analyse(img, t)
                if sub:
                    fwd = (set(sub["reg_in"]) | set(sub["xmm_in"])) - rd
                    rd |= fwd
                    callee = t
        for r in rd:
            if r in TRACKED and r not in d:
                reg_in.add(r)
                if r not in why or (why[r][1] is not None and r not in fwd):
                    why[r] = (i.address, callee if r in fwd else None)
        # stack argument reads
        for op in i.operands:
            if op.type == x86.X86_OP_MEM:
                b = i.reg_name(op.mem.base) if op.mem.base else None
                off = None
                if b == "esp" and dl is not None:
                    off = op.mem.disp + dl
                elif b == "ebp" and eb is not None:
                    off = op.mem.disp + eb
                if off is not None and off >= 4 and not op.mem.index:
                    stack.add(off)
        d |= wr
        if m == "call":
            t = i.operands[0].imm if i.operands and i.operands[0].type == x86.X86_OP_IMM else None
            if t is not None and img.lo <= t < img.hi and t != va:
                # LTCG callers know a direct callee's XMM clobbers exactly (esc3): an XMM value the
                # callee leaves alone can be a parameter forwarded across it (0xEDAF0 xmm6 -> 0x1C2790).
                # esc365: the GPR clobbers too (RULES R6): 0x150480 reads its EDX param after
                # `call 0x1CD180` (which writes only ECX/XMM0-2), 0x486E0/0x163C90 their EAX result slot
                # after a call that leaves EAX alone.
                d |= clobbers(img, t)
            else:
                d |= CLOBBER_ON_CALL
        # esp bookkeeping
        ndl, neb = dl, eb
        if dl is not None:
            if m == "push":
                ndl = dl - 4
                psc += 0 if save else 1
            elif m == "pop":
                ndl = dl + 4
            elif m in ("sub", "add") and i.operands[0].type == x86.X86_OP_REG and i.op_str.startswith("esp,"):
                if i.operands[1].type == x86.X86_OP_IMM:
                    ndl = dl - i.operands[1].imm if m == "sub" else dl + i.operands[1].imm
                else:
                    ndl = None
            elif m == "and" and i.op_str.startswith("esp,"):
                ndl = None
            elif m == "mov" and i.op_str == "ebp, esp":
                neb = dl
            elif m == "mov" and i.op_str == "esp, ebp":
                ndl = eb
            elif m == "call":
                t = i.operands[0].imm if i.operands[0].type == x86.X86_OP_IMM else None
                rb = img.ret_bytes(t) if t is not None and img.lo <= t < img.hi else None
                if rb is None:  # unknown callee: assume it pops what was pushed for it unless an add esp follows
                    rb = 0 if _caller_pops(ins, k, 4 * psc) else 4 * psc
                ndl = dl + rb
                psc = 0
            elif "esp" in wr and m not in ("push", "pop", "call", "ret"):
                if m == "lea" and i.op_str.startswith("esp, [ebp") and eb is not None:
                    ndl = eb + i.operands[1].mem.disp
                elif m == "lea" and i.op_str.startswith("esp, [esp") and not i.operands[1].mem.index:
                    ndl = dl + i.operands[1].mem.disp   # `lea esp,[esp]`: loop-alignment padding (0x149A39)
                else:
                    ndl = None
        elif m == "mov" and i.op_str == "esp, ebp":
            ndl = eb
        elif m == "lea" and i.op_str.startswith("esp, [ebp") and eb is not None:
            ndl = eb + i.operands[1].mem.disp
        if m == "pop" and i.op_str == "ebp":
            neb = None
        elif "ebp" in wr and not (m == "mov" and i.op_str == "ebp, esp"):
            # esc603: an aligned frame that then uses EBP as a general register (C_vt_003ABEDC::Slot0 0x72810
            # `push ebp; mov ebp,esp; and esp,-8; push ebx; push ebp; ..; mov ebp,ecx`): later [ebp+k] are
            # not stack arguments (it reported stack[+4,+8] for a no-argument method)
            neb = None
        for s in succ[k]:
            nd = frozenset(d)
            if defined[s] is None:
                defined[s], delta[s], ebpd[s], pushes_since_call[s] = nd, ndl, neb, psc
                work.append(s)
            else:
                meet = defined[s] & nd
                ch = meet != defined[s]
                if delta[s] is None and ndl is not None:
                    delta[s] = ndl
                    ch = True
                if ebpd[s] is None and neb is not None:
                    ebpd[s] = neb
                    ch = True
                if ch:
                    defined[s] = meet
                    work.append(s)
    ret = None
    for i in ins:
        if i.mnemonic == "ret":
            ret = i.operands[0].imm if i.operands else 0
            break
    tail = ins[-1].mnemonic == "jmp" and ins[-1].operands and ins[-1].operands[0].type == x86.X86_OP_IMM
    gpr = [r for r in GPR if r in reg_in]
    xmm = [r for r in TRACKED[7:] if r in reg_in]
    maybe = sorted(maybe - reg_in)
    return dict(reg_in=gpr, xmm_in=xmm, maybe=maybe, why=why, stack=sorted(o for o in stack if o >= 4), ret=ret, tail=tail,
                n_ins=len(ins), size=ins[-1].address + ins[-1].size - va)


def arg_slots(c):
    """Stack-argument slots: all of the callee-pop area, else the offsets the body reads (<= +0x40)."""
    if c["ret"]:
        return list(range(4, c["ret"] + 4, 4))
    return [o for o in c["stack"] if o <= 0x40 and o % 4 == 0]


def same_conv(a, b):
    return a["reg_in"] == b["reg_in"] and a["xmm_in"] == b["xmm_in"] and a["ret"] == b["ret"]         and arg_slots(a) == arg_slots(b)


def fmt_conv(c):
    if c is None:
        return "(no code)"
    st = c["stack"]
    nslots = (c["ret"] or 0) // 4
    hi = max([nslots * 4] + [o for o in st if o < 4 + 4 * 16])
    slots = ",".join(f"+{o:x}" for o in range(4, hi + 1, 4) if o in st or o <= nslots * 4)
    ret = "tail-jmp" if c["ret"] is None and c["tail"] else "no ret (noreturn?)" if c["ret"] is None else (f"ret {c['ret']:#x} (callee-pop)" if c["ret"] else "ret (caller-pop)")
    why = c.get("why", {})
    tag = lambda r: r + (f"(fwd {why[r][1]:#x})" if why.get(r, (0, None))[1] else "")
    return (f"regs[{' '.join(map(tag, c['reg_in'])) or '-'}]" + (f" maybe[{' '.join(c['maybe'])}]" if c["maybe"] else "")
            + (f" xmm[{' '.join(map(tag, c['xmm_in']))}]" if c["xmm_in"] else "")
            + f" stack[{slots or '-'}] {ret}  ({c['size']:#x} bytes)")


def call_sites(img, target, limit):
    """Call/jmp sites of target: (site va, containing function, arg slice)."""
    out = []
    for f in img.starts:
        fi = img.func(f)
        for k, i in enumerate(fi):
            if i.mnemonic in ("call", "jmp") and i.operands and i.operands[0].type == x86.X86_OP_IMM \
                    and i.operands[0].imm == target and f != target:
                j = k - 1
                sl = []
                while j >= 0 and len(sl) < 10:
                    p = fi[j]
                    if p.mnemonic == "call" or p.mnemonic.startswith("j") or p.mnemonic == "ret":
                        break
                    sl.append(p)
                    j -= 1
                out.append((i.address, f, i.mnemonic, list(reversed(sl))))
                if len(out) >= limit:
                    return out
    return out


def show_sites(img, target, limit, name=lambda v: f"{v:#x}"):
    for site, f, kind, sl in call_sites(img, target, limit):
        print(f"      {kind} at {site:#x} in {name(f)}:")
        for p in sl:
            print(f"          {p.mnemonic} {p.op_str}")


def disasm(img, va):
    for i in img.func(va):
        print(f"      {i.address:#010x}  {i.mnemonic} {i.op_str}")


def xbe_callers(img, target, limit):
    """XBE: callers via a raw E8/E9 scan (much faster than disassembling every function)."""
    xb = Xbe(harness.repo_paths.orig("default.xbe"))
    s = xb.section(".text")
    text = xb.d[s["raw"]:s["raw"] + s["rsize"]]
    import bisect
    n = 0
    for mt in re.finditer(b"[\xE8\xE9]", text):
        i = mt.start()
        if i + 5 > len(text):
            break
        if s["va"] + i + 5 + struct.unpack_from("<i", text, i + 1)[0] != target:
            continue
        site = s["va"] + i
        fi = img.starts[bisect.bisect_right(img.starts, site) - 1]
        ins = [x for x in img.func(fi) if x.address <= site]
        if not ins or ins[-1].address != site:
            continue
        sl = []
        for p in reversed(ins[:-1]):
            if p.mnemonic == "call" or p.mnemonic.startswith("j") or p.mnemonic == "ret" or len(sl) >= 10:
                break
            sl.append(p)
        print(f"      {'call' if text[i] == 0xE8 else 'jmp'} at {site:#x} in {fi:#x}:")
        for p in reversed(sl):
            print(f"          {p.mnemonic} {p.op_str}")
        n += 1
        if n >= limit:
            break


def match(a):
    """harness.py's comparison, building into build/agent_conv/match/<first file>, plus each target's
    convention (original vs build) so convention differences show up first."""
    targets = harness.find_targets(a.items)
    name = os.path.splitext(os.path.basename(a.items[0]))[0]
    out = a.out or os.path.join(ROOT, "build", "agent_conv", "match", name)
    dll, mapf = harness.build([os.path.abspath(p) for p in a.items], a.flags, out)
    img, syms = dll_image(dll, mapf)
    base, tva, text = harness.pe_text(dll)
    orig = Xbe(harness.repo_paths.orig("default.xbe"))
    oimg = xbe_image()
    new_starts = sorted(set(syms.values()))
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    new_img = (base, base + 0x1000000)
    matched = 0
    for va_s, sub in targets:
        va = int(va_s, 16)
        cand = [s for s in syms if sub in s]
        if len(cand) != 1:
            print(f"  {va:#010x} {sub}: symbol {'not found' if not cand else 'ambiguous'}")
            continue
        sva = syms[cand[0]]
        o = harness.func_insns(harness.orig_code(orig, va, oimg.next_start(va)), va, oimg.next_start(va))
        n = harness.func_insns(text[sva - tva:], sva, next((v for v in new_starts if v > sva), None))
        ok = harness.compare(o, n, orig_img, new_img, a.show)
        matched += ok
        oc, nc = analyse(oimg, va), analyse(img, sva)
        print(f"  {va:#010x} {cand[0]}: {'MATCH' if ok else 'differs'}")
        if not ok or a.show:
            print(f"      conv orig : {fmt_conv(oc)}"); print(f"      conv build: {fmt_conv(nc)}")
    for sub in a.sym:
        for s in sorted((s for s in syms if sub in s), key=syms.get):
            print(f"  [stand-in] {s}"); print(f"      {fmt_conv(analyse(img, syms[s]))}")
            if a.callers:
                show_sites(img, syms[s], a.callers, lambda v: img.names.get(v, f"{v:#x}"))
    for t in a.target:  # stand-in checks: original VA = map-symbol substring
        v, sub = t.split("=", 1)
        cand = [s for s in syms if sub in s]
        if len(cand) != 1:
            print(f"  [check] {sub}: {'not found' if not cand else 'ambiguous ' + str(cand[:4])}")
            continue
        oc, nc = analyse(oimg, int(v, 16)), analyse(img, syms[cand[0]])
        same = oc and nc and same_conv(oc, nc)
        print(f"  [check] {'SAME' if same else 'DIFF'} {int(v, 16):#x} {cand[0]}")
        if same and len(oc["reg_in"]) + len(oc["xmm_in"]) > 1:
            print("      note: SAME compares register *sets* only; which argument goes in which register isn't checked."
                  " Confirm with --callers and the target's own diff (swapped roles show up there).")
        if not same:
            print(f"      orig : {fmt_conv(oc)}")
            print(f"      build: {fmt_conv(nc)}")
    print(f"{matched}/{len(targets)} matched")
    return 0 if matched == len(targets) else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("mode", choices=["xbe", "build", "match", "falsestarts"])
    ap.add_argument("items", nargs="*", help="VAs (xbe) or source files (build)")
    ap.add_argument("--sym", action="append", default=[], help="map-symbol substring to report (build)")
    ap.add_argument("--all", action="store_true", help="report every function in the user objects (build)")
    ap.add_argument("--callers", type=int, default=0, help="show up to N call sites per function")
    ap.add_argument("--flags", default=FLAGS)
    ap.add_argument("--out", help="build directory (default build/agent_conv/probe/<first file>)")
    ap.add_argument("--target", action="append", default=[], help="0xVA=SUBSTR: compare with the original")
    ap.add_argument("--dis", action="append", default=[], help="print the disassembly of this symbol/VA")
    ap.add_argument("--show", action="store_true", help="match: print every target's instruction diff")
    a = ap.parse_args()

    if a.mode == "falsestarts":   # listed starts that lie inside another function's code (LTCG regions)
        img = xbe_image()
        n = 0
        for v in list(img.starts):
            if any(lo <= v < hi for lo, hi in harness.LTCG_REGIONS):
                ins = img.func(v)
                if v in img.false_starts:
                    n += 1
                    print(f"{v:#010x}-{ins[-1].address + ins[-1].size:#010x} contains "
                          + " ".join(f"{x:#x}" for x in img.false_starts[v]))
        print(f"{n} functions contain listed starts")
        return
    if a.mode == "xbe":
        img = xbe_image()
        for v in a.items:
            va = int(v, 16)
            print(f"{va:#010x}: {fmt_conv(analyse(img, va))}")
            if a.dis:
                disasm(img, va)
            if a.callers:
                xbe_callers(img, va, a.callers)
        return

    if a.mode == "match":
        return match(a)
    name = os.path.splitext(os.path.basename(a.items[0]))[0]
    out = a.out or os.path.join(ROOT, "build", "agent_conv", "probe", name)
    dll, mapf = harness.build([os.path.abspath(p) for p in a.items], a.flags, out)
    img, syms = dll_image(dll, mapf)
    want = []
    for sub in a.sym:
        want += sorted((s for s in syms if sub in s), key=syms.get)
    if a.all:
        objs = set()
        for line in open(mapf, errors="replace"):
            m = re.match(r"\s*0001:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+f?\s*(\S+)", line)
            if m and m.group(3).startswith("case"):
                want.append(m.group(1))
    seen = set()
    nm = lambda v: img.names.get(v, f"{v:#x}")
    for s in want:
        if s in seen:
            continue
        seen.add(s)
        va = syms[s]
        print(f"{s}\n    {fmt_conv(analyse(img, va))}")
        if any(d in s for d in a.dis):
            disasm(img, va)
        if a.callers:
            show_sites(img, va, a.callers, nm)
    oimg = None
    for t in a.target:
        v, sub = t.split("=", 1)
        cand = [s for s in syms if sub in s]
        if len(cand) != 1:
            print(f"target {sub}: {'not found' if not cand else 'ambiguous ' + str(cand[:5])}")
            continue
        oimg = oimg or xbe_image()
        o = analyse(oimg, int(v, 16))
        n = analyse(img, syms[cand[0]])
        same = o and n and same_conv(o, n)
        print(f"{'SAME' if same else 'DIFF'} {cand[0]}\n    orig {int(v, 16):#x}: {fmt_conv(o)}\n    build      : {fmt_conv(n)}")


if __name__ == "__main__":
    sys.exit(main())
