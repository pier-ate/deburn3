"""Compare the native (non-/GL) EA online SDK objects with the game byte by byte, without address masking (p1x, p4x).

usage: python tools/earaw.py [tu-substr ..] [-v] [--alias] [--obj TU=PATH ..] [--sym NAME,..] [--selftest]

The files of src/eaonline are native objects (tools/srcsets.py), so their code can be held against the game directly.
tools/harness.py masks every number that looks like an address (0x100000, 0x400000, ..); this tool does not. For every
annotated function of src/eaonline/<tu>.cpp the object of the last harness build
(build/harness/src__eaonline__<tu>/case*.obj) is compared with the XBE:
  BYTES   a byte outside the relocation fields differs
  TARGET  a relocation field points to something else than the game's: one symbol of ours stands for two game addresses
          (over all files), a jump table entry leaves the right place, or a function with a known address (annotation)
          is not the one the game calls
  DATA    data that the file defines (tables, strings, initialised statics) differs from the game's bytes at the address
          the code uses for it
Nothing is compiled or written; about 2 s. Exit code 1 if there is a row. Run it before a landing that touches
src/eaonline; tools/ealink.py goes further and links the objects in the place of the game's.
--alias     also list the game addresses for which the files use two names (not counted: the harness does not need
            them, a link of the EA objects alone does)
--obj       take this object for the file TU (a scratch compile)
--sym       print the game addresses each NAME stands for
--selftest  change one byte outside the relocation fields, one relocation and one byte of data in memory per function /
            symbol: every one must be reported
Tests: tools/test_earaw.py.
"""
import argparse
import glob
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
DIR32, REL32 = 6, 0x14


class Image:
    """The XBE's sections as memory."""

    def __init__(self, path=None):
        self.b = b = open(path or repo_paths.orig("default.xbe"), "rb").read()
        base = struct.unpack_from("<I", b, 0x104)[0]
        n, sh = struct.unpack_from("<II", b, 0x11C)
        self.sec = [struct.unpack_from("<IIIII", b, sh - base + 56 * i)[1:] for i in range(n)]

    def at(self, va, n):
        """n bytes at va; zeros behind a section's raw data; None outside of the image"""
        for v, vs, ra, rs in self.sec:
            if v <= va < v + vs:
                r = self.b[ra + va - v:ra + min(va - v + n, rs)] if va - v < rs else b""
                return r + b"\0" * (n - len(r))
        return None


class Obj:
    """A COFF object: sec = section headers, sym = {index: (name, value, section, type, class)}, by = defined names."""

    def __init__(self, path):
        self.path = path
        with open(path, "rb") as f:
            self.b = b = f.read()
        _, ns, _, ps, nsym, oh, _ = struct.unpack_from("<HHIIIHH", b, 0)
        strt = ps + nsym * 18
        self.sec = [struct.unpack_from("<8sIIIIIIHHI", b, 20 + oh + 40 * i) for i in range(ns)]
        self.sym, i = {}, 0
        while i < nsym:
            o = ps + 18 * i
            z, off = struct.unpack_from("<II", b, o)
            n = b[strt + off:b.index(b"\0", strt + off)].decode() if z == 0 else b[o:o + 8].rstrip(b"\0").decode()
            v, sn, t, c, aux = struct.unpack_from("<IhHBB", b, o + 8)
            self.sym[i] = (n, v, sn, t, c)
            i += 1 + aux
        self.by = {}
        for n, v, sn, t, c in self.sym.values():
            if sn > 0 and not n.startswith("."):
                self.by.setdefault(n, (v, sn, t))

    def secname(self, sn):
        return self.sec[sn - 1][0].rstrip(b"\0").decode()

    def raw(self, sn):
        """bytes and relocations [(offset, symbol index, type)] of section sn (1-based)"""
        _, _, _, size, raw, rel, _, nrel, _, _ = self.sec[sn - 1]
        r = [struct.unpack_from("<IIH", self.b, rel + 10 * j) for j in range(nrel)]
        return (self.b[raw:raw + size] if raw else b"\0" * size), r

    def data(self, n):
        """bytes and relocations of the data symbol n: up to the next symbol of its section, or its end"""
        v, sn, _ = self.by[n]
        b, r = self.raw(sn)
        end = min([x[1] for x in self.sym.values() if x[2] == sn and x[1] > v] + [len(b)])
        return b[v:end], [(a - v, i, t) for a, i, t in r if v <= a < end]

    def find(self, n):
        """(value, section, type) of the function an annotation names"""
        p = n.lstrip("_")
        return self.by.get(n) or next((self.by[k] for k in self.by
                                       if k.lstrip("_") == p or k.startswith("?" + p + "@")), None)


def sources():
    return [f.replace("\\", "/") for f in sorted(glob.glob(os.path.join(ROOT, "src", "eaonline", "*.cpp")))]


def annotations(path):
    with open(path, encoding="utf-8") as f:
        return [(int(a, 16), n) for a, n in re.findall(r"^// FUNCTION: (0x[0-9A-Fa-f]+) (\S+)", f.read(), re.M)]


def data_annotations(path):
    """(q27x) `// DATA: 0x.. _Name`: data that no function of the SDK reads (the message tables, given to it by the game)"""
    with open(path, encoding="utf-8") as f:
        return [(int(a, 16), n) for a, n in re.findall(r"^// DATA: (0x[0-9A-Fa-f]+) (\S+)", f.read(), re.M)]


def link_key(path):
    """The files of the SDK in link order: by their first function; files with data only stand in front of all others, as their data do"""
    f = annotations(path)
    return (1, min(f)[0]) if f else (0, min(data_annotations(path))[0])


def plain(n):
    return n.lstrip("_").split("@")[0]


def harness_object(tu, ann):
    """(Obj, stale) of the TU's last harness build: the native object that holds most annotated functions"""
    d = os.path.join(ROOT, "build", "harness", "src__eaonline__" + tu)
    paths = [p for p in glob.glob(os.path.join(d, "case*.obj")) if open(p, "rb").read(2) == b"\x4c\x01"]
    if not paths:
        return None, False
    o = max((Obj(p) for p in paths), key=lambda o: sum(n in o.by for _, n in ann))
    src = os.path.join(ROOT, "src", "eaonline", tu + ".cpp")
    return o, os.path.getmtime(src) > min(os.path.getmtime(p) for p in paths)


class Compare:
    def __init__(self, image, plant=False):
        self.x, self.plant = image, plant
        self.where = {}    # symbol -> {game address: place}
        self.used = {}     # TU -> {symbol its code or data refers to: game address}
        self.nf = self.nb = self.nr = self.nd = self.planted = 0

    def function(self, tu, ob, va, n, used):
        hit = ob.find(n)
        if hit is None:
            return ["BYTES  0x%06X %s: not in the object" % (va, n)]
        out = []
        v, sn, _ = hit
        code, rel = ob.raw(sn)
        game = self.x.at(va, len(code) - v)
        code = bytearray(code[v:])
        self.nf, self.nb = self.nf + 1, self.nb + len(code)
        mask = set()
        if self.plant:
            free = set(range(len(code))) - {k for a, _, _ in rel for k in range(a - v, a - v + 4)}
            code[max(free)] ^= 1
            if rel:
                code[rel[-1][0] - v] ^= 1
                self.planted += 1
            self.planted += 1
        for a, i, ty in rel:
            a -= v
            mask |= set(range(a, a + 4))
            self.nr += 1
            sname, sv, ssn, _, _ = ob.sym[i]
            ours, theirs = struct.unpack_from("<i", code, a)[0], struct.unpack_from("<I", game, a)[0]
            to = (theirs - ours if ty == DIR32 else theirs + va + a + 4 - ours) & 0xFFFFFFFF
            if ssn == sn:                                  # a label of the function itself (jump table)
                if to != va + sv - v:
                    out.append("TARGET 0x%06X %s+0x%X: table entry %s at 0x%X, the game 0x%X"
                               % (va, n, a, sname, va + sv - v, to))
                continue
            key = sname if ssn == 0 or not sname.startswith("$") else tu + ":" + sname
            self.where.setdefault(key, {}).setdefault(to, "%s+0x%X" % (n, a))
            if ssn > 0:
                used[sname] = to
        diff = [k for k in range(len(code)) if k not in mask and code[k] != game[k]]
        if diff:
            out.append("BYTES  0x%06X %s: %d bytes differ, the first at +0x%X (ours %s, game %s)"
                       % (va, n, len(diff), diff[0], code[diff[0]:diff[0] + 6].hex(" "),
                          game[diff[0]:diff[0] + 6].hex(" ")))
        return out

    def data(self, tu, ob, used):
        """compares the data the code uses; what these data point to joins `used`"""
        out, todo = [], list(used)
        while todo:
            n = todo.pop(0)
            to = used[n]
            if n not in ob.by or ob.by[n][2] == 0x20:
                continue
            b, r = ob.data(n)
            g = self.x.at(to, len(b))
            if g is None:
                out.append("DATA   %s: 0x%X is outside of the image" % (n, to))
                continue
            for a, i, _ in r:                              # pointers in the data
                sname, _, ssn, _, _ = ob.sym[i]
                at = (struct.unpack_from("<I", g, a)[0] - struct.unpack_from("<i", b, a)[0]) & 0xFFFFFFFF
                key = sname if ssn == 0 or not sname.startswith("$") else tu + ":" + sname
                self.where.setdefault(key, {}).setdefault(at, "%s+0x%X" % (n, a))
                self.nr += 1
                if ssn > 0 and sname not in used:
                    used[sname] = at
                    todo.append(sname)
            self.nd += len(b)
            m = {k for a, _, _ in r for k in range(a, a + 4)}
            if self.plant and len(m) < len(b):
                b = bytearray(b)
                b[max(set(range(len(b))) - m)] ^= 1
                self.planted += 1
            diff = [k for k in range(len(b)) if k not in m and b[k] != g[k]]
            if diff:
                out.append("DATA   %s (0x%X, 0x%X bytes): %d differ, the first at +0x%X (ours %s, game %s)"
                           % (n, to, len(b), len(diff), diff[0], b[diff[0]:diff[0] + 8].hex(" "),
                              g[diff[0]:diff[0] + 8].hex(" ")))
        return out


def run(filters=(), objs=None, plant=False, verbose=False, emit=print):
    """(Compare, number of rows)"""
    c, bad, objs = Compare(Image(), plant), 0, objs or {}
    ann = {f: annotations(f) for f in sources()}
    for f, rows in ann.items():
        for a, n in rows:
            c.where.setdefault(n, {}).setdefault(a, "the annotation in " + os.path.basename(f))
    for f, rows in ann.items():
        tu = os.path.basename(f)[:-4]
        if filters and not any(a in f for a in filters):
            continue
        ob, stale = (Obj(objs[tu]), False) if tu in objs else harness_object(tu, rows)
        if ob is None:
            emit("%s: no harness build" % tu)
            continue
        if stale:
            emit("%s: the source is newer than its harness build" % tu)
        used, out = {n: a for a, n in data_annotations(f)}, []
        for va, n in rows:
            out += c.function(tu, ob, va, n, used)
        out += c.data(tu, ob, used)
        c.used[tu] = used
        bad += len(out)
        if out or verbose:
            emit("%s: %d functions, %d rows" % (tu, len(rows), len(out)))
            for x in out:
                emit("  " + x)
    for n, w in sorted(c.where.items()):
        if len(w) > 1:
            bad += 1
            if not plant:
                emit("TARGET %s stands for %s" % (n, ", ".join("0x%X (%s)" % x for x in sorted(w.items()))))
    return c, bad


def aliases(where):
    """{game address: {name: place}} with two or more names, and {name: {addresses}}"""
    names, to = {}, {}
    for n, w in where.items():
        for a in w:
            if ":" not in n and not n.startswith(("?", "$")):
                names.setdefault(a, {}).setdefault(plain(n), w[a])
                to.setdefault(plain(n), set()).add(a)
    return {a: s for a, s in sorted(names.items()) if len(s) > 1}, to


def print_aliases(where):
    two, to = aliases(where)
    for a, s in two.items():
        print("ALIAS  0x%06X %s" % (a, ", ".join("%s (%s)" % x for x in sorted(s.items()))))
    n = 0
    decl = re.compile(r"^(?!//)[^/]*?\b(\w+)(?:\[\w*\])*\s*(?:\([^;]*\)|=[^;]*)?;\s*//\s*(0x[0-9A-Fa-f]{5,8})\b")
    for f in sources() + sorted(glob.glob(os.path.join(ROOT, "include", "eaonline", "*.h"))):
        with open(f, encoding="utf-8") as h:
            for i, line in enumerate(h):
                m = decl.match(line)
                if m and m.group(1) in to:
                    n += 1
                    if int(m.group(2), 16) not in to[m.group(1)]:
                        print("NOTE   %s:%d says %s for %s, the code uses %s"
                              % (os.path.relpath(f, ROOT).replace("\\", "/"), i + 1, m.group(2), m.group(1),
                                 " ".join("0x%X" % x for x in sorted(to[m.group(1)]))))
    print("%d addresses in the comments of declarations checked" % n)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("tu", nargs="*")
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--alias", action="store_true")
    ap.add_argument("--obj", action="append", default=[], metavar="TU=PATH")
    ap.add_argument("--sym", default="")
    ap.add_argument("--selftest", action="store_true")
    a = ap.parse_args()
    c, bad = run(a.tu, dict(o.split("=", 1) for o in a.obj), a.selftest, a.v)
    if a.alias:
        print_aliases(c.where)
    for s in filter(None, a.sym.split(",")):
        print("SYM    %s: %s" % (s, ", ".join("0x%X (%s)" % x for n, w in c.where.items() if plain(n) == s
                                              for x in w.items())))
    if a.selftest:
        print("%d changes planted" % c.planted)
    print("%d functions, %d bytes of code, %d relocation fields, %d bytes of data compared; %d rows"
          % (c.nf, c.nb, c.nr, c.nd, bad))
    return 1 if bad and not a.selftest else 0


if __name__ == "__main__":
    sys.exit(main())
