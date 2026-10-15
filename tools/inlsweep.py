"""(esc27: prefer `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"`, the game's own thresholds; ltcg-matching.md
"Inliner thresholds". This sweep only moves -inlT.)
Sweep the LTCG inliner budget (`/d2:-inlT<n>`) for one function's TU (esc9).

usage: python tools/inlsweep.py 0x<va> [--t def,80,70,65,60,55,50]

The game's whole program exhausts VC7.1's global inlining budget, so a mid-size `inline` function is called
out of line at low-priority call sites (outside loops) and expanded at high-priority ones (inside loops);
a small harness never runs out and expands every site (ltcg-matching.md "Inlining budget"). Lowering the
link-time budget with `/d2:-inlT<n>` reproduces the game's cut-off. For each budget this prints the TU's
matched count, the diff-line count of the requested function and the functions that do not match.
Pick the highest budget that turns the game's out-of-line calls into calls without losing a TU match,
then put `// HARNESS-LINK: /d2:-inlT<n>` in the driver (tools/harness.py reads it from any case file).
"""
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    va = sys.argv[1]
    ts = sys.argv[sys.argv.index("--t") + 1].split(",") if "--t" in sys.argv else \
        ["def", "80", "70", "65", "60", "55", "50"]
    for t in ts:
        env = dict(os.environ, HARNESS_LINKFLAGS="" if t == "def" else f"/d2:-inlT{t}")
        r = subprocess.run([sys.executable, os.path.join(ROOT, "tools", "tryfn.py"), va], capture_output=True,
                           text=True, env=env, cwd=ROOT)
        out = r.stdout + r.stderr
        status = re.findall(r"(0x[0-9a-f]{8}) \S+: (MATCH|differs)", out)
        total = re.findall(r"\d+/\d+ matched", out)
        miss = ",".join(a for a, s in status if s != "MATCH")
        print(f"T={t:>3}  {total[-1] if total else 'build failed'}  target diff lines={sum(l.startswith('    !') for l in out.splitlines())}  "
              f"not matching: {miss}", flush=True)


if __name__ == "__main__":
    main()
