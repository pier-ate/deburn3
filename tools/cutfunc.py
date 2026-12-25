"""Remove functions from a source file after they were written into another one (p4x).

usage: python tools/cutfunc.py FILE.cpp 0x<va> [0x<va> ..] [--keep TEXT ..] [--apply]

The file is cut into its top-level items (tools/funcsort.py). The function of each address goes, together with the
declarations, helpers and macros in front of it (up to the function before it) unless one of them contains a --keep
TEXT or declares a name that the rest of the file still uses. Prints what goes; dry run without --apply. Refuses to cut
a function that no other file of the same folder has under a FUNCTION line: a split must not lose code.
"""
import glob
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from funcsort import ANN, WORD, declares, items, strip  # noqa: E402


def cut(text, vas, keep=()):
    """(new text, removed items)"""
    its = items(text)
    va = [int(ANN.search(t).group(1), 16) if ANN.search(t) else None for t in its]
    missing = set(vas) - set(va)
    if missing:
        raise ValueError("no such function: " + " ".join("0x%X" % v for v in sorted(missing)))
    gone = {i for i, v in enumerate(va) if v in vas}
    first = min(i for i, v in enumerate(va) if v is not None)
    for i in sorted(gone, reverse=True):
        j = i - 1
        while j > first and va[j] is None:
            left = " ".join(strip(its[k]) for k in range(len(its)) if k not in gone and k != j)
            if any(k in its[j] for k in keep) or declares(its[j]) & set(WORD.findall(left)) \
                    or not declares(its[j]) or 'extern "C" {' in its[j]:
                break
            gone.add(j)
            j -= 1
    return "".join(t for i, t in enumerate(its) if i not in gone), [its[i] for i in sorted(gone)]


def main(argv):
    keep = [argv[i + 1] for i, a in enumerate(argv) if a == "--keep"]
    args = [a for i, a in enumerate(argv) if not a.startswith("--") and (i == 0 or argv[i - 1] != "--keep")]
    if len(args) < 2:
        print(__doc__)
        return 2
    path, vas = args[0], {int(a, 16) for a in args[1:]}
    others = set()
    for f in glob.glob(os.path.join(os.path.dirname(path), "*.cpp")):
        if os.path.abspath(f) != os.path.abspath(path):
            with open(f, encoding="utf-8") as h:
                others |= {int(v, 16) for v in ANN.findall(h.read())}
    if vas - others:
        print("in no other file of the folder: " + " ".join("0x%X" % v for v in sorted(vas - others)))
        return 1
    with open(path, encoding="utf-8", newline="") as f:
        old = f.read()
    new, gone = cut(old, vas, keep)
    for t in gone:
        print("- " + next((s for s in t.splitlines() if s.strip()), "")[:120])
    if "--apply" in argv:
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write(new)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
