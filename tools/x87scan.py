"""(wb4) Game functions of a native port exe that do float arithmetic on the x87 (excess precision).

usage: python tools/x87scan.py [build/port/deburn3_wb4n.exe] [map] [name-substr]
  -> per function (src object, decorated name): the number of x87 arithmetic instructions (fadd / fmul / fsub / fdiv /
  fsqrt / fsin ..). VS 2022 x86 returns floats in ST0; when a float-returning helper stays out of line (CVec4::Dot at
  /O1) the caller may keep computing on the x87 at 53-bit precision and round only at the store, while the web build
  (and any non-x86 build) rounds every step to float. These are the sites where the web build can differ from the
  native one by one unit in the last place (pc-port-web.md "Race-state parity (wb4)": AI car 4 at race step 944, via
  Func_106720's `denom`). The fix belongs to the native build (force-inline the helpers there, as tools/portnoasm.py did
  for maths.h), not to one call site: the same function is inlined elsewhere and computed in SSE there.
"""
import bisect
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import portbuild  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
X87 = re.compile(r"\b(fadd|faddp|fmul|fmulp|fsub|fsubp|fsubr|fsubrp|fdiv|fdivp|fdivr|fdivrp|fsqrt|fsin|fcos|fpatan|"
                 r"fptan)\b")
GAME = ("ai__", "app__", "camera__", "cg1__", "core__", "fx__", "game__", "gamemodes__", "physics__", "race__",
        "score__", "traffic__", "vehicle__", "world__", "audio__", "hud__", "render__")


def main():
    args = sys.argv[1:]
    exe = args[0] if args else os.path.join(ROOT, "build", "port", "deburn3_wb4n.exe")
    mp = args[1] if len(args) > 1 else exe[:-4] + ".map"
    flt = args[2] if len(args) > 2 else None
    env, cl, _ = portbuild.find_vs()
    dumpbin = os.path.join(os.path.dirname(cl), "dumpbin.exe")
    syms = []
    for line in open(mp, encoding="utf-8", errors="replace"):
        m = re.match(r"\s*0001:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s+f\s+(\S+)", line)
        if m:
            syms.append((int(m.group(2), 16), m.group(1), m.group(3)))
    syms.sort()
    keys = [s[0] for s in syms]
    text = subprocess.run([dumpbin, "/disasm:nobytes", exe], env=env, capture_output=True, text=True,
                          timeout=600).stdout
    hits = {}
    for line in text.splitlines():
        m = re.match(r"\s*([0-9A-F]{8}):\s+(\S+)", line)
        if not m or not X87.search(line):
            continue
        i = bisect.bisect_right(keys, int(m.group(1), 16)) - 1
        if i < 0:
            continue
        _, name, obj = syms[i]
        if not obj.startswith(GAME) or (flt and flt not in name):
            continue
        hits.setdefault((obj, name), []).append(line.strip())
    for (obj, name), ls in sorted(hits.items(), key=lambda kv: -len(kv[1])):
        print(f"{len(ls):4d} {obj} {name}")
    print(f"{len(hits)} functions, {sum(len(v) for v in hits.values())} x87 arithmetic instructions")


if __name__ == "__main__":
    sys.exit(main())
