"""Work queue of game functions nobody has attempted yet, sized for model tiering.

usage: python tools/workqueue.py [--max-size N] [--min-size N] [--filter SUBSTR] [--by-tu] [--csv OUT]

A function counts as attempted if any src/**/*.cpp has a `// FUNCTION: 0x<va>` annotation for it
(matching or NONMATCHING). Sizes come from the vetted start list (config/function_starts_vtable_agent.csv
via harness.original_function_starts): each function runs to the next start, with trailing int3
padding trimmed. Each function is placed in its TU by the address ranges in config/tu_split.csv.
Only the game range (0x11000-0x1CF05E) is listed.

Tiers (see PROGRESS.md 4a): small functions (default under 0x100 bytes) go to the Sonnet tier, the
rest to the Opus tier.
"""
import argparse
import bisect
import collections
import csv
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
import harness  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = harness.ROOT
GAME = (0x11000, 0x1CF05E)


def attempted():
    out = {}
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        # DISABLED-FUNCTION: an attempt kept out of the build because enabling it costs a matching neighbour
        # (w01, 2026-10-31: the last three "unattempted" functions were all of this kind)
        for m in re.finditer(r"//\s*(DISABLED-)?FUNCTION:\s*0x([0-9a-fA-F]+)([^\n]*)", open(f, encoding="utf-8", errors="replace").read()):
            out[int(m.group(2), 16)] = not m.group(1) and "NONMATCHING" not in m.group(3)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--max-size", type=lambda s: int(s, 0), default=None)
    ap.add_argument("--min-size", type=lambda s: int(s, 0), default=0)
    ap.add_argument("--filter", default="")
    ap.add_argument("--by-tu", action="store_true", help="summarise per TU instead of listing functions")
    ap.add_argument("--csv")
    a = ap.parse_args()

    x = Xbe(repo_paths.orig("default.xbe"))
    starts = [s for s in harness.original_function_starts() if GAME[0] <= s < GAME[1]] + [GAME[1]]
    tus = sorted((int(r["start_va"], 16), int(r["end_va"], 16), r["provisional_path"])
                 for r in csv.DictReader(open(os.path.join(ROOT, "config", "tu_split.csv"), encoding="utf-8")))
    tu_starts = [t[0] for t in tus]
    names = {int(r["address"], 16): r["name"]
             for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8"))}
    done = attempted()

    rows = []
    for s, e in zip(starts, starts[1:]):
        if s in done:
            continue
        b = x.read_va(s, e - s)
        size = len(b.rstrip(b"\xcc"))
        if size == 0:
            continue
        i = bisect.bisect_right(tu_starts, s) - 1
        tu = tus[i][2] if i >= 0 and s < tus[i][1] else "?"
        if a.filter not in tu or size < a.min_size or (a.max_size is not None and size >= a.max_size):
            continue
        rows.append((tu, s, size, names.get(s, "")))

    if a.csv:
        with open(a.csv, "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["tu", "va", "size", "name"])
            w.writerows((t, f"0x{s:08X}", n, nm) for t, s, n, nm in rows)
    if a.by_tu:
        agg = collections.defaultdict(lambda: [0, 0])
        for t, _, n, _ in rows:
            agg[t][0] += 1
            agg[t][1] += n
        for t, (c, n) in sorted(agg.items()):
            print(f"{t:60} {c:4} fns {n:7} bytes")
    elif not a.csv:
        for t, s, n, nm in sorted(rows, key=lambda r: r[2]):
            print(f"0x{s:08X} {n:6} {t} {nm}")
    small = sum(1 for r in rows if r[2] < 0x100)
    print(f"\nunattempted: {len(rows)} functions, {sum(r[2] for r in rows)} bytes "
          f"({small} under 0x100 bytes); attempted so far: {len(done)}", file=sys.stderr)


if __name__ == "__main__":
    main()
