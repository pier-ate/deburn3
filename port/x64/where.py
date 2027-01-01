"""Names the code addresses in a 64-bit run's log (crash reports of port/x64/port_host.cc) by the exe's map.

usage: python port/x64/where.py LOG_OR_ADDRESS .. [--code N] [--map FILE]     --code: also N instructions before the first address
For a player's report: save its text as a file, and give the .map from that release's deburn3-<version>-map.zip with --map.
"""
import bisect
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EXE = os.path.join(ROOT, "build", "port64", "deburn3_x64.exe")
OBJDUMP = os.path.join(ROOT, "build", "port64", "toolchain", "bin", "llvm-objdump.exe")      # toolchain.py


def symbols(path=EXE[:-4] + ".map"):
    out = []
    with open(path,encoding="latin-1") as f:
        for line in f:
            m = re.match(r" ?[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{16})\s+(?:f |i |  )*\s*(\S*)", line)
            if m:
                out.append((int(m.group(2), 16), m.group(1), m.group(3)))
    return sorted(out)


def name(syms, va):
    i = bisect.bisect(syms, (va, "\xff")) - 1
    if i < 0 or va - syms[i][0] > 0x40000:
        return None
    return f"{syms[i][1]} +{va - syms[i][0]:#x}  ({syms[i][2].replace('.obj', '')})"


def report(text, syms=None):
    """the lines of a log that hold code addresses, with names"""
    syms = syms or symbols()
    out = []
    for m in re.finditer(r"CRASH: [^\n]*|TRAP: [^\n]*|  call stack:([^\n]*)|HANG[^\n]*", text):
        if m.group(1) is None:
            out.append(m.group(0).strip()[:200])
        else:
            out += [f"    {a:>8} {name(syms, int(a, 16)) or '(outside)'}" for a in m.group(1).split()]
    return "\n".join(out)


def main():
    args, code = sys.argv[1:], 0
    if "--code" in args:
        i = args.index("--code")
        code = int(args[i + 1])
        del args[i:i + 2]
    syms = None
    if "--map" in args:
        i = args.index("--map")
        syms = symbols(args[i + 1])
        del args[i:i + 2]
    syms = syms or symbols()
    for a in args:
        if os.path.exists(a):
            text = open(a, encoding="latin-1").read()
            print(report(text, syms))
            m = re.search(r"CRASH: exception \S+ at 0*([0-9A-F]+)", text)
            first = int(m.group(1), 16) if m else 0
            r = re.search(r"rax=.*", text)
            print("  " + r.group(0) if r else "")
        else:
            first = int(a, 16)
            print(f"{first:#x} {name(syms, first)}")
        if code and first:
            start = syms[bisect.bisect(syms, (first, "\xff")) - 1][0]
            r = subprocess.run([OBJDUMP, "-d", "--no-show-raw-insn", f"--start-address={start:#x}", f"--stop-address={first + 24:#x}", EXE],
                               capture_output=True, text=True, timeout=60)
            print("\n".join(r.stdout.splitlines()[-code - 3:]))


if __name__ == "__main__":
    main()
