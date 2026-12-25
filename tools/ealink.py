"""Link the EA online SDK objects (src/eaonline) in the place of the game's own code and data (p4x).

usage: python tools/ealink.py [--no-compile] [--obj TU=PATH ..] [--order TU,TU,..] [--out DIR] [-v]

tools/delink.py cuts default.xbe into blobs and lets the linker recompute every address. This tool does the same with
one difference: the EA SDK's ranges (its functions, constants, strings, data and zero data, RANGES below) are left out
of the blobs, and the 26 native objects compiled from src/eaonline stand in their place. The blobs refer to our symbols
where the game refers into those ranges, and our objects refer to the blobs (CRT, XDK, the game's allocator). Then
  1. the linked image is compared with the XBE, byte for byte, in the ranges and in everything else;
  2. a symbol of ours that does not stand at the game's address is listed (the first per object explains the rest);
  3. imagebld makes an XBE of it, whose section digests are checked, and tools/xbe_finalize.py prints the SHA-1.
Every symbol's game address comes from the relocation fields of the game's code (tools/earaw.py), not from a list.
The strings the SDK shares with other code (/GF, folded by the linker to the first copy) and the one getter the linker
folded into the game's (0x1B35F0, /OPT:ICF) are COMDATs of the blob object, as they were in the original link.
Output: build/ealink/ (objects, ealink.map, default.xbe, default.final.xbe). About 15 s. Exit code 0 only if the
whole image is identical.
"""
import argparse
import bisect
import csv
import os
import re
import struct
import subprocess
import sys
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import earaw  # noqa: E402
import repo_paths  # noqa: E402
import xdk  # noqa: E402
from blobrelink import (CNT_INIT, GENERATED, INSERTED, MEM_DISCARDABLE, MEM_READ, MEM_WRITE,  # noqa: E402
                        chars_for, imagebld_args, kernel_ordinal_names, verify_sections)
from coff import Coff  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = xdk.ROOT
FLAGS = ["/nologo", "/c", "/O2", "/Ob1", "/G6", "/GF", "/Gy", "/arch:SSE", "/D_XBOX", "/DNDEBUG"]
# what these objects fill: (kind, first address, address of the blob behind it)
RANGES = [("text", 0x210710, 0x2276E9), ("rdata", 0x36F7E8, 0x3710D4), ("data", 0x3C5DA0, 0x3C5ED0),
          ("bss", 0x41CD30, 0x41D160)]
# functions of ours the linker folds into an equal one of the game (ICF): (address, size)
FOLDED = [(0x1B35F0, 8)]


def in_ranges(va):
    return next((k for k, a, b in RANGES if a <= va < b), None)


def compile_all(out):
    objs = {}
    for src in earaw.sources():
        tu = os.path.basename(src)[:-4]
        o = os.path.join(out, tu + ".obj")
        r = xdk.run("cl", [*FLAGS, "/I" + os.path.join(ROOT, "include"), "/I" + os.path.join(ROOT, "src"), src,
                           "/Fo" + o], capture_output=True, text=True)
        if r.returncode:
            sys.exit("%s does not compile:\n%s" % (tu, (r.stdout + r.stderr)[-1500:]))
        objs[tu] = o
    return objs


class Pieces:
    """Cuts the XBE's sections into the sections of the blob object."""

    def __init__(self, x):
        self.x = x
        self.iat = x.kthunk
        n = 0
        while struct.unpack_from("<I", x.read_va(x.kthunk + 4 * n, 4))[0]:
            n += 1
        self.nthunk = n
        self.iat_end = x.kthunk + 4 * (n + 1)

    def cut(self, comdats):
        """[(section dict, start, end, output name, comdat symbol or None)] in address order; comdats = {va: (size, name)}"""
        out = []
        for s in self.x.sections:
            if s["name"] in INSERTED or s["name"] in GENERATED:
                continue
            lo, hi = s["va"], s["va"] + s["vsize"]
            if s["name"] == ".rdata":
                lo = self.iat_end
            marks, holes = {lo, hi}, [(a, b, k) for k, a, b in RANGES if lo <= a < hi]
            for a, b, _ in holes:
                marks |= {a, b}
            for va, (size, _) in comdats.items():
                if lo <= va < hi:
                    marks |= {va, va + size}
            marks = sorted(marks)
            for a, b in zip(marks, marks[1:]):
                if any(p <= a < q for p, q, _ in holes):
                    continue
                last = max((k for p, q, k in holes if a >= q), key=lambda k: [r[0] for r in RANGES].index(k), default="")
                name = s["name"]
                if s["name"] == ".data" and last == "bss":
                    name = ".bss$z"
                elif last:
                    name += "$z"
                out.append((s, a, b, name, comdats[a][1] if a in comdats else None))
        return out


def link(x, objs, order, out, verbose):
    img = earaw.Image()
    c, bad = earaw.run(objs=objs)
    if bad:
        print("earaw: %d rows; a symbol with two addresses cannot be linked" % bad)
    where = {n: next(iter(w)) for n, w in c.where.items() if ":" not in n}
    parsed = {tu: earaw.Obj(p) for tu, p in objs.items()}
    # an annotation may name `Fn` where the object has `_Fn`
    home = {}
    for tu, o in parsed.items():
        for f in earaw.sources():
            if os.path.basename(f)[:-4] == tu:
                for va, n in earaw.annotations(f):
                    h = o.find(n)
                    real = next((k for k, v in o.by.items() if v is h), n)
                    home[real] = va
    home.update({n: a for u in c.used.values() for n, a in u.items() if not n.startswith("$")})
    public = {n for o in parsed.values() for n, v, sn, t, cl in o.sym.values() if sn > 0 and cl == 2}
    undefined = {n for o in parsed.values() for n, v, sn, t, cl in o.sym.values() if sn == 0 and cl == 2} - public
    inside = sorted((a, n) for n, a in home.items() if in_ranges(a) and n in public)
    strings = {}
    for o in parsed.values():
        for n, (v, sn, _) in o.by.items():
            if n.startswith("??_C@") and n in home and not in_ranges(home[n]):
                size = len(o.raw(sn)[0])
                strings[home[n]] = (size, n)
    comdats = dict(strings)
    comdats.update({va: (size, "_f_%08x" % va) for va, size in FOLDED})

    funcs = {int(r["va"], 16) for r in csv.DictReader(open(repo_paths.build_map("functions.csv")))}
    relocs = [(int(r["site_va"], 16), r["type"], int(r["target_va"], 16))
              for r in csv.DictReader(open(repo_paths.build_map("relocs.csv")))]
    pc = Pieces(x)
    pieces = pc.cut(comdats)
    starts = [p[1] for p in pieces]
    ords = kernel_ordinal_names()
    thunks = struct.unpack("<%dI" % pc.nthunk, x.read_va(x.kthunk, 4 * pc.nthunk))
    first_va, lost = min(s["va"] for s in x.sections), []

    def piece_of(va):
        i = bisect.bisect_right(starts, va) - 1
        if i >= 0 and va < pieces[i][2]:
            return i
        return i if i >= 0 and va == pieces[i][2] else None

    def symbol(t):
        """(name, addend) for a target address"""
        if pc.iat <= t < pc.iat_end - 4 and (t - pc.iat) % 4 == 0:
            return "__imp_" + ords[thunks[(t - pc.iat) // 4] & 0xFFFF], 0
        if in_ranges(t):
            i = bisect.bisect_right(inside, (t, "\x7f")) - 1
            if i < 0 or in_ranges(inside[i][0]) != in_ranges(t):
                lost.append(t)
                return "_d_%08x" % t, 0
            return inside[i][1], t - inside[i][0]
        return ("_f_%08x" if t in funcs else "_d_%08x") % t, 0

    names = [s["name"] for s in x.sections]
    first_data = names.index(".rdata")
    c0 = Coff()
    defs, per, plain = {}, {}, set()
    for site, typ, tgt in relocs:
        i = piece_of(site)
        if i is None or in_ranges(site) or pc.iat <= site < pc.iat_end or tgt < first_va:
            continue
        if piece_of(tgt) is None and not in_ranges(tgt) and not pc.iat <= tgt < pc.iat_end:
            continue                                                               # no address (as in delink.py)
        name, add = symbol(tgt)
        if name[:3] in ("_f_", "_d_"):
            defs[name] = tgt
        per.setdefault(i, []).append((site, typ, name, add))
    for n in undefined:
        if n.startswith("__imp_"):
            continue
        if n in where and not in_ranges(where[n]):
            defs[n] = where[n]
    byp = {}
    for n, va in defs.items():
        i = piece_of(va)
        if i is not None and not in_ranges(va):
            byp.setdefault(i, []).append((va, n))
        else:
            plain.add(n)
    for i, (s, lo, hi, name, comdat) in enumerate(pieces):
        rend = s["va"] + s["rsize"]
        if name == ".bss$z":
            idx = c0.section(name, None, Coff.BSS & ~0xF00000 | Coff.align_flag(1), size=hi - lo)
            data = None
        else:
            data = bytearray(x.read_va(lo, max(0, min(hi, rend) - lo)) if lo < rend else b"")
            data += bytes(hi - lo - len(data))
            chars = chars_for(s["name"], s["flags"], names.index(s["name"]) < first_data)
            if any(lo == b for _, _, b in RANGES if not b & 3):     # what follows our last string starts on a dword
                chars = chars & ~0xF00000 | Coff.align_flag(4)
            fold = lo in dict(FOLDED)
            if fold:              # as the compiler writes a function: the linker folds only sections whose flags agree
                chars = Coff.CODE
            idx = c0.section(name, data, chars, comdat=1 if fold else 2 if comdat else 0)
            if fold:              # and whose checksums do
                c0.sections[-1]["checksum"] = zlib.crc32(bytes(data), 0xFFFFFFFF) ^ 0xFFFFFFFF
            if comdat:
                c0.symbol(comdat, idx, 0)
        for site, typ, sym, add in per.get(i, ()):
            struct.pack_into("<i", data, site - lo, add)
            c0.reloc(idx, site - lo, sym, Coff.DIR32 if typ == "DIR32" else Coff.REL32)
        for va, n in byp.get(i, ()):
            if n != comdat:
                c0.symbol(n, idx, va - lo)
        if lo <= x.entry < hi:
            c0.symbol("_blob_entry", idx, x.entry - lo)
        if lo <= x.hdr["tls_addr"] < hi:
            c0.symbol("__tls_used", idx, x.hdr["tls_addr"] - lo)
    blob = os.path.join(out, "blob.obj")
    c0.write(blob)
    if lost:
        print("the game refers to %d places in the ranges that no symbol of ours covers: %s"
              % (len(set(lost)), " ".join("0x%X" % t for t in sorted(set(lost))[:20])))

    impo = os.path.join(out, "imports.obj")
    exe, mapf = os.path.join(out, "default.exe"), os.path.join(out, "ealink.map")
    # (default.map would be read by imagebld, which makes an .XTLID section of its own when it finds XAPI names in it)

    def one_link(copies):
        """links with this many more copies of the FOLDED functions; True when the linker kept the game's"""
        imp, include = Coff(), []
        si = imp.section(".idref", bytes(4 * pc.nthunk), CNT_INIT | MEM_READ | MEM_DISCARDABLE)
        for i, t in enumerate(thunks):
            imp.reloc(si, 4 * i, "__imp_" + ords[t & 0xFFFF])
        libs = b"".join(struct.pack("<8s4H", n.encode(), mj, mn, bd, fl) for n, mj, mn, bd, fl in x.libs)
        imp.section(".XBLD$V", libs, CNT_INIT | MEM_READ | MEM_WRITE | MEM_DISCARDABLE | Coff.align_flag(4))
        for va, size in FOLDED:
            data = x.read_va(va, size)
            for k in range(copies):
                i = imp.section(".text", data, Coff.CODE, comdat=1)
                imp.sections[-1]["checksum"] = zlib.crc32(data, 0xFFFFFFFF) ^ 0xFFFFFFFF
                imp.symbol("_fold%d_%08x" % (k, va), i, 0)
                include.append("/INCLUDE:_fold%d_%08x" % (k, va))
        imp.write(impo)
        if os.path.exists(exe):
            os.remove(exe)
        r = xdk.run("link", ["/nologo", "/MACHINE:I386", "/SUBSYSTEM:XBOX", "/NODEFAULTLIB", "/ENTRY:blob_entry",
                             "/OPT:REF", "/OPT:ICF", *include, "/MAP:" + mapf, "/OUT:" + exe, impo, blob,
                             *[objs[t] for t in order], "xboxkrnl.lib"], capture_output=True, text=True)
        for line in (r.stdout + r.stderr).strip().splitlines()[:25]:
            print("link: " + line)
        if not os.path.exists(exe):
            sys.exit("the link failed")
        with open(mapf, errors="replace") as f:
            text = f.read()
        t0 = next(s["va"] for s in x.sections if s["name"] == ".text")
        return all(re.search(r"0001:%08x\s+_f_%08x\s" % (va - t0, va), text) for va, _ in FOLDED)

    # Which of several equal functions the linker keeps is the outcome of a sort over all functions of the link (with
    # five copies the middle one, build/reports/p4x.txt), so here it depends on what else is linked. In the game it is
    # one of the game's own thirty copies. More copies, all dropped by the fold, are added until it is the game's here.
    copies = next((k for k in range(10) if one_link(k)), None)
    print("copies of the folded functions added: %s" % ("none works (up to 9)" if copies is None else copies))
    return exe, mapf, home, parsed


def pe_text_va(exe):
    """where the PE has its .text (imagebld moves the whole image by one distance)"""
    d = open(exe, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    n, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
    base = struct.unpack_from("<I", d, pe + 52)[0]
    for i in range(n):
        name, _vs, va = struct.unpack_from("<8s2I", d, pe + 24 + opt + 40 * i)
        if name.rstrip(b"\0") == b".text":
            return base + va
    raise ValueError("no .text")


def memory(x, a, b):
    """the bytes [a, b) of an XBE in memory: zeros behind a section's raw data, 0xEE where there is no section"""
    for s in x.sections:
        if s["va"] <= a < s["va"] + s["vsize"]:
            end = min(b, s["va"] + s["vsize"])
            raw = s["va"] + s["rsize"]
            r = x.read_va(a, max(0, min(end, raw) - a)) if a < raw else b""
            return (r + bytes(end - a - len(r))).ljust(b - a, b"\xEE")
    return b"\xEE" * (b - a)


def compare(x, new, exe, mapf, home, parsed, order, verbose):
    delta = pe_text_va(exe) - next(s["va"] for s in x.sections if s["name"] == ".text")

    def ours(a, b):
        return memory(new, a, b)

    def game(a, b):
        return memory(x, a, b)

    total = 0
    print("\nbytes that differ from the XBE:")
    for k, a, b in RANGES:
        p, q = ours(a, b), game(a, b)
        d = [i for i in range(b - a) if p[i] != q[i]]
        total += len(d)
        print("  %-5s 0x%X-0x%X  %6d of %6d%s" % (k, a, b, len(d), b - a, "  first at 0x%X" % (a + d[0]) if d else ""))
    n = rest = 0
    first = []
    for s in x.sections:
        if s["name"] in INSERTED or s["name"] in GENERATED:
            continue
        a, b = s["va"], s["va"] + s["vsize"]
        p, q = ours(a, b), game(a, b)
        if p == q:
            n += b - a
            continue
        d = [i for i in range(b - a) if p[i] != q[i] and not in_ranges(a + i)]
        n, rest = n + b - a, rest + len(d)
        if d:
            first.append("%s 0x%X" % (s["name"], a + d[0]))
    print("  rest of the image         %6d of %7d%s" % (rest, n, "  first: " + ", ".join(first) if first else ""))
    at = {}
    for line in open(mapf, errors="replace"):
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S+)", line)
        if m:
            at.setdefault((m.group(1), m.group(3)), int(m.group(2), 16) - delta)
            at.setdefault(m.group(1), int(m.group(2), 16) - delta)
    miss = 0
    for tu in order:
        o, rows = parsed[tu], []
        for n, (v, sn, _) in o.by.items():
            if n in home:
                a = at.get((n, tu + ".obj"), at.get(n))
                if a is not None and a != home[n]:
                    rows.append((home[n], n, a))
        rows.sort()
        miss += len(rows)
        for va, n, a in rows if verbose else rows[:3]:
            print("  %s: %s stands at 0x%X, the game's at 0x%X (%+d)" % (tu, n, a, va, a - va))
        if len(rows) > 3 and not verbose:
            print("  %s: %d more" % (tu, len(rows) - 3))
    drop = [(tu, n) for tu in order for n, (v, sn, t) in parsed[tu].by.items() if t == 0x20 and n not in at]
    if drop:
        print("  not in the image: " + ", ".join("%s (%s)" % (n, tu) for tu, n in drop if not n.startswith("$"))[:600])
    return total + rest, miss


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--no-compile", action="store_true", help="use the objects of the last run")
    ap.add_argument("--obj", action="append", default=[], metavar="TU=PATH", help="take this object for the file TU")
    ap.add_argument("--order", default="", help="link order (default: by the first annotated address)")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "ealink"))
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    x = Xbe(repo_paths.orig("default.xbe"))
    objs = {os.path.basename(f)[:-4]: os.path.join(a.out, os.path.basename(f)[:-4] + ".obj") for f in earaw.sources()} \
        if a.no_compile else compile_all(a.out)
    objs.update(o.split("=", 1) for o in a.obj)
    order = [t for t in a.order.split(",") if t] or \
        [os.path.basename(f)[:-4] for f in sorted(earaw.sources(), key=lambda f: min(earaw.annotations(f))[0])]
    exe, mapf, home, parsed = link(x, objs, order, a.out, a.v)
    xbe_out = os.path.join(a.out, "default.xbe")
    r = xdk.run("imagebld", imagebld_args(x, exe, xbe_out, a.out), capture_output=True, text=True)
    if r.returncode:
        print(r.stdout + r.stderr)
        return 1
    diff, miss = compare(x, Xbe(xbe_out), exe, mapf, home, parsed, order, a.v)
    print("%d bytes differ, %d symbols stand elsewhere" % (diff, miss))
    if diff:
        return 1
    verify_sections(x, Xbe(xbe_out))
    return subprocess.call([sys.executable, os.path.join(ROOT, "tools", "xbe_finalize.py"), xbe_out,
                            os.path.join(a.out, "default.final.xbe")], cwd=ROOT)


if __name__ == "__main__":
    sys.exit(main())
