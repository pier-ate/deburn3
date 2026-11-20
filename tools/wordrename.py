"""Whole-word rename of one identifier across src/, include/ and harness/ (esc700, alias cleanup).

usage: python tools/wordrename.py OLD NEW [--skip FILE ..] [--apply]

Unlike tools/aliasfix.py --rename this accepts a NEW name that already exists (the canonical definition: the point
of an alias cleanup is that OLD is a second name for the function/global NEW). Dry run by default: prints every
file and line that would change. Comments are renamed too. Never touches config/ or docs/ (symbols.csv renames
go through the report). `--skip` files are left alone (files someone else is editing).
Afterwards: python tools/progress.py <tu filter>, then tools/tuscore.py --cmp.
"""
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DIRS = ("src", "include", "harness")


def main(argv):
    if len(argv) < 2 or argv[0].startswith("-"):
        print(__doc__)
        return 2
    old, new = argv[0], argv[1]
    apply = "--apply" in argv
    skip = set()
    if "--skip" in argv:
        i = argv.index("--skip") + 1
        while i < len(argv) and not argv[i].startswith("--"):
            skip.add(argv[i].replace("\\", "/"))
            i += 1
    pat = re.compile(r"\b" + re.escape(old) + r"\b")
    total = 0
    for d in DIRS:
        for dp, dn, fn in os.walk(os.path.join(ROOT, d)):
            for f in fn:
                if not f.endswith((".cpp", ".h", ".inc")) or f.startswith("_variant_"):
                    continue
                path = os.path.join(dp, f)
                rel = os.path.relpath(path, ROOT).replace(os.sep, "/")
                text = open(path, encoding="latin-1", newline="").read()     # byte-exact round trip
                if not pat.search(text):
                    continue
                if rel in skip:
                    print("SKIP %s" % rel)
                    continue
                for n, line in enumerate(text.split("\n"), 1):
                    if pat.search(line):
                        print("%s:%d: %s" % (rel, n, line.strip()[:140]))
                        total += 1
                if apply:
                    with open(path, "w", encoding="latin-1", newline="") as fh:
                        fh.write(pat.sub(new, text))
    print("%d line(s) %s" % (total, "changed" if apply else "would change (dry run)"))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
