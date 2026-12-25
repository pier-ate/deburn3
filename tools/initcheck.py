"""Start values of our global objects against the game's (b4x): data the instruction compare never looks at.

A function that reads a global MATCHes whatever the global holds. b3x found g_unitX (1, 0, 0, 0) and g_netWorldMargin (50, 50, 50, 0)
as zeros in our link: their class CVec4 has a constructor, so tools/datadefs.py can write no constant initialiser and leaves a bare
definition. The PC port takes the bytes from the XBE by address, so no play test shows it. This tool reads a FINISHED
whole-program link (tools/ltcgfull.py, tools/relink.py) and compares every data object of the map that has a game address.

usage: python tools/initcheck.py [DIR] [--all] [--name S ..] [--out F]          no compile, no link; ~20 s
           DIR = a finished ltcgfull or relink directory (default: as tools/addrcheck.py)
           --all also prints the counted-only classes (STANDIN, STATIC-HERE)

Both sides are read twice: the bytes in the file, and the bytes after the C++ start-up initialisers have run (.CRT$XC*, emulated;
the game's come from tools/xcuvals.py). Pointers are compared by the function or object they reach.

Classes (build/reports/initcheck.tsv: class, address, name, object file, offset, game, ours, detail):
  VALUE        after start-up our object holds other bytes than the game's: wrong for whoever reads it first
  CTOR         the same value, but the game has it in the file and ours is made by a start-up initialiser (a class with a
               constructor): it needs an aggregate definition of the same decorated name
  STATIC-HERE  the reverse: ours is in the file, the game computes it at start-up
  POINTER      a pointer reaches another function or object than the game's
  STANDIN      the object has no definition in src/: a stand-in of ltcgfull.py or tools/undefobj.py holds zeros. The detail says
               whether the game's bytes are static, and `class type` where a definition may meet the CTOR problem
config/initcheck_ignore.txt: `0x<address> # reason`, rows that were read and are right. Exit code 1 while a VALUE, CTOR or POINTER row
is left that it does not explain.
"""
import argparse
import bisect
import collections
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import addrcheck  # noqa: E402
import datacheck  # noqa: E402
import repo_paths  # noqa: E402
import xcuvals  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = repo_paths.ROOT
OUT = os.path.join(ROOT, "build", "reports", "initcheck.tsv")
IGNORE = os.path.join(ROOT, "config", "initcheck_ignore.txt")
DATA = (0x36B7C0, 0x76B940)
COUNT_ONLY = ("STANDIN", "STATIC-HERE")
MAPROW = re.compile(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S+)\s*$")


def ignored():
    out = {}
    if os.path.exists(IGNORE):
        for line in open(IGNORE, encoding="utf-8"):
            m = re.match(r"\s*0x([0-9a-fA-F]+)\s*#\s*(.*)", line)
            if m:
                out[int(m.group(1), 16)] = m.group(2).strip()
    return out


class File:
    """The game's bytes as they are in the XBE file (0 past a section's raw data)."""

    def __init__(self):
        self.x = Xbe(repo_paths.orig("default.xbe"))

    def read(self, a, n):
        out = bytearray(n)
        for s in self.x.sections:
            lo, hi = max(a, s["va"]), min(a + n, s["va"] + s["rsize"])
            if lo < hi:
                o = s["raw"] + lo - s["va"]
                out[lo - a:hi - a] = self.x.d[o:o + hi - lo]
        return bytes(out)


def objects(ln, names, mapf):
    """[(game address, size, symbol, identifier, our address, object file)] of the map's data symbols with a game address."""
    obj = {}
    for line in open(mapf, errors="replace"):
        m = MAPROW.match(line)
        if m:
            obj[m.group(1)] = m.group(3)
    game = sorted(set(names.exp.values()))
    out = []
    for i, (q, s) in enumerate(ln.img.syms):
        n = datacheck.ident(s)
        a = names.exp.get(n or "")
        if not a or not DATA[0] <= a < DATA[1] or q < ln.img.base + 0x1000:
            continue
        nx = next((t for t, _s in ln.img.syms[i + 1:i + 40] if t > q), q + 4)
        k = bisect.bisect_right(game, a)
        gap = (game[k] if k < len(game) else DATA[1]) - a
        z = names.sizes.get(n) or z_deco(s)
        # the declared size where it is known; else up to the next known object of either side, at most 64 bytes
        size = min(z, nx - q) if z else min(gap, nx - q, 64)
        out.append((a, max(1, size), s, n, q, obj.get(s, "?")))
    return out


def z_deco(s):
    """Size of a plain scalar from its decoration (`@@3MA` float), else 0."""
    m = re.search(r"@@[23]([A-Z_].*)[AB]$", s)
    t = m.group(1) if m else ""
    if t == "USVec4Init@@":                                 # include/core/vec4init.h
        return 16
    if t == "USVec2Init@@":                                 # include/core/vec2init.h
        return 8
    return {"M": 4, "H": 4, "I": 4, "K": 4, "J": 4, "N": 8, "F": 2, "G": 2, "D": 1, "C": 1, "E": 1, "_N": 1, "_J": 8, "_K": 8, "_W": 2}.get(
        t, 4 if t[:2] in ("PA", "PB", "P6", "QA", "QB") else 0)


def check(ln, names, mapf):
    rows, f, gm = [], File(), ln.gmem
    n_same = 0
    for a, size, s, n, q, o in objects(ln, names, mapf):
        g0, g1 = f.read(a, size), bytes(gm[a:a + size])
        u0, u1 = ln.img.read(q, size) or b"\0" * size, ln.value(q, size)
        if "standin_" in o or "extra__" in o or o == "undefobj.obj":
            if g1 != u1:
                rows.append(("STANDIN", a, n, o, 0, xcuvals.show(g1[:4]), xcuvals.show(u1[:4]), "size %#x, %s%s" % (
                    size, "const " if s.endswith("B") else "", "zero in the file, made at start-up" if not any(g0) else
                    "class type, static data" if re.search(r"@@[23]([PQ][AB])?[VU]", s) else "static data")))
            continue
        bad = None
        for k in range(0, size, 4):
            x, y = g1[k:k + 4], u1[k:k + 4]
            if x == y:
                continue
            if len(x) == 4:
                p, r = struct.unpack("<I", x)[0], struct.unpack("<I", y)[0]
                if ln.is_ours(r) and addrcheck.GAME[0] <= p < addrcheck.GAME[1]:
                    w = pointer(ln, names, p, r)
                    if w is None:
                        continue
                    rows.append(("POINTER", a, n, o, k, "%#x" % p, w, ""))
                    bad = "p"
                    continue
            bad = "v"
            cnt = sum(g1[j:j + 4] != u1[j:j + 4] for j in range(0, size, 4))
            rows.append(("VALUE", a, n, o, k, xcuvals.show(x) if len(x) == 4 else x.hex(), xcuvals.show(y) if len(y) == 4 else y.hex(),
                         "%d of %d dwords differ%s" % (cnt, (size + 3) // 4, "; ours is zero" if not any(u1) else "")))
            break
        if bad:
            continue
        gs, us = g0 != g1, u0 != u1                       # does a start-up initialiser write it?
        if us and not gs:
            rows.append(("CTOR", a, n, o, 0, xcuvals.show(g1[:4]), xcuvals.show(u1[:4]), "size %#x" % size))
        elif gs and not us:
            rows.append(("STATIC-HERE", a, n, o, 0, xcuvals.show(g1[:4]), xcuvals.show(u1[:4]), "size %#x" % size))
        else:
            n_same += 1
    return rows, n_same


def pointer(ln, names, p, r):
    """None if our pointer r reaches what the game's p reaches (or nobody can tell), else the name of what it reaches."""
    if r < ln.img.base + 0x1000:
        return None                                        # undefined in this link
    if ln.in_text(r):
        have = ln.f2g.get(r)
        s = ln.oimg.names.get(r) or "%#x" % r
        if have:
            return None if p in have else s
        return None if p < addrcheck.CODE_END and (p not in ln.funcs or addrcheck.same_name(names, p, s)) else s
    s, off = ln.ours(r)
    n = datacheck.ident(s)
    if n in names.exp:
        return None if names.exp[n] + off == p or off else "%s+%#x" % (n, off)
    if s.startswith("??_C@"):
        t = addrcheck.cstring(ln.img, r, s.startswith("??_C@_1"))
        return None if bytes(ln.gmem[p:p + len(t)]) == t else repr(t[:40])
    return None


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("dir", nargs="?")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--name", action="append", default=[])
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args(argv)
    ln = addrcheck.Link(a.dir or addrcheck.default_dir())
    names = addrcheck.Names()
    rows, same = check(ln, names, ln.mapf)
    if a.name:
        rows = [r for r in rows if any(x in r[2] for x in a.name)]
    ok = ignored()
    kept = [r for r in rows if r[0] not in COUNT_ONLY and r[1] not in ok]
    n_all, n_kept = collections.Counter(r[0] for r in rows), collections.Counter(r[0] for r in kept)
    rows.sort()
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("class\taddress\tname\tobject\toffset\tgame\tours\tdetail\n")
        for r in rows if a.all else sorted(kept):
            f.write("%s\t%#x\t%s\t%s\t%#x\t%s\t%s\t%s\n" % r)
    print("%d objects hold the game's value" % same)
    for c in sorted(n_all):
        print("  %-12s %4d rows, %4d %s" % (c, n_kept[c], n_all[c] - n_kept[c],
                                           "left to --all" if c in COUNT_ONLY else "explained in config/initcheck_ignore.txt"))
    print("-> %s" % os.path.relpath(a.out, ROOT))
    return 1 if kept else 0


if __name__ == "__main__":
    sys.exit(main())
