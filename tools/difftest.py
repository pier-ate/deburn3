"""difftest: does our function BEHAVE like the game's? Both run in an emulator on the same random memory (batch g3).

A NONMATCHING function is only known to differ; whether by registers and slots or by behaviour nobody can tell from the
score. This tool runs the game's function (from the XBE, start values of all globals set by its own initialisers) and
ours (from the last harness DLL) in one unicorn machine, with the same entry registers, stack arguments, heap and
globals, and compares: calls with their arguments, every memory write outside the stack, the return value.

usage: python tools/difftest.py 0x<va> .. [--trials 400] [--time 40] [--seed 1] [-v] [--dir build/ltcgfull_xx]
       python tools/difftest.py --open FILE        a file with the addresses to test
       python tools/difftest.py 0x<va> --replay N [--trace]    one trial again (N = the number a DIFF line prints), with the
                                                   call log of both sides; --trace adds the writes
  --dir      take our function from this build (ltcgfull: real conventions and callees) instead of the harness DLL
  --jobs N   functions in parallel (default 4)   --out F   default build/reports/difftest.tsv
  --pin S    (g6) start state for a function whose made-up one goes nowhere: `key=value|value;..` or @file. Keys: ecx, xmm0,
             stk4 (stack argument), 0x4D5370 (a global), H3+0x10 (heap object 3), H3+0x10*8 (8 dwords), ret:0x19D360 (the
             callee is stubbed and returns this), out:0x19D360:+4:0x60 (with ret: the stub stores this at the address in
             its argument +4, plus 0x60; arguments as the DIFF lines name them), ret:indirect (unknown callbacks return this); values: ints, 0.5f, H3. Mutations go on top.
  --calls N  give a trial up after N calls (default 400): higher for functions with loops
  --part N   (b2x) stop both sides after N calls and compare the state so far (a function with too many calls, 0x5CA10). A
             trial the game's side does not end is compared the same way, up to its last call (the note says how many).

How it works
  memory     unknown memory is made up on first read, from (seed, address) and the KIND of the reading instruction: a
             float for SSE / x87, a pointer when the register is dereferenced soon after, a small int otherwise. The
             game runs first; ours then sees the same values. Inputs are mutated guided by the blocks the game's
             function reaches (coverage in the report: a low figure means a weak verdict).
  globals    our absolute operands are patched to the game's addresses: by the row alignment of the two listings, else by
             name (symbols.csv, `// 0x` comments). Literals stay in our DLL. A name that says something else than the
             alignment is printed as NAME (a wrong global, or a static the map does not list).
  calls      every call of the function under test is intercepted and logged (callee, arguments of its convention). A
             callee inside the game's own code then really runs (the GAME's body, for both sides); one that faults,
             does not end, is an XDK import, or has another convention in our DLL is stubbed on both sides (returns the
             same made-up value, writes nothing). A callee only one side calls is entered as if it were inlined.
  stack      filled with one value before each run, so an unset local reads the same on both sides.

Result per function: SAME (no difference), FP (only float results a few units apart), SOFT (only differences that can
be harness artefacts: order of a store against a call, contents behind a stack pointer), UNMAPPED (differences, but the
function uses an object of ours whose game address is unknown: read it), DIFF, UNSUPPORTED (convention of the function
itself differs, or it could not be run), WEAK (b2x: only `w:` rows, from trials in which the game itself read or wrote
through a null or wild pointer: pin the object and look again). DIFF kinds: WRITE (value), ONLYGAME / ONLYOURS (a store one side
lacks), CALLS (sequence), ARGS, RET, CRASH (ours faults or does not end where the game's returns).
A DIFF is a lead: read both listings at the printed addresses. SAME covers only the executed blocks.
Known false alarms: bool members holding other values than 0/1 (made-up memory), out-parameters a callee leaves unset,
globals indexed past their declared size (0xEFF90), pool order of neighbouring statics. Batch g3 (2026-12-25) found one
real difference in 130 functions: 0xCF2E0 (`page->index` read through `&type`, whose slot the compiler had reused).
Tests: tools/test_difftest.py.
"""
import argparse
import bisect
import collections
import concurrent.futures
import json
import multiprocessing
import os
import random
import re
import struct
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone  # noqa: E402
from capstone import x86  # noqa: E402

import callsiteaudit as ca  # noqa: E402
import convprobe as cp  # noqa: E402
import datacheck  # noqa: E402
import dllcmp  # noqa: E402
import fieldcheck as fc  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402
import tuscore  # noqa: E402
import xcuvals  # noqa: E402

ROOT = repo_paths.ROOT
IMG_END = 0x800000
CODE = (0x11000, 0x2CC200)
INTO = {0x245EE0}           # __allshl: both sides run the game's copy (the harness DLL has a dummy, the game's side got a stub) (g6)
RODATA = (0x36B7C0, 0x3B2354)
DATA_LO, DATA_HI = 0x36B7C0, 0x778000
STACK, STACK_SIZE = 0x0D000000, 0x100000
ESP0 = STACK + 0xE0000
TRAP = b"\xCC"              # int3: stops the emulator (hlt did not always)
SCR = 0x0C000000            # scratch page: a trap at SCR (the return address), snippets at SCR + 0x100
HEAP, HSTEP, HNUM = 0x20000000, 0x40000, 4096
LIMIT = 80000             # instructions per emu_start in the function itself
RLIMIT = 60000              # .. in a callee
MAXCALLS = int(os.environ.get("B3_DIFFTEST_CALLS", 400))
MAXWRITES = 4000            # .. in a callee
F32 = struct.Struct("<f")
U32 = struct.Struct("<I")
GP = ("eax", "ecx", "edx", "ebx", "esi", "edi", "ebp")


def mix(a, b):
    h = (a * 0x9E3779B1 ^ b * 0x85EBCA6B) & 0xFFFFFFFF
    h = (h ^ h >> 15) * 0xC2B2AE35 & 0xFFFFFFFF
    return h ^ h >> 13


def fbits(f):
    return U32.unpack(F32.pack(f))[0]


def bfloat(v):
    return F32.unpack(U32.pack(v))[0]


def made_up(kind, h):
    """A plausible dword of a kind: f float, p pointer, i int, b bytes, u unknown."""
    r, s = h & 0xFF, h >> 8
    if isinstance(kind, tuple):                         # compared with a constant
        w = kind[2]
        if r < 120:
            v = kind[1] + (0, 0, 0, 1, -1)[s % 5]
        elif w == 4:
            return made_up("i", s)
        else:
            v = s % 40
        return (v & (1 << 8 * w) - 1) * (0x01010101 if w == 1 else 0x00010001 if w == 2 else 1)
    if kind == "P":                                   # known to be dereferenced unchecked
        return HEAP + s % HNUM * HSTEP
    if kind == "u":
        kind = "p" if r < 100 else "f" if r < 170 else "i"
        r = s & 0xFF
        s >>= 3
    if kind == "f":
        if r < 90:
            return fbits((s % 2001 - 1000) / 1000.0)
        if r < 170:
            return fbits((s % 1000) / 1000.0)
        if r < 220:
            return fbits((s % 4001 - 2000) / 20.0)
        return fbits((0.0, 1.0, 0.0, -1.0, 0.5, 2.0, 30.0)[s % 7])
    if kind == "p":
        return 0 if r < 6 else HEAP + s % HNUM * HSTEP
    if kind == "b":
        return sum((0, 1, 0, 1, 2, 3, 0, 5)[s >> 3 * k & 7] << 8 * k for k in range(4))
    if r < 80:
        return 0
    if r < 130:
        return 1
    if r < 230:
        return s % 5
    if r < 242:
        return 0xFFFFFFFF
    return s % 20


FLOATMEM = re.compile(r"^(movss|movaps|movups|movlps|movhps|movsd|movq|mulss|addss|subss|divss|minss|maxss|sqrtss|mulps|addps|subps|"
                      r"divps|andps|orps|xorps|andnps|ucomiss|comiss|cmp\w*ss|cmp\w*ps|shufps|unpck\w+|cvtss2\w+|cvttss2\w+|rcp\w+|rsqrt\w+|"
                      r"minps|maxps|fld|fadd|fsub|fsubr|fmul|fdiv|fdivr|fcom|fcomp)$")
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True


class Code:
    """Typing of memory reads by the reading instruction (cached per pc)."""

    def __init__(self, read):
        self.read, self.kinds = read, {}

    def kind(self, pc):
        k = self.kinds.get(pc)
        if k is None:
            k = self.kinds[pc] = self._kind(pc)
        return k

    def _kind(self, pc):
        try:
            ins = list(md.disasm(self.read(pc, 160), pc))
        except Exception:  # noqa: BLE001
            return "u"
        if not ins:
            return "u"
        i = ins[0]
        m = i.mnemonic
        if FLOATMEM.match(m):
            return "f"
        if m == "movsd" or m.startswith("rep"):
            return "u"
        mem = next((o for o in i.operands if o.type == x86.X86_OP_MEM), None)
        if mem is None:
            return "u"
        if m == "cmp" and i.operands[1].type == x86.X86_OP_IMM:
            return ("c", i.operands[1].imm & 0xFFFFFFFF, mem.size)
        if mem.size < 4:
            k = reg_kind(ins[1:], cp.PARENT.get(i.reg_name(i.operands[0].reg), "")) if i.operands[0].type == x86.X86_OP_REG else "b"
            return ("c", k[1], mem.size) if isinstance(k, tuple) else "b"
        if m in ("cmp", "test", "cvtsi2ss", "fild", "add", "sub", "and", "or", "imul", "inc", "dec", "neg", "cdq", "shl", "sar", "cvtpi2ps"):
            return "i"
        if m == "mov" and i.operands[0].type == x86.X86_OP_REG:
            return reg_kind(ins[1:], i.reg_name(i.operands[0].reg))
        return "u"


def reg_kind(ins, reg):
    """What a register's value is used for in the next instructions: p, i or u."""
    regs = {reg}
    for i in ins:
        for o in i.operands:
            if o.type == x86.X86_OP_MEM:
                b, x = i.reg_name(o.mem.base) if o.mem.base else "", i.reg_name(o.mem.index) if o.mem.index else ""
                if b in regs and not (i.mnemonic == "lea" and x):
                    return "p"
                if x in regs:
                    return "i" if o.mem.scale > 1 or b else "p"
        if i.mnemonic in ("add", "sub", "inc", "dec") and i.reg_name(i.operands[0].reg) in regs \
                and (len(i.operands) == 1 or i.operands[1].type == x86.X86_OP_IMM):
            continue                                    # a pointer may be moved on, too
        if i.mnemonic in ("cmp", "test", "imul", "add", "sub", "inc", "dec", "cvtsi2ss", "shl", "sar", "neg", "and", "or", "movsx", "movzx") \
                and any(o.type == x86.X86_OP_REG and i.reg_name(o.reg) in regs for o in i.operands):
            if i.mnemonic == "test" or i.mnemonic == "cmp" and len(i.operands) == 2 and i.operands[1].type == x86.X86_OP_IMM \
                    and i.operands[1].imm == 0:
                continue
            if i.mnemonic == "cmp" and i.operands[1].type == x86.X86_OP_IMM:
                return ("c", i.operands[1].imm & 0xFFFFFFFF, 4)
            return "i"
        if i.mnemonic == "mov" and i.operands[1].type == x86.X86_OP_REG and i.operands[0].type == x86.X86_OP_REG \
                and i.reg_name(i.operands[1].reg) in regs:
            regs.add(i.reg_name(i.operands[0].reg))
            continue
        if i.mnemonic in ("ret", "jmp"):
            break
        if i.mnemonic == "call":
            break
        if i.operands and i.operands[0].type == x86.X86_OP_REG and i.reg_name(i.operands[0].reg) in regs and i.operands[0].access & 2:
            regs.discard(i.reg_name(i.operands[0].reg))
            if not regs:
                break
    return "u"


class Fault(Exception):
    pass


class Site:
    __slots__ = ("ins", "kind", "target", "pop", "st0", "ecx", "owner")


class Machine:
    """One emulator holding the game's image and one of our DLLs."""

    def __init__(self, dllf, mapf):
        import unicorn as U
        from unicorn import x86_const as X
        self.U, self.X = U, X
        u = self.u = U.Uc(U.UC_ARCH_X86, U.UC_MODE_32)
        self.gmem = bytearray(xcuvals.game()[0])
        for va, d in xcuvals.xbe_image():       # code as shipped (game() stubs atexit)
            if va < DATA_LO:
                self.gmem[va:va + len(d)] = d[:IMG_END - va]
        u.mem_map(0, IMG_END)
        u.mem_write(0x10000, bytes(self.gmem[0x10000:]))
        for a, b in ((0, 0x10000), (0x36C000, IMG_END)):        # no code there: a jump into it is a clean error
            u.mem_protect(a, b - a, U.UC_PROT_READ | U.UC_PROT_WRITE)
        self.img = datacheck.Image(dllf, mapf)
        top = max(s + n for s, n, _ in self.img.secs) + 0x1FFFF & ~0xFFFF
        self.dll = (self.img.base, top)
        u.mem_map(self.img.base, top - self.img.base)
        e = xcuvals.Emu([])                             # our own dynamic initialisers (as xcuvals.py --operands)
        e.u.mem_map(self.img.base, top - self.img.base)
        for s, _n, d in self.img.secs:
            e.u.mem_write(s, bytes(d))
        for line in open(mapf, errors="replace"):
            q = re.match(r"\s*([0-9a-f]{4}):([0-9a-f]{8}) ([0-9a-f]{8})H \.CRT\$XC[A-Z]+\s", line)
            if q:
                at, n = self.img.secs[int(q.group(1), 16) - 1][0] + int(q.group(2), 16), int(q.group(3), 16) // 4
                for fn in struct.unpack("<%dI" % n, e.read(at, 4 * n)):
                    if self.img.text[0] <= fn < self.img.text[1]:
                        e.run(fn, 100000)
        for s, n, d in self.img.secs:
            u.mem_write(s, e.read(s, n) if s != self.img.text[0] else bytes(d))
        u.mem_map(STACK, STACK_SIZE)
        u.mem_map(SCR, 0x10000, U.UC_PROT_READ | U.UC_PROT_EXEC)     # a wild write must not hit the traps
        self.mapped = {SCR}
        u.mem_write(SCR, TRAP * 16)
        u.reg_write(X.UC_X86_REG_CR4, u.reg_read(X.UC_X86_REG_CR4) | 0x600)
        self.reg = {n: getattr(X, "UC_X86_REG_" + n.upper()) for n in GP + ("esp", "eip")}
        self.xmm = [getattr(X, "UC_X86_REG_XMM%d" % i) for i in range(8)]
        self.gcode = Code(lambda a, n: bytes(self.gmem[a:a + n]))
        self.dbase = None
        self.dcode = Code(self._dllbytes)
        self.sites = {}
        self.base_dll = bytes(u.mem_read(self.img.base, top - self.img.base))
        self.nw = 0
        self.assign, self.over, self.wr, self.dirty, self.undo = {}, {}, {}, set(), None
        self.ro = [(a, b) for a, b in self.img.ro]
        self.unk = collections.Counter()
        self.ptrs = set()                                       # globals known to hold a pointer (learn)
        u.hook_add(U.UC_HOOK_INTR, self._intr)
        u.hook_add(U.UC_HOOK_MEM_READ, self._read)
        u.hook_add(U.UC_HOOK_MEM_WRITE, self._write)
        u.hook_add(U.UC_HOOK_MEM_READ_UNMAPPED | U.UC_HOOK_MEM_WRITE_UNMAPPED, self._unmapped)
        u.mem_write(SCR + 0x100, b"\xD9\x05" + U32.pack(SCR + 0x200) + TRAP)           # fld dword [SCR+200]
        u.mem_write(SCR + 0x110, b"\xDB\xE3" + TRAP)                                    # fninit

    def _dllbytes(self, a, n):
        o = a - self.img.base
        if not 0 <= o < len(self.base_dll):
            raise ValueError(hex(a))
        return self.base_dll[o:o + n]

    # ---- memory

    def _unmapped(self, u, _t, addr, size, _v, _d):
        addr &= 0xFFFFFFFF
        for a in (addr & 0xFFFF0000, addr + size - 1 & 0xFFFF0000):
            if a in self.mapped or a < IMG_END or STACK <= a < STACK + STACK_SIZE or self.dll[0] <= a < self.dll[1]:
                continue
            try:
                u.mem_map(a, 0x10000, self.U.UC_PROT_READ | self.U.UC_PROT_WRITE)
            except self.U.UcError:
                self.nulladdr = addr
                return False
            self.mapped.add(a)
        return True

    def put(self, a, v):
        """Writes a dword, mapping its page first (the access hooks run before the unmapped one)."""
        if a >= IMG_END and a & 0xFFFF0000 not in self.mapped:
            self._unmapped(self.u, 0, a, 4, 0, None)
        try:
            self.u.mem_write(a, U32.pack(v))
        except self.U.UcError as e:
            raise Fault("%s: put %#x" % (e, a))

    def fill(self, a, kind):
        """The dword at a gets its made-up value if nobody touched it yet in this trial."""
        if a in self.assign or a in self.wr:
            return
        if a < IMG_END:
            v = U32.unpack_from(self.gmem, a)[0]
            kind = "P" if a in self.ptrs else kind
            if a in self.over:
                v = self.over[a]
            elif v or RODATA[0] <= a < RODATA[1] or a < CODE[1] or not self.randglobals and kind != "P":
                self.assign[a] = v
                if not v:
                    self.order.append((0, self.pc))
                return
            else:
                v = made_up(kind, mix(self.seed, a))
        elif STACK <= a < STACK + STACK_SIZE:
            if a < ESP0 + 4:
                return
            v = self.over[a] if a in self.over else made_up(kind, mix(self.seed, a))
        elif self.dll[0] <= a < self.dll[1]:
            return
        else:
            v = self.over[a] if a in self.over else made_up(kind, mix(self.seed, a))
        if a not in self.over:
            self.order.append((v, self.pc))
        self.assign[a] = v
        self.dirty.add(a)
        self.put(a, v)

    def _read(self, u, _t, addr, size, _v, _d):
        lo, hi = addr & ~3, min(addr + size, 0x100000000)
        if SCR <= addr < SCR + 0x10000:
            return
        if lo >= 0xFFFF0000:
            self.null, self.nulladdr = self.null or u.reg_read(self.reg["eip"]), addr
            return
        if hi <= lo + 4 and lo in self.assign:
            if self.reads is not None:
                self.reads.append(lo)
            return
        pc = u.reg_read(self.reg["eip"])
        if lo < 0x10000:
            if self.gmem[pc:pc + 1] != b"\x64" if pc < IMG_END else True:
                self.null, self.nulladdr = self.null or pc, addr
            return
        if STACK <= addr < ESP0:
            if self.frame is not None and addr >= self.frame and len(self.freads) < 4000:
                self.freads.append((addr, size, U32.unpack(bytes(u.mem_read(addr & ~3, 4)))[0]))
            return
        if self.dll[0] <= addr < self.dll[1]:
            if not any(a <= addr < b for a, b in self.ro) and not self.img.text[0] <= addr < self.img.text[1]:
                self.unk[(addr, pc)] += 1
            return
        kind = (self.gcode if pc < IMG_END else self.dcode).kind(pc)
        self.pc = pc
        for a in range(lo, hi, 4):
            self.fill(a, kind)
            if self.reads is not None:
                self.reads.append(a)

    def _write(self, u, _t, addr, size, _v, _d):
        lo, hi = addr & ~3, addr + size
        if self.undo is not None:
            self.nw += 1
            if self.nw > MAXWRITES:
                u.emu_stop()                            # a callee that runs away
                return
        if STACK <= addr < STACK + STACK_SIZE:
            if addr >= ESP0 + 4:                      # the caller's argument slots
                for a in range(lo, hi, 4):
                    self.fill(a, "u")
                    self.assign.setdefault(a, 0)
                    self.dirty.add(a)
            return
        pc = u.reg_read(self.reg["eip"])
        if lo < 0x10000 or lo >= 0xFFFF0000:
            self.null, self.nulladdr = self.null or pc, addr
            if lo < 0x10000:
                self.dirty.update(range(lo, hi, 4))     # (b2x) zero again for the other side; (b3x) all of a movaps, 0x1318F0
            return
        if self.dll[0] <= addr < self.dll[1]:
            self.unk[(addr, pc)] += 1
            self.dllwr.add(lo)
            return
        if addr >= IMG_END and (addr & 0xFFFF0000 not in self.mapped or addr + size - 1 & 0xFFFF0000 not in self.mapped):
            self._unmapped(u, 0, addr, size, 0, None)
        for a in range(lo, hi, 4):
            if a not in self.wr:
                if a not in self.assign and (size < 4 or addr & 3):
                    self.fill(a, "b")
            self.dirty.add(a)
            if self.undo is not None:
                self.undo.append((a, bytes(u.mem_read(a, 4)), self.wr.get(a)))
            self.wr[a] = (len(self.log), pc)

    def load32(self, a, kind="p"):
        a &= 0xFFFFFFFF
        self._read(self.u, 0, a, 4, 0, None)
        if not (a < IMG_END or a in self.assign or STACK <= a < STACK + STACK_SIZE or self.dll[0] <= a < self.dll[1]):
            self.fill(a & ~3, kind)
        try:
            return U32.unpack(bytes(self.u.mem_read(a, 4)))[0]
        except self.U.UcError:
            self._unmapped(self.u, 0, a, 4, 0, None)
            return U32.unpack(bytes(self.u.mem_read(a, 4)))[0]

    # ---- one run

    def reset(self, seed, over, randglobals, keep=None):
        u = self.u
        for a in self.dirty:
            if a < IMG_END:
                u.mem_write(a, bytes(self.gmem[a:a + 4]))
                for z in range(a, a + 4):               # (b1x) a wild write hit our traps: put them back (0x15F10)
                    if z in self.sites:
                        u.mem_write(z, TRAP)
        for a in getattr(self, "dllwr", ()):
            o = a - self.img.base
            u.mem_write(a, self.patched_dll[o:o + 4])
        self.dllwr = set()
        self.unk.clear()
        self.dirty, self.wr, self.log, self.undo = set(), {}, [], None
        self.seed, self.over, self.randglobals = seed, over, randglobals
        self.assign = {}
        self.null, self.reads, self.frame, self.freads = 0, [], None, []
        self.nulladdr, self.order, self.pc = None, [], 0
        self.pattern = 0 if seed % 3 == 0 else 0x3F800000
        u.mem_write(STACK, U32.pack(self.pattern) * (STACK_SIZE // 4))
        if keep:
            for a, v in keep.items():
                if a >= IMG_END or U32.unpack_from(self.gmem, a)[0] != v:
                    self.put(a, v)
                    self.dirty.add(a)
            self.assign = dict(keep)
        self.ncall = 0

    def regs(self):
        return {r: self.u.reg_read(i) for r, i in self.reg.items()}

    def go(self, eip, limit):
        """Runs to the next hlt; its address."""
        u, self.hit = self.u, None
        try:
            u.emu_start(eip, 0xFFFFFFF0, count=limit)
        except self.U.UcError as e:
            raise Fault("%s at %#x" % (e, u.reg_read(self.reg["eip"])))
        at = self.hit
        if at is None:
            raise Fault("no end (%#x)" % u.reg_read(self.reg["eip"]))
        if at in self.sites or at == SCR or SCR + 0x100 <= at < SCR + 0x120:
            return at
        raise Fault("trap at %#x" % at)

    def _intr(self, u, no, _d):
        if self.hit is None:
            self.hit = u.reg_read(self.reg["eip"]) - (1 if no == 3 else 0)
        u.emu_stop()

    def snippet(self, a):
        self.go(a, 10)

    def target(self, s):
        o = s.ins.operands[0]
        if o.type == x86.X86_OP_IMM:
            return s.target
        if o.type == x86.X86_OP_REG:
            return self.u.reg_read(self.reg[s.ins.reg_name(o.reg)])
        a = o.mem.disp
        if o.mem.base:
            a += self.u.reg_read(self.reg[s.ins.reg_name(o.mem.base)])
        if o.mem.index:
            a += self.u.reg_read(self.reg[s.ins.reg_name(o.mem.index)]) * o.mem.scale
        return self.load32(a & 0xFFFFFFFF)


class Side:
    """What the runner has to know about one of the two functions."""


def linear_pops(ins, k):
    """Bytes of stack arguments an unknown callee at ins[k] pops itself (0: the caller cleans up)."""
    n, j = 0, k - 1
    while j >= 0:
        x = ins[j]
        if x.mnemonic == "push":
            n += 4
        elif x.mnemonic in ("call", "ret", "jmp") or x.op_str.startswith("esp,") or x.mnemonic == "pop":
            break
        elif x.mnemonic.startswith("j"):
            break
        j -= 1
    if j < 0:                                           # the pushes run into the prologue's saves
        saves = sum(1 for x in ins[:k] if x.mnemonic == "push" and x.op_str in ("ebx", "esi", "edi", "ebp"))
        n = max(0, n - 4 * saves)
    return 0 if cp._caller_pops(ins, k, n) else n


class Tester:
    """Prepares one TU's build: name and address maps shared by its functions."""

    gimg = None
    starts = None
    byname = None

    def __init__(self, tu, d=None):
        if Tester.gimg is None:
            Tester.gimg = cp.xbe_image()
            Tester.starts = sorted(set(Tester.gimg.starts))
            Tester.names = fc.code_names()
            Tester.byname = collections.defaultdict(set)
            st = set(Tester.starts)
            for va, l in Tester.names.items():
                for deco, nm in l:
                    if va in st or va >= CODE[1]:
                        if nm:
                            Tester.byname[nm].add(va)
                        if deco:
                            Tester.byname[deco].add(va)
        self.tu = tu
        self.dllf, self.mapf = dllcmp.locate(d or tuscore.default_dir(tu))
        self.oimg, self.syms = cp.dll_image(self.dllf, self.mapf)
        self.m = Machine(self.dllf, self.mapf)
        files, _ = datacheck.tu_targets(tu.replace("/", os.sep))
        local = fc.file_addresses(files[1:])
        local = {k: v for k, v in local.items() if k not in datacheck.expected_addresses()}
        local.update(fc.file_addresses(files[:1]))
        self.absmap = fc.AbsMap(self.m.img, local=local)
        text = open(os.path.join(ROOT, "src", tu), encoding="utf-8", errors="replace").read()
        self.statics = sorted({int(x, 16) for x in re.findall(r"\b0x0*([3-7][0-9A-Fa-f]{5})\b", text)
                               if RODATA[1] <= int(x, 16) < DATA_HI})
        self.local = {}
        for va, deco, name, _ in ca.annotated(tu):
            for c in tuscore.candidates(self.syms, deco, name):
                self.local[self.syms[c]] = va
        self.fmap = {}

    def fva(self, t):
        """Game address of our function at t, or None."""
        if t in self.local:
            return self.local[t]
        if t not in self.fmap:
            sy = self.oimg.names.get(t)
            c = set()
            if sy:
                c = Tester.byname.get(sy) or Tester.byname.get(fc.undecorate(sy) or "", set())
                if not c:
                    h = re.search(r"_0*([0-9A-F]{5,6})(?:@|$)", sy)
                    if h and int(h.group(1), 16) in set(Tester.starts):
                        c = {int(h.group(1), 16)}
            if len(c) > 1:                      # (b2x) overloads of one name (FindEvent 0x157E60 / 0x5EBE0): the one with our code
                from difflib import SequenceMatcher
                o = [i.mnemonic for i in self.oimg.func(t) or []]
                q = sorted((SequenceMatcher(None, o, [i.mnemonic for i in Tester.gimg.func(x) or []], autojunk=False).ratio(), x) for x in c)
                c = {q[-1][1]} if q[-1][0] > 0.85 and q[-2][0] < q[-1][0] - 0.1 else c
            self.fmap[t] = next(iter(c)) if len(c) == 1 else None
        return self.fmap[t]


def call_pairs(o, n):
    """{our call index: game call index} from the mnemonic alignment."""
    from difflib import SequenceMatcher
    sm = SequenceMatcher(None, [i.mnemonic for i in o], [i.mnemonic for i in n], autojunk=False)
    out = {}
    for a, b, size in sm.get_matching_blocks():
        for k in range(size):
            if o[a + k].mnemonic in ("call", "jmp"):
                out[b + k] = a + k
    return out


def pin_key(k):
    """'ecx' / 'xmm0' / 'stk4' (stack argument) / '0x4D5370' / 'H3+0x10' (heap object 3) -> key of the overrides."""
    k = k.strip()
    if k.startswith("ret:"):                            # (b1x) return value of a callee (then always stubbed) or of unknown callbacks
        return "R", k[4:] if k[4:] == "indirect" else int(k[4:], 0)
    if k.startswith("out:"):                            # out:0x19D360:+4:0x60: what the stub stores behind its argument +4 (a local)
        _, t, arg, off = k.split(":")
        return "O", int(t, 0), arg, int(off, 0)
    if re.match(r"xmm\d$", k):
        return "x", int(k[3])
    if k in GP:
        return "r", k
    m = re.match(r"(stk|H)(\d+)(?:\+(\w+))?$", k)
    if m:
        off = int(m.group(3) or "0", 0)
        return ESP0 + int(m.group(2)) + off if m.group(1) == "stk" else HEAP + int(m.group(2)) * HSTEP + off
    return int(k, 0)


def pin_values(v):
    """'1|2|0.5f|H3+0x10' -> dwords."""
    out = []
    for x in v.split("|"):
        x = x.strip()
        out.append(fbits(float(x[:-1])) if re.match(r"-?[\d.]+f$", x) else pin_key(x) if x[0] == "H" else int(x, 0) & 0xFFFFFFFF)
    return out


def read_pins(specs):
    """[(key, [values])] of --pin arguments: 'key=value|value;key=..' or @file (one per line, # comments)."""
    out = []
    for s in specs or ():
        if s.startswith("@"):
            s = ";".join(l.split("#")[0] for l in open(s[1:], encoding="utf-8"))
        for a, b in (p.split("=") for p in s.split(";") if p.strip()):
            a, _, n = a.partition("*")              # key*N: N dwords from there on
            k = pin_key(a)
            out += [(k + 4 * i if n else k, pin_values(b)) for i in range(int(n, 0) if n else 1)]
    return out


class Func:
    pins = ()               # read_pins(): the start state of every trial
    part = 0                # --part: stop both sides after so many calls

    """One function, ready to run on both sides."""

    def __init__(self, t, va, sym=None):
        self.t, self.va, self.m = t, va, t.m
        ann = {v: (deco, name) for v, deco, name, _ in ca.annotated(t.tu)}
        c = [sym] if sym else tuscore.candidates(t.syms, *ann[va])
        if len(c) != 1:
            raise Fault("our symbol: %d candidates" % len(c))
        self.sym, self.ova = c[0], t.syms[c[0]]
        self.notes = []
        self.m.sites.clear()
        gi, oi = t.gimg.func(va), t.oimg.func(self.ova)
        if not gi or not oi:
            raise Fault("no code")
        self.gi, self.oi = gi, oi
        self.gr, self.orng = (va, gi[-1].address + gi[-1].size), (self.ova, oi[-1].address + oi[-1].size)
        self.gc, self.oc = cp.analyse(t.gimg, va), cp.analyse(t.oimg, self.ova)
        fwd = {r for r in self.gc["reg_in"] if (self.gc["why"].get(r) or (0, None))[1]} - set(self.oc["reg_in"])
        if fwd:                                 # (b1x) a register handed on to a callee without being set (0x15F10)
            self.notes.append("not a parameter of ours, only handed on by the game: %s" % " ".join(sorted(fwd)))
            self.gc = dict(self.gc, reg_in=[r for r in self.gc["reg_in"] if r not in fwd])
        if self.gc["reg_in"] != self.oc["reg_in"] or self.gc["xmm_in"] != self.oc["xmm_in"] or (self.gc["ret"] or 0) != (self.oc["ret"] or 0):
            raise Fault("convention: game %s | ours %s" % (cp.fmt_conv(self.gc), cp.fmt_conv(self.oc)))
        self.patch_ours()
        self.done = set()
        self.add_sites(gi, self.gr, "g")
        self.add_sites(oi, self.orng, "o")
        gs = {s.target for s in self.m.sites.values() if s.owner == "g" and s.target}
        os_ = {s.target for s in self.m.sites.values() if s.owner == "o" and s.target}
        self.only = {x for x in gs ^ os_ if isinstance(x, int)}
        self.stub, self.outc = set(), {}
        self.m.ptrs = set()
        for s in self.m.sites.values():
            if s.owner == "o" and isinstance(s.target, int) and s.target < IMG_END and s.target in gs:
                ot = self.otarget[s.ins.address]
                if CODE[0] <= s.target < CODE[1]:
                    a, b = cp.analyse(t.gimg, s.target), cp.analyse(t.oimg, ot) if ot != self.m.img.base else None
                    if a and b and (a["reg_in"] != b["reg_in"] or a["xmm_in"] != b["xmm_in"] or cp.arg_slots(a) != cp.arg_slots(b)):
                        self.stub.add(s.target)
        if self.stub:
            self.notes.append("stubbed (other convention in our build): " + " ".join("%#x" % x for x in sorted(self.stub)))
        self.gconst()
        self.unmapped = set()
        self.falls, self.nullok, self.kinds = collections.Counter(), collections.Counter(), {}

    # ---- preparation

    def patch_ours(self):
        """Our absolute operands -> the game's addresses, in this function and the helpers only our DLL has."""
        m, t = self.m, self.t
        img = m.img
        self.patches = {}
        votes = collections.defaultdict(collections.Counter)
        gimgr, oimgr = (0x10000, 0x778000), (img.base, m.dll[1] + 0x200000)
        for a, b, conf, _k, _i, _j in datacheck.aligned_pairs(self.gi, self.oi, gimgr, oimgr):
            votes[b][a] += 3 if conf == "hi" else 1
        self.votes, name_notes = votes, []
        todo, seen = [self.ova], set()
        self.helpers = []
        while todo:
            f = todo.pop()
            if f in seen:
                continue
            seen.add(f)
            ins = t.oimg.func(f)
            rng = (ins[0].address, ins[-1].address + ins[-1].size) if ins else (0, 0)
            for i in ins:
                if i.mnemonic == "call" or i.mnemonic.startswith("j"):
                    if i.operands and i.operands[0].type == x86.X86_OP_IMM:
                        x = i.operands[0].imm
                        if not rng[0] <= x < rng[1] and t.fva(x) is None and x != img.base and x not in seen and t.oimg.func(x):
                            self.helpers.append(x)
                            todo.append(x)
                        continue
                for o in i.operands:
                    if o.type == x86.X86_OP_MEM:
                        v, off = o.mem.disp & 0xFFFFFFFF, i.disp_offset
                    elif o.type == x86.X86_OP_IMM:
                        v, off = o.imm & 0xFFFFFFFF, i.imm_offset
                    else:
                        continue
                    if off and m.dll[1] <= v < m.dll[1] + 0x200000 and votes.get(v):
                        # (g6) a member behind a small stand-in at the end of our DLL (g_world + 0x12B7D0, 0x1A20F0)
                        self.patches[i.address + off] = votes[v].most_common(1)[0][0]
                    if not off or not img.base <= v < m.dll[1]:
                        continue
                    a = self.game_addr(v, rng, votes.get(v), name_notes)
                    if a is not None and a != v:
                        self.patches[i.address + off] = a
        self.loop_ends()
        self.names = name_notes
        code = bytearray(m.base_dll)
        for at, a in self.patches.items():
            code[at - img.base:at - img.base + 4] = U32.pack(a)
        self.code = code

    def loop_ends(self):
        """(g6) `mov r, start .. cmp r, end`: the end of an array lies in the symbol behind it, whose address in the game is
        another one (0x115130 never left its loop). End = the game's start + our distance, when the game compares with it."""
        gcmp = {i.operands[1].imm & 0xFFFFFFFF for i in self.gi
                if i.mnemonic == "cmp" and i.operands[1].type == x86.X86_OP_IMM}
        start = {}
        for i in self.oi:
            if i.mnemonic not in ("mov", "cmp") or i.operands[0].type != x86.X86_OP_REG or i.operands[1].type != x86.X86_OP_IMM:
                continue
            r, v, at = i.operands[0].reg, i.operands[1].imm & 0xFFFFFFFF, i.address + i.imm_offset
            if i.mnemonic == "mov":
                start[r] = (v, self.patches.get(at))
            elif start.get(r, (0, None))[1] is not None:
                a = start[r][1] + v - start[r][0]
                if a in gcmp:
                    self.patches[at] = a

    def game_addr(self, v, rng, vote, notes):
        img = self.m.img
        if img.text[0] <= v < img.text[1]:
            if rng[0] <= v < rng[1] + 0x800 and self.t.oimg.names.get(v) is None:
                return None                                 # a switch table of the function itself
            a = self.t.fva(v)
            if a is None and vote:
                a = vote.most_common(1)[0][0]
            if a is None:
                notes.append("code %s unmapped" % self.t.oimg.names.get(v, hex(v)))
            return a
        sym, off = img.resolve(v)
        ro = img.readonly(v)
        if ro and (sym or "").startswith(("__real@", "??_C@", "__xmm@", "__mask@")) and off < 64:
            return None
        nm = self.t.absmap.ours(v)
        if nm and vote and not ro and vote.most_common(1)[0][0] != nm[2]:
            # (b1x) an element past a stand-in that is declared too small, over the symbols behind it (g_feFade[2], 0xEFF90):
            # an earlier symbol's address plus the distance is the game's
            al, k = vote.most_common(1)[0][0], bisect.bisect_left(img.addrs, v) - 1
            # (b2x) not when `al` has a symbol of its own near by: two loads in another order (g_bfEdge4B0 / g_bfEdge41C, 0x48C00)
            own = not off and any(self.t.absmap.exp.get(datacheck.ident(s[1] or "") or "") == al
                                  for s in img.syms[max(0, k - 16):k + 18])
            while not own and k >= 0 and v - img.addrs[k] <= 0x400:
                x = self.t.absmap.exp.get(datacheck.ident(img.syms[k][1] or "") or "")
                if x and x + v - img.addrs[k] == al:
                    return al
                k -= 1
        if nm and off:                               # an unlisted constant or static behind a listed symbol
            v4, al = bytes(self.m.base_dll[v - img.base:v - img.base + 4]), vote.most_common(1)[0][0] if vote else None
            g4 = [bytes(self.m.gmem[a:a + 4]) if a else None for a in (nm[2], al)]
            if v4 != g4[0]:
                if v4 == g4[1] and any(v4):
                    return al
                if ro and al is None:
                    return None
        if nm and off and not self.t.absmap.sizes.get(datacheck.ident(sym or "") or ""):
            al = vote.most_common(1)[0][0] if vote else nm[2]
            if abs(al - nm[2]) <= 0x20:                     # an array of unknown size: two loads in another order
                return nm[2]
        size = self.t.absmap.sizes.get(datacheck.ident(sym or "") or "")
        if off and not ro and (off >= size if size else (sym or "").startswith("__fltused")):
            # a static behind a symbol (statics are not in the map): the TU's own static with the same start value
            v4 = bytes(self.m.base_dll[v - img.base:v - img.base + 4])
            c = [a for a in self.t.statics if self.m.gmem[a:a + 4] == v4] if any(v4) else []
            if len(c) == 1:
                return c[0]
        if off and not ro and not (vote and vote.most_common(1)[0][1] >= 3):
            # an unlisted static or a later member: the shift of the nearest operand the alignment is sure about
            near = [(abs(w - v), w - c.most_common(1)[0][0]) for w, c in self.votes.items()
                    if abs(w - v) <= 0x80 and c.most_common(1)[0][1] >= 3 and not img.readonly(w)
                    and img.resolve(w)[0] == sym and img.resolve(w)[1]]
            if near:
                return v - min(near)[1]
        if nm is None and sym and not sym.startswith("??"):
            x = xcuvals.name_address(datacheck.ident(sym) or "")
            nm = (sym, off, x + off) if x else None
        al = vote.most_common(1)[0][0] if vote else None
        if ro and nm is None and not (sym or "").startswith("??_7"):
            return None
        if ro and nm and off:                               # (g6) an unlisted constant behind a named one (g_kFltOne, 0x115130)
            v4 = bytes(self.m.base_dll[v - img.base:v - img.base + 4])
            if v4 != bytes(self.m.gmem[nm[2]:nm[2] + 4]):
                return al if al and v4 == bytes(self.m.gmem[al:al + 4]) else None
        if nm and al is not None and off and not ro and nm[2] != al:
            size = self.t.absmap.sizes.get(datacheck.ident(sym or "") or "")
            if size and off >= size:                        # an unlisted static behind the symbol, not a part of it
                notes.append("NAME %s+%#x = %#x is past its end, aligned with %#x" % (nm[0], nm[1], nm[2], al))
                return al
        if al is not None and nm and not ro and RODATA[0] <= al < RODATA[1] and not RODATA[0] <= nm[2] < RODATA[1]:
            return nm[2]                                    # (b2x) two loads of a product exchanged (g_feColourSelected.w, 0xF31E0)
        if al is not None and nm and nm[2] != al and vote[al] >= 3 and not img.readonly(v):
            notes.append("NAME %s+%#x = %#x, aligned with %#x" % (nm[0], nm[1], nm[2], al))
            return al if off else nm[2]
        if off and al is None and not ro:
            # statics are not in the map: the one of this TU's own statics that starts with the same value
            v4 = bytes(self.m.base_dll[v - img.base:v - img.base + 4])
            if any(v4):
                c = [a for a in self.t.statics if self.m.gmem[a:a + 4] == v4]
                if len(c) == 1:
                    return c[0]
                size = self.t.absmap.sizes.get(datacheck.ident(sym or "") or "")
                if not size or off >= size:
                    notes.append("static %s+%#x (%#x) unmapped, its own start value is used" % (sym, off, v))
                    return None
        if nm and off and ro and al is None and self.m.gmem[nm[2]:nm[2] + 4] != self.m.base_dll[v - img.base:v - img.base + 4]:
            return None                                     # (0xD4C80: `lea [i*4 + table-8]` lies in the constant before it)
        if nm:
            return nm[2]
        if al is None:
            notes.append("data %s+%#x (%#x) unmapped" % (sym, off, v))
        return al

    def add_sites(self, ins, rng, owner):
        """Intercept the calls (and jumps out) of a function."""
        m, t = self.m, self.t
        if ins[0].address in self.done:
            return
        self.done.add(ins[0].address)
        if not hasattr(self, "otarget"):
            self.otarget, self.gpairs = {}, call_pairs(self.gi, self.oi)
        for k, i in enumerate(ins):
            jump = i.mnemonic.startswith("j")
            if i.mnemonic != "call" and not jump:
                continue
            o = i.operands[0]
            if jump:
                if o.type == x86.X86_OP_IMM:
                    if rng[0] <= o.imm < rng[1]:
                        continue
                    if i.mnemonic != "jmp":
                        if owner == "o":
                            raise Fault("conditional tail jump at %#x" % i.address)
                        continue
                elif o.type == x86.X86_OP_MEM and o.mem.index and o.mem.scale == 4:
                    continue
            s = Site()
            s.ins, s.kind, s.owner, s.target, s.pop = i, "jmp" if jump else "call", owner, None, None
            s.ecx = any(x.mnemonic in ("mov", "lea") and x.op_str.startswith("ecx,") for x in ins[max(0, k - 8):k])
            s.st0 = False
            for x in ins[k + 1:k + 14]:
                if x.mnemonic.startswith("f"):
                    s.st0 = not x.mnemonic.startswith(("fld", "fild", "fnst", "fst")) or x.mnemonic in ("fstp", "fst")
                    break
                if x.mnemonic in ("call", "ret", "jmp"):
                    break
            if o.type == x86.X86_OP_IMM:
                x = o.imm & 0xFFFFFFFF
                if x < IMG_END:
                    s.target = x
                    s.pop = t.gimg.ret_bytes(x) if CODE[0] <= x < CODE[1] else self.lib_pop(x)
                else:
                    va = t.fva(x)
                    if va is None and owner == "o" and ins is self.oi and k in self.gpairs and (x == m.img.base or x not in self.helpers):
                        g = self.gi[self.gpairs[k]]
                        if g.operands[0].type == x86.X86_OP_IMM:
                            va = g.operands[0].imm
                    self.otarget[i.address] = x
                    s.target = va if va is not None else x
                    s.pop = t.oimg.ret_bytes(x) if x != m.img.base else None if va is None else \
                        t.gimg.ret_bytes(va) if CODE[0] <= va < CODE[1] else self.lib_pop(va)
                if s.pop is None and s.target < IMG_END:
                    s.pop = t.gimg.ret_bytes(s.target) if CODE[0] <= s.target < CODE[1] else self.lib_pop(s.target)
                if s.pop is None:
                    s.pop = self.tail_pop(x)
            if s.pop is None:
                s.pop = linear_pops(ins, k)
            m.sites[i.address] = s

    def lib_pop(self, x):
        ins = []
        for i in md.disasm(bytes(self.m.gmem[x:x + 0x2000]), x):
            ins.append(i)
            if i.mnemonic == "ret":
                return i.operands[0].imm if i.operands else 0
        return None

    def tail_pop(self, x, depth=0):
        img = self.t.gimg if x < IMG_END else self.t.oimg
        ins = img.func(x) if (x < CODE[1] or x > IMG_END) and x != self.m.img.base else None
        if not ins or depth > 4:
            return None
        l = ins[-1]
        if l.mnemonic == "jmp" and l.operands[0].type == x86.X86_OP_IMM:
            y = l.operands[0].imm
            r = img.ret_bytes(y)
            return r if r is not None else self.tail_pop(y, depth + 1)
        return None

    def gconst(self):
        """Interesting values: compare immediates and float constants of the game's function."""
        ints, floats = {0, 1, 2, 3, 0xFFFFFFFF, 4, 7}, {0.0, 1.0, -1.0, 0.5}
        for i in self.gi:
            for o in i.operands:
                if o.type == x86.X86_OP_IMM and i.mnemonic in ("cmp", "sub", "add", "test", "and") and not 0x11000 <= o.imm < IMG_END:
                    v = o.imm
                    ints |= {v & 0xFFFFFFFF, v + 1 & 0xFFFFFFFF, v - 1 & 0xFFFFFFFF}
                elif o.type == x86.X86_OP_MEM and not o.mem.base and not o.mem.index and DATA_LO <= o.mem.disp < DATA_HI - 4 \
                        and FLOATMEM.match(i.mnemonic):
                    f = F32.unpack_from(self.m.gmem, o.mem.disp)[0]
                    if f == f and abs(f) < 1e9:
                        floats |= {f, f * 1.01, f * 0.99}
        self.ints, self.floats = sorted(ints), sorted(floats)

    def install(self):
        """Our patched code and the hlt bytes into the emulator (once per function)."""
        m = self.m
        for a, s in m.sites.items():
            if a >= IMG_END:
                self.code[a - m.img.base] = TRAP[0]
        m.patched_dll = bytes(self.code)
        m.u.mem_write(m.img.base, m.patched_dll)
        for a, s in m.sites.items():
            if a < IMG_END:
                m.u.mem_write(a, TRAP)
        m.u.ctl_flush_tb()

    def uninstall(self):
        m = self.m
        for a in list(m.sites):
            if a < IMG_END:
                m.u.mem_write(a, bytes(m.gmem[a:a + 1]))
        m.sites.clear()
        m.u.mem_write(m.img.base, m.base_dll)
        m.u.ctl_flush_tb()

    # ---- running

    def lazy_site(self, x, owner):
        """A function only one side calls: its own calls are intercepted too (as if it were inlined)."""
        img = self.t.gimg if x < IMG_END else self.t.oimg
        ins = img.func(x)
        if not ins or ins[0].address in self.done:
            return bool(ins)
        before = set(self.m.sites)
        self.add_sites(ins, (ins[0].address, ins[-1].address + ins[-1].size), owner)
        for a in set(self.m.sites) - before:
            self.m.u.mem_write(a, TRAP)
            if a >= IMG_END:
                b = bytearray(self.m.patched_dll)
                b[a - self.m.img.base] = TRAP[0]
                self.m.patched_dll = bytes(b)
        self.m.u.ctl_flush_tb()
        return True

    def run(self, side, entry):
        """Runs one side. Returns the error text or None; the machine holds log and writes."""
        m, u = self.m, self.m.u
        m.snippet(SCR + 0x110)
        u.reg_write(m.X.UC_X86_REG_FPCW, 0x27F)
        u.reg_write(m.X.UC_X86_REG_MXCSR, 0x1F80)
        for r, v in entry["r"].items():
            u.reg_write(m.reg[r], v)
        for k in range(8):
            u.reg_write(m.xmm[k], entry["x"][k])
        u.reg_write(m.reg["esp"], ESP0)
        u.mem_write(ESP0, U32.pack(SCR))
        self.side = side
        self.ord = collections.Counter()
        self.steps = 0
        try:
            self.loop(self.va if side == "g" else self.ova, 0)
        except Fault as e:
            return str(e)
        rg = m.regs()
        want = ESP0 + 4 + (self.gc["ret"] or 0)
        if rg["esp"] != want:
            return "stack: esp off by %d" % (rg["esp"] - want)
        for r in ("ebx", "esi", "edi", "ebp"):
            if rg[r] != entry["r"][r] and r not in self.clob(side):
                return "stack: %s not kept" % r
        self.result = rg
        self.rxmm = u.reg_read(m.xmm[0])
        if self.rets_float():
            sw = u.reg_read(m.X.UC_X86_REG_FPSW)
            self.st = u.reg_read(m.X.UC_X86_REG_ST0) if sw >> 11 & 7 else None
        if m.null:
            return "null access at %#x" % m.null
        return None

    def clob(self, side):
        return cp.clobbers(self.t.gimg, self.va) if side == "g" else cp.clobbers(self.t.oimg, self.ova)

    def rets_float(self):
        r = re.search(r"@@[QUAIEMSY]{1,2}[A-E]?[A-I]([A-Z_])", self.sym)
        return r is not None and r.group(1) in "MN"

    def ret_kind(self):
        """Return type letter of the decorated name (X void, M float, H int, _N bool ..), '' if unknown."""
        s = self.sym
        r = re.search(r"@@(?:Y|[A-Z][AB])[A-I](.)(.?)", s) or re.search(r"@@Y[A-I](.)(.?)", s)
        if not r:
            return ""
        return r.group(1) + r.group(2) if r.group(1) == "_" else r.group(1)

    def loop(self, eip, depth):
        """depth 0: the function (and what counts as inlined in it); > 0: a callee really running."""
        m, u = self.m, self.m.u
        limit = LIMIT if depth == 0 else RLIMIT
        n = 0
        while True:
            at = m.go(eip, limit)
            if at == SCR:
                return
            n += 1
            if n > MAXCALLS:
                raise Fault("too many calls")
            s = m.sites.get(at)
            if s is None:
                raise Fault("lost at %#x" % at)
            t = m.target(s)
            nxt = s.ins.address + s.ins.size
            if depth:                                   # not ours to log: do what the instruction does
                if s.kind == "call":
                    e = u.reg_read(m.reg["esp"]) - 4
                    u.reg_write(m.reg["esp"], e)
                    u.mem_write(e, U32.pack(nxt))
                if not CODE[0] <= t < CODE[1]:
                    raise Fault("call to %#x" % t)
                eip = t
                continue
            eip = self.call(s, t, nxt)

    def call(self, s, t, nxt):
        m, u = self.m, self.m.u
        if m.dll[0] <= t < m.dll[1] and s.target is None:
            t = self.t.fva(t) or t
        if t >= m.dll[0] and self.t.oimg.names.get(t) == "__allshl":
            t = 0x245EE0
        esp = u.reg_read(m.reg["esp"])
        tail = s.kind == "jmp"
        if not STACK + 0x40000 < esp <= ESP0 + 0x80:
            raise Fault("esp lost at %#x" % s.ins.address)
        if tail:
            nxt = U32.unpack(bytes(u.mem_read(esp, 4)))[0]
            esp += 4                                    # as if the call were still to be made
        # a function only one side calls (or a helper of our DLL without a game address): go into it
        if (t in self.only or t >= m.dll[0] and t < m.dll[1] and t != m.img.base) and (CODE[0] <= t < CODE[1] or t >= IMG_END) \
                and not 0x1D0000 <= t < 0x257580 and s.target is not None or t in INTO and s.target is not None:
            body = t
            if t < IMG_END and self.side == "o":
                # the convention our code was compiled for must be the game's; else run our own copy
                ot = self.otarget.get(s.ins.address)
                if ot is not None:
                    a, b = cp.analyse(self.t.gimg, t), cp.analyse(self.t.oimg, ot)
                    if not a or not b or not cp.same_conv(a, b):
                        body = None
            if body and self.lazy_site(body, self.side):
                u.reg_write(m.reg["esp"], esp - 4)
                u.mem_write(esp - 4, U32.pack(nxt))
                return body
        if t not in self.only:                          # (b2x) --part N, and the cut of a trial the game's side did not end
            if self.upto and len(self.marks) >= self.upto:
                raise Fault("cut")
            self.marks.append(len(self.cur))
        n = self.ord[t]
        self.ord[t] += 1
        rg = m.regs()
        # (b1x) a made-up callback inside the code section that is no function start (0x26C20) counts as unknown too
        incode = CODE[0] <= t < CODE[1] and (s.target is not None or self.isstart(t))
        indirect = s.target is None and not incode
        rec = {"to": t, "ind": s.target is None, "site": s.ins.address, "mem": []}
        slots = []
        if indirect:
            regs, xm = (["ecx"] if s.ecx else []), []
            slots = list(range(0, s.pop, 4))
        else:
            c = cp.analyse(self.t.gimg, t) if CODE[0] <= t < CODE[1] else None
            if c:
                regs, xm, slots = c["reg_in"], c["xmm_in"], [x - 4 for x in cp.arg_slots(c)]
            else:
                regs, xm, slots = [], [], list(range(0, self.lib_pop(t) or 0, 4)) if t < IMG_END else []
        if t in self.stub and self.side == "o":
            b = cp.analyse(self.t.oimg, self.otarget[s.ins.address])
            regs, xm, slots = b["reg_in"], b["xmm_in"], [x - 4 for x in cp.arg_slots(b)]
        args = {r: rg[r] for r in regs}
        for x in xm:
            args[x] = u.reg_read(m.xmm[int(x[3])]) & 0xFFFFFFFF
        for x in slots:
            if esp + x < ESP0 or True:
                m.fill(esp + x, "u")
                args["+%x" % x] = U32.unpack(bytes(u.mem_read(esp + x, 4)))[0]
        rec["args"] = args
        for k, v in args.items():
            if STACK <= v < ESP0:
                rec["mem"].append((k, [U32.unpack(bytes(u.mem_read(v + z, 4)))[0] for z in (0, 4)]))
        m.log.append(rec)
        pop = s.pop
        rkey = t if CODE[0] <= t < IMG_END else "indirect"
        real = incode and t not in self.stub and t not in self.rets and (t, n) not in self.badreal and t not in self.never \
            and rkey not in self.retkinds
        clob = None
        if self.side == "o" and s.target is not None:
            ot = self.otarget.get(s.ins.address)
            if ot and ot != m.img.base and self.t.oimg.func(ot):
                clob = cp.clobbers(self.t.oimg, ot)
        if real:
            if s.target is None:
                pop = self.t.gimg.ret_bytes(t)
                pop = s.pop if pop is None else pop
            m.undo, m.nw = [], 0
            keep = (rg, [u.reg_read(x) for x in m.xmm])
            save = u.context_save()
            nlog, reads = len(m.log), m.reads
            u.mem_write(esp - 4, U32.pack(SCR))
            lo = max(STACK, esp - 4 - 0x8000)
            old = bytes(u.mem_read(esp, ESP0 + 0x100 - esp))
            u.mem_write(lo, U32.pack(m.pattern) * ((esp - 4 - lo) // 4))
            u.reg_write(m.reg["esp"], esp - 4)
            m.frame, m.freads, null = esp, [], m.null
            m.reads = None
            try:
                self.loop(t, 1)
                if m.null != null and self.side == "g":         # (b2x) ran for the game: runs for ours too
                    raise Fault("null")
                rec["mem"].append(("reads", [v for a, z, v in m.freads][:400]))
                m.order.append((u.reg_read(m.reg["eax"]), ("ret", rkey)))
            except Fault as e:
                rec["fault"] = str(e)
                for a, old4, w in reversed(m.undo):
                    u.mem_write(a, old4)
                    if w is None:
                        m.wr.pop(a, None)
                        m.assign.setdefault(a, U32.unpack(old4)[0])
                    else:
                        m.wr[a] = w
                u.context_restore(save)
                esp_ = u.reg_read(m.reg["esp"])
                m.snippet(SCR + 0x110)                  # the x87 tags are not in the context
                u.reg_write(m.reg["esp"], esp_)
                u.reg_write(m.X.UC_X86_REG_FPCW, 0x27F)
                u.mem_write(esp, old)
                m.null = null
                real = False
                if self.side == "g":
                    self.badreal.add((t, n))
                    self.falls[t] += 1
            m.undo, m.frame, m.reads = None, None, reads
            del m.log[nlog:]
            if real and clob is not None:                # what our code may expect to survive
                for r in GP:
                    if r not in clob and r not in ("eax",):
                        u.reg_write(m.reg[r], keep[0][r])
                for k in range(8):
                    if "xmm%d" % k not in clob:
                        u.reg_write(m.xmm[k], keep[1][k])
        if not real:
            rec["stub"] = True
            key = ("ret", t, n)
            h = mix(m.seed ^ 0x5A5A, (t ^ n * 0x10001) & 0xFFFFFFFF)
            pin = self.rets.get(rkey)
            v = m.over[key] if key in m.over else pin[(h >> 4) % len(pin)] if pin else made_up(self.retkinds.get(rkey, "upib"[h >> 28 & 3]), h)
            if key not in m.over:
                m.order.append((v, ("ret", rkey)))
            m.retkeys.append(key)
            if incode and t not in self.stub:
                self.stub_outs(t, args, slots, h)
            gclob = cp.clobbers(self.t.gimg, t) if incode else {"eax", "xmm0"}
            if "eax" in gclob:
                u.reg_write(m.reg["eax"], v)
            f = v if pin else fbits((h % 2001 - 1000) / 500.0)
            if "xmm0" in gclob:
                u.reg_write(m.xmm[0], f)
            key = "st0:%x" % t
            if self.side == "g":
                self.st0[key] = s.st0
            if self.st0.get(key, s.st0):
                u.mem_write(SCR + 0x200, U32.pack(f))
                m.snippet(SCR + 0x100)
        u.reg_write(m.reg["esp"], esp + (pop or 0))
        return nxt

    def isstart(self, t):
        k = bisect.bisect_left(Tester.starts, t)
        return k < len(Tester.starts) and Tester.starts[k] == t

    def outs(self, t, slots):
        """(b1x) {argument: offsets of the dwords the game's callee t writes behind it}, read off its code in address order. A stubbed
        callee writes nothing, so an out-parameter in the caller's frame kept the stack's leftovers, which differ with
        the two frame layouts (0x16D420: CRoadSeg::Point's result)."""
        if t in self.outc:
            return self.outc[t]
        ins = self.t.gimg.func(t) or []
        track, depth, frame, out = {}, 0, None, collections.defaultdict(set)
        c = cp.analyse(self.t.gimg, t) if ins else None
        for r in (c or {}).get("reg_in") or ():
            track[r] = (r, 0)

        def param(o):
            """'+k' of a stack argument operand."""
            if o.type != x86.X86_OP_MEM or o.mem.index or not o.mem.base:
                return None
            b = md.reg_name(o.mem.base)
            k = o.mem.disp - 8 if b == "ebp" and frame else o.mem.disp - depth - 4 if b == "esp" and depth is not None else None
            return "+%x" % k if k in slots else None
        for i in ins:
            ops = i.operands
            mn = i.mnemonic
            if ops and ops[0].type == x86.X86_OP_MEM and ops[0].mem.base and not ops[0].mem.index and ops[0].access & capstone.CS_AC_WRITE:
                w = track.get(md.reg_name(ops[0].mem.base))
                if w and 0 <= w[1] + ops[0].mem.disp < 0x100:
                    lo = w[1] + ops[0].mem.disp
                    out[w[0]] |= set(range(lo & ~3, lo + ops[0].size, 4))
            if mn == "push" and depth is not None:
                depth += 4
            elif mn == "pop" and depth is not None:
                depth -= 4
            elif mn in ("sub", "add") and ops[0].type == x86.X86_OP_REG and md.reg_name(ops[0].reg) == "esp" and depth is not None:
                depth += ops[1].imm if mn == "sub" else -ops[1].imm
            elif mn == "and" and md.reg_name(ops[0].reg) == "esp":
                depth = None
            if mn == "mov" and i.op_str == "ebp, esp":
                frame = True
                continue
            new = None
            if mn in ("mov", "lea") and ops[0].type == x86.X86_OP_REG:
                if mn == "mov" and param(ops[1]):
                    new = (param(ops[1]), 0)
                elif mn == "mov" and ops[1].type == x86.X86_OP_REG:
                    new = track.get(md.reg_name(ops[1].reg))
                elif mn == "lea" and ops[1].mem.base and not ops[1].mem.index and track.get(md.reg_name(ops[1].mem.base)):
                    w = track[md.reg_name(ops[1].mem.base)]
                    new = (w[0], w[1] + ops[1].mem.disp)
            for r in i.regs_access()[1]:
                track.pop(md.reg_name(r), None)
            if mn == "call":
                for r in ("eax", "ecx", "edx"):
                    track.pop(r, None)
                if depth is not None:
                    depth -= self.t.gimg.ret_bytes(ops[0].imm) or 0 if ops[0].type == x86.X86_OP_IMM else 0
            if new:
                track[md.reg_name(ops[0].reg)] = new
        self.outc[t] = {k: sorted(v) for k, v in out.items()}
        return self.outc[t]

    def stub_outs(self, t, args, slots, h):
        """Fills the caller's locals a stubbed callee would have written, with the same values on both sides."""
        for k, l in self.outs(t, slots).items():
            v = args.get(k, 0)
            if STACK <= v < ESP0:
                for off in l:
                    z = mix(h, off + (ord(k[-1]) << 12))
                    self.m.u.mem_write(v + off, U32.pack(made_up("f", z)))
        for k, off, vals in self.outpins.get(t, ()):
            if k in args:
                self.m.u.mem_write(args[k] + off, U32.pack(vals[(mix(h, off) >> 4) % len(vals)]))

    def learn(self):
        """After a wild access of the game's side: the made-up small int that was used as a pointer. The instruction
        (or register, or callee) it came from gives pointers from now on."""
        m = self.m
        x = m.nulladdr
        if x is None:
            return
        if m.null and CODE[0] <= m.null < CODE[1]:
            # (b1x) the base register came straight from a global: that global holds a pointer from now on. Looking for
            # its value among the made-up ones (below) hits other zeros first.
            ins = self.t.gimg.func(Tester.starts[bisect.bisect_right(Tester.starts, m.null) - 1]) or []
            k = next((k for k, i in enumerate(ins) if i.address == m.null), None)
            want = {r for o in ins[k].operands if o.type == x86.X86_OP_MEM for r in (o.mem.base, o.mem.index) if r} if k is not None else set()
            while k and want:
                k -= 1
                i = ins[k]
                w = want & set(i.regs_access()[1])
                if w and i.mnemonic == "mov" and i.operands[1].type == x86.X86_OP_MEM:
                    o = i.operands[1].mem
                    if not o.base and not o.index and DATA_LO <= o.disp < DATA_HI and U32.unpack_from(m.gmem, o.disp)[0] == 0 \
                            and o.disp not in m.ptrs:
                        m.ptrs.add(o.disp)
                        return
                want -= w
        for v, src in reversed(m.order[-400:]):
            if (v < 0x1000 or v > 0xFFFFF000) and (x - v & 0xFFFFFFFF) < 0x10000 or HEAP <= v and v & 3 == 0 and (x - v & 0xFFFFFFFF) < 0x40:
                if v >= HEAP and v < 0xFFFFF000:
                    return
                if v == 0 and self.nullok[src] < 3:         # a null pointer now and then is legal: leave it
                    self.nullok[src] += 1
                    return
                if isinstance(src, int):
                    m.gcode.kinds[src] = "P"
                else:
                    self.kinds[src] = "P"
                return

    # ---- a trial

    def entry(self, seed, over):
        r = {}
        for k, n in enumerate(GP):
            kd = reg_kind(self.gi[:60], n) if n in self.gc["reg_in"] else "p"
            if n in self.gc["reg_in"] and kd == "u":
                kd = "p"
            kd = self.kinds.get(("r", n), kd)
            v = made_up(kd, mix(seed + 77, k) | 0xFF) if kd == "p" else made_up(kd, mix(seed + 77, k))
            r[n] = over.get(("r", n), v)
        x = [over.get(("x", k), made_up("f", mix(seed + 99, k))) for k in range(8)]
        return {"r": r, "x": x}

    def trial(self, seed, over):
        """(status, findings): status 'ok', 'skip: ..' (the game's side did not finish)."""
        m = self.m
        rg = seed % 4 != 0
        ent = self.entry(seed, over)
        self.st0 = {}
        # (b3x) learn() runs between the two sides of a cut trial: a callee it then marked was stubbed for ours only (0x1834E0 #8)
        self.retkinds = {k[1]: v for k, v in self.kinds.items() if k[0] == "ret"}
        self.badreal = set()
        self.never = {t for t, n in self.falls.items() if n > 8}        # gave up on: always stubbed
        m.retkeys = []
        m.reset(seed, over, rg)
        m.order = [(v, ("r", r)) for r, v in ent["r"].items() if r in self.gc["reg_in"] and ("r", r) not in over]
        self.marks, self.upto = [], self.part
        err = self.run("g", ent)
        self.greads = list(m.reads or ()) + m.retkeys
        self.partial = cut = None
        gnull = m.null
        if err:
            self.learn()
            if not err.startswith("null access"):
                # (b2x) the game's side did not end: compare the state up to its last call
                cut = len(self.marks) - (0 if err == "cut" else 1)
                if cut < 1:
                    return "skip: " + err, []
                self.partial = self.marks[cut - 1]
                self.result, self.rxmm, self.st = None, 0, None
        for a in list(m.wr):
            m.assign.setdefault(a, None)
        g = dict(log=m.log, wr=m.wr, assign={a: v for a, v in m.assign.items() if v is not None}, res=self.result, x=self.rxmm,
                 st=getattr(self, "st", None))
        g["final"] = {a: U32.unpack(bytes(m.u.mem_read(a, 4)))[0] for a in m.wr}
        m.retkeys = []
        m.reset(seed, over, rg, g["assign"])
        self.marks, self.upto = [], cut or 0
        err = self.run("o", ent)
        if gnull and err and err.startswith("null access"):         # (b2x) both read the null page (zeros)
            err = None
        if cut and err and len(self.marks) >= cut:
            err = None
        if cut or err:
            self.result = None
        o = dict(log=m.log, wr=m.wr, assign=m.assign, res=None if err else self.result, x=self.rxmm, st=getattr(self, "st", None))
        o["final"] = {a: U32.unpack(bytes(m.u.mem_read(a, 4)))[0] for a in m.wr}
        self.last = (g, o, err)
        if cut:                                         # a store near the cut may lie on the other side of a call in ours
            for s in (g, o):
                s["log"] = [c for c in s["log"] if c["to"] not in self.only][:cut]
                lim = len(s["log"]) - 3
                s["late"] = {a for a, w in s["wr"].items() if w[0] > lim}
            for a in g["late"] | o["late"]:
                g["final"].pop(a, None)
                o["final"].pop(a, None)
        found = self.compare(g, o, err)
        if m.unk and found:                             # ours used an object the tool found no game address for
            found = [("UNMAPPED", d) if k != "fp" else (k, d) for k, d in found]
            self.unmapped |= {a for a, _pc in m.unk}
        wild = [a for a in g["wr"] if CODE[0] <= a < RODATA[1] or a >= HEAP + HNUM * HSTEP]
        if found and (gnull or wild):
            # (b2x) the game itself went through a null or wild pointer: objects lie over each other and over code
            found = [("w:" + k, d) for k, d in found]
        return "ok", found

    def same(self, a, b):
        """'' equal, 'fp' close floats, 'no'."""
        if a == b:
            return ""
        m = self.m
        if STACK <= a < STACK + STACK_SIZE and STACK <= b < STACK + STACK_SIZE:
            return ""
        if m.dll[0] <= b < m.dll[1]:
            if a < IMG_END - 32:
                y = bytes(m.u.mem_read(b, 32))
                x = bytes(m.gmem[a:a + 32])
                if x[:4] == y[:4]:
                    return ""
            f = self.t.fva(b)
            return "" if f == a else "no"
        fa, fb = bfloat(a), bfloat(b)
        if fa != fa and fb != fb:
            return ""
        if fa == fb:
            return ""                                   # 0 and -0
        if fa != fa or fb != fb:
            return "no"
        for v in (a, b):                                # an int or a pointer, not a float
            if v and not 60 < v >> 23 & 0xFF < 240 or HEAP <= v < 0x38000000 and v % HSTEP == 0:
                return "no"
        return "fp" if abs(fa - fb) <= max(1e-5, 1e-4 * max(abs(fa), abs(fb))) else "no"

    def compare(self, g, o, err):
        out = []
        only = self.only
        gl = [c for c in g["log"] if c["to"] not in only]
        ol = [c for c in o["log"] if c["to"] not in only]
        if err:
            out.append(("CRASH", "ours: %s" % err))
        for k, (a, b) in enumerate(zip(gl, ol)):
            if a["to"] != b["to"]:
                if self.same(a["to"], b["to"]) == "":
                    continue
                out.append(("CALLS", "call %d: game %#x at %#x, ours %#x at %#x" % (k, a["to"], a["site"], b["to"], b["site"])))
                break
            if a["to"] in self.stub:
                x, y = sorted(a["args"].values()), sorted(b["args"].values())
                left = [v for v in y]
                miss = []
                for v in x:
                    w = next((z for z in left if self.same(v, z) != "no"), None)
                    if w is None:
                        miss.append(v)
                    else:
                        left.remove(w)
                if miss and left:
                    out.append(("ARGS*", "call %d to %#x at %#x / %#x: game %s ours %s" % (
                        k, a["to"], a["site"], b["site"], [show(v) for v in miss], [show(v) for v in left])))
            else:
                for r in a["args"]:
                    if r not in b["args"]:
                        continue
                    w = self.same(a["args"][r], b["args"][r])
                    if w:
                        c = "fp" if w == "fp" else "ARGS"
                        out.append((c, "call %d to %#x at %#x / %#x: %s game %s ours %s" % (
                            k, a["to"], a["site"], b["site"], r, show(a["args"][r]), show(b["args"][r]))))
                for (r, x), (_r2, y) in zip(a["mem"], b["mem"]):
                    bad = [(p, q) for p, q in zip(x, y) if self.same(p, q) == "no"]
                    if bad:
                        out.append(("argmem", "call %d to %#x at %#x / %#x: behind %s game %s ours %s" % (
                            k, a["to"], a["site"], b["site"], r, show(bad[0][0]), show(bad[0][1]))))
                        break
        else:
            if len(gl) != len(ol) and not err:
                c = (gl if len(gl) > len(ol) else ol)[min(len(gl), len(ol))]
                out.append(("CALLS", "%d calls against %d; first extra %#x at %#x (%s)" % (
                    len(gl), len(ol), c["to"], c["site"], "game" if len(gl) > len(ol) else "ours")))
        def initial(a):
            v = g["assign"].get(a)
            if v is None:
                v = o["assign"].get(a)
            if v is None and a < IMG_END:
                v = U32.unpack_from(self.m.gmem, a)[0]
            return v
        for a in sorted(set(g["final"]) | set(o["final"])):
            x, y = g["final"].get(a), o["final"].get(a)
            if x is None or y is None:
                v = initial(a)
                z = y if x is None else x
                if v is not None and self.same(v, z) != "no":
                    continue
                side = "o" if x is None else "g"
                pc = (o if x is None else g)["wr"][a][1]
                out.append(("ONLYOURS" if side == "o" else "ONLYGAME", "[%s] = %s by %#x (before: %s)" % (
                    place(a), show(z), pc, show(v) if v is not None else "?")))
                continue
            w = self.same(x, y)
            if w:
                out.append(("fp" if w == "fp" else "WRITE", "[%s] game %s (%#x) ours %s (%#x)" % (
                    place(a), show(x), g["wr"][a][1], show(y), o["wr"][a][1])))
        k = self.ret_kind()
        if not err and g["res"] and o["res"] and k and k != "X" and not k.startswith("?"):
            if k in "MN":
                a, b = g["st"], o["st"]
                if a is not None and b is not None and a != b:
                    out.append(("RET", "st0 differs"))
                elif a is None and self.same(g["x"] & 0xFFFFFFFF, o["x"] & 0xFFFFFFFF) == "no":
                    out.append(("RET", "xmm0 game %s ours %s" % (show(g["x"] & 0xFFFFFFFF), show(o["x"] & 0xFFFFFFFF))))
            else:
                mask = 0xFF if k in ("_N", "D", "E", "C") else 0xFFFF if k in "FG" else 0xFFFFFFFF
                if self.same(g["res"]["eax"] & mask, o["res"]["eax"] & mask) == "no":
                    out.append(("RET", "eax game %s ours %s" % (show(g["res"]["eax"] & mask), show(o["res"]["eax"] & mask))))
        return out

    def mutate(self, rnd, reads, over):
        """A copy of the overrides with a few of the values the game read replaced."""
        n = dict(over)
        for _ in range(rnd.choice((1, 1, 2, 3))):
            r = rnd.random()
            if r < 0.12:
                q = [r for r in self.gc["reg_in"]]
                x = [int(r[3]) for r in self.gc["xmm_in"]]
                if q and (not x or rnd.random() < 0.6):
                    n[("r", rnd.choice(q))] = self.pick(rnd)
                elif x:
                    n[("x", rnd.choice(x))] = fbits(rnd.choice(self.floats))
                continue
            if not reads:
                break
            i = int(len(reads) * (rnd.random() if r < 0.5 else 1 - rnd.random() ** 3))
            k = reads[min(i, len(reads) - 1)]
            if isinstance(k, int) and (k < CODE[1] or k < DATA_LO and any(self.m.gmem[k:k + 4]) or RODATA[0] <= k < RODATA[1]):
                continue
            n[k] = self.pick(rnd)
        return n

    def pick(self, rnd):
        r = rnd.random()
        if r < 0.35:
            return rnd.choice(self.ints)
        if r < 0.5:
            return rnd.choice(self.ints) & 0xFF | (rnd.choice(self.ints) & 0xFF) << 8 | (rnd.choice(self.ints) & 0xFF) << 16
        if r < 0.7:
            return fbits(rnd.choice(self.floats))
        if r < 0.8:
            return fbits(rnd.uniform(-3, 3))
        if r < 0.95:
            return HEAP + rnd.randrange(HNUM) * HSTEP
        return rnd.getrandbits(32)

    def pinned(self, rnd, over, p):
        """The start state's pins (--pin) laid over a copy of the overrides, each with probability p."""
        n = dict(over)
        for k, vals in self.pins:
            if isinstance(k, tuple) and k[0] in "RO":
                continue
            if rnd.random() < p:
                n[k] = rnd.choice(vals)
        return n

    def test(self, trials, seconds, seed, stop=None):
        """Runs the trials. A result dict (stop: the state of that trial instead)."""
        m = self.m
        cover, edges, addrs = set(), set(), [i.address for i in self.gi]
        cur = []

        def block(_u, a, size, _d):
            if self.gr[0] <= a < self.gr[1]:
                cur.append((a, size))
        hk = m.u.hook_add(m.U.UC_HOOK_BLOCK, block, None, self.gr[0], self.gr[1])
        self.install()
        rnd = random.Random(seed)
        self.rets = {k[1]: v for k, v in self.pins if isinstance(k, tuple) and k[0] == "R"}
        self.outpins = collections.defaultdict(list)
        for k, v in self.pins:
            if isinstance(k, tuple) and k[0] == "O":
                self.outpins[k[1]].append((k[2], k[3], v))
        corpus, skips, kinds, first =[], collections.Counter(), collections.Counter(), {}
        n = ok = part = 0
        self.cur = self.gcur = cur
        t0 = time.time()
        self.inputs = []
        try:
            while n < trials and time.time() - t0 < seconds:
                n += 1
                if not corpus or rnd.random() < 0.2:
                    sd, over = seed * 1000 + n, self.pinned(rnd, {}, 1) if self.pins else {}
                else:
                    sd, over, reads = corpus[-1 - int(len(corpus) * rnd.random() ** 2)] if rnd.random() < 0.7 else rnd.choice(corpus)
                    over = self.mutate(rnd, reads, over)
                    if self.pins:
                        over = self.pinned(rnd, over, 0.9)
                self.inputs.append((sd, over))
                cur.clear()
                st, found = self.trial(sd, over)
                if n == stop:
                    return st, found, sd, over, self.entry(sd, over)
                if st != "ok":
                    skips[st + (" [%#x]" % m.nulladdr if m.nulladdr is not None else "")] += 1
                new = {(p[0], q[0]) for p, q in zip(cur, cur[1:])} - edges
                if new:
                    edges |= new
                    corpus.append((sd, over, self.greads[:6000]))
                if st != "ok":
                    continue
                ok += 1
                for a, size in cur if self.partial is None else self.gcur[:self.partial]:
                    cover.add((a, size))
                part += self.partial is not None
                seen = set()
                for k, d in found:
                    if k not in seen:
                        seen.add(k)
                        kinds[k] += 1
                    first.setdefault(k, [])
                    key = re.sub(r"= .*|game .*|ours .*|call \d+|\d+ calls.*first", "", d) if k not in ("CRASH",) else d
                    if len(first[k]) < (4 if k.startswith("w:") else 12) and all(key != q[2] for q in first[k]):
                        first[k].append((n, d, key))
        finally:
            m.u.hook_del(hk)
            self.uninstall()
        done = set()
        for a, size in cover:
            i = bisect.bisect_left(addrs, a)
            while i < len(addrs) and addrs[i] < a + size:
                done.add(addrs[i])
                i += 1
        hard = [k for k in kinds if k.isupper() and k != "ARGS*" or k in ("ARGS*",)]
        for a in sorted(self.unmapped)[:12]:
            self.names.append("used without a game address: %#x (%s+%#x)" % ((a,) + tuple(m.img.resolve(a))))
        verdict = "UNSUPPORTED" if not ok else "UNMAPPED" if hard == ["UNMAPPED"] else "DIFF" if hard else "SOFT" if "argmem" in kinds else \
            "WEAK" if any(k.startswith("w:") for k in kinds) else "FP" if kinds else "SAME"
        gaps = []
        for a in addrs:
            if a not in done:
                if gaps and gaps[-1][2]:
                    gaps[-1][1] = a
                else:
                    gaps.append([a, a, True])
            elif gaps:
                gaps[-1][2] = False
        if part:
            self.notes.append("%d of the %d compared trials only up to the last call before the game's side stopped" % (part, ok))
        return dict(verdict=verdict, cover=100 * len(done) // max(1, len(addrs)), trials=n, ok=ok, kinds=dict(kinds), first=first,
                    skips=skips.most_common(4), notes=self.notes + sorted(set(self.names)), gaps=[(a, b) for a, b, _ in gaps])


def place(a):
    if a < IMG_END:
        return "%#x" % a
    return "%#x+%#x" % (a & ~(HSTEP - 1), a & HSTEP - 1)


def show(v):
    f = bfloat(v)
    if STACK <= v < STACK + STACK_SIZE:
        return "stack"
    if 1e-6 < abs(f) < 1e7 and not HEAP <= v < 0x3A000000:
        return "%.9g" % f
    return "%#x" % v if v > 9 else "%d" % v


def tu_of():
    out = {}
    led = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    for rel, e in (led.get("files") or led).items():
        if isinstance(e, dict):
            for va in e.get("results") or {}:
                out[int(va, 16)] = rel.replace("\\", "/")
    return out


def job(a):
    tu, vas, opt = a
    out = []
    try:
        t = Tester(tu, opt["dir"])
    except Exception as e:  # noqa: BLE001
        return [(va, tu, dict(verdict="UNSUPPORTED", err="build: %s" % e)) for va in vas]
    for va in vas:
        try:
            f = Func(t, va, opt.get("sym"))
            f.pins, f.part = read_pins(opt.get("pin")), opt.get("part") or 0
            r = f.test(opt["trials"], opt["time"], opt["seed"])
        except Fault as e:
            r = dict(verdict="UNSUPPORTED", err=str(e))
        except Exception as e:  # noqa: BLE001
            import traceback
            r = dict(verdict="UNSUPPORTED", err="%s: %s | %s" % (type(e).__name__, e, traceback.format_exc().splitlines()[-3].strip()))
        out.append((va, tu, r))
    return out


def replay(tu, va, opt):
    t = Tester(tu, opt["dir"])
    f = Func(t, va, opt.get("sym"))
    f.pins, f.part = read_pins(opt.get("pin")), opt.get("part") or 0
    # what a trial does depends on the ones before it (learned kinds, the corpus): run them all
    st, found, sd, over, ent = f.test(opt["replay"], 200, opt["seed"], opt["replay"])
    print("seed %d, %d overrides: %s" % (sd, len(over), st))
    if st != "ok":
        return
    g, o, err = f.last
    print("entry", {k: hex(v) for k, v in ent["r"].items()}, [show(v) for v in ent["x"]][:4])
    for nm, s in (("game", g), ("ours", o)):
        print("--", nm)
        for c in s["log"]:
            print("  %#x -> %#x %s%s" % (c["site"], c["to"], {k: show(v) for k, v in c["args"].items()},
                                        " stub " + c.get("fault", "") if c.get("stub") else ""))
        if opt["trace"]:
            for a, (n, pc) in s["wr"].items():
                print("    [%s] = %s by %#x (after %d calls)" % (place(a), show(s["final"][a]), pc, n))
    print("ours:", err or "returned")
    for k, d in found[:60]:
        print(k, d)


def leave_with_parent():
    """Worker start: end this process when its parent dies. `timeout` kills only the parent; its workers stayed for ever (2026-12-25: 11 of them, 5 GB)."""
    def watch():
        multiprocessing.parent_process().join()
        os._exit(1)
    threading.Thread(target=watch, daemon=True).start()


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("va", nargs="*")
    ap.add_argument("--open")
    ap.add_argument("--trials", type=int, default=400)
    ap.add_argument("--time", type=float, default=40)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--dir")
    ap.add_argument("--pin", action="append")
    ap.add_argument("--calls", type=int, default=400)
    ap.add_argument("--part", type=int, default=0)
    ap.add_argument("--sym")
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--replay", type=int)
    ap.add_argument("--trace", action="store_true")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "difftest.tsv"))
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args(argv)
    vas = [int(v, 16) for v in a.va]
    if a.open:
        vas += [int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]+", open(a.open).read())]
    tus = tu_of()
    global MAXCALLS
    MAXCALLS = a.calls
    os.environ["B3_DIFFTEST_CALLS"] = str(a.calls)      # the worker processes read it
    opt = dict(part=a.part, pin=a.pin, dir=a.dir, trials=a.trials, time=a.time, seed=a.seed, sym=a.sym, replay=a.replay, trace=a.trace)
    if a.replay:
        return replay(tus[vas[0]], vas[0], opt)
    by = collections.defaultdict(list)
    for v in vas:
        if v not in tus:
            print("%#x: not in build/progress.json" % v)
            continue
        by[tus[v]].append(v)
    jobs = [(tu, l, opt) for tu, l in by.items()]
    res = []
    with open(a.out, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("va\ttu\tverdict\tcoverage\ttrials\tkinds\tdetail\n")
        with concurrent.futures.ProcessPoolExecutor(max(1, min(a.jobs, len(jobs))), initializer=leave_with_parent) as ex:
            for rows in ex.map(job, jobs):
                for va, tu, r in rows:
                    res.append(r["verdict"])
                    det = r.get("err") or " ; ".join("%s #%d %s" % (k, n, d) for k, l in r["first"].items() for n, d, _ in l[:3])
                    print("%#x %-42s %-11s cover %3s%% ok %s/%s %s" % (va, tu, r["verdict"], r.get("cover", "-"), r.get("ok", "-"),
                                                                      r.get("trials", "-"), r.get("kinds") or r.get("err") or ""))
                    if a.v and "first" in r:
                        for k, l in r["first"].items():
                            for n, d, _ in l:
                                print("     %-8s #%d %s" % (k, n, d))
                        for x in r["notes"]:
                            print("     note     %s" % x)
                        print("     skips    %s" % r["skips"])
                        print("     not run  %s" % " ".join("%#x-%#x" % p for p in r["gaps"][:60]))
                    fh.write("%#x\t%s\t%s\t%s\t%s/%s\t%s\t%s\n" % (va, tu, r["verdict"], r.get("cover", ""), r.get("ok", ""),
                                                                  r.get("trials", ""), r.get("kinds", ""), det.replace("\t", " ")))
                sys.stdout.flush()
    print(dict(collections.Counter(res)), "->", os.path.relpath(a.out, ROOT))
    return 0


if __name__ == "__main__":
    sys.exit(main())
