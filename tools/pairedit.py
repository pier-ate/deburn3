"""(q14x) Exact text replacements in one source file, from a list: the Edit tool's rule (every old text must stand there exactly once) for many places at once.

usage: python tools/pairedit.py FILE PAIRS.txt [--apply]      dry run: says which old texts are missing or not unique
PAIRS.txt holds blocks:   <<<        (or <<<* : every occurrence)
                          old text (one or more whole or partial lines, joined as they stand)
                          ===
                          new text (may be empty)
                          >>>
Nothing is written unless every block fits. Line ends of the file are kept.
"""
import re
import sys


def main():
    a = [q for q in sys.argv[1:] if q != "--apply"]
    if len(a) != 2:
        raise SystemExit(__doc__)
    t = open(a[0], encoding="utf-8", newline="").read()
    crlf = "\r\n" in t
    t = t.replace("\r\n", "\n")
    blocks = re.findall(r"^<<<(\*?)\n(.*?)\n===\n(.*?)^>>>$", open(a[1], encoding="utf-8").read().replace("\r\n", "\n"), re.S | re.M)
    bad = 0 if blocks else 1
    for every, old, new in blocks:
        new = new[:-1] if new.endswith("\n") else new
        n = t.count(old)
        if n == 0 or (n > 1 and not every):
            print(f"{n} times: {old[:110]!r}")
            bad = 1
            continue
        if not new and t.count(old + "\n") == n:
            old += "\n"             # a whole line that goes takes its line end along
        t = t.replace(old, new)
    if bad:
        raise SystemExit("nothing written")
    if "--apply" in sys.argv:
        open(a[0], "w", encoding="utf-8", newline="").write(t.replace("\n", "\r\n") if crlf else t)
    print(f"{a[0]}: {len(blocks)} blocks {'written' if '--apply' in sys.argv else 'fit'}")


if __name__ == "__main__":
    main()
