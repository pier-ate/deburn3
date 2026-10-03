"""Type knowledge for the mutators: a database grepped from headers (classes with their fields, methods and
bases; globals; function return types; typedefs) and a best-effort expression typer.

The typer never invents a type: when it can't tell, it returns None and the mutator that wanted a typed
temporary does something else. Its output is C++03 text (no `auto`), so it suits old compilers too.
Nothing here knows a project or a compiler; it reads C/C++ declarations line by line, without a preprocessor.
"""
import re

from .cparse import (CMP_OPS, OPERAND_KW, PREC, TYPE_KW, binary_flags, decl_parts, is_decl, is_id, is_num, join,
                     lex, match_close, split_top, strip_parens, top_ops, walk)

DECL_LINE = re.compile(r"^\s*(?:(?:extern|static|const|volatile|mutable|unsigned|signed|struct|class)\s+)*"
                       r"((?:unsigned\s+|signed\s+)?[A-Za-z_][\w:]*(?:\s*<[^;>]*>)?)\s*((?:\*\s*)*)\s*(?:const\s+)?"
                       r"([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)\s*(?:;|=[^=]|,)")
FUNC_LINE = re.compile(r"^\s*(?:(?:virtual|static|inline|extern|__forceinline)\s+)*(?:const\s+)?"
                       r"((?:unsigned\s+|signed\s+)?[A-Za-z_]\w*)\s*((?:\*\s*)*)(?:&\s*)?(?:__\w+\s+)?((?:\w+::)*)"
                       r"([A-Za-z_]\w*)\s*\(")
TYPEDEF = re.compile(r"\btypedef\b[^;]*?\b([A-Za-z_]\w*)\s*;|\b(?:struct|class|union|enum)\s+([A-Za-z_]\w*)")
TYPEDEF_ALIAS = re.compile(r"\btypedef\s+(?:const\s+)?(?:struct\s+|class\s+|union\s+)?([A-Za-z_]\w*)\s+([A-Za-z_]\w*)\s*;")
CLASS_HEAD = re.compile(r"\b(?:(typedef)\s+)?(struct|class|union)\s+(?:__declspec\s*\([^)]*\)\s*)?([A-Za-z_]\w*)?\s*"
                        r"(?::([^{;()]*))?\{")
NOT_TYPES = {"return", "else", "delete", "new", "case", "goto", "if", "while", "for", "switch", "typedef", "using",
             "namespace", "public", "private", "protected", "friend", "operator", "template", "do", "sizeof"}
FLOAT_TYPES = {"float", "double", "long double"}
QUALS = ("const", "volatile", "struct", "class", "union", "enum")


def _add(d, key, ty):
    d.setdefault(key, {})
    d[key][ty] = d[key].get(ty, 0) + 1


def _depth0(body):
    """The text of a class body with nested { } blocks (inline methods, nested types) cut out."""
    out, d = [], 0
    for c in body:
        if c == "{":
            d += 1
            if d == 1:
                out.append(";")
        elif c == "}":
            d -= 1
        elif d == 0:
            out.append(c)
    return "".join(out)


def _close(text, i):
    d = 0
    for j in range(i, len(text)):
        if text[j] == "{":
            d += 1
        elif text[j] == "}":
            d -= 1
            if d == 0:
                return j
    return -1


def norm(ty):
    ty = re.sub(r"\s+", " ", ty).strip()
    ty = re.sub(r"\s*\*", " *", ty).replace("* *", "**").replace("* *", "**")
    return ty.strip()


class TypeDB:
    """Declarations grepped from source files: vars (globals and fields by bare name, a fallback), funcs
    (return types by bare name), members/methods per class, class bases, simple typedef aliases."""

    def __init__(self, paths):
        self.vars, self.funcs, self.type_names = {}, {}, set(TYPE_KW)
        self.members, self.methods, self.bases, self.alias = {}, {}, {}, {}
        self.globals = set()        # names declared outside class bodies (variables and functions)
        for p in paths:
            try:
                text = open(p, encoding="utf-8", errors="replace").read()
            except OSError:
                continue
            text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
            text = re.sub(r"//[^\n]*", "", text)
            for m in TYPEDEF.finditer(text):
                self.type_names.add(m.group(1) or m.group(2))
            for m in TYPEDEF_ALIAS.finditer(text):
                if m.group(1) not in TYPE_KW and m.group(1) != m.group(2):
                    self.alias[m.group(2)] = m.group(1)
            spans = []
            for m in CLASS_HEAD.finditer(text):
                end = _close(text, m.end() - 1)
                if end < 0:
                    continue
                spans.append((m.end(), end))
                name = m.group(3)
                if m.group(1):          # typedef struct [Tag] { ... } Name;
                    t = re.match(r"\s*([A-Za-z_]\w*)", text[end + 1:])
                    if t:
                        if name:
                            self.alias[t.group(1)] = name
                        else:
                            name = t.group(1)
                if not name:
                    continue
                self.type_names.add(name)
                if m.group(4):
                    self.bases[name] = [b for b in re.findall(r"[A-Za-z_]\w*", m.group(4))
                                        if b not in ("public", "private", "protected", "virtual")]
                for line in _depth0(text[m.end():end]).splitlines():
                    for part in line.split(";"):
                        self._line(part + ";", name)
            for line in text.splitlines():
                self._line(line, None)
            # globals: the same scan over the text with every class body blanked out (newlines kept)
            outside, last = [], 0
            for a, b in sorted(spans):
                if a < last:
                    continue            # nested in a span already blanked
                outside += [text[last:a], re.sub(r"[^\n]", " ", text[a:b])]
                last = b
            outside.append(text[last:])
            for line in "".join(outside).splitlines():
                m = FUNC_LINE.match(line) or DECL_LINE.match(line)
                if m:
                    self.globals.add(m.group(4) if m.re is FUNC_LINE else m.group(3))
        self.type_names -= OPERAND_KW

    def _line(self, line, cls):
        m = FUNC_LINE.match(line)
        if m and m.group(1) not in NOT_TYPES and m.group(4) not in NOT_TYPES:
            ty = norm(m.group(1) + (" " + "*" * m.group(2).count("*") if "*" in m.group(2) else ""))
            owner = cls or (m.group(3).split("::")[-2] if m.group(3) else None)
            if owner:
                _add(self.methods.setdefault(owner, {}), m.group(4), ty)
            if not cls:
                _add(self.funcs, m.group(4), ty)
            return
        m = DECL_LINE.match(line)
        if m and m.group(1) not in NOT_TYPES and m.group(3) not in NOT_TYPES:
            base = re.sub(r"\s+", " ", m.group(1))
            ty = base + (" " + "*" * m.group(2).count("*") if "*" in m.group(2) else "")
            if m.group(4):
                ty += (" " if "*" not in ty else "") + "*" * m.group(4).count("[")
            ty = norm(ty)
            if line.lstrip().startswith("const ") and "*" not in ty:
                ty = "const " + ty
            if cls:
                _add(self.members.setdefault(cls, {}), m.group(3), ty)
            _add(self.vars, m.group(3), ty)
            self.type_names.add(base.split()[-1].split("::")[-1])

    def class_of(self, ty):
        """The class name of an object or pointer type text (typedef aliases followed), else None."""
        if not ty:
            return None
        words = [w for w in re.findall(r"[A-Za-z_]\w*", ty) if w not in QUALS]
        if not words:
            return None
        c = words[-1]
        for _ in range(8):
            if c in self.members or c in self.methods or c not in self.alias:
                break
            c = self.alias[c]
        return c

    def lookup(self, table, cls, name):
        """{type: count} of `name` in class `cls` or its bases (breadth first), else None."""
        seen, todo = set(), [cls]
        while todo:
            c = todo.pop(0)
            if c is None or c in seen:
                continue
            seen.add(c)
            d = table.get(c, {})
            if name in d:
                return d[name]
            todo += self.bases.get(c, [])
        return None


def sure(d, rng, share=0.75):
    """A type from {type: count}: the dominant one (at least `share` of the votes), else None."""
    if not d:
        return None
    tot = sum(d.values())
    best = max(sorted(d), key=lambda k: d[k])
    return best if d[best] >= share * tot else None


def is_ptr(ty):
    return bool(ty) and ty.rstrip().endswith("*")


def deref(ty):
    """The pointee of a pointer type text, else None."""
    if not is_ptr(ty):
        return None
    t = ty.rstrip()[:-1].strip()
    return t[:-len("const")].strip() if t.endswith(" const") else t


def is_arith(ty):
    if not ty or is_ptr(ty):
        return False
    words = [w for w in ty.split() if w not in ("const", "volatile")]
    return bool(words) and all(w in TYPE_KW and w not in QUALS and w != "void" for w in words)


def local_decls(toks):
    """[(type text, name)] declared by a declaration token list (several declarators, arrays as pointers)."""
    if not is_decl(toks):
        return []
    parts = split_top(toks, ",")
    p = decl_parts(parts[0]) if len(parts) == 1 else None
    if p:
        return [(join(p[0]), p[1])]
    first = parts[0]
    eq = first.index("=") if "=" in first else len(first)
    head = first[:eq]
    if "(" in head:
        return []
    k = head.index("[") if "[" in head else len(head)
    name_i = k - 1
    if name_i < 1 or not is_id(head[name_i]):
        return []
    base = [t for t in head[:name_i] if t != "*"]
    out = [(join(head[:name_i]) + (" *" if "[" in head else ""), head[name_i])]
    for d in parts[1:]:
        d = d[:d.index("=")] if "=" in d else d
        stars = 0
        while d and d[0] == "*":
            stars, d = stars + 1, d[1:]
        if d and is_id(d[0]):
            arr = "[" in d
            out.append((join(base) + (" " + "*" * (stars + arr) if stars + arr else ""), d[0]))
    return [(norm(t), n) for t, n in out]


class Ctx:
    """What the mutators know about the function: parameters, return type, enclosing class, the type
    database, and statements that must never move."""

    def __init__(self, params, ret, types, member_of, fixed=(), local_names=()):
        self.params = params            # [(type, name)]
        self.fixed = [re.compile(p) for p in fixed]
        self.local_names = set(local_names) | {n for _, n in params}
        self.ret = ret
        self.types = types
        self.type_names = types.type_names
        self.member_of = member_of
        self.void = ret.strip() == "void"
        self.boolean = ret.strip() == "bool"

    def is_local(self, name):
        return name in self.local_names or re.match(r"(tmp|c|p)\d+$|\w+_\d+$", name) is not None

    def is_cast(self, toks, o, c):
        inner = toks[o + 1:c]
        if not inner or c + 1 >= len(toks):
            return False
        if not all(t in TYPE_KW or t in ("*", "&", "::") or t in self.type_names for t in inner):
            return False
        nxt = toks[c + 1]
        return is_id(nxt) or is_num(nxt) or nxt in ("(", "*", "&", "-", "!", "~") or nxt.startswith(("'", '"'))

    def local_types(self, root):
        lt = {n: norm(t) for t, n in self.params}
        for s in walk(root):
            for v in ([s.toks] if s.kind == "decl" else [s.init] if s.kind == "for" and s.init else []):
                for t, n in local_decls(v):
                    lt[n] = t
        return lt

    def init_types(self, root):
        """{initialiser tokens: declared type} of every single-declarator local with an initialiser."""
        out = {}
        for s in walk(root):
            for v in ([s.toks] if s.kind == "decl" else [s.init] if s.kind == "for" and s.init else []):
                p = decl_parts(v) if v and is_decl(v) else None
                if p and p[2]:
                    out[tuple(strip_parens(p[2]))] = norm(join(p[0]))
        return out

    def valid(self, ty):
        """A type text made of known type names and keywords only."""
        if not ty or "(" in ty or "<" in ty:
            return False
        return all(w in TYPE_KW or w in self.type_names for w in re.findall(r"[A-Za-z_]\w*", ty))

    def guess(self, toks, root, rng):
        """The C++03 type text of an expression, or None when it isn't known well enough."""
        toks = strip_parens(list(toks))
        reuse = self.init_types(root).get(tuple(toks))
        if reuse:
            return reuse                # the declaration text of a local initialised from the same expression
        try:
            ty = self._guess(toks, self.local_types(root), rng)
        except (IndexError, ValueError, KeyError, RecursionError):
            return None
        if not ty:
            return None
        ty = norm(ty)
        if ty.startswith("const ") and not is_ptr(ty):
            ty = ty[len("const "):]      # a copy needn't be const
        return ty if self.valid(ty) and ty != "void" else None

    # -- the typer ---------------------------------------------------------------------------------

    def member(self, objty, name, rng):
        """Type of field `name` of an object of type objty (None = unknown); const objects give const fields."""
        db = self.types
        cls = db.class_of(objty)
        d = db.lookup(db.members, cls, name) if cls else None
        if d is None and (cls is None or cls not in db.members):
            d = db.vars.get(name)            # unknown class: the bare-name fallback
        ty = sure(d, rng)
        if ty and objty and re.match(r"\s*const\b", objty) and not is_ptr(ty) and not ty.startswith("const "):
            ty = "const " + ty
        return ty

    def method(self, objty, name, rng):
        db = self.types
        cls = db.class_of(objty)
        d = db.lookup(db.methods, cls, name) if cls else None
        return sure(d if d is not None else db.funcs.get(name), rng)

    def _name(self, t, lt, rng):
        if t in lt:
            return lt[t]
        if self.member_of:
            d = self.types.lookup(self.types.members, self.member_of, t)
            if d:
                return sure(d, rng)
        return sure(self.types.vars.get(t), rng)

    def _guess(self, toks, lt, rng):
        if not toks:
            return None
        if len(toks) == 1:
            t = toks[0]
            if is_num(t):
                if not t.lower().startswith("0x") and ("." in t or "e" in t.lower()):
                    return "float" if t[-1] in "fF" else "double"
                return "unsigned" if "u" in t.lower().lstrip("0x") else "int"
            if t.startswith("'"):
                return "char"
            if t.startswith('"'):
                return "const char *"
            if t in ("true", "false"):
                return "bool"
            if t == "this":
                return self.member_of + " *" if self.member_of else None
            return self._name(t, lt, rng)
        if toks[0] == "(":
            c = match_close(toks, 0)
            # a cast binds tighter than any binary operator: it is the type when no operator follows
            if self.is_cast(toks, 0, c) and not top_ops(toks[c + 1:], binary_flags(toks[c + 1:], self), PREC):
                return join(toks[1:c])
        flags = binary_flags(toks, self)
        if "?" in toks:
            q = toks.index("?")
            d, k = 0, q + 1
            while k < len(toks) and not (d == 0 and toks[k] == ":"):
                d += toks[k] in ("(", "[") and 1 or 0
                d -= toks[k] in (")", "]") and 1 or 0
                k += 1
            return self._guess(toks[q + 1:k], lt, rng) or self._guess(toks[k + 1:], lt, rng)
        ops = top_ops(toks, flags, PREC)
        if ops:
            low = min(ops, key=lambda i: (PREC[toks[i]], -i))
            op = toks[low]
            if op in CMP_OPS or op in ("&&", "||"):
                return "bool"
            a = self._guess(toks[:low], lt, rng)
            b = self._guess(toks[low + 1:], lt, rng)
            if op in ("+", "-"):
                if is_ptr(a) and is_ptr(b):
                    return "int" if op == "-" else None
                if is_ptr(a):
                    return a
                if is_ptr(b):
                    return b if op == "+" else None
            if op in ("<<", ">>"):
                return a if is_arith(a) else None
            for f in ("double", "float"):
                if f in (a, b):
                    return f
            if is_arith(a) and is_arith(b):
                return "unsigned" if "unsigned" in (a or "") + (b or "") else "int"
            return None
        t0 = toks[0]
        if t0 == "&":
            inner = self._guess(toks[1:], lt, rng)
            return inner + " *" if inner else None
        if t0 == "*":
            return deref(self._guess(toks[1:], lt, rng))
        if t0 == "!":
            return "bool"
        if t0 in ("-", "~", "+", "++", "--"):
            return self._guess(toks[1:], lt, rng)
        if t0 == "sizeof":
            return "unsigned"
        if toks[-1] in ("++", "--"):
            return self._guess(toks[:-1], lt, rng)
        if t0 in ("static_cast", "reinterpret_cast", "const_cast") and toks[1] == "<":
            return join(toks[2:toks.index(">")])
        # a postfix chain
        i = 1
        last = t0
        if t0 in self.type_names and len(toks) > 1 and toks[1] == "(":
            return t0                       # functional cast T(x)
        objty = None                       # type of the object a method call would be on
        ty = None if (len(toks) > 1 and toks[1] in ("(", "::")) else self._guess(toks[:1], lt, rng)
        while i + 1 < len(toks) and toks[i] == "::":
            scope, last = toks[i - 1], toks[i + 1]
            ty = self.member(scope, last, rng)
            objty = scope
            i += 2
        if i < len(toks) and toks[i] == "(" and objty is None and self.member_of and t0 not in lt:
            objty = self.member_of          # a bare call inside a member function
        while i < len(toks):
            t = toks[i]
            if t in ("->", ".") and i + 1 < len(toks):
                if ty is None:
                    return None
                objty = deref(ty) if t == "->" else ty
                if objty is None:
                    return None
                last = toks[i + 1]
                ty = None if (i + 2 < len(toks) and toks[i + 2] == "(") else self.member(objty, last, rng)
                i += 2
            elif t == "[":
                ty = deref(ty)
                if ty is None:
                    return None
                i = match_close(toks, i) + 1
            elif t == "(":
                ty = self.method(objty, last, rng) if objty else sure(self.types.funcs.get(last), rng)
                if ty is None:
                    return None
                objty = None
                i = match_close(toks, i) + 1
            else:
                return None
        return ty
