"""PC port: the REFERENCE evaluator of the XBE's .CRT$XCU dynamic initialisers (docs/research/pc-port.md "Port data",
"XCU at run time (xcu1)").

Since xcu1 the port evaluates the initialisers itself at start-up (port/platform/xcueval.cpp, from the loaded
default.xbe) and the build carries no values. This tool stays as the check: it writes build/xcu_ref/ only (portdata_xcu.cpp
for tools/portdatacheck.py, xcu_ref.bin for `B3_XCU_CHECK=build/xcu_ref/xcu_ref.bin deburn3.exe`), and
`--check-against DUMP` compares a runtime dump (`B3_XCU_DUMP=DUMP deburn3.exe`) with its own table.

usage: python tools/portxcu.py [--xbe orig/default.xbe] [--out build/xcu_ref] [-v] [--check VA ..] [--check-against DUMP]

The table 0x3B2390.. holds ~14,000 initialiser pointers. Almost all are constant float expressions VC 7.1 computes
at run time (`movss xmm0,[a]; subss xmm0,[b]; movss [g],xmm0; ret`); a few call constructors. This tool walks the
table in order and runs each initialiser on a small interpreter over the XBE's data (a write overlay, so later
initialisers read earlier results): SSE scalar float ops with exact IEEE float32 semantics (numpy float32, round
to nearest, no x87 excess precision), integer moves, the stack frame of the aligned ones. An initialiser that
calls or jumps to other code is a constructor: it becomes an ordered marker that port/platform/xcu.cpp runs with
the port's compiled constructor. An instruction the interpreter does not know is reported (the initialiser's shape
and address) and the initialiser is left out: never guessed.

Output: build/port/data/portdata_xcu.cpp (never committed: the values are computed from the user's XBE):
`g_portXcuWrites[]` = {address, value, size} in table order; size 0 = a constructor marker (address = the
initialiser's own VA). --check VA prints the value the replay leaves at VA (float and hex).
"""
import argparse
import collections
import os
import struct
import sys

import capstone
from capstone import x86 as X
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TABLE = (0x3B2390, 0x3BFDB0)
STACK_TOP = 0x7FF00000


class Unknown(Exception):
    pass


class Xbe:
    def __init__(self, path):
        self.d = open(path, "rb").read()
        base = struct.unpack_from("<I", self.d, 0x104)[0]
        n = struct.unpack_from("<I", self.d, 0x11C)[0]
        hdr = struct.unpack_from("<I", self.d, 0x120)[0] - base
        self.secs = []
        for i in range(n):
            _fl, va, vsz, raw, rsz = struct.unpack_from("<IIIII", self.d, hdr + i * 56)
            self.secs.append((va, vsz, raw, rsz))

    def byte(self, va):
        for sva, vsz, raw, rsz in self.secs:
            if sva <= va < sva + vsz:
                return self.d[raw + va - sva] if va - sva < rsz else 0
        raise Unknown(f"read outside the image {va:#x}")

    def read(self, va, n):
        for sva, vsz, raw, rsz in self.secs:
            if sva <= va and va + n <= sva + rsz:
                return self.d[raw + va - sva:raw + va - sva + n]
        return bytes(self.byte(va + i) for i in range(n))


GPR = {X.X86_REG_EAX: "eax", X.X86_REG_ECX: "ecx", X.X86_REG_EDX: "edx", X.X86_REG_EBX: "ebx",
       X.X86_REG_ESP: "esp", X.X86_REG_EBP: "ebp", X.X86_REG_ESI: "esi", X.X86_REG_EDI: "edi"}
XMM = {getattr(X, f"X86_REG_XMM{i}"): i for i in range(8)}
# partial registers: (full register, shift, mask)
PART = {}
for _n in "abcd":
    PART[getattr(X, f"X86_REG_{_n.upper()}L")] = (f"e{_n}x", 0, 0xFF)
    PART[getattr(X, f"X86_REG_{_n.upper()}H")] = (f"e{_n}x", 8, 0xFF)
    PART[getattr(X, f"X86_REG_{_n.upper()}X")] = (f"e{_n}x", 0, 0xFFFF)
for _n in ("si", "di", "bp", "sp"):
    PART[getattr(X, f"X86_REG_{_n.upper()}")] = (f"e{_n}", 0, 0xFFFF)
CODE = (0x11000, 0x2CC000)
IDENT = (0x2CC000, 0x76C000)
PTR = 0x100          # size flag: a 32-bit pointer the replay translates (port/platform/xcu.cpp)


def f32(u):
    return np.frombuffer(struct.pack("<I", u), dtype=np.float32)[0]


def u32(f):
    return struct.unpack("<I", np.float32(f).tobytes())[0]


class Machine:
    def __init__(self, xbe):
        self.xbe = xbe
        self.mem = {}                 # byte overlay: initialiser writes (globals) and the stack

    def rb(self, va):
        return self.mem[va] if va in self.mem else self.xbe.byte(va)

    def load(self, va, n):
        if not any((va + i) in self.mem for i in range(n)):
            return int.from_bytes(self.xbe.read(va, n), "little")
        return int.from_bytes(bytes(self.rb(va + i) for i in range(n)), "little")

    def store(self, va, n, v, writes):
        for i in range(n):
            self.mem[va + i] = (v >> (8 * i)) & 0xFF
        if va < STACK_TOP - 0x100000:
            writes.append((va, n, v & ((1 << (8 * n)) - 1)))

    def run(self, md, fn):
        """Interpret the initialiser at fn; returns [(address, size, value)] of its global writes."""
        r = dict(eax=0, ecx=0, edx=0, ebx=0, esi=0, edi=0, ebp=0, esp=STACK_TOP)
        xmm = [[0, 0, 0, 0] for _ in range(8)]
        writes = []
        pc = fn
        for _step in range(4000):
            ins = next(md.disasm(self.xbe.read(pc, 16), pc), None)
            if ins is None:
                raise Unknown(f"undecodable at {pc:#x}")
            ops = ins.operands
            mn = ins.mnemonic

            def addr(op):
                m = op.mem
                if m.segment != 0:
                    raise Unknown("segment")
                a = m.disp
                if m.base:
                    a += r[GPR[m.base]]
                if m.index:
                    a += r[GPR[m.index]] * m.scale
                return a & 0xFFFFFFFF

            def gval(op):
                if op.type == X.X86_OP_REG:
                    if op.reg in GPR:
                        return r[GPR[op.reg]]
                    if op.reg in PART:
                        full, sh, mask = PART[op.reg]
                        return (r[full] >> sh) & mask
                    raise Unknown(f"register {mn} {ins.op_str}")
                if op.type == X.X86_OP_IMM:
                    return op.imm & ((1 << (8 * op.size)) - 1)
                return self.load(addr(op), op.size)

            def gset(op, v):
                v &= 0xFFFFFFFF
                if op.type == X.X86_OP_REG:
                    if op.reg in GPR:
                        r[GPR[op.reg]] = v
                    elif op.reg in PART:
                        full, sh, mask = PART[op.reg]
                        r[full] = (r[full] & ~(mask << sh) & 0xFFFFFFFF) | ((v & mask) << sh)
                    else:
                        raise Unknown(f"register {mn} {ins.op_str}")
                else:
                    a_ = addr(op)
                    self.store(a_, op.size, v, writes)
                    if op.size == 4 and (CODE[0] <= v < IDENT[1]) and writes and writes[-1][0] == a_:
                        writes[-1] = (a_, 4 | PTR, v)     # an address stored as an integer: translate

            def xs(op):        # scalar float32 source
                if op.type == X.X86_OP_REG:
                    return xmm[XMM[op.reg]][0]
                return self.load(addr(op), 4)

            if mn == "ret":
                if r["esp"] != STACK_TOP:
                    raise Unknown("unbalanced stack at ret")
                return writes
            elif mn == "movss":
                d, s = ops
                if d.type == X.X86_OP_REG and s.type == X.X86_OP_MEM:
                    xmm[XMM[d.reg]] = [self.load(addr(s), 4), 0, 0, 0]
                elif d.type == X.X86_OP_REG:
                    xmm[XMM[d.reg]][0] = xmm[XMM[s.reg]][0]
                else:
                    self.store(addr(d), 4, xmm[XMM[s.reg]][0], writes)
            elif mn in ("movaps", "movups"):
                d, s = ops
                if d.type == X.X86_OP_REG and s.type == X.X86_OP_REG:
                    xmm[XMM[d.reg]] = list(xmm[XMM[s.reg]])
                elif d.type == X.X86_OP_REG:
                    a = addr(s)
                    xmm[XMM[d.reg]] = [self.load(a + 4 * i, 4) for i in range(4)]
                else:
                    a = addr(d)
                    for i in range(4):
                        self.store(a + 4 * i, 4, xmm[XMM[s.reg]][i], writes)
            elif mn in ("addss", "subss", "mulss", "divss", "minss", "maxss"):
                d, s = ops
                a, b = f32(xmm[XMM[d.reg]][0]), f32(xs(s))
                with np.errstate(all="ignore"):
                    if mn == "addss":
                        v = a + b
                    elif mn == "subss":
                        v = a - b
                    elif mn == "mulss":
                        v = a * b
                    elif mn == "divss":
                        v = a / b
                    elif mn == "minss":
                        v = a if a < b else b        # SSE: the second operand unless a < b
                    else:
                        v = a if a > b else b
                xmm[XMM[d.reg]][0] = u32(np.float32(v))
            elif mn in ("addps", "subps", "mulps", "divps", "shufps"):
                d, s = ops[0], ops[1]
                if s.type == X.X86_OP_REG:
                    src = xmm[XMM[s.reg]]
                else:
                    a_ = addr(s)
                    src = [self.load(a_ + 4 * i, 4) for i in range(4)]
                dst = xmm[XMM[d.reg]]
                if mn == "shufps":
                    k = ops[2].imm
                    xmm[XMM[d.reg]] = [dst[k & 3], dst[(k >> 2) & 3], src[(k >> 4) & 3], src[(k >> 6) & 3]]
                else:
                    res = []
                    with np.errstate(all="ignore"):
                        for i in range(4):
                            x, y = f32(dst[i]), f32(src[i])
                            res.append(u32({"addps": x + y, "subps": x - y, "mulps": x * y, "divps": x / y}[mn]))
                    xmm[XMM[d.reg]] = res
            elif mn == "sqrtss":
                d, s = ops
                with np.errstate(all="ignore"):
                    xmm[XMM[d.reg]][0] = u32(np.sqrt(f32(xs(s))))
            elif mn in ("xorps", "andps", "orps", "andnps"):
                d, s = ops
                if s.type == X.X86_OP_REG:
                    src = xmm[XMM[s.reg]]
                else:
                    a = addr(s)
                    src = [self.load(a + 4 * i, 4) for i in range(4)]
                dst = xmm[XMM[d.reg]]
                fn_ = {"xorps": lambda x, y: x ^ y, "andps": lambda x, y: x & y, "orps": lambda x, y: x | y,
                       "andnps": lambda x, y: (~x & 0xFFFFFFFF) & y}[mn]
                xmm[XMM[d.reg]] = [fn_(dst[i], src[i]) for i in range(4)]
            elif mn == "cvtsi2ss":
                d, s = ops
                v = gval(s)
                if v & 0x80000000:
                    v -= 1 << 32
                xmm[XMM[d.reg]][0] = u32(np.float32(v))
            elif mn == "mov":
                d, s = ops
                gset(d, gval(s))
            elif mn == "lea":
                d, s = ops
                r[GPR[d.reg]] = addr(s)
            elif mn == "push":
                v = gval(ops[0])
                r["esp"] = (r["esp"] - 4) & 0xFFFFFFFF
                self.store(r["esp"], 4, v, writes)
            elif mn == "pop":
                v = self.load(r["esp"], 4)
                r["esp"] = (r["esp"] + 4) & 0xFFFFFFFF
                gset(ops[0], v)
            elif mn in ("and", "sub", "add", "or", "xor") and ops[0].type == X.X86_OP_REG:
                a, b = gval(ops[0]), gval(ops[1])
                v = {"and": a & b, "sub": a - b, "add": a + b, "or": a | b, "xor": a ^ b}[mn]
                gset(ops[0], v)
            elif mn == "leave":
                r["esp"] = r["ebp"]
                r["ebp"] = self.load(r["esp"], 4)
                r["esp"] += 4
            elif mn in ("nop",):
                pass
            else:
                raise Unknown(f"{mn} {ins.op_str}")
            pc += ins.size
        raise Unknown("no ret")


def is_ctor(md, xbe, fn):
    """True if the initialiser calls or jumps out of itself (a constructor wrapper)."""
    pc = fn
    for ins in md.disasm(xbe.read(fn, 0x800), fn):
        if ins.mnemonic in ("call", "jmp"):
            return True
        if ins.mnemonic == "ret":
            return False
    return False


# Constructor wrappers whose constructor only stores member vtables (`mov eax,this; jmp ctor`, the ctor a run of
# `mov dword [eax+d],vtable`). The port's compiled constructor gives the members the compiler's vtables, whose slots
# follow the matched source's placeholder names, not the game's slot order (C_vt_003ABE4C's update at 0x6FDA0 is
# slot 0 in the XBE but named Slot1 in src/, so the compiled vtable's slot 0 trapped at the end of a race). After the
# marker the replay therefore stores the XBE's own vtables, whose slots the start-up already redirected to the port's
# functions (tools/portcode.py), as the MVP link did (src/frontend/screenmgr.cpp B3_MVP s_screenVts).
VTABLE_CTORS = {
    0x26AED0,   # g_screenMgr 0x559390: CScreenMgr::CScreenMgr 0x63B80 (99 member vtables)
}


def vtable_stores(md, xbe, wrapper):
    """[(address, size, value)]: the vtable stores of a VTABLE_CTORS constructor, read from the XBE's code."""
    this = ctor = None
    for ins in md.disasm(xbe.read(wrapper, 0x40), wrapper):
        if ins.mnemonic == "mov" and ins.operands[0].type == capstone.x86.X86_OP_REG and \
                ins.operands[1].type == capstone.x86.X86_OP_IMM and ins.reg_name(ins.operands[0].reg) == "eax":
            this = ins.operands[1].imm
        elif ins.mnemonic in ("jmp", "call") and ins.operands[0].type == capstone.x86.X86_OP_IMM:
            ctor = ins.operands[0].imm
            break
    if this is None or ctor is None:
        raise SystemExit(f"portxcu: vtable constructor wrapper {wrapper:#x} has an unexpected shape")
    out = []
    regs = {}                                    # a vtable shared by several members goes through a register
    for ins in md.disasm(xbe.read(ctor, 0x1000), ctor):
        if ins.mnemonic == "ret":
            return out
        ops = ins.operands
        if ins.mnemonic == "mov" and len(ops) == 2 and ops[0].type == capstone.x86.X86_OP_REG and \
                ops[1].type == capstone.x86.X86_OP_IMM and ins.reg_name(ops[0].reg) != "eax":
            regs[ins.reg_name(ops[0].reg)] = ops[1].imm & 0xFFFFFFFF
            continue
        if ins.mnemonic == "mov" and len(ops) == 2 and ops[0].type == capstone.x86.X86_OP_MEM and \
                ops[0].size == 4 and ins.reg_name(ops[0].mem.base) == "eax" and ops[0].mem.index == 0:
            if ops[1].type == capstone.x86.X86_OP_IMM:
                out.append((this + ops[0].mem.disp, 4 | PTR, ops[1].imm & 0xFFFFFFFF))
                continue
            if ops[1].type == capstone.x86.X86_OP_REG and ins.reg_name(ops[1].reg) in regs:
                out.append((this + ops[0].mem.disp, 4 | PTR, regs[ins.reg_name(ops[1].reg)]))
                continue
        raise SystemExit(f"portxcu: constructor {ctor:#x} is not a vtable-store run at {ins.address:#x}: "
                         f"{ins.mnemonic} {ins.op_str}")
    raise SystemExit(f"portxcu: constructor {ctor:#x} has no ret")


def shape(md, xbe, fn):
    out = []
    for ins in md.disasm(xbe.read(fn, 0x400), fn):
        out.append(ins.mnemonic)
        if ins.mnemonic == "ret" or len(out) > 40:
            break
    return " ".join(out)


def write_ref(path, out):
    """Little-endian {addr, value, size} dwords, the format of the port's B3_XCU_DUMP / B3_XCU_CHECK files."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as fh:
        for ad, sz, v in out:
            fh.write(struct.pack("<III", ad, v, sz))


def check_against(path, out):
    """Compare this evaluator's table with a runtime dump (deburn3 with B3_XCU_DUMP=<file>), entry by entry."""
    d = open(path, "rb").read()
    rt = [struct.unpack_from("<III", d, i) for i in range(0, len(d) - 11, 12)]
    mine = [(ad, v, sz) for ad, sz, v in out]
    diffs = [(i, a, b) for i, (a, b) in enumerate(zip(rt, mine)) if a != b]
    print(f"portxcu: check against {path}: {len(rt)} runtime entries, {len(mine)} build-time entries, "
          f"{len(diffs) + abs(len(rt) - len(mine))} differences")
    for i, a, b in diffs[:10]:
        print(f"  entry {i}: runtime {tuple(hex(x) for x in a)} build-time {tuple(hex(x) for x in b)}")
    return 1 if diffs or len(rt) != len(mine) else 0


def main():
    ap = argparse.ArgumentParser()
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import repo_paths                            # orig/ of the main checkout from a worktree too
    ap.add_argument("--xbe", default=repo_paths.orig("default.xbe"))
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "xcu_ref"))
    ap.add_argument("--check-against", metavar="DUMP", help="a deburn3 B3_XCU_DUMP file: compare entry by entry")
    ap.add_argument("--check", nargs="*", default=[])
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()
    xbe = Xbe(a.xbe)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    m = Machine(xbe)
    out = []                                     # (addr, size, value) / (fn, 0, slot)
    n = ctors = 0
    unknown = collections.Counter()
    unknown_ex = {}
    for slot in range(TABLE[0], TABLE[1], 4):
        fn = struct.unpack("<I", xbe.read(slot, 4))[0]
        if not fn:
            continue
        n += 1
        if is_ctor(md, xbe, fn):
            out.append((fn, 0, slot))
            ctors += 1
            if fn in VTABLE_CTORS and os.environ.get("B3_XCU_VTABLES", "1") != "0":   # 0: A/B test without
                out.extend(vtable_stores(md, xbe, fn))
            continue
        try:
            w = m.run(md, fn)
        except Unknown as e:
            # roll back nothing: the machine's overlay may hold a partial write; report
            k = shape(md, xbe, fn)
            unknown[str(e).split(" ")[0]] += 1
            unknown_ex.setdefault(str(e).split(" ")[0], (fn, str(e), k))
            continue
        out.extend(w)
    write_ref(os.path.join(a.out, "xcu_ref.bin"), out)
    if a.check_against:
        rc = check_against(a.check_against, out)
        if rc:
            return rc
    lines = ["// tools/portxcu.py: the XBE's .CRT$XCU initialisers evaluated at build time (the REFERENCE for the run-time",
             "// evaluator port/platform/xcueval.cpp; generated from the user's default.xbe; build/xcu_ref only, never",
             "// committed, never linked). size 0 = a constructor marker (address = the initialiser).",
             "struct PortXcuWrite { unsigned addr; unsigned value; unsigned size; };",
             f"extern \"C\" const unsigned g_portXcuWriteCount = {len(out)};",
             "extern \"C\" const PortXcuWrite g_portXcuWrites[] = {"]
    for ad, sz, v in out:
        lines.append(f"    {{{ad:#x}u, {v:#x}u, {sz}}},")
    lines += ["    {0u, 0u, 0}", "};"]
    os.makedirs(a.out, exist_ok=True)
    with open(os.path.join(a.out, "portdata_xcu.cpp"), "w") as fh:
        fh.write("\n".join(lines) + "\n")
    nw = sum(1 for o in out if o[1])
    print(f"portxcu: {n} initialisers: {n - ctors - sum(unknown.values())} evaluated ({nw} writes), {ctors} "
          f"constructor markers, {sum(unknown.values())} unknown" +
          ("".join(f"\n  unknown {k}: {c}, e.g. {e[0]:#x} ({e[1]}): {e[2]}" for k, (c, e) in
                   ((k, (c, unknown_ex[k])) for k, c in unknown.items()))))
    if a.v:
        for ad, sz, v in out:
            if sz == 0:
                print(f"  ctor marker: initialiser {ad:#x} (slot {v:#x})")
    for c in a.check:
        va = int(c, 16)
        v = m.load(va, 4)
        print(f"  {va:#x}: {v:#010x} = {float(f32(v))!r}")
    return 1 if unknown else 0


if __name__ == "__main__":
    sys.exit(main())
