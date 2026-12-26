"""Start values of every data definition in src/ against the game's (batch g2; the first version was build/agent_g1's).

The harness masks addresses, so a wrong number in a definition never shows in a MATCH. This tool compiles each TU alone
(no /GL, once at /O2 and once at /Od, which also keeps the consts /O2 folds away), runs the object's own .CRT$XCU
initialisers in an emulator, and compares every data object whose game address is known with the game's bytes: the image
after ALL of the game's 14,000 dynamic initialisers ran in the same emulator. So plain floats, ints, CVec2 / CVec4 /
colours, structs, arrays and const tables are all covered, with or without a constructor call.

usage: python tools/xcuvals.py [tu-substr ..] [--jobs 8] [--od | --o2] [--keep] [--out F]
       python tools/xcuvals.py --check [tu-substr ..]      (q3x) exit 1 on a wrong start value (DIFF TAIL ZERO ULP PTR STR NOTFOUND
                                                           UNDEF) that config/xcuvals_ignore.txt does not explain; whole tree ~3 min
       python tools/xcuvals.py --game 0x570D04 [count]     the game's start value(s) and the initialiser that writes them
       python tools/xcuvals.py --operands [tu-substr ..]   the other way round, no compile: the 4 bytes at every data operand of
                                                           every function of the last harness builds, game against ours

--operands needs no names or addresses, so it also covers statics without an address comment: build/reports/xcuvals_ops.tsv,
OPVAL = two different values (real, or a harness stand-in that is not a map symbol), OPULP, OPZERO = ours is zero after the
DLL's own initialisers ran too. Pointers and the driver's own symbols are skipped. `case.obj` is the TU, `case1.obj`.. the driver
files; a static is not in the map, so it shows as some symbol + offset. Rebuild first (progress.py): old builds give old rows.

  --od / --o2  compile only that way (default: both, a row from /Od only where /O2 has no such object)
  --keep       reuse / keep the objects in build/xcuvals/ (default: always compiled again)

An object's address: a comment on its definition line (or on the comment line directly above) in the TU itself, else (not
for a static) symbols.csv, else a comment on another declaration, else a hex suffix of the name (g_fe_56FB90).

Output build/reports/xcuvals.tsv: class, address, name, tu, storage (const / data / bss), static or global, offset, ours, game,
initialiser (address, `image` when no code writes it), address source, definition line. One row per differing dword (8 rows
per object at most, then a count). Classes:
  DIFF      ours has a value, the game another one         ULP   the same float up to 4 units in the last place
  ZERO      our definition is bare / zero, the game's is not (fine in the harness; the PC port reads the original's value)
  CTOR      (b4x) the right value, but made by our start-up code where the game has bytes in the file (include/core/vec4init.h)
  INFILE    the reverse: a constant initialiser of ours where the game computes the value at start-up (another section in the image)
  PTR / STR a pointer to another known object / another string            TAIL  only trailing dwords we leave zero (size?)
  FOUND / NOTFOUND   an object of 8 bytes or more WITHOUT a known address: its bytes are / are not somewhere in the game's
            data (address = the first place). NOTFOUND = a wrong value, or the compiler folded the object away in the game.
  NOADDR    smaller, or with pointers in it, and no known address: nothing to compare with
  UNDEF / UNDEF0   (q3x, whole tree only) data the source uses that no src file defines with that type: the link makes it a zero
            stand-in. UNDEF = the game has a value there; UNDEF0 = zero in the game too (state; still no definition of ours)
  PAD       the zeros behind a shorter object, up to the next 16-byte boundary: not part of it     (these three are not errors)
  PTR?      a pointer whose target has no known address on our side        ZERO?  a zero object without a known address
  NOOBJ     a definition with an address and a value that neither object file has (folded, or inside an #if): read it
Run-time state that the game's image holds as non-zero does not exist here: .data values are start values.
Needs the `unicorn` package. ~10 s for the game, then ~0.5 s per TU and compile. Exit code 1 if there is a DIFF row.
"""
import argparse
import bisect
import collections
import concurrent.futures
import csv
import glob
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import xdk  # noqa: E402

ROOT = repo_paths.ROOT
SCRATCH = os.path.join(ROOT, "build", "xcuvals")
FLAGS = ["/nologo", "/c", "/Ob1", "/G6", "/arch:SSE", "/D_XBOX", "/DNDEBUG"]
TABLE = (0x3B2390, 0x3BFDB0)
LO, HI = 0x2CC000, 0x76C000                 # game data addresses
IGNORE = os.path.join(ROOT, "config", "xcuvals_ignore.txt")
WRONG = ("DIFF", "TAIL", "ZERO", "ULP", "PTR", "STR", "NOTFOUND", "UNDEF")          # what --check lets nobody add
IMG_END = 0x800000
OBJ_BASE = 0x10000000
STUB = 0x0F000000                           # `xor eax, eax; ret`: every unknown function
SINK = 0x0E000000                           # 1 MB of zeros: every unknown data object
STACK = 0x0D000000
STOP = 0x0F000100
ATEXIT = 0x24334D
HEXA = re.compile(r"\b0x0*([0-9A-Fa-f]{6})\b")


# ------------------------------------------------------------------ emulator

class Emu:
    """A flat x86 machine: the XBE image, a stack, stubs. `log` collects (address, size) of the writes of a run."""

    def __init__(self, image):
        import unicorn as U
        from unicorn import x86_const as X
        self.U, self.X = U, X
        u = self.u = U.Uc(U.UC_ARCH_X86, U.UC_MODE_32)
        u.mem_map(0, IMG_END)
        for va, data in image:
            u.mem_write(va, data)
        u.mem_map(STUB, 0x1000)
        u.mem_write(STUB, b"\x31\xC0\xC3")
        u.mem_map(SINK, 0x100000)
        u.mem_map(STACK, 0x100000)
        cr4 = u.reg_read(X.UC_X86_REG_CR4)
        u.reg_write(X.UC_X86_REG_CR4, cr4 | 0x600)          # SSE on
        self.log = []
        u.hook_add(U.UC_HOOK_MEM_WRITE, self._write)

    def _write(self, _u, _t, addr, size, _v, _d):
        if not STACK <= addr < STACK + 0x100000:
            self.log.append((addr, size))

    def run(self, fn, limit=2000000):
        """None, or the error text."""
        X, u = self.X, self.u
        self.log = []
        sp = STACK + 0xF0000
        u.mem_write(sp, struct.pack("<I", STOP))
        u.reg_write(X.UC_X86_REG_ESP, sp)
        u.reg_write(X.UC_X86_REG_FPCW, 0x27F)
        u.reg_write(X.UC_X86_REG_FPTAG, 0xFFFF)
        u.reg_write(X.UC_X86_REG_MXCSR, 0x1F80)
        try:
            u.emu_start(fn, STOP, count=limit)
        except self.U.UcError as e:
            return "%s at %#x" % (e, u.reg_read(X.UC_X86_REG_EIP))
        if u.reg_read(X.UC_X86_REG_EIP) != STOP:
            return "did not return"
        return None

    def read(self, va, n):
        return bytes(self.u.mem_read(va, n))


def xbe_image():
    from xbe import Xbe
    x = Xbe(repo_paths.orig("default.xbe"))
    return [(s["va"], x.d[s["raw"]:s["raw"] + min(s["rsize"], s["vsize"])]) for s in x.sections
            if s["va"] < IMG_END]


_GAME = {}


def game():
    """(image after the dynamic initialisers [0x0 .. IMG_END), {address: initialiser}, [(initialiser, error)])."""
    if not _GAME:
        e = Emu([(va, d[:IMG_END - va]) for va, d in xbe_image()])
        e.u.mem_write(ATEXIT, b"\x31\xC0\xC3")
        by, bad = {}, []
        tab = struct.unpack("<%dI" % ((TABLE[1] - TABLE[0]) // 4), e.read(TABLE[0], TABLE[1] - TABLE[0]))
        for fn in tab:
            if not fn:
                continue
            err = e.run(fn)
            if err:
                bad.append((fn, err))
            for a, n in e.log:
                for k in range(a, a + max(n, 1)):
                    by[k] = fn
        _GAME["v"] = (e.read(0, IMG_END), by, bad)
    return _GAME["v"]


# ------------------------------------------------------------------ COFF object

class Obj:
    def __init__(self, path):
        d = open(path, "rb").read()
        nsec, symptr, nsym, opt = struct.unpack_from("<2xH4xIIH", d, 0)
        strs = symptr + 18 * nsym

        def name(b):
            if b[:4] == b"\0\0\0\0":
                o = strs + struct.unpack_from("<I", b, 4)[0]
                return d[o:d.index(b"\0", o)].decode("latin1")
            return b.rstrip(b"\0").decode("latin1")
        self.secs = []
        for i in range(nsec):
            o = 20 + opt + 40 * i
            nm = d[o:o + 8].rstrip(b"\0").decode("latin1")
            rsz, raw, rel = struct.unpack_from("<III", d, o + 16)
            nrel = struct.unpack_from("<H", d, o + 32)[0]
            ch = struct.unpack_from("<I", d, o + 36)[0]
            body = b"\0" * rsz if ch & 0x80 or not raw else d[raw:raw + rsz]
            rels = [struct.unpack_from("<IIH", d, rel + 10 * k) for k in range(nrel)]
            self.secs.append(dict(name=nm, size=rsz, data=body, rels=rels, ch=ch, base=0))
        self.syms, i = {}, 0
        while i < nsym:
            o = symptr + 18 * i
            val, sec, typ, cls, aux = struct.unpack_from("<IhHBB", d, o + 8)
            self.syms[i] = dict(name=name(d[o:o + 8]), val=val, sec=sec, typ=typ, cls=cls, aux=aux)
            i += 1 + aux
        # sections and COMMON objects (an external symbol without a section but with a size) get their place
        at = OBJ_BASE
        for s in self.secs:
            s["base"] = at
            at = (at + s["size"] + 0x1F) & ~0xF
        for s in self.syms.values():
            if s["cls"] == 2 and s["sec"] == 0 and s["val"]:
                s["common"], at = at, (at + s["val"] + 0x1F) & ~0xF
        self.end = at

    def addr(self, s):
        if "common" in s:
            return s["common"]
        if s["sec"] > 0:
            return self.secs[s["sec"] - 1]["base"] + s["val"]
        return None

    def data_objects(self):
        """[(symbol, our address, size, storage)] of every defined data object; size = up to the next one."""
        by = collections.defaultdict(list)
        out = []
        for s in self.syms.values():
            if "common" in s:
                out.append((s, s["common"], s["val"], "bss"))
            elif s["sec"] > 0 and s["cls"] in (2, 3) and not s["name"].startswith("."):
                sec = self.secs[s["sec"] - 1]
                if sec["ch"] & 0x20 or sec["name"].startswith((".CRT", ".debug", ".drectve", ".xdata")):
                    continue
                by[s["sec"]].append(s)
        for k, ss in by.items():
            sec = self.secs[k - 1]
            vals = sorted({s["val"] for s in ss}) + [sec["size"]]
            kind = "bss" if sec["ch"] & 0x80 else "data" if sec["ch"] & 0x80000000 else "const"
            for s in ss:
                nxt = vals[bisect.bisect_right(vals, s["val"])] if s["val"] < sec["size"] else s["val"]
                out.append((s, sec["base"] + s["val"], nxt - s["val"], kind))
        return out


def ident_of(sym):
    """The source identifier of a decorated data symbol, or None (strings, float pool, vtables, guards)."""
    if sym.startswith(("??", "__real@", "$S", "__xmm@", "___", "$T", "$L")):
        return None
    m = re.match(r"\?([A-Za-z_]\w*)@", sym)
    if m:
        return m.group(1)
    m = re.match(r"_?([A-Za-z]\w*|_\w+)(?:\$S?\d+)?$", sym)
    return m.group(1) if m else None


# ------------------------------------------------------------------ addresses

def symbols_csv(kind="data"):
    out = {}
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8")):
        if r["kind"] == kind:
            try:
                out.setdefault(r["name"], int(r["address"], 16))
            except ValueError:
                pass
    return out


TOK = re.compile(r"[A-Za-z_]\w*")
DECL = re.compile(r"^\s*(?:(?:extern|static|const|volatile|\"C\"|__declspec\([^()]*\)|MATCH_VOLATILE)\s+)*"
                  r"(?!return\b|case\b|goto\b|delete\b|else\b|typedef\b|using\b|new\b|(?:struct|class)\s+\w+\s*(?:[:{].*)?$|enum\b|union\b)"
                  r"[A-Za-z_][\w:<>]*(?:\s+(?:const|volatile|int|char|short|long))*[\s\*&]+(?:const\s+)?"
                  r"([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*(?:=|;|\{|\((?!\s*(?:void|int|float|const|\)))|$)")


def declarations(lines):
    """[(identifier, line number, address or None)]: one-declarator lines, with the address of the comment on the
    line or of the comment line directly above."""
    out, listed = [], {}
    for i, line in enumerate(lines):
        code, _, comment = line.partition("//")
        m = DECL.match(code)
        if not m:
            continue
        a = [int(x, 16) for x in HEXA.findall(comment)]
        a = [x for x in a if LO <= x < HI][:1]
        if not a and i and lines[i - 1].lstrip().startswith("//"):
            up = [int(x, 16) for x in HEXA.findall(lines[i - 1])]
            up = [x for x in up if LO <= x < HI]
            a = up if len(set(up)) == 1 else []
            if len(up) > 1:
                # `// 0xA / 0xB / 0xC` above a run of exactly that many definitions: in order
                run = 0
                while i + run < len(lines) and DECL.match(lines[i + run].partition("//")[0]):
                    run += 1
                if run == len(up):
                    for k in range(run):
                        listed[i + 1 + k] = up[k]
        out.append((m.group(1), i + 1, a[0] if a else listed.get(i + 1)))
    return out


SIZES = {"float": 4, "int": 4, "unsigned": 4, "unsigned int": 4, "long": 4, "unsigned long": 4, "short": 2, "unsigned short": 2,
         "char": 1, "unsigned char": 1, "signed char": 1, "bool": 1, "CVec2": 8, "CVec3": 12, "CVec4": 16, "double": 8,
         "__int64": 8, "DWORD": 4, "wchar_t": 2, "CgsID": 8, "CVec2f": 8, "SVec2Init": 8, "SVec4Init": 16, "CVec4F": 16,
         "CMatrix": 64}


def declared_size(line):
    """Bytes of a definition of a plain type (literal array bounds only), or None."""
    line = re.sub(r"\b(SVec[24]Init|CVec4F)\s+(\w+)\s*\{", r"\1 \2 = {", line)
    code = re.sub(r"\b(?:extern|static|const|volatile|MATCH_VOLATILE|\"C\")\b|__declspec\([^()]*\)", " ",
                  line.partition("//")[0]).replace('"C"', " ")
    m = re.match(r"\s*([A-Za-z_][\w ]*?)\s*(\*?)\s*\b[A-Za-z_]\w*\s*((?:\[[^\]]*\]\s*)*)(?:=|;|\(|$)", code)
    if not m:
        return None
    n = 4 if m.group(2) else SIZES.get(" ".join(m.group(1).split()))
    for d in re.findall(r"\[([^\]]*)\]", m.group(3)):
        if not n or not re.match(r"\s*(?:0x[0-9A-Fa-f]+|\d+)\s*$", d):
            return None
        n *= int(d, 0)
    return n


def read_lines(path):
    return open(path, encoding="utf-8", errors="replace").read().splitlines()


def port_statics():
    """{(tu, identifier): address} of the `// PORT-STATIC <tu> <identifier> 0x<addr>` lines under port/."""
    out = {}
    for f in glob.glob(os.path.join(ROOT, "port", "**", "*.*"), recursive=True):
        if f.endswith((".h", ".cpp")):
            for m in re.finditer(r"//\s*PORT-STATIC\s+(?:src/)?(\S+)\s+(\w+)\s+0x0*([0-9A-Fa-f]{6})\b",
                                 open(f, encoding="utf-8", errors="replace").read()):
                out["src/" + m.group(1), m.group(2)] = int(m.group(3), 16)
    return out


def shared_addresses():
    """{identifier: (address, file:line)} from declarations in include/ and src/ (first one with an address)."""
    out = {}
    for f in sorted(glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True)
                    + glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)):
        for n, ln, a in declarations(read_lines(f)):
            if a:
                out.setdefault(n, (a, "%s:%d" % (os.path.relpath(f, ROOT).replace(os.sep, "/"), ln)))
    return out


_LINES = {}


def shared_line(how):
    """The source line of an address source `include/x.h:12`, or ''."""
    f, _, ln = how.rpartition(":")
    if not f.endswith((".h", ".cpp")) or not ln.isdigit():
        return ""
    if f not in _LINES:
        _LINES[f] = read_lines(os.path.join(ROOT, f))
    return _LINES[f][int(ln) - 1] if int(ln) <= len(_LINES[f]) else ""


def name_address(n):
    m = re.search(r"(?:_|(?<=[a-zA-Z]))0*([2-7][0-9A-Fa-f]{5})$", n)
    a = int(m.group(1), 16) if m else 0
    return a if LO <= a < HI else None


# ------------------------------------------------------------------ compare

def f32(b):
    return struct.unpack("<f", b)[0]


def show(b):
    if len(b) < 4:
        return "0x" + b[::-1].hex()
    u, f = struct.unpack("<I", b)[0], f32(b)
    if u == 0:
        return "0"
    if 1e-6 < abs(f) < 1e9:
        return "%.9g" % f
    i = struct.unpack("<i", b)[0]
    return str(i) if abs(i) < 1 << 20 else "%#x" % u


def ulps(a, b):
    x, y = struct.unpack("<ii", a + b)
    return abs(x - y) if (x ^ y) >= 0 and 1e-6 < abs(f32(a)) < 1e9 else 1 << 30


def cstr(mem, a):
    e = mem.find(b"\0", a, a + 200)
    return mem[a:e] if e >= 0 else None


def compare(ours, theirs, ptrs, end, by, va, gmem, strs):
    """[(class, offset, ours, game, initialiser)] of one object. ptrs: {offset: (our target text, its game address or None,
    its bytes or None)}; ours is cut at `end`."""
    rows = []
    for o in range(0, end, 4):
        a, b = ours[o:min(o + 4, end)], theirs[o:min(o + 4, end)]       # (q3x) the object can end inside the dword
        init = next((by[va + o + k] for k in range(len(a)) if va + o + k in by), 0)
        if o in ptrs:
            nm, ga, s = ptrs[o]
            g = struct.unpack("<I", b)[0] if len(b) == 4 else 0
            if s is not None:
                t = cstr(gmem, g) if 0x10000 <= g < IMG_END else None
                if t != s:
                    rows.append(("STR", o, repr(s)[1:60], repr(t)[1:60], init))
            elif ga and ga != g:
                rows.append(("PTR", o, "%s %#x" % (nm, ga), "%#x" % g, init))
            continue
        if a == b:
            continue
        cls = "ZERO" if not any(ours[:end]) else "ULP" if len(a) == 4 and ulps(a, b) <= 4 else "DIFF"
        rows.append((cls, o, show(a), show(b), init))
    last = max((i for i in range(end) if ours[i]), default=-1)
    if rows and last >= 0 and all(r[0] == "DIFF" and r[1] > last for r in rows):
        rows = [("TAIL",) + r[1:] for r in rows]
    return rows


_CTX = {}


def ctx():
    if not _CTX:
        g, by, bad = game()
        _CTX.update(g=g, by=by, sym=symbols_csv(), func=symbols_csv("func"), shared=shared_addresses(), port=port_statics())
    return _CTX


def compile_tu(rel, opt, keep):
    obj = os.path.join(SCRATCH, re.sub(r"[/\\.]", "_", rel) + "." + opt + ".obj")
    if keep and os.path.exists(obj) and os.path.getmtime(obj) > os.path.getmtime(os.path.join(ROOT, rel)):
        return obj, ""
    if os.path.exists(obj):
        os.remove(obj)
    r = xdk.run("cl", ["/" + opt] + FLAGS + ["/I" + os.path.join(ROOT, "include"), "/I" + os.path.join(ROOT, "harness"),
                                             os.path.join(ROOT, rel), "/Fo" + obj], capture_output=True, text=True)
    return obj, "" if os.path.exists(obj) else (r.stdout + r.stderr)[-400:]


def scan_object(path, rel, lines=None):
    """(rows, {identifiers seen}, [notes]) of one object file."""
    c = ctx()
    g, by = c["g"], c["by"]
    lines = lines if lines is not None else read_lines(os.path.join(ROOT, rel))
    own, defline = {}, {}
    for n, ln, a in declarations(lines):
        if a:
            own.setdefault(n, a)
        defline.setdefault(n, ln)
        if re.search(r"=|\(|\{", lines[ln - 1].split("//")[0]):
            defline[n] = ln
            if a:
                own[n] = a
    o = Obj(path)

    def where(s):
        n = ident_of(s["name"])
        if not n:
            return None, ""
        if n in own:
            return own[n], "own"
        if (rel, n) in c["port"]:
            return c["port"][rel, n], "port"
        static = s["cls"] == 3 or "@?" in s["name"]
        if static and n not in defline and n in c["shared"] and c["shared"][n][1].startswith("include/"):
            return c["shared"][n][0], c["shared"][n][1]         # a header's static: one copy per TU, one value
        if not static:
            if n in c["sym"]:
                return c["sym"][n], "symbols.csv"
            if n in c["shared"]:
                return c["shared"][n][0], c["shared"][n][1]
        a = name_address(n)
        return (a, "name") if a else (None, "")

    e = Emu([(0, g)])
    e.u.mem_map(OBJ_BASE, ((o.end - OBJ_BASE) + 0x1FFF) & ~0xFFF)
    ptrs = {}
    for s in o.secs:
        body = bytearray(s["data"])
        for off, si, ty in s["rels"]:
            t = o.syms[si]
            a = o.addr(t)
            ga = None
            if a is None:
                if t["typ"] & 0x20 or re.search(r"@@[A-Z]*[QYAI][A-Z]*[A-Z@]*.*Z$", t["name"]):
                    a = STUB
                else:
                    ga = where(t)[0]
                    a = ga or SINK
            add = struct.unpack_from("<I", body, off)[0]
            if ty == 6:
                struct.pack_into("<I", body, off, (a + add) & 0xFFFFFFFF)
                if not s["ch"] & 0x20:
                    ptrs[s["base"] + off] = (t, add, ga)
            elif ty == 0x14:
                struct.pack_into("<I", body, off, (a + add - (s["base"] + off + 4)) & 0xFFFFFFFF)
        e.u.mem_write(s["base"], bytes(body))
    notes = []
    for s in o.secs:
        if s["name"] == ".CRT$XCU":
            for fn in struct.unpack("<%dI" % (s["size"] // 4), e.read(s["base"], s["size"])):
                err = e.run(fn) if fn else None
                if err:
                    notes.append("%s: an initialiser failed: %s" % (rel, err))
    rows, seen = [], set()
    for s, a, size, kind in o.data_objects():
        n = ident_of(s["name"])
        if not n or not size:
            continue
        va, how = where(s)
        ours = e.read(a, size)
        if not va:
            # a table without a known address: is it anywhere in the game's data?
            m = ours.rstrip(b"\0")
            if n not in defline or s["name"] in seen or OBJ_BASE <= struct.unpack("<I", ours[:4].ljust(4, b"\0"))[0] < o.end:
                continue
            m = m + b"\0" * (-len(m) % 4)
            if not m:                                      # (q3x) zero, and nobody knows whether the game's is
                rows.append(("ZERO?", "", n, rel, kind, "static" if s["cls"] == 3 else "global", "%d bytes" % size, "0", "", "", "",
                             defline.get(n, 0)))
            if m:
                seen.add(s["name"])
                known = len(m) >= 8 and not any(a + k in ptrs for k in range(0, size, 4))
                at = g.find(m, LO) if known else -1
                cls = "NOADDR" if not known else "NOTFOUND" if at < 0 else "FOUND"
                if m:
                    rows.append((cls, "0x%06X" % at if at >= 0 else "", n, rel, kind, "static" if s["cls"] == 3 else "global",
                                 "%d bytes" % size, " ".join(show(m[k:k + 4]) for k in range(0, min(len(m), 32), 4)), "", "", "",
                                 defline.get(n, 0)))
            continue
        seen.add(s["name"])
        rts = [k for k in range(0, size - 3, 4) if OBJ_BASE <= struct.unpack_from("<I", ours, k)[0] < o.end
               and a + k not in ptrs]             # a pointer an initialiser stored: a vtable, another object
        if va + size > HI:
            size = HI - va
        # alignment padding in front of the next object is not part of this one
        end = size
        m = re.search(r"@@[234](?:M|H|I|J|K)[AB]$", s["name"])
        m1 = re.search(r"@@[234](?:D|C|E|_N)[AB]$", s["name"])
        end = 4 if m else 1 if m1 else end
        dsize = declared_size(lines[defline[n] - 1]) if n in defline else declared_size(shared_line(how))
        end = min(end, dsize or end)
        here = {k: ("", None, None) for k in rts}
        for off in range(0, end, 4):
            if a + off in ptrs:
                t, add, ga = ptrs[a + off]
                ta = o.addr(t)
                if t["name"].startswith(("??_C@", "$SG")) and ta is not None:
                    raw = e.read(ta + add, 200)
                    here[off] = ("string", None, raw[:raw.index(b"\0")] if b"\0" in raw else None)
                else:
                    ga = c["func"].get(ident_of(t["name"])) if t["typ"] & 0x20 else where(t)[0]
                    here[off] = (ident_of(t["name"]) or t["name"], ga + add if ga else None, None)
        diff = compare(ours, g[va:va + size], here, end, by, va, g, None)
        # (q35x) `or end > 64`: also behind an array that is zero altogether, whose element type is not known here (g_debugVerts: 64 vertices and 8 bytes of filling)
        if diff and not dsize and (any(ours[:end]) or end > 64) and all(int(r[1]) >= end - 12 and not any(ours[r[1]:end]) for r in diff):
            diff = [("PAD",) + r[1:] for r in diff]        # (q3x) the zeros up to the next 16-aligned object
        blind = [k for k, v in here.items() if v[1] is None and v[2] is None]
        if blind:                                          # (q3x) pointers whose target has no known address: not compared
            rows.append(("PTR?", "0x%06X" % va, n, rel, kind, "static" if s["cls"] == 3 else "global", "+%#x" % blind[0],
                         "%d of %d pointers" % (len(blind), len(here)), "%#x" % struct.unpack("<I", g[va + blind[0]:va + blind[0] + 4])[0],
                         "", how, defline.get(n, 0)))
        if not diff and kind != "const" and any(ours[:end]) and not here:
            # (b4x) the same value, made at start-up on one side only: `CVec4 g_x(..)` where the game has bytes in the file
            base = next(x for x in o.secs if x["base"] <= a < x["base"] + max(x["size"], 1)) if "common" not in s else None
            file = base["data"][a - base["base"]:a - base["base"] + end] if base else b"\0" * end
            code = [k for k in range(va, va + end) if k in by]
            if not any(file) and not code:
                rows.append(("CTOR", "0x%06X" % va, n, rel, kind, "static" if s["cls"] == 3 else "global", "+0x0", show(ours[:4]),
                             show(g[va:va + 4]), "image", how, defline.get(n, 0)))
            elif any(file) and len(code) == end and not any(a + k in ptrs for k in range(0, end, 4)):
                rows.append(("INFILE", "0x%06X" % va, n, rel, kind, "static" if s["cls"] == 3 else "global", "+0x0", show(ours[:4]),
                             show(g[va:va + 4]), "0x%06X" % by[va], how, defline.get(n, 0)))
        for cls, off, x, y, init in diff:
            rows.append((cls, "0x%06X" % va, n, rel, kind, "static" if s["cls"] == 3 else "global", "+%#x" % off, x, y,
                         "0x%06X" % init if init else "image", how, defline.get(n, 0)))
    return rows, seen, notes


def data_links(path):
    """(q3x) ({decorated data symbols the object defines}, {those it uses without defining})."""
    have, want = set(), set()
    o = Obj(path)
    for s in o.secs:                    # a second name through the linker counts as defined
        if s["name"] == ".drectve":
            have |= set(re.findall(r"/alternatename:([^\s=\"]+)=", s["data"].decode("latin1"), re.I))
    for s in o.syms.values():
        if s["cls"] == 2 and re.match(r"\?\w+@(?:\w+@)*@[23]", s["name"]):
            (have if s["sec"] > 0 or "common" in s else want).add(s["name"])
    return have, want


def undefined_rows(have, want):
    """(q3x) UNDEF / UNDEF0 rows: data the source uses and no file under src/ defines with that type; the whole-program link gives it
    a zero stand-in. want = {decorated name: a file that uses it}."""
    c, rows = ctx(), []
    for s, rel in sorted(want.items()):
        n = ident_of(s)
        if s in have or not n:
            continue
        a, how = (c["sym"][n], "symbols.csv") if n in c["sym"] else c["shared"].get(n) or (name_address(n), "name")
        if not a:
            continue
        z = min(max(declared_size(shared_line(c["shared"].get(n, (0, ""))[1])) or 4, 4), 0x1000) & ~3
        off = next((k for k in range(0, z, 4) if any(c["g"][a + k:a + k + 4])), None)
        rows.append(("UNDEF0" if off is None else "UNDEF", "0x%06X" % a, n, rel, "", "global", "+%#x" % (off or 0), s,
                     show(c["g"][a + (off or 0):a + (off or 0) + 4]), "0x%06X" % c["by"].get(a, 0), how, 0))
    return rows


def load_ignore(path=None):
    """{(class, address or name): reason} of config/xcuvals_ignore.txt: `CLASS key ..  # reason`; a reason is required."""
    out = {}
    path = path or IGNORE
    for i, line in enumerate(read_lines(path) if os.path.exists(path) else []):
        words, _, reason = line.partition("#")
        words = words.split()
        if not words:
            continue
        if not reason.strip() or len(words) < 2:
            sys.exit("%s:%d: want `CLASS address-or-name ..  # reason`" % (path, i + 1))
        for w in words[1:]:
            out[words[0], w.lower()] = reason.strip()
    return out


def check(rows, ignore, whole):
    """(new wrong values, [allow list keys that no row needs any more])."""
    new, used = [], set()
    for r in rows:
        if r[0] not in WRONG:
            continue
        keys = [(r[0], k.lower()) for k in (r[1], r[2]) if k and (r[0], k.lower()) in ignore]
        used.update(keys)
        if not keys:
            new.append(r)
    return new, sorted(set(ignore) - used) if whole else []


def scan_tu(job):
    rel, opts, keep = job
    rows, seen, notes = [], set(), []
    links = set(), set()
    if not os.path.exists(os.path.join(ROOT, rel)):         # moved by somebody else since the list was made
        return rel, rows, 0, notes, links
    for opt in opts:
        obj, err = compile_tu(rel, opt, keep)
        if err:
            notes.append("%s: does not compile (/%s): %s" % (rel, opt, err.strip().splitlines()[-1]))
            continue
        r, s, nt = scan_object(obj, rel)
        part = data_links(obj)
        links[0].update(part[0])
        if opt == opts[0]:              # /Od also keeps the uses that /O2 drops
            links[1].update(part[1])
        notes += nt
        idents = {(x[2], x[1]) for x in r}
        rows += [x for x in r if (x[2], x[1]) in idents and not any(ident_of(q) == x[2] for q in seen)]
        seen |= s
        if not keep:
            os.remove(obj)
    have = {ident_of(q) for q in seen}
    for i, line in enumerate(read_lines(os.path.join(ROOT, rel))):
        code, _, comment = line.partition("//")
        m = DECL.match(code) if not line[:1].isspace() and "=" in code else None
        a = [x for x in (int(h, 16) for h in HEXA.findall(comment)) if LO <= x < HI][:1] if m else []
        if a and m.group(1) not in have:
            rows.append(("NOOBJ", "0x%06X" % a[0], m.group(1), rel, "", "", "", code.split("=", 1)[1].strip()[:60],
                         show(game()[0][a[0]:a[0] + 4]), "0x%06X" % game()[1].get(a[0], 0), "own", i + 1))
    return rel, rows, len(seen), notes, links


def operand_values(job):
    """[(class, function, tu, status, game address, game value, initialiser, our value, our nearest symbol)] of one TU's
    last harness build: the four bytes at every data operand, game against ours, whatever the names say."""
    rel, matched, differs = job
    import datacheck
    import harness
    from xbe import Xbe
    c = ctx()
    g, by = c["g"], c["by"]
    if "orig" not in _CTX:
        _CTX["orig"], _CTX["starts"] = Xbe(repo_paths.orig("default.xbe")), harness.original_function_starts()
    orig, starts = _CTX["orig"], _CTX["starts"]
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    outdir = os.path.join(ROOT, "build", "harness", "src__" + os.path.splitext(rel)[0].replace("\\", "__").replace("/", "__"))
    dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
    if not os.path.exists(dll) or not os.path.exists(mapf):
        return []
    img = datacheck.Image(dll, mapf)
    # our own dynamic initialisers: the DLL's .CRT$XCU contributions, run in the emulator
    e = Emu([])
    top = max(s + (size + 0x1FFF & ~0xFFF) for s, size, _ in img.secs)
    e.u.mem_map(img.base, top - img.base)
    for s, _size, data in img.secs:
        e.u.mem_write(s, bytes(data))
    objs, crt = {}, []
    for line in open(mapf, errors="replace"):
        m = re.match(r"\s*([0-9a-f]{4}):([0-9a-f]{8}) ([0-9a-f]{8})H \.CRT\$XC[A-Z]+\s", line)
        if m:
            crt.append((img.secs[int(m.group(1), 16) - 1][0] + int(m.group(2), 16), int(m.group(3), 16)))
            continue
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S.*?)\s*$", line)
        if m:
            objs[m.group(1)] = m.group(3)
    for at, size in crt:
        for fn in struct.unpack("<%dI" % (size // 4), e.read(at, size // 4 * 4)):
            if img.text[0] <= fn < img.text[1]:
                e.run(fn, 100000)
    try:
        _, targets = datacheck.tu_targets(rel)
    except SystemExit:
        return []
    syms = harness.map_symbols(mapf)
    new_starts = sorted(set(syms.values()))
    _, tva, text = harness.pe_text(dll)
    new_img = (img.base, img.base + 0x1000000)
    own = os.path.splitext(os.path.basename(rel.replace("\\", "/")))[0].lower() + ".obj"
    out, seen = [], set()
    for va_s, name in targets:
        va = int(va_s, 16)
        if va not in matched and va not in differs:
            continue
        cand = [s for s in syms if name in s]
        cand = [name] if len(cand) > 1 and name in syms else cand
        if len(cand) != 1:
            continue
        sva = syms[cand[0]]
        o_end = next((f for f in starts if f > va), None)
        o = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
        n = harness.func_insns(text[sva - tva:], sva, next((v for v in new_starts if v > sva), None))
        if not o or not n:
            continue
        pairs = []
        if va in matched:
            for x, y in zip(o, n):
                harness.same(harness.text(x, o[0].address, o[-1].address + o[-1].size),
                             harness.text(y, n[0].address, n[-1].address + n[-1].size), orig_img, new_img, pairs)
        else:
            pairs = [(p[0], p[1]) for p in datacheck.aligned_pairs(o, n, orig_img, new_img) if p[2] == "hi"]
        for a, b in set(pairs):
            if not LO <= a < HI or (a, b) in seen or img.text[0] <= b < img.text[1]:
                continue
            ours, theirs = e.read(b, 4) if img.base <= b < top - 4 else None, g[a:a + 4]
            if ours is None or ours == theirs:
                continue
            seen.add((a, b))
            sym, off = img.resolve(b)
            obj = objs.get(sym, "")
            if off == 0 and not obj.lower().endswith(own):
                continue                                    # the driver's stand-in object: its value is arbitrary
            nm = ident_of(sym or "")
            if off and not obj.lower().endswith(own) and a - off in (
                    c["sym"].get(nm), c["shared"].get(nm, (0,))[0], name_address(nm or "")):
                continue                                    # a later element of one
            vals = [struct.unpack("<I", v)[0] for v in (ours, theirs)]
            if img.base <= vals[0] < img.base + 0x1000000 or 0x11000 <= vals[1] < IMG_END and vals[1] % 4 == 0:
                continue                                    # pointers
            cls = "OPZERO" if not vals[0] else "OPULP" if ulps(ours, theirs) <= 4 else "OPVAL"
            out.append((cls, "0x%06X" % va, rel, "MATCH" if va in matched else "differs", "0x%06X" % a, show(theirs),
                        "0x%06X" % by[a] if a in by else "image", show(ours), "%s+%#x (%s)" % (sym, off, obj)))
    return out


def main_operands(filters, jobs, out):
    import json
    ledger = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    todo = []
    for rel, e in sorted((ledger.get("files") or ledger).items()):
        if isinstance(e, dict) and "results" in e and (
                not filters or any(s in rel.replace("\\", "/") for s in filters)):
            todo.append((rel, {int(k, 16) for k, v in e["results"].items() if v == "MATCH"},
                         {int(k, 16) for k, v in e["results"].items() if v == "differs"}))
    rows = []
    with concurrent.futures.ProcessPoolExecutor(max(1, min(jobs, len(todo) or 1))) as ex:
        for r in ex.map(operand_values, todo, chunksize=2):
            rows += r
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("class\tfunction\ttu\tstatus\taddress\tgame\tinitialiser\tours\tour_symbol\n")
        for r in sorted(rows, key=lambda r: ("OPVAL OPULP OPZERO".index(r[0]), r)):
            fh.write("\t".join(r) + "\n")
    print("%d TUs; rows: %s -> %s" % (len(todo), dict(collections.Counter(r[0] for r in rows)), os.path.relpath(out, ROOT)))
    return 0


def show_game(va, n):
    g, by, _ = game()
    for a in range(va, va + 4 * n, 4):
        print("%#x  %-14s %#010x  %s" % (a, show(g[a:a + 4]), struct.unpack_from("<I", g, a)[0],
                                        "initialiser %#x" % by[a] if a in by else "image"))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("filters", nargs="*")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--od", action="store_true")
    ap.add_argument("--o2", action="store_true")
    ap.add_argument("--keep", action="store_true")
    ap.add_argument("--game", metavar="VA")
    ap.add_argument("--operands", action="store_true")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--out")
    a = ap.parse_args(argv)
    a.out = a.out or os.path.join(ROOT, "build", "reports", "xcuvals_ops.tsv" if a.operands else "xcuvals.tsv")
    if a.operands:
        return main_operands(a.filters, a.jobs, a.out)
    if a.game:
        show_game(int(a.game, 16), int(a.filters[0]) if a.filters else 1)
        return 0
    os.makedirs(SCRATCH, exist_ok=True)
    tus = []
    for f in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)):
        rel = os.path.relpath(f, ROOT).replace(os.sep, "/")
        if os.path.basename(f).startswith("_variant_") or "/eaonline/" in rel:
            continue
        if not a.filters or any(s.lower().replace("\\", "/") in rel.lower() for s in a.filters):
            tus.append(rel)
    opts = ["Od"] if a.od else ["O2"] if a.o2 else ["O2", "Od"]
    bad = game()[2]
    print("xcuvals: %d TUs; game initialisers that did not run: %d%s" % (len(tus), len(bad), "".join(
        "\n  %#x %s" % b for b in bad[:8])), flush=True)
    rows, nobj, notes = [], 0, []
    have, want, full = set(), {}, []
    with concurrent.futures.ProcessPoolExecutor(max(1, min(a.jobs, len(tus) or 1))) as ex:
        for _rel, r, k, nt, (h, w) in ex.map(scan_tu, [(t, opts, a.keep) for t in tus], chunksize=2):
            nobj += k
            notes += nt
            have |= h
            full += r
            for s in w:
                want.setdefault(s, _rel)
            cnt = collections.Counter()
            for x in r:
                cnt[x[2]] += 1
                if cnt[x[2]] <= 8:
                    rows.append(x)
            rows += [("MORE", "", n, _rel, "", "", "", "", "%d more dwords" % (c - 8), "", "", 0)
                     for n, c in cnt.items() if c > 8]
    if not a.filters:
        undef = undefined_rows(have, want)
        rows += undef
        full += undef
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("class\taddress\tname\ttu\tstorage\tlinkage\toffset\tours\tgame\tinitialiser\taddr_source\tline\n")
        for r in sorted(rows, key=lambda r: (r[0], r[3], r[11], r[2])):
            fh.write("\t".join(map(str, r)) + "\n")
    for t in notes:
        print("  note", t)
    print("%d data objects compared; rows: %s -> %s" % (nobj, dict(collections.Counter(r[0] for r in rows)),
                                                       os.path.relpath(a.out, ROOT)))
    if a.check:
        new, stale = check(full, load_ignore(), not a.filters)
        for r in new[:40]:
            print("  WRONG %-8s %s %s %s:%s %s: ours %s, the game %s" % (r[0], r[1] or "no address", r[2], r[3], r[11], *r[6:9]))
        for k in stale:
            print("  no longer needed in config/xcuvals_ignore.txt: %s %s" % k)
        print("xcuvals --check: %d wrong value(s) that config/xcuvals_ignore.txt does not explain, %d file(s) that do not compile" % (
            len(new), len(notes)))
        return 1 if new or notes else 0
    return 1 if any(r[0] == "DIFF" for r in rows) else 0


if __name__ == "__main__":
    sys.exit(main())
