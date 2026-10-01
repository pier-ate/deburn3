"""Find code from COFF static libraries (.lib) inside an XBE.

usage: python tools/libmatch.py <xbe> <lib>... [--symbols out.csv] [--min 16] [--verbose]

Each code section of each object member (with /Gy that is one function per
COMDAT section) is turned into a byte pattern in which relocated fields are
wildcards. The pattern is then searched for in the XBE's sections. Reports
per-library hit rates and how much of each XBE section the hits cover.

LTCG (/GL) objects contain compiler IL, not machine code, and are skipped.
"""
import argparse
import collections
import csv
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
from xbe import Xbe  # noqa: E402

IMAGE_SCN_CNT_CODE = 0x20
RELOC_SIZE = {0x06: 4, 0x07: 4, 0x14: 4, 0x0A: 2, 0x0B: 4, 0x01: 2, 0x02: 2}  # i386 DIR32, DIR32NB, REL32, SECTION, SECREL, ...


def archive_members(data):
    if data[:8] != b"!<arch>\n":
        raise ValueError("not an archive")
    off, longnames = 8, b""
    while off + 60 <= len(data):
        hdr = data[off:off + 60]
        name = hdr[:16].decode("latin1").strip()
        size = int(hdr[48:58].decode().strip())
        body = data[off + 60:off + 60 + size]
        if name == "//":
            longnames = body
        elif name.startswith("/") and name[1:].isdigit():
            o = int(name[1:])
            name = longnames[o:longnames.index(b"\0", o) if b"\0" in longnames[o:] else None].decode("latin1")
            name = name.split("\n")[0].rstrip("/")
            yield name, body
        elif name not in ("/", "//"):
            yield name.rstrip("/"), body
        off += 60 + size + (size & 1)


SKIP_DATA = (".debug", ".drectve", ".XBLD", ".bss", ".CRT", ".sxdata")
IMAGE_SCN_CNT_INITIALIZED_DATA = 0x40


def coff_code_sections(obj, data=False):
    """Yield (symbol_name, bytes, wildcard_mask) for each code section (and, with data=True,
    each initialised data section) in a COFF object."""
    machine, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", obj, 0)
    if machine != 0x14C:  # IL objects (/GL) and import stubs are skipped
        return
    strtab = symptr + nsym * 18
    syms = {}
    i = 0
    while i < nsym:
        o = symptr + i * 18
        raw = obj[o:o + 8]
        if raw[:4] == b"\0\0\0\0":
            so = strtab + struct.unpack_from("<I", raw, 4)[0]
            nm = obj[so:obj.index(b"\0", so)].decode("latin1")
        else:
            nm = raw.rstrip(b"\0").decode("latin1")
        value, secn, typ, cls, naux = struct.unpack_from("<IhHBB", obj, o + 8)
        if secn > 0 and value == 0 and cls in (2, 3) and (typ & 0x20 or cls == 2):
            syms.setdefault(secn, nm)  # first function-ish symbol at offset 0 names the section
        i += 1 + naux
    for s in range(nsec):
        o = 20 + optsz + s * 40
        name = obj[o:o + 8].rstrip(b"\0").decode("latin1")
        size, rawptr, relptr, _, nrel, _, chars = struct.unpack_from("<IIIIHHI", obj, o + 16)
        wanted = chars & IMAGE_SCN_CNT_CODE or (
            data and chars & IMAGE_SCN_CNT_INITIALIZED_DATA and not name.startswith(SKIP_DATA))
        if not wanted or not rawptr or not size:
            continue
        body = obj[rawptr:rawptr + size]
        mask = bytearray(size)
        for r in range(nrel):
            va, _, typ = struct.unpack_from("<IIH", obj, relptr + r * 10)
            for k in range(RELOC_SIZE.get(typ, 4)):
                if va + k < size:
                    mask[va + k] = 1
        yield syms.get(s + 1, f"{name}#{s + 1}"), body, bytes(mask)


def pattern(body, mask):
    """Regex for the body with masked bytes as wildcards, plus the longest fixed run as an anchor."""
    parts, best, run_start = [], (0, 0), None
    for i in range(len(body) + 1):
        fixed = i < len(body) and not mask[i]
        if fixed and run_start is None:
            run_start = i
        if not fixed and run_start is not None:
            if i - run_start > best[1] - best[0]:
                best = (run_start, i)
            run_start = None
    i = 0
    while i < len(body):
        if mask[i]:
            j = i
            while j < len(body) and mask[j]:
                j += 1
            parts.append(b".{%d}" % (j - i))
            i = j
        else:
            parts.append(re.escape(body[i:i + 1]))
            i += 1
    return re.compile(b"".join(parts), re.S), body[best[0]:best[1]], best[0]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("xbe")
    ap.add_argument("libs", nargs="+")
    ap.add_argument("--symbols", help="write hits as CSV")
    ap.add_argument("--min", type=int, default=16, help="ignore functions shorter than this")
    ap.add_argument("--verbose", action="store_true")
    ap.add_argument("--data", action="store_true", help="also match initialised data sections")
    args = ap.parse_args()

    x = Xbe(args.xbe)
    secs = [(s["name"], s["va"], x.d[s["raw"]:s["raw"] + s["rsize"]]) for s in x.sections]
    covered = collections.defaultdict(set)
    hits_out = []
    for lib in args.libs:
        data = open(lib, "rb").read()
        total = found = unique = skipped = 0
        seen_bodies = set()  # dedupe identical masked bodies, not names: same-named functions in other
                             # members, and MASM sections all called ".text#1", must still be tried
        for member, obj in archive_members(data):
            for name, body, mask in coff_code_sections(obj, args.data):
                if len(body) < args.min or (body, mask) in seen_bodies:
                    continue
                seen_bodies.add((body, mask))
                total += 1
                rx, anchor, aoff = pattern(body, mask)
                if len(anchor) < 6:
                    skipped += 1
                    continue
                locs = []
                for sname, sva, sdata in secs:
                    p = sdata.find(anchor)
                    while p >= 0:
                        start = p - aoff
                        if start >= 0 and rx.fullmatch(sdata, start, start + len(body)):
                            locs.append((sname, sva + start))
                        p = sdata.find(anchor, p + 1)
                if locs:
                    found += 1
                    unique += len(locs) == 1
                    for sname, va in locs:
                        covered[sname].update(range(va, va + len(body)))
                        hits_out.append((f"{va:#010x}", name, os.path.basename(lib), member, len(body), len(locs)))
                    if args.verbose:
                        print(f"    {name:50} {[f'{s}:{v:#x}' for s, v in locs][:3]}")
                elif args.verbose:
                    print(f"    {name:50} --")
        print(f"{os.path.basename(lib):18} functions>={args.min}B: {total:5}  found: {found:5}  "
              f"(unique {unique})  no-anchor: {skipped}")
    print("\nsection coverage by matched library code:")
    for sname, sva, sdata in secs:
        if covered[sname]:
            print(f"  {sname:10} {len(covered[sname]):8} / {len(sdata):8} bytes  ({100 * len(covered[sname]) / len(sdata):5.1f}%)")
    if args.symbols:
        with open(args.symbols, "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["address", "symbol", "lib", "member", "size", "occurrences"])
            w.writerows(sorted(hits_out))


if __name__ == "__main__":
    main()
