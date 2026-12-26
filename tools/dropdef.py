"""(q7x) Takes the definitions of named data objects out of a source file, after they were written into the file that owns them in the game
(docs/research/header-constants.md, batch 3: the tables in src/core/gamedata.cpp, vecdata.cpp, zerodata.cpp go back to their rows).

usage: python tools/dropdef.py src/core/gamedata.cpp g_events g_eventKinds .. [--decl] [--apply]
Only a whole top-level definition with an initialiser goes (`T name[n] = { .. };`, one object per definition), with its own comment on the last
line. --decl leaves `extern T name[n];` in its place, for a file that still reads the object. A dry run prints what goes; nothing is written
unless every name was found exactly once. A `#include "x.inc"` inside a definition goes with it, the .inc file stays.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def find(text, name):
    """(start, end) of the definition of `name`: from the start of its line to the end of the line of its closing `;`"""
    out = []
    for m in re.finditer(r"^(?:extern\s+|static\s+)?[A-Za-z_][\w \t:*]*?\b%s\s*((?:\[[^\]\n]*\]\s*)*)=" % re.escape(name), text, re.M):
        i, depth, n = m.end(), 0, len(text)
        while i < n:
            c = text[i]
            if text.startswith("//", i):
                i = text.index("\n", i)
                continue
            if c in "\"'":
                j = i + 1
                while text[j] != c:
                    j += 2 if text[j] == "\\" else 1
                i = j
            elif c in "{(":
                depth += 1
            elif c in "})":
                depth -= 1
            elif c == ";" and depth == 0:
                break
            i += 1
        out.append((m.start(), text.index("\n", i) + 1))
    return out


def drop(text, names, decl=False):
    """(new text, [(name, removed text)]); raises ValueError for a name that is not there exactly once"""
    gone = []
    for n in names:
        at = find(text, n)
        if len(at) != 1:
            raise ValueError("%s: %d definitions" % (n, len(at)))
        a, b = at[0]
        old = text[a:b]
        put = ""
        if decl:
            head = re.sub(r"^(?:extern|static)\s+", "", old.split("=")[0]).strip()
            c = re.search(r"//.*0x[0-9A-Fa-f]+", old)
            put = "extern %s;%s\n" % (head, "    " + c.group(0) if c else "")
        text = text[:a] + put + text[b:]
        gone.append((n, old))
    return text, gone


def main():
    names = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(names) < 2:
        raise SystemExit(__doc__)
    path = os.path.join(ROOT, names[0])
    with open(path, encoding="utf-8", newline="") as f:
        text = f.read()
    try:
        new, gone = drop(text, names[1:], "--decl" in sys.argv)
    except ValueError as e:
        raise SystemExit("%s: %s; nothing written" % (names[0], e))
    for n, old in gone:
        print("%-24s %4d lines: %s" % (n, old.count("\n"), old.split("\n")[0].strip()[:90]))
    if "--apply" in sys.argv:
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write(new)
        print("%s written" % names[0])


if __name__ == "__main__":
    main()
