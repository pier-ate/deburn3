"""Keeps the matching diary out of the sources: copies the work notes in comments to docs/matching-notes/, word for word.

usage: python tools/matchnotes.py [path ..]            write docs/matching-notes/<path of the source>.md for each file with work notes (default: src include)
       python tools/matchnotes.py --list [path ..]     what is still in the sources: work notes per file, most first

A work note is a comment that names a batch (esc123, f19a, q31x) or a score ("74 -> 33"), see tools/srctext.py. The whole comment block is copied, under
the function it belongs to. The sources are not changed: after a file is archived, its comments can be rewritten for readers (docs/CONTRIBUTING.md) and
tools/commentcheck.py shows that the code is the same. An archive file that exists is never overwritten; notes it lacks are added at its end."""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import srctext  # noqa: E402

OUT = "docs/matching-notes"
FUNCTION = re.compile(r"FUNCTION:\s*0x0*([0-9A-Fa-f]+)")


def sources(paths):
    for p in paths:
        if os.path.isfile(p):
            yield p.replace("\\", "/")
        for d, _s, fs in os.walk(p):
            for f in sorted(fs):
                if f.endswith((".cpp", ".c", ".h", ".inc")):
                    yield os.path.join(d, f).replace("\\", "/")


def read(p):
    with open(p, encoding="utf-8", errors="replace") as f:
        return f.read()


def notes(t):
    """[(heading, text)]: comment blocks with work notes, each with the function whose annotation stands in it or last in front of it"""
    out, head = [], ""
    for a, b, text in srctext.blocks(t):
        m = FUNCTION.search(text)
        if m:
            after = re.search(r"([\w~]+(?:::[\w~]+)*)\s*\([^;{]*$", srctext.code(t[b:b + 1500]).split("{")[0], re.M)
            head = "0x%08X%s" % (int(m.group(1), 16), " " + after.group(1) if after else "")
        if srctext.WORK_NOTE.search(text):
            line = t[t.rfind("\n", 0, a) + 1:a].strip()         # code in front of a comment at a line's end says what it is about
            out.append((head, (f"`{line}`\n" if line else "") + "\n".join(re.sub(r"^\s*//\s?", "", x) for x in text.split("\n"))))
    return out


def main():
    args = sys.argv[1:]
    if args and args[0] in ("-h", "--help"):
        print(__doc__)
        return 0
    if args[:1] == ["--list"]:
        rows = sorted(((len(notes(read(p))), p) for p in sources(args[1:] or ["src", "include"])), reverse=True)
        for n, p in rows:
            if n:
                print(f"{n:5}  {p}")
        print(f"{sum(n for n, _ in rows)} work notes in {sum(1 for n, _ in rows if n)} of {len(rows)} files")
        return 0
    files = total = 0
    for p in sources(args or ["src", "include"]):
        found = notes(read(p))
        if not found:
            continue
        o = f"{OUT}/{p}.md"
        have = read(o) if os.path.exists(o) else ""
        new = [(h, x) for h, x in found if x not in have]
        if not new:
            continue
        os.makedirs(os.path.dirname(o), exist_ok=True)
        with open(o, "a", encoding="utf-8", newline="\n") as f:
            if not have:
                f.write(f"# Matching notes: {p}\n\nHow this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.\n")
            last = None
            for h, x in new:
                if h != last:
                    f.write(f"\n## {h or 'File'}\n")
                    last = h
                f.write(f"\n{x}\n")
        files, total = files + 1, total + len(new)
    print(f"{total} notes added to {files} files in {OUT}/")
    return 0


if __name__ == "__main__":
    sys.exit(main())
