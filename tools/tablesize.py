"""Is a table of ours as long as the game's (b6x)? A bound that is too short reads whatever the linker puts behind it.

usage: python tools/tablesize.py [--tu S ..] [--all]          no compile, no link, ~20 s; exit code 1 while an unexplained row is left

b5x defined about 390 tables and took some bounds from what src/ was seen to read: g_fePageIds 0x3973C4 had 5 of its 10 entries and the PC
build crashed at the first menu (it uses OUR copy of every const table). Checked for every array definition with an address comment:
  LONG    the opposite fault: the files' unit vectors or constants, or another named object, stand inside it (g_fe4131C8)
  INDEX   src/ reads it at a constant index at or behind its end
  TAIL    the bytes behind its end, up to the next address any name has, look like more of the same table: not zero, and not
          the block of float constants (2.2369363, 0.44704, pi/180 ..) that each file has in .rdata behind its tables
Rows that were read and are right stand in config/undefdata_hints.csv (address, count = the proven number of elements, owner, reason).
tools/defdata.py asks short() before it writes a definition and leaves the object with the reason.
"""
import argparse
import bisect
import collections
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import undefdata  # noqa: E402

ROOT = undefdata.ROOT
HEADER = {0x400F29F7, 0x3EE4E26D, 0x4051F9A4, 0x3A22E36F, 0x3C8EFA35, 0x42652EE1}       # first words of the constant block (mph, .., 180/pi)
DEF = re.compile(r"^(?:extern )?((?:const |unsigned |signed |struct |class )*\w+[ \*]+(?:const )?)(\w+)((?:\[[^\]\n]+\])+)\s*(=|;)([^\n]*)", re.M)


def tail(rest, unit, isfloat, ptr):
    """Why the bytes `rest` behind a table (up to the next known object) look like more of it, or None."""
    pad = 0
    while pad < len(rest) and not rest[pad]:
        pad += 1
    rest = rest[pad // 4 * 4:]
    if len(rest) < max(unit, 1):
        return None
    if rest[:24] == struct.pack("<6f", 1, 0, 0, 0, 0, 1):        # the unit vectors every file has behind its .data
        return None
    if len(rest) >= 4:
        w =struct.unpack("<I", rest[:4])[0]
        if w in HEADER:
            return None
        if any(struct.pack("<I", h) in rest[:48] for h in (0x400F29F7, 0x3C8EFA35)) and undefdata.floaty(rest[:4]) and not isfloat:
            return None                                          # a file constant of its own in front of the block
        txt = re.match(rb"[\t\n\r -~]{3,}\0", rest)
        if txt and unit > 1:
            return None                                          # a string literal
        if unit >= 4 and undefdata.floaty(rest[:4]) and not isfloat and not ptr:
            return None                                          # floats behind an int table: another object
    if pad >= max(unit, 4) * 2:
        return None                                              # a gap of zeros between two objects
    return "bytes behind its end look like more of it: %s" % rest[:min(16, 4 * max(unit, 4))].hex(" ", max(unit, 1) if unit in (1, 2, 4, 8) else 4)


def short(addr, size, unit, isfloat, ptr, nxt, read, name=None, used=()):
    """Reason to distrust a table of `size` bytes at addr, or None. `used`: the constant indices src/ reads it at."""
    n = size // unit if unit else 0
    over = sorted(i for i in used if unit and i >= n)
    if over:
        return "src/ reads %s[%s] of %d entries" % (name, ", ".join(map(str, over[:3])), n)
    if nxt - addr - size < max(unit, 4):
        return None
    return tail(read(addr + size, min(nxt - addr - size, 64)), unit, isfloat, ptr)


UNIT, BLOCK = struct.pack("<6f", 1, 0, 0, 0, 0, 1), struct.pack("<2f", 2.2369363, 0.44704)


def swallowed(addr, data, unit, known=()):
    """Reason to think the table took in what stands behind it, or None. b6x: g_fe4131C8 0x4131C8 was written with 359 pairs of
    which 4 are its own: the rest are the unit vectors and constants every file has a copy of. `known`: other named addresses."""
    for what, pat in (("the unit vectors", UNIT), ("the constant block", BLOCK)):
        i = data.find(pat, max(unit, 4))
        while i >= 0 and i % 4:
            i = data.find(pat, i + 1)
        if i >= 0:
            return "%s of other files stand in it from byte %#x (entry %d)" % (what, i, i // max(unit, 1))
    k = [a for a in known if addr < a < addr + len(data) and a % 4 == 0 and unit <= 16 and (a - addr) % max(unit, 1) == 0]
    return "another object is named inside it: " + ", ".join("%#x (entry %d)" % (a, (a - addr) // max(unit, 1)) for a in k[:3]) if k else None


def indices():
    """{name: set of constant first indices src/ and include/ read it at} (not in declarations and comments)."""
    out = collections.defaultdict(set)
    for base in ("src", "include"):
        for r, _d, fs in os.walk(os.path.join(ROOT, base)):
            for f in fs:
                if not f.endswith((".cpp", ".h")) or f.startswith("_variant_"):
                    continue
                for l in open(os.path.join(r, f), encoding="utf-8", errors="replace"):
                    c = l.split("//")[0]
                    if re.match(r"\s*extern\b", c) or DEF.match(c):
                        continue
                    for m in re.finditer(r"(&?)\b(g_\w+|k[A-Z]\w*)\s*\[\s*(0x[0-9a-fA-F]+|\d+)\s*\]", c):
                        if not m.group(1):                       # `&g_x[8]` is an end pointer
                            out[m.group(2)].add(int(m.group(3), 0))
    return out


def distrust(W, r, text):
    """tools/defdata.py: reason not to write this definition of the row r (its bound may be too short), or None."""
    if W.R.hints.get(r["addr"], (0,))[0]:                        # counted by hand
        return None
    m = DEF.match(text.split("\n")[-1] if text.startswith("#") else text)
    if not m or r["cls"] not in "cde":
        return None
    if not hasattr(W, "_known"):
        W._known, W._idx = sorted(set(W.R.names.exp.values())), indices()
    d = [W.number(r["owner"], x) for x in re.findall(r"\[([^\]]+)\]", m.group(3))]
    if not d or not all(d) or not r["size"]:
        return None
    unit = r["size"] // d[0]
    k = bisect.bisect_right(W._known, r["addr"])
    nxt = W._known[k] if k < len(W._known) else r["addr"] + r["size"]
    t = m.group(1)
    return swallowed(r["addr"], W.R.file.read(r["addr"], r["size"]) or b"", unit) or short(r["addr"], r["size"], unit, bool(re.search(r"float|SVec|CVec", t)), "*" in t, nxt, W.R.file.read, r["name"], W._idx.get(r["name"], ()))


def rows(tu=()):
    import defdata
    W = defdata.Writer.__new__(defdata.Writer)                   # only its struct layouts
    W.incs = {}
    names = undefdata.addrcheck.Names()
    f = undefdata.initcheck.File()
    hints = {}
    for r in undefdata.csv.DictReader(open(undefdata.HINTS, encoding="utf-8")):
        hints[int(r["address"], 16)] = int(r["count"] or 0)
    known, defs = set(names.exp.values()), []
    for p in undefdata.src_files():
        rel = os.path.relpath(p, ROOT).replace(os.sep, "/")
        t = open(p, encoding="utf-8", errors="replace").read()
        known |= {int(x, 16) for x in re.findall(r"//\s*0x(00[2-7][0-9a-fA-F]{5})\b", t)}
        for m in DEF.finditer(t):
            a = re.search(r"//\s*0x(00[2-7][0-9A-Fa-f]{5})\b", m.group(5))
            if m.group(0).startswith("extern") and m.group(4) == ";" or not a:
                continue
            defs.append((int(a.group(1), 16), m.group(2), m.group(1).strip(), m.group(3), rel))
    other = known | {int(l[2:10], 16) for l in open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8") if re.match(r"0x00[2-7]", l) and ",data," in l}
    known = sorted(known)
    use = indices()
    for a, n, t, dims, rel in sorted(defs):
        if tu and not any(s in rel for s in tu):
            continue
        ptr = "*" in t
        ty = undefdata.plain(t.replace("*", ""))
        unit = 4 if ptr else undefdata.SCALAR.get(ty) or {"SVec2Init": 8, "SVec4Init": 16}.get(ty) or undefdata.SIZES.get(ty) or names.sizes.get(ty)
        if unit is None:
            W.complete(rel, ty)
            lay = W.layout(rel, ty)
            unit = lay[1] if lay else None
        d = re.findall(r"\[([^\]]+)\]", dims)
        if not all(re.fullmatch(r"\s*(0x[0-9a-fA-F]+|\d+)\s*", x) for x in d):
            continue
        for x in d[1:]:
            unit = unit * int(x, 0) if unit else unit
        cnt = int(d[0], 0)
        why = None
        if unit is None:                                         # a class of unknown size: only the index test
            over = [i for i in use.get(n, ()) if i >= cnt]
            why = "src/ reads %s%s of %d entries" % (n, over[:3], cnt) if over else None
            if not why and "-v" in sys.argv:
                print("size of %s unknown: %#x %s[%d] %s" % (ty, a, n, cnt, rel))
        else:
            nxt = known[bisect.bisect_right(known, a)] if a < known[-1] else a + cnt * unit
            why = short(a, cnt * unit, unit, ty in ("float", "SVec2Init", "SVec4Init", "CVec2", "CVec4"), ptr, nxt, f.read, n, use.get(n, ()))
            why = why or swallowed(a, f.read(a, cnt * unit) or b"", unit, other - {a})
        yield a, n, cnt, rel, why, hints.get(a) in (cnt, cnt * (unit or 4) // 4)      # counted in elements or in words


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--tu", nargs="*", default=[])
    ap.add_argument("--all", action="store_true", help="also the rows config/undefdata_hints.csv explains")
    ap.add_argument("-v", action="store_true", help="also name the tables of a type whose size is not known here")
    a = ap.parse_args()
    bad = total = 0
    for va, n, cnt, rel, why, ok in rows(a.tu):
        total += 1
        if why and (a.all or not ok):
            bad += not ok
            print("%s%#x %s[%d] %s: %s" % ("(read) " if ok else "", va, n, cnt, rel, why))
    print("%d tables, %d to read" % (total, bad))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
