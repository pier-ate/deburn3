"""Un-mark stale NONMATCHING annotations: the ledger (build/progress.json) says the harness MATCHes, but the
`// FUNCTION:` line still says NONMATCHING (a recovered match nobody updated: escapesweep, stand-in fixes).

usage: python tools/unmarkstale.py [--skip 0xVA ...] [--dry]

Rewrites the word NONMATCHING on those lines to `was-NONMATCHING` is NOT done: the drift check reads the word,
so the note is rewritten as `(m31: now MATCH in the harness; old note: <text>)` with the word removed.
Run `python tools/progress.py --force <tu>` for the touched TUs afterwards (the total must not drop).
"""
import argparse
import json
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--skip", nargs="*", default=[])
    ap.add_argument("--dry", action="store_true")
    a = ap.parse_args()
    skip = {int(s, 16) for s in a.skip}
    ledger = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    n = 0
    for k, f in sorted(ledger.items()):
        p = os.path.join(ROOT, "src", k.replace("\\", "/"))
        if not os.path.exists(p):
            continue
        lines = open(p, encoding="utf-8", errors="surrogateescape", newline="").read().split("\n")
        changed = False
        for va, v in f["results"].items():
            if v != "MATCH" or int(va, 16) in skip:
                continue
            rx = re.compile(r"^(//\s*FUNCTION:\s*0x0*%x\b)(.*)$" % int(va, 16), re.I)
            for i, l in enumerate(lines):
                cr = "\r" if l.endswith("\r") else ""
                m = rx.match(l.rstrip("\r"))
                if m and "NONMATCHING" in m.group(2):
                    old = m.group(2).replace("NONMATCHING", "formerly not matching").strip()
                    sym = ""
                    if old.startswith("?"):                 # keep the mangled-name token the tools look the function up by
                        sym, _, old = old.partition(" ")
                        sym = " " + sym
                        old = old.strip()
                    lines[i] = m.group(1) + sym + " (m31: harness MATCH now; old note: " + old.lstrip("(").rstrip(")") + ")" + cr
                    changed = True
                    n += 1
                    print(k, va)
        if changed and not a.dry:
            open(p, "w", encoding="utf-8", errors="surrogateescape", newline="").write("\n".join(lines))
    print(n, "annotations rewritten")


if __name__ == "__main__":
    main()
