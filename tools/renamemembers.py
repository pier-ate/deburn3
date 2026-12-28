"""renamemembers.py: renames struct / class members, methods and virtual slots by what the compiler says each name means.

    python tools/renamemembers.py names.csv [more.csv ..]             # dry run: everything is checked, nothing is written to the tree
    python tools/renamemembers.py names.csv --apply                   # the same, then the files are written
    python tools/renamemembers.py names.csv --rest build/rest.csv     # also: the function / global / constant rows in applynames.py's format
    python tools/renamemembers.py --apply-plan                        # writes what the last dry run found (build/renamemembers/plan.json), in
                                                                      # seconds; refused if a file that matters has changed since
    options: --root DIR, --batch N (with a batch column: only that batch), --jobs N (6; fewer while less than 1.5 GB of memory is free),
    --fast (no second cl pass), --out DIR (build/renamemembers), --keep (the scratch tree stays), --only-src (no port/)

Columns: kind,scope,old,new,address,evidence,confidence (more are allowed). Kinds member and method are applied; the others are counted.
scope = the class that declares the name, `Outer::Inner` for a nested one, `Outer::(unnamed)` for a member of `struct { .. } name;`.
All rows go in at once, so exchanged names and chains come out right. All overloads of a method, and every override of a virtual one in base
and derived classes, get the new name together (the row may name any class of the family).

How a token is told from its namesakes in other classes:
1. libclang (Visual Studio's) parses the translation units of src, harness and port that can see one of the classes (one without any of the
   names itself is skipped once those in its headers are known), and is asked at the exact offset of every token with an old or a new name
   what it refers to. Code in arms the build leaves out (#else, #if 0) is parsed too,
   with the conditions of a copy in memory turned over.
2. Macro bodies: a scratch tree gets a name of its own for every row (zq12x); clang's "no member named" there gives the place in the macro.
3. VC 7.1 is the judge: cl /Zs compiles every affected unit of the scratch tree (plain, and with the whole-program defines where a file asks
   for them). With names that exist nowhere else, a clean compile means that every token of the class was renamed and none of another class.
4. The final names go in. clang is asked again: every token must mean what it meant before, which finds locals and parameters that hide the
   new name and globals that the new member hides; then cl again.
A row with a problem is dropped (REJECTED, with the reason) and the others go on. Nothing is guessed: what stays unclear is in the report.

Text: `?old@Class@@` (FUNCTION / TARGET lines, pragmas, config) and `Class::old`, `Class.old`, `Class->old` in comments and config follow the
class. A bare old name in a comment follows the code tokens of its function or class, else those of the file, if they all agree; else it is
listed. A name with an address in it (Func_E3980) is renamed everywhere if all the code that has it means one row. Strings and `// +0x1C` comments stay. Results: build/renamemembers/report.tsv (every token left alone or in doubt), rows.tsv.
Exit code 0 = all rows went in, 1 = some rows were rejected or need a hand, 2 = nothing can be applied.
"""
import argparse
import collections
import concurrent.futures as cf
import csv
import ctypes as C
import functools
import hashlib
import json
import multiprocessing
import os
import pickle
import re
import shutil
import subprocess
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import applynames as A  # noqa: E402

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KINDS = ("member", "method")
CODE_EXT = (".cpp", ".c", ".h", ".hpp", ".inc")
LEX = re.compile(r'(?P<c>//(?:[^\n\\]|\\\r?\n|\\.)*|/\*.*?(?:\*/|\Z))|(?P<s>"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\')|(?P<i>[A-Za-z_]\w*)|(?P<n>\d[\w.]*)', re.S)
DIRECTIVE = re.compile(r"^[ \t]*#[ \t]*(\w+)((?:[^\n\\]|\\\r?\n|\\.)*)", re.M)
DECORATED = re.compile(r"(?<![A-Za-z0-9_$])([A-Za-z_]\w*)@((?:[A-Za-z_]\w*@)+)@")
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*["<]([^">]+)[">]', re.M)
METHOD_HEAD = re.compile(r"^[^\s/#{}][^\n;]*?\b([A-Za-z_]\w*)::~?\w+\s*\(", re.M)
KEYWORDS = set("""asm auto bool break case catch char class const const_cast continue default delete do double dynamic_cast else enum explicit
export extern false float for friend goto if inline int long mutable namespace new operator private protected public register reinterpret_cast
return short signed sizeof static static_cast struct switch template this throw true try typedef typeid typename union unsigned using virtual
void volatile wchar_t while""".split())
WHOLE = re.compile(r"\bB3_(?:WHOLE_PROGRAM|FINAL_DRAFTS)\b")
MVP = re.compile(r"\bB3_MVP\b")
FLOOR = 1.5 * 2 ** 30         # memory that stays free: below it the jobs run one at a time


class _Memory(C.Structure):
    _fields_ = [("size", C.c_uint32), ("load", C.c_uint32), *[(x, C.c_uint64) for x in ("total", "free", "tp", "fp", "tv", "fv", "xv")]]


def free_memory():
    m = _Memory()
    m.size = C.sizeof(m)
    C.windll.kernel32.GlobalMemoryStatusEx(C.byref(m))
    return m.free


def workers(jobs, each):
    """How many jobs of `each` MB fit."""
    return max(1, min(jobs, int((free_memory() - FLOOR) / (each * 2 ** 20))))


def gated(lock, fn, *args):
    if free_memory() < FLOOR:
        with lock:
            return fn(*args)
    return fn(*args)


# ---------------------------------------------------------------- text

class Text:
    """One file: its identifiers by region (read anew each time: kept, they are half a gigabyte), its macros and conditionals."""

    @property
    def code(self):
        return [(m.start(), m[0]) for m in LEX.finditer(self.text) if m.lastgroup == "i"]

    @property
    def comments(self):
        return [(m.start() + k.start(), k[0]) for m in LEX.finditer(self.text) if m.lastgroup == "c" for k in re.finditer(r"(?<![\w$])[A-Za-z_]\w*", m[0])]

    def __init__(self, text):
        self.text = text
        self.defines = []           # (start, end, macro name, start of the body)
        self.conds = []             # one per #if: [(directive start, end of the directive, start of the arm, end of the arm)]
        blank = _blank_comments(text)
        self.asm = [m.span() for m in re.finditer(r"\b_?_asm\s*\{[^}]*\}", blank)] if "asm" in text else []
        stack = []
        for m in DIRECTIVE.finditer(blank):
            d = m[1]
            if d == "define":
                k = re.match(r"\s*(\w+)(\([^)]*\))?", m[2])
                if k:
                    self.defines.append((m.start(), m.end(), k[1], m.start(2) + k.end()))
            elif d in ("if", "ifdef", "ifndef"):
                arms = [[m.start(), m.end(), m.end(), len(text), d]]
                self.conds.append(arms)
                stack.append(arms)
            elif d in ("elif", "else") and stack:
                stack[-1][-1][3] = m.start()
                stack[-1].append([m.start(), m.end(), m.end(), len(text), d])
            elif d == "endif" and stack:
                stack.pop()[-1][3] = m.start()

    def define_at(self, off):
        for s, e, name, body in self.defines:
            if s <= off < e:
                return name, off >= body
        return None

    def arms_at(self, off):
        """((conditional, arm), ..) around an offset."""
        out = []
        for i, arms in enumerate(self.conds):
            for j, a in enumerate(arms):
                if a[2] <= off < a[3]:
                    out.append((i, j))
        return tuple(out)

    def forced(self, choice):
        """The text with the given arms switched on: {conditional: arm}. Every offset stays."""
        out = list(self.text)
        for i, want in choice.items():
            for j, (s, e, _a, _b, d) in enumerate(self.conds[i][:want + 1]):
                if d == "else":
                    continue
                eol = [k for k in range(s, e) if self.text[k] in "\r\n"]
                word = ("#elif " if d == "elif" else "#if ") + ("1" if j == want else "0")
                for k in range(s, e):
                    if k not in eol:
                        out[k] = " "
                if eol:                     # a condition over several lines: the first one holds the new directive
                    for k in eol:
                        out[k - 1] = " "
                out[s:s + len(word)] = word
        return "".join(out)

    def in_asm(self, off):
        a = self.text.rfind("\n", 0, off) + 1
        return bool(re.search(r"\b_?_asm\b", self.text[a:off])) or any(s <= off < e for s, e in self.asm)

    def line(self, off):
        return self.text.count("\n", 0, off) + 1

    def region(self, off):
        """The top-level block around an offset: from behind the last `}` in column 0 to the next one."""
        a = max((m.end() for m in re.finditer(r"^\}[^\n]*", self.text[:off], re.M)), default=0)
        m = re.compile(r"^\}", re.M).search(self.text, off)
        return a, m.end() if m else len(self.text)


def _blank_comments(text):
    def rep(m):
        return re.sub(r"[^\r\n]", " ", m[0]) if m.lastgroup == "c" else m[0]
    return LEX.sub(rep, text)


def read(path):
    with open(path, encoding="latin-1", newline="") as f:
        return f.read()


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="latin-1", newline="") as f:
        f.write(text)


def splice(text, edits):
    """edits: {offset: (old, new)}"""
    out, at = [], 0
    for off in sorted(edits):
        old, new = edits[off]
        assert text[off:off + len(old)] == old, (off, old)
        out += [text[at:off], new]
        at = off + len(old)
    return "".join(out + [text[at:]])


class Tree:
    def __init__(self, root, only_src=False):
        self.root = root
        self.text = {f: A.read(root, f) for f in A.files(root)}
        if only_src:
            self.text = {f: t for f, t in self.text.items() if not f.startswith("port/")}
        self.info = {}
        self._inc, self._closure = {}, {}

    def __getitem__(self, f):
        if f not in self.info:
            self.info[f] = Text(self.text[f])
        return self.info[f]

    def is_code(self, f):
        return f.endswith(CODE_EXT) and f.startswith(("src/", "include/", "harness/", "port/"))

    def includes(self, f):
        if f not in self._inc:
            out, port = [], f.startswith("port/")
            for name in INCLUDE.findall(self.text[f]):
                for d in (os.path.dirname(f), *(("port/include", "port") if port else ()), "include", "harness"):
                    p = os.path.normpath(os.path.join(d, name)).replace("\\", "/")
                    if p in self.text:
                        out.append(p)
                        break
            if port and "PORT_ORIGINAL_TU" in self.text[f] and original_tu(f) in self.text:
                out.append(original_tu(f))
            self._inc[f] = out
        return self._inc[f]

    def closure(self, f):
        if f not in self._closure:
            seen, todo = {f}, [f]
            while todo:
                for x in self.includes(todo.pop()):
                    if x not in seen:
                        seen.add(x)
                        todo.append(x)
            self._closure[f] = seen
        return self._closure[f]

    def units(self):
        return [f for f in self.text if self.is_code(f) and f.endswith((".cpp", ".c")) and not os.path.basename(f).startswith("_variant_")]


def original_tu(f):
    return "src/" + f[len("port/src/"):]


# ---------------------------------------------------------------- libclang

class _Cur(C.Structure):
    _fields_ = [("kind", C.c_int), ("x", C.c_int), ("d", C.c_void_p * 3)]


class _Loc(C.Structure):
    _fields_ = [("p", C.c_void_p * 2), ("i", C.c_uint)]


class _Str(C.Structure):
    _fields_ = [("p", C.c_void_p), ("f", C.c_uint)]


class _Type(C.Structure):
    _fields_ = [("kind", C.c_int), ("d", C.c_void_p * 2)]


class _Unsaved(C.Structure):
    _fields_ = [("name", C.c_char_p), ("text", C.c_char_p), ("size", C.c_ulong)]


FIELD, VAR, PARM, METHOD, BASE, OVERLOADED, THIS = 6, 9, 10, 21, 44, 49, 132
RECORDS = (2, 3, 4, 31, 32)
SCOPES = (1, 22, 23)        # what libclang has no name for, namespace, extern "C"
TRIES = 4
KEEP_GOING = 0x200
MARK = 1000000              # line numbers from here on stand for one token each (Job._mark)


def find_libclang():
    vswhere = r"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
    path = subprocess.run([vswhere, "-latest", "-property", "installationPath"], capture_output=True, text=True).stdout.strip()
    dll = os.environ.get("B3_LIBCLANG") or os.path.join(path, "VC", "Tools", "Llvm", "x64", "bin", "libclang.dll")
    if not os.path.isfile(dll):
        raise SystemExit("libclang.dll not found (Visual Studio's clang component): set B3_LIBCLANG")
    return dll


class Clang:
    def __init__(self, dll):
        lib = C.CDLL(dll)
        P, I, U = C.c_void_p, C.c_int, C.c_uint

        def fn(name, res, *args):
            f = getattr(lib, "clang_" + name)
            f.restype, f.argtypes = res, args
            return f
        self.VISIT = C.CFUNCTYPE(I, _Cur, P)
        self.index = fn("createIndex", P, I, I)(0, 0)
        self._parse = fn("parseTranslationUnit2", I, P, C.c_char_p, C.POINTER(C.c_char_p), I, C.POINTER(_Unsaved), U, U, C.POINTER(P))
        self.dispose = fn("disposeTranslationUnit", None, P)
        self.file = fn("getFile", P, P, C.c_char_p)
        self.at = fn("getLocationForOffset", _Loc, P, P, U)
        self.cursor = fn("getCursor", _Cur, P, _Loc)
        self.referenced = fn("getCursorReferenced", _Cur, _Cur)
        self.parent = fn("getCursorSemanticParent", _Cur, _Cur)
        self._spelling = fn("getCursorSpelling", _Str, _Cur)
        self.unnamed = fn("Cursor_isAnonymous", U, _Cur)
        self.anonymous = fn("Cursor_isAnonymousRecordDecl", U, _Cur)
        self.location = fn("getCursorLocation", _Loc, _Cur)
        self._spell_loc = fn("getSpellingLocation", None, _Loc, C.POINTER(P), C.POINTER(U), C.POINTER(U), C.POINTER(U))
        self._exp_loc = fn("getExpansionLocation", None, _Loc, C.POINTER(P), C.POINTER(U), C.POINTER(U), C.POINTER(U))
        self._file_name = fn("getFileName", _Str, P)
        self._overridden = fn("getOverriddenCursors", None, _Cur, C.POINTER(C.POINTER(_Cur)), C.POINTER(U))
        self._free_over = fn("disposeOverriddenCursors", None, C.POINTER(_Cur))
        self._overload = fn("getOverloadedDecl", _Cur, _Cur, U)
        self._type = fn("getCursorType", _Type, _Cur)
        self._pointee = fn("getPointeeType", _Type, _Type)
        self._decl = fn("getTypeDeclaration", _Cur, _Type)
        self._visit = fn("visitChildren", U, _Cur, self.VISIT, P)
        self.INCLUSION = C.CFUNCTYPE(None, P, P, U, P)
        self._inclusions = fn("getInclusions", None, P, self.INCLUSION, P)
        self._root = fn("getTranslationUnitCursor", _Cur, P)
        self._cstr = fn("getCString", C.c_char_p, _Str)
        self._free = fn("disposeString", None, _Str)
        self._ndiag = fn("getNumDiagnostics", U, P)
        self._diag = fn("getDiagnostic", P, P, U)
        self._severity = fn("getDiagnosticSeverity", I, P)
        self._dtext = fn("getDiagnosticSpelling", _Str, P)
        self._dloc = fn("getDiagnosticLocation", _Loc, P)
        self._ddispose = fn("disposeDiagnostic", None, P)

    def s(self, x):
        r = (self._cstr(x) or b"").decode("latin-1")
        self._free(x)
        return r

    def parse(self, path, args, unsaved=()):
        tu = C.c_void_p()
        argv = (C.c_char_p * len(args))(*[a.encode() for a in args])
        raw = [(p.encode(), t.encode("latin-1")) for p, t in unsaved]
        mem = (_Unsaved * len(raw))(*[_Unsaved(p, t, len(t)) for p, t in raw]) if raw else None
        rc = self._parse(self.index, path.encode(), argv, len(args), mem, len(raw), KEEP_GOING, C.byref(tu))
        return None if rc else tu

    def place(self, loc, expansion=False):
        f, line, col, off = C.c_void_p(), C.c_uint(), C.c_uint(), C.c_uint()
        (self._exp_loc if expansion else self._spell_loc)(loc, C.byref(f), C.byref(line), C.byref(col), C.byref(off))
        return (self.s(self._file_name(f)) if f.value else ""), line.value, off.value

    def errors(self, tu):
        out = []
        for i in range(self._ndiag(tu)):
            d = self._diag(tu, i)
            if self._severity(d) >= 3:
                loc = self._dloc(d)
                out.append((self.s(self._dtext(d)), self.place(loc), self.place(loc, True)))
            self._ddispose(d)
        return out

    def included(self, tu):
        """The files that the unit really reads, itself included."""
        out = set()
        self._inclusions(tu, self.INCLUSION(lambda f, _stack, _n, _data: out.add(self.s(self._file_name(f))) and None), None)
        return out

    def members(self, tu, names):
        """The declarations with one of the names in every class of the unit."""
        out = []

        def visit(c, _data):
            if c.kind in RECORDS or c.kind in SCOPES:
                return 2
            if c.kind in (FIELD, METHOD, VAR):
                c = _Cur.from_buffer_copy(c)
                if self.s(self._spelling(c)) in names and self.scope(c):
                    out.append(c)
            return 1
        self._visit(self._root(tu), self.VISIT(visit), None)
        return out

    def _named_child(self, record, name):
        """The member of an anonymous union / struct, at any depth."""
        found = []

        def visit(c, _data):
            c = _Cur.from_buffer_copy(c)
            if c.kind in (FIELD, METHOD, VAR) and self.s(self._spelling(c)) == name:
                found.append(c)
                return 0
            return 2 if c.kind in RECORDS and self.anonymous(c) else 1
        self._visit(record, self.VISIT(visit), None)
        return found[0] if found else None

    def _child_at(self, record, name, off):
        """The member that is declared at the offset, at any depth."""
        found = []

        def visit(c, _data):
            c = _Cur.from_buffer_copy(c)
            if c.kind in (FIELD, METHOD, VAR) and self.s(self._spelling(c)) == name and self.place(self.location(c))[2] == off:
                found.append(c)
                return 0
            return 2 if c.kind in RECORDS else 1
        self._visit(record, self.VISIT(visit), None)
        return found[0] if found else None

    def _inherited_child(self, record, name):
        got = self._named_child(record, name)
        if got:
            return got
        bases, found = [], []

        def visit(c, _data):
            c = _Cur.from_buffer_copy(c)
            if c.kind == BASE:
                bases.append(self._decl(self._type(c)))
            return 1
        self._visit(record, self.VISIT(visit), None)
        for b in bases:
            got = self._inherited_child(b, name)
            if got:
                found.append(got)
        return found[0] if len(found) == 1 else None

    def resolve(self, tu, fh, off, name):
        """The declaration that the token means, or None."""
        cur = self.cursor(tu, self.at(tu, fh, off))
        if cur.kind == THIS and name != "this":     # an implicit `this` in front of a member of an anonymous union
            return self._inherited_child(self._decl(self._pointee(self._type(cur))), name)
        ref = self.referenced(cur)
        if ref.kind == OVERLOADED:
            ref = self._overload(ref, 0)
        if self.s(self._spelling(ref)) == name and cur.kind not in RECORDS:
            return ref
        if cur.kind in RECORDS:             # `typedef struct X { .. } X;` in an extern "C" block: libclang gives X for all that is in it
            got = self._child_at(cur, name, off)
            if got or self.s(self._spelling(ref)) != name:
                return got
            return ref
        if ref.kind == FIELD:              # reached through an anonymous union: the innermost expression names the union
            rec = self._decl(self._type(ref))
            if rec.kind in RECORDS and self.anonymous(rec):
                return self._named_child(rec, name)
        return None

    def scope(self, cur):
        """`Outer::Inner` of a member, None for anything that no class owns. Anonymous unions do not count."""
        out, p = [], self.parent(cur)
        while p.kind in RECORDS:
            if not self.anonymous(p):
                out.append("(unnamed)" if self.unnamed(p) else self.s(self._spelling(p)))
            p = self.parent(p)
        return "::".join(reversed(out)) or None

    def overridden(self, cur):
        arr, n = C.POINTER(_Cur)(), C.c_uint()
        self._overridden(cur, C.byref(arr), C.byref(n))
        out = [_Cur.from_buffer_copy(arr[i]) for i in range(n.value)]
        if n.value:
            self._free_over(arr)
        return out


_W = {}


def _init(dll, state, lock=None):
    with open(state, "rb") as f:
        _W.update(pickle.load(f))
    _W["clang"], _W["known"], _W["tries"], _W["lock"] = Clang(dll), set(), collections.Counter(), lock or threading.Lock()


def _ask(job):
    return gated(_W["lock"], _ask_now, job)


def _ask_now(job):
    """One unit. job = (unit, {file: forced text} or None, diags) -> (unit, facts, edges, errors); facts = [(file, token, fact)]"""
    unit, forced, diags, skip = job
    if skip and not _W["tokens"].get(unit) and all((f, i) in _W["known"] or _W["tries"][f, i] >= TRIES for f in _W["closure"][unit] for i in range(len(_W["tokens"].get(f, ())))):
        return unit, None, set(), []
    cl, root = _W["clang"], _W["root"]
    full = os.path.join(root, unit).replace("\\", "/")
    tu = cl.parse(full, _W["args"][unit_kind(unit)] + extra_args(root, unit), [(os.path.join(root, f).replace("\\", "/"), t) for f, t in (forced or {}).items()])
    if tu is None:
        return unit, [], set(), [("clang could not parse the file", ("", 0, 0), ("", 0, 0))]
    facts, edges, base = [], set(), os.path.normcase(os.path.abspath(root)) + os.sep

    def rel(p):
        p = os.path.normcase(os.path.abspath(p)) if p else ""
        return p[len(base):].replace("\\", "/") if p.startswith(base) else ""
    read_ = {rel(p) for p in cl.included(tu)}
    for f in _W["closure"][unit]:
        toks = _W["tokens"].get(f)
        if not toks or f.lower() not in read_:      # of a file that an #if left out libclang still gives cursors, of anything
            continue
        fh = cl.file(tu, os.path.join(root, f).replace("\\", "/").encode())
        if not fh:
            continue
        for i, (off, name) in enumerate(toks):
            if not diags and not forced and f != unit and (f, i) in _W["known"]:
                continue
            c = cl.resolve(tu, fh, off, name)
            if c is None:
                _W["tries"][f, i] += 1
                continue
            _W["known"].add((f, i))
            scope = cl.scope(c) if c.kind in (FIELD, VAR, METHOD) else None
            if scope:
                facts.append((f, i, ("method" if c.kind == METHOD else "member", scope)))
                if c.kind == METHOD:
                    edges.update((name, scope, cl.scope(o)) for o in cl.overridden(c))
            else:
                p, line, _off = cl.place(cl.location(c))
                facts.append((f, i, ("local" if c.kind == PARM or cl.parent(c).kind in (8, METHOD, 24, 25, 30) else "other", "%s:%d" % (rel(p) or os.path.basename(p), line))))
    bodies = {} if diags else {(f, off): (i, name) for f in _W["closure"][unit] for i, off, name in _W["bodies"].get(f, ())}
    if bodies:                      # members that a macro declares: the token is in the body of the macro, where no cursor is
        back = {f.lower(): f for f, _off in bodies}
        for c in cl.members(tu, {name for _i, name in bodies.values()}):
            p, _line, off = cl.place(cl.location(c))
            f = back.get(rel(p))
            if (f, off) in bodies:
                i, name = bodies[f, off]
                scope = cl.scope(c)
                facts.append((f, i, ("method" if c.kind == METHOD else "member", scope)))
                if c.kind == METHOD:
                    edges.update((name, scope, cl.scope(o)) for o in cl.overridden(c))
    errs = [(t, (rel(a[0]), a[1], a[2]), (rel(b[0]), b[1], b[2])) for t, a, b in cl.errors(tu)]
    cl.dispose(tu)
    return unit, facts, edges, errs


def unit_kind(unit):
    return "port" if unit.startswith("port/") else "c" if unit.endswith(".c") else "game"


def extra_args(root, unit):
    if unit.startswith("port/src/"):
        return ['-DPORT_ORIGINAL_TU="%s"' % os.path.join(root, original_tu(unit)).replace("\\", "/")]
    return []


def clang_args(root):
    """Compiler arguments per kind of unit: the XDK's headers for the game's code, the PC's for the port."""
    import repo_paths
    inc = ["-I" + os.path.join(root, "include"), "-I" + os.path.join(root, "harness")]
    base = ["--target=i686-pc-windows-msvc", "-fms-compatibility", "-fms-extensions", "-w", "-ferror-limit=0", "-nostdinc"]
    xdk = ["-fms-compatibility-version=13.10", "-D_XBOX", "-DNDEBUG", *inc, "-isystem", repo_paths.sdk("xdk5849", "XDK", "xbox", "include")]
    out = {"game": ["-x", "c++", "-std=c++14", "-Xclang", "-fno-wchar", *base, *xdk], "c": ["-x", "c", *base, *xdk]}
    if os.path.isdir(os.path.join(root, "port")):
        import portbuild as pb
        env, _cl, _clang = pb.find_vs()
        sysinc = [p for p in env["INCLUDE"].split(";") if not os.path.normcase(p).startswith(os.path.normcase(pb.ROOT))]
        deps = os.path.join(repo_paths.ROOT, "build", "port", "deps")
        try:
            dep = pb.dep_flags() if os.path.isdir(deps) else []
        except (Exception, SystemExit):     # the third-party headers are not fetched here: their names stay unknown, the game's do not
            dep = []
        out["port"] = ["-x", "c++", "-std=c++14", "-Xclang", "-fno-wchar", *base, "-fms-compatibility-version=19.40", *[d.replace("/D", "-D") for d in pb.SRC_DEFINES],
                       "-DWIN32_LEAN_AND_MEAN", "-DNOMINMAX", "-I" + os.path.join(root, "port", "include"), "-I" + os.path.join(root, "port"),
                       "-I" + os.path.join(root, "include"), *[d.replace("/I", "-I", 1) for d in dep], *[x for p in sysinc for x in ("-isystem", p)]]
    return out


# ---------------------------------------------------------------- the rename

class Problem(Exception):
    pass


class Job:
    def __init__(self, tree, rows, work, jobs=2, log=print):
        self.tree, self.rows, self.work, self.jobs, self.log = tree, rows, work, jobs, log
        self.dll = find_libclang()
        self.rejected = {}              # row number -> reason
        self.notes = []                 # (what, file, line, name, detail)
        self.facts = collections.defaultdict(set)       # (file, token) -> facts
        self.edges = set()
        self.hand = {}                  # (file, token) -> row number, decided by an error message
        self.names = {r["old"] for r in rows} | {r["new"] for r in rows}
        self.olds = {r["old"] for r in rows}
        self.tokens = {}
        self.decorated = {}
        for f, t in tree.text.items():
            if not tree.is_code(f):
                continue
            if not any(n in t for n in self.names):
                continue
            deco = [m for m in DECORATED.finditer(t)]
            self.decorated[f] = {m.start() for m in deco}
            toks = [(o, n) for o, n in tree[f].code if n in self.names]
            if toks:
                self.tokens[f] = toks
        self.plain = collections.defaultdict(set)       # (file, token) -> units whose plain parse places it
        self.checked = {}               # (unit, defines, edits of its files) -> cl's errors
        self.failing = None             # after the first pass over the unique names: the units with errors
        self.marks = []                 # the token behind each line number from MARK + 1 on
        self.by_unit, self.was_edits = {}, {}           # the last answers about the final names, and the edits they were given for
        self.macro_files = collections.defaultdict(dict)        # macro -> {file: offset of the first #define}
        self.in_macro = {f: ids for f, toks in self.tokens.items() for ids in [[i for i, (o, _n) in enumerate(toks) if tree[f].define_at(o)]] if ids}
        self.classes, self.bodies =A.Classes(), collections.defaultdict(list)          # bodies: the members, one set for each file
        self.first = {}                 # (old, new) -> the first such row: they share the unique name, so a macro or template may serve them all
        for n, r in enumerate(rows):
            self.first.setdefault((r["old"], r["new"]), n)
        for f, t in tree.text.items():
            if tree.is_code(f):
                own = A.Classes()
                own.add(t)
                for c, m in own.members.items():
                    self.classes.members[c] |= m
                    self.bodies[c].append(m)
                for c, b in own.bases.items():
                    self.classes.bases[c] |= b
                if "define" in t:
                    for d in tree[f].defines:
                        self.macro_files[d[2]].setdefault(f, d[0])
        self.kids = collections.defaultdict(set)
        for k, bs in self.classes.bases.items():
            for b in bs:
                self.kids[b].add(k)

    # -- which units

    def closure_up(self, cls, step):
        seen, todo = {cls}, [cls]
        while todo:
            for x in step.get(todo.pop(), ()):
                if x not in seen:
                    seen.add(x)
                    todo.append(x)
        return seen

    def select(self):
        """The units that see an old name and the class (or a class derived from it, for methods)."""
        want = []
        for r in self.rows:
            cls = last(r["scope"])
            family = self.closure_up(cls, self.kids) if r["kind"] == "method" else {cls}
            if r["kind"] == "method":
                for c in self.closure_up(cls, self.classes.bases):
                    family |= self.closure_up(c, self.kids) if r["old"] in self.classes.members.get(c, ()) else set()
            want.append((r["old"], family | ({r["scope"].split("::")[0]})))
        interesting = self.olds | set().union(*[w[1] for w in want]) if want else set()
        words = {f: interesting & {n for _o, n in self.tree[f].code} for f in self.tree.text if self.tree.is_code(f)}
        out = []
        for u in self.tree.units():
            w = set().union(*[words[f] for f in self.tree.closure(u) if f in words])
            if any(old in w and fam & w for old, fam in want):
                out.append(u)
        return out

    def ask(self, root, tokens, jobs, diags=False, skip=False):
        """[(unit, facts, edges, errors)] of the units, by worker processes. With skip, a unit that has none of the names itself is not parsed
        (facts None) once the names in its headers are known, or were not found by TRIES units; cl compiles every unit in any case."""
        if not jobs:
            return []
        state = os.path.join(self.work, "state.pickle")
        with open(state, "wb") as f:
            bodies = {f: [(i, *tokens[f][i]) for i in ids if tokens.get(f)] for f, ids in self.in_macro.items()}
            pickle.dump(dict(root=root, tokens=tokens, bodies=bodies,args=clang_args(root), closure={u: sorted(self.tree.closure(u)) for u, _f in jobs}), f)
        work = [(u, forced, diags, skip) for u, forced in jobs]
        n = workers(self.jobs, 80)
        if len(work) < 4 or n < 2:
            _W.clear()
            _init(self.dll, state)
            return [_ask(w) for w in work]
        with cf.ProcessPoolExecutor(n, initializer=_init, initargs=(self.dll, state, multiprocessing.Lock())) as ex:
            return list(ex.map(_ask, work, chunksize=8))

    # -- 1: what every token means

    def survey(self):
        self.units = self.select()
        t = time.time()
        self.parsed = set()
        order = sorted(self.units, key=lambda u: (u not in self.tokens, u))
        for u, facts, edges, errs in self.ask(self.tree.root, self.tokens, [(u, None) for u in order], skip=True):
            if facts is None:
                continue
            self.parsed.add(u)
            self._take(facts, edges)
            for f, i, _fact in facts:
                self.plain[f, i].add(u)
            for e in errs:
                if e[0].startswith("clang could not") or "file not found" in e[0] and not u.startswith("port/"):
                    self.notes.append(("clang", u, e[1][1], "", e[0]))
        self.log("clang: %d of %d units, %d tokens known, %.0f s" % (len(self.parsed), len(self.units),len(self.facts), time.time() - t))
        seen = {f for u in self.units for f in self.tree.closure(u)}
        jobs = []
        users = collections.defaultdict(list)
        for u in self.units:
            for f in self.tree.closure(u):
                if len(users[f]) < 2:
                    users[f].append(u)
        for f in seen:
            info, left = self.tree[f], []
            for i, (off, name) in enumerate(self.tokens.get(f, ())):
                if name in self.olds and (f, i) not in self.facts and not info.define_at(off) and info.arms_at(off):
                    left.append(info.arms_at(off))
            groups = []
            for arms in dict.fromkeys(left):
                for g in groups:
                    if all(g.get(i, j) == j for i, j in arms):
                        g.update(arms)
                        break
                else:
                    groups.append(dict(arms))
            jobs += [(u, {f: info.forced(g)}) for g in groups for u in users[f]]
        if jobs:
            t = time.time()
            for _u, facts, edges, _errs in self.ask(self.tree.root, self.tokens, jobs):
                self._take([x for x in facts if (x[0], x[1]) not in self.facts], edges)
            self.log("clang: %d parses with other arms of the conditionals, %d tokens known, %.0f s" % (len(jobs), len(self.facts), time.time() - t))

    def _take(self, facts, edges):
        for f, i, fact in facts:
            self.facts[f, i].add(fact)
        self.edges |= edges

    # -- which declaration each row means

    def bind(self):
        """self.key: {(class, old name): row number} of the rows that are not rejected."""
        have = collections.defaultdict(dict)
        for (f, i), facts in self.facts.items():
            name = self.tokens[f][i][1]
            for kind, scope in facts:
                if kind in KINDS:
                    have[name][scope] = kind
        linked = collections.defaultdict(set)
        for name, a, b in self.edges:
            if b:
                linked[name, a].add(b)
                linked[name, b].add(a)
        self.have = have
        while True:
            self.key, before = {}, len(self.rejected)
            for n, r in enumerate(self.rows):
                if n in self.rejected:
                    continue
                try:
                    self._bind_row(n, r, have, linked)
                except Problem as e:
                    self.rejected[n] = str(e)
            for n, r in enumerate(self.rows):
                if n not in self.rejected:
                    try:
                        self._clash(n, r)
                    except Problem as e:
                        self.rejected[n] = str(e)
            if len(self.rejected) == before:
                return

    def _bind_row(self, n, r, have, linked):
        old, new, scope = r["old"], r["new"], r["scope"]
        if not A.IDENT.fullmatch(new) or not A.IDENT.fullmatch(old) or new in KEYWORDS or new == old:
            raise Problem("not a usable name")
        got = [s for s in have[old] if s == scope or s.endswith("::" + scope)]
        if not got:
            up = [c for c in self.closure_up(last(scope), self.classes.bases) if c in {last(s) for s in have[old]}]
            un = [s for s in have[old] if s.startswith(scope + "::")]
            raise Problem("%s does not declare %s%s" % (scope, old, "; it comes from " + ", ".join(up) if up else "; see " + ", ".join(un) if un else ""))
        if scope in got:
            got = [scope]
        if len(got) > 1:
            raise Problem("%s is declared in %s: write the full name of the class" % (old, ", ".join(sorted(got))))
        todo, family = list(got), set(got)
        while todo:
            for x in linked.get((old, todo.pop()), ()):
                if x not in family:
                    family.add(x)
                    todo.append(x)
        for c in family:
            if (c, old) in self.key:
                if self.rows[self.key[c, old]]["new"] == new:       # said twice, for two classes of the family
                    return
                raise Problem("row %d renames the same member" % (self.key[c, old] + 1))
        for c in family:
            self.key[c, old] = n

    def _clash(self, n, r):
        new = r["new"]
        for c in [c for (c, _o), k in self.key.items() if k == n]:
            group = self.closure_up(last(c), self.classes.bases) | self.closure_up(last(c), self.kids)
            for g in sorted(group):
                if last(g) == new:
                    raise Problem("%s is the name of the class" % new)
                known = [s for s in self.have.get(new, ()) if last(s) == g]
                if known and all((s, new) in self.key for s in known):
                    continue
                bodies = self.bodies.get(g, ())
                if g == last(c) and len(bodies) > 1 and not any(r["old"] in b and new in b for b in bodies):
                    continue        # several structs with one name, each in a file of its own; cl sees it if two of them meet
                if known or new in self.classes.members.get(g, ()):
                    raise Problem("%s has a member %s already" % (g, new))
            others = {k for (d, o), k in self.key.items() if k != n and last(d) in group and self.rows[k]["new"] == new}
            if others and not (r["kind"] == "method" and all(self.rows[k]["old"] == r["old"] for k in others)):
                raise Problem("row %d gives the same name in the same class" % (min(others) + 1))
        for f, start in self.macro_files.get(new, {}).items():
            if self._macro_hits(n, f, start):
                raise Problem("%s is a macro in %s" % (new, f))

    def _macro_hits(self, n, f, start):
        """Can a macro with the new name reach the member? Not from a source file that defines it behind its #includes and behind the last use.
        The passes over the final names check it again."""
        if not f.endswith((".cpp", ".c")):
            return True
        if any(m.start() > start for m in INCLUDE.finditer(self.tree.text[f])):
            return True
        if any(f in self.tree.closure(u) for u in self.units if u != f):
            return True
        return any(off > start and self.row_of(f, i) == n for i, (off, _name) in enumerate(self.tokens.get(f, ())))

    # -- edits

    def row_of(self, f, i):
        """Row number, None (stays), or a set of rows (they disagree)."""
        if (f, i) in self.hand:
            n = self.hand[f, i]
            return None if n in self.rejected else n
        name = self.tokens[f][i][1]
        got = {self.key.get((scope, name)) if kind in KINDS else None for kind, scope in self.facts.get((f, i), ())}
        return None if not got else min(got) if self.agree(got) else got.pop() if len(got) == 1 else got

    def agree(self, ns):
        """Do these rows give the same new name (None = a class without a row)?"""
        return None not in ns and len({self.rows[n]["new"] for n in ns}) == 1

    def code_edits(self, naming):
        out = collections.defaultdict(dict)
        for f, toks in self.tokens.items():
            for i, (off, name) in enumerate(toks):
                n = self.row_of(f, i)
                if isinstance(n, set):
                    each = {}           # new name, or "no row" -> the classes
                    for kind, scope in sorted(self.facts[f, i]):
                        k = self.key.get((scope, name)) if kind in KINDS else None
                        each.setdefault("no row" if k is None else self.rows[k]["new"], []).append(scope)
                    text = "; ".join("%s: %s%s" % (k, ", ".join(v[:3]), " and %d more" % (len(v) - 3) if len(v) > 3 else "") for k, v in sorted(each.items()))
                    for k in n - {None}:
                        self.rejected.setdefault(k, "%s:%d stands for different members (%s)" % (f, self.tree[f].line(off), text))
                elif n is not None:
                    out[f][off] = (name, naming(n))
        return out

    def lookup(self, cls, name):
        """The row for a class as an error message or a comment names it: the class or the nearest base that declares the name."""
        cls = re.sub(r"<.*", "", cls.replace("struct ", "").replace("class ", "").strip())
        by_last = {}
        for (c, o), n in self.key.items():
            if o == name:
                by_last.setdefault(last(c), set()).add(n)
        declared = {last(s) for s in self.have.get(name, ())}
        level = [last(cls)]
        seen = set()
        while level:
            for c in level:
                if c in by_last and (len(by_last[c]) == 1 or (cls, name) in self.key):
                    return self.key[cls, name] if (cls, name) in self.key else next(iter(by_last[c]))
                if c in declared:
                    return None
            seen |= set(level)
            level = [b for c in level for b in sorted(self.classes.bases.get(c, ())) if b not in seen]
        return None

    def scratch(self, sub, edits):
        """A copy of the code with the edits, under the work folder."""
        root = os.path.join(self.work, sub)
        if not os.path.isdir(root):
            for f, t in self.tree.text.items():
                if self.tree.is_code(f):
                    write(os.path.join(root, f), t)
            self.written = {}
        for f in set(self.written) | set(edits):
            new = edits.get(f, {})
            if self.written.get(f, {}) != new:
                write(os.path.join(root, f), splice(self.tree.text[f], new))
        self.written = {f: dict(e) for f, e in edits.items()}
        return root

    def affected(self, edits):
        return [u for u in self.units if not self.tree.closure(u).isdisjoint(edits)]

    # -- 2 and 3: the scratch tree with unique names

    def unique(self):
        def temp(n):
            return "zq%dx" % self.first[self.rows[n]["old"], self.rows[n]["new"]]
        self.macros(temp)
        return self.judge("names", temp, "unique names", True)

    def _open(self):
        """Tokens with an old name that no compiler has placed yet, by file."""
        out = collections.defaultdict(list)
        for f, toks in self.tokens.items():
            for i, (off, name) in enumerate(toks):
                if name in self.olds and (f, i) not in self.facts and (f, i) not in self.hand:
                    out[f].append(i)
        return out

    def macros(self, temp):
        for _round in range(12):            # a member behind a renamed member shows up one round later
            open_ = {f: [i for i in v if self.tree[f].define_at(self.tokens[f][i][0])] for f, v in self._open().items()}
            open_ = {f: v for f, v in open_.items() if v}
            units = [u for u in self.units if any(f in open_ for f in self.tree.closure(u))]
            if not units:
                return
            edits = self.code_edits(temp)
            root = self.scratch("names", edits)
            tokens = {f: [] for f in self.tokens}
            back = {f.lower(): f for f in self.tokens}
            found, places = collections.defaultdict(set), {f: {new_offset(self.tokens[f][i][0], edits.get(f, {})): i for i in ids} for f, ids in open_.items()}
            for u, _facts, _edges, errs in self.ask(root, tokens, [(u, None) for u in units], True):
                for text, (f, _line, off), (xf, xline, xoff) in errs:
                    f = back.get(f)
                    m = re.match(r"no member named '(\w+)' in '([^']+)'", text) or re.match(r"use of undeclared identifier '(\w+)'", text)
                    if not m or not f or m[1] not in self.olds:
                        continue
                    i = places.get(f, {}).get(off)
                    if i is None or self.tokens[f][i][1] != m[1]:
                        continue
                    if m.re.groups == 2:
                        cls = m[2]
                    else:
                        cls = method_class(self.tree[back.get(xf, u)].text, xline)
                    found[f, i].add(self.lookup(cls, m[1]) if cls else None)
            new = {k: v for k, v in found.items() if self.agree(v)}
            for (f, i), v in found.items():
                if (f, i) not in new:
                    for n in v - {None}:
                        off, name = self.tokens[f][i]
                        self.rejected.setdefault(n, "%s:%d: %s in a macro belongs to more than one class" % (f, self.tree[f].line(off), name))
            if not new:
                return
            self.hand.update({k: min(v) for k, v in new.items()})
            self.log("macro bodies: %d tokens placed" % len(new))

    def configs(self, u):
        out = [()]
        if u.startswith("src/"):
            t = self.tree.text[u]
            if WHOLE.search(t) or MVP.search(t):
                out.append(("/DB3_WHOLE_PROGRAM", "/DB3_FINAL_DRAFTS"))
            if MVP.search(t):
                out.append(("/DB3_MVP", "/DB3_WHOLE_PROGRAM"))
        return out

    def judge(self, sub, naming, what, repair):
        """cl /Zs over every affected unit; -> errors that remain."""
        t, runs, touched = time.time(), 0, set()
        self.notes = [x for x in self.notes if x[0] != "cl error"]
        for _round in range(12):            # C2065 comes once per function and name
            edits = self.code_edits(naming)
            if repair:
                self._mark(edits)
            root = self.scratch(sub, edits)
            marks = {f: hashlib.sha1(repr(sorted(e.items())).encode()).digest() for f, e in edits.items() if e}
            key = {}
            for u in self.affected(edits):
                if not u.startswith("port/"):
                    seen = tuple(sorted((f, marks[f]) for f in self.tree.closure(u) if f in marks))
                    key.update(((u, c), (u, c, seen)) for c in self.configs(u))
            if repair and self.failing is not None:
                key = {j: k for j, k in key.items() if j in self.failing or not self.tree.closure(j[0]).isdisjoint(touched)}
            runs += self._compile(root, {k: j for j, k in key.items()})
            failed = [(j, self.checked[k]) for j, k in key.items() if self.checked[k]]
            self._compile(self.tree.root, {(*j, ()): j for j, _e in failed})        # what fails without the renames as well says nothing
            bad = []
            for j, errs in failed:
                errs = [e for e in errs if e not in self.checked[(*j, ())]]
                if errs:
                    bad.append((j, errs))
            fixed = 0
            if repair:
                for (u, _c), errs in bad:
                    for f, line, code, msg in errs:
                        fixed += self._repair(u, f, line, code, msg, touched)
            if not fixed:
                break
        self.log("cl, %s: %d compiles, %d units with errors, %.0f s" % (what, runs, len(bad), time.time() - t))
        if repair:                  # a rejected row goes back as a whole, so only what failed is tried again; the final names get every unit
            self.failing = {j for j, _errs in bad}
        left = [(u, *e) for (u, _c), errs in bad for e in errs]
        for u, f, line, code, msg in left:
            if line > MARK:
                line = self.tree[f].line(self.tokens[f][self.marks[line - MARK - 1][1]][0])
            self.notes.append(("cl error", f, line, "", "%s %s (in %s)" % (code, msg, u)))
            for name in re.findall(r"\w+", msg):
                for n in self._blame(name, f, line, msg, repair):
                    self.rejected.setdefault(n, "cl, %s:%d: %s %s" % (f, line, code, msg))
        return left

    def _compile(self, root, jobs):
        """jobs: {key of self.checked: (unit, defines)}; what was compiled with the same text before is not compiled again."""
        todo = [(k, j) for k, j in jobs.items() if k not in self.checked]
        lock = threading.Lock()
        with cf.ThreadPoolExecutor(workers(self.jobs, 40)) as ex:
            for (k, _j), errs in zip(todo, ex.map(lambda x: gated(lock, cl_check, root, *x[1]), todo)):
                self.checked[k] = errs
        return len(todo)

    def _blame(self, name, f, line, msg, repair):
        """The rows that an error about a name can come from: those of the class that the message names, else of the classes in the line, else of
        the method around it; if there is none, all rows with the name."""
        m = re.fullmatch(r"zq(\d+)x", name)
        if m:
            r = self.rows[int(m[1])]
            ns = [n for n, x in enumerate(self.rows) if (x["old"], x["new"]) == (r["old"], r["new"])]
        else:
            ns = [n for n, r in enumerate(self.rows) if name in ((r["old"],) if repair else (r["old"], r["new"]))]
        if len(ns) < 2:
            return ns
        said = re.search(r"'%s' : (?:is not a member of|member function not declared in) '([^']+)'" % name, msg)
        text = self.tree.text.get(f, "")
        lines = text.split("\n", line)
        around = method_class(text, line)
        for names in ([last(re.sub(r"<.*", "", said[1]))] if said else [], A.IDENT.findall(lines[line - 1]) if 0 < line <= len(lines) else [], [around] if around else []):
            family = set()
            for c in names:
                if c in self.classes.members:
                    family |= set().union(*[self.closure_up(b, self.kids) for b in self.closure_up(c, self.classes.bases)])
            some = [n for n in ns if last(self.rows[n]["scope"]) in family]
            if some:
                return some
        return ns

    def _repair(self, u, f, line, code, msg, touched):
        """An error about an old name: its token is renamed if the class and the token are certain."""
        m = re.search(r"'(\w+)' : is not a member of '([^']+)'", msg)
        if m:
            name, cls = m[1], m[2]
        else:
            m = re.search(r"'(\w+)' ?: (?:undeclared identifier|identifier not found)", msg)
            if not m or f not in self.tree.text:
                return 0
            name, cls = m[1], None
        if f not in self.tokens:
            return 0
        info = self.tree[f]
        if line > MARK:
            here = [self.marks[line - MARK - 1][1]]
            if self.tokens[f][here[0]][1] != name:
                return 0
        else:                               # a token without a number of its own: inline asm, an argument of a macro
            given = set(self.marks)
            here = [i for i, (off, w) in enumerate(self.tokens[f]) if w == name and (f, i) not in self.facts and (f, i) not in self.hand and (f, i) not in given]
            here = [i for i in here if info.line(self.tokens[f][i][0]) == line and not info.define_at(self.tokens[f][i][0])]
        if len(here) != 1 or (f, here[0]) in self.hand:
            return 0
        off = self.tokens[f][here[0]][0]
        q = qualifier(info.text, off)
        if cls is None:
            cls = q if q and info.in_asm(off) else method_class(info.text, info.line(off))
        n = self.lookup(cls, name) if cls else None
        if n is None:
            return 0
        self.hand[f, here[0]] = n
        touched.add(f)
        return 1

    def _mark(self, edits):
        """Gives every token that clang did not place a line number of its own, so that cl's errors name it. The rest of the line keeps the
        number, because cl often reads one token more before it complains. A token keeps its number, so that files without a change stay as
        they were."""
        given = {x: k for k, x in enumerate(self.marks, 1)}
        for f, ids in self._open().items():
            info, ends = self.tree[f], {}
            text = info.text
            for i in ids:
                off, name = self.tokens[f][i]
                a, b = text.rfind("\n", 0, off) + 1, text.find("\n", off)
                ln = text[a:b]
                if b < 0 or ln.lstrip().startswith("#") or "/*" in ln or ln.rstrip().endswith("\\") or info.in_asm(off) or info.define_at(off):
                    continue
                if any(c == "offsetof" or c in self.macro_files for c in calls_around(text, off)):      # no directive may stand in there
                    continue
                if (f, i) not in given:
                    self.marks.append((f, i))
                    given[f, i] = len(self.marks)
                edits[f][off] = (name, "\n#line %d\n%s\n#line %d\n" % (MARK + given[f, i], name, MARK + given[f, i]))
                ends[b] = info.line(off) + 1
            for b, line in ends.items():
                edits[f][b] = ("\n", "\n#line %d\n" % line)

    # -- 4: the final names

    def final(self, fast=False):
        """Checks the final names; rows whose new name is hidden or hides something are rejected on the way."""
        for _round in range(20):
            self.bind()
            edits = self.code_edits(lambda n: self.rows[n]["new"])
            before = len(self.rejected)
            root = self.scratch("names", edits)
            tokens = {}
            for f, toks in self.tokens.items():
                e = edits.get(f, {})
                tokens[f] = [(new_offset(off, e), e[off][1] if off in e else name) for off, name in toks]
            t = time.time()
            units = [u for u in self.affected(edits) if u in self.parsed]
            moved = {f for f in set(edits) | set(self.was_edits) if edits.get(f) != self.was_edits.get(f)}
            todo = [u for u in units if u not in self.by_unit or not self.tree.closure(u).isdisjoint(moved)]
            self.by_unit = {u: self.by_unit[u] for u in units if u in self.by_unit}
            for u, facts, _e, _errs in self.ask(root, tokens, [(u, None) for u in todo]):
                self.by_unit[u] = facts
            self.was_edits = {f: dict(e) for f, e in edits.items()}
            seen = collections.defaultdict(set)
            for facts in self.by_unit.values():
                for f, i, fact in facts:
                    seen[f, i].add(fact)
            self.log("clang, final names: %d units, %.0f s" % (len(todo), time.time() - t))
            inside = {f for u in units for f in self.tree.closure(u)}
            for (f, i), was in list(self.facts.items()):
                if f not in inside:
                    continue
                now = seen.get((f, i))
                if now == was or now is not None and now <= was:
                    continue
                if now is None and self.plain.get((f, i), set()).isdisjoint(units):
                    continue                # known only from an arm that the plain parse leaves out, or from a unit that sees no rename
                self._changed(f, i, was, now)
            if len(self.rejected) == before:
                break
        return [] if fast or not edits else self.judge("names", lambda n: self.rows[n]["new"], "final names", False)

    def _changed(self, f, i, was, now):
        off, name = self.tokens[f][i]
        line, n = self.tree[f].line(off), self.row_of(f, i)
        text = "; ".join("%s %s" % x for x in sorted(now)) if now else "nothing"
        if isinstance(n, int):
            self.rejected.setdefault(n, "%s:%d: %s would mean %s there" % (f, line, self.rows[n]["new"], text))
            return
        blame = [k for k, r in enumerate(self.rows) if k not in self.rejected and r["new"] == name]
        for k in blame:
            self.rejected.setdefault(k, "%s:%d: %s there means %s %s and would mean %s" % (f, line, name, *sorted(was)[0], text))
        if not blame:
            self.notes.append(("changed meaning", f, line, name, "%s -> %s" % (sorted(was), text)))

    # -- text around the code

    def text_edits(self, edits):
        """Adds the comments, decorated names and config files to the edits of the code."""
        out = {f: dict(e) for f, e in edits.items()}
        live = {o for (_c, o) in self.key}
        self.said = collections.Counter()
        self.by_address = self._by_address()
        check = A.Renamer([])
        for f, t in self.tree.text.items():
            if not any(o in t for o in live):
                continue
            mine = out.setdefault(f, {})
            taken = set()
            for m in DECORATED.finditer(t):
                if m[1] not in live:
                    continue
                taken.add(m.start())
                cls = "::".join(reversed(m[2].rstrip("@").split("@")))
                n = self.key.get((cls, m[1]))
                if n is not None:
                    new = self.rows[n]["new"]
                    mine[m.start()] = (m[1], new)
                    self.said[n, "decorated"] += 1
                    s = t.rfind("?", 0, m.start() + 1)
                    tok = A.TOKEN.match(t, s) if s >= 0 else None
                    if tok and tok.end() > m.start():
                        k = m.start() - s
                        check._check_repeat(tok[0], tok[0][:k] + new + tok[0][k + len(m[1]):])
            if self.tree.is_code(f):
                info = self.tree[f]
                self._comments(f, [x for x in info.comments if x[1] in live and x[0] not in taken], mine)
                for m in LEX.finditer(t):
                    if m.lastgroup == "s":
                        for k in re.finditer(r"[A-Za-z_]\w*", m[0]):
                            if k[0] in live and m.start() + k.start() not in taken and qualifier(t, m.start() + k.start()):
                                self.notes.append(("string", f, info.line(m.start()), k[0], m[0][:80]))
            else:
                for m in re.finditer(r"(?<![\w$])[A-Za-z_]\w*", t):
                    if m[0] in live and m.start() not in taken:
                        q = qualifier(t, m.start())
                        n = self.lookup(q, m[0]) if q else None
                        if n is None and not A.PATH_AFTER.match(t, m.end()) and t[m.start() - 1:m.start()] not in ("/", "\\"):
                            n = self.by_address.get(m[0])
                        if n is not None:
                            mine[m.start()] = (m[0], self.rows[n]["new"])
                            self.said[n, "config"] += 1
        for s in sorted(check.repeats):
            self.notes.append(("decoration", "", 0, "", "the new name repeats a fragment, compare with the map: " + s[:160]))
        return {f: e for f, e in out.items() if e}

    def _by_address(self):
        """{old name with an address in it: row}, if all the code that has the name means that row: a comment can then mean nothing else."""
        out = collections.defaultdict(set)
        for f, toks in self.tokens.items():
            for i, (_off, name) in enumerate(toks):
                if name in self.olds and A.ADDRESSED.search(name):
                    out[name].add(self.row_of(f, i))
        return {o: min(ns) for o, ns in out.items() if self.agree(ns)}

    def _comments(self, f, words, mine):
        if not words:
            return
        info = self.tree[f]
        code = collections.defaultdict(list)
        for i, (off, name) in enumerate(self.tokens.get(f, ())):
            if name in self.olds:
                code[name].append((off, self.row_of(f, i)))
        for off, name in words:
            q = qualifier(info.text, off)
            known = q and (last(q) in self.classes.bases or last(q) in self.classes.members)
            if name in self.by_address:
                n = None if A.PATH_AFTER.match(info.text, off + len(name)) else self.by_address[name]
            elif known:
                n = self.lookup(q, name)
            elif name.isalpha() and name.islower() and info.text[off - 1:off] != "`":
                self.notes.append(("comment", f, info.line(off), name, "may be a plain word: " + line_of(info.text, off)))
                continue
            else:
                a, b = info.region(off)
                near = {n for o, n in code[name] if a <= o < b} or {n for _o, n in code[name]}
                if len(near) != 1:
                    if near - {None}:
                        self.notes.append(("comment", f, info.line(off), name, "several classes have the name here: " + line_of(info.text, off)))
                    continue
                n = near.pop()
            if isinstance(n, int) and n not in self.rejected:
                mine[off] = (name, self.rows[n]["new"])
                self.said[n, "comments"] += 1

    def leftovers(self):
        """Tokens with an old name that nobody could place, in files that see the class."""
        inside = {f for u in self.units for f in self.tree.closure(u)}
        quals = {o: {last(c) for (c, x) in self.key if x == o} for o in self.olds}
        classes, words = set().union(*quals.values()), {}
        for f, ids in sorted(self._open().items()):
            info = self.tree[f]
            for i in ids:
                off, name = self.tokens[f][i]
                if not quals.get(name):
                    continue
                d = info.define_at(off)
                if d and not d[1]:
                    what = "a macro has the old name (does it stand for the member?)"
                elif d:
                    what = "in macro %s, and no unit complained" % d[0]
                elif f not in inside:
                    for g in self.tree.closure(f):
                        if g not in words:
                            words[g] = classes & {w for _o, w in self.tree[g].code}
                    if not any(quals[name] & words[g] for g in self.tree.closure(f)):
                        continue
                    what = "in no unit that was compiled"
                else:
                    what = "in code that no compiler reads as a member" if info.arms_at(off) else "not known to clang, and cl did not complain"
                self.notes.append(("left", f, info.line(off), name, what + ": " + line_of(info.text, off)))


def last(scope):
    return scope.split("::")[-1]


def new_offset(off, edits):
    return off + sum(len(new) - len(old) for o, (old, new) in edits.items() if o < off)


def line_of(text, off):
    a = text.rfind("\n", 0, off) + 1
    b = text.find("\n", off)
    return text[a:b if b >= 0 else len(text)].strip()[:120]


def qualifier(text, off):
    """`CFoo` of `CFoo::x`, `CFoo.x` and `CFoo->x`, else None."""
    m = re.search(r"([A-Za-z_]\w*(?:::[A-Za-z_]\w*)*)(?:::|\.|->)$", text[max(0, off - 120):off])
    return m[1] if m else None


def calls_around(text, off):
    """The names in front of the open parentheses around an offset, back to the last `;`, `{` or `}`."""
    out, depth, i = [], 0, off - 1
    while i >= 0 and text[i] not in ";{}":
        if text[i] == ")":
            depth += 1
        elif text[i] == "(":
            if depth:
                depth -= 1
            else:
                m = re.search(r"([A-Za-z_]\w*)\s*$", text[max(0, i - 80):i])
                out += [m[1]] if m else []
        i -= 1
    return out


def method_class(text, line):
    """The class of the method around a line: the last `X::f(` that begins in column 0."""
    pos = -1
    for _ in range(line):
        pos = text.find("\n", pos + 1)
        if pos < 0:
            pos = len(text)
            break
    got = None
    for m in METHOD_HEAD.finditer(text, 0, pos):
        got = m
    return got[1] if got else None


ERROR = re.compile(r"^(.*?)\((\d+)\) : (?:fatal )?error (C\d+): (.*)$")


def cl_check(root, unit, defines=()):
    """[(file, line, code, text)] of cl /Zs."""
    import xdk
    r = xdk.run("cl", ["/nologo", "/c", "/Zs", "/W0", "/G6", "/arch:SSE", "/D_XBOX", "/DNDEBUG", *defines, "/I" + os.path.join(root, "include"), "/I" + os.path.join(root, "harness"),
                       os.path.join(root, unit)], capture_output=True, text=True, errors="replace", timeout=200, cwd=root)
    base, out = os.path.normcase(os.path.abspath(root)) + os.sep, []
    for ln in (r.stdout + r.stderr).splitlines():
        m = ERROR.match(ln.strip())
        if m:
            p = os.path.abspath(os.path.join(root, m[1]))
            f = p[len(base):].replace("\\", "/") if os.path.normcase(p).startswith(base) else m[1]
            out.append((f, int(m[2]), m[3], m[4].replace(root, "")))
    if r.returncode and not out:
        out.append((unit, 0, "?", (r.stdout + r.stderr).strip()[-200:]))
    return out


# ---------------------------------------------------------------- main

def load(paths, batch=None):
    rows, rest = [], []
    for p in paths:
        with open(p, encoding="utf-8-sig", newline="") as f:
            for r in csv.DictReader(f):
                if r["kind"] not in A.KINDS:
                    raise SystemExit("%s: unknown kind %r" % (p, r["kind"]))
                if batch is not None and str(r.get("batch") or "") != str(batch):
                    continue
                r = {k: (v or "").strip() for k, v in r.items() if k}
                (rows if r["kind"] in KINDS else rest).append(r)
    return rows, rest


def write_rest(path, rest):
    cols = ["kind", "scope", "old", "new", "address", "evidence", "confidence", "batch", "order_risk"]
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, cols, extrasaction="ignore", lineterminator="\n")
        w.writeheader()
        for r in rest:
            w.writerow({**{c: "" for c in cols}, **r, "batch": r.get("batch") or "1"})


def run(root, rows, work, jobs=2, fast=False, only_src=False, log=print):
    """-> (Job, {file: edits}, what is left: nothing may be written unless it is empty)"""
    shutil.rmtree(os.path.join(work, "names"), ignore_errors=True)
    os.makedirs(work, exist_ok=True)
    job = Job(Tree(root, only_src), rows, work, jobs, log)
    job.survey()
    job.bind()
    for step in (job.unique, lambda: job.final(fast)):
        left = []
        for _round in range(30):
            before = len(job.rejected)
            left = step()
            job.bind()
            if len(job.rejected) == before:
                break
        else:
            left = left or ["the rows did not come to rest"]
        if left:
            break
    edits = job.code_edits(lambda n: rows[n]["new"])
    job.leftovers()
    return job, job.text_edits(edits), left


def digest(text):
    return hashlib.sha1(text.encode("latin-1")).hexdigest()


def write_plan(path, root, job, edits):
    names = sorted({x for r in job.rows for x in (r["old"], r["new"])})
    with open(path, "w", encoding="utf-8") as h:
        json.dump(dict(root=root, names=names, files={f: digest(t) for f, t in job.tree.text.items()},
                       edits={f: [[o, *e[o]] for o in sorted(e)] for f, e in edits.items()}), h)


def apply_plan(path, work, root):
    """Writes the edits of a dry run, all or none of them."""
    if not os.path.isfile(path):
        print("no plan %s: make a dry run first" % path)
        return 2
    with open(path, encoding="utf-8") as h:
        plan = json.load(h)
    if os.path.normcase(plan["root"]) != os.path.normcase(root):
        print("the plan is for %s: nothing written" % plan["root"])
        return 2
    names, texts, moved = set(plan["names"]), {}, [f for f in plan["files"] if not os.path.isfile(os.path.join(root, f))]
    port = any(f.startswith("port/") for f in plan["files"])
    for f in A.files(root):
        t = A.read(root, f)
        if f in plan["edits"]:
            texts[f] = t
        if digest(t) != plan["files"].get(f) and (port or not f.startswith("port/")) and (f in plan["edits"] or not names.isdisjoint(A.IDENT.findall(t))):
            moved.append(f)
    if moved:
        print("changed since the dry run, nothing written: %s" % ", ".join(sorted(moved)[:5]))
        return 2
    stage, done = os.path.join(work, "stage"), []
    shutil.rmtree(stage, ignore_errors=True)
    for f, e in plan["edits"].items():
        write(os.path.join(stage, f), splice(texts[f], {o: (a, b) for o, a, b in e}))
    try:
        for f in plan["edits"]:
            done.append(f)
            shutil.copyfile(os.path.join(stage, f), os.path.join(root, f))
    except BaseException:
        print("%s could not be written: every file gets its old text back" % done[-1])
        for f in reversed(done):
            try:
                if A.read(root, f) != texts[f]:
                    write(os.path.join(root, f), texts[f])
            except OSError as e:
                print("NOT RESTORED: %s (%s)" % (f, e))
        raise
    finally:
        shutil.rmtree(stage, ignore_errors=True)
    os.remove(path)
    print("written: %d files" % len(done))
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("csv", nargs="*")
    ap.add_argument("--root", default=HERE)
    ap.add_argument("--batch")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--apply-plan", action="store_true", help="write what the last dry run found")
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--fast", action="store_true", help="skip cl's second pass (the final names)")
    ap.add_argument("--only-src", action="store_true", help="leave port/ alone")
    ap.add_argument("--rest", help="write the rows of the other kinds there, for applynames.py --batch 1 --csv")
    ap.add_argument("--out")
    ap.add_argument("--keep", action="store_true")
    a = ap.parse_args(argv)
    t0 = time.time()
    root = os.path.abspath(a.root)
    work = os.path.abspath(a.out or os.path.join(root, "build", "renamemembers"))
    plan = os.path.join(work, "plan.json")
    if a.apply_plan:
        return apply_plan(plan, work, root)
    if not a.csv:
        ap.error("no list")
    if os.path.exists(plan):
        os.remove(plan)
    rows, rest = load(a.csv, a.batch)
    if rest:
        print("%d rows of other kinds are for applynames.py%s" % (len(rest), "" if a.rest else " (--rest FILE writes them in its format)"))
        if a.rest:
            write_rest(a.rest, rest)
    if not rows:
        print("no member or method rows")
        return 0
    job, edits, left = run(root, rows, work, a.jobs, a.fast, a.only_src, functools.partial(print, flush=True))
    if not a.keep:
        shutil.rmtree(os.path.join(work, "names"), ignore_errors=True)
    places = collections.Counter()
    for f, toks in job.tokens.items():
        for i in range(len(toks)):
            n = job.row_of(f, i)
            if isinstance(n, int):
                places[n, f.split("/")[0]] += 1
    cols = ("src", "include", "harness", "port", "comments", "decorated", "config")
    with open(os.path.join(work, "rows.tsv"), "w", encoding="utf-8", newline="\n") as h:
        h.write("row\tscope\told\tnew\tclasses\t%s\trejected\n" % "\t".join(cols))
        for n, r in enumerate(rows):
            quals = ",".join(sorted(c for (c, _o), k in job.key.items() if k == n))
            h.write("\t".join(map(str, [n + 1, r["scope"], r["old"], r["new"], quals, *[places[n, c] + job.said[n, c] for c in cols], job.rejected.get(n, "")])) + "\n")
    notes = sorted(set(job.notes))
    with open(os.path.join(work, "report.tsv"), "w", encoding="utf-8", newline="\n") as h:
        h.write("what\tfile\tline\tname\tdetail\n")
        h.writelines("\t".join(str(x).replace("\t", " ").replace("\n", " ") for x in row) + "\n" for row in notes)
    for n in sorted(job.rejected):
        r = rows[n]
        print("REJECTED %s::%s -> %s: %s" % (r["scope"], r["old"], r["new"], job.rejected[n]))
    print("to look at: %s -> %s" % (", ".join("%s %d" % k for k in sorted(collections.Counter(x[0] for x in notes).items())) or "nothing", os.path.join(work, "report.tsv")))
    done = len(rows) - len(job.rejected)
    per = collections.Counter(f.split("/")[0] for f in edits)
    print("%d of %d rows, %d places in %d files (%s), %.0f s" % (done, len(rows), sum(map(len, edits.values())), len(edits), ", ".join("%s %d" % k for k in sorted(per.items())), time.time() - t0))
    if left:
        print("%d errors are left (report.tsv): nothing written" % len(left))
        return 2
    write_plan(plan, root, job, edits)
    if a.apply:
        rc = apply_plan(plan, work, root)
        if rc:
            return rc
    else:
        print("dry run: nothing written (--apply-plan writes these edits)")
    return 1 if job.rejected else 0


if __name__ == "__main__":
    sys.exit(main())
