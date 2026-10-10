"""NONMATCHING functions whose note names another function that now MATCHES: worth a retry (the blocker may be gone).

usage: python tools/nmdeps.py [--all]     # --all: also list notes whose named functions are still not matching

A NONMATCHING note often blames a callee ("the callee AILaneRight2 0x1744F0 is NONMATCHING", "needs the real
stand-in of 0x..."). When that callee later matches (its real source can then replace a stand-in, or LTCG now
inlines/compiles it as the game did), the caller is a cheap retry. Reads src/**/*.cpp annotations and
build/progress.json (run tools/progress.py first). Output: one line per candidate, most named-and-matched first.
"""
import glob
import json
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def main():
    led = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    status = {}
    for e in led.values():
        for va, v in (e.get("results") or {}).items():
            status[int(va, 16)] = v
    rows = []
    for path in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        text = open(path, encoding="utf-8", errors="replace").read()
        rel = os.path.relpath(path, ROOT).replace("\\", "/")
        heads = list(re.finditer(r"^//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)", text, re.M))
        for i, m in enumerate(heads):
            va = int(m.group(1), 16)
            if status.get(va) == "MATCH":
                continue
            # the annotation block: the FUNCTION line and the comment lines right after it
            block = []
            for line in text[m.start():].splitlines()[:40]:
                if not line.lstrip().startswith("//"):
                    break
                block.append(line)
            note = "\n".join(block)
            if "NONMATCHING" not in note:
                continue
            named = {int(x, 16) for x in re.findall(r"\b0x0*([0-9a-fA-F]{5,6})\b", note)} - {va}
            named = {n for n in named if 0x11000 <= n < 0x2CC200 and n in status}
            if not named:
                continue
            matched = sorted(n for n in named if status[n] == "MATCH")
            if matched or "--all" in sys.argv:
                rows.append((len(matched), va, rel, matched, sorted(named - set(matched))))
    rows.sort(key=lambda r: (-r[0], r[1]))
    for n, va, rel, matched, other in rows:
        print(f"{va:#08x} {rel}  now matching: {' '.join(f'{x:#x}' for x in matched) or '-'}"
              f"{'  still not: ' + ' '.join(f'{x:#x}' for x in other) if other else ''}")
    print(f"{len(rows)} candidates", file=sys.stderr)


if __name__ == "__main__":
    main()
