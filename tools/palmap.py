"""PC port: where the European release's default.xbe has the data that the port expects at the USA release's addresses.

usage: python tools/palmap.py [--pal build/pal/default.xbe] [--write] [--left]

Compares the two executables and makes port/platform/palmap.inc, which port/platform/palxbe.cpp loads a PAL default.xbe with: addresses
only, no values of the game. Without --write it only reports. --left lists every dword that still differs from the USA executable after
the loading, with the symbol it is in: these are the values that the PAL release really has different.

The PAL default.xbe (SHA-1 8b898f43583179aca4058187be9afa4580ccb508) comes out of its disc image:
    B3_ISO=<PAL image> python tools/xdvdfs.py extract /default.xbe build/pal/default.xbe

What the table holds (docs/research/pc-port.md "The PAL release"):
  kPalSegments   the distance between an object's two addresses, by USA address
  kPalNotPtr     sites of config/port_pointers.csv that hold no pointer, though the PAL value looks like one
  kPalFix        sites whose object PAL has elsewhere (class tables are in another order): the USA address to store, or 0
  kPalTexts      numbers that are one higher: of texts (PAL has one more, 0xB22) and of a message box's answers (one more, DISCONNECT)
  kPalCtors      the constructors among the start-up calculations (.CRT$XCU), whose other results only move
  kPalScreens    the class tables that the screen manager's constructor stores: in the PAL release they and its members lie elsewhere
"""
import argparse
import bisect
import collections
import csv
import difflib
import hashlib
import multiprocessing
import os
import struct
import sys

import numpy as np

import repo_paths

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PAL_SHA1 = "8b898f43583179aca4058187be9afa4580ccb508"
OUT = os.path.join(ROOT, "port", "platform", "palmap.inc")
CODE_LO, DATA_LO, DATA_HI = 0x11000, 0x2CC200, 0x76C000     # USA: .text, the libraries' sections, the end of .bss
POINTER_HI = 0x779400                                       # the last section's end: pointers go further than the port's copy
# PAL has one more answer in message boxes (4, DISCONNECT, in g_buttonTextIds) and one more kind of them (7, CANCEL / DISCONNECT, in
# g_promptButtons). Without the two the tables are the USA release's, when the answers behind it get one lower.
ANSWERS = (0x3EBC98, 0x3EBCE8)
# USA from, to, PAL's distance; None: to be found out
LAYOUT = ((0x2CC200, 0x36B7C0, 0x3A0), (0x36B7C0, 0x3B2354, None), (0x3B2360, 0x3B2390, 0x3C0), (0x3BFDB0, 0x3EBC5C, None),
          (0x3EBC5C, 0x3EBC6C, 0x3C4), (0x3EBC6C, 0x3EBCD0, 0x3C8), (0x3EBCD0, 0x3EBCE8, 0x3D0), (0x3EBCE8, 0x41A7AC, None),
          # .bss: the start-up calculations fill it in the same order, and identical functions of both releases name the same distances.
          # 0x56E318 is only in the USA release; PAL's first 12 bytes (three functions of a library) only there
          (0x41A7CC, 0x56E318, 0x3C0), (0x56E31C, 0x56E33C, 0x3BC), (0x56E33C, 0x56E398, 0x3C0), (0x56E398, 0x56E39C, 0x360),
          (0x56E39C, 0x56EA90, 0x3BC), (0x56EA90, 0x57072C, 0x3B8), (0x57072C, 0x570730, 0x3C4), (0x570730, 0x57073C, 0x3B4),
          (0x57073C, 0x571550, 0x3B8),(0x571550, 0x754D40, 0x3B0), (0x754D40, POINTER_HI, 0x3C0))
XCU, XCU_SHIFT = (0x3B2390, 0x3BFDB0), 0x3C0
RDATA_STEP = 0x386738                                       # from here on .rdata is 0x3C0 higher, before it 0x3A0
CLASS_TABLES = (0x3A9000, 0x3ACC00)
TEXT_NEW, TEXT_END =0xB22, 0xF93
SHIFTS = list(range(0x380, 0x3F4, 4))


def image(path):
    with open(path, "rb") as f:
        d = f.read()
    u32 = lambda o: struct.unpack_from("<I", d, o)[0]
    im, h = bytearray(0x790000), u32(0x120) - 0x10000
    for i in range(u32(0x11C)):
        va, _, raw, size = struct.unpack_from("<4I", d, h + i * 56 + 4)
        im[va:va + size] = d[raw:raw + size]
    return im


def w(im, a):
    return struct.unpack_from("<I", im, a)[0]


def is_code(v):
    return CODE_LO <= v < DATA_LO + 0x3A0


def is_data(v):
    return DATA_LO <= v < POINTER_HI


def text_change(x, y):
    """how y is x with a text number one higher: 0 not at all, 4 the dword, 2 its low half, 3 its high half"""
    if TEXT_NEW <= x < TEXT_END and y == x + 1:
        return 4
    for kind, s in ((2, 0), (3, 16)):
        if TEXT_NEW <= (x >> s & 0xFFFF) < TEXT_END and y == x + (1 << s):
            return kind
    return 0


def align(u, p, lo, hi, sites):
    """[(from, to, shift)]: for each dword the distance at which PAL has the same, changing it as seldom as possible"""
    n = (hi - lo + 3) // 4
    a = np.frombuffer(bytes(u[lo:lo + n * 4]), "<u4").astype(np.int64)
    is_site = np.array([lo + i * 4 in sites for i in range(n)])
    cost = np.zeros((len(SHIFTS), n))
    for k, s in enumerate(SHIFTS):
        b = np.frombuffer(bytes(p[lo + s:lo + s + n * 4]), "<u4").astype(np.int64)
        text = np.zeros(n, bool)
        for i in np.nonzero((b - a == 1) | (b - a == 0x10000))[0]:
            text[i] = text_change(int(a[i]), int(b[i])) != 0
        code = is_site & (a >= CODE_LO) & (a < DATA_LO) & (b >= CODE_LO) & (b < DATA_LO + 0x3A0)
        data = is_site & (a >= DATA_LO) & (a < DATA_HI) & (b - a >= 0x300) & (b - a <= 0x500)
        cost[k] = np.where((a == b) | text | code | data, 0.0, 1.0)
        # memory full of zeros fits every distance: the ordinary one then
        usual = np.where(lo + np.arange(n) * 4 < RDATA_STEP, 0x3A0, 0x3C0)
        cost[k] += np.where(s == usual, 0.0, 0.0005)
    best, came = cost[:, 0].copy(), np.zeros((n, len(SHIFTS)), np.int16)
    here = np.arange(len(SHIFTS))
    for i in range(1, n):
        m = int(best.argmin())
        jump = best[m] + 2.5 < best
        came[i] = np.where(jump, m, here)
        best = np.where(jump, best[m] + 2.5, best) + cost[:, i]
    k, out = int(best.argmin()), []
    for i in range(n - 1, -1, -1):
        if out and out[-1][2] == SHIFTS[k]:
            out[-1][0] = lo + i * 4
        else:
            out.append([lo + i * 4, min(lo + i * 4 + 4, hi), SHIFTS[k]])
        k = int(came[i][k])
    return [tuple(x) for x in reversed(out)]


def initialisers(args):
    """the writes of one executable's .CRT$XCU table in order: [(address or initialiser, size, value)], size 0 = a constructor"""
    import capstone
    import portxcu
    path, lo, hi = args
    xbe, md = portxcu.Xbe(path), capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    read, byte = xbe.read, xbe.byte

    def ahead(va, n):                   # is_ctor looks 0x800 bytes ahead, which can be past the end of .text
        if n != 0x800:
            return read(va, n)
        r = bytearray()
        try:
            for i in range(n):
                r.append(byte(va + i))
        except portxcu.Unknown:
            pass
        return bytes(r)
    xbe.read = ahead
    machine, out = portxcu.Machine(xbe), []
    for slot in range(lo, hi, 4):
        fn = struct.unpack("<I", read(slot, 4))[0]
        if fn and portxcu.is_ctor(md, xbe, fn):
            out.append((fn, 0, slot))
        elif fn:
            out += machine.run(md, fn)
    return out


def screen_tables(path):
    """[(address, class table)]: what the screen manager's constructor stores in the USA release"""
    import capstone
    import portxcu
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    return [(at, value) for (at, _, value) in portxcu.vtable_stores(md, portxcu.Xbe(path), next(iter(portxcu.VTABLE_CTORS)))]


def compare_initialisers(a, b, to_usa):
    """(constructors [(PAL, USA)], report): do PAL's writes, moved, end up where the USA release has the same values?"""
    key = lambda x: ("ctor",) if x[1] == 0 else ("ptr", x[1]) if x[1] & 0x100 else (x[2], x[1])
    lines, ctors, good = [], [], 0
    for op, i, j, k, m in difflib.SequenceMatcher(None, [key(x) for x in a], [key(x) for x in b], autojunk=False).get_opcodes():
        if op != "equal":
            lines.append(f"  start-up calculations {op}: USA {[(hex(x[0]), x[1], hex(x[2])) for x in a[i:j]]} PAL {[(hex(x[0]), x[1], hex(x[2])) for x in b[k:m]]}")
            continue
        for x, y in zip(a[i:j], b[k:m]):
            if x[1] == 0:
                ctors.append((y[0], x[0]))
            elif to_usa(y[0]) != x[0] or x[1] & 0x100 and to_usa(y[2]) != x[2]:
                lines.append(f"  WRONG: PAL writes {y[0]:#x} = {y[2]:#x}, the USA release {x[0]:#x} = {x[2]:#x}")
            else:
                good += 1
    lines.insert(0, f"  {good} writes go to the right address")
    return ctors, lines


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--pal", default=os.path.join(repo_paths.INPUT_ROOT, "build", "pal", "default.xbe"))
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--left", action="store_true")
    a = ap.parse_args()
    usa = repo_paths.orig("default.xbe")
    if not os.path.exists(a.pal):
        sys.exit(f"{a.pal} is missing: take it out of the PAL disc image (see the top of this file)")
    with open(a.pal, "rb") as f:
        if hashlib.sha1(f.read()).hexdigest() != PAL_SHA1:
            sys.exit(f"{a.pal} is not the PAL release's default.xbe")
    pool = multiprocessing.Pool(2)
    job = pool.map_async(initialisers, [(usa, *XCU), (a.pal, XCU[0] + XCU_SHIFT, XCU[1] + XCU_SHIFT)])
    u, p = image(usa), image(a.pal)
    with open(os.path.join(ROOT, "config", "port_pointers.csv"), newline="") as f:
        sites = {int(r["site_va"], 16): int(r["code"], 16) if r["code"] else 0 for r in csv.DictReader(f)}

    segs = []
    for lo, hi, shift in LAYOUT:
        segs += [(lo, hi, shift)] if shift else align(u, p, lo, hi, sites)
    by_pal = sorted((lo + s, hi + s, s) for lo, hi, s in segs)
    starts = [x[0] for x in by_pal]

    def to_usa(v):
        """as PalToUsa in port/platform/palxbe.cpp: 0 for what only PAL has"""
        i = bisect.bisect_right(starts, v) - 1
        return v - by_pal[i][2] if i >= 0 and v < by_pal[i][1] else 0

    # the loading, as port/platform/palxbe.cpp does it
    out = bytearray(u)
    out[DATA_LO:DATA_HI] = bytes(DATA_HI - DATA_LO)
    for lo, hi, s in segs:
        hi = min(hi, DATA_HI)
        out[lo:hi] = p[lo + s:hi + s]
    not_ptr, fix, texts = [], [], []
    for site in sorted(sites):
        if XCU[0] <= site < XCU[1] or not DATA_LO <= site < DATA_HI:
            continue
        x, y = w(u, site), w(out, site)
        if sites[site]:
            struct.pack_into("<I", out, site, sites[site])
        elif is_data(y):
            if x == y:
                not_ptr.append(site)
            elif to_usa(y) == x:
                struct.pack_into("<I", out, site, x)
            elif is_data(x) and (0x300 <= y - x <= 0x500 or CLASS_TABLES[0] <= x < CLASS_TABLES[1] and CLASS_TABLES[0] <= y < CLASS_TABLES[1]):
                fix.append((site, x))
                struct.pack_into("<I", out, site, x)
            else:
                not_ptr.append(site)
    for site in range(0x36B7C0, 0x41A7AC, 4):               # (the last section's start to the end of .data's initial values)
        x, y = w(u, site), w(out, site)
        if x == y or XCU[0] - 0x3C <= site < XCU[1]:
            continue
        kind = 4 if ANSWERS[0] <= site < ANSWERS[1] and y == x + 1 else text_change(x, y)
        if kind:
            texts.append((site + (2 if kind == 3 else 0), 4 if kind == 4 else 2))
            struct.pack_into("<I", out, site, x)
        elif x == 0 and is_code(y) and sites.get(site - 4) and sites.get(site + 4):
            fix.append((site, 0))                           # the gap between two class tables
            struct.pack_into("<I", out, site, 0)
    runs = []
    for at, size in texts:
        if runs and runs[-1][3] == size and (runs[-1][2] == 1 or at - runs[-1][0] == runs[-1][1] * runs[-1][2]):
            if runs[-1][2] == 1:
                runs[-1][1] = at - runs[-1][0]
            if at - runs[-1][0] == runs[-1][1] * runs[-1][2] and runs[-1][1] <= 64:
                runs[-1][2] += 1
                continue
            runs[-1][1] = 0
        runs.append([at, 0, 1, size])
    print(f"segments {len(segs)}, not pointers {len(not_ptr)}, moved objects {len(fix)}, text numbers {len(texts)} in {len(runs)} runs")
    left = [x for x in range(0x36B7C0, 0x41A7AC, 4) if w(u, x) != w(out, x) and not XCU[0] <= x < XCU[1]]
    print(f"dwords of .rdata and .data that PAL has different: {len(left)}")
    if a.left:
        names = {}
        with open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8", newline="") as f:
            for r in csv.reader(f):
                if r and r[0].startswith("0x"):
                    names[int(r[0], 16)] = r[1]
        keys = sorted(names)
        for x in left:
            k = keys[bisect.bisect_right(keys, x) - 1]
            note = " (code address)" if is_code(w(u, x)) and is_code(w(out, x)) else ""
            print(f"  {x:#x} {names[k]}+{x - k:#x}: {w(u, x):#x} -> {w(out, x):#x}  {bytes(u[x:x + 4])!r} {bytes(out[x:x + 4])!r}{note}")
    first, second = job.get(200)
    pool.close()
    ctors, lines = compare_initialisers(first, second, to_usa)
    print(f"start-up calculations: {len(first)} writes USA, {len(second)} PAL; {len(ctors)} constructors")
    print("\n".join(lines[:40]))
    if not a.write:
        return
    L = ["// Generated by tools/palmap.py from the two executables: addresses only. Do not edit.",
         "static const PalSegment kPalSegments[] = {   // USA from, to, PAL's distance"]
    L += [f"    {{{lo:#x}, {hi:#x}, {s:#x}}}," for lo, hi, s in segs]

    def block(head, items, per):
        L.append("};")
        L.append(head)
        for i in range(0, len(items), per):
            L.append("    " + " ".join(items[i:i + per]))
    block("static const unsigned kPalNotPtr[] = {", [f"{x:#x}," for x in not_ptr], 12)
    block("static const PalFix kPalFix[] = {         // USA site, USA address", [f"{{{s:#x}, {v:#x}}}," for s, v in sorted(fix)], 5)
    block("static const PalTexts kPalTexts[] = {     // USA address, step, count, bytes", [f"{{{x:#x}, {s}, {n}, {z}}}," for x, s, n, z in runs], 5)
    block("static const PalFix kPalCtors[] = {       // PAL initialiser, USA initialiser", [f"{{{y:#x}, {x:#x}}}," for y, x in ctors], 4)
    block("static const PalFix kPalScreens[] = {     // USA address in g_screenMgr, its class table", [f"{{{x:#x}, {v:#x}}}," for x, v in screen_tables(usa)], 5)
    L.append("};")
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(L) + "\n")
    print("wrote", os.path.relpath(OUT, ROOT))


if __name__ == "__main__":
    main()
