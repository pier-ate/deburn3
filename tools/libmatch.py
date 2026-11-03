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


PADDING = b"\xcc\x90"


def function_extents(x, starts):
    """[(start va, exact bytes)] of the XBE's functions from a sorted start list: each runs to the next start,
    with the int3/nop padding after it removed."""
    out = []
    for k, va in enumerate(starts):
        end = starts[k + 1] if k + 1 < len(starts) else va + 0x40
        if end - va > 0x10000:
            end = va + 0x40
        try:
            code = x.read_va(va, end - va)
        except (ValueError, IndexError, KeyError):
            continue
        out.append((va, bytes(code).rstrip(PADDING)))
    return out


def match_small(functions, small, known, rounds=16):
    """The small-function neighbour pass (after decompdecomp's xdklib.match_small): each function of `functions`
    ([(va, exact bytes)], sorted) whose bytes are a whole small library function (relocated fields aside;
    `small` = {length: [(body, mask, symbol, lib, member)]}) and whose previous or next function is library code
    already placed (`known`: start addresses) is library code too. A few bytes like `xor eax, eax; ret` fit game
    code just as well; the linker keeps library objects together, so a library neighbour is the evidence. One
    pass reaches one more function of a run of small helpers, so it repeats up to `rounds` times.
    Returns ({va: (symbol, lib, member, size, other fitting symbols)}, rounds used)."""
    found = {}
    used = 0
    for used in range(1, rounds + 1):
        before = len(found)
        for k, (va, code) in enumerate(functions):
            if va in known or va in found or len(code) not in small:
                continue
            near = [functions[j][0] for j in (k - 1, k + 1) if 0 <= j < len(functions)]
            if not any(a in known or a in found for a in near):
                continue
            fits = [(symbol, lib, member) for body, mask, symbol, lib, member in small[len(code)]
                    if all(m or a == b for a, b, m in zip(code, body, mask))]
            if fits:
                # the first fitting body names it; `others` > 0 = the name is a guess (e.g. every 5-byte
                # `jmp rel32` thunk fits any library's 5-byte jump stub): library code, not necessarily that one
                others = len({s for s, _, _ in fits}) - 1
                found[va] = fits[0] + (len(code), others)
        if len(found) == before:
            break
    return found, used


def symbols_csv(root):
    """address -> (name, kind) from config/symbols.csv."""
    p = os.path.join(root, "config", "symbols.csv")
    out = {}
    if os.path.exists(p):
        for r in csv.DictReader(open(p, encoding="utf-8")):
            try:
                out[int(r["address"], 16)] = (r["name"], r["kind"])
            except (ValueError, KeyError):
                pass
    return out


GAME_TEXT = (0x11000, 0x2CC200)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("xbe")
    ap.add_argument("libs", nargs="+")
    ap.add_argument("--symbols", help="write hits as CSV")
    ap.add_argument("--min", type=int, default=16, help="ignore functions shorter than this")
    ap.add_argument("--verbose", action="store_true")
    ap.add_argument("--data", action="store_true", help="also match initialised data sections")
    ap.add_argument("--small", action="store_true",
                    help="then place small library functions (under --min bytes or without a 6-byte fixed run) "
                         "next to library code already found, iterated up to 16 times (needs the function start "
                         "list: config/function_starts_vtable_agent.csv + build/map/functions.csv)")
    args = ap.parse_args()

    x = Xbe(args.xbe)
    secs = [(s["name"], s["va"], x.d[s["raw"]:s["raw"] + s["rsize"]]) for s in x.sections]
    covered = collections.defaultdict(set)
    hits_out = []
    known = set()                                   # start addresses of library code found (for --small)
    small = collections.defaultdict(list)           # length -> small library bodies (for --small)
    small_seen = set()
    for lib in args.libs:
        data = open(lib, "rb").read()
        total = found = unique = skipped = 0
        seen_bodies = set()  # dedupe identical masked bodies, not names: same-named functions in other
                             # members, and MASM sections all called ".text#1", must still be tried
        for member, obj in archive_members(data):
            for name, body, mask in coff_code_sections(obj, args.data):
                if args.small and (body, mask) not in small_seen and body and \
                        (len(body) < args.min or len(pattern(body, mask)[1]) < 6):
                    small_seen.add((body, mask))
                    small[len(body)].append((body, mask, name, os.path.basename(lib), member))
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
                        known.add(va)
                        covered[sname].update(range(va, va + len(body)))
                        hits_out.append((f"{va:#010x}", name, os.path.basename(lib), member, len(body), len(locs)))
                    if args.verbose:
                        print(f"    {name:50} {[f'{s}:{v:#x}' for s, v in locs][:3]}")
                elif args.verbose:
                    print(f"    {name:50} --")
        print(f"{os.path.basename(lib):18} functions>={args.min}B: {total:5}  found: {found:5}  "
              f"(unique {unique})  no-anchor: {skipped}")
    if args.small:
        import harness       # (function starts; imported here so the plain pass needs no build/ inputs)
        funcs = function_extents(x, harness.original_function_starts())
        res, rounds = match_small(funcs, small, known)
        nsmall = sum(len(v) for v in small.values())
        print(f"\nsmall pass: {len(res)} new small library functions ({nsmall} small library bodies, "
              f"{len(funcs)} XBE functions, {rounds} rounds)")
        syms = symbols_csv(harness.ROOT)
        game_lo, game_hi = GAME_TEXT
        for va in sorted(res):
            symbol, lib, member, size, others = res[va]
            covered[next((s for s, sva, sd in secs if sva <= va < sva + len(sd)), "?")].update(range(va, va + size))
            hits_out.append((f"{va:#010x}", symbol, lib, member, size, 1))
            in_text = game_lo <= va < game_hi
            if in_text or args.verbose:
                sy = syms.get(va)
                ltcg = any(lo <= va < hi for lo, hi in harness.LTCG_REGIONS)
                print(f"    {va:#010x} {size:3}B {symbol:40} {lib}:{os.path.basename(member)}"
                      + (f" (or {others} other)" if others else "")
                      + ("  [.text, LTCG game region]" if ltcg else "  [.text]" if in_text else "")
                      + (f"  symbols.csv: {sy[0]} ({sy[1]})" if sy else ""))
        nt = sum(1 for va in res if game_lo <= va < game_hi)
        ng = sum(1 for va in res if any(lo <= va < hi for lo, hi in harness.LTCG_REGIONS))
        print(f"  in .text {game_lo:#x}-{game_hi:#x}: {nt}; inside the LTCG game regions (counted as game "
              f"functions): {ng}")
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
