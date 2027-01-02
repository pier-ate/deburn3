"""The 64-bit build of the PC port: converts the game's 32-bit source to source for a 64-bit compiler, in copies under build/.

usage: python port/x64/convert.py [--jobs 12] [--codegen] [filter ..]  convert and check every matching unit of src/; with
                                                                       --codegen to object files, through port/x64/ir32.py
       python port/x64/convert.py --emit OUT.cpp IN.cpp                convert one file

src/ and include/ are only read. Each unit goes through the port's no-asm configuration (tools/portnoasm.py), is
preprocessed for x86-64, and the result is rewritten into build/port64/x/<unit>:
- every pointer declarator of our code gets clang's `__ptr32 __uptr`: 4 bytes in memory, widened when it is followed. The
  structures keep the Xbox's layout. Pointers of system headers stay as they are. libclang tells a declarator's `*` from a product.
- classes with virtual functions: the compiler's table pointer would take 8 bytes, so `virtual` goes, the class gets a
  4-byte `__vt32` at offset 0 (port/x64/vt32.h), a table of its own, and a dispatcher `__v_<name>` that calls through
  `p->f()` are renamed to. `Base::f()` stays a direct call. Constructors set `__vt32`.

Report: build/port64/report.tsv (unit, errors, first errors), and totals by message on stdout.
"""
import bisect
import collections
import concurrent.futures
import ctypes
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
LINUX = os.environ.get("B3_BUILD_FOR") == "linux"       # port/linux/make.py sets it, also for the worker processes
OUT = os.path.join(ROOT, "build", "linux64" if LINUX else "port64")
sys.path.insert(0, os.path.join(ROOT, "tools"))
sys.path.insert(0, HERE)
import toolchain            # noqa: E402

toolchain.ensure()
sys.path.insert(0, toolchain.PY)

import clang.cindex as ci   # noqa: E402
import portbuild            # noqa: E402
import portnoasm            # noqa: E402

import fixes               # noqa: E402
import ir32                 # noqa: E402

PTR = " __ptr32 __uptr "
TARGET = "--target=x86_64-pc-windows-msvc"
MODE = ["-fms-compatibility", "-fms-extensions", "-fms-compatibility-version=19.40", "-Wno-everything", "-ferror-limit=0",
        "-fno-exceptions", "-fshort-wchar"]
CXX = ["-x", "c++", "-std=c++17", "-Xclang", "-fno-wchar"]
C = ["-x", "c", "-std=gnu11"]
K = ci.CursorKind
MARK_RE = re.compile(r'^#(?:line)? ?(\d+) "((?:[^"\\]|\\.)*)"[^\n]*$', re.M)
LEX_RE = re.compile(r'"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'|//[^\n]*|/\*.*?\*/|^[ \t]*#[^\n]*', re.M | re.S)
# a `*` after one of these starts an expression
NOT_A_TYPE = {"=", ";", "{", "[", "return", "!", "+", "-", "/", "%", "&", "|", "?", ":", "<", "^", "~", "else", "do", "case"}
# types of the system's headers that are a pointer wide, where our code names them: 4-byte forms of vt32.h
SYSTEM_RE = re.compile(r"\b(?:HANDLE|LPVOID|PVOID|LPCVOID|LPSTR|LPCSTR|PSTR|PCSTR|LPWSTR|LPCWSTR|LPDWORD|LPBYTE|SOCKET|HWND|LPWAVEFORMATEX|"
                       r"LPCWAVEFORMATEX|LPTHREAD_START_ROUTINE|(?<![\w:.>])(?:CreateThread|DuplicateHandle)(?=\())\b")
QSORT_RE = re.compile(r"\bqsort(?=\s*\()")
ASSIGN_RE =re.compile(r"\bAssignRef(?=\s*\()")
# interfaces of the port's parts that stay ordinary 64-bit code (port/x64/build.py HOST)
HOST_HEADERS = re.compile(r"/port/gfx/|/port/deps/|/build/port64/toolchain/|/build/linux64/include/|/port/audio/ffmpeg/|/port/include/port/(?:gamefolder|disc|window|contiguous)\.h$")
CODEGEN = "--codegen" in sys.argv       # (also in the worker processes, which get the same arguments)
_ENV = None
# what the code expects of the compiler: no fused multiply-add, MSVC's view of aliasing and overflow, a function that ends without its
# `return` gives back what the register holds (decompiled switches), and a bool is true when its byte is not 0 (some flags hold 2 .. 16)
SEMANTICS = ["-ffp-contract=off", "-fno-strict-aliasing", "-fwrapv", "-fno-delete-null-pointer-checks", "-fno-strict-return"]
SEMANTICS_CXX = ["-fno-strict-bool=nonzero"]


def setup():
    global _ENV
    if _ENV is None:
        portbuild.set_noasm()
        portbuild.XSRC = os.path.join(OUT, "xsrc")
        env = portbuild.find_vs()[0]
        if not ci.Config.loaded:
            ci.Config.set_library_file(os.path.join(toolchain.BIN, "libclang.dll"))
        noasm = portnoasm.noasm_text        # portbuild.transformed() and write_headers() call it for every file
        portnoasm.noasm_text = lambda text, rel: fixes.source(noasm(text, rel), rel)
        _ENV = env, os.path.join(toolchain.BIN, "clang.exe")
    return _ENV


def lang(rel):
    return C if rel.endswith(".c") else CXX


def mode(port):
    """port/ units use exceptions, as in the 32-bit build; not for Linux, where nothing could unwind Windows' tables (no code of ours throws)"""
    if LINUX:
        return [*MODE, "-fno-rtti"]     # (its tables count from the start of a Windows image)
    return [f for f in MODE if not (port and f == "-fno-exceptions")] + (["-fexceptions", "-fcxx-exceptions"] if port else [])


def preprocess(rel, src=None, target=TARGET, extra=(), port=False):
    env, clang = setup()
    portbuild.XSRC = os.path.join(OUT, "xsrc" if target == TARGET else "xsrc32")   # two builds may run at once
    extra = list(extra)
    if src is None:
        src = os.path.join(ROOT, "port", "src", rel)
        override = os.path.exists(src)
        if not override:
            src = os.path.join(ROOT, "src", rel)
        src, more = portbuild.transformed(src, rel)
        extra += more
        if override and "PORT_ORIGINAL_TU" in open(src, encoding="utf-8", errors="replace").read():
            base, ext = os.path.splitext(rel)
            orig, oextra = portbuild.transformed(os.path.join(ROOT, "src", rel), base + ".orig" + ext)
            extra = extra + oextra + ['/DPORT_ORIGINAL_TU="%s"' % orig.replace("\\", "/")]
    defs = [f for f in portbuild.FLAGS if f.startswith("/D")] + portbuild.SRC_DEFINES + extra
    defs = [("-" + f[1:] if f.startswith("/") else f) for f in defs]
    cmd = [clang, target, *lang(rel), *mode(port), "-fms-runtime-lib=static", *defs, "-I", HERE, "-E", src]
    r = subprocess.run(cmd, env=env, capture_output=True, timeout=300)
    text = r.stdout.decode("latin-1").replace("\r\n", "\n")
    return text, r.stderr.decode("latin-1")


def project_regions(text):
    """[(start, end)] of the text that comes from our own files"""
    out, last, mine = [], 0, False
    root = ROOT.replace("\\", "/").lower()
    for m in MARK_RE.finditer(text):
        if mine and m.start() > last:
            out.append((last, m.start()))
        path = os.path.normpath(m.group(2).replace("\\\\", "/")).replace("\\", "/").lower()
        mine = (path.startswith(root) or path.startswith(("src/", "include/", "port/"))) and not path.endswith("_host.h")
        mine = mine and not re.search(HOST_HEADERS, path)
        last = m.end()
    if mine:
        out.append((last, len(text)))
    return out


class Unit:
    def __init__(self, text, rel, port=False):
        self.text = text
        self.regions = project_regions(text)
        self.starts = [a for a, _ in self.regions]
        self.edits = []                 # (offset, length, new text, order)
        self.notes = []
        idx = ci.Index.create()
        name = "unit.c" if rel.endswith(".c") else "unit.cpp"
        args = [TARGET, *lang(rel), *mode(port), "-include", os.path.join(HERE, "vt32.h")]
        self.tu = idx.parse(name, args=args, unsaved_files=[(name, text)])
        self.file = self.tu.get_file(name)
        self.blank = LEX_RE.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), text)
        self.cxx = not rel.endswith(".c")
        self.port = port

    def mine(self, off):
        i = bisect.bisect_right(self.starts, off) - 1
        return i >= 0 and off < self.regions[i][1]

    def annotate(self, wanted):
        """{offset: cursor} for the offsets in `wanted`, all in our regions"""
        lib = ci.conf.lib
        out = {}
        for a, b in self.regions:
            sel = [o for o in wanted if a <= o < b]
            if not sel:
                continue
            ext = ci.SourceRange.from_locations(ci.SourceLocation.from_offset(self.tu, self.file, a),
                                                ci.SourceLocation.from_offset(self.tu, self.file, b))
            mem = ctypes.POINTER(ci.Token)()
            n = ctypes.c_uint()
            lib.clang_tokenize(self.tu, ext, ctypes.byref(mem), ctypes.byref(n))
            if not n.value:
                continue
            cur = (ci.Cursor * n.value)()
            lib.clang_annotateTokens(self.tu, mem, n.value, cur)
            # int_data[1] is the raw location, which grows with the file offset: one call gives the difference
            first = lib.clang_getTokenLocation(self.tu, mem[0]).offset - mem[0].int_data[1]
            raw = [mem[i].int_data[1] + first for i in range(n.value)]
            for o in sel:
                i = bisect.bisect_left(raw, o)
                if i < n.value and raw[i] == o:
                    c = ci.Cursor.from_buffer_copy(cur[i])
                    c._tu = self.tu
                    out[o] = c
            lib.clang_disposeTokens(self.tu, mem, n)
        return out

    def prev_token(self, off):
        m = re.search(r"(\w+|::|[^\s\w])\s*$", self.blank[max(0, off - 200):off])
        return m.group(1) if m else ""

    # ---- pointers ----
    def pointers(self):
        stars = [m.start() for a, b in self.regions for m in re.finditer(r"\*(?!=)", self.blank[a:b])
                 for m in [_Shift(m, a)]]
        cursors = self.annotate(stars)
        expr = {K.BINARY_OPERATOR, K.UNARY_OPERATOR, K.COMPOUND_ASSIGNMENT_OPERATOR, K.CALL_EXPR, K.DECL_REF_EXPR,
                K.OVERLOADED_DECL_REF, K.MEMBER_REF_EXPR, K.CONDITIONAL_OPERATOR, K.ARRAY_SUBSCRIPT_EXPR, K.PAREN_EXPR}
        self.star_kinds = collections.Counter()
        self.skipped = []
        for a, b in self.regions:
            for m in SYSTEM_RE.finditer(self.blank, a, b):
                self.edit(m.start(), len(m.group(0)), m.group(0) + "_32")
            for m in QSORT_RE.finditer(self.blank, a, b):
                self.edit(m.start(), 5, "qsort_32")
            for m in ASSIGN_RE.finditer(self.blank, a, b):
                if self.prev_token(m.start()) != "&":
                    self.edit(m.start(), len("AssignRef"), "B3_ASSIGN")
        for o in stars:
            c = cursors.get(o)
            before = self.prev_token(o)
            if before in ("::", "operator", ".") or self.blank[max(0, o - 3):o] == "::*" or self.blank[max(0, o - 2):o] == "->":
                continue
            k = c.kind if c is not None else None
            after = re.match(r"[\s*]*(?:const\b|volatile\b|[\s*])*(operator\s+new\b|\W|\w+)?", self.blank[o:o + 200]).group(1) or ""
            if after.startswith("operator") or re.search(r"operator\s+delete\s*(?:\[\s*\])?\s*\(\s*void\s*$", self.blank[max(0, o - 80):o]):
                continue                # the language wants a plain `void *` there
            # what the neighbours already decide: libclang gives some stars of a cast or of a macro's text the wrong cursor
            if after in (")", ",", ">"):
                pass
            elif before in NOT_A_TYPE or (before == "(" and after == "("):
                continue
            else:
                self.star_kinds[str(k)] += 1
                if k in expr:
                    self.skipped.append((o, str(k)))
                    continue
            if re.match(r"\*\s*__ptr(?:32|64)", self.blank[o:o + 40]):
                continue
            # port/ code: a pointer in a local variable is never part of the game's data, and the C library wants a full one
            if self.port and k == K.VAR_DECL and re.match(r"\*\s*(?:const\s+)?\w+\s*(?:[=;,)]|$)", self.blank[o:o + 120]) and self.local(c):
                continue
            if self.cxx and before == "(" and k not in (K.FIELD_DECL, K.TYPEDEF_DECL, K.FUNCTION_DECL):
                local = k == K.VAR_DECL and self.local(c)
                if (local or k != K.VAR_DECL) and self.by_alias(o, local):
                    continue
            self.edit(o + 1, 0, PTR)

    @staticmethod
    def local(c):
        return c.semantic_parent is not None and c.semantic_parent.kind in (K.FUNCTION_DECL, K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR,
                                                                            K.FUNCTION_TEMPLATE)

    def by_alias(self, o, local=False):
        """`R (*name)(args)` or `T (*name)[n]` of a cast or a parameter -> `P32<R (args)> name`: clang's parser does not know the
        qualifier where it has to tell an expression from a declarator"""
        t = self.blank
        m = re.compile(r"\*\s*(const\s+)?(\w*)\s*\)\s*(?=[(\[])").match(t, o)
        if not m:
            return False
        op = t.rindex("(", 0, o)
        a, depth = op - 1, 0
        while True:                     # back to the start of this parameter or cast
            ch = t[a]
            if ch in ")]>":
                depth += 1
            elif ch in "([<" and depth:
                depth -= 1
            elif ch in "(,":
                break
            elif ch in ";{}=":
                if local and ch != "=":     # a variable of a function: back to the start of the statement
                    break
                return False
            a -= 1
        b = m.end()
        while b < len(t) and t[b] in "([":
            b = match_paren(t, b) + 1
        a += len(re.match(r"\s*(?:(?:static|extern|register)\s+)*", t[a + 1:op]).group(0))
        self.edit(a + 1, 0, "P32<")
        self.edit(op, m.end() - op, " ")
        self.edit(b, 0, "> " + (m.group(1) or "") + m.group(2), -1)
        return True

    def edit(self, off, length, new, order=0):
        self.edits.append((off, order, length, new))

    def render(self, a, b):
        """text[a:b] with the edits made so far"""
        out, pos = [], a
        for off, _, length, new in sorted(e for e in self.edits if a <= e[0] and e[0] + e[2] <= b):
            out += [self.text[pos:off], new]
            pos = off + length
        out.append(self.text[pos:b])
        return "".join(out)

    # ---- classes with virtual functions ----
    def classes(self):
        found = []

        def walk(cur, depth, where):
            for c in cur.get_children():
                off = c.extent.start.offset
                if c.location.file is None or not self.mine(off):
                    continue
                if c.kind in (K.CLASS_DECL, K.STRUCT_DECL):
                    if c.is_definition():
                        found.append((c, where))
                        walk(c, depth + 1, "nested")
                elif c.kind in (K.NAMESPACE, K.LINKAGE_SPEC, K.UNEXPOSED_DECL):
                    walk(c, depth, where)
        walk(self.tu.cursor, 0, "file")
        return found

    def virtuals(self):
        tables = {}                     # class USR -> (root class cursor, [slot: (introducing cursor, final class name, method cursor)])
        names = set()
        made = []
        self.virtual_usr = {}
        for c, where in self.classes():
            kids = list(c.get_children())
            bases = [k for k in kids if k.kind == K.CXX_BASE_SPECIFIER]
            methods = [k for k in kids if k.kind == K.CXX_METHOD and k.is_virtual_method()]
            dtor = [k for k in kids if k.kind == K.DESTRUCTOR and k.is_virtual_method()]
            polybase = None
            for i, b in enumerate(bases):
                d = b.type.get_canonical().get_declaration()
                if d.get_usr() in tables:
                    if i:
                        self.notes.append(f"{c.spelling}: polymorphic base is not the first")
                    polybase = d.get_usr()
            if not methods and not dtor and polybase is None:
                continue
            if dtor:
                self.notes.append(f"{c.spelling}: virtual destructor")
            if where == "nested":
                self.notes.append(f"{c.spelling}: nested polymorphic class")
            slots = list(tables[polybase][1]) if polybase else []
            new = []
            for m in methods:
                over = m.get_overridden_cursors() if hasattr(m, "get_overridden_cursors") else overridden(m)
                hit = None
                if over:
                    for i, s in enumerate(slots):
                        if s[0].get_usr() == self.introducer(m).get_usr():
                            hit = i
                if hit is None:
                    hit = len(slots)
                    slots.append(None)
                    new.append((hit, m))
                    slots[hit] = (m, c.spelling, m)
                else:
                    slots[hit] = (slots[hit][0], c.spelling, m)
                names.add(m.spelling)
                self.virtual_usr[m.get_usr()] = m.spelling
            tables[c.get_usr()] = (polybase, slots)
            made.append((c, polybase, slots, new, kids, methods))
        for item in made:
            self.rewrite_class(*item)
        if names:
            self.calls(names)
            self.constructors({c.get_usr(): c.spelling for c, *_ in made})
        self.num_virtual = len(made)

    def introducer(self, m):
        while True:
            over = overridden(m)
            if not over:
                return m
            m = over[0]

    def rewrite_class(self, c, polybase, slots, new, kids, methods):
        t, name = self.blank, c.spelling
        start, end = c.extent.start.offset, c.extent.end.offset
        brace = t.index("{", c.location.offset)
        is_class = c.kind == K.CLASS_DECL
        head = ""
        if polybase is None and any(k.kind == K.CXX_BASE_SPECIFIER for k in kids):
            # the table pointer comes in front of a base without one: as a base of its own
            colon = re.compile(r":(?!:)").search(t, c.location.offset, brace).start()
            self.edit(colon + 1, 0, " public Vt32Head,")
        elif polybase is None:
            head += " public: VPtr32 __vt32;"
            room = align32(c.type)
            if room > 4:                # as Microsoft's compiler does: the members begin at a multiple of the class's alignment
                head += f" char __vt32pad[{room - 4}];"
        tail = " public:"
        if not any(k.kind == K.CONSTRUCTOR for k in kids):
            tail += f" {name}() {{ __vt32.Set({name}__vt); }}"
        if head and is_class:
            head += " private:"
        self.edit(brace + 1, 0, head)
        for m in methods:
            a, b = m.extent.start.offset, m.extent.end.offset
            v = re.compile(r"\bvirtual\b").search(t, a, m.location.offset)
            if v:
                self.edit(v.start(), 7, "")
            if m.is_pure_virtual_method():
                z = re.compile(r"=\s*0\s*$").search(t[:b])
                if z:
                    self.edit(z.start(), b - z.start(), "")
        for slot, m in new:
            a, nm = m.extent.start.offset, m.location.offset
            ret = re.sub(r"\b(?:virtual|inline|__forceinline|__inline|explicit|__stdcall|__cdecl|__fastcall)\b"
                         r"|__declspec\([^()]*\)", "", self.render(a, nm))
            lp = t.index("(", nm)
            rp = match_paren(t, lp)
            params = list(m.get_arguments())
            text, args = [], []
            for i, p in enumerate(params):
                pa, pb = p.extent.start.offset, p.extent.end.offset
                body = self.render(pa, pb)
                if p.spelling:
                    args.append(p.spelling)
                else:
                    if "(" in body or "[" in body:
                        self.notes.append(f"{name}::{m.spelling}: unnamed parameter of a compound type")
                    d = body.split("=")
                    body = d[0] + f" a{i}" + (" = " + d[1] if len(d) > 1 else "")
                    args.append(f"a{i}")
                text.append(body)
            cv = " const" if m.is_const_method() else ""
            tail += (f" {ret} __v_{m.spelling}({', '.join(text)}){cv} {{ return Vt32Fn<decltype(&{name}::{m.spelling})>"
                     f"::At(__vt32, {slot})(const_cast<{name} *>(this){''.join(', ' + x for x in args)}); }}")
        self.edit(end - 1, 0, tail, 5)
        # the table exists from the class's own body on (the constructor names it), its contents follow the class
        kw = f"struct {name}; extern Vt32Entry {name}__vt[]; " if not is_class else f"class {name}; extern Vt32Entry {name}__vt[]; "
        self.edit(start, 0, kw, -5)
        semi = t.index(";", end - 1)
        rows = ", ".join("0" if s[2].is_pure_virtual_method() else
                         f"(Vt32Entry)&Vt32Thunk<&{s[1]}::{s[2].spelling}>::Call" for s in slots)
        up, once = c.semantic_parent, "__declspec(selectany) extern "
        while up is not None and up.kind != K.TRANSLATION_UNIT:
            if up.kind == K.NAMESPACE and not up.spelling or up.kind == K.NAMESPACE and "anonymous" in up.spelling:
                once = ""                   # seen by this file only
            up = up.semantic_parent
        self.edit(semi + 1, 0, f" {once}Vt32Entry {name}__vt[] = {{ {rows} }};", 5)

    def calls(self, names):
        rx = re.compile(r"\b(" + "|".join(sorted(map(re.escape, names))) + r")\b(?=\s*\()")
        sites = {}
        for a, b in self.regions:
            for m in rx.finditer(self.blank, a, b):
                if self.prev_token(m.start()) != "::":
                    sites[m.start()] = m.group(1)
        for off, c in self.annotate(sorted(sites)).items():
            if c.kind == K.MEMBER_REF_EXPR and c.referenced is not None:
                if c.referenced.get_usr() in self.virtual_usr:
                    self.edit(off, 0, "__v_")
                    self.num_calls = getattr(self, "num_calls", 0) + 1
            elif c.kind == K.COMPOUND_STMT and self.prev_token(off) in (">", "."):
                # the parser left the statement out (an error in it): the call would go past the table without a word
                raise RuntimeError(f"call of {sites[off]} not understood: {self.text[self.text.rfind(chr(10), 0, off) + 1:off + 60]!r}")

    def constructors(self, usrs):
        def body(c, name):
            for k in c.get_children():
                if k.kind == K.COMPOUND_STMT:
                    self.edit(k.extent.start.offset + 1, 0, f" __vt32.Set({name}__vt);", -1)

        def walk(cur):
            for c in cur.get_children():
                if c.location.file is None or not self.mine(c.extent.start.offset):
                    continue
                if c.kind == K.CONSTRUCTOR and c.is_definition() and c.semantic_parent.get_usr() in usrs:
                    body(c, c.semantic_parent.spelling)
                elif c.kind in (K.NAMESPACE, K.LINKAGE_SPEC, K.UNEXPOSED_DECL, K.CLASS_DECL, K.STRUCT_DECL):
                    walk(c)
        walk(self.tu.cursor)

    def convert(self):
        self.num_virtual = 0
        self.pointers()
        if self.cxx:
            self.virtuals()
        text = self.render(0, len(self.text))
        # clang 23 forgets a `volatile` that follows __ptr32, except when a name stands for the pointer
        text, n = re.subn(r"((?:\bconst\s+)?(?:\b(?:struct|unsigned|signed)\s+)?\b[\w:]+\s*\*\s*__ptr32 __uptr)\s+volatile\b", r"__typeof__(\1) volatile", text)
        if n != len(re.findall(r"__ptr32 __uptr\)?\s+volatile\b", text)):
            raise RuntimeError("a volatile pointer that is not understood")
        return '#include "%s/vt32.h"\n' % HERE.replace("\\", "/") + text


class _Shift:
    """a regex match found in a slice, with the slice's offset added"""
    def __init__(self, m, a):
        self.s = m.start() + a

    def start(self):
        return self.s


def align32(t):
    """a type's alignment in the 32-bit build"""
    t = t.get_canonical()
    if t.kind in (ci.TypeKind.POINTER, ci.TypeKind.LVALUEREFERENCE, ci.TypeKind.MEMBERPOINTER):
        return 4
    if t.kind == ci.TypeKind.CONSTANTARRAY:
        return align32(t.element_type)
    if t.kind == ci.TypeKind.RECORD:
        d = t.get_declaration()
        parts = [f.type for f in t.get_fields()] + [b.type for b in d.get_children() if b.kind == K.CXX_BASE_SPECIFIER]
        written = [16 for k in d.get_children() if "align" in str(k.kind).lower()]
        # #pragma pack shows only in what the compiler says, which takes pointers for 8
        return min(max([align32(p) for p in parts] + written + [1]), max(t.get_align(), 1))
    return max(t.get_align(), 1)


def overridden(m):
    lib = ci.conf.lib
    if not hasattr(lib.clang_getOverriddenCursors, "_ready"):
        lib.clang_getOverriddenCursors.argtypes = [ci.Cursor, ctypes.POINTER(ctypes.POINTER(ci.Cursor)),
                                                   ctypes.POINTER(ctypes.c_uint)]
        lib.clang_getOverriddenCursors.restype = None
        lib.clang_getOverriddenCursors._ready = True
    p, n = ctypes.POINTER(ci.Cursor)(), ctypes.c_uint()
    lib.clang_getOverriddenCursors(m, ctypes.byref(p), ctypes.byref(n))
    out = []
    for i in range(n.value):
        c = ci.Cursor.from_buffer_copy(p[i])
        c._tu = m._tu
        out.append(c)
    return out


def match_paren(t, i):
    depth = 0
    while True:
        depth += {"(": 1, "[": 1, ")": -1, "]": -1}.get(t[i], 0)
        if not depth:
            return i
        i += 1


def compile_cmd(path, rel, *more, target=TARGET, port=False):
    _, clang = setup()
    return [clang, target, *lang(rel), *mode(port), *SEMANTICS, *([] if rel.endswith(".c") else SEMANTICS_CXX), *more, path]


def convert_file(rel, src=None, out=None):
    text, err = preprocess(rel, src)
    if not text.strip():
        raise RuntimeError("preprocessor: " + err[:300])
    u = Unit(fixes.apply(text, rel), rel)
    new = u.convert()
    out = out or os.path.join(OUT, "x", rel)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="latin-1", newline="\n") as f:
        f.write(new)
    return out, u


ERR_RE = re.compile(r"^(.*?):(\d+):(\d+): (?:fatal )?error: (.*)$", re.M)


def check(rel):
    try:
        path, u = convert_file(rel)
        env, _ = setup()
        if CODEGEN:                     # to an object file with the game's memory above 4 GB: some faults show only there
            r = subprocess.run(compile_cmd(path, rel, "-O1", "-Xclang", "-disable-llvm-passes", "-S", "-emit-llvm", "-o", path + ".ll"),
                               env=env, capture_output=True, timeout=300)
            if not r.returncode:
                import symbols              # (it imports this module)
                with open(path + ".ll", encoding="utf-8", errors="surrogateescape") as f:
                    ll, _ = ir32.convert(f.read(), 1 << 32, symbols.address_list())
                with open(path + ".ll", "w", encoding="utf-8", errors="surrogateescape", newline="\n") as f:
                    f.write(ll)
                r = subprocess.run([setup()[1], TARGET, "-Wno-everything", "-O1", "-c", path + ".ll", "-o", path + ".obj"],
                                   env=env, capture_output=True, timeout=300)
        else:
            r = subprocess.run(compile_cmd(path, rel, "-fsyntax-only"), env=env, capture_output=True, timeout=300)
        errs = [m.groups() for m in ERR_RE.finditer(r.stderr.decode("latin-1"))]
        if r.returncode and not errs:
            errs = [("?", "0", "0", r.stderr.decode("latin-1")[-300:])]
        return rel, errs, u.notes, u.num_virtual, dict(u.star_kinds), getattr(u, "num_calls", 0)
    except Exception as e:      # noqa: BLE001  (one unit must not stop the survey)
        import traceback
        return rel, [("convert.py", "0", "0", repr(e) + " " + traceback.format_exc()[-400:])], [], 0, {}, 0


def main():
    args = sys.argv[1:]
    jobs = 12
    if CODEGEN:
        args.remove("--codegen")
    if "--jobs" in args:
        i = args.index("--jobs")
        jobs = int(args[i + 1])
        del args[i:i + 2]
    setup()
    if args[:1] == ["--emit"]:
        portnoasm.write_headers()
        _, u = convert_file(os.path.basename(args[2]), os.path.abspath(args[2]), os.path.abspath(args[1]))
        print("\n".join(u.notes))
        return
    portnoasm.write_headers()
    rels = portbuild.tus(args)
    res = []
    with concurrent.futures.ProcessPoolExecutor(jobs) as ex:
        for r in ex.map(check, rels):
            res.append(r)
    res.sort(key=lambda r: -len(r[1]))
    messages, files = collections.Counter(), collections.defaultdict(set)
    with open(os.path.join(OUT, "report.tsv"), "w", encoding="utf-8") as f:
        for rel, errs, notes, nv, _, calls in res:
            f.write("\t".join([rel, str(len(errs)), str(nv), str(calls), " | ".join(":".join(e) for e in errs[:6]).replace("\n", " "),
                               " | ".join(sorted(set(notes)))]) + "\n")
            for e in errs:
                key = re.sub(r"'[^']*'", "'..'", e[3])[:110]
                messages[key] += 1
                files[key].add(rel)
    ok = sum(1 for r in res if not r[1])
    print(f"{ok} of {len(res)} units compile as 64-bit source; {sum(r[3] for r in res)} polymorphic class views, "
          f"{sum(r[5] for r in res)} virtual call sites")
    for k, n in messages.most_common(40):
        print(f"{n:6d} in {len(files[k]):3d} units  {k}   e.g. {sorted(files[k])[0]}")
    notes = collections.Counter(n for r in res for n in set(r[2]))
    for k, n in notes.most_common(25):
        print(f"  note, {n} units: {k}")
    kinds = collections.Counter()
    for r in res:
        kinds.update(r[4])
    print("  '*' tokens by cursor:", dict(kinds.most_common(30)))


if __name__ == "__main__":
    main()
