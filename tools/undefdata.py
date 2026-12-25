"""The globals and tables src/ uses but never defines (b5x): what the final link still lacks, one row per object.

A harness match masks data addresses, and the whole-program link gives every `extern` without a definition a stand-in
(tools/datadefs.py standin(), zeros), so nothing complains. This list is made from the FIRST link's unresolved symbols
(link1.log, before the stand-ins) minus what src/ defines NOW, so it can be run again after every edit without a link.

usage: python tools/undefdata.py [DIR] [--class c ..] [--tu S ..] [--defs] [--out F]            no compile, ~25 s
           DIR = a finished ltcgfull directory (default: the newest build/ltcgfull_*/ with a link1.log)
           --defs  print a definition per row (type from the declaration, value from the XBE), grouped by owner TU
           --tu    only rows whose owner or user contains S

-> build/reports/undefdata.tsv: class, address, name, section (.rdata / .data / .bss part), size (sizeof where known, else
up to the next known object: `<=`), type (declaration), owner (TU), how the owner was found, users (src files), detail.
Classes:
  a  a library's, RenderWare's or EA's object (C linkage, or outside the game's data)            not ours; only counted
  b  zero at start (.bss, or zeros in the file): needs only a definition
  s  zero in the file, written by a start-up initialiser (.CRT$XCU): a definition with that expression. The detail names
     the initialiser's address and shows its code
  c  one value or a small struct (up to 16 bytes) with bytes in the file
  d  a table with values
  e  pointers in it (.reloc sites): write names, never numbers
  f  another name of, or a member in, an object src/ already defines: fix the name (esc644), no second object
  g  deliberately left undefined: config/undefdata_keep.csv (address, name, reason), and a g_k<address> name of one of the
     compiler's own pool literals (0x3B1684-0x3B2354), read through a name only to keep it opaque
  n  no address known
"""
import argparse
import bisect
import collections
import csv
import glob
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import addrcheck  # noqa: E402
import datadefs  # noqa: E402
import initcheck  # noqa: E402
import repo_paths  # noqa: E402
import xcuvals  # noqa: E402

ROOT = repo_paths.ROOT
OUT = os.path.join(ROOT, "build", "reports", "undefdata.tsv")
KEEP = os.path.join(ROOT, "config", "undefdata_keep.csv")
HINTS = os.path.join(ROOT, "config", "undefdata_hints.csv")
UNRES = re.compile(r'unresolved external symbol (?:"([^"]*)" \((\?[^)]*)\)|(\S+))')
SCALAR = {"float": 4, "int": 4, "unsigned int": 4, "long": 4, "unsigned long": 4, "short": 2, "unsigned short": 2, "bool": 1,
          "char": 1, "signed char": 1, "unsigned char": 1, "double": 8, "__int64": 8, "unsigned __int64": 8, "wchar_t": 2,
          "UTF16": 2, "CgsID": 8}
SOUNDMGR = (0x40B310, 0x411C18)       # CSoundMgr (include/audio/soundmgr.h): one object in .data, holds the players and mixers
SIZES = {"CVec2": 8, "CVec4": 16, "CMatrix": 64}        # classes the size cache lacks


def newest():
    d = [x for x in glob.glob(os.path.join(ROOT, "build", "ltcgfull*")) if os.path.exists(os.path.join(x, "link1.log"))]
    if not d:
        sys.exit("no finished ltcgfull directory with a link1.log")
    return max(d, key=os.path.getmtime)


def unresolved(d):
    """{decorated: (demangled, identifier)} of the C++ data symbols, and the sorted C data names."""
    cpp, c = {}, set()
    import undefobj
    rows = {r["name"]: r["kind"] for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8"))}
    for m in UNRES.finditer(open(os.path.join(d, "link1.log"), errors="replace").read()):
        if m.group(2):
            k = re.match(r"\?(\w+)((?:@\w+)*)@@[23]", m.group(2))
            if k:
                cpp[m.group(2)] = (m.group(1), k.group(1).replace("__opaque", ""))
        elif m.group(3) and not m.group(3).startswith("??_7"):
            n = m.group(3)
            if undefobj.is_data(n) or rows.get(n.lstrip("_")) == "data" or n.startswith("_vtbl_"):
                c.add(n)
    return cpp, sorted(c)


def src_files():
    return datadefs._real(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True))


def defined(idents):
    """{identifier: file} for the identifiers with an external definition at file scope in src/."""
    out = {}
    for f in src_files():
        rel = os.path.relpath(f, ROOT).replace(os.sep, "/")
        for line in datadefs._lines(f):
            if not line or not (line[0].isalpha() or line[0] == "_") or line.startswith(("static ", "typedef ", "#", "return")):
                continue
            code = line.split("//")[0]
            if line.startswith("extern") and "=" not in code:
                continue
            head = code.split("=")[0]
            if "{" in head and "=" not in code or not re.search(r"[;=({,]", code):
                continue
            head = re.sub(r"\[[^\]]*\]", "", head)
            for part in datadefs._split_top(head):
                m = re.match(r"[\w:<>\s\*&]*?\b(\w+)\s*(\(|;|$)", part.strip())
                if m and m.group(1) in idents:
                    if m.group(2) == "(" and "=" not in code and re.search(r"\(\s*(void|const|\w+\s*[\*&]|\w+\s+\w+|\))", part):
                        continue                       # a prototype
                    out.setdefault(m.group(1), rel)
    return out


def users(idents):
    """{identifier: [src files that name it]} (headers count through the .cpp files only where the .cpp names it)."""
    out = collections.defaultdict(list)
    for f in src_files():
        rel = os.path.relpath(f, ROOT).replace(os.sep, "/")
        words = set()
        for line in datadefs._lines(f):
            if line.lstrip().startswith("extern") and "=" not in line:
                continue
            words.update(re.findall(r"[A-Za-z_]\w*", line.split("//")[0]))
        for i in words & idents:
            out[i].append(rel)
    return out


def xcu():
    """[(first entry index, segment, TU)], the table order of the initialisers, by function address."""
    seg = {int(r["xcu_segment"]): r["provisional_path"] for r in datadefs.tu_rows() if r["xcu_segment"]}
    rows = [(int(r["first_entry_index"]), int(r["segment_index"]))
            for r in csv.DictReader(open(os.path.join(ROOT, "config", "xcu", "xcu_segments.csv")))]
    f = initcheck.File()
    tab = struct.unpack("<%dI" % ((xcuvals.TABLE[1] - xcuvals.TABLE[0]) // 4),
                        f.read(xcuvals.TABLE[0], xcuvals.TABLE[1] - xcuvals.TABLE[0]))
    first = {}
    for i, fn in enumerate(tab):
        if fn:
            first.setdefault(fn, i)
    return rows, seg, first


def disasm(img, va, n=14):
    """The initialiser's instructions as one line (absolute operands stay)."""
    out = []
    for i in img.func(va) or []:
        if i.mnemonic in ("ret", "int3", "nop") or len(out) >= n:
            break
        out.append(("%s %s" % (i.mnemonic, re.sub(r"(?:dword|qword|xmmword|byte|word) ptr ", "", i.op_str))).strip())
    return "; ".join(out)


def literal(b, t):
    """C literal of a scalar of type t."""
    if t == "float":
        v = struct.unpack("<f", b)[0]
        if v != v or abs(v) > 3.4e38 and b[:2] != b"\xff\xff":
            return "0.0f /* bits %#x */" % struct.unpack("<I", b)[0]
        s = next((s for p in range(1, 10) for s in ["%.*g" % (p, v)] if abs(float(s)) < 3.4028235e38 and
                  struct.pack("<f", float(s)) == b), "%.9g" % v)
        if "e" in s and 1e-5 <= abs(v) < 1e9:                      # 6.4e+02 -> 640.0, 1e-04 -> 0.0001
            s = ("%.15f" % float(s)).rstrip("0")
            s += "0" if s.endswith(".") else ""
        return (s if "." in s or "e" in s else s + ".0") + "f"
    if t == "double":
        v = struct.unpack("<d", b)[0]
        s = repr(v)
        return s
    if t == "bool":
        return "true" if b[0] else "false"
    if t == "CgsID":
        return "0x%016Xui64" % int.from_bytes(b, "little")
    if t == "UTF16":
        v = int.from_bytes(b, "little")
        return "'%c'" % v if 32 <= v < 127 and v not in (39, 92) else "%#x" % v if v else "0"
    v = int.from_bytes(b, "little", signed=not t.startswith("unsigned"))
    if t.startswith("unsigned") and v > 0xFFFF:
        return "%#x" % v
    return "0x7FFFFFFF" if v == 0x7FFFFFFF else "-0x7FFFFFFF - 1" if v == -0x80000000 else str(v)


def floaty(b):
    """Do these 4 bytes look like a float rather than an int (a round float between 0.001 and 1e6)?"""
    v, u = struct.unpack("<f", b)[0], struct.unpack("<I", b)[0]
    return u > 1 << 20 and v == v and 1e-3 < abs(v) < 1e6 and (not u & 0xFFF or abs(v * 100 - round(v * 100)) < 1e-4)


def plain(spec):
    s = " ".join(w for w in spec.split() if w not in ("const", "volatile", "static", "extern"))
    return {"unsigned": "unsigned int", "DWORD": "unsigned long", "D3DCOLOR": "unsigned long", "uint": "unsigned int"}.get(s, s)


class Rows:
    def __init__(self, d):
        self.dir = d
        self.names = addrcheck.Names()
        self.gmem, self.by = xcuvals.game()[:2]
        self.file = initcheck.File()
        self.decls = datadefs.declarations()
        self.syms = datadefs.symbols_csv()
        self.own = datadefs.Owners()
        self.rels = sorted(int(r["site_va"], 16) for r in csv.DictReader(open(repo_paths.build_map("relocs.csv")))
                           if int(r["site_va"], 16) >= datadefs.RDATA[0])
        self.native = {int(r["address"], 16) for r in csv.DictReader(open(os.path.join(ROOT, "config", "data_native.csv"), encoding="utf-8"))}
        self.keep = {}
        if os.path.exists(KEEP):
            self.keep = {(int(r["address"], 16), r["name"]): r["reason"] for r in csv.DictReader(open(KEEP, encoding="utf-8"))}
        self.hints = {}                                    # address -> (element count or 0, owner TU or "")
        if os.path.exists(HINTS):
            self.hints = {int(r["address"], 16): (int(r["count"] or 0), r["owner"]) for r in csv.DictReader(open(HINTS, encoding="utf-8"))}
        self.xrows, self.xseg, self.xfirst = xcu()
        self.xlo = [r[0] for r in self.xrows]
        import convprobe as cp
        self.img = cp.xbe_image()

    def init_tu(self, fn):
        """TU of a start-up initialiser: its place in the .CRT$XCU table."""
        i = self.xfirst.get(fn)
        if i is None:
            return None
        return self.xseg.get(self.xrows[bisect.bisect_right(self.xlo, i) - 1][1])

    def writers(self, lo, hi):
        if not hasattr(self, "_w"):
            self._w = collections.defaultdict(set)
            for r in csv.DictReader(open(repo_paths.build_map("datarefs.csv"))):
                if "WRITE" in r["ref_type"]:
                    self._w[int(r["target_va"], 16)].add(int(r["func_va"], 16))
        out = collections.Counter()
        for a in range(lo, hi):
            for f in self._w.get(a, ()):
                out[self.own.tu_of_func(f) or "?"] += 1
        return out

    def owner(self, addr, limit, fn, used):
        if addr in self.hints and self.hints[addr][1]:
            return self.hints[addr][1], "config/undefdata_hints.csv"
        if fn:
            t = self.init_tu(fn)
            if t:
                return t, "initialiser's segment"
        t, how = self.own.owner(addr, limit)
        if t:
            return t, how
        w = self.writers(addr, min(limit, addr + 0x400))
        w.pop("?", None)
        if len(w) == 1:
            return next(iter(w)), "sole writer"
        if len(used) == 1:
            return used[0], "sole user in src"
        return "?", how

    def build(self):
        cpp, clang = unresolved(self.dir)
        idents = {i for _d, i in cpp.values()}
        have, use = defined(idents), users(idents)
        rows, done = [], set()
        game = sorted(set(self.names.exp.values()))
        # the objects src/ defines, with their extent (for class f)
        alldef = defined(set(self.names.exp))
        at = {}
        for n, f in alldef.items():
            at.setdefault(self.names.exp[n], (n, f))
        lo = sorted(at)
        for mg, (dem, i) in sorted(cpp.items(), key=lambda kv: kv[1][1]):
            if i in have or i in done:
                continue
            done.add(i)
            ds = self.decls.get(i, [])
            a = self.names.exp.get(i) or datadefs.address_of(i, ds, self.syms)[0]
            if not a and re.search(r"[a-z_](3[6-9AB][0-9A-F]{4}|[45][0-9A-F]{5})_?$", i):     # g_vs3EA678
                a = int(re.search(r"([0-9A-F]{6})_?$", i).group(1), 16)
            d = sorted(ds, key=lambda d: (not d["file"].startswith("include/"), d["addr"] is None))
            decl = "%s %s" % (d[0]["spec"], d[0]["decl"]) if d else dem
            r = dict(cls="n", addr=a or 0, name=i, mangled=mg, sec="?", size=0, exact=False, type=decl, decl=d[0] if d else None,
                     owner="?", how="", users=use.get(i, []), detail="")
            rows.append(r)
            if not a:
                r["owner"] = r["users"][0] if len(r["users"]) == 1 else "?"
                continue
            if not datadefs.RDATA[0] <= a < datadefs.BSS[1]:
                r["cls"], r["detail"] = "a", "outside the game's data"
                continue
            k = bisect.bisect_right(game, a)
            nxt = game[k] if k < len(game) else datadefs.BSS[1]
            z = self.size(i, d[0] if d else None, dem)
            r["exact"], r["size"] = bool(z), z or self.bound(a, min(nxt - a, 0x4000), d[0] if d else None)
            g0 = self.file.read(a, r["size"])
            g1 = bytes(self.gmem[a:a + r["size"]])
            r["sec"] = ".rdata" if a < datadefs.RDATA[1] else ".data" if a < datadefs.BSS[0] else ".bss"
            r["g0"], r["g1"] = g0, g1
            p = bisect.bisect_left(self.rels, a)
            sites = []
            while p < len(self.rels) and self.rels[p] < a + r["size"]:
                sites.append(self.rels[p])
                p += 1
            r["sites"] = sites
            fn = next((self.by[x] for x in range(a, a + r["size"]) if x in self.by), None)
            r["owner"], r["how"] = self.owner(a, a + max(1, r["size"]), fn, r["users"])
            # class
            j = bisect.bisect_right(lo, a) - 1
            f = None
            if j >= 0:
                n, tu = at[lo[j]]
                zz = self.names.sizes.get(n) or 0
                if lo[j] == a or a < lo[j] + zz:
                    f = "%s+%#x in %s" % (n, a - lo[j], tu)
            if (a, i) in self.keep:
                r["cls"], r["detail"] = "g", self.keep[a, i]
            elif a in self.native:
                r["cls"], r["detail"] = "g", "defined by a file without /GL in the game (config/data_native.csv)"
            elif self.library(a, r["size"]):
                r["cls"], r["detail"] = "a", "RenderWare / CRT code uses it too: " + self.library(a, r["size"])
            elif i.startswith("g_k") and 0x3B1684 <= a < 0x3B2354:
                r["cls"], r["detail"] = "g", "literal of the compiler's own pool: " + xcuvals.show(g0[:4])
            elif f:
                r["cls"], r["detail"] = "f", f
            elif self.container(a):
                r["cls"] = "f"
                r["detail"] = "member at +%#x of the object %#x that the initialiser %#x constructs (%s)" % self.container(a)
            elif sites:
                r["cls"] = "e"
                r["detail"] = "%d pointers: %s" % (len(sites), ", ".join(self.reach(s) for s in sites[:4]))
            elif any(g0):
                small = r["size"] <= 16
                r["cls"] = "c" if small else "d"
                r["detail"] = " ".join(xcuvals.show(g0[k:k + 4]) for k in range(0, min(16, r["size"]), 4))
            elif any(g1) or fn:
                r["cls"] = "s"
                r["detail"] = "%s = %s  <- %#x: %s" % (i, " ".join(xcuvals.show(g1[k:k + 4]) for k in range(0, min(16, r["size"]), 4)),
                                                       fn or 0, disasm(self.img, fn) if fn else "")
            else:
                r["cls"] = "b"
            if len(ds) > 1:
                forms = {(re.sub(r"\s+", " ", x["spec"]), re.sub(r"\s+", "", x["decl"])) for x in ds}
                if len(forms) > 1:
                    r["detail"] += "  [%d declarations differ]" % len(forms)
            al = sorted(n for n in self.names.by.get(a, ()) if n != i)
            if al:
                r["detail"] += "  [same address: %s]" % ", ".join(al[:4])
        self.primaries(rows)
        self.neighbours(rows)
        return rows, clang

    def bound(self, a, gap, d):
        """Size of an object of unknown bound: config/undefdata_hints.csv's count, else up to the next known object, but not
        into the run of header constants each file has behind its tables in .rdata (2.2369363, 0.44704, pi/180 ..), and for an
        int table not into values that are plainly floats (another object)."""
        t = plain(d["spec"]) if d else ""
        unit = 4 if d and "*" in d["decl"] else SCALAR.get(t) or SIZES.get(t) or self.names.sizes.get(t) or 4
        if d and "*" not in d["decl"]:
            for x in re.findall(r"\[\s*(\w+)\s*\]", d["decl"]):
                unit *= int(x, 0) if x[0].isdigit() else 1
        if a in self.hints and self.hints[a][0]:
            return self.hints[a][0] * unit
        g = self.file.read(a, gap)
        if a < datadefs.RDATA[1]:
            for run in (b"\xf7\x29\x0f\x40\x6d\xe2\xe4\x3e", b"\x35\xfa\x8e\x3c\xe1\x2e\x65\x42"):
                k = g.find(run)
                if k > 0 and (a + k) % 4 == 0:
                    gap = min(gap, k)
        if t in ("int", "unsigned int") and d and "*" not in d["decl"]:
            k = next((k for k in range(4, gap - 3, 4) if floaty(g[k:k + 4])), gap)
            gap = min(gap, k)
        return gap

    def primaries(self, rows):
        """Several undefined names of one address: the one most files use stays, the others are class f."""
        g = collections.defaultdict(list)
        for r in rows:
            if r["addr"] and r["cls"] in "bcdes":
                g[r["addr"]].append(r)
        for l in g.values():
            if len(l) > 1:
                l.sort(key=lambda r: (-len(r["users"]), bool(re.search(r"[0-9A-Fa-f]{6}", r["name"])), r["name"]))
                for r in l[1:]:
                    r["cls"] = "f"
                    r["detail"] = "second name of %s (undefined too)  %s" % (l[0]["name"], r["detail"])

    def neighbours(self, rows):
        """An object several TUs use: the user whose place in the link lies between the owners of the objects before and
        behind it (the data streams rise with the link order), if there is exactly one; else the only user that is left."""
        sure = sorted((r["addr"], self.own.index.get(r["owner"], -1)) for r in rows if r["addr"] and r["owner"] in self.own.index)
        at = [s[0] for s in sure]
        for r in rows:
            if r["owner"] != "?" or not r["addr"] or r["sec"] == "?":
                continue
            k = bisect.bisect_left(at, r["addr"])
            lo = [i for x, i in sure[max(0, k - 3):k] if r["addr"] - x < 0x200]
            hi = [i for x, i in sure[k:k + 3] if x - r["addr"] < 0x200]
            if not lo or not hi:
                continue
            u = [t for t in self.own.users(r["addr"], r["addr"] + max(1, r["size"])) if t in self.own.index]
            c = [t for t in u if min(lo[-1], hi[0]) <= self.own.index[t] <= max(lo[-1], hi[0])]
            if len(c) == 1:
                r["owner"], r["how"] = c[0], "user between the neighbours' owners"
        for r in rows:                                      # no proof: the src user with the most stores, then references
            if r["owner"] == "?" and r["addr"] and r["sec"] != "?" and r["users"]:
                hi = r["addr"] + max(1, min(r["size"], 0x400))
                w, u = self.writers(r["addr"], hi), self.own.users(r["addr"], hi)
                l = sorted(r["users"], key=lambda t: (-w[t], -u[t], self.own.index.get(t, 1 << 20)))
                r["owner"], r["how"], r["guesses"] = l[0], "GUESS: most stores / references", l

    def library(self, a, size):
        """Library functions that touch an object outside the game's own stretch of data (0x3830E0-0x756000), or "". RenderWare's
        render-state cache 0x75D2A0-0x75DE20 and its memory functions 0x7593D4 have game names in our headers."""
        if 0x3830E0 <= a < 0x756000:
            return ""
        out, at = set(), self.own.ref_addrs
        i = bisect.bisect_left(at, a)
        while i < len(at) and at[i] < a + max(1, min(size, 0x100)):
            out |= {f for f in self.own.refs[at[i]] if 0x1CF05E <= f < 0x257580}
            i += 1
        return ", ".join("%#x" % f for f in sorted(out)[:3])

    def container(self, a):
        """(offset, object, initialiser, name) if a lies inside an object some start-up initialiser constructs, else None."""
        if not hasattr(self, "_c"):
            hi = collections.defaultdict(int)
            for x, fn in self.by.items():
                if datadefs.BSS[0] <= x < datadefs.BSS[1] or 0x3F7000 <= x < datadefs.BSS[0]:
                    hi[fn] = max(hi[fn], x)
            self._c = []
            lo = {}
            for x, fn in self.by.items():
                lo[fn] = min(lo.get(fn, x), x)
            for fn, top in hi.items():
                if top - lo[fn] < 8:
                    continue
                ins = [(i.mnemonic, i.op_str) for i in (self.img.func(fn) or [])[:5]]
                if not any(m in ("call", "jmp") for m, _o in ins):
                    continue
                o = next((int(m.group(1), 16) for _m, s in ins for m in [re.match(r"e[a-z]{2}, (0x[0-9a-f]+)$", s)] if m), 0)
                if datadefs.RDATA[1] <= o <= top:
                    self._c.append((o, top, fn))
            self._c.sort()
        if SOUNDMGR[0] < a < SOUNDMGR[1]:
            return a - SOUNDMGR[0], SOUNDMGR[0], 0, "g_soundMgr, static data"
        for o, top, fn in self._c[:bisect.bisect_right(self._c, (a, 1 << 40, 0))]:
            if o < a <= top:
                return a - o, o, fn, "/".join(sorted(self.names.by.get(o, ()))[:2]) or "no name"
        return None

    def size(self, i, d, dem):
        if d:
            t, dims = plain(d["spec"]), re.findall(r"\[([^\]]*)\]", d["decl"])
            unit = 4 if "*" in d["decl"] else SCALAR.get(t) or SIZES.get(t) or self.names.sizes.get(t)
            if unit and all(re.fullmatch(r"\s*(0x[0-9a-fA-F]+|\d+)\s*", x) for x in dims):
                for x in dims:
                    unit *= int(x, 0)
                return unit
            if any(not x.strip() for x in dims):
                return 0
        return self.names.sizes.get(i, 0)

    def reach(self, s):
        p = struct.unpack("<I", self.file.read(s, 4))[0]
        if p < 0x2CC000:
            return "%#x %s" % (p, self.names.func(p))
        z = addrcheck.cstring(self.File_img(), p, False) if datadefs.RDATA[0] <= p < datadefs.BSS[0] else b""
        if 3 <= len(z) <= 200 and all(32 <= c < 127 or c in (9, 10) for c in z[:-1]):
            return '"%s"' % z[:-1].decode()
        return "%#x %s" % (p, self.names.data(p))

    def File_img(self):
        f = self.file

        class R:
            read = staticmethod(f.read)
        return R


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("dir", nargs="?")
    ap.add_argument("--class", dest="cls", nargs="*", default=[])
    ap.add_argument("--tu", nargs="*", default=[])
    ap.add_argument("--defs", action="store_true")
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args(argv)
    R = Rows(a.dir or newest())
    rows, clang = R.build()
    rows.sort(key=lambda r: (r["cls"], r["addr"], r["name"]))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("class\taddress\tname\tsection\tsize\ttype\towner\thow\tusers\tdetail\n")
        for r in rows:
            f.write("%s\t%#x\t%s\t%s\t%s%#x\t%s\t%s\t%s\t%s\t%s\n" % (
                r["cls"], r["addr"], r["name"], r["sec"], "" if r["exact"] else "<=", r["size"], r["type"], r["owner"],
                r["how"], ",".join(r["users"]), r["detail"].replace("\t", " ").replace("\n", "\\n")))
        for n in clang:
            f.write("a\t0x0\t%s\t?\t0\tC linkage\t-\t\t\t\n" % n)
    n = collections.Counter(r["cls"] for r in rows)
    n["a"] += len(clang)
    print("  ".join("%s %d" % k for k in sorted(n.items())), " ours: %d" % sum(v for k, v in n.items() if k != "a"))
    print("->", os.path.relpath(a.out, ROOT))
    if a.defs:
        sel = [r for r in rows if (not a.cls or r["cls"] in a.cls)
               and (not a.tu or any(s in r["owner"] or any(s in u for u in r["users"]) for s in a.tu))]
        for tu in sorted({r["owner"] for r in sel}):
            print("\n// %s" % tu)
            for r in sorted((r for r in sel if r["owner"] == tu), key=lambda r: r["addr"]):
                print(define(r))
    return 0


def define(r):
    d = r["decl"]
    txt = "%s;" % r["type"]
    if d and r["cls"] in "cds" and r.get("g1") and r["exact"]:
        t = plain(d["spec"])
        if t in SCALAR and "*" not in d["decl"]:
            z = SCALAR[t]
            v = [literal(r["g1"][k:k + z], t) for k in range(0, r["size"], z)]
            txt = "%s = %s;" % (r["type"], v[0] if "[" not in d["decl"] else "{ %s }" % ", ".join(v))
    return "%-70s // 0x%08X  [%s] %s | %s" % (txt, r["addr"], r["cls"], r["detail"][:150], ",".join(r["users"]))


if __name__ == "__main__":
    sys.exit(main())
