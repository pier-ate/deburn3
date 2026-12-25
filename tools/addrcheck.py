"""What the masks hide in MATCHing functions: WHICH function a call reaches and WHICH member of a global an address names
(b3x; the method is b2x's, who found four real bugs in functions with score 0).

tools/harness.py and ltcgfull.py mask every address, so a function that calls the wrong handler, passes the wrong record or
compares with the wrong page object still MATCHes. This tool reads a FINISHED whole-program link (tools/ltcgfull.py) and
compares every address operand of every function that matches there with the game's: no compile, no link.

usage: python tools/addrcheck.py [DIR] [--va 0x..] [--tu S] [--all] [--no-tables] [--out F]
           DIR = a finished ltcgfull directory (default: $B3_LTCGFULL_OUT, else the newest build/ltcgfull*)
           --all also prints / writes the rows config/addrcheck_ignore.txt explains
       python tools/addrcheck.py [DIR] --at 0x6DCAC[,N] ..   the game's and our instructions around an address, ours with names

Our operand is resolved to `symbol + offset` through the link's map; the symbol says what the game's operand must be: its
declared address (symbols.csv, `// 0x` comments) + offset for data, the FUNCTION annotation for code, the bits for float
literals, the characters for strings, the class's table for vtables. Jump tables are compared entry by entry
(tools/switchcheck.py's reader), vtables slot by slot (config/vtable_slots.csv).

Classes (build/reports/addrcheck.tsv: class, function, tu, place, game, ours, detail):
  WRONG-CALLEE   a call / jump / function pointer reaches another function than in the game
  WRONG-MEMBER   the right object, another offset (or a neighbour within 0x1000 bytes)
  WRONG-OBJECT   another global object
  WRONG-VALUE    a float literal or string whose bytes differ from the game's at that place
  LITERAL        the game reads a named object outside the float pool, we a literal with the same start value: wrong as soon as
                 something writes the object (tuning), and never byte-identical
  WRONG-SLOT     a vtable slot holds another function;  WRONG-VTABLE  the class stores another table than the game
  WRONG-CASE     a jump table sends a case value to another arm
  ORDER          the same addresses in the same function, in another order (`a = b = 0`, x ^ y: read each one)
  ARRAY-END      the address just past (or before) our object: a loop bound; the game's operand belongs to another name
  UNLISTED       a static the map does not list (it shows as some symbol + offset): its game address belongs to a name
                 that this TU does not contain. `static` whose name the TU does contain is not reported
  SPLIT          one game address, two objects of ours (a static or an undeclared name beside the declared one): what one
                 function writes, the other does not see
  MERGED         one unlisted object of ours stands for two addresses of the game
  NAME           a call to a function without a known address whose name is not the game function's name
  WRONG-STATIC   the game reads a static of this TU that a plain compile of our function does not (and the reverse)
  UNRESOLVED     a call to an undefined symbol where the game's callee has a body in src/ (a declaration under another name)
  SLOT-UNDEF     the same for a vtable slot (the final link needs the name; the PC build fills the table by address)
Exit code 1 if a row remains that the allowlist does not explain.

CONST (a literal for a read-only object, folded by LTCG) and SLOT-UNDEF rows are only counted; --all lists them.

config/addrcheck_ignore.txt: `CLASS place # reason`, rows that were read and are right (place = the game instruction,
`0x<vtable>[slot]`, `game:0x..` or a range of game addresses), and `LIB 0x.. name`, the addresses of library functions.

ltcgfull links with /FORCE:UNRESOLVED: a call to a function without a body points at the image base and is not compared. Link
the directory again with stubs first, `python tools/relink.py NAME --dir DIR --name-undefined --score`, and check
build/relink/NAME (strncmp for _strnicmp in GetVehicleClass 0x157300 showed only there). src/eaonline/ is not in these links.
"""
import argparse
import bisect
import collections
import concurrent.futures
import glob
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone.x86 as x86  # noqa: E402
import callsiteaudit as ca  # noqa: E402
import convprobe as cp  # noqa: E402
import datacheck  # noqa: E402
import dllcmp  # noqa: E402
import fieldcheck as fc  # noqa: E402
import repo_paths  # noqa: E402
import switchcheck  # noqa: E402
import tuscore  # noqa: E402
import xcuvals  # noqa: E402

ROOT = repo_paths.ROOT
IGNORE = os.path.join(ROOT, "config", "addrcheck_ignore.txt")
OUT = os.path.join(ROOT, "build", "reports", "addrcheck.tsv")
GAME = (0x11000, 0x76C000)
CODE_END = 0x36B7C0
DATA = (0x36B7C0, 0x76C000)
NEAR = 0x1000

Op = collections.namedtuple("Op", "va tu place mem game ours size")


def default_dir():
    d = os.environ.get("B3_LTCGFULL_OUT")
    if d:
        return d
    c = [os.path.dirname(p) for p in glob.glob(os.path.join(ROOT, "build", "ltcgfull*", "ltcgfull.json"))]
    c = [p for p in c if os.path.exists(os.path.join(p, "game.map"))]
    if not c:
        raise SystemExit("no finished ltcgfull directory under build/")
    return max(c, key=lambda p: os.path.getmtime(os.path.join(p, "ltcgfull.json")))


class Link:
    """A finished whole-program link beside the game: function pairs, address pairs, names."""

    def __init__(self, d):
        dll, mapf = dllcmp.locate(d)
        self.oimg, self.syms = cp.dll_image(dll, mapf)
        self.img = datacheck.Image(dll, mapf)
        self.at = collections.defaultdict(list)       # address -> every symbol there
        for s, q in self.syms.items():
            self.at[q].append(s)
        self.top = max(s + n for s, n, _ in self.img.secs)
        self.gimg = cp.xbe_image()
        self.gmem = xcuvals.game()[0]
        led = json.load(open(os.path.join(d if os.path.isabs(d) else os.path.join(ROOT, d), "ltcgfull.json")))["files"]
        self.f2g = collections.defaultdict(set)       # our function -> game addresses its annotations give
        self.funcs = {}                               # va -> (tu, name, our address, status)
        self.skipped = []
        for tu, res in sorted(led.items()):
            t = tu.replace("\\", "/")
            t = t[4:] if t.startswith("src/") else t
            st = {int(v, 16): s for v, s in res.items()}
            try:
                ann = ca.annotated(t)
            except OSError:
                continue
            for va, deco, name, _ in ann:
                c = tuscore.candidates(self.syms, deco, name)
                if len(c) > 1:                        # (b4x) overloads, or a static copy beside it: the one with the game's code
                    g = [i.mnemonic for i in self.gimg.func(va) or []]
                    same = [s for s in c if [i.mnemonic for i in self.oimg.func(self.syms[s]) or []] == g]
                    c = same if len({self.syms[s] for s in same}) != 1 else same[:1]
                if len(c) != 1:
                    if st.get(va) == "MATCH":
                        self.skipped.append((va, t, name, "%d map symbols" % len(c)))
                    continue
                self.f2g[self.syms[c[0]]].add(va)
                self.funcs[va] = (t, name, self.syms[c[0]], st.get(va))
        self._ins, self._refs, self._own, self.stab = {}, {}, {}, {}
        self._emu, self.mapf = None, mapf

    def pair(self, va):
        """(game instructions, our instructions) of a function."""
        if va not in self._ins:
            self._ins[va] = (self.gimg.func(va) or [], self.oimg.func(self.funcs[va][2]) or [])
        return self._ins[va]

    def static_refs(self, va, names):
        """({game address}, {identifier without an address}) of the statics the function reads in a plain compile; statics
        of functions LTCG inlined from its own TU count too (the whole TU's addresses, the function's own names)."""
        if va not in self._refs:
            tu, _n, q, _s = self.funcs[va]
            if tu not in self.stab:
                self.stab[tu] = static_table(tu)
            t, (_at, of) = self.stab[tu], names.tu_statics(tu)
            good = {of[n] + k for l in t.values() for n, k in l if n in of}
            l = t.get(self.oimg.names.get(q) or "", ())
            self._refs[va] = good, {n for n, _k in l if n not in of}
            self._own[va] = {of[n] + k: n for n, k in l if n in of}
        return self._refs[va]

    def own_statics(self, va):
        return self._own.get(va, {})

    def ours(self, q):
        s = self.oimg.names.get(q)
        if s:
            return s, 0
        s, off = self.img.resolve(q)
        return s or "?", off

    def is_ours(self, q):
        return self.img.base <= q < self.top + 0x200000

    def value(self, q, n):
        """n bytes of our data as they are after the link's own dynamic initialisers."""
        if self._emu is None:
            e = self._emu = xcuvals.Emu([])
            top = max(s + (size + 0x1FFF & ~0xFFF) for s, size, _ in self.img.secs)
            e.u.mem_map(self.img.base, top - self.img.base)
            for s, _size, data in self.img.secs:
                e.u.mem_write(s, bytes(data))
            for line in open(self.mapf, errors="replace"):
                m = re.match(r"\s*([0-9a-f]{4}):([0-9a-f]{8}) ([0-9a-f]{8})H \.CRT\$XC[A-Z]+\s", line)
                if m:
                    at, size = self.img.secs[int(m.group(1), 16) - 1][0] + int(m.group(2), 16), int(m.group(3), 16)
                    for fn in struct.unpack("<%dI" % (size // 4), e.read(at, size // 4 * 4)):
                        if self.in_text(fn):
                            e.run(fn, 100000)
        try:
            return self._emu.read(q, n)
        except Exception:  # noqa: BLE001  (past the image)
            return b"\0" * n

    def in_text(self, q):
        return self.img.text[0] <= q < self.img.text[1]

    def operands(self, va):
        """[Op] of one matching function; [] with a note in `skipped` if the listings do not pair."""
        tu = self.funcs[va][0]
        a, b = self.pair(va)
        if not a or not b or len(a) != len(b):
            self.skipped.append((va, tu, self.funcs[va][1], "%d / %d instructions" % (len(a), len(b))))
            return []
        out = []
        for i, j in zip(a, b):
            if i.mnemonic != j.mnemonic or len(i.operands) != len(j.operands):
                self.skipped.append((va, tu, self.funcs[va][1], "stops at %#x" % i.address))
                break
            for x, y in zip(i.operands, j.operands):
                if x.type != y.type:
                    continue
                if x.type == x86.X86_OP_MEM:
                    p, q = x.mem.disp & 0xFFFFFFFF, y.mem.disp & 0xFFFFFFFF
                elif x.type == x86.X86_OP_IMM:
                    p, q = x.imm & 0xFFFFFFFF, y.imm & 0xFFFFFFFF
                else:
                    continue
                if not (GAME[0] <= p < GAME[1] and self.is_ours(q)):
                    continue
                if va <= p <= a[-1].address:
                    continue                              # a jump inside the function: the matcher compares those
                if x.type == x86.X86_OP_MEM and x.mem.index and self.in_text(q):
                    continue                              # a jump table: read by tables()
                out.append(Op(va, tu, i.address, x.type == x86.X86_OP_MEM, p, q, x.size))
        return out


def static_table(tu):
    """{decorated function: {(identifier, offset)}}: the statics each function of src/<tu> reads, from a plain compile
    (no /GL: the object file names them, which no LTCG map does). Objects are kept in build/xcuvals/."""
    obj, err = xcuvals.compile_tu("src/" + tu, "O2", True)
    if err or not os.path.exists(obj):
        return {}
    o, out = xcuvals.Obj(obj), collections.defaultdict(set)
    fns = collections.defaultdict(list)
    for s in o.syms.values():
        if s["sec"] > 0 and s["typ"] == 0x20:
            fns[s["sec"]].append((s["val"], s["name"]))
    for k, l in fns.items():
        l.sort()
        sec = o.secs[k - 1]
        for at, si, typ in sec["rels"]:
            s = o.syms.get(si)
            if typ != 6 or s is None or s["cls"] != 3 or s["name"].startswith((".", "$", "__real", "??_C")):
                continue
            i = bisect.bisect_right(l, (at, "\x7f")) - 1
            n = xcuvals.ident_of(s["name"])
            if i >= 0 and n:
                out[l[i][1]].add((n, struct.unpack_from("<i", sec["data"], at)[0]))
    return dict(out)


class Names:
    """What the project knows about the game's addresses."""

    def __init__(self):
        self.exp = datacheck.expected_addresses()
        self.sizes = datacheck.sizes()
        if not self.sizes:                                # a worktree has no size cache of its own
            try:
                for e in json.load(open(repo_paths.build_map("sizeof_cache.json"))).values():
                    for n, z in e.get("sizes", {}).items():
                        self.sizes[n] = max(z, self.sizes.get(n, 0))
            except (OSError, ValueError):
                pass
        self.code = fc.code_names()
        self.by = collections.defaultdict(set)            # address -> identifiers declared there (publics)
        for n, a in self.exp.items():
            self.by[a].add(n)
        self.statics = {}                                 # tu -> {address: identifiers} of its own definitions
        self.addrs = sorted(self.by)
        self._text = {}

    def tu_statics(self, tu):
        """({address: names}, {name: address}) of the data definitions with an address in a TU and in its headers."""
        if tu not in self.statics:
            import datadefs
            at, of = collections.defaultdict(set), {}
            path = os.path.join(ROOT, "src", tu)
            try:
                files = [path] + sorted(datadefs.includes_closure(path))
            except Exception:  # noqa: BLE001
                files = [path]
            for f in files:
                f = f if os.path.isabs(f) else os.path.join(ROOT, f)
                if not os.path.exists(f):
                    continue
                for n, _ln, a in xcuvals.declarations(xcuvals.read_lines(f)):
                    if a:
                        at[a].add(n)
                        of.setdefault(n, a)
            self.statics[tu] = (at, of)
        return self.statics[tu]

    def text(self, tu):
        if tu not in self._text:
            self._text[tu] = open(os.path.join(ROOT, "src", tu), encoding="utf-8", errors="replace").read()
        return self._text[tu]

    def func(self, va):
        return "/".join(sorted({n for _d, n in self.code.get(va, ())})[:3]) or "-"

    def data(self, a, tu=None):
        """`name+off` of a game data address: a name declared there, else the nearest one below."""
        n = set(self.by.get(a, ()))
        if tu:
            n |= self.tu_statics(tu)[0].get(a, set())
        if n:
            return "/".join(sorted(n)[:3])
        i = bisect.bisect_right(self.addrs, a) - 1
        if i >= 0 and a - self.addrs[i] < 0x40000:
            return "%s+%#x" % (sorted(self.by[self.addrs[i]])[0], a - self.addrs[i])
        return "-"


def cstring(img, q, wide):
    s = img.read(q, 4096) or b""
    if wide:
        for k in range(0, len(s) - 1, 2):
            if s[k:k + 2] == b"\0\0":
                return s[:k + 2]
        return s
    z = s.find(b"\0")
    return s[:z + 1]


def same_name(names, va, sym):
    """Does the game function at va go by the name of our symbol?"""
    n = fc.undecorate(sym) or sym
    have = {x for _d, x in names.code.get(va, ())} | {d for d, _x in names.code.get(va, ()) if d}
    if sym in have or n in have:
        return True
    last = n.split("::")[-1].lstrip("_").lower()
    if last in {h.split("::")[-1].lstrip("_").split("@")[0].lower() for h in have}:
        return True
    return ("%x" % va) in n.lower()


def check(ln, names, vas, tables=True, statics=True):
    """Rows [(class, va, tu, place, game text, our text, detail)]."""
    rows = []
    ops = []
    for va in vas:
        ops += ln.operands(va)
    img, gm = ln.img, ln.gmem
    pairs = collections.defaultdict(lambda: collections.defaultdict(list))      # game -> ours -> ops (data only)
    back = collections.defaultdict(lambda: collections.defaultdict(list))
    unresolved = collections.Counter()
    wrong = []                                   # (op, expected address or None, symbol, offset)

    def row(cls, o, g, u, detail):
        rows.append((cls, o.va, o.tu, "%#x" % o.place, g, u, detail))

    lib = library()
    for _sa, sn in img.syms:                     # a name that spells its address: g_vs3E9A50, g_k3A1248, g_k3A1248__opaque
        n = datacheck.ident(sn) or ""
        m = re.search(r"([0-9A-F]{6})(?:__opaque)?$", n)
        if m and n not in names.exp and DATA[0] <= int(m.group(1), 16) < 0x770000:
            names.exp[n] = int(m.group(1), 16)
    shift = collections.defaultdict(list)        # our address - declared address -> the symbols it holds for
    for sa, sn in img.syms:
        d = names.exp.get(datacheck.ident(sn) or "")
        if d:
            shift[sa - d].append((sa, d))
    vt_seen = collections.defaultdict(lambda: collections.defaultdict(list))
    for o in ops:
        p, q = o.game, o.ours
        if q < img.base + 0x1000:                                   # an undefined symbol in this link
            unresolved["code" if p < CODE_END else "data"] += 1
            if p in ln.funcs:
                row("UNRESOLVED", o, "%#x %s" % (p, names.func(p)), "undefined symbol", "src/%s has the body" % ln.funcs[p][0])
            continue
        if ln.in_text(q):
            s = ln.oimg.names.get(q)
            have = ln.f2g.get(q)
            if have:
                if p not in have:
                    row("WRONG-CALLEE", o, "%#x %s" % (p, names.func(p)), "%s = %s" % (
                        fc.undecorate(s or "") or s, "/".join("%#x" % h for h in sorted(have))), "")
            elif s is None:
                if p in names.code:                                 # else: a byte index table behind the function, see jumps()
                    row("NAME", o, "%#x %s" % (p, names.func(p)), "code at %#x" % q, "no symbol there")
            else:
                known = {lib[z] for z in ln.at[q] if z in lib}
                if known:                                           # a library function: the LIB rows say where the game has it
                    if p not in known:
                        row("WRONG-CALLEE", o, "%#x %s" % (p, names.func(p)), "%s = %s" % (
                            s, "/".join("%#x" % k for k in sorted(known))), "library function")
                    continue
                back[q][p].append(o)
                if not any(same_name(names, p, z) for z in ln.at[q]):
                    row("NAME", o, "%#x %s" % (p, names.func(p)), s, "")
            continue
        s, off = ln.ours(q)
        if s.startswith("__real@") and off == 0:
            bits = s[7:]
            n = len(bits) // 2
            if re.fullmatch(r"[0-9a-f]+", bits) and int.from_bytes(gm[p:p + n], "little") != int(bits, 16):
                row("WRONG-VALUE", o, "%#x = %s" % (p, xcuvals.show(bytes(gm[p:p + 4]))), s, "float literal")
            elif not datacheck.FLOAT_POOL[0] <= p < datacheck.FLOAT_POOL[1]:
                row("LITERAL" if p >= 0x3B2360 else "CONST", o, "%#x %s" % (p, names.data(p, o.tu)), "%s (%s)" % (s, xcuvals.show(bytes(gm[p:p + 4]))),
                    "the game reads an object, we a literal of the same start value" + (    # (b4x) all n bytes were compared above
                        "" if p >= 0x3B2360 else "; the TU names it" if any(re.search(r"\b%s\b" % re.escape(n), names.text(o.tu))
                                                                            for n in names.by.get(p, ())) else
                        "; the TU does not name it" if names.by.get(p) else "; the address has no name"))
            continue
        if s.startswith("??_C@") and off < 0x400:
            t = cstring(img, q, s.startswith("??_C@_1"))
            g = bytes(gm[p:p + len(t)])
            if t == g:
                continue
            if off == 0:
                row("WRONG-VALUE", o, "%#x = %r" % (p, g[:40]), repr(t[:40]), "string")
                continue
        if s.startswith("??_7") and off == 0:
            vt_seen[s][p].append(o)
            continue
        pairs[p][q].append(o)
        back[q][p].append(o)
        want = None
        for sa, sn in img.before(q, 8):
            n = datacheck.ident(sn)
            if n in names.exp and names.exp[n] + (q - sa) == p:
                want = p
                break
        k = bisect.bisect_right(img.addrs, q)
        for sa, sn in img.syms[k:k + 4]:                            # `array - k` of the object behind
            n = datacheck.ident(sn)
            if sa - q <= 0x40 and n in names.exp and names.exp[n] - (sa - q) == p:
                want = p
        for sa, d in shift.get(q - p, ()):                          # an object the link declares smaller than the game's
            if -0x40 <= q - sa <= 0x200000:                         # (g_carMgr+0xE9C98 shows as another symbol + offset)
                want = p
        if want is None:
            n = datacheck.ident(s)
            wrong.append((o, names.exp.get(n), s, off))
    # ------------------------------------------------ data rows
    if statics:
        todo = sorted({w[0].tu for w in wrong})
        with concurrent.futures.ThreadPoolExecutor(4) as ex:
            ln.stab.update(zip(todo, ex.map(static_table, todo)))
    seen_ops = collections.defaultdict(set)
    for o in ops:
        seen_ops[o.va].add(o.game)
    per = collections.defaultdict(list)
    for w in wrong:
        per[w[0].va].append(w)
    for va, ws in per.items():
        sure = []
        for o, d, s, off in ws:
            size = names.sizes.get(datacheck.ident(s) or "")
            near = d is not None and abs(o.game - d - off) < NEAR
            # off > 0 and a far game address: a static of ours behind the object, whatever size the cache gives
            inside = d is not None and (off == 0 or near and bool(size) and off < size)
            sure.append((o, d, s, off, size, near, inside))
        want = collections.Counter(d + off for o, d, s, off, size, near, inside in sure if inside)
        got = collections.Counter(o.game for o, d, s, off, size, near, inside in sure if inside)
        for o, d, s, off, size, near, inside in sure:
            g = "%#x %s" % (o.game, names.data(o.game, o.tu))
            u = "%s%s" % (datacheck.ident(s) or s, "+%#x" % off if off else "")
            if d is not None:
                u += " = %#x" % (d + off)
            if inside:
                if want == got:
                    row("ORDER", o, g, u, "same addresses in this function")
                    continue
                delta = o.game - d - off
                row("WRONG-MEMBER" if abs(delta) < NEAR else "WRONG-OBJECT", o, g, u, "%+d bytes" % delta)
                continue
            if near and size and off == size:
                row("ARRAY-END", o, g, u, "size %#x" % size)
                continue
            # an object the map does not list: a static, or a public without an address (off == 0)
            tu = o.tu
            if o.game < CODE_END and off == 0 and len(back[o.ours]) == 1 and len(pairs[o.game]) == 1:
                continue                                             # a library object or function, always the same pair
            ro = img.readonly(o.ours) and DATA[0] <= o.game < 0x3B2360
            if ro and img.read(o.ours, 4) == bytes(gm[o.game:o.game + 4]):
                continue                                             # a const with the game's value
            refs, noaddr = ln.static_refs(va, names) if statics else (set(), set())
            if o.game in refs:                                       # a plain compile reads a static declared at that address
                mine = ln.own_statics(va)
                lost = {a: n for a, n in mine.items() if a not in seen_ops[va]}
                if lost and o.game not in mine:
                    row("WRONG-STATIC", o, g, u, "our function reads %s, which the game's does not" % ", ".join(
                        "%s %#x" % (n, a) for a, n in sorted(lost.items())[:6]))
                continue
            if statics is False and any(re.search(r"\b%s\b" % re.escape(n), names.text(tu)) for n in
                                        names.tu_statics(tu)[0].get(o.game, set()) | names.by.get(o.game, set())):
                continue
            z = max(4, o.size if o.mem else 4)
            differ = ln.value(o.ours, z) != bytes(gm[o.game:o.game + z])
            if near and not size and (not noaddr or differ and off):     # 0x80297: +0x844 for +0x43C of g_screenMgr
                row("WRONG-MEMBER", o, g, u, "%+d bytes (size unknown)" % (o.game - d - off))
                continue
            tail = "%03x" % (o.game & 0xFFF)
            if any(n.lower().endswith(tail) for n in noaddr):
                continue                                             # the static's name spells the address (kBar_bb8)
            z = max(4, o.size if o.mem else 4)
            mine, theirs = ln.value(o.ours, z), bytes(gm[o.game:o.game + z])
            if mine == theirs and any(mine):
                continue                                             # a static with the game's start value
            row("UNLISTED", o, g, u if off else u + " (no address)", "%s%d site(s)%s" % (
                "" if mine == theirs else "start value %s, ours %s; " % (xcuvals.show(theirs[:4]), xcuvals.show(mine[:4])),
                len(back[o.ours][o.game]),
                "; statics without an address: " + " ".join(sorted(noaddr)[:8]) if noaddr else ""))
    # ------------------------------------------------ one address <-> two objects
    for q, m in back.items():
        if len(m) < 2:
            continue
        known = [p for p in m if ln.in_text(q)]
        s, off = ln.ours(q)
        if datacheck.ident(s) in names.exp and off == 0 and not known:
            continue                                                 # reported above, site by site
        if not known and img.readonly(q) and len({bytes(gm[p:p + 4]) for p in m}) == 1:
            continue
        if not known:                                                # a loop end of one object beside the next object's own name
            fine = {p for p in m if any(names.exp.get(datacheck.ident(sn) or "") == p - (q - sa) for sa, sn in img.before(q, 8))
                    or any(-0x40 <= q - sa <= 0x200000 for sa, _d in shift.get(q - p, ()))}
            if len(set(m) - fine) < 2:
                continue
        first = min((o for l in m.values() for o in l), key=lambda o: o.place)
        row("WRONG-CALLEE" if known else "MERGED", first, " | ".join("%#x %s x%d @%#x" % (
            p, names.func(p) if known else names.data(p, l[0].tu), len(l), l[0].place) for p, l in sorted(m.items())),
            "%s%s" % (s, "+%#x" % off if off else ""), "one object of ours")
    for p, m in pairs.items():
        if len(m) < 2 or (img.readonly(min(m)) and p < 0x3B2360):
            continue
        objs = collections.defaultdict(list)
        for q, l in m.items():
            objs[ln.ours(q)].append(l[0])
        # the same declared address through two containers (a member and a name for it) is an alias, not a second object
        good = [q for q in m if any(names.exp.get(datacheck.ident(sn)) is not None and names.exp[datacheck.ident(sn)] + q - sa == p
                                    for sa, sn in img.before(q, 8)) or any(-0x40 <= q - sa <= 0x200000 for sa, _d in shift.get(q - p, ()))]
        rest = [q for q in m if q not in good]
        # (b4x) `cmp reg, imm32` is the loop end of the object in front, which happens to be the address of this one
        ends = [q for q in m if all(gm[o.place] == 0x3D or gm[o.place] == 0x81 and gm[o.place + 1] >= 0xF8 for o in m[q])]
        if ends and len(m) - len(ends) == 1:
            continue
        first = min((o for l in m.values() for o in l), key=lambda o: o.place)
        if not rest:
            continue                                                 # tools/aliasscan.py lists these
        row("SPLIT", first, "%#x %s" % (p, names.data(p, first.tu)), " | ".join("%s%s x%d %s @%#x" % (
            ln.ours(q)[0], "+%#x" % ln.ours(q)[1] if ln.ours(q)[1] else "", len(l), l[0].tu, l[0].place)
            for q, l in sorted(m.items())), "")
    if tables:
        rows += vtables(ln, names, vt_seen)
        rows += jumps(ln, names, vas)
    return rows, unresolved


def vtable_slots():
    out = collections.defaultdict(dict)
    import csv
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "vtable_slots.csv"), encoding="utf-8")):
        out[int(r["vtable_va"], 16)][int(r["slot"])] = int(r["func_va"], 16)
    return out


def vtables(ln, names, seen):
    """Every vtable of ours: which game table(s) the matching code stores for it, or the address its class name spells."""
    rows, slots = [], vtable_slots()
    for s, q in sorted(ln.syms.items()):
        if not s.startswith("??_7"):
            continue
        cls = re.sub(r"^\?\?_7([^@]+)@.*", r"\1", s)
        g = {p: l[0] for p, l in seen.get(s, {}).items()}
        m = re.search(r"([0-9A-Fa-f]{6})$", cls)
        named = int(m.group(1), 16) if m and int(m.group(1), 16) in slots else None
        if named and g and named not in g:
            o = next(iter(g.values()))
            rows.append(("WRONG-VTABLE", o.va, o.tu, "%#x" % o.place, "/".join("%#x" % p for p in g), cls, "stores another table"))
        if len(g) > 1:
            o = next(iter(g.values()))
            rows.append(("WRONG-VTABLE", o.va, o.tu, "%#x" % o.place, " | ".join("%#x @%#x" % (p, x.place) for p, x in g.items()),
                         cls, "one class of ours for %d tables" % len(g)))
        nx = ln.img.next_symbol(q)
        end = min(nx[0] if nx else q + 0x400, q + 0x400)
        for p in sorted(set(g) | ({named} if named else set())):
            for k in range((end - q) // 4):
                a = struct.unpack("<I", bytes(ln.gmem[p + 4 * k:p + 4 * k + 4]))[0]
                b = struct.unpack("<I", ln.img.read(q + 4 * k, 4))[0]
                n = slots.get(p, {})
                if k >= max(n, default=0) + 1 and n or not (0x11000 <= a < CODE_END and ln.is_ours(b)):
                    break
                place = "%#x[%d]" % (p, k)
                va, tu = (g[p].va, g[p].tu) if p in g else (0, "-")
                if b < ln.img.base + 0x1000:
                    if a in ln.funcs:
                        rows.append(("SLOT-UNDEF", va, tu, place, "%#x %s" % (a, names.func(a)), "%s slot %d undefined" % (cls, k),
                                     "src/%s has the body" % ln.funcs[a][0]))
                    continue
                have, sy = ln.f2g.get(b), ln.oimg.names.get(b) or "%#x" % b
                if have and a not in have:
                    rows.append(("WRONG-SLOT", va, tu, place, "%#x %s" % (a, names.func(a)), "%s = %s" % (
                        fc.undecorate(sy) or sy, "/".join("%#x" % h for h in sorted(have))), ""))
                elif not have and not same_name(names, a, sy):
                    rows.append(("NAME", va, tu, place, "%#x %s" % (a, names.func(a)), sy, "vtable slot"))
    return rows


def jumps(ln, names, vas):
    rows, gread = [], switchcheck.game_reader()

    def oread(a, n):
        r = ln.img.read(a, n)
        if r is None:
            raise ValueError("va %#x outside the image" % a)
        return r

    namers = (switchcheck.game_names, lambda a: switchcheck.our_name(ln.oimg.names.get(a), a))
    for va in vas:
        a, b = ln.pair(va)
        if not a or len(a) != len(b) or not switchcheck.game_has_table(a):
            continue
        tu = ln.funcs[va][0]
        for n, kind, gs, os_, detail in switchcheck.check_function(va, a, gread, b, oread, True, namers):
            if kind and kind not in ("SAME", "OK"):
                rows.append(("WRONG-CASE", va, tu, "%#x#%d" % (va, n), gs, os_, "%s %s" % (kind, detail)))
    return rows


def allowlist():
    """[(words, reason)] of config/addrcheck_ignore.txt."""
    if not os.path.exists(IGNORE):
        return []
    rows = [(" " + line).partition(" #") for line in open(IGNORE, encoding="utf-8")]      # not the # of `0x1bde00#0`
    return [(t.split(), why.strip()) for t, _, why in rows if len(t.split()) >= 2]


def library():
    """{decorated name of a library function: its game address}, from the LIB rows."""
    return {t[2]: int(t[1], 16) for t, _why in allowlist() if t[0] == "LIB"}


def ignored():
    """explained(row): does a row of the allowlist name this place, or the game address, alone or as a range?"""
    exact, ranges = {}, collections.defaultdict(list)
    for t, why in allowlist():
        for p in t[1:]:
            m = re.fullmatch(r"(0x[0-9a-fA-F]+)-(0x[0-9a-fA-F]+)", p)
            if m:
                ranges[t[0]].append((int(m.group(1), 16), int(m.group(2), 16), why))
            else:
                exact[t[0], p.lower()] = why

    def explained(r):
        m = re.match(r"0x[0-9a-f]+", r[4])
        g = m.group(0) if m else ""
        return exact.get((r[0], r[3].lower())) or exact.get((r[0], "game:" + g)) or next(
            (w for a, b, w in ranges[r[0]] if g and a <= int(g, 16) < b), None)
    return explained


def show(ln, args):
    vas = sorted(ln.funcs)

    def sym(m):
        q = int(m.group(0), 16)
        if not ln.is_ours(q):
            return m.group(0)
        s, off = ln.ours(q)
        return s[:60] + ("+%#x" % off if off else "")

    for arg in args:
        a, _, n = arg.partition(",")
        a, n = int(a, 16), int(n or 4)
        va = vas[bisect.bisect_right(vas, a) - 1]
        g, o = ln.pair(va)
        k = next((i for i, x in enumerate(g) if x.address == a), None)
        print("== %#x in %#x %s  %s" % (a, va, ln.funcs[va][1], ln.funcs[va][0]))
        if k is None:
            print("  no instruction there")
            continue
        for i in range(max(0, k - n), min(len(g), k + n + 1)):
            u = o[i].mnemonic + " " + re.sub(r"0x[0-9a-f]{8}\b", sym, o[i].op_str) if i < len(o) else ""
            print("  %s %06x %-46s | %s" % (">" if i == k else " ", g[i].address, g[i].mnemonic + " " + g[i].op_str, u))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("dir", nargs="?")
    ap.add_argument("--va", action="append", type=lambda s: int(s, 16), default=[])
    ap.add_argument("--tu", action="append", default=[])
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--no-tables", action="store_true")
    ap.add_argument("--no-statics", action="store_true", help="no plain compiles: more UNLISTED rows")
    ap.add_argument("--at", nargs="+")
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args(argv)
    ln = Link(a.dir or default_dir())
    if a.at:
        show(ln, a.at)
        return 0
    names = Names()
    vas = [va for va, (tu, _n, _q, st) in sorted(ln.funcs.items()) if st == "MATCH"
           and (not a.va or va in a.va) and (not a.tu or any(t in tu for t in a.tu))]
    rows, unres = check(ln, names, vas, not a.no_tables, not a.no_statics)
    explained = ignored()
    kept = [r for r in rows if r[0] not in ("CONST", "SLOT-UNDEF") and not explained(r)]
    n_all, n_kept = collections.Counter(r[0] for r in rows), collections.Counter(r[0] for r in kept)
    rows = rows if a.all else kept
    rows.sort(key=lambda r: (r[0], r[2], r[1], r[3]))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("class\tfunction\ttu\tplace\tgame\tours\tdetail\n")
        for r in rows:
            f.write("%s\t%#x\t%s\t%s\t%s\t%s\t%s\n" % r)
    print("%d matching functions, %d not compared; undefined symbols at %d sites (not comparable here)" % (
        len(vas), len(ln.skipped), sum(unres.values())))
    for s in ln.skipped[:20]:
        print("  not compared: %#x %s %s (%s)" % s)
    for c in sorted(n_all):
        print("  %-13s %4d rows, %4d %s" % (c, n_kept[c], n_all[c] - n_kept[c], "left to --all" if c in (
            "CONST", "SLOT-UNDEF") else "explained in " + os.path.basename(IGNORE)))
    print("-> %s" % os.path.relpath(a.out, ROOT))
    return 1 if kept else 0


if __name__ == "__main__":
    sys.exit(main())
