"""(q26x) The last step of a final link with --own-data (tools/finallink.py): our own .rdata, .data and .bss at the game's addresses.

usage: python tools/placerun.py LINKDIR              # the step again on a finished link: default.unplaced.exe -> default.exe -> default.xbe
       python tools/placerun.py LINKDIR --measure    # only the table: what the linker itself has put at the game's place, block by block
       python tools/placerun.py LINKDIR --runs K     # one line per run of equal distance of a block (blocks: see --measure)

The linker decides where data lies: library files in the order they are loaded, then the game's own data (LTCG's) in the order of the files on the link
line, of the definitions in a file, of the names' hash values (docs/research/final-link.md "q26x"). As long as one file has a constant too many or too
few, everything behind it is shifted. This step therefore moves each object of ours to the place its counterpart has in the game, corrects every address
that points at it (the image has a relocation for each), and gives .rdata and .data the game's length. What the step moves is steering by a tool, not
work of the linker; the numbers keep the two apart:
  linker   the object lies at the game's distance from the beginning of its section by itself
  tool     an object of ours, equal to the game's, that this step has moved
  library  data of a real library file (also where the step had to move it)
  copied   bytes of orig/default.xbe: no object of ours has them (fonts and other artwork, RenderWare, library files of another version, ..)
  wrong    an object of ours lies there, but its value is another one: the byte is copied, too
  zero     padding between objects
A byte counts as ours only when it is equal to the game's, an address only when it points at the same place.
Which place is the counterpart's: all code lies at the game's addresses, so an address in our code and the one the game has in the same instruction name
the same object; names, comments and header constants (tools/finaldata.py) give the extent of the game's own objects; pointers inside data lead on.
Outputs in LINKDIR: data_places.csv (first, end, state, object), data_places.json (sums), placed_refs.tsv (addresses in the code that still differ from
the game's), data_redirects.csv. Tests: tools/test_placerun.py."""
import argparse
import array
import bisect
import collections
import csv
import itertools
import json
import os
import pickle
import re
import shutil
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import finaldata  # noqa: E402

TEXT = 0x11000
RDATA, DATA, RAW_END = (0x36B7C0, 0x3B2354), (0x3B2360, 0x76B93C), 0x41A7AC
XON_RD = (0x772AC0, 0x772AC0 + 0x1528)
AREAS = {".rdata": RDATA, ".data": DATA, "XON_RD": XON_RD}         # the sections this step puts together anew
STORED = {".rdata": RDATA[1], ".data": RAW_END, "XON_RD": XON_RD[1]}        # the end of what the file holds of them
CODE = (".text", "XMV", "DSOUND", "WMADEC", "XONLINE", "XNET", "D3D", "XGRPH", "XPP")
# the game's own data; in front of it, in each section, stands the libraries'
OWN = [(0x3830E0, 0x3B2354), (0x3C7DC0, 0x41A7AC), (0x420AD8, 0x76B93C)]
STARTUP_TABLE = (0x3B2390, 0x3BFDA8)            # the game's part of .CRT$XCU: one address per file with something to construct
BLOCKS = [("library .rdata", 0x36B7C0, 0x3830E0), ("K const", 0x3830E0, 0x3A8304), ("S strings, vtables", 0x3A8304, 0x3B1684), ("P float pool", 0x3B1684, 0x3B2354),
          ("start-up table", 0x3B2360, 0x3BFDA8), ("library .data", 0x3BFDA8, 0x3C7DC0), ("A data, no constructor", 0x3C7DC0, 0x3F7CA0),
          ("B data, constructor", 0x3F7CA0, 0x41A7AC), ("library .bss", 0x41A7AC, 0x420AD8), ("D bss, plain", 0x420AD8, 0x4A1C70), ("E bss, = 0", 0x4A1C70, 0x4A1F70),
          ("F bss, constructor 0", 0x4A1F70, 0x4A4390), ("G bss, start-up", 0x4A4390, 0x754798), ("H bss, in functions", 0x754798, 0x754C80),
          ("I bss, COMMON", 0x754C80, 0x76B93C)]        # 0x754C80: _OHCD_GlobalPool of xapilib's USB driver
STATES = ("copied", "zero", "library", "linker", "tool", "wrong")
DROPPED = ("B3COPY", "B3ZERO", ".idref", ".reloc")     # sections of ours the placed image does not have
FREE = 1 << 40                  # no place known
U32 = struct.Struct("<I")


def own_data(va):
    return any(a <= va < b for a, b in OWN)


def relocations(sites):
    """The .reloc section for a list of RVAs (all HIGHLOW)."""
    out, i, sites = bytearray(), 0, sorted(sites)
    while i < len(sites):
        page = sites[i] & ~0xFFF
        j = bisect.bisect_left(sites, page + 0x1000, i)
        ent = [0x3000 | s & 0xFFF for s in sites[i:j]]
        if len(ent) % 2:
            ent.append(0)
        out += struct.pack("<II", page, 8 + 2 * len(ent)) + struct.pack("<%dH" % len(ent), *ent)
        i = j
    return bytes(out)


def read_width(code, i):
    """How many bytes the instruction reads whose absolute address is the field at code[i]; None if it does not read there (push offset, a table's index, a
    store) or is not known here."""
    if i < 4:
        return None
    if code[i - 1] == 0xA1:                     # mov eax, [m]
        return 4
    if code[i - 1] & 0xC7 != 0x05:
        return None
    op = code[i - 2]
    if code[i - 3] == 0x0F:
        if op in (0x2E, 0x2F):                  # ucomiss, comiss
            return 4
        if op in (0x12, 0x16):                  # movlps, movhps
            return 8
        if op in (0x10, 0x28, 0x2A, 0x2C, 0x2D, 0x14, 0x15, 0x51, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5C, 0x5D, 0x5E, 0x5F, 0xC2, 0xC6):
            return 4 if code[i - 4] == 0xF3 else 16
        return {0xB6: 1, 0xBE: 1, 0xB7: 2, 0xBF: 2}.get(op)
    if op in (0xD8, 0xD9, 0xDA, 0xDB) or op in (0x8B, 0x3B, 0x03, 0x2B, 0x0B, 0x23, 0x33, 0x39):
        return 4
    return {0xDC: 8, 0xDD: 8, 0x8A: 1, 0x3A: 1}.get(op)


class Cover:
    """Which place each byte of our data sections gets: the distance game - ours per byte, FREE = none yet."""

    def __init__(self, spans):
        self.spans = [(a, b, array.array("q", [FREE]) * (b - a)) for a, b in spans]
        self._runs = None                       # what runs() found, until the next set()

    def at(self, v):
        for a, b, d in self.spans:
            if a <= v < b:
                return d[v - a]
        return FREE

    def set(self, v, n, dist):
        self._runs = None
        for a, b, d in self.spans:
            if a <= v < b:
                n = min(n, b - v)
                d[v - a:v - a + n] = array.array("q", [dist]) * n

    def runs(self):
        """[(first, end, distance)] of the bytes with a place"""
        if self._runs is not None:              # edge() asks once per instruction that disagrees with a name: link i57 had enough of them for an hour
            return list(self._runs)
        out = []
        for a, _b, d in self.spans:
            p = a
            for dist, grp in itertools.groupby(d):
                n = sum(1 for _ in grp)
                if dist != FREE:
                    out.append((p, p + n, dist))
                p += n
        self._runs = out
        return list(out)


def spread(cover, seeds, ours, game, sites, limit, match):
    """Give places to data that has none: from each pair (our address, the game's) of `seeds` {ours: game} on, as far as our bytes are the game's.
    ours(a) / game(g): the byte there or None (outside the stored data); sites: {our address of an address field: its target}; limit(a): the end of the
    stretch a zero-filled object may take; match(target, field of the game): True, False or a new pair (ours, game) to go on with. -> conflicts
    [(our address, the game's by the seed, the game's by the object it lies in)]"""
    todo, bad, known = collections.deque(sorted(seeds.items())), [], dict(seeds)
    grown = set()                       # addresses with a place by extension only: a seed's word counts more
    while todo:
        v, g = todo.popleft()
        dist, cur = g - v, cover.at(v)
        if cur == dist:
            continue
        if cur != FREE and v not in grown:
            bad.append((v, g, v + cur))
            continue
        for step in (1, -1):
            a = v if step > 0 else v - 1
            stop = limit(v)
            while True:
                if step > 0 and a >= stop[1] or step < 0 and a < stop[0]:
                    break
                if a != v and (known.get(a, a + dist) != a + dist or (cover.at(a) != FREE and not (cur != FREE and a in grown))):
                    break
                f = a if step > 0 else a - 3
                if f in sites and (step > 0 or f >= stop[0]):
                    m = match(sites[f], f + dist)
                    if m is False:
                        break
                    if m is not True and m[0] not in known:
                        known[m[0]] = m[1]
                        todo.append(m)
                    cover.set(f, 4, dist)
                    grown.update(range(f, f + 4))
                    a += 4 * step
                    continue
                p, q = ours(a), game(a + dist)
                if p != q:
                    break
                cover.set(a, 1, dist)
                grown.add(a)
                a += step
            if step > 0 and a == v:
                break
        grown.discard(v)
    return bad


def align(a, b, weight, gap=3.0):
    """Pairs [(i, j, length)] of equal stretches of two sequences of words, in order, with the largest sum of weights; every new stretch costs `gap`
    (three axis vectors, three ones among nine zeros, are the shortest that pays). a, b: whole numbers, equal ones match; weight: of each element of a."""
    import numpy as np
    n, m = len(a), len(b)
    if not n or not m:
        return []
    b = np.asarray(b, dtype=np.int64)
    low = -1e9
    M, G = np.full(m + 1, low), np.zeros(m + 1)
    went = np.zeros((n + 1, m + 1), dtype=np.uint8)         # 1: element of a stretch, 2: its first
    best = np.zeros((n + 1, m + 1), dtype=np.uint8)         # where the best value of a cell comes from: 0 = left, 1 = above, 2 = the match here
    for i in range(1, n + 1):
        go, new = M[:-1], G[:-1] - gap
        here = np.where(b == a[i - 1], weight[i - 1] + np.maximum(go, new), low)
        went[i, 1:] = np.where(new > go, 2, 1)
        M = np.concatenate(([low], here))
        up = np.maximum(G, M)
        G2 = np.maximum.accumulate(up)
        best[i] = np.where(up < G2, 0, np.where(M > G, 2, 1))
        G = G2
    i, j, out = n, m, []
    while i and j:
        k = best[i, j]
        if k == 0:
            j -= 1
        elif k == 1:
            i -= 1
        else:
            c = 0
            while True:
                first = went[i, j] == 2
                i, j, c = i - 1, j - 1, c + 1
                if first or not i or not j:
                    break
            out.append((i, j, c))
    return out[::-1]


def library_sections(x):
    """[(object file as the map names it, [(symbol, offset)], bytes, offsets inside address fields, size, game address)] of the data sections of our
    XDK libraries that tools/libplace.py finds unchanged in the original"""
    import libplace
    pl, rows = libplace.placement(x)
    objs, out = {(o.lib, o.member): o for o in pl.objs}, []
    for r in rows:
        if r["va"] is None or r["state"] != "equal" or not any(lo <= r["va"] < hi for lo, hi in AREAS.values()):
            continue
        o = objs[(r["lib"], r["member"])]
        sec = o.sections[r["k"]]
        fields = {q[0] + k for q in sec["relocs"] for k in range(4)}
        names = [(q[0], q[1]) for q in o.syms if q and q[2] == r["k"] + 1 and q[4] in (2, 3) and not q[0].startswith((".", "$"))]
        out.append(("%s:%s" % (r["lib"][:-4], r["member"]), names, bytes(sec["body"] or b""), fields, sec["size"], r["va"]))
    return out


class Step:
    def __init__(self, d, x, args, regions):
        self.d, self.x, self.regions = d, x, regions
        self.ea = args.pop("ea_home", {})
        self.lib_names = args.pop("lib_names", None) or {}
        self.own_sections = args.pop("own_sections", [])            # (rwl) the data of src/renderware's objects, which are members of b3rw.lib
        self.found, self.kept, self.exe, self.syms = finaldata.redirect(d, x, regions, inside=own_data, **args)
        self.sec = {}
        for s in self.exe.secs:
            self.sec.setdefault(s[0], s)
        self.shift = TEXT - self.sec[".text"][2] - self.exe.base         # our address -> the XBE's, as long as nothing has moved
        self.areas = {n: self.span(n) for n in AREAS if n in self.sec}
        names = sorted((a, s, o) for a, s, f, o in self.syms if not f)
        self.names, self.starts = names, sorted({n[0] for n in names})
        self.find_places()

    def span(self, name):
        s = self.sec[name]
        return s[2] + self.exe.base, s[2] + self.exe.base + s[1]

    def section_at(self, a):
        return next((s for s in self.exe.secs if s[2] <= a - self.exe.base < s[2] + s[1]), None)

    def symbol(self, a):
        """(address, name, object file) of the last name at or in front of a"""
        i = bisect.bisect_right(self.names, (a, "\x7f" * 8, "")) - 1
        return self.names[i] if i >= 0 else (0, "", "")

    def game_word(self, va):
        b = self.x.read_va(va, 4)
        return U32.unpack(b)[0] if len(b) == 4 else None

    def find_places(self):
        exe, x = self.exe, self.x
        # every address in our image: {our address of the field: target}
        self.val, code = {}, []
        for fo in exe.highlow_sites():
            s = next(s for s in exe.secs if s[4] <= fo < s[4] + s[3])
            a = fo - s[4] + s[2] + exe.base
            self.val[a] = U32.unpack_from(exe.d, fo)[0]
            if s[0] in CODE:
                code.append((a, fo))
        # sections that keep their contents
        self.whole = []
        for s in exe.secs:
            if s[0] in AREAS or s[0] in DROPPED:
                continue
            try:
                g = TEXT if s[0] == ".text" else x.section(s[0])["va"]
            except StopIteration:
                continue
            self.whole.append((s[2] + exe.base, s[2] + exe.base + s[1], g, s[0]))
        # what is cut out of the original (the copy of the game's data, RenderWare's, library files of another version): labels say where it lies
        disp = {}
        for a, s, _f, o in self.syms:
            m, part = re.match(r"_d_([0-9a-f]{8})$", s), o.split(":")[-1]
            if m and part.startswith(("gcopy_", "libd_", "qfe_")):
                disp.setdefault(part[:-4], a - int(m.group(1), 16))
        self.whole += [(r["start"] + disp[r["name"]], r["end"] + disp[r["name"]], r["start"], r["name"]) for r in self.regions.regions if r["name"] in disp]
        self.cover = Cover(self.areas.values())
        # the same field of the same instruction in the game's code
        votes = collections.defaultdict(collections.Counter)
        self.code_sites = []
        for a, fo in code:
            g = self.game_word(a + self.shift)
            same = exe.d[fo - 1:fo] == x.read_va(a + self.shift - 1, 1)
            self.code_sites.append((a, g if same else None))
            if same and self.in_areas(self.val[a]) and any(p <= g < q for p, q in AREAS.values()):
                votes[self.val[a]][g] += 1
        self.votes = votes
        seeds = {v: min(c, key=lambda g: (-c[g], g)) for v, c in votes.items()}
        at, self.doubt, self.standin = sorted(seeds), [], {}
        for a, b, g, name, *_ in self.kept:         # the game's objects by name and code (finaldata); runs of nameless statics find their ends below
            if not name.startswith("behind "):
                e = self.extent(a, b, g, [v for v in at[bisect.bisect_left(at, a):bisect.bisect_left(at, b)] if seeds[v] - v == g - a])
                self.cover.set(a, e - a, g - a)
                if e == a and self.symbol(a)[2].startswith("extra__standin"):
                    self.standin[a] = g             # (q38x) the fonts: no byte of them is ours, but the pointers to them are
                if e < b:
                    self.doubt.append((e, b, g - a))
        self.overruled = self.overrule([k[:4] for k in self.kept if not k[3].startswith("behind ")], seeds)
        for g, n in self.lib_names.items():         # library names whose bytes are there (tables of another version of a file are not)
            for a, s, _o in self.by_name(n):
                if a not in seeds and self.in_areas(a) and any(p <= g < q for p, q in AREAS.values()) and self.same_start(a, g):
                    seeds[a] = g
        tls = U32.unpack_from(exe.d, U32.unpack_from(exe.d, 0x3C)[0] + 24 + 96 + 8 * 9)[0]
        # the TLS directory (xapitls.obj): the XBE's header names the game's. imagebld writes it anew (the game's has no start and end but the
        # number of zero bytes), so its fields cannot be compared here; it has to be whole and in place for imagebld
        self.tls = (tls + exe.base, x.hdr["tls_addr"]) if tls and x.hdr["tls_addr"] else None
        for n, (a, _b) in self.areas.items():
            seeds.setdefault(a, AREAS[n][0])
        self.conflicts = spread(self.cover, seeds, self.our_byte, self.game_byte, {a: t for a, t in self.val.items() if self.in_areas(a)}, self.limit, self.match)
        for obj, names, body, fields, size, g in library_sections(x) + self.own_sections:       # the libraries' whole data sections, also the tables without a public name
            a = next((v - off for n, off in names for v, _s, o in self.by_name(n) if o == obj), None)
            if a is None:
                a = self.find_body(body, fields)
            if a is not None and all(self.cover.at(v) in (FREE, g - a) for v in (a, a + size - 1)) and self.equal_body(a, g, body, fields):
                self.cover.set(a, size, g - a)
        self.by_order = sum(self.fill_gaps(lo, hi) for _n, lo, hi in BLOCKS if hi <= RAW_END and own_data(lo))
        self.by_order += self.grow()
        if self.tls:
            self.cover.set(self.tls[0], 24, self.tls[1] - self.tls[0])

    def extent(self, a, b, g, read):
        """How far an object of ours at a reaches that is the game's g. The map says where the next name begins (b), but constants without a name can stand
        in front of it (22,240 bytes of axis vectors behind physics/partdamage's last one). So: as far as the bytes are equal and at least to the last address an
        instruction reads at the same distance (`read`); zeros in front of the first difference belong to whatever comes there. -> its end"""
        last, k = max(read) + 4 if read else a, a
        while k < b:
            if k in self.val:
                k += 4
            elif self.our_byte(k) == self.game_byte(k + g - a) or k < last:
                k += 1
            else:
                k = a + (k - a & ~3)
                while k - 4 >= max(last, a + 4) and k - 4 not in self.val and not any(self.our_byte(k - z) for z in range(1, 5)):
                    k -= 4
                break
        return min(k, b)

    def grow(self):
        """The last step: equal bytes next to a placed run that nothing else claims, on our side or the game's (mostly the zeros at an object's end). -> bytes"""
        done, back = 0, {}
        for n, (lo, hi) in AREAS.items():
            back[n] = bytearray(STORED[n] - lo)
        runs = [r for r in self.cover.runs()]
        for p, q, d in runs:
            for n, (lo, _hi) in AREAS.items():
                if lo <= p + d < STORED[n]:
                    e = min(q + d, STORED[n])
                    back[n][p + d - lo:e - lo] = b"\1" * (e - p - d)
        for p, q, d in runs:
            n = next((n for n, (lo, _hi) in AREAS.items() if lo <= p + d < STORED[n]), None)
            if n is None:
                continue
            lo = AREAS[n][0]
            while q in self.val and all(self.in_areas(q + k) and self.cover.at(q + k) == FREE and lo <= q + d + k < STORED[n] and not back[n][q + d + k - lo]
                                        for k in range(4)) and self.to_game(self.val[q]) == U32.unpack_from(self.orig(n), q + d - lo)[0]:
                self.cover.set(q, 4, d)     # (q38x) the last pointer of a table whose end was drawn too early (g_vtAICar's tenth slot, 0x3B1264)
                back[n][q + d - lo:q + d - lo + 4] = b"\1" * 4
                done, q = done + 4, q + 4
            for v, step in ((q, 1), (p - 1, -1)):
                while self.in_areas(v) and lo <= v + d < STORED[n] and self.cover.at(v) == FREE and not back[n][v + d - lo] and not any(
                        v - k in self.val for k in range(4)) and self.our_byte(v) == self.game_byte(v + d):
                    self.cover.set(v, 1, d)
                    back[n][v + d - lo] = 1
                    done += 1
                    v += step
        return done

    def fill_gaps(self, lo, hi):
        """The game's own data nobody reads (the axis vectors every file has from the maths header, 1,522 in block B) has neither a name nor an address in the
        code; what it has is the order, which the linker keeps: between two objects that have their place, equal stretches in the same order belong
        together. -> bytes placed"""
        sec = ".rdata" if hi <= RDATA[1] else ".data"
        if sec not in self.areas:
            return 0
        a0, a1 = self.areas[sec]
        runs = [r for r in self.cover.runs() if a0 <= r[0] < a1 and lo <= r[0] + r[2] and r[1] + r[2] <= hi]
        if not runs:
            return 0
        # the anchors: the runs that stand in the game's order (the heaviest chain)
        best = [(r[1] - r[0], -1) for r in runs]
        ends, pre = [], []                  # Fenwick-free: chains sorted by the game's end address, best weight up to there
        for k, r in enumerate(runs):
            i = bisect.bisect_right(ends, r[0] + r[2]) - 1
            w, p = pre[i] if i >= 0 else (0, -1)
            best[k] = (r[1] - r[0] + w, p)
            e = r[1] + r[2]
            i = bisect.bisect_right(ends, e)
            if not i or pre[i - 1][0] < best[k][0]:
                ends.insert(i, e)
                pre.insert(i, (best[k][0], k))
                while i + 1 < len(pre) and pre[i + 1][0] <= best[k][0]:
                    del ends[i + 1], pre[i + 1]
        chain, k = [], pre[-1][1]
        while k >= 0:
            chain.append(runs[k])
            k = best[k][1]
        chain.reverse()
        taken = bytearray(hi - lo)
        for p, q, d in runs:
            taken[p + d - lo:q + d - lo] = b"\1" * (q - p)
        free = lambda p, q: [w for w in range(p + 3 & ~3, min(q, a1) - 3, 4) if self.cover.at(w) == FREE == self.cover.at(w + 3)]                       # noqa: E731
        hole = lambda p, q: [w for w in range(max(p, lo) + 3 & ~3, min(q, hi) - 3, 4) if not taken[w - lo] and not taken[w + 3 - lo]]          # noqa: E731
        near = max(a0, chain[0][0] - 0x4000)
        done = 0
        for (_p0, p1, d), (q0, _q1, e) in zip([(0, near, lo - near)] + chain, chain + [(chain[-1][1] + 0x4000, 0, hi - chain[-1][1] - 0x4000)]):
            done += self.pair_words(sec, free(p1, q0), hole(p1 + d, q0 + e), taken, lo)
        # A block of data that stands elsewhere in ours (g_soundMgr's file) parts the rest in two: what is left on both sides once more, in one piece
        zero = a0 + self.zero_from(sec)
        ends = [k for r in runs if r[0] < zero for k in r[:2]]
        if ends:
            done += self.pair_words(sec, free(min(ends), min(max(ends) + 0x4000, zero)), hole(lo, hi), taken, lo)
        return done

    def pair_words(self, sec, v, g, taken, lo):
        """equal stretches, in order, of our words v (addresses) and the game's g: they get their place -> bytes"""
        if not v or not g or len(v) * len(g) > 80_000_000:
            return 0
        orig, first, done, ours = self.orig(sec), AREAS[sec][0], 0, []
        theirs = [U32.unpack_from(orig, w - first)[0] for w in g]
        for w in v:
            t = self.to_game(self.val[w]) if w in self.val else None
            ours.append((t if t is not None else -1) if w in self.val else sum(self.our_byte(w + k) << 8 * k for k in range(4)))
        for i, j, n in align(ours, theirs, [0.05 if not t else 1.0 for t in ours]):
            k = 0
            while k < n:                    # a stretch goes on only while both sides are without a gap of their own
                z = k + 1
                while z < n and v[i + z] == v[i + z - 1] + 4 and g[j + z] == g[j + z - 1] + 4:
                    z += 1
                if any(ours[i + k:i + z]):
                    self.cover.set(v[i + k], 4 * (z - k), g[j + k] - v[i + k])
                    taken[g[j + k] - lo:g[j + k] - lo + 4 * (z - k)] = b"\1" * (4 * (z - k))
                    done += 4 * (z - k)
                k = z
        return done

    def equal_body(self, a, g, body, fields):
        """is a library section (its bytes, the offsets inside address fields) at a in our image and at g in the game?"""
        return all(self.our_byte(a + k) == b and self.game_byte(g + k) == b for k, b in enumerate(body) if k not in fields)

    def find_body(self, body, fields):
        """where our image has a library section none of whose names the map lists: the one place with these bytes (16 and more, none of it an address)"""
        if len(body) < 16 or fields or len(set(body)) < 4:
            return None
        for n in AREAS:
            if n in self.areas:
                s = self.sec[n]
                raw = self.exe.d[s[4]:s[4] + s[3]]
                i = raw.find(body)
                if i >= 0:
                    return self.areas[n][0] + i if raw.find(body, i + 1) < 0 else None
        return None

    def overrule(self, windows, seeds):
        """The code against the names. windows: (first, end, game address, name) of the objects paired by name or, for the nameless statics of start-up
        code, by their order; seeds: {our address: the game's in the same instruction}. An object whose place no instruction confirms and some deny goes
        where these say, in pieces if they differ (widgets/recordlist's 0x571AA8 / 0x571BC8 and 15 more pairs had changed places). An address at an object's edge
        is no witness: the end of the object in front is the start of ours (q27x: g_feGlowOffsetsData + 8). -> [(first, end, by name, by code, name)]"""
        out, at = [], sorted(seeds)
        for a, b, g, name in windows:
            inside = at[bisect.bisect_left(at, a):bisect.bisect_left(at, b)]
            deny = [v for v in inside if seeds[v] - v != g - a and not self.edge(v, seeds[v])]
            if not deny or len(deny) < len([v for v in inside if seeds[v] - v == g - a]) or self.cover.at(a) != g - a:
                continue
            for v, e in zip(deny, deny[1:] + [b]):
                v0 = a if v == deny[0] and len(deny) == len(inside) else v
                d = seeds[v] - v
                if any(self.our_byte(k) != self.game_byte(k + d) for k in range(v0, e) if not any(k - q in self.val for q in range(4))):
                    continue
                other = [v0 + d - q for p, z, q in self.cover.runs() if p + q <= v0 + d and e + d <= z + q]
                if other and other[0] not in seeds and self.same_number(v0, e, v0 + g - a):
                    self.cover.set(other[0], e - v0, v0 + g - a - other[0])
                self.cover.set(v0, e - v0, d)
                out.append((v0, e, v0 + g - a, v0 + d, name))
        return out

    def same_number(self, a, b, g):
        """(q38x) Does the game have the number of our constant a..b (.rdata, 4 or 8 bytes) at g, too? Two files have a constant of one value; the compiler lets
        all code read one of them, and ours took the other file's than the game's (27 of C_vt_003AB510 at 429 places, the game hud/hudscore's). The one the
        code reads goes where the game's is, and the other takes its place: until q38x that was left empty and counted as copied (330 at 0x3865D4, 11
        more). Which file it came from is then not what the place says; build/reports/namedconsts.tsv lists them."""
        lo, hi = self.areas.get(".rdata", (0, 0))
        return b - a in (4, 8) and lo <= a and b <= hi and RDATA[0] <= g and g + b - a <= RDATA[1] and not any(
            k in self.val for k in range(a - 3, b)) and all(self.our_byte(a + k) == self.game_byte(g + k) for k in range(b - a))

    def by_name(self, n):
        if not hasattr(self, "_by_name"):
            self._by_name = collections.defaultdict(list)
            for a, s, o in self.names:
                self._by_name[s].append((a, s, o))
        return self._by_name.get(n, ())

    def in_areas(self, a):
        return any(p <= a < q for p, q in self.areas.values())

    def same_start(self, a, g):
        k = 0
        while k < 16 and a + k not in self.val and self.our_byte(a + k) == self.game_byte(g + k):
            k += 1
        return k >= 4 or a in self.val

    def our_byte(self, a):
        fo = self.exe.foff(a - self.exe.base)
        return self.exe.d[fo] if fo is not None else 0

    def game_byte(self, g):
        for n, (lo, hi) in AREAS.items():
            if lo <= g < hi:
                return self.orig(n)[g - lo] if g < STORED[n] else 0
        return None

    def orig(self, n):
        if not hasattr(self, "_orig"):
            self._orig = {k: self.x.read_va(lo, STORED[k] - lo) for k, (lo, hi) in AREAS.items()}
        return self._orig[n]

    def limit(self, v):
        """how far an object may reach without a look at its bytes' meaning: to the names around it in the zero-filled part, else through the section"""
        for n, (a, b) in self.areas.items():
            if a <= v < b:
                zero = a + self.zero_from(n)
                if v < zero:
                    return a, zero
                i = bisect.bisect_right(self.starts, v)
                return max(self.starts[i - 1] if i else a, zero), self.starts[i] if i < len(self.starts) else b
        return v, v

    def zero_from(self, n):
        """offset of the zero-filled tail of our section: the first .bss contribution of the map"""
        if not hasattr(self, "_zero"):
            self._zero = {}
        if n not in self._zero:
            out = self.areas[n][1] - self.areas[n][0]
            if n == ".data":
                idx = 1 + [s[0] for s in self.exe.secs].index(n)
                with open(os.path.join(self.d, "default.map"), errors="replace") as f:
                    for l in f:
                        m = re.match(r"\s*([0-9a-f]{4}):([0-9a-f]{8}) ([0-9a-f]{8})H (\S+)", l)
                        if m and int(m.group(1), 16) == idx and m.group(4).startswith(".bss"):
                            out = min(out, int(m.group(2), 16))
                        if "Publics by Value" in l:
                            break
            self._zero[n] = out
        return self._zero[n]

    def match(self, target, at):
        g = next((U32.unpack_from(self.orig(n), at - lo)[0] for n, (lo, hi) in AREAS.items() if lo <= at <= STORED[n] - 4), None)
        if g is None:
            return False
        k = self.to_game(target)
        if k is not None:
            return k == g
        return (target, g) if self.in_areas(target) and any(p <= g < q for p, q in AREAS.values()) else False

    def to_game(self, v):
        for a, b, g, _n in self.whole:
            if a <= v < b:
                return g + v - a
        d = self.cover.at(v)
        return v + d if d != FREE else self.standin.get(v)

    def edge(self, v, g):
        """Does an address at the edge of an object fit the game's g: behind its end, or a table's start less a few elements? (q29x) A loop over a table
        ends at the field it walks along, up to an element behind the end (0x386B94 = end of g_flareGhostTab + 4), and D3D's SetTextureState reads
        _D3DDIRTYFROMTEXTURESTATE - 0x118 (0x3553C1). Among the variables without a value in the file (g behind RAW_END) an element can be large: the loop
        over RenderWare Audio's two stream headers ends 0x3000 behind them (0x2023E3). There the block in front that lies at the same distance must be
        larger than the way behind its end."""
        for k in range(1, 0x84):
            d = self.cover.at(v - k)
            if d != FREE and v + d == g:
                return True
        for k in range(4, 0x124, 4):
            d = self.cover.at(v + k)
            if d != FREE and v + d == g:
                return True
        return g >= RAW_END and any(b <= v < b + min(b - a, 0x4000) for a, b, d in self.cover.runs() if v + d == g)

    def same_constant(self, code, i, v, g):
        """Does an instruction read a constant of ours at v whose equal the game reads at g? (One value has several addresses: a file's own constant, the
        compiler's literal, a library's. Which one an instruction gets follows from the file that reads the value first, header-constants.md.)"""
        n = read_width(code, i)
        lo, hi = self.areas.get(".rdata", (0, 0))
        return bool(n) and lo <= v and v + n <= hi and RDATA[0] <= g and g + n <= RDATA[1] and not any(v + k in self.val for k in range(-3, n)) and all(
            self.our_byte(v + k) == self.game_byte(g + k) for k in range(n))

    # ------------------------------------------------------------ the image
    def copied_regions(self):
        return [(r["start"], r["end"]) for r in self.regions.regions if r["name"].startswith(("libd_", "qfe_"))]

    def compose(self):
        """-> {section: (its bytes, state per byte)}, {game address of an address field that is ours: target}. The bytes of the states linker, tool and
        library are taken from OUR image, only the others from the original: a wrong count would show as a wrong byte in the finished file."""
        out, sites, self.counts, self.unequal = {}, {}, collections.Counter(), 0
        blob = self.copied_regions()
        runs = self.cover.runs()
        for n, (lo, hi) in AREAS.items():
            orig = self.orig(n)
            state = bytearray(len(orig))
            mine = bytearray(orig)
            if n not in self.areas:
                out[n] = (mine, state)
                continue
            for a, b, d in runs:
                p, q = max(a + d, lo), min(b + d, STORED[n])
                if p >= q or not self.areas[n][0] <= a < self.areas[n][1] and not self.in_areas(a):
                    continue
                here = p - d
                sec = next(k for k, (s, e) in self.areas.items() if s <= here < e)
                in_place = sec == n and here - self.areas[n][0] == p - lo
                i = p
                while i < q:
                    v = i - d
                    if v in self.val and i + 4 <= q:
                        ok, w = self.to_game(self.val[v]) == U32.unpack_from(orig, i - lo)[0], 4
                        if ok:
                            sites[i] = self.val[v]
                    else:
                        ok, w = self.our_byte(v) == orig[i - lo], 1
                    s = STATES.index(("linker" if in_place else "tool") if ok else "wrong")
                    for z in range(i - lo, min(i - lo + w, len(state))):
                        if not state[z] or (ok and state[z] == STATES.index("wrong")):
                            state[z] = s
                            if ok and w == 1:           # (an address field is written by write())
                                mine[z] = self.our_byte(v)
                    i += w
            for a, b, d in self.doubt:          # behind an object's first difference: what no other object of ours has there is wrong in ours, not missing
                if self.symbol(a)[2].startswith("extra__standin"):
                    # ltcgfull.py's zero-filled stand-in for a name no source defines (the fonts): nothing of ours, so the original's bytes are a copy
                    continue
                for v in range(a, b):
                    z = v + d - lo
                    if self.areas[n][0] <= v < self.areas[n][1] and 0 <= z < len(state) and not state[z] and self.cover.at(v) == FREE and v not in self.val:
                        if self.our_byte(v) != orig[z]:
                            state[z] = STATES.index("wrong")
            # whose bytes: library files, parts cut out of the original
            back = sorted((a + d, b + d, a) for a, b, d in runs if a + d < STORED[n] and b + d > lo)
            for g0, g1, a in back:
                p = max(g0, lo)
                while p < min(g1, STORED[n]):
                    v = a + p - g0
                    s0, _name, o = self.symbol(v)
                    k = bisect.bisect_right(self.starts, v)
                    e = min(g1, STORED[n], p + (self.starts[k] - v if k < len(self.starts) else 1 << 30))
                    # the start-up table (.CRT$XCU) has no names: its entries are the files' own, behind the C runtime's first ones
                    own_table = STARTUP_TABLE[0] <= p < STARTUP_TABLE[1]
                    e = min([e] + [c for c in STARTUP_TABLE if p < c])
                    # (rwl) what is in b3rw.lib and not one of its copies (code_, libd_, taken care of below) is compiled from src/renderware. Its statics
                    # are not in the map, so the name in front of them is another object's: the game's address decides
                    own_rw = any(g <= p < g + size for *_x, size, g in self.own_sections)
                    e = min([e] + [c for *_x, size, g in self.own_sections for c in (g, g + size) if p < c])
                    if own_rw:
                        pass
                    elif ":" in o and not o.startswith(("b3ea:", "b3rw:", "b3rw2:", "d3d8ltcg:", "xgraphicsltcg:")) and not own_table or p < RDATA[0] + 0x250:
                        for z in range(p - lo, e - lo):
                            if state[z] in (3, 4):
                                self.counts["library, in place" if state[z] == 3 else "library, moved"] += 1
                                state[z] = STATES.index("library")
                    elif o.startswith("extra__standin"):    # (see above) the part in front of its first difference
                        for z in range(p - lo, e - lo):
                            if state[z]:
                                self.counts["stand-in, copied"] += 1
                                state[z] = 0
                    p = max(e, p + 1)
            for a, b in blob:
                p, q = max(a, lo), min(b, STORED[n])
                if p < q:
                    state[p - lo:q - lo] = bytes(q - p)
                    for i in range(p, q):
                        sites.pop(i, None)
            if self.tls and lo <= self.tls[1] < hi:
                p = self.tls[1]
                state[p - lo:p - lo + 24] = bytes([STATES.index("library")]) * 24
                for i in range(p, p + 24):
                    sites.pop(i, None)
            i = 0
            while i < len(orig):                # short runs of zeros that no object covers: padding
                if state[i]:
                    i += 1
                    continue
                j = i
                while j < len(orig) and not state[j]:
                    j += 1
                if j - i < 16 and not any(orig[i:j]) and not any(a <= lo + i < b for a, b in blob):
                    state[i:j] = bytes([STATES.index("zero")]) * (j - i)
                i = j
            fields = {g + k - lo for g in sites for k in range(4) if lo <= g < hi}
            self.unequal += sum(1 for z in range(len(orig)) if mine[z] != orig[z] and z not in fields)
            out[n] = (mine, state)
        return out, {g: self.to_game(t) for g, t in sites.items()}

    def write(self, out, sites):
        """default.exe anew: the code as it is, .rdata, .data and XON_RD in the game's layout, every section behind them at the game's distance."""
        exe, d = self.exe, self.exe.d
        pe = U32.unpack_from(d, 0x3C)[0]
        nsec, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
        heads = [bytes(d[pe + 24 + opt + 40 * k:pe + 64 + opt + 40 * k]) for k in range(nsec)]
        rva = lambda va: va - self.shift - exe.base
        body = {n: bytes(out[n][0]) + bytes(hi - STORED[n]) for n, (lo, hi) in AREAS.items()}
        new, delta, at, seen = [], {}, 0, set()
        for (name, vsize, srva, rsize, raw), h in zip(exe.secs, heads):
            if name in DROPPED:
                continue
            g = AREAS[name][0] if name in AREAS else next((w[2] for w in self.whole if w[0] == srva + exe.base and w[3] == name), None)
            r = rva(g) if g is not None else at
            b = body[name] if name in body else bytes(d[raw:raw + min(rsize, vsize)])
            assert r >= at, "section %s would begin at %x, inside the one in front" % (name, r)
            vs = len(b) if name in body else vsize
            at = r + max(vs, len(b)) + 0x1F & ~0x1F
            delta.setdefault(name, r - srva)
            new.append((name, vs, r, bytearray(b), h, srva))
            seen.add(name)
        # addresses: in the code and the sections kept, then those of the placed data
        relocs, self.refs, self.edges, self.equal = [], [], 0, []
        kept = [(srva + exe.base, srva + exe.base + vs, r, b, n) for n, vs, r, b, _h, srva in new if n not in AREAS]
        expect = dict(self.code_sites)
        for a, v in self.val.items():
            s = next((k for k in kept if k[0] <= a < k[1]), None)
            if s is None:
                continue
            t, g = self.to_game(v), expect.get(a)
            va = s[2] + a - s[0] + exe.base + self.shift
            if g is not None and t != g:
                if (self.in_areas(v) or g >= RAW_END) and self.edge(v, g):       # the end of the last variables may lie behind our .data
                    t, self.edges = g, self.edges + 1
                elif self.same_constant(s[3], a - s[0], v, g):
                    self.equal.append((va, v, t, g))
                    t = g
                else:
                    self.refs.append((s[4], va, v, t, g))
            elif t is None and s[4] in CODE:
                self.refs.append((s[4], va, v, t, g))
            if t is None:
                w = self.section_at(v)
                t = v + self.shift + (delta.get(w[0], 0) if w else 0)
            U32.pack_into(s[3], a - s[0], t - self.shift & 0xFFFFFFFF)
            relocs.append(s[2] + a - s[0])
        where = {n: (r, b) for n, _v, r, b, _h, _s in new}
        for g, t in sites.items():
            n = next(k for k, (lo, hi) in AREAS.items() if lo <= g < hi)
            r, b = where[n]
            U32.pack_into(b, g - AREAS[n][0], t - self.shift & 0xFFFFFFFF)
            relocs.append(rva(g))
        if self.tls:
            r, b = where[".rdata"]
            for k in range(0, 24, 4):
                v = U32.unpack_from(d, exe.foff(self.tls[0] + k - exe.base))[0]
                if self.tls[0] + k in self.val:
                    w = self.section_at(v)
                    t = self.to_game(v)
                    v = t - self.shift if t is not None else v + delta[w[0]]
                    relocs.append(rva(self.tls[1] + k))
                U32.pack_into(b, self.tls[1] + k - RDATA[0], v)
        head = bytearray(d[:min(s[4] for s in exe.secs if s[3])])
        dirs = pe + 24 + 96
        for k in (1, 9, 12):                    # import table, TLS, thunks go with their sections
            r = U32.unpack_from(head, dirs + 8 * k)[0]
            s = self.section_at(r + exe.base) if r else None
            if s:
                q = self.to_game(r + exe.base) if s[0] in AREAS else None
                U32.pack_into(head, dirs + 8 * k, rva(q) if q is not None else r + delta[s[0]])
        if "INIT" in where:                     # the import descriptor names its tables without relocations
            b, s = where["INIT"][1], self.sec["INIT"]
            o = U32.unpack_from(d, dirs + 8)[0] - s[2]
            for f in (0, 12):
                q = U32.unpack_from(b, o + f)[0]
                if s[2] <= q < s[2] + s[1]:
                    U32.pack_into(b, o + f, q + delta["INIT"])
        rel = relocations(relocs)
        hr = next(h for (n, *_), h in zip(exe.secs, heads) if n == ".reloc")
        new.append((".reloc", len(rel), at, bytearray(rel), hr, 0))
        struct.pack_into("<II", head, dirs + 40, at, len(rel))
        struct.pack_into("<H", head, pe + 6, len(new))
        table = b"".join(h[:8] + struct.pack("<IIII", vs, r, len(b) + 0x1F & ~0x1F, r) + h[24:] for _n, vs, r, b, h, _s in new)
        head[pe + 24 + opt:pe + 24 + opt + 40 * nsec] = table + bytes(40 * nsec - len(table))
        end = max(r + (len(b) + 0x1F & ~0x1F) for _n, _v, r, b, _h, _s in new)
        U32.pack_into(head, pe + 80, end)
        img = bytearray(end)
        img[:len(head)] = head
        for _n, _vs, r, b, _h, _s in new:
            img[r:r + len(b)] = b
        with open(os.path.join(self.d, "default.exe"), "wb") as f:
            f.write(img)
        return len(relocs)

    # ------------------------------------------------------------ reports
    def report(self, out):
        """data_places.csv, placed_refs.tsv; -> the sums {section: {state: bytes}}"""
        back = sorted((a + d, b + d, a) for a, b, d in self.cover.runs())
        first, tot = [r[0] for r in back], {}

        def name_at(g):
            i = bisect.bisect_right(first, g) - 1
            for r in back[max(i - 2, 0):i + 1][::-1]:
                if r[0] <= g < r[1]:
                    s = self.symbol(r[2] + g - r[0])
                    return "%s [%s]" % (s[1], s[2])
            return ""
        with open(os.path.join(self.d, "data_places.csv"), "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["first", "end", "state", "object"])
            for n, (lo, _hi) in AREAS.items():
                state, c = out[n][1], collections.Counter()
                tot[n] = c
                cuts = sorted({i for i in range(1, len(state)) if state[i] != state[i - 1]} | {0, len(state)} | {
                    g - lo for g in first if lo <= g < lo + len(state)})
                for i, j in zip(cuts, cuts[1:]):
                    c[STATES[state[i]]] += j - i
                    w.writerow(["0x%06X" % (lo + i), "0x%06X" % (lo + j), STATES[state[i]], name_at(lo + i)])
        with open(os.path.join(self.d, "placed_runs.tsv"), "w") as f:
            f.write("ours\tend\tgame\n")
            f.writelines("0x%08X\t0x%08X\t0x%06X\n" % (a, b, a + d) for a, b, d in self.cover.runs())
        with open(os.path.join(self.d, "placed_refs.tsv"), "w") as f:
            f.write("section\tsite\tours\tplaced\tgame\tobject\n")
            for s, va, v, t, g in sorted(self.refs):
                q = self.symbol(v)
                f.write("%s\t0x%06X\t0x%08X\t%s\t%s\t%s+%#x [%s]\n" % (s, va, v, "0x%06X" % t if t is not None else "-", "0x%06X" % g if g is not None else "-", q[1], v - q[0], q[2]))
        with open(os.path.join(self.d, "equal_constants.tsv"), "w") as f:       # merge list: the file that must read the value first (by name)
            f.write("site\tours\tplaced\tgame\tobject of ours\tobject at the game's address\n")
            for va, v, t, g in sorted(self.equal):
                q = self.symbol(v)
                f.write("0x%06X\t0x%08X\t%s\t0x%06X\t%s [%s]\t%s\n" % (va, v, "0x%06X" % t if t is not None else "-", g, q[1], q[2], name_at(g)))
        with open(os.path.join(self.d, "place_overruled.tsv"), "w") as f:
            f.write("ours\tend\tby name\tby the code\tpairing\n")
            f.writelines("0x%08X\t0x%08X\t0x%06X\t0x%06X\t%s\n" % r for r in self.overruled)
        with open(os.path.join(self.d, "place_conflicts.tsv"), "w") as f:
            f.write("ours\tby the code\tby name\tobject\n")
            for v, g, k in sorted(self.conflicts):
                q = self.symbol(v)
                f.write("0x%08X\t0x%06X\t0x%06X\t%s+%#x [%s]\n" % (v, g, k, q[1], v - q[0], q[2]))
        return {k: dict(v) for k, v in tot.items()}


def lis(seq):
    tails = []
    for v in seq:
        k = bisect.bisect_left(tails, v)
        tails[k:k + 1] = [v]
    return len(tails)


def measure(s):
    """Per block of the game, over the named objects and stretches of ours that have a place there: how many lie at the game's distance from the start of
    their section, how many stand in the game's order, how many runs of one distance"""
    res, rows = {}, []
    for a, b, d in s.cover.runs():
        while a < b:
            k = bisect.bisect_right(s.starts, a)
            e = min(b, s.starts[k]) if k < len(s.starts) else b
            rows.append((a, a + d, e - a))
            a = e
    zero = {n: a - AREAS[n][0] for n, (a, _b) in s.areas.items()}
    for name, lo, hi in BLOCKS:
        r = sorted(q for q in rows if lo <= q[1] < hi)
        z = zero[".rdata" if hi <= RDATA[1] else ".data"]
        dist = [a - g for a, g, _n in r]
        res[name] = dict(size=hi - lo, objects=len(r), bytes=sum(q[2] for q in r), in_place=sum(1 for k in dist if k == z), bytes_in_place=sum(
            q[2] for q, k in zip(r, dist) if k == z), in_order=lis([q[1] for q in r]), runs=sum(1 for i, k in enumerate(dist) if not i or k != dist[i - 1]))
    return res


def show(res):
    print("%-24s %8s %8s %9s %9s %9s %9s %6s" % ("block of the game", "size", "objects", "bytes", "in place", "bytes", "in order", "runs"))
    for n, r in res["blocks"].items():
        print("%-24s %8d %8d %9d %9d %9d %9d %6d" % (n, r["size"], r["objects"], r["bytes"], r["in_place"], r["bytes_in_place"], r["in_order"], r["runs"]))
    if "bytes" in res:
        print("%-10s %s" % ("section", " ".join("%9s" % k for k in STATES)))
        for n, c in res["bytes"].items():
            print("%-10s %s" % (n, " ".join("%9d" % c.get(k, 0) for k in STATES)))
        print("addresses in the code without a place: %d, at another place than the game's: %d; put right by this step: %d reads of a constant that has several "
              "addresses, %d addresses at the edge of an object" % (res["references_without_place"], res["references_elsewhere"],
                                                                    res["references_to_equal_constants"], res["references_at_edges"]))
        print("pairs by name or order that the code overruled: %d, left open: %d; bytes counted as ours that are not the game's: %d" % (
            res["overruled"], res["conflicts"], res["own_bytes_unequal"]))


def place(d, x, args, regions):
    """The step. -> summary"""
    s = Step(d, x, args, regions)
    out, sites = s.compose()
    n = s.write(out, sites)
    tot = s.report(out)
    res = dict(bytes=tot, relocations=n, references_without_place=sum(1 for r in s.refs if r[3] is None), references_elsewhere=sum(1 for r in s.refs if r[3] is not None),
               references_at_edges=s.edges, references_to_equal_constants=len(s.equal), conflicts=len(s.conflicts), overruled=len(s.overruled),
               own_bytes_unequal=s.unequal, library=dict(s.counts), blocks=measure(s))
    with open(os.path.join(d, "data_places.json"), "w") as f:
        json.dump(res, f, indent=1)
    return res


def load(d):
    """what finallink.py has left for this step: (arguments, regions)"""
    with open(os.path.join(d, finaldata.ARGS), "rb") as f:
        args = pickle.load(f)
    shutil.copyfile(os.path.join(d, finaldata.UNPLACED), os.path.join(d, "default.exe"))
    return args, finaldata.Regions(args.pop("regions"))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dir")
    ap.add_argument("--measure", action="store_true", help="only the table of blocks; no image is written")
    ap.add_argument("--runs", metavar="BLOCK", help="the runs of equal distance of one block (beginning of its name)")
    ap.add_argument("--no-xbe", action="store_true", help="without imagebld")
    a = ap.parse_args(argv)
    import finallink
    import repo_paths
    from xbe import Xbe
    d, x = os.path.abspath(a.dir), Xbe(repo_paths.orig("default.xbe"))
    args, regions = load(d)
    if a.measure or a.runs:
        s = Step(d, x, args, regions)
        show(dict(blocks=measure(s)))
        for name, lo, hi in BLOCKS:
            if a.runs and name.startswith(a.runs):
                sec = ".rdata" if hi <= RDATA[1] else ".data"
                z = s.areas[sec][0] - AREAS[sec][0] if sec in s.areas else 0
                for p, q, dist in s.cover.runs():
                    if lo <= p + dist < hi:
                        print("  game %06x +%-6x distance %+x  %s [%s]" % (p + dist, q - p, -dist - z, *s.symbol(p)[1:]))
        return 0
    show(place(d, x, args, regions))
    return 0 if a.no_xbe else finallink.build_xbe(x, d).returncode


if __name__ == "__main__":
    sys.exit(main())
