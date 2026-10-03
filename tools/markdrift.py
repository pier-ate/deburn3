"""Mark drifted functions NONMATCHING in src/ (annotated as matching, but the harness says they differ).

usage: python tools/markdrift.py [--log build/progress_full.log] [--skip TU-substring ...] [--dry]

Reads the DRIFT lines from a tools/progress.py run and appends a NONMATCHING note to each function's
`// FUNCTION:` line, so the annotations agree with the harness again. Run tools/driftbisect.py first if you
need to know whether a drift is a regression (fix the cause) or an annotation that never held (mark it).
"""
import argparse
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
NOTE = "NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py)"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--log", default=os.path.join(ROOT, "build", "progress_full.log"))
    ap.add_argument("--skip", nargs="*", default=[])
    ap.add_argument("--dry", action="store_true")
    a = ap.parse_args()
    todo = {}
    for l in open(a.log, encoding="utf-8", errors="replace"):
        m = re.match(r"DRIFT (\S+) (0x[0-9a-f]+): .*harness says differs", l)
        if m and not any(s in m.group(1).replace("\\", "/") for s in a.skip):
            todo.setdefault(m.group(1).replace("\\", "/"), []).append(int(m.group(2), 16))
    n = 0
    for tu, vas in sorted(todo.items()):
        p = os.path.join(ROOT, "src", tu)
        lines = open(p, encoding="utf-8", newline="").read().split("\n")
        for i, l in enumerate(lines):
            m = re.match(r"(\s*//\s*FUNCTION:\s*(0x[0-9a-fA-F]+))(.*?)(\r?)$", l)
            if m and int(m.group(2), 16) in vas and "NONMATCHING" not in l:
                lines[i] = f"{m.group(1)}{m.group(3)} ({NOTE}){m.group(4)}"
                n += 1
        if not a.dry:
            open(p, "w", encoding="utf-8", newline="").write("\n".join(lines))
        print(f"{tu}: {len(vas)}")
    print(f"marked {n}")


if __name__ == "__main__":
    main()
