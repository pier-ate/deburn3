"""Dump data from orig/default.xbe at a virtual address.

usage:
  python tools/xbedata.py 0x3B191C [count] [--as dword|float|double|word|byte|str|wstr|ptr]
  python tools/xbedata.py --xcu INDEX [count]      .CRT$XCU initialiser entries (pointer + first instruction)
  python tools/xbedata.py --find-float 22.352      addresses in .rdata/.data holding this float (+-1e-4)

`ptr` annotates each dword with the function or symbol it points at (from build/map/functions.csv and
config/symbols.csv). Addresses past a section's raw size read as zero (.bss).
"""
import argparse
import csv
import os
import struct
import sys

import capstone

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
XCU_TABLE = 0x3B2390


def read(x, va, n):
    for s in x.sections:
        if s["va"] <= va < s["va"] + s["vsize"]:
            raw = x.d[s["raw"]:s["raw"] + s["rsize"]] + bytes(s["vsize"] - s["rsize"])
            o = va - s["va"]
            return raw[o:o + n], s["name"]
    raise SystemExit(f"{va:#x} is not inside any section")


def names():
    out = {}
    fc = repo_paths.build_map("functions.csv")
    if os.path.exists(fc):
        out.update({int(r["va"], 16): r["name"] for r in csv.DictReader(open(fc))})
    sc = os.path.join(ROOT, "config", "symbols.csv")
    out.update({int(r["address"], 16): r["name"] for r in csv.DictReader(open(sc, encoding="utf-8"))})
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("va", nargs="?")
    ap.add_argument("count", nargs="?", type=int, default=8)
    ap.add_argument("--as", dest="kind", default="dword")
    ap.add_argument("--xcu", type=int)
    ap.add_argument("--find-float", type=float)
    a = ap.parse_args()
    x = Xbe(repo_paths.orig("default.xbe"))

    if a.find_float is not None:
        for sec in (".rdata", ".data"):
            s = x.section(sec)
            b = x.section_bytes(sec)
            for o in range(0, len(b) - 3, 4):
                v = struct.unpack_from("<f", b, o)[0]
                if abs(v - a.find_float) <= 1e-4:
                    print(f"{s['va'] + o:#010x} {sec:7} {v!r}")
        return

    if a.xcu is not None:
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        for i in range(a.xcu, a.xcu + (a.count if a.va is None else int(a.va))):
            p = struct.unpack("<I", read(x, XCU_TABLE + 4 * i, 4)[0])[0]
            first = ""
            if p:
                ins = list(md.disasm(read(x, p, 32)[0], p))[:3]
                first = " | ".join(f"{k.mnemonic} {k.op_str}" for k in ins)
            print(f"xcu[{i:5}] @ {XCU_TABLE + 4 * i:#010x} -> {p:#010x}  {first}")
        return

    va = int(a.va, 16)
    fmt = {"dword": ("<I", 4), "ptr": ("<I", 4), "float": ("<f", 4), "double": ("<d", 8), "word": ("<H", 2),
           "byte": ("<B", 1)}
    if a.kind in ("str", "wstr"):
        width = 2 if a.kind == "wstr" else 1
        b, sec = read(x, va, 4096)
        end = next((i for i in range(0, len(b) - width + 1, width) if b[i:i + width] == bytes(width)), len(b))
        text = b[:end].decode("utf-16le" if width == 2 else "latin1", errors="replace")
        print(f"{va:#010x} {sec}: {text!r}")
        return
    f, size = fmt[a.kind]
    nm = names() if a.kind == "ptr" else {}
    b, sec = read(x, va, size * a.count)
    for i in range(a.count):
        v = struct.unpack_from(f, b, i * size)[0]
        extra = f"  -> {nm[v]}" if a.kind == "ptr" and v in nm else ""
        shown = f"{v:#010x}" if a.kind in ("dword", "ptr") else repr(v)
        print(f"{va + i * size:#010x} {sec:7} {shown}{extra}")


if __name__ == "__main__":
    main()
