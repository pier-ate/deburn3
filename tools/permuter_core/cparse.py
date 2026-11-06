"""C/C++ token lexer, light statement tree, renderer and expression helpers (no full parser)."""
import re

# ------------------------------------------------------------------------------------------------
# Lexer

TOKEN_RE = re.compile(r"""
 (?P<ws>[ \t\r\n]+)
|(?P<comment>//[^\n]*|/\*.*?\*/)
|(?P<asm>_?_asm\s*\{.*?\}|_?_asm\b[^\n{]*)
|(?P<pp>\#[^\n]*)
|(?P<str>L?"(?:\\.|[^"\\\n])*")
|(?P<chr>L?'(?:\\.|[^'\\\n])*')
|(?P<num>0[xX][0-9a-fA-F]+(?:[uU]?[iI]64|[uUlL]*)|(?:\d+\.\d*|\.\d+)(?:[eE][+-]?\d+)?[fFlL]?|\d+(?:[uU]?[iI]64|(?:[eE][+-]?\d+)?[fFuUlL]*))
|(?P<id>[A-Za-z_]\w*)
|(?P<op>>>=|<<=|\.\.\.|::|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||\+=|-=|\*=|/=|%=|&=|\|=|\^=|[{}()\[\];,.?:~!%^&*+\-=/<>|])
""", re.S | re.X)

ID_RE = re.compile(r"[A-Za-z_]\w*(?:<[^<>]*>)?$")     # (with a template-id merged by merge_template_ids)
NUM_RE = re.compile(r"(?:0[xX][0-9a-fA-F]+|\d|\.\d)")
TYPE_KW = {"int", "unsigned", "signed", "char", "short", "long", "float", "double", "bool", "void", "__int64",
           "const", "volatile", "struct", "class", "enum", "wchar_t"}
STMT_KW = {"if", "else", "while", "for", "do", "switch", "case", "default", "return", "break", "continue", "goto",
           "sizeof", "new", "delete", "typedef", "static", "extern", "register", "inline", "operator", "template",
           "typename", "public", "private", "protected", "virtual", "this", "true", "false", "NULL"}
OPERAND_KW = {"this", "true", "false", "NULL"}
ASSIGN_OPS = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}
PREC = {"*": 13, "/": 13, "%": 13, "+": 12, "-": 12, "<<": 11, ">>": 11, "<": 10, ">": 10, "<=": 10, ">=": 10,
        "==": 9, "!=": 9, "&": 8, "^": 7, "|": 6, "&&": 5, "||": 4}
CMP_OPS = {"<", ">", "<=", ">=", "==", "!="}
INV_CMP = {"<": ">=", ">=": "<", ">": "<=", "<=": ">", "==": "!=", "!=": "=="}
MIRROR_CMP = {"<": ">", ">": "<", "<=": ">=", ">=": "<=", "==": "==", "!=": "!="}
INT_TYPES = ["int", "unsigned", "unsigned int", "char", "unsigned char", "signed char", "bool", "short",
             "unsigned short", "long", "unsigned long"]
CAST_TYPES = ["int", "unsigned", "unsigned char", "char", "short", "unsigned short", "float", "bool"]


def lex(text):
    out = []
    for m in TOKEN_RE.finditer(text):
        k = m.lastgroup
        if k in ("ws", "comment"):
            continue
        out.append(m.group())
    return merge_template_ids(out)


_TARG = {"*", "&", "::", ",", "const", "unsigned", "signed"}


def merge_template_ids(toks):
    """`At < char > ( 0x13A8 )` -> `At<char> ( 0x13A8 )`: a template-id followed by `(` or `::` becomes one opaque
    token, so no mutator reads its angle brackets as comparisons (cmp_rewrite/commute/cast_toggle turned
    `At<SLobbyGameParams>(0x131C)` into `(SLobbyGameParams > &At) > (0x131C)`: hundreds of build failures per run
    in frontend/online, which uses Field/At accessors). Only plain type arguments (identifiers, *, &, ::, const,
    unsigned/signed, commas, numbers) qualify; a real `a < b > (c)` comparison chain doesn't occur in this code."""
    out, i, n = [], 0, len(toks)
    while i < n:
        t = toks[i]
        if ID_RE.match(t) and t not in STMT_KW and i + 1 < n and toks[i + 1] == "<":
            j = i + 2
            while j < n and j - i < 12 and (ID_RE.match(toks[j]) or toks[j] in _TARG or NUM_RE.match(toks[j])):
                j += 1
            if j < n and j > i + 2 and toks[j] == ">" and j + 1 < n and toks[j + 1] in ("(", "::"):
                arg = " ".join(toks[i + 2:j]).replace(" *", "*").replace(" &", "&").replace(" , ", ", ")
                out.append(f"{t}<{arg}>")
                i = j + 1
                continue
        out.append(t)
        i += 1
    return out


def is_id(t):
    return bool(ID_RE.match(t))


def is_num(t):
    return bool(NUM_RE.match(t))


def is_special(t):
    return t.startswith("#") or t.startswith("__asm") or t.startswith("_asm")


def match_close(toks, i):
    """Index of the bracket closing toks[i] ('(', '[' or '{'), or len(toks)-1 if unbalanced."""
    pairs = {"(": ")", "[": "]", "{": "}"}
    o, c = toks[i], pairs[toks[i]]
    d = 0
    for j in range(i, len(toks)):
        if toks[j] == o:
            d += 1
        elif toks[j] == c:
            d -= 1
            if d == 0:
                return j
    return len(toks) - 1


def match_open(toks, j):
    pairs = {")": "(", "]": "[", "}": "{"}
    c, o = toks[j], pairs[toks[j]]
    d = 0
    for i in range(j, -1, -1):
        if toks[i] == c:
            d += 1
        elif toks[i] == o:
            d -= 1
            if d == 0:
                return i
    return 0


def join(toks):
    """Tokens back to text. Every pair of adjacent tokens either keeps a space or is a pair that can't fuse."""
    out = []
    prev = None
    tight = False           # previous token was a prefix (unary) operator
    for t in toks:
        if prev is not None:
            sp = True
            if t in (")", "]", ";", ",", ".", "->", "::") or prev in ("(", "[", ".", "->", "::", "~"):
                sp = False
            elif t in ("(", "[") and (is_id(prev) and prev not in STMT_KW or prev in (")", "]")):
                sp = False
            elif t in ("++", "--") and (is_id(prev) or prev in (")", "]")):
                sp = False
            elif prev == "!" and t != "=":
                sp = False
            elif tight and not (t[:1] in "+-&" and t[:1] == prev):
                sp = False
            if prev in ("++", "--") and is_id(t):
                sp = False
            out.append(" " if sp else "")
        operand_before = prev is not None and (is_id(prev) and (prev not in STMT_KW or prev in OPERAND_KW)
                                               or is_num(prev) or prev in (")", "]") or prev[:1] in "'\"")
        tight = t in ("*", "&", "-", "+") and not operand_before
        out.append(t)
        prev = t
    return "".join(out)


def join_decl(toks):
    """A declaration: `T *name = init` rather than `T * name = init`."""
    eq = toks.index("=") if "=" in toks else len(toks)
    head = join(toks[:eq])
    head = re.sub(r" ([*&]+) (?=[A-Za-z_])", r" \1", head)
    head = re.sub(r"(?<=[*&]) ([*&])", r"\1", head)
    return head + (" " + join(toks[eq:]) if eq < len(toks) else "")


# ------------------------------------------------------------------------------------------------
# Statement tree


class S:
    """kind: block(stmts) if(cond,body,els) while(cond,body) do(body,cond) for(init,cond,inc,body) switch(cond,body)
    expr(toks) decl(toks) return(toks) break continue goto(toks) label(toks) pp(toks) asm(toks) empty"""
    __slots__ = ("kind", "toks", "cond", "body", "els", "init", "inc", "stmts", "nb")

    def __init__(self, kind, **kw):
        self.kind = kind
        self.nb = False         # block made from a single unbraced statement (only render(nb=True) honours it)
        self.toks = kw.get("toks")
        self.cond = kw.get("cond")
        self.body = kw.get("body")
        self.els = kw.get("els")
        self.init = kw.get("init")
        self.inc = kw.get("inc")
        self.stmts = kw.get("stmts")


def block(stmts):
    return S("block", stmts=stmts)


def as_block(s):
    return s if s.kind == "block" else block([s])


def arm(s):
    """as_block for an if/else/loop body; remembers that the source had no braces (the tidy pass restores that)."""
    b = as_block(s)
    if s.kind != "block":
        b.nb = True
    return b


class ParseError(Exception):
    pass


def split_top(toks, sep):
    parts, cur, d = [], [], 0
    for t in toks:
        if t in ("(", "[", "{"):
            d += 1
        elif t in (")", "]", "}"):
            d -= 1
        if t == sep and d == 0:
            parts.append(cur)
            cur = []
        else:
            cur.append(t)
    parts.append(cur)
    return parts


DECL_HEAD = re.compile(r"^(?:(?:const|volatile|static|register|unsigned|signed|struct|class|enum) )*"
                       r"(?:(?:unsigned|signed|int|char|short|long|float|double|bool|void|__int64|wchar_t) ?)+"
                       r"|^(?:(?:const|volatile|static|register|struct|class|enum) )*[A-Za-z_]\w*(?: :: [A-Za-z_]\w*)*"
                       r"(?: <[^;]*?>)?(?: const)? ")


def is_decl(toks):
    """A declaration statement: type words, optional stars, a name, then = ; [ , or ("""
    if not toks or not is_id(toks[0]) or toks[0] in STMT_KW and toks[0] not in ("static", "register"):
        return False
    i = 0
    n = len(toks)
    while i < n and toks[i] in ("const", "volatile", "static", "register", "struct", "class", "enum"):
        i += 1
    if i < n and toks[i] in TYPE_KW:
        while i < n and toks[i] in TYPE_KW:
            i += 1
    elif i < n and is_id(toks[i]) and toks[i] not in STMT_KW:
        i += 1
        while i + 1 < n and toks[i] == "::" and is_id(toks[i + 1]):
            i += 2
        if i < n and toks[i] == "<":
            d = 0
            while i < n:
                d += toks[i] == "<"
                d -= toks[i] == ">"
                i += 1
                if d == 0:
                    break
    else:
        return False
    while i < n and toks[i] in ("*", "&", "const", "volatile"):
        i += 1
    if i >= n or not is_id(toks[i]) or toks[i] in STMT_KW:
        return False
    return i + 1 >= n or toks[i + 1] in ("=", "[", ",", "(", ";")


def decl_parts(toks):
    """(type tokens, name, init tokens or None) for a single-declarator declaration, else None."""
    if not is_decl(toks) or len(split_top(toks, ",")) > 1 and "(" not in toks[:3]:
        return None
    eq = next((k for k, t in enumerate(toks) if t == "="), None)
    head = toks[:eq] if eq is not None else toks
    if "[" in head or "(" in head:
        return None
    name = head[-1]
    return head[:-1], name, (toks[eq + 1:] if eq is not None else None)


def parse_stmts(toks, i, end):
    out = []
    while i < end:
        s, i = parse_stmt(toks, i, end)
        out.append(s)
    return out


def until_semi(toks, i, end):
    d = 0
    j = i
    while j < end:
        t = toks[j]
        if t in ("(", "[", "{"):
            d += 1
        elif t in (")", "]", "}"):
            d -= 1
        elif t == ";" and d == 0:
            return j
        j += 1
    raise ParseError("missing ;")


def paren_after(toks, i, end):
    if i >= end or toks[i] != "(":
        raise ParseError(f"expected ( at {toks[i:i + 3]}")
    j = match_close(toks, i)
    return toks[i + 1:j], j + 1


def parse_stmt(toks, i, end):
    t = toks[i]
    if t.startswith("#"):
        return S("pp", toks=[t]), i + 1
    if t.startswith("__asm") or t.startswith("_asm"):
        return S("asm", toks=[t]), i + 1
    if t == "{":
        j = match_close(toks, i)
        return block(parse_stmts(toks, i + 1, j)), j + 1
    if t == ";":
        return S("empty"), i + 1
    if t == "if":
        cond, i = paren_after(toks, i + 1, end)
        body, i = parse_stmt(toks, i, end)
        els = None
        if i < end and toks[i] == "else":
            els, i = parse_stmt(toks, i + 1, end)
            if els.kind != "if":
                els = arm(els)
        return S("if", cond=cond, body=arm(body), els=els), i
    if t == "while":
        cond, i = paren_after(toks, i + 1, end)
        body, i = parse_stmt(toks, i, end)
        return S("while", cond=cond, body=arm(body)), i
    if t == "do":
        body, i = parse_stmt(toks, i + 1, end)
        if toks[i] != "while":
            raise ParseError("do without while")
        cond, i = paren_after(toks, i + 1, end)
        return S("do", body=as_block(body), cond=cond), i + 1
    if t == "for":
        inner, i = paren_after(toks, i + 1, end)
        parts = split_top(inner, ";")
        if len(parts) != 3:
            raise ParseError("for header")
        body, i = parse_stmt(toks, i, end)
        return S("for", init=parts[0], cond=parts[1], inc=parts[2], body=arm(body)), i
    if t == "switch":
        cond, i = paren_after(toks, i + 1, end)
        body, i = parse_stmt(toks, i, end)
        return S("switch", cond=cond, body=as_block(body)), i
    if t == "case":
        j = i + 1
        while j < end and toks[j] != ":":
            j += 1
        return S("label", toks=toks[i:j + 1]), j + 1
    if t == "default" and i + 1 < end and toks[i + 1] == ":":
        return S("label", toks=toks[i:i + 2]), i + 2
    if is_id(t) and t not in STMT_KW and i + 1 < end and toks[i + 1] == ":":
        return S("label", toks=toks[i:i + 2]), i + 2
    if t in ("break", "continue"):
        return S(t), until_semi(toks, i, end) + 1
    if t == "return":
        j = until_semi(toks, i, end)
        return S("return", toks=toks[i + 1:j]), j + 1
    if t == "goto":
        j = until_semi(toks, i, end)
        return S("goto", toks=toks[i + 1:j]), j + 1
    j = until_semi(toks, i, end)
    body = toks[i:j]
    return S("decl" if is_decl(body) else "expr", toks=body), j + 1


def render(s, ind):
    pad = "    " * ind
    k = s.kind
    if k == "block":
        return [pad + "{"] + render_list(s.stmts, ind + 1) + [pad + "}"]
    if k == "if":
        lines = [pad + f"if ({join(s.cond)}) {{"] + render_list(s.body.stmts, ind + 1)
        e = s.els
        while e is not None:
            if e.kind == "if":
                lines.append(pad + f"}} else if ({join(e.cond)}) {{")
                lines += render_list(e.body.stmts, ind + 1)
                e = e.els
            else:
                lines.append(pad + "} else {")
                lines += render_list(e.stmts, ind + 1)
                e = None
        return lines + [pad + "}"]
    if k == "while":
        return [pad + f"while ({join(s.cond)}) {{"] + render_list(s.body.stmts, ind + 1) + [pad + "}"]
    if k == "do":
        return [pad + "do {"] + render_list(s.body.stmts, ind + 1) + [pad + f"}} while ({join(s.cond)});"]
    if k == "for":
        hdr = "; ".join([join_decl(s.init) if is_decl(s.init) else join(s.init), join(s.cond), join(s.inc)]).rstrip()
        return [pad + f"for ({hdr}) {{"] + render_list(s.body.stmts, ind + 1) + [pad + "}"]
    if k == "switch":
        return [pad + f"switch ({join(s.cond)}) {{"] + render_list(s.body.stmts, ind + 1) + [pad + "}"]
    if k == "label":
        # `case X:` rather than join()'s `case X :` (tidy1104)
        txt = join(s.toks[:-1]) + ":" if len(s.toks) > 1 and s.toks[-1] == ":" else join(s.toks)
        return ["    " * max(ind - 1, 0) + txt]
    if k in ("pp", "asm"):
        return [s.toks[0] if k == "pp" else pad + s.toks[0]]
    if k == "empty":
        return [pad + ";"]
    if k in ("break", "continue"):
        return [pad + k + ";"]
    if k == "return":
        return [pad + ("return " + join(s.toks) if s.toks else "return") + ";"]
    if k == "goto":
        return [pad + "goto " + join(s.toks) + ";"]
    if k == "decl":
        return [pad + join_decl(s.toks) + ";"]
    return [pad + join(s.toks) + ";"]


def render_list(stmts, ind):
    out = []
    for s in stmts:
        out += render(s, ind)
    return out


def render_body(root, nb=False):
    """The body text. nb=True keeps the braces off arms that had none in the source (S.nb) where that is safe."""
    if nb:
        return "{\n" + "\n".join(render_nb_list(root.stmts, 1)) + "\n}"
    return "{\n" + "\n".join(render_list(root.stmts, 1)) + "\n}"


def open_if(s):
    """True if s ends in an `if` without `else` (so a following `else` would bind to it)."""
    if s.kind == "if":
        if s.els is None:
            return True
        if s.els.kind == "if":
            return open_if(s.els)
        return nb_ok(s.els, False) and open_if(s.els.stmts[0])
    if s.kind in ("while", "for"):
        return nb_ok(s.body, False) and open_if(s.body.stmts[0])
    return False


def nb_ok(blk, has_else):
    """May this arm be written without braces? Only when the source had none, it holds one simple statement and
    no dangling `else` could capture it."""
    if not blk.nb or len(blk.stmts) != 1:
        return False
    x = blk.stmts[0]
    if x.kind in ("decl", "label", "pp", "asm", "block", "empty", "do", "switch"):
        return False
    return not (has_else and open_if(x))


def render_nb_list(stmts, ind):
    out = []
    for s in stmts:
        out += render_nb(s, ind)
    return out


def render_nb(s, ind):
    pad = "    " * ind
    k = s.kind
    if k == "block":
        return [pad + "{"] + render_nb_list(s.stmts, ind + 1) + [pad + "}"]
    if k in ("if", "while", "for"):
        if k == "if":
            arms = [(f"if ({join(s.cond)})", s.body, s.els is not None)]
            e = s.els
            while e is not None:
                if e.kind == "if":
                    arms.append((f"else if ({join(e.cond)})", e.body, e.els is not None))
                    e = e.els
                else:
                    arms.append(("else", e, False))
                    e = None
        elif k == "while":
            arms = [(f"while ({join(s.cond)})", s.body, False)]
        else:
            hdr = "; ".join([join_decl(s.init) if is_decl(s.init) else join(s.init), join(s.cond),
                             join(s.inc)]).rstrip()
            arms = [(f"for ({hdr})", s.body, False)]
        lines = []
        for h, blk, has_else in arms:
            joined = bool(lines) and h.startswith("else") and lines[-1] == pad + "}"
            if nb_ok(blk, has_else):
                if joined:
                    lines[-1] = pad + "} " + h
                else:
                    lines.append(pad + h)
                lines += render_nb_list(blk.stmts, ind + 1)
            else:
                if joined:
                    lines[-1] = pad + "} " + h + " {"
                else:
                    lines.append(pad + h + " {")
                lines += render_nb_list(blk.stmts, ind + 1)
                lines.append(pad + "}")
        return lines
    if k == "do":
        return [pad + "do {"] + render_nb_list(s.body.stmts, ind + 1) + [pad + f"}} while ({join(s.cond)});"]
    if k == "switch":
        return [pad + f"switch ({join(s.cond)}) {{"] + render_nb_list(s.body.stmts, ind + 1) + [pad + "}"]
    return render(s, ind)


def walk(s):
    """Every statement in the subtree, parents first."""
    yield s
    if s.kind == "block":
        for c in s.stmts:
            yield from walk(c)
    else:
        for c in (s.body, s.els):
            if c is not None:
                yield from walk(c)


def all_tokens(s):
    out = []
    for x in walk(s):
        for attr in ("toks", "cond", "init", "inc"):
            v = getattr(x, attr)
            if v:
                out += v
        if x.kind == "return":
            out.append("return")
        elif x.kind in ("break", "continue", "goto"):
            out.append(x.kind)
    return out


def block_lists(root):
    """(block statement, its stmts list) for every block in the tree."""
    return [(s, s.stmts) for s in walk(root) if s.kind == "block"]


class InitSlot:
    """The initialiser of a declaration seen as an expression slot: `slot.e` reads and writes only the tokens
    after `=`, so expression mutators never touch the declaration head (`T *x` is not a multiplication)."""
    __slots__ = ("s", "attr", "n")

    def __init__(self, s, attr, n):
        self.s, self.attr, self.n = s, attr, n

    @property
    def e(self):
        return getattr(self.s, self.attr)[self.n:]

    @e.setter
    def e(self, v):
        setattr(self.s, self.attr, getattr(self.s, self.attr)[:self.n] + list(v))


def init_slot(s, attr):
    """An InitSlot for a single-declarator declaration with an initialiser, else None."""
    v = getattr(s, attr)
    p = decl_parts(v)
    if not p or p[2] is None or not p[2] or p[2][0] == "{":
        return None
    return InitSlot(s, attr, len(v) - len(p[2]))


def expr_slots(root, kinds=("expr", "decl", "return", "if", "while", "do", "for", "switch")):
    """(holder, attribute) pairs holding an expression token list. Declarations (also a for-init that
    declares) expose only their initialiser, as (InitSlot, "e")."""
    out = []
    for s in walk(root):
        if s.kind not in kinds:
            continue
        if s.kind in ("expr", "return") and s.toks:
            out.append((s, "toks"))
        elif s.kind == "decl" and s.toks:
            sl = init_slot(s, "toks")
            if sl:
                out.append((sl, "e"))
        elif s.kind in ("if", "while", "do", "switch"):
            out.append((s, "cond"))
        elif s.kind == "for":
            for a in ("init", "cond", "inc"):
                v = getattr(s, a)
                if not v:
                    continue
                if a == "init" and is_decl(v):
                    sl = init_slot(s, a)
                    if sl:
                        out.append((sl, "e"))
                else:
                    out.append((s, a))
    return out


# ------------------------------------------------------------------------------------------------
# Expression helpers


def binary_flags(toks, ctx):
    """For each token: True if it is a binary operator here."""
    n = len(toks)
    flags = [False] * n
    prev_end = False
    in_cast = set()         # the type tokens of a cast: `(T * const *)` holds no operators
    for o, t in enumerate(toks):
        if t == "(" and "*" in toks[o + 1:o + 12]:
            c = match_close(toks, o)
            if c > o and ctx.is_cast(toks, o, c):
                in_cast.update(range(o + 1, c))
    for i, t in enumerate(toks):
        if i in in_cast:
            prev_end = False
            continue
        if t in ("*", "&", "-", "+"):
            flags[i] = prev_end
            prev_end = False
        elif t in ("++", "--"):
            pass  # postfix keeps prev_end, prefix leaves it False
        elif t in PREC or t in ASSIGN_OPS or t in ("?", ":", ","):
            flags[i] = t in PREC
            prev_end = False
        elif t == ")":
            o = match_open(toks, i)
            prev_end = not ctx.is_cast(toks, o, i)
        elif t == "]":
            prev_end = True
        elif t in ("(", "[", "{", "!", "~", ";", "::", ".", "->"):
            prev_end = False if t != "::" else prev_end
        elif is_id(t):
            prev_end = t not in STMT_KW or t in OPERAND_KW
        else:
            prev_end = True
    return flags


STOP_LEFT = {"?", ":", ",", ";", "return", "case"} | ASSIGN_OPS
STOP_RIGHT = {"?", ":", ",", ";"} | ASSIGN_OPS


def operand_span(toks, k, flags, side):
    """Span [a, b) of the operand on `side` ('l' or 'r') of the binary operator at k."""
    p = PREC[toks[k]]
    if side == "l":
        j = k - 1
        d = 0
        while j >= 0:
            t = toks[j]
            if t in (")", "]"):
                d += 1
            elif t in ("(", "["):
                if d == 0:
                    break
                d -= 1
            elif d == 0 and (t in STOP_LEFT or (flags[j] and PREC[t] < p)):
                break
            j -= 1
        return j + 1, k
    j = k + 1
    d = 0
    n = len(toks)
    while j < n:
        t = toks[j]
        if t in ("(", "["):
            d += 1
        elif t in (")", "]"):
            if d == 0:
                break
            d -= 1
        elif d == 0 and (t in STOP_RIGHT or (flags[j] and PREC[t] <= p)):
            break
        j += 1
    return k + 1, j


def strip_parens(toks):
    while len(toks) >= 2 and toks[0] == "(" and match_close(toks, 0) == len(toks) - 1:
        toks = toks[1:-1]
    return toks


def needs_paren(toks, ctx):
    if len(toks) <= 1:
        return False
    if toks[0] == "(" and match_close(toks, 0) == len(toks) - 1:
        return False
    flags = binary_flags(toks, ctx)
    d = 0
    for i, t in enumerate(toks):
        if t in ("(", "["):
            d += 1
        elif t in (")", "]"):
            d -= 1
        elif d == 0 and (flags[i] or t in ASSIGN_OPS or t in ("?", ",")):
            return True
    return False


def paren(toks, ctx):
    return ["("] + toks + [")"] if needs_paren(toks, ctx) else list(toks)


def postfix_paren(toks, ctx):
    """paren() for the base of a postfix operator ([ ], ->, ., call): a prefix operator or cast binds looser than
    those, so `(char *)&g` + [5] must become `((char *)&g)[5]` (unparenthesised it indexes g: 637 build failures of
    access_simplify in one permuter run, frontend/online 0x9EE60)."""
    if len(toks) > 1 and (toks[0] in ("*", "&", "!", "-", "+", "~", "++", "--", "sizeof", "new", "delete")
                          or (toks[0] == "(" and match_close(toks, 0) != len(toks) - 1)):
        return ["("] + list(toks) + [")"]
    return paren(toks, ctx)


def top_ops(toks, flags, ops):
    d = 0
    out = []
    for i, t in enumerate(toks):
        if t in ("(", "[", "{"):
            d += 1
        elif t in (")", "]", "}"):
            d -= 1
        elif d == 0 and flags[i] and t in ops:
            out.append(i)
    return out


def negate(toks, ctx, rng=None):
    toks = strip_parens(list(toks))
    flags = binary_flags(toks, ctx)
    logic = top_ops(toks, flags, {"&&", "||"})
    if logic and rng is not None and rng.random() < 0.5:
        # De Morgan over the lowest-precedence logical operator
        op = "||" if any(toks[i] == "||" for i in logic) else "&&"
        parts, cur, d = [], [], 0
        for i, t in enumerate(toks):
            if t in ("(", "["):
                d += 1
            elif t in (")", "]"):
                d -= 1
            if d == 0 and t == op and flags[i]:
                parts.append(cur)
                cur = []
            else:
                cur.append(t)
        parts.append(cur)
        other = "&&" if op == "||" else "||"
        out = []
        for p in parts:
            if out:
                out.append(other)
            out += paren(negate(p, ctx, rng), ctx)
        return out
    if not logic and not any(t in ("?",) for t in toks):
        cmps = top_ops(toks, flags, CMP_OPS)
        if len(cmps) == 1:
            k = cmps[0]
            return toks[:k] + [INV_CMP[toks[k]]] + toks[k + 1:]
    if toks and toks[0] == "!" and not needs_paren(toks[1:], ctx):
        return strip_parens(toks[1:])
    return ["!"] + paren(toks, ctx)


def chains(toks, ctx):
    """Postfix-expression spans (s, e): ident (::ident)* then (-> id | . id | [..] | (..))*; every prefix
    of a chain is reported too. Type names, keywords and member names are not chain starts."""
    res = []
    n = len(toks)
    for i, t in enumerate(toks):
        if not is_id(t) or (t in STMT_KW and t != "this") or t in TYPE_KW or t in ctx.type_names:
            continue
        if i > 0 and toks[i - 1] in (".", "->", "::"):
            continue
        j = i + 1
        while j + 1 < n and toks[j] == "::" and is_id(toks[j + 1]):
            j += 2
        ends = [j]
        while j < n:
            if toks[j] in ("->", ".") and j + 1 < n and is_id(toks[j + 1]):
                j += 2
            elif toks[j] in ("[", "("):
                j = match_close(toks, j) + 1
            else:
                break
            ends.append(j)
        res += [(i, e) for e in ends]
    return res


def is_lvalue_use(toks, s, e):
    """The span is written, incremented or has its address taken."""
    if e < len(toks) and (toks[e] in ASSIGN_OPS or toks[e] in ("++", "--")):
        return True
    if s > 0 and toks[s - 1] in ("++", "--"):
        return True
    if s > 0 and toks[s - 1] == "&" and (s < 2 or not (is_id(toks[s - 2]) or toks[s - 2] in (")", "]"))):
        return True
    return False


def has_call(toks, ctx):
    for i in range(len(toks) - 1):
        if toks[i + 1] == "(" and (is_id(toks[i]) and toks[i] not in STMT_KW and toks[i] not in TYPE_KW
                                   and toks[i] not in ctx.type_names or toks[i] in (")", "]")):
            return True
    return False


def replace_seq(toks, pat, rep, start=0):
    """Replace every whole-chain occurrence of pat in toks (not preceded by . -> ::)."""
    out = list(toks[:start])
    i = start
    n, m = len(toks), len(pat)
    cnt = 0
    while i < n:
        if toks[i:i + m] == pat and not (i > 0 and toks[i - 1] in (".", "->", "::")) and \
                not (m == 1 and i + 1 < n and toks[i + 1] == "::"):
            out += rep
            i += m
            cnt += 1
        else:
            out.append(toks[i])
            i += 1
    return out, cnt


def ident_uses(toks, name):
    return sum(1 for i, t in enumerate(toks) if t == name and not (i > 0 and toks[i - 1] in (".", "->", "::")))


def subst_ident(s, name, rep):
    """Replace identifier `name` by token list rep in every expression of the subtree."""
    for x in walk(s):
        for attr in ("toks", "cond", "init", "inc"):
            v = getattr(x, attr)
            if v and name in v:
                setattr(x, attr, replace_seq(v, [name], rep)[0])

