"""Keeps the numbers in README.md equal to the progress map and the quality map.

usage: python tools/readmestatus.py            rewrite the two marked tables in README.md
       python tools/readmestatus.py --check    exit code 1 if they are out of date

progressmap.py and qualitymap.py run it after they have drawn their pictures. Only the text between `<!-- progress -->` and `<!-- quality -->` and their
end marks is written; everything else in README.md is edited by hand. The numbers come from the files the maps are drawn from: docs/images/imagestatus.json
(the last final link), docs/images/renderware.json, docs/progress-history/history.json, and the sources themselves."""
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHA1 = "2b25b18c759f72386917b711291cf2fb79da5d5c"


def load(name):
    with open(os.path.join(ROOT, name), encoding="utf-8") as f:
        return json.load(f)


def of(n, d):
    return f"{n:,} of {d:,} ({100 if n == d else min(99.9, int(1000 * n / d) / 10):.1f}%)"


def progress():
    st, h, rw = load("docs/images/imagestatus.json"), load("docs/progress-history/history.json")[-1], load("docs/images/renderware.json")
    s, size = st["states"], st["size"]
    ours, lib, copied = s.get("done", 0), s.get("libdone", 0), s.get("copied", 0)
    rows = [
        ("Game functions that match on their own", of(h["matched"], h["functions"])),
        ("Functions that match in the whole game (with start-up)", of(st["final"]["identical"], st["final"]["total"])),
        ("RenderWare functions that match", of(sum(1 for r in rw if r[4] == "MATCH"), len(rw))),
        ("The game's file, built from this source", f"{100 * ours / size:.1f}% of {size:,} bytes"),
        ("The game's file, from the real Xbox libraries", f"{100 * lib / size:.1f}%"),
        ("Still copied from the original", f"{copied:,} bytes ({100 * copied / size:.1f}%)"),
        ("Moved to its address by our script after the link", f"{st['placed_by_tool']:,} bytes ({100 * st['placed_by_tool'] / size:.1f}%)"),
        ("Identical file from the compiler and linker alone", "**not yet**" if copied or st["placed_by_tool"] else "yes"),
        ("SHA-1 after copying and moving", f"`{SHA1}`, the original's" if st["sha1_equal"] else "not the original's in the last link"),
    ]
    return "| Measure | Burnout 3, Xbox, USA |\n|---|---|\n" + "\n".join(f"| {a} | {b} |" for a, b in rows)


def quality():
    import qualitymap
    sources, reviews = qualitymap.staged(), qualitymap.load_reviews()
    rows = [qualitymap.flags(p, text) for p, text in sources]
    reviewed = sum(1 for (p, text), found in zip(sources, rows) if qualitymap.review_state(reviews, p, text, found) == "reviewed")
    out = ["| Check | Files where it finds nothing |", "|---|---|"]
    label = {"file name": "The file is named after what is in it", "names": "No functions, classes or globals named by address", "members": "No fields named by offset",
             "raw offsets": "No memory read through a cast and a number", "bare numbers": "No bare number for a state, a `case` or a text",
             "short names": "No function with five or more names of one letter", "work notes": "No matching diary in the comments"}
    for k in qualitymap.CHECKS:
        out.append(f"| {label[k]} | {of(sum(1 for r in rows if not r[k]), len(rows))} |")
    out.append(f"| **All of them** | **{of(sum(1 for r in rows if not any(r.values())), len(rows))}** |")
    out.append(f"| **Reviewed: read in full, and every check passes** | **{of(reviewed, len(rows))}** |")
    return "\n".join(out)


def update(text):
    for name, make in (("progress", progress), ("quality", quality)):
        text, n = re.subn(rf"(<!-- {name}: [^\n]*-->\n).*?(<!-- /{name} -->)", lambda m: m.group(1) + make() + "\n" + m.group(2), text, flags=re.S)
        if n != 1:
            raise SystemExit(f"README.md: {n} blocks marked `{name}`, expected one")
    return text


def main(check=False):
    p = os.path.join(ROOT, "README.md")
    with open(p, encoding="utf-8", newline="") as f:
        raw = f.read()
    old = raw.replace("\r\n", "\n")
    new = update(old)
    if new == old:
        print("README.md: numbers up to date")
        return 0
    if check:
        print("README.md: numbers out of date; run python tools/readmestatus.py")
        return 1
    with open(p, "w", encoding="utf-8", newline="") as f:
        f.write(new.replace("\n", "\r\n") if "\r\n" in raw else new)
    print("README.md: numbers updated")
    return 0


if __name__ == "__main__":
    if sys.argv[1:] and sys.argv[1] in ("-h", "--help"):
        print(__doc__)
        sys.exit(0)
    sys.exit(main("--check" in sys.argv))
