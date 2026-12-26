"""The game address of every data object of a finished whole-program link, with the evidence (p9x).

A MATCH reads its globals in the game's instruction order, so the operand of our function at a place and the game's operand at the same
place are one object. This tool collects those pairs over all functions that match in a finished link (tools/ltcgfull.py), follows the
pointers in the objects found so far (.reloc), adds the addresses that names, comments and config/symbols.csv give, and says
where the sources disagree. tools/datalayout.py uses it for the order of our data; tools/finaldata.py for objects without an address.

usage: python tools/dataaddr.py [DIR] [--all] [--name S ..] [--out F] [--rows]          no compile, no link; ~1 min
           DIR = a finished ltcgfull directory (default: as tools/addrcheck.py)
           --all   print every object, not only those without a declared address and the disagreements
           --rows  print config/symbols.csv rows for the objects whose address only the code or the pointers give

-> build/reports/dataaddr.tsv: ours, game, symbol, object file, how (declared, name, code N, pointer N, value), note
  declared   config/symbols.csv or the comment at the declaration
  name       the name spells the address (g_ps3E8288, g_fe_56C850)
  code N     operands of matching functions (weight 4 for one that names the start of the object); when none names the start, the first
             bytes agree as well
  inner N    only operands behind the start, and both starts are zero: a lead, not used by finaldata.py or --rows
  shift N    a library object, placed by its object file's distance (N others agree)
  pointer N  N pointers in other objects
  value      a string that the game holds once
Notes: CONFLICT (two sources name two addresses), SAME AS x (another name of ours has the same address: two objects for one), D3D library
objects are listed by their C++ or C name like all others.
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

ROOT = repo_paths.ROOT
OUT = os.path.join(ROOT, "build", "reports", "dataaddr.tsv")
MAPROW = re.compile(r"\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(f\s+)?(?:i\s+)?(\S+)\s*$")
SECROW = re.compile(r"\s*([0-9a-f]{4}):([0-9a-f]{8}) ([0-9a-f]{8})H (\S+)\s")
GAME_DATA = (0x36B7C0, 0x76C000)
LIB_DATA = (0x2F0000, 0x36B7C0)                 # data of the library sections (D3D, XGRPH, DSOUND ..), beside their code
STANDIN_END = re.compile(r"standin_end_")


def name_address(name):
    """The game data address an identifier spells at its end (g_ps3E8288, g_k3A1248__opaque, g_fe44CFC0_), or None."""
    m = re.search(r"(?:^|[^0-9A-Fa-f]|[g-zG-Z_])([0-9A-F]{6})(?:__opaque)?_?$", name or "") or \
        re.search(r"[a-z_]([0-9A-F]{6})(?:__opaque)?_?$", name or "")
    a = int(m.group(1), 16) if m else 0
    return a if GAME_DATA[0] <= a < GAME_DATA[1] else None


class Sym:
    __slots__ = ("q", "name", "obj", "sec", "ident", "end")

    def __init__(self, q, name, obj, sec):
        self.q, self.name, self.obj, self.sec, self.ident, self.end = q, name, obj, sec, datacheck.ident(name), 0


def read_map(mapf, text):
    """[Sym] of the data symbols, sorted; sec = the map's section piece (.rdata, .data, .bss, D3D_RD ..)."""
    secs, out = [], []
    for line in open(mapf, errors="replace"):
        m = SECROW.match(line)
        if m:
            secs.append((int(m.group(1), 16), int(m.group(2), 16), int(m.group(3), 16), m.group(4)))
            continue
        m = MAPROW.match(line)
        if not m or m.group(5):
            continue
        s, o, q = int(m.group(1), 16), int(m.group(2), 16), int(m.group(4), 16)
        name = next((n for a, b, z, n in secs if a == s and b <= o < b + max(z, 1)), None)
        if name is None or name.startswith((".text", ".CRT", ".idata", ".edata", ".XBLD")) or text[0] <= q < text[1]:
            continue
        out.append(Sym(q, m.group(3), m.group(6), name))
    out.sort(key=lambda s: (s.q, s.name))
    qs = sorted({s.q for s in out})
    for s in out:
        i = bisect.bisect_right(qs, s.q)
        s.end = qs[i] if i < len(qs) else s.q + 4
    return out


def relocs(ln):
    """{address in our data: value} of the link's base relocations (pointers in tables and objects)."""
    out = {}
    d = open(ln.dll, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    rva, size = struct.unpack_from("<II", d, pe + 24 + 96 + 40)
    data = ln.img.read(ln.img.base + rva, size) or b""
    p = 0
    while p + 8 <= len(data):
        page, n = struct.unpack_from("<II", data, p)
        if n < 8:
            break
        for k in range(8, n, 2):
            e = struct.unpack_from("<H", data, p + k)[0]
            if e >> 12 == 3:
                a = ln.img.base + page + (e & 0xFFF)
                if not ln.in_text(a):
                    out[a] = struct.unpack("<I", ln.img.read(a, 4))[0]
        p += n
    return out


LIB_SECTIONS = ("D3D", "XGRPH")


class Addresses:
    """by[sym] = (game address, how, note); pairs[q][p] = number of operands; statics = objects the map does not list."""

    def __init__(self, d=None, log=lambda *_: None):
        import dllcmp
        self.dir = d or addrcheck.default_dir()
        ln = self.ln = addrcheck.Link(self.dir)
        ln.dll = dllcmp.locate(self.dir)[0]
        self.names = addrcheck.Names()
        self.syms = read_map(ln.mapf, ln.img.text)
        self.at = collections.defaultdict(list)
        for s in self.syms:
            self.at[s.q].append(s)
        self.qs = sorted(self.at)
        log("link read: %d data symbols" % len(self.syms))
        self.pairs = collections.defaultdict(collections.Counter)      # our operand -> game operands
        self.users = collections.defaultdict(set)                      # our operand -> TUs that read it
        self.fns = collections.defaultdict(set)                        # our operand -> functions
        for va, f in ln.funcs.items():
            if f[3] != "MATCH":
                continue
            for o in ln.operands(va):
                if not ln.in_text(o.ours) and o.ours >= ln.img.base + 0x1000 and o.game >= LIB_DATA[0]:
                    self.pairs[o.ours][o.game] += 1
                    self.users[o.ours].add(o.tu)
                    self.fns[o.ours].add(va)
        log("%d operands paired" % sum(sum(c.values()) for c in self.pairs.values()))
        self.rel = relocs(ln)
        self.ptr = collections.defaultdict(collections.Counter)        # our pointer value -> game pointer values
        self.solve(log)

    def below(self, q):
        i = bisect.bisect_right(self.qs, q) - 1
        return self.at[self.qs[i]] if i >= 0 else []

    def votes(self, table, s):
        """Counter of game addresses the pairs inside a symbol's extent give it."""
        c = collections.Counter()
        for q in table["keys"][bisect.bisect_left(table["keys"], s.q):bisect.bisect_left(table["keys"], s.end)]:
            for p, n in table["t"][q].items():
                c[p - (q - s.q)] += n * (4 if q == s.q else 1)
        return c

    @staticmethod
    def table(t):
        return dict(t=t, keys=sorted(t))

    def same_start(self, s, g):
        """Do the first 16 bytes agree (pointers left out)? None when both are zero or only pointers stand there."""
        seen = False
        for k in range(0, min(16, max(s.end - s.q, 4)), 4):
            if s.q + k in self.rel or g + k + 4 > len(self.ln.gmem):
                continue
            a, b = self.ln.img.read(s.q + k, 4) or bytes(4), bytes(self.ln.gmem[g + k:g + k + 4])
            if a != b:
                return False
            seen = seen or any(a)
        return True if seen else None

    def declared(self, s):
        a = self.names.exp.get(s.ident or "")
        return a if a and LIB_DATA[0] <= a < GAME_DATA[1] else None

    def solve(self, log):
        by = self.by = {}
        code = self.table(self.pairs)
        gm = self.ln.gmem
        for s in self.syms:
            c, how, note = self.votes(code, s), None, ""
            d, n = self.declared(s), name_address(s.ident)
            best = c.most_common(1)[0][0] if c else None
            if d:
                how = "declared"
                if best and best != d and c[d] == 0:
                    note = "CONFLICT code %#x x%d" % (best, c[best])
                by[s] = [d, how, note]
            elif n and (best is None or c[n]):
                by[s] = [n, "name", ""]
            elif best:
                # Votes from behind the start only: they may belong to an object the map does not list (a header's static const behind
                # D3DPRIMITIVETOVERTEXCOUNT named 0x383248). The first bytes decide; two empty starts decide nothing ("inner").
                if s.q not in self.pairs:
                    same = self.same_start(s, best)
                    if same is False:
                        continue
                    if same is None:
                        by[s] = [best, "inner %d" % c[best], ""]
                        continue
                by[s] = [best, "code %d" % c[best], "CONFLICT " + " ".join("%#x x%d" % x for x in c.most_common(3)) if len(c) > 1 else ""]
        # a string that the game holds once
        blob = bytes(gm[0x383000:0x3B2354])
        for s in self.syms:
            if s in by or not s.name.startswith("??_C@"):
                continue
            t = addrcheck.cstring(self.ln.img, s.q, s.name.startswith("??_C@_1"))
            i = blob.find(b"\0" + t)
            if i >= 0 and blob.find(b"\0" + t, i + 1) < 0:
                by[s] = [0x383001 + i, "value", ""]
        # pointers in the objects found so far, until nothing new comes
        for _round in range(6):
            n0 = len(by)
            ptr = collections.defaultdict(collections.Counter)
            for a, v in self.rel.items():
                if self.ln.in_text(v):
                    continue
                for s in self.below(a):
                    if s in by and a < s.end:
                        g = by[s][0] + a - s.q
                        p = struct.unpack("<I", bytes(gm[g:g + 4]))[0] if g + 4 <= len(gm) else 0
                        if LIB_DATA[0] <= p < GAME_DATA[1]:
                            ptr[v][p] += 1
                        break
            t = self.table(ptr)
            self.ptr = ptr
            for s in self.syms:
                c = self.votes(t, s)
                if not c:
                    continue
                best = c.most_common(1)[0][0]
                if s not in by:
                    by[s] = [best, "pointer %d" % c[best], "CONFLICT " + " ".join("%#x x%d" % x for x in c.most_common(3)) if len(c) > 1 else ""]
            log("round %d: %d objects with an address" % (_round, len(by)))
            if len(by) == n0:
                break
        self.library(by, log)
        share = collections.defaultdict(list)
        for s, (a, _h, _n) in by.items():
            if not s.name.startswith("__real@"):
                share[a].append(s)
        for a, l in share.items():
            if len({s.q for s in l}) > 1:
                for s in l:
                    o = next(x for x in l if x.q != s.q)
                    by[s][2] = (by[s][2] + "; " if by[s][2] else "") + "SAME AS " + o.name
        return by

    def library(self, by, log):
        """The D3D / XGRPH library objects. A pointer says little there (few, and into tables LTCG laid out anew), so those rows go.
        An object file's data keeps its inner order: where the code names two or more of its objects and all are moved by the
        same distance, the others are moved by it too."""
        lib = [s for s in self.syms if s.sec.startswith(LIB_SECTIONS) and s.q < s.end]
        groups = collections.defaultdict(list)
        for s in lib:
            if s in by and by[s][1].startswith("pointer"):
                del by[s]
            if not s.name.startswith(("??_C@", "__real@")):
                groups[s.obj, s.sec].append(s)
        n = 0
        for (_obj, _sec), l in groups.items():
            anchor = {s.q: by[s][0] - s.q for s in l if s in by and "CONFLICT" not in by[s][2]
                      and (by[s][1] == "declared" or by[s][1].startswith("code") and int(by[s][1].split()[1]) >= 4)}
            if len(anchor) >= 2 and len(set(anchor.values())) == 1:
                d = next(iter(anchor.values()))
                for s in l:
                    if s not in by or by[s][0] != s.q + d:
                        by[s] = [s.q + d, "shift %d" % len(anchor), ""]
                        n += 1
        log("%d library objects placed by their object file's distance" % n)


def short(o):
    return o.replace("__", "/") if o.endswith(".obj") else o


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dir", nargs="?")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--name", nargs="*", default=[])
    ap.add_argument("--rows", action="store_true")
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args(argv)
    A = Addresses(a.dir, lambda t: print("  " + t, file=sys.stderr))
    rows, cnt = [], collections.Counter()
    for s in A.syms:
        if s.name.startswith("__real@") or STANDIN_END.search(s.name):
            continue
        g, how, note = A.by.get(s, (None, "", "no address"))
        rows.append((s, g, how, note))
        cnt[how.split()[0] if how else "none"] += 1
        cnt["conflict"] += "CONFLICT" in note
        cnt["shared"] += "SAME AS" in note
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("ours\tgame\tsection\tsymbol\tobject\thow\tnote\n")
        for s, g, how, note in rows:
            line = "%#x\t%s\t%s\t%s\t%s\t%s\t%s" % (s.q, "0x%08X" % g if g else "", s.sec, s.name, short(s.obj), how, note)
            fh.write(line + "\n")
            if a.name and not any(n in s.name for n in a.name):
                continue
            if (a.all or a.name or not g or note or how.split()[0] not in ("declared", "value")) and not a.rows:
                print(line)
    if a.rows:
        have = {l.split(",")[0] for l in open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8")}
        for s, g, how, note in rows:
            if g and how.split()[0] in ("code", "pointer", "name") and s.ident and "0x%08X" % g not in have and not note:
                print("0x%08X,%s,data,,%s,dataaddr,%s" % (g, s.ident, "high" if how != "name" else "medium", how + " " + s.name))
    print(" ".join("%s %d" % x for x in cnt.most_common()), file=sys.stderr)


if __name__ == "__main__":
    main()
