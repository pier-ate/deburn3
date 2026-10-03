"""Type guesses for temporaries and the weighted source mutators."""
import copy
import re

from .cparse import *  # noqa: F401,F403

# ------------------------------------------------------------------------------------------------
# Type knowledge (for temporaries): fields, globals and function return types grepped from the headers


DECL_LINE = re.compile(r"^\s*(?:(?:extern|static|const|volatile|mutable|unsigned|signed|struct|class)\s+)*"
                       r"((?:unsigned\s+|signed\s+)?[A-Za-z_][\w:]*(?:\s*<[^;>]*>)?)\s*((?:\*\s*)*)\s*(?:const\s+)?"
                       r"([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)\s*(?:;|=[^=]|,)")
FUNC_LINE = re.compile(r"^\s*(?:(?:virtual|static|inline|extern|__forceinline)\s+)*(?:const\s+)?"
                       r"((?:unsigned\s+|signed\s+)?[A-Za-z_]\w*)\s*((?:\*\s*)*)(?:&\s*)?(?:__\w+\s+)?(?:\w+::)*"
                       r"([A-Za-z_]\w*)\s*\(")
TYPEDEF = re.compile(r"\btypedef\b[^;]*?\b([A-Za-z_]\w*)\s*;|\b(?:struct|class|union|enum)\s+([A-Za-z_]\w*)")
NOT_TYPES = {"return", "else", "delete", "new", "case", "goto", "if", "while", "for", "switch", "typedef", "using",
             "namespace", "public", "private", "protected", "friend", "operator", "template", "do", "sizeof"}


class TypeDB:
    def __init__(self, paths):
        self.vars, self.funcs, self.type_names = {}, {}, set(TYPE_KW)
        for p in paths:
            try:
                text = open(p, encoding="utf-8", errors="replace").read()
            except OSError:
                continue
            text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
            for m in TYPEDEF.finditer(text):
                self.type_names.add(m.group(1) or m.group(2))
            for line in text.splitlines():
                line = line.split("//")[0]
                m = DECL_LINE.match(line)
                if m and m.group(1) not in NOT_TYPES and m.group(3) not in NOT_TYPES:
                    base = re.sub(r"\s+", " ", m.group(1))
                    ty = base + (" " + "*" * m.group(2).count("*") if "*" in m.group(2) else "")
                    ty += (" " if "*" not in ty else "") + "*" * m.group(4).count("[") if m.group(4) else ""
                    self.vars.setdefault(m.group(3), {}).setdefault(ty.replace("  ", " ").strip(), 0)
                    self.vars[m.group(3)][ty.replace("  ", " ").strip()] += 1
                    self.type_names.add(base.split()[-1].split("::")[-1])
                m = FUNC_LINE.match(line)
                if m and m.group(1) not in NOT_TYPES and m.group(3) not in NOT_TYPES:
                    ty = m.group(1) + (" " + "*" * m.group(2).count("*") if "*" in m.group(2) else "")
                    self.funcs.setdefault(m.group(3), {}).setdefault(ty, 0)
                    self.funcs[m.group(3)][ty] += 1
        self.type_names -= OPERAND_KW


def pick(d, rng):
    if not d:
        return None
    items = sorted(d.items())
    return rng.choices([k for k, _ in items], [v for _, v in items])[0]


def deref(ty):
    ty = ty.strip()
    if ty.endswith("*"):
        return ty[:-1].strip()
    return "int"


class Ctx:
    """What the mutators know about the function: parameters, return type, the type database."""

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
        lt = {n: t for t, n in self.params}
        for s in walk(root):
            for v in ([s.toks] if s.kind == "decl" else [s.init] if s.kind == "for" and s.init else []):
                p = decl_parts(v)
                if p:
                    lt[p[1]] = join(p[0])
        return lt

    def guess(self, toks, root, rng):
        toks = strip_parens(list(toks))
        lt = self.local_types(root)
        try:
            return self._guess(toks, lt, rng) or "int"
        except Exception:
            return "int"

    def _guess(self, toks, lt, rng):
        if not toks:
            return None
        if len(toks) == 1:
            t = toks[0]
            if is_num(t):
                return "float" if ("." in t or t[-1] in "fF") and not t.startswith("0x") else "int"
            if t.startswith("'"):
                return "int"
            if t.startswith('"'):
                return "const char *"
            if t in ("true", "false"):
                return "bool"
            if t in lt:
                return lt[t]
            return pick(self.types.vars.get(t), rng)
        if toks[0] == "(" and self.is_cast(toks, 0, match_close(toks, 0)):
            return join(toks[1:match_close(toks, 0)])
        flags = binary_flags(toks, self)
        if "?" in toks:
            q = toks.index("?")
            return self._guess(toks[q + 1:q + 2], lt, rng)
        ops = top_ops(toks, flags, PREC)
        if ops:
            low = min(ops, key=lambda i: (PREC[toks[i]], -i))
            if toks[low] in CMP_OPS or toks[low] in ("&&", "||"):
                return "bool"
            return self._guess(toks[:low], lt, rng)
        if toks[0] == "&":
            inner = self._guess(toks[1:], lt, rng)
            return inner + (" *" if not inner.endswith("*") else "*") if inner else None
        if toks[0] == "*":
            return deref(self._guess(toks[1:], lt, rng) or "int *")
        if toks[0] in ("!",):
            return "bool"
        if toks[0] in ("-", "~"):
            return self._guess(toks[1:], lt, rng)
        # a postfix chain
        i = 1
        ty = self._guess(toks[:1], lt, rng) if toks[0] != "this" else (self.member_of + " *")
        last = toks[0]
        while i + 1 < len(toks) and toks[i] == "::":
            last = toks[i + 1]
            ty = pick(self.types.vars.get(last), rng)
            i += 2
        while i < len(toks):
            t = toks[i]
            if t in ("->", ".") and i + 1 < len(toks):
                last = toks[i + 1]
                ty = pick(self.types.vars.get(last), rng)
                i += 2
            elif t == "[":
                ty = deref(ty or "int *")
                i = match_close(toks, i) + 1
            elif t == "(":
                ty = pick(self.types.funcs.get(last), rng)
                i = match_close(toks, i) + 1
            else:
                break
        return ty


def type_tokens(ty):
    return lex(ty)


def fresh(root, ctx, base="tmp"):
    used = set(all_tokens(root)) | {n for _, n in ctx.params}
    k = 0
    while f"{base}{k}" in used:
        k += 1
    return f"{base}{k}"


# ------------------------------------------------------------------------------------------------
# Statement properties


def stmt_flags(s, ctx):
    """(identifiers read, identifiers written, fields written, has call, writes memory) of a statement subtree."""
    reads, writes, fields = set(), set(), set()
    call = memw = False
    for x in walk(s):
        for attr in ("toks", "cond", "init", "inc"):
            v = getattr(x, attr)
            if not v:
                continue
            if x.kind == "decl" and attr == "toks" or (x.kind == "for" and attr == "init" and is_decl(v)):
                p = decl_parts(v)
                if p:
                    writes.add(p[1])
            call |= has_call(v, ctx)
            reads |= {t for t in v if is_id(t)}
            for k, t in enumerate(v):
                if t in ASSIGN_OPS or t in ("++", "--"):
                    # find the lvalue chain: token run to the left (or right for prefix ++)
                    j = k - 1 if t not in ("++", "--") or (k > 0 and (is_id(v[k - 1]) or v[k - 1] in (")", "]"))) else k + 1
                    if 0 <= j < len(v):
                        if v[j] == "]":
                            j = match_open(v, j) - 1
                        if 0 <= j < len(v) and is_id(v[j]):
                            writes.add(v[j])
                            if j > 0 and v[j - 1] in (".", "->"):
                                fields.add(v[j])
                                memw = True
                            elif not ctx.is_local(v[j]):
                                memw = True
    return reads, writes, fields, call, memw




def control_flow(s):
    return any(x.kind in ("return", "break", "continue", "goto", "label", "pp", "asm") for x in walk(s))


def fixed(s, ctx):
    """A statement that must stay where it is (project patterns, e.g. calling-convention pin macros)."""
    if s.kind != "expr" or not s.toks:
        return False
    text = join(s.toks)
    return any(p.match(text) for p in ctx.fixed)


def movable(s, ctx):
    return s.kind in ("expr", "decl", "if", "for", "while", "do", "switch") and not fixed(s, ctx) and not control_flow(s)


def independent(a, b, ctx):
    ra, wa, fa, ca, ma = stmt_flags(a, ctx)
    rb, wb, fb, cb, mb = stmt_flags(b, ctx)
    if wa & rb or wb & ra:
        return False
    if (ca and (cb or mb or fb)) or (cb and (ma or fa)):
        return False
    if ma and mb and (fa & fb or not fa or not fb):
        return False
    if (fa & rb) or (fb & ra):
        return False
    return True


# ------------------------------------------------------------------------------------------------
# Mutators: each takes (root, ctx, rng), changes root in place and returns True if it changed something.

MUTATORS = {}


def mutator(weight):
    def deco(f):
        MUTATORS[f.__name__] = [f, weight]
        return f
    return deco


def pick_list(root, rng, minlen=1):
    lists = [(b, l) for b, l in block_lists(root) if len(l) >= minlen]
    return rng.choice(lists) if lists else (None, None)


@mutator(10)
def swap_adjacent(root, ctx, rng):
    """Swap two adjacent independent statements."""
    _, L = pick_list(root, rng, 2)
    if not L:
        return False
    cand = [i for i in range(len(L) - 1) if movable(L[i], ctx) and movable(L[i + 1], ctx)]
    rng.shuffle(cand)
    for i in cand:
        a, b = L[i], L[i + 1]
        if a.kind == "decl" and (p := decl_parts(a.toks)) and p[1] in all_tokens(b):
            continue
        if independent(a, b, ctx) or rng.random() < 0.15:
            L[i], L[i + 1] = b, a
            return True
    return False


@mutator(5)
def move_stmt(root, ctx, rng):
    """Move a statement 2-4 places up or down past independent statements."""
    _, L = pick_list(root, rng, 3)
    if not L:
        return False
    i = rng.randrange(len(L))
    if not movable(L[i], ctx):
        return False
    dist = rng.randint(2, 4) * rng.choice((-1, 1))
    j = max(0, min(len(L) - 1, i + dist))
    if j == i:
        return False
    lo, hi = min(i, j), max(i, j)
    s = L[i]
    names = set()
    if s.kind == "decl" and (p := decl_parts(s.toks)):
        names.add(p[1])
    for k in range(lo, hi + 1):
        if k == i:
            continue
        o = L[k]
        if not movable(o, ctx) or names & set(all_tokens(o)):
            return False
        if o.kind == "decl" and (p := decl_parts(o.toks)) and p[1] in all_tokens(s):
            return False
        if not independent(s, o, ctx) and rng.random() > 0.15:
            return False
    L.insert(j, L.pop(i))
    return True


@mutator(4)
def reorder_decls(root, ctx, rng):
    """Move a local declaration to the top of its block, just before its first use, or among the other declarations."""
    _, L = pick_list(root, rng, 2)
    if not L:
        return False
    decls = [i for i, s in enumerate(L) if s.kind == "decl" and decl_parts(s.toks)]
    if not decls:
        return False
    i = rng.choice(decls)
    name = decl_parts(L[i].toks)[1]
    first_use = next((k for k in range(i + 1, len(L)) if name in all_tokens(L[k])), len(L))
    deps = set(t for t in L[i].toks if is_id(t)) - {name}
    lo = i
    while lo > 0 and movable(L[lo - 1], ctx) and not (L[lo - 1].kind == "decl" and (p := decl_parts(L[lo - 1].toks)) and p[1] in deps) \
            and not (stmt_flags(L[lo - 1], ctx)[1] & deps) and not fixed(L[lo - 1], ctx):
        lo -= 1
    targets = [k for k in {lo, first_use - 1, rng.randint(lo, max(lo, first_use - 1))} if k != i and lo <= k <= first_use - 1]
    if not targets:
        return False
    L.insert(rng.choice(targets), L.pop(i))
    return True


def stmt_expr_slots(L):
    """(index in block, statement, attr, start offset) for statements whose expressions can take a temporary
    declared just before them."""
    out = []
    for i, s in enumerate(L):
        if s.kind in ("expr", "return") and s.toks:
            out.append((i, s, "toks", 0))
        elif s.kind == "decl":
            p = decl_parts(s.toks)
            if p and p[2]:
                out.append((i, s, "toks", s.toks.index("=") + 1))
        elif s.kind in ("if", "switch"):
            out.append((i, s, "cond", 0))
    return out


def sub_candidates(toks, start, ctx):
    """Subexpressions that can be pulled into a temporary: chains that aren't written, callee names or the
    whole lvalue; binary operands; parenthesised groups."""
    flags = binary_flags(toks, ctx)
    out = []
    for s, e in chains(toks, ctx):
        if s < start or e - s < 1:
            continue
        if e < len(toks) and toks[e] == "(":
            continue
        if is_lvalue_use(toks, s, e):
            continue
        if e - s == 1 and (toks[s] in OPERAND_KW and toks[s] != "this" or toks[s] == "this"):
            continue
        out.append((s, e))
    for k in range(start, len(toks)):
        if flags[k] and toks[k] in PREC and toks[k] not in ("&&", "||"):
            for side in "lr":
                a, b = operand_span(toks, k, flags, side)
                if a >= start and b - a >= 2:
                    out.append((a, b))
    return out


@mutator(8)
def introduce_temp(root, ctx, rng):
    """Pull a subexpression (member read, call result, operand) into a new local just before its statement."""
    _, L = pick_list(root, rng)
    if not L:
        return False
    slots = stmt_expr_slots(L)
    if not slots:
        return False
    i, s, attr, start = rng.choice(slots)
    toks = getattr(s, attr)
    cands = sub_candidates(toks, start, ctx)
    if not cands:
        return False
    a, b = rng.choice(cands)
    sub = toks[a:b]
    ty = ctx.guess(sub, root, rng)
    if rng.random() < 0.08:
        ty = rng.choice(["int", "unsigned", "float", "char *", "void *"])
    name = fresh(root, ctx)
    setattr(s, attr, toks[:a] + [name] + toks[b:])
    L.insert(i, S("decl", toks=type_tokens(ty) + [name, "="] + sub))
    return True


@mutator(6)
def inline_local(root, ctx, rng):
    """Remove a local `T x = E;` that is never written again, using E at each use (re-read instead of caching)."""
    _, L = pick_list(root, rng)
    if not L:
        return False
    cands = []
    for i, s in enumerate(L):
        if s.kind == "decl" and (p := decl_parts(s.toks)) and p[2] and "{" not in p[2] and "static" not in p[0]:
            cands.append((i, p))
    if not cands:
        return False
    i, (ty, name, init) = rng.choice(cands)
    rest = L[i + 1:]
    uses = 0
    for r in rest:
        for x in walk(r):
            for attr in ("toks", "cond", "init", "inc"):
                v = getattr(x, attr)
                if not v:
                    continue
                for k, t in enumerate(v):
                    if t == name and not (k > 0 and v[k - 1] in (".", "->", "::")):
                        if is_lvalue_use(v, k, k + 1):
                            return False
                        uses += 1
    if uses == 0 or (uses > 1 and has_call(init, ctx) and rng.random() < 0.8):
        return False
    rep = paren(init, ctx)
    if "*" in "".join(ty) and rng.random() < 0.3:
        rep = ["("] + ["("] + ty + [")"] + paren(init, ctx) + [")"]
    for r in rest:
        subst_ident(r, name, rep)
    del L[i]
    return True


@mutator(6)
def cache_member(root, ctx, rng):
    """Read a repeated member/global/array expression once into a local and use the local afterwards."""
    _, L = pick_list(root, rng)
    if not L:
        return False
    counts = {}
    writes = set()
    for st in L:
        for x in walk(st):
            for attr in ("toks", "cond", "init", "inc"):
                v = getattr(x, attr)
                if not v:
                    continue
                for s, e in chains(v, ctx):
                    key = tuple(v[s:e])
                    if is_lvalue_use(v, s, e):
                        writes.add(key)
                    elif e - s >= 1 and not (e < len(v) and v[e] == "("):
                        counts[key] = counts.get(key, 0) + 1
    lt = ctx.local_types(root)
    cands = [k for k, c in counts.items() if c >= 2 and k not in writes and not (len(k) == 1 and k[0] in lt)
             and k[0] not in OPERAND_KW and not any(t in ("++", "--", "=") for t in k)
             and not (len(k) == 1 and k[0] in ctx.types.funcs)]
    if not cands:
        return False
    key = list(rng.choice(cands))
    first = next(i for i, st in enumerate(L) if any(all_tokens(st)[j:j + len(key)] == key for j in range(len(all_tokens(st)))))
    stop = len(L) if rng.random() < 0.7 else rng.randint(first + 1, len(L))
    name = fresh(root, ctx, "c")
    ty = ctx.guess(key, root, rng)
    changed = 0
    for st in L[first:stop]:
        for x in walk(st):
            for attr in ("toks", "cond", "init", "inc"):
                v = getattr(x, attr)
                if v:
                    nv, n = replace_seq(v, key, [name])
                    if n:
                        setattr(x, attr, nv)
                        changed += n
    if not changed:
        return False
    L.insert(first, S("decl", toks=type_tokens(ty) + [name, "="] + key))
    return True


@mutator(6)
def flip_if(root, ctx, rng):
    """if (c) A else B  ->  if (!c) B else A."""
    ifs = [s for s in walk(root) if s.kind == "if" and s.els is not None]
    if not ifs:
        return False
    s = rng.choice(ifs)
    s.cond = negate(s.cond, ctx, rng)
    s.body, s.els = as_block(s.els), s.body
    return True


def is_ret(s, val=None):
    if s.kind == "block" and len(s.stmts) == 1:
        s = s.stmts[0]
    return s.kind == "return" and (val is None or s.toks == [val])


@mutator(4)
def bool_return(root, ctx, rng):
    """`if (c) return true; return false;` <-> `return c;` <-> `return c ? true : false;`."""
    lists = [l for _, l in block_lists(root)]
    rng.shuffle(lists)
    for L in lists:
        for i, s in enumerate(L):
            if s.kind == "if" and i + 1 < len(L) and s.els is None and L[i + 1].kind == "return":
                for a, b, neg in (("true", "false", False), ("false", "true", True)):
                    if is_ret(s.body, a) and L[i + 1].toks == [b]:
                        c = negate(s.cond, ctx, rng) if neg else strip_parens(s.cond)
                        L[i:i + 2] = [S("return", toks=c if rng.random() < 0.6 else paren(c, ctx) + ["?", "true", ":", "false"])]
                        return True
            if s.kind == "if" and s.els is not None and is_ret(s.body, "true") and is_ret(s.els, "false"):
                L[i] = S("return", toks=strip_parens(s.cond))
                return True
            if s.kind == "return" and ctx.boolean and s.toks and s.toks not in (["true"], ["false"]):
                t = s.toks
                if len(t) > 4 and t[-4:] == ["?", "true", ":", "false"]:
                    L[i] = S("return", toks=strip_parens(t[:-4]))
                    return True
                if rng.random() < 0.5:
                    L[i:i + 1] = [S("if", cond=strip_parens(t), body=block([S("return", toks=["true"])]), els=None),
                                  S("return", toks=["false"])]
                else:
                    L[i] = S("return", toks=paren(t, ctx) + ["?", "true", ":", "false"])
                return True
    return False


@mutator(5)
def guard_wrap(root, ctx, rng):
    """Guard clause (`if (c) return; rest`) <-> wrapping if (`if (!c) { rest }`)."""
    lists = [l for _, l in block_lists(root)]
    rng.shuffle(lists)
    for L in lists:
        top = L is root.stmts
        idx = list(range(len(L)))
        rng.shuffle(idx)
        for i in idx:
            s = L[i]
            if s.kind != "if":
                continue
            # guard -> wrap
            if s.els is None and is_ret(s.body) and i + 1 < len(L):
                ret = s.body.stmts[0]
                rest = L[i + 1:]
                if any(x.kind == "label" for r in rest for x in walk(r)):
                    continue
                if top and ctx.void and not ret.toks:
                    new = S("if", cond=negate(s.cond, ctx, rng), body=block(rest), els=None)
                elif rng.random() < 0.5:
                    new = S("if", cond=negate(s.cond, ctx, rng), body=block(rest), els=block([ret]))
                else:
                    new = S("if", cond=s.cond, body=block([ret]), els=block(rest))
                L[i:] = [new]
                return True
            # wrap -> guard (the if is the last statement of a void function)
            if s.els is None and top and ctx.void and i == len(L) - 1 and s.body.stmts:
                L[i:] = [S("if", cond=negate(s.cond, ctx, rng), body=block([S("return", toks=[])]), els=None)] + s.body.stmts
                return True
            # if (c) {A} else {return E;}  ->  if (!c) return E; A
            if s.els is not None and s.els.kind == "block" and is_ret(s.els):
                L[i:i + 1] = [S("if", cond=negate(s.cond, ctx, rng), body=s.els, els=None)] + s.body.stmts
                return True
            if s.els is not None and is_ret(s.body):
                L[i:i + 1] = [S("if", cond=s.cond, body=s.body, els=None)] + as_block(s.els).stmts
                return True
    return False


@mutator(6)
def cmp_rewrite(root, ctx, rng):
    """Comparison forms: swap operands (a < b -> b > a), >= 0 <-> > -1, > 0 <-> >= 1, == 0 <-> !x, != 0 <-> x."""
    slots = expr_slots(root)
    rng.shuffle(slots)
    for s, attr in slots:
        toks = getattr(s, attr)
        flags = binary_flags(toks, ctx)
        ks = [k for k, t in enumerate(toks) if flags[k] and t in CMP_OPS]
        if not ks:
            continue
        k = rng.choice(ks)
        op = toks[k]
        la, lb = operand_span(toks, k, flags, "l")
        ra, rb = operand_span(toks, k, flags, "r")
        L, R = toks[la:lb], toks[ra:rb]
        opts = ["swap"]
        if R == ["0"] and op == ">=":
            opts.append(("> ", ["-", "1"]))
        if R == ["-", "1"] and op == ">":
            opts.append((">=", ["0"]))
        if R == ["0"] and op == "<":
            opts.append(("<=", ["-", "1"]))
        if R == ["-", "1"] and op == "<=":
            opts.append(("<", ["0"]))
        if R == ["0"] and op == ">":
            opts.append((">=", ["1"]))
        if R == ["1"] and op == ">=":
            opts.append((">", ["0"]))
        if R == ["0"] and op == "!=":
            opts.append("drop")
        if R == ["0"] and op == "==":
            opts.append("not")
        o = rng.choice(opts)
        if o == "swap":
            new = R + [MIRROR_CMP[op]] + L
        elif o == "drop":
            new = paren(L, ctx)
        elif o == "not":
            new = ["!"] + paren(L, ctx)
        else:
            new = L + [o[0].strip()] + o[1]
        if needs_paren(new, ctx) and (la > 0 and toks[la - 1] not in ("(", ",") or rb < len(toks) and toks[rb] not in (")", ",")):
            new = ["("] + new + [")"]
        setattr(s, attr, toks[:la] + new + toks[rb:])
        return True
    # `!x` -> `x == 0`, and a bare condition `x` -> `x != 0`
    conds = [s for s in walk(root) if s.kind in ("if", "while") and s.cond]
    if not conds:
        return False
    s = rng.choice(conds)
    c = strip_parens(s.cond)
    if c and c[0] == "!" and not needs_paren(c[1:], ctx):
        s.cond = paren(strip_parens(c[1:]), ctx) + ["==", "0"]
        return True
    if not needs_paren(c, ctx) and not any(t in CMP_OPS for t in c):
        s.cond = c + ["!=", "0"]
        return True
    return False


@mutator(5)
def retype_local(root, ctx, rng):
    """Change a local's integer type (int, unsigned, char, bool, short, ...)."""
    cands = []
    for s in walk(root):
        for attr in (("toks",) if s.kind == "decl" else ("init",) if s.kind == "for" and s.init and is_decl(s.init) else ()):
            v = getattr(s, attr)
            n = 0
            while n < len(v) and v[n] in TYPE_KW and v[n] not in ("const", "volatile", "void", "float", "double", "struct", "class", "enum"):
                n += 1
            if n and n < len(v) and is_id(v[n]):
                cands.append((s, attr, n))
    if not cands:
        return False
    s, attr, n = rng.choice(cands)
    v = getattr(s, attr)
    cur = " ".join(v[:n])
    new = rng.choice([t for t in INT_TYPES if t != cur])
    setattr(s, attr, new.split() + v[n:])
    return True


@mutator(2)
def const_toggle(root, ctx, rng):
    """Add or remove `const` on a local declaration."""
    ds = [s for s in walk(root) if s.kind == "decl"]
    if not ds:
        return False
    s = rng.choice(ds)
    if s.toks[0] == "const":
        s.toks = s.toks[1:]
    else:
        s.toks = ["const"] + s.toks
    return True


COMPOUND = {"+=": "+", "-=": "-", "*=": "*", "/=": "/", "%=": "%", "&=": "&", "|=": "|", "^=": "^", "<<=": "<<", ">>=": ">>"}


@mutator(4)
def compound_assign(root, ctx, rng):
    """a op= b <-> a = a op b; x++ <-> ++x <-> x += 1."""
    slots = [(s, a) for s, a in expr_slots(root, ("expr", "for")) if a in ("toks", "inc", "init")]
    rng.shuffle(slots)
    for s, attr in slots:
        toks = getattr(s, attr)
        d = 0
        for k, t in enumerate(toks):
            if t in ("(", "["):
                d += 1
            elif t in (")", "]"):
                d -= 1
            elif d == 0 and t in COMPOUND and k > 0:
                lhs, rhs = toks[:k], toks[k + 1:]
                if rhs == ["1"] and t in ("+=", "-=") and rng.random() < 0.6:
                    inc = "++" if t == "+=" else "--"
                    setattr(s, attr, lhs + [inc] if rng.random() < 0.5 else [inc] + lhs)
                else:
                    setattr(s, attr, lhs + ["="] + lhs + [COMPOUND[t]] + paren(rhs, ctx))
                return True
            elif d == 0 and t == "=" and k > 0:
                lhs, rhs = toks[:k], toks[k + 1:]
                if rhs[:len(lhs)] == lhs and len(rhs) > len(lhs) and rhs[len(lhs)] in {v: 0 for v in COMPOUND.values()}:
                    op = rhs[len(lhs)]
                    rest = rhs[len(lhs) + 1:]
                    flags = binary_flags(rest, ctx)
                    if any(flags[j] and PREC[rest[j]] <= PREC[op] for j in top_ops(rest, flags, PREC)):
                        break
                    setattr(s, attr, lhs + [op + "="] + strip_parens(rest))
                    return True
                break
            elif d == 0 and t in ("++", "--"):
                if k == len(toks) - 1 and k > 0:
                    lhs = toks[:k]
                    setattr(s, attr, [t] + lhs if rng.random() < 0.5 else lhs + [t[0] + "=", "1"])
                    return True
                if k == 0:
                    lhs = toks[1:]
                    setattr(s, attr, lhs + [t] if rng.random() < 0.5 else lhs + [t[0] + "=", "1"])
                    return True
                break
    return False


def top_assigns(toks):
    d = 0
    out = []
    for k, t in enumerate(toks):
        if t in ("(", "["):
            d += 1
        elif t in (")", "]"):
            d -= 1
        elif d == 0 and t == "=":
            out.append(k)
    return out


@mutator(4)
def chain_assign(root, ctx, rng):
    """a = b = c  <->  b = c; a = b  (or a = c); merges two stores of the same value into a chain."""
    lists = [l for _, l in block_lists(root)]
    rng.shuffle(lists)
    for L in lists:
        for i, s in enumerate(L):
            if s.kind != "expr":
                continue
            eqs = top_assigns(s.toks)
            if len(eqs) == 2:
                a, b, c = s.toks[:eqs[0]], s.toks[eqs[0] + 1:eqs[1]], s.toks[eqs[1] + 1:]
                second = b if rng.random() < 0.5 or has_call(c, ctx) else c
                L[i:i + 1] = [S("expr", toks=b + ["="] + c), S("expr", toks=a + ["="] + second)]
                return True
            if len(eqs) == 1 and i + 1 < len(L) and L[i + 1].kind == "expr":
                e2 = top_assigns(L[i + 1].toks)
                if len(e2) != 1:
                    continue
                x, ex = s.toks[:eqs[0]], s.toks[eqs[0] + 1:]
                y, ey = L[i + 1].toks[:e2[0]], L[i + 1].toks[e2[0] + 1:]
                if (ey == ex and not has_call(ex, ctx)) or ey == x:
                    order = (y, x) if rng.random() < 0.6 or ey == x else (x, y)
                    L[i:i + 2] = [S("expr", toks=order[0] + ["="] + order[1] + ["="] + ex)]
                    return True
    return False


@mutator(2)
def split_decl(root, ctx, rng):
    """`T x = E;` <-> `T x; x = E;`."""
    _, L = pick_list(root, rng)
    if not L:
        return False
    for i, s in enumerate(L):
        if s.kind == "decl" and (p := decl_parts(s.toks)):
            ty, name, init = p
            if init and "{" not in init and "const" not in ty and rng.random() < 0.5:
                L[i:i + 1] = [S("decl", toks=ty + [name]), S("expr", toks=[name, "="] + init)]
                return True
            if init is None and i + 1 < len(L) and L[i + 1].kind == "expr" and L[i + 1].toks[:2] == [name, "="] \
                    and len(top_assigns(L[i + 1].toks)) == 1:
                L[i:i + 2] = [S("decl", toks=ty + [name, "="] + L[i + 1].toks[2:])]
                return True
    return False


def has_continue(s):
    def rec(x):
        if x.kind == "continue":
            return True
        if x.kind in ("for", "while", "do"):
            return False  # a nested loop's continue is its own
        if x.kind == "block":
            return any(rec(c) for c in x.stmts)
        return any(rec(c) for c in (x.body, x.els) if c is not None)
    return any(rec(c) for c in s.stmts)


@mutator(4)
def loop_form(root, ctx, rng):
    """for <-> while, while -> if + do-while, and an index loop over X[i] -> a pointer walk."""
    lists = [l for _, l in block_lists(root)]
    rng.shuffle(lists)
    for L in lists:
        idx = [i for i, s in enumerate(L) if s.kind in ("for", "while", "do", "if")]
        rng.shuffle(idx)
        for i in idx:
            s = L[i]
            if s.kind == "for" and rng.random() < 0.35 and (r := index_to_pointer(s, root, ctx, rng)):
                L[i:i + 1] = r
                return True
            if s.kind == "for" and not has_continue(s.body):
                body = block(s.body.stmts + ([S("expr", toks=s.inc)] if s.inc else []))
                w = S("while", cond=s.cond or ["true"], body=body)
                if s.init and is_decl(s.init):
                    L[i] = block([S("decl", toks=s.init), w])
                else:
                    L[i:i + 1] = ([S("expr", toks=s.init)] if s.init else []) + [w]
                return True
            if s.kind == "while":
                if rng.random() < 0.5:
                    last = s.body.stmts[-1] if s.body.stmts else None
                    prev = L[i - 1] if i > 0 else None
                    inc = []
                    if last is not None and last.kind == "expr" and not has_continue(s.body) and \
                            any(t in ("++", "--", "+=", "-=") for t in last.toks):
                        inc = last.toks
                        s.body.stmts = s.body.stmts[:-1]
                    init = []
                    if prev is not None and prev.kind in ("expr", "decl") and inc and prev.toks and \
                            any(t in inc for t in prev.toks if is_id(t)) and len(top_assigns(prev.toks)) == 1:
                        init = prev.toks
                    f = S("for", init=init, cond=s.cond, inc=inc, body=s.body)
                    if init:
                        L[i - 1:i + 1] = [f]
                    else:
                        L[i] = f
                    return True
                L[i] = S("if", cond=list(s.cond), body=block([S("do", body=s.body, cond=s.cond)]), els=None)
                return True
            if s.kind == "if" and s.els is None and len(s.body.stmts) == 1 and s.body.stmts[0].kind == "do" \
                    and s.body.stmts[0].cond == s.cond:
                L[i] = S("while", cond=s.cond, body=s.body.stmts[0].body)
                return True
    return False


def index_to_pointer(s, root, ctx, rng):
    """for (int i = 0; i < n; i++) { ... X[i] ... }  ->  pointer p walking X (with or without i)."""
    if not s.init or not is_decl(s.init):
        return None
    p = decl_parts(s.init)
    if not p:
        return None
    i = p[1]
    toks = all_tokens(s.body)
    bases = set()
    for k, t in enumerate(toks):
        if t == i:
            if k >= 2 and toks[k - 1] == "[" and k + 1 < len(toks) and toks[k + 1] == "]":
                o = k - 1
                st = [a for a, e in chains(toks[:o], ctx) if e == o]
                if not st:
                    return None
                bases.add(tuple(toks[min(st):o]))
            else:
                bases.add(None)
    bases.discard(None) if False else None
    real = [b for b in bases if b is not None]
    if len(real) != 1:
        return None
    base = list(real[0])
    ty = deref(ctx.guess(base, root, rng) or "int *")
    name = fresh(root, ctx, "p")
    body = copy.deepcopy(s.body)
    for x in walk(body):
        for attr in ("toks", "cond", "init", "inc"):
            v = getattr(x, attr)
            if v:
                setattr(x, attr, replace_seq(v, base + ["[", i, "]"], ["*", name] if rng.random() < 0.5 else [name, "[", "0", "]"])[0])
    pdecl = type_tokens(ty) + ["*", name, "="] + base
    if None not in bases and ident_uses(all_tokens(body), i) == 0 and s.cond and s.cond[:2] == [i, "<"] \
            and rng.random() < 0.5:
        bound = s.cond[2:]
        return [S("for", init=pdecl, cond=[name, "<"] + base + ["+"] + paren(bound, ctx), inc=[name, "++"], body=body)]
    return [block([S("decl", toks=pdecl),
                   S("for", init=s.init, cond=s.cond, inc=s.inc + [",", name, "++"] if s.inc else [name, "++"], body=body)])]


@mutator(4)
def cast_toggle(root, ctx, rng):
    """Add a `(T)` cast to an operand, or remove an existing cast to a simple type."""
    slots = expr_slots(root)
    if not slots:
        return False
    s, attr = rng.choice(slots)
    toks = getattr(s, attr)
    casts = [(o, match_close(toks, o)) for o in range(len(toks)) if toks[o] == "(" and ctx.is_cast(toks, o, match_close(toks, o))]
    if casts and rng.random() < 0.5:
        o, c = rng.choice(casts)
        setattr(s, attr, toks[:o] + toks[c + 1:])
        return True
    flags = binary_flags(toks, ctx)
    ops = [k for k, t in enumerate(toks) if flags[k] and t in PREC and t not in ("&&", "||")]
    if not ops:
        return False
    k = rng.choice(ops)
    a, b = operand_span(toks, k, flags, rng.choice("lr"))
    if b <= a:
        return False
    ty = rng.choice(CAST_TYPES)
    setattr(s, attr, toks[:a] + ["(", *ty.split(), ")"] + paren(toks[a:b], ctx) + toks[b:])
    return True


def find_ternary(toks, ctx):
    """(cond span, ?, :, end) of one ternary in toks, or None."""
    qs = [k for k, t in enumerate(toks) if t == "?"]
    if not qs:
        return None
    q = qs[0]
    # condition: back to an opening bracket, comma, = or start
    d, a = 0, q - 1
    while a >= 0:
        t = toks[a]
        if t in (")", "]"):
            d += 1
        elif t in ("(", "["):
            if d == 0:
                break
            d -= 1
        elif d == 0 and (t in ASSIGN_OPS or t in (",", "return")):
            break
        a -= 1
    a += 1
    d, c = 0, q + 1
    nest = 0
    while c < len(toks):
        t = toks[c]
        if t in ("(", "["):
            d += 1
        elif t in (")", "]"):
            d -= 1
        elif d == 0 and t == "?":
            nest += 1
        elif d == 0 and t == ":":
            if nest == 0:
                break
            nest -= 1
        c += 1
    if c >= len(toks):
        return None
    d, e = 0, c + 1
    while e < len(toks):
        t = toks[e]
        if t in ("(", "["):
            d += 1
        elif t in (")", "]"):
            if d == 0:
                break
            d -= 1
        elif d == 0 and t in (",", ";") or d == 0 and t in ASSIGN_OPS:
            break
        e += 1
    return a, q, c, e


@mutator(4)
def ternary_if(root, ctx, rng):
    """Ternary -> if/else (duplicating the statement around it), and simple if/else -> ternary."""
    lists = [l for _, l in block_lists(root)]
    rng.shuffle(lists)
    for L in lists:
        idx = list(range(len(L)))
        rng.shuffle(idx)
        for i in idx:
            s = L[i]
            if s.kind in ("expr", "return") and s.toks and "?" in s.toks:
                r = find_ternary(s.toks, ctx)
                if not r:
                    continue
                a, q, c, e = r
                t = s.toks
                cond, x, y = t[a:q], t[q + 1:c], t[c + 1:e]
                sx = S(s.kind, toks=t[:a] + paren(x, ctx) + t[e:]) if (a > 0 or e < len(t)) else S(s.kind, toks=x)
                sy = S(s.kind, toks=t[:a] + paren(y, ctx) + t[e:]) if (a > 0 or e < len(t)) else S(s.kind, toks=y)
                if s.kind == "return" and rng.random() < 0.5:
                    L[i:i + 1] = [S("if", cond=strip_parens(cond), body=block([sx]), els=None), sy]
                else:
                    L[i] = S("if", cond=strip_parens(cond), body=block([sx]), els=block([sy]))
                return True
            if s.kind == "if" and s.els is not None and s.els.kind == "block" and len(s.body.stmts) == 1 \
                    and len(s.els.stmts) == 1:
                x, y = s.body.stmts[0], s.els.stmts[0]
                if x.kind == y.kind == "return" and x.toks and y.toks:
                    L[i] = S("return", toks=paren(s.cond, ctx) + ["?"] + paren(x.toks, ctx) + [":"] + paren(y.toks, ctx))
                    return True
                if x.kind == y.kind == "expr" and len(top_assigns(x.toks)) == 1 == len(top_assigns(y.toks)):
                    ex, ey = top_assigns(x.toks)[0], top_assigns(y.toks)[0]
                    if x.toks[:ex] == y.toks[:ey]:
                        L[i] = S("expr", toks=x.toks[:ex] + ["="] + paren(s.cond, ctx) + ["?"] + paren(x.toks[ex + 1:], ctx)
                                 + [":"] + paren(y.toks[ey + 1:], ctx))
                        return True
            if s.kind == "if" and s.els is None and i + 1 < len(L) and is_ret(s.body) and L[i + 1].kind == "return" \
                    and s.body.stmts[0].toks and L[i + 1].toks:
                L[i:i + 2] = [S("return", toks=paren(s.cond, ctx) + ["?"] + paren(s.body.stmts[0].toks, ctx) + [":"]
                               + paren(L[i + 1].toks, ctx))]
                return True
    return False


COMMUTATIVE = {"+", "*", "&", "|", "^", "==", "!="}


@mutator(6)
def commute(root, ctx, rng):
    """Swap the operands of a commutative operator (+ * & | ^ == !=; rarely && ||)."""
    slots = expr_slots(root)
    rng.shuffle(slots)
    for s, attr in slots:
        toks = getattr(s, attr)
        flags = binary_flags(toks, ctx)
        ops = [k for k, t in enumerate(toks) if flags[k] and (t in COMMUTATIVE or t in ("&&", "||") and rng.random() < 0.25)]
        if not ops:
            continue
        k = rng.choice(ops)
        la, lb = operand_span(toks, k, flags, "l")
        ra, rb = operand_span(toks, k, flags, "r")
        if lb <= la or rb <= ra:
            continue
        setattr(s, attr, toks[:la] + toks[ra:rb] + [toks[k]] + toks[la:lb] + toks[rb:])
        return True
    return False


@mutator(2)
def param_to_local(root, ctx, rng):
    """Copy a parameter into a local (at the top, or just before its first use) and use the copy."""
    used = [(t, n) for t, n in ctx.params if n in all_tokens(root)]
    if not used:
        return False
    ty, name = rng.choice(used)
    if "&" in ty:
        return False
    local = fresh(root, ctx, name + "_")
    pos = 0
    while pos < len(root.stmts) and (root.stmts[pos].kind == "pp" or fixed(root.stmts[pos], ctx)):
        pos += 1
    if rng.random() < 0.5:
        pos = next((k for k in range(pos, len(root.stmts)) if name in all_tokens(root.stmts[k])), pos)
    for st in root.stmts[pos:]:
        subst_ident(st, name, [local])
    root.stmts.insert(pos, S("decl", toks=type_tokens(ty) + [local, "="] + [name]))
    return True


@mutator(3)
def and_split(root, ctx, rng):
    """if (a && b) S <-> if (a) { if (b) S }; if (a || b) S -> if (a) S else if (b) S."""
    ifs = [s for s in walk(root) if s.kind == "if" and s.els is None]
    rng.shuffle(ifs)
    for s in ifs:
        flags = binary_flags(s.cond, ctx)
        ands = top_ops(s.cond, flags, {"&&"})
        ors = top_ops(s.cond, flags, {"||"})
        if ands and not ors:
            k = ands[-1]
            s.body = block([S("if", cond=strip_parens(s.cond[k + 1:]), body=s.body, els=None)])
            s.cond = strip_parens(s.cond[:k])
            return True
        if ors and len(all_tokens(s.body)) < 60:
            k = ors[0]
            s.els = S("if", cond=strip_parens(s.cond[k + 1:]), body=copy.deepcopy(s.body), els=None)
            s.cond = strip_parens(s.cond[:k])
            return True
        if len(s.body.stmts) == 1 and s.body.stmts[0].kind == "if" and s.body.stmts[0].els is None:
            inner = s.body.stmts[0]
            s.cond = paren(s.cond, ctx) + ["&&"] + paren(inner.cond, ctx) if top_ops(s.cond, flags, {"||"}) or \
                top_ops(inner.cond, binary_flags(inner.cond, ctx), {"||"}) else s.cond + ["&&"] + inner.cond
            s.body = inner.body
            return True
    return False


@mutator(3)
def swap_else_if(root, ctx, rng):
    """Swap two adjacent arms of an if / else if chain."""
    chains_ = []
    for s in walk(root):
        if s.kind == "if" and s.els is not None and s.els.kind == "if":
            chains_.append(s)
    if not chains_:
        return False
    s = rng.choice(chains_)
    t = s.els
    s.cond, t.cond = t.cond, s.cond
    s.body, t.body = t.body, s.body
    return True


@mutator(2)
def access_form(root, ctx, rng):
    """&X[i] <-> X + i, X[i] -> *(X + i), p->f -> (*p).f."""
    slots = expr_slots(root)
    rng.shuffle(slots)
    for s, attr in slots:
        toks = getattr(s, attr)
        for st, e in chains(toks, ctx):
            if e - st >= 4 and toks[e - 1] == "]":
                o = match_open(toks, e - 1)
                base, idx = toks[st:o], toks[o + 1:e - 1]
                if st > 0 and toks[st - 1] == "&" and (st < 2 or not (is_id(toks[st - 2]) or toks[st - 2] in (")", "]"))):
                    setattr(s, attr, toks[:st - 1] + ["("] + base + ["+"] + paren(idx, ctx) + [")"] + toks[e:])
                    return True
                if rng.random() < 0.5:
                    setattr(s, attr, toks[:st] + ["(", "*", "("] + base + ["+"] + paren(idx, ctx) + [")", ")"] + toks[e:])
                    return True
            if e - st == 3 and toks[st + 1] == "->" and rng.random() < 0.3:
                setattr(s, attr, toks[:st] + ["(", "*", toks[st], ")", ".", toks[st + 2]] + toks[e:])
                return True
    return False


@mutator(2)
def access_simplify(root, ctx, rng):
    """The reverse of access_form: (*p).f -> p->f, *(X + i) -> X[i], (X + 0) -> X, &X[0]... -> plain forms."""
    slots = expr_slots(root)
    rng.shuffle(slots)
    for s, attr in slots:
        toks = getattr(s, attr)
        n = len(toks)
        for k in range(n - 4):
            # ( * p ) . f   ->   p -> f
            if toks[k:k + 2] == ["(", "*"] and is_id(toks[k + 2]) and toks[k + 3] == ")" and k + 4 < n and toks[k + 4] == ".":
                setattr(s, attr, toks[:k] + [toks[k + 2], "->"] + toks[k + 5:])
                return True
            # * ( X + i )   ->   X [ i ]   (when not a multiplication)
            if toks[k] == "*" and toks[k + 1] == "(" and not (k > 0 and (is_id(toks[k - 1]) or toks[k - 1] in (")", "]"))):
                c = match_close(toks, k + 1)
                inner = toks[k + 2:c]
                flags = binary_flags(inner, ctx)
                plus = top_ops(inner, flags, {"+"})
                if len(plus) == 1:
                    j = plus[0]
                    idx = strip_parens(inner[j + 1:])
                    base = inner[:j]
                    rep = (paren(base, ctx) + ["[", *idx, "]"]) if idx != ["0"] else ["*"] + paren(base, ctx)
                    setattr(s, attr, toks[:k] + rep + toks[c + 1:])
                    return True
            # ( X + 0 )  ->  X
            if toks[k] == "(":
                c = match_close(toks, k)
                if c - k >= 4 and toks[c - 2:c] == ["+", "0"]:
                    setattr(s, attr, toks[:k] + paren(toks[k + 1:c - 2], ctx) + toks[c + 1:])
                    return True
    return False


@mutator(1)
def drop_unused(root, ctx, rng):
    """Delete a local that is never read (its initialiser has no call), or an unused temporary copy."""
    for _, L in block_lists(root):
        for i, s in enumerate(L):
            if s.kind == "decl" and (p := decl_parts(s.toks)):
                ty, name, init = p
                if init is not None and has_call(init, ctx):
                    continue
                if not any(ident_uses(all_tokens(r), name) for r in L[i + 1:]):
                    del L[i]
                    return True
    return False

