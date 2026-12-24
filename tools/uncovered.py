"""Game functions referenced by the XBE that have no `// FUNCTION:` annotation in src/ or include/.

usage: python tools/uncovered.py

A candidate is an address in the game's part of .text that something refers to (a direct call or jump, or a dword
anywhere in the image: vtables, pushed callbacks, `mov reg, offset f`) and that starts right after a function end
(ret, padding, or a jmp). Annotated addresses, config/not_functions.txt and RenderWare / CRT ranges of
config/text_regions.csv are left out. Prints address, kind and number of references, the symbols.csv name and the
size up to the next known start. Read-only; about 5 s.
"""
import csv
import glob
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LO, HI = 0x11000, 0x1CD000              # the game's own code in .text
BASE = 0x10000


def load_image():
    path = None
    for name in ("find_input", "input_path", "resolve", "inp"):
        fn = getattr(repo_paths, name, None)
        if fn:
            try:
                path = str(fn("orig/default.xbe"))
                break
            except Exception:
                continue
    if not path or not os.path.exists(path):
        path = os.path.join(os.environ.get("B3_INPUT_ROOT", "D:/Projects/burnout3recomp"), "orig", "default.xbe")
    raw = open(path, "rb").read()
    n = struct.unpack_from("<I", raw, 0x11C)[0]
    hdr = struct.unpack_from("<I", raw, 0x120)[0] - BASE
    secs = []
    for i in range(n):
        _, va, vsz, off, rsz = struct.unpack_from("<5I", raw, hdr + i * 0x38)
        secs.append((va, raw[off:off + rsz]))
    return secs


def annotated():
    out = set()
    for top in ("src", "include"):
        for f in glob.glob(os.path.join(ROOT, top, "**", "*.*"), recursive=True):
            if f.endswith((".cpp", ".h", ".inc", ".c")):
                for line in open(f, encoding="utf-8", errors="replace"):
                    m = re.match(r"\s*// (?:FUNCTION|LIBRARY|STUB): (0x[0-9a-fA-F]+)", line)
                    if m:
                        out.add(int(m[1], 16))
    return out


def symbols():
    out = {}
    with open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8") as fh:
        for r in csv.reader(fh):
            if len(r) > 2 and r[0].startswith("0x") and r[2] in ("func", "function"):
                out[int(r[0], 16)] = r[1]
    return out


def excluded():
    out = set()
    p = os.path.join(ROOT, "config", "not_functions.txt")
    if os.path.exists(p):
        for line in open(p, encoding="utf-8"):
            for m in re.finditer(r"0x[0-9a-fA-F]+", line.split("#")[0]):
                out.add(int(m[0], 16))
    return out


def main():
    secs = load_image()
    text = next(d for va, d in secs if va <= LO < va + len(d))
    tva = next(va for va, d in secs if va <= LO < va + len(d))
    known, syms, skip = annotated(), symbols(), excluded()
    refs = {}

    def add(a, kind):
        if LO <= a < HI and a not in known and a not in skip:
            refs.setdefault(a, {}).setdefault(kind, 0)
            refs[a][kind] += 1

    for i in range(len(text) - 5):
        if text[i] in (0xE8, 0xE9):
            add(tva + i + 5 + struct.unpack_from("<i", text, i + 1)[0], "call" if text[i] == 0xE8 else "jmp")
    for va, d in secs:
        for i in range(len(d) - 3):
            v = struct.unpack_from("<I", d, i)[0]
            if not (LO <= v < HI and v % 16 == 0):
                continue
            if va == tva and i >= 7:        # in code only as an immediate: push, mov reg, mov [mem]; not jump tables
                if not (d[i - 1] == 0x68 or 0xB8 <= d[i - 1] <= 0xBF
                        or 0xC7 in (d[i - 2], d[i - 3], d[i - 4], d[i - 6], d[i - 7])):
                    continue
                add(v, "imm")
            else:
                if i % 4 == 0:
                    add(v, "data")

    starts = sorted(known | set(syms))
    n = 0
    for a in sorted(refs):
        o = a - tva
        prev = text[o - 8:o]
        ends = prev[-1] in (0xCC, 0xC3) or (prev[-3] == 0xC2 and prev[-1] == 0) or prev[-5] == 0xE9
        if a % 16 or not ends or text[o] == 0xCC:
            continue
        if LO <= struct.unpack_from("<I", text, o)[0] < HI:         # a jump table
            continue
        nxt = next((s for s in starts if s > a), HI)
        kinds = " ".join(f"{k}={c}" for k, c in sorted(refs[a].items()))
        print(f"0x{a:06X}  {kinds:20} next +0x{nxt - a:X}  {syms.get(a, '')}  {text[o:o + 8].hex(' ')}")
        n += 1
    print(f"{n} candidates")


if __name__ == "__main__":
    main()
