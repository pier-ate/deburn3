"""classstatics.py: (pb3) the second half of tools/applynames.py's rows of kind "static": a plain global has become the static variable of a class.

    python tools/classstatics.py                 # dry run: the lines that change
    python tools/classstatics.py --apply

For every row of kind "static" in config/name_renames.csv, in src/, include/ and harness/:
- `extern T Class::member;` is no C++ (C2720): the declaration goes, with its comment when nothing else stands in the line. The class declares the member.
- With an accessor (ACCESSORS) every use outside the owner's file becomes `Class::Accessor()`; a definition in a driver stays and gets the member's type (TYPES).
The class itself, its accessors and the includes are work for the hand. Doing it twice changes nothing."""
import csv
import os
import re
import sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OWNERS = {"CB3HUDComponent": "src/hud/hudcomponent.cpp", "CB3SunRenderer": "src/render/lensflare.cpp", "CB3SoundDoppler": "src/audio/soundcurve.cpp"}
ACCESSORS = ("CB3HUDComponent",)            # private statics that other files read
TYPES = {"mapIconTextures": ("int ", "CGtTexture *", "[17]")}


def accessor(member):
    return re.sub(r"^(map|mp)", "", member)


def rewrite(path, text, rows):
    for r in rows:
        name = r["scope"] + "::" + r["new"]
        if name not in text:
            continue
        q = re.escape(name)
        text = re.sub(r"^[ \t]*extern\b[^;\n]*\b%s(?:\[[^\]]*\])*;[ \t]*(?://[^\n]*)?\r?\n" % q, "", text, flags=re.M)
        text = re.sub(r"[ \t]*\bextern\b[^;\n]*\b%s(?:\[[^\]]*\])*;" % q, "", text)
        if r["scope"] not in ACCESSORS or path == OWNERS[r["scope"]]:
            continue
        lines = text.split("\n")
        for i, l in enumerate(lines):
            if name not in l:
                continue
            code = l.split("//")[0]
            if re.match(r"(?:[A-Za-z_]\w*[ \t]*\**[ \t]*)(?:\**\w+,[ \t]*)*\**%s(\[\d*\])*;" % q, code):      # a definition
                t = TYPES.get(r["new"])
                if t and code.startswith(t[0]):
                    lines[i] = re.sub(re.escape(name) + r"\[\d*\]", name + t[2], t[1] + l[len(t[0]):])
                continue
            lines[i] = re.sub(q + r"\b", r["scope"] + "::" + accessor(r["new"]) + "()", code) + l[len(code):]
        text = "\n".join(lines)
    return text


def main():
    with open(os.path.join(HERE, "config", "name_renames.csv"), encoding="utf-8", newline="") as f:
        rows = [r for r in csv.DictReader(f) if r["kind"] == "static"]
    for top in ("src", "include", "harness"):
        for dp, dn, fn in os.walk(os.path.join(HERE, top)):
            for f in sorted(fn):
                if not f.endswith((".cpp", ".h", ".inc")):
                    continue
                p = os.path.join(dp, f)
                rel = os.path.relpath(p, HERE).replace("\\", "/")
                with open(p, encoding="latin-1", newline="") as h:
                    old = h.read()
                new = rewrite(rel, old, rows)
                if new != old:
                    a, b = old.split("\n"), new.split("\n")
                    print(rel, "%d lines -> %d" % (len(a), len(b)))
                    if "-v" in sys.argv:
                        have = set(a)
                        print("\n".join("    " + l for l in b if l not in have))
                    if "--apply" in sys.argv:
                        with open(p, "w", encoding="latin-1", newline="") as h:
                            h.write(new)


if __name__ == "__main__":
    main()
