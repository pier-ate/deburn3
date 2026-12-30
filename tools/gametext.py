"""The game's texts by number, as g_textBank->strings[n] gives them (include/core/textbank.h): the quickest way to learn what a screen shows.

usage: python tools/gametext.py 0x97D 1234 ..        # these numbers (0x = hexadecimal)
       python tools/gametext.py 0x97D-0x985          # a run of them
       python tools/gametext.py --find gameplay      # all texts with this word in them, capitals or not
       python tools/gametext.py --offset 0x25F4      # the text that code reads at strings + 0x25F4 (= number 0x97D)

Prints the number, its name in include/core/textids.h if it has one there, and the text.

Reads /Data/Globalus.bin, the American English texts, from the disc image (tools/xdvdfs.py finds it) and keeps a copy in build/gametext/. The texts
belong to the game: quote one in a comment where it helps, but do not commit lists of them.
"""
import argparse
import os
import re
import struct
import subprocess
import sys

import repo_paths

NAME = "/Data/Globalus.bin"


def parse(data):
    """The texts of a bank: +0x08 their number, +0x0C the offset of a table of offsets, 0 for a text that does not exist -> [str or None]"""
    count, table = struct.unpack_from("<II", data, 8)
    out = []
    for at in struct.unpack_from("<%dI" % count, data, table):
        end = at
        while at and data[end:end + 2] not in (b"\0\0", b""):
            end += 2
        out.append(data[at:end].decode("utf-16-le", "replace") if at else None)
    return out


def load():
    path = os.path.join(repo_paths.ROOT, "build", "gametext", "Globalus.bin")
    if not os.path.exists(path):
        os.makedirs(os.path.dirname(path), exist_ok=True)
        r = subprocess.run([sys.executable, os.path.join(repo_paths.ROOT, "tools", "xdvdfs.py"), "extract", NAME, path], capture_output=True, text=True)
        if not os.path.exists(path):
            sys.exit(r.stderr.strip() or NAME + " is not on the disc image")
    with open(path, "rb") as f:
        return parse(f.read())


def names():
    """number -> its TEXT_ name"""
    here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    with open(os.path.join(here, "include", "core", "textids.h"), encoding="utf-8") as f:
        return {int(n, 16): name for name, n in re.findall(r"^\s*(TEXT_\w+)\s*=\s*(0x[0-9A-Fa-f]+)", f.read(), re.M)}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("numbers", nargs="*")
    ap.add_argument("--find", metavar="WORD")
    ap.add_argument("--offset", metavar="BYTES", type=lambda s: int(s, 0))
    a = ap.parse_args()
    if not (a.numbers or a.find or a.offset is not None):
        ap.error("which text? give a number, --find or --offset")
    sys.stdout.reconfigure(encoding="utf-8")
    texts, want = load(), []
    for n in a.numbers:
        first, _, last = n.partition("-")
        want += range(int(first, 0), int(last or first, 0) + 1)
    if a.offset is not None:
        want.append(a.offset // 4)
    if a.find:
        want += [i for i, t in enumerate(texts) if t and a.find.lower() in t.lower()]
    named = names()
    for n in want:
        t = texts[n] if 0 <= n < len(texts) else None
        print(f"0x{n:03X} ({n})\t{named.get(n, '(no name)')}\t{'(no text)' if t is None else t.replace(chr(10), ' / ')}")


if __name__ == "__main__":
    main()
