"""Check one-line factual claims about orig/default.xbe; prints OK/NO per claim.

usage:
  python tools/claimcheck.py claims.txt [--wide]      (use - for stdin)

claims.txt, one per line (blank lines and `#` comments skipped; arguments are shlex-split):
  call  0xA 0xB            function at A contains a direct call/jmp rel32 to B
  const 0xA 0x1234         an instruction in function A has immediate 0x1234 (as signed or unsigned 32-bit)
  ins   0xA "mov eax, 0x4d6170"   the instruction text occurs in function A (capstone syntax, case/space-insensitive;
                                  matches the whole instruction, or `*text*` for a substring)
  float 0xVA 1.5           the float at VA equals 1.5 (+-1e-4 relative)
  dword 0xVA 0x1234        the dword at VA equals the value
  str   0xVA text          the C string at VA equals / starts with / contains text (reports which as OK)
Function bounds come from build/map/functions.csv (va + size). The map's sizes are a Ghidra split that docs often
correct, so `--wide` extends each function to the next known start (config/function_starts_vtable_agent.csv too).
Each line prints `OK|NO|ERR  <claim>  [detail]`. Exit code 1 if any NO/ERR.
"""
import bisect
import csv
import os
import shlex
import struct
import sys

import capstone

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
import xbedata  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = xbedata.ROOT


class Ctx:
    def __init__(self, wide):
        self.x = Xbe(repo_paths.orig("default.xbe"))
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True
        self.size = {}
        for r in csv.DictReader(open(repo_paths.build_map("functions.csv"))):
            self.size[int(r["va"], 16)] = int(r["size"])
        starts = set(self.size)
        vc = os.path.join(ROOT, "config", "function_starts_vtable_agent.csv")
        if os.path.exists(vc):
            starts |= {int(r["va"], 16) for r in csv.DictReader(open(vc))}
        self.starts = sorted(starts)
        self.wide = wide

    def bounds(self, va):
        i = bisect.bisect_right(self.starts, va) - 1
        if i < 0 or va not in self.size and (i < 0 or self.starts[i] != va):
            raise ValueError(f"{va:#x} is not a known function start")
        end = va + self.size.get(va, 0x1000)
        if self.wide and i + 1 < len(self.starts):
            end = max(end, self.starts[i + 1])
        return va, end

    def insns(self, va):
        s, e = self.bounds(va)
        code = self.x.read_va(s, e - s)
        return list(self.md.disasm(code, s))


def norm(t):
    return " ".join(t.lower().replace(",", ", ").split()).replace(" ,", ",")


def num(s):
    return int(s, 0)


def check(c, parts):
    kind = parts[0].lower()
    if kind == "call":
        a, b = num(parts[1]), num(parts[2])
        for ins in c.insns(a):
            if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x") and int(ins.op_str, 16) == b:
                return True, f"{ins.mnemonic} at {ins.address:#x}"
        return False, "no direct call/jmp to target"
    if kind == "const":
        a, v = num(parts[1]), num(parts[2])
        for ins in c.insns(a):
            for op in ins.operands:
                if op.type == capstone.x86.X86_OP_IMM and (op.imm & 0xFFFFFFFF) == (v & 0xFFFFFFFF):
                    return True, f"{ins.mnemonic} {ins.op_str} at {ins.address:#x}"
        return False, "no instruction with that immediate"
    if kind == "ins":
        a = num(parts[1])
        want = norm(" ".join(parts[2:]))
        sub = want.startswith("*") and want.endswith("*") and len(want) > 2
        want = want.strip("*") if sub else want
        for ins in c.insns(a):
            t = norm(f"{ins.mnemonic} {ins.op_str}")
            if t == want or (sub and want in t):
                return True, f"at {ins.address:#x}"
        return False, "instruction text not found"
    if kind in ("float", "dword"):
        va = num(parts[1])
        b, sec = xbedata.read(c.x, va, 4)
        if kind == "float":
            got, want = struct.unpack("<f", b)[0], float(parts[2])
            return abs(got - want) <= 1e-4 * max(1.0, abs(want)), f"found {got!r} in {sec}"
        got = struct.unpack("<I", b)[0]
        return got == (num(parts[2]) & 0xFFFFFFFF), f"found {got:#x} in {sec}"
    if kind == "str":
        va = num(parts[1])
        want = " ".join(parts[2:])
        b, sec = xbedata.read(c.x, va, 512)
        end = b.find(b"\0")
        got = b[:end if end >= 0 else len(b)].decode("latin1")
        if got == want:
            return True, "exact"
        if got.startswith(want):
            return True, f"prefix of {got!r}"
        if want in got:
            return True, f"substring of {got!r}"
        return False, f"found {got!r} in {sec}"
    raise ValueError(f"unknown claim kind {kind!r}")


def main():
    args = [a for a in sys.argv[1:] if a != "--wide"]
    if not args or args[0] in ("-h", "--help"):
        print(__doc__)
        return 0
    c = Ctx("--wide" in sys.argv)
    src = sys.stdin if args[0] == "-" else open(args[0], encoding="utf-8")
    bad = 0
    for line in src:
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        try:
            ok, detail = check(c, shlex.split(line))
            tag = "OK " if ok else "NO "
        except (ValueError, IndexError, SystemExit) as e:
            ok, tag, detail = False, "ERR", str(e) or type(e).__name__
        bad += not ok
        print(f"{tag} {line}  [{detail}]")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
