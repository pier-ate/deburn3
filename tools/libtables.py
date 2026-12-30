"""Tables of the voice library in the order of the version the game was linked with (pa2).

The game has XVOICE QFE 4, our XDK QFE 1. Four of its files hold nothing but tables, one .rdata section each. In the other version the tables are the
same, byte for byte, but they stand in another order (two files have them exactly the other way round), equal constants share one place, and a few tables
are missing. So nothing has to be copied from the game: rearranged() takes our file and moves its tables. A table the game does not have goes into a
section of its own, which /OPT:REF drops when nothing reads it. tools/finallink.py (Libraries.swap) puts the files into its copy of xvoice.lib.

Where a table stands is read from the game's own code: tools/libplace.py knows which address each reference to a name has there. The tables only their own
file names (com_wmsapf.obj, wmsconfig.obj) are found by their bytes inside the stretch the file has in the game.

usage: python tools/libtables.py        # the four files, table by table (`-`: not in the game)
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

# {library: {file: (first address, end) of its section in the game}}. Each begins where the file in front of it ends and ends where the next one begins.
TABLES = {"xvoice.lib": {"wmsconfig.obj": (0x375F08, 0x376548), "com_wmsrom.obj": (0x376BD0, 0x37A480),
                         "com_wmsapf.obj": (0x37A480, 0x37A630), "wmsdecrom.obj": (0x37EF94, 0x3830E0)}}
COMDAT, ALIGN, DEBUG = 0x1000, 0x00F00000, -2


class Object:
    """An i386 COFF object that can be written again: sections with their bytes and relocations, symbol records as they are."""

    def __init__(self, d):
        self.machine, n, self.stamp, table, count, opt, self.flags = struct.unpack_from("<HHIIIHH", d, 0)
        self.sections = []
        for i in range(n):
            o = 20 + opt + 40 * i
            name, vsize, va, size, raw, rel, _lines, nrel, _nl, chars = struct.unpack_from("<8sIIIIIIHHI", d, o)
            self.sections.append(dict(name=name, vsize=vsize, va=va, size=size, chars=chars, body=bytearray(d[raw:raw + size]) if raw else None,
                                      relocs=[list(struct.unpack_from("<IIH", d, rel + 10 * k)) for k in range(nrel)]))
        self.syms = [bytearray(d[table + 18 * i:table + 18 * (i + 1)]) for i in range(count)]
        self.strings = bytearray(d[table + 18 * count:]) or bytearray(struct.pack("<I", 4))

    def name(self, r):
        if r[:4] == b"\0\0\0\0":
            p = struct.unpack_from("<I", r, 4)[0]
            return bytes(self.strings[p:self.strings.index(b"\0", p)]).decode("latin-1")
        return bytes(r[:8]).rstrip(b"\0").decode("latin-1")

    def defined(self, k):
        """[(index, name, value, storage class, auxiliary records)] of the symbols in section k (from 0)"""
        out, i = [], 0
        while i < len(self.syms):
            v, sec, _typ, cls, aux = struct.unpack_from("<IhHBB", self.syms[i], 8)
            if sec == k + 1:
                out.append((i, self.name(self.syms[i]), v, cls, aux))
            i += 1 + aux
        return out

    def write(self):
        head, data, at = b"", b"", 20 + 40 * len(self.sections)
        for s in self.sections:
            raw = at + len(data) if s["body"] is not None else 0
            data += bytes(s["body"] or b"")
            rel = at + len(data) if s["relocs"] else 0
            data += b"".join(struct.pack("<IIH", *r) for r in s["relocs"])
            head += struct.pack("<8sIIIIIIHHI", s["name"], s["vsize"], s["va"], s["size"], raw, rel, 0, len(s["relocs"]), 0, s["chars"])
        return struct.pack("<HHIIIHH", self.machine, len(self.sections), self.stamp, at + len(data), len(self.syms), 0, self.flags) + head + data + \
            b"".join(bytes(r) for r in self.syms) + bytes(self.strings)


def chunks(symbols, size):
    """[(first, end, [name, ..])] of the tables of a section: from one symbol to the next"""
    at = {}
    for _i, n, v, cls, aux in symbols:
        if not (cls == 3 and aux):              # not the section's own symbol
            at.setdefault(v, []).append(n)
    starts = sorted(at)
    assert starts and starts[0] == 0, "bytes in front of the first symbol"
    return [(a, b, at[a]) for a, b in zip(starts, starts[1:] + [size])]


def agrees(piece, holes, game, at):
    """piece stands in game at offset `at`, but for the fields in `holes` and zeros at its end (they may be padding)"""
    end = len(bytes(piece).rstrip(b"\0"))
    end = max([end] + [h + 4 for h in holes])
    return at >= 0 and at + end <= len(game) and all(piece[i] == game[at + i] for i in range(end) if not any(h <= i < h + 4 for h in holes))


def find(tables, body, relocs, game, lo, votes):
    """{first offset of a table: its offset in the game}; votes(name): the addresses the game's code has for a name"""
    out, open_ = {}, []
    for a, b, names in tables:
        piece, holes = body[a:b], [s - a for s, _i, _t in relocs if a <= s < b]
        here = {v - lo for n in names for v in votes(n) if agrees(piece, holes, game, v - lo)}
        if not here and len(bytes(piece).rstrip(b"\0")) > 2:
            here = {g for g in range(0, len(game), 4) if agrees(piece, holes, game, g)}
        if len(here) == 1:
            out[a] = here.pop()
        elif here:
            open_.append((a, names, here))
    taken = [(out[a], out[a] + b - a) for a, b, _n in tables if a in out]
    for a, names, here in open_:                # a single number, which stands inside a longer table too
        here = {g for g in here if not any(p <= g < q for p, q in taken)}
        assert len(here) == 1, f"{names[0]}: {sorted(here)}"
        out[a] = here.pop()
    return out


def rearranged(d, k, tables, places, game, align):
    """The object's bytes with the tables of section k at `places`, and those without a place in a section of their own. It must become the game's:
    `game`, but for the fields of relocations."""
    o = Object(d)
    s = o.sections[k]
    body, holes = bytearray(len(game)), set()
    away, moved = bytearray(), {}               # old first offset -> (section, offset)
    for a, b, _n in tables:
        if a in places:
            moved[a] = (k, places[a])
            fill = min(b - a, len(game) - places[a])
            assert not any(s["body"][a + fill:b])
            for i in range(fill):
                body[places[a] + i] |= s["body"][a + i]
        else:
            moved[a] = (len(o.sections), len(away))
            away += s["body"][a:b]
            away += bytes(-len(away) % 8)
    starts = sorted(moved)

    def new(offset):
        a = max(p for p in starts if p <= offset)
        return moved[a][0], moved[a][1] + offset - a

    own = next(i for i, n, v, cls, _aux in o.defined(k) if cls == 3 and n == s["name"].rstrip(b"\0").decode())      # the section's own symbol
    extra = None
    if away:
        o.sections.append(dict(name=s["name"], vsize=0, va=0, size=len(away), chars=s["chars"] | COMDAT, body=away, relocs=[]))
        extra = len(o.syms)
        o.syms += [bytearray(struct.pack("<8sIhHBB", s["name"], 0, len(o.sections), 0, 3, 1)), bytearray(struct.pack("<IHHIHBxxx", len(away), 0, 0, 0, 0, 1))]
    instead = {}                                # symbol of a table that is away -> its record behind the new section's
    for i, _n, v, cls, aux in o.defined(k):
        if i == own:
            continue
        sec, at = new(v)
        if sec == k:
            struct.pack_into("<I", o.syms[i], 8, at)
        else:
            r = bytearray(o.syms[i])
            struct.pack_into("<Ih", r, 8, at, sec + 1)
            instead[i] = len(o.syms)
            o.syms.append(r)
            struct.pack_into("<IhHB", o.syms[i], 8, 0, DEBUG, 0, 3)         # the old record stays, so that the others keep their numbers
    # fields that name the section with an offset
    for j, q in enumerate(o.sections):
        for r in q["relocs"]:
            if r[1] == own:
                field = away if q["body"] is away else q["body"]
                sec, at = new(struct.unpack_from("<I", field, r[0])[0])
                struct.pack_into("<I", body if j == k and new(r[0])[0] == k else field, new(r[0])[1] if j == k and new(r[0])[0] == k else r[0], at)
                r[1] = own if sec == k else extra
            r[1] = instead.get(r[1], r[1])
    stay = []
    for r in s["relocs"]:
        sec, at = new(r[0])
        r[0] = at
        if sec == k:
            stay.append(r)
            holes |= set(range(at, at + 4))
        else:
            o.sections[-1]["relocs"].append(r)
    s.update(body=body, size=len(body), relocs=stay, chars=s["chars"] & ~ALIGN | align.bit_length() << 20)
    bad = [i for i in range(len(game)) if body[i] != game[i] and i not in holes]
    assert not bad, f"{len(bad)} bytes are not the game's, the first at +{bad[0]:#x}"
    return o.write()


def plan(pl, lib, member):
    """(section number, tables, places, the game's bytes, alignment) of one of TABLES; pl: libplace.Place"""
    lo, hi = TABLES[lib][member]
    o = next(o for o in pl.objs if (o.lib, o.member) == (lib, member))
    k, sec = next((k, s) for k, s in enumerate(o.sections) if s["name"] == ".rdata" and not s["chars"] & COMDAT)
    game = pl.x.read_va(lo, hi - lo)
    tables = chunks([(0, n, v, c, 0) for v, n, c in sec["syms"]], sec["size"])
    return k, tables, find(tables, sec["body"], sec["relocs"], game, lo, lambda n: list(pl.names[n]) if n in pl.names else []), game, 8 if lo % 8 == 0 else 4


def rebuilt(pl, lib, member, d):
    k, tables, places, game, align = plan(pl, lib, member)
    return rearranged(d, k, tables, places, game, align)


def main():
    import libplace
    pl, _rows = libplace.placement()
    for lib, files in TABLES.items():
        with open(os.path.join(libplace.LIBDIR, lib), "rb") as f:
            bodies = {os.path.basename(m.replace("\\", "/")): body for m, body in libplace.archive_members(f.read())}
        for m, (lo, hi) in files.items():
            _k, tables, places, _game, _al = plan(pl, lib, m)
            print(f"{lib} {m} 0x{lo:06X}-0x{hi:06X}: {len(places)} of {len(tables)} tables; {len(rebuilt(pl, lib, m, bodies[m]))} bytes")
            for a, b, names in tables:
                print(f"    +{a:#06x} {b - a:#7x} {'0x%06X' % (lo + places[a]) if a in places else '-':8} {' '.join(names)}")


if __name__ == "__main__":
    main()
