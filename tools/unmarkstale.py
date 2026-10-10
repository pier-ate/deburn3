"""Un-mark stale NONMATCHING annotations: the ledger (build/progress.json) says the harness MATCHes, but the
`// FUNCTION:` line still says NONMATCHING (a recovered match nobody updated: escapesweep, stand-in fixes).

usage: python tools/unmarkstale.py [--skip 0xVA ...] [--dry]
       python tools/unmarkstale.py --refix [--dry]   # move M31-style inline notes off the FUNCTION line

The FUNCTION line is cut back to `// FUNCTION: 0x<va> [?mangled]` and the old note moves to the next line as
`// (formerly not matching: <text>)`. Nothing else may stay on the FUNCTION line: tools/mvplink.py finds the map
symbol from the annotation text, and M31's first version (`(m31: harness MATCH now; old note: ...)` on the
FUNCTION line itself) lost 0x1B9480's alias in the MVP link (a new trap in mvp_87).
Run `python tools/progress.py --force <tu>` for the touched TUs afterwards (the total must not drop).
"""
import argparse
import json
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
M31 = re.compile(r"^(//\s*FUNCTION:\s*0x[0-9a-fA-F]+)((?:\s+\?\S+)?)\s+\(m31: harness MATCH now; old note: (.*)\)$")


def split(head, sym, old, cr):
    """The cut-back FUNCTION line and the note line after it."""
    return [head + sym + cr, "// (formerly not matching: " + old.strip().lstrip("(").rstrip(")") + ")" + cr]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--skip", nargs="*", default=[])
    ap.add_argument("--dry", action="store_true")
    ap.add_argument("--refix", action="store_true")
    a = ap.parse_args()
    skip = {int(s, 16) for s in a.skip}
    ledger = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    n = 0
    for k, f in sorted(ledger.items()):
        p = os.path.join(ROOT, "src", k.replace("\\", "/"))
        if not os.path.exists(p):
            continue
        lines = open(p, encoding="utf-8", errors="surrogateescape", newline="").read().split("\n")
        out = []
        changed = False
        match_vas = {int(va, 16) for va, v in f["results"].items() if v == "MATCH" and int(va, 16) not in skip}
        for l in lines:
            cr = "\r" if l.endswith("\r") else ""
            body = l.rstrip("\r")
            if a.refix:
                m = M31.match(body)
                if m:
                    out += split(m.group(1), m.group(2), m.group(3), cr)
                    changed, n = True, n + 1
                    print(k, m.group(1))
                    continue
            else:
                m = re.match(r"^(//\s*FUNCTION:\s*(0x[0-9a-fA-F]+))(.*)$", body)
                if m and int(m.group(2), 16) in match_vas and "NONMATCHING" in m.group(3):
                    old = m.group(3).replace("NONMATCHING", "").strip()
                    sym = ""
                    if old.startswith("?"):                 # keep the mangled-name token the tools look the function up by
                        sym, _, old = old.partition(" ")
                        sym = " " + sym
                    out += split(m.group(1), sym, old, cr)
                    changed, n = True, n + 1
                    print(k, m.group(2))
                    continue
            out.append(l)
        if changed and not a.dry:
            open(p, "w", encoding="utf-8", errors="surrogateescape", newline="").write("\n".join(out))
    print(n, "annotations rewritten")


if __name__ == "__main__":
    main()
