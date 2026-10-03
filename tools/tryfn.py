"""Build one function's TU in the harness and show only that function's diff.

usage: python tools/tryfn.py <va> [<va> ...] [--src FILE] [--quiet]

Finds the src/ file annotated `// FUNCTION: <va>`, its harness driver and stand-ins (harness/<tu>.drv.cpp and
harness/<tu>.*.cpp, as progress.py does), runs tools/harness.py with the project flags, and prints the full diff
only for the requested functions (the rest of the TU gets one status line each). --quiet prints status lines only.
Replaces the per-agent wrapper scripts (blk.py, show.py, sm.py) seen in every batch transcript.
Exit 0 when all requested functions match.
"""
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"


def find_src(va):
    rx = re.compile(r"//\s*FUNCTION:\s*0x0*%x\b" % va, re.I)
    for p in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        if os.path.basename(p).startswith("_variant_"):
            continue
        if rx.search(open(p, encoding="utf-8", errors="replace").read()):
            return p
    sys.exit(f"no src file annotates FUNCTION {va:#x}")


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    src = sys.argv[sys.argv.index("--src") + 1] if "--src" in sys.argv else None
    if src:
        args.remove(src)
    vas = [int(a, 16) for a in args]
    if not vas:
        sys.exit(__doc__)
    src = os.path.abspath(src) if src else find_src(vas[0])
    rel = os.path.relpath(src, os.path.join(ROOT, "src"))
    base = os.path.join(ROOT, "harness", os.path.splitext(rel)[0])
    cases = [src, base + ".drv.cpp"] + sorted(glob.glob(base + ".*.cpp"))
    cases = [c for i, c in enumerate(cases) if os.path.exists(c) and c not in cases[:i]]
    cmd = [sys.executable, os.path.join(ROOT, "tools", "harness.py")] + cases + ["--flags", FLAGS]
    if "--quiet" not in sys.argv:
        cmd += ["--show"] + sum((["--only", f"{v:#x}"] for v in vas), [])
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)
    out = (r.stdout + r.stderr).splitlines()
    print(f"[{os.path.relpath(src, ROOT)} + {len(cases) - 1} harness file(s)]")
    print("\n".join(l for l in out if not l.startswith("flags:")))
    ok = all(any(re.match(r"\s*0x0*%x\b.*MATCH" % v, l, re.I) for l in out) for v in vas)
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
