"""The weighted source mutators (types for new temporaries come from typeinfo.py)."""
import copy
import re

from .cparse import *  # noqa: F401,F403

from .typeinfo import Ctx, TypeDB, deref, is_arith, is_ptr  # noqa: F401,E402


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
    if ty is None:
        return False                    # unknown type: a guess would mostly fail to compile
    if rng.random() < 0.08 and is_arith(ty):
        ty = rng.choice(["float", "double"] if ty in ("float", "double") else INT_TYPES)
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
    init = strip_parens(init)
    whole = any(a == 0 and e == len(init) for a, e in chains(init, ctx)) or len(init) == 1
    rep = list(init) if whole else ["("] + init + [")"]    # `(T)x` or `*p` must not bind to a following `->f`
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
    ty = ctx.guess(key, root, rng)
    if ty is None:
        return False
    name = fresh(root, ctx, "c")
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
    # only non-pointer locals (const on a pointer local changes the pointee type), and `const` only on an
    # initialised local that is never written afterwards
    ds = [s for s in walk(root) if s.kind == "decl" and (p := decl_parts(s.toks)) and "*" not in p[0]
          and "&" not in p[0] and "static" not in p[0]]
    if not ds:
        return False
    s = rng.choice(ds)
    if s.toks[0] == "const":
        s.toks = s.toks[1:]
        return True
    ty, name, init = decl_parts(s.toks)
    if not init or "const" in ty:
        return False
    for x in walk(root):
        for attr in ("toks", "cond", "init", "inc"):
            v = getattr(x, attr)
            if v and x is not s and any(t == name and not (k > 0 and v[k - 1] in (".", "->", "::"))
                                        and is_lvalue_use(v, k, k + 1) for k, t in enumerate(v)):
                return False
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
                tx, ty_ = ctx.guess(x, root, rng), ctx.guess(y, root, rng)
                if not (tx and ty_ and (tx == ty_ or is_arith(tx) and is_arith(ty_))):
                    continue            # one store would convert the other's value: only for known, compatible types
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
                        p = decl_parts(init) if prev.kind == "decl" else None
                        if p and any(ident_uses(all_tokens(r), p[1]) for r in L[i + 1:]):
                            init = []       # used after the loop: the declaration can't move into the for scope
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
    ty = deref(ctx.guess(base, root, rng))
    if ty is None:
        return None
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
    casts = [(o, c) for o, c in casts if is_arith(join(toks[o + 1:c]))]     # pointer casts are load-bearing
    if casts and rng.random() < 0.5:
        o, c = rng.choice(casts)
        setattr(s, attr, toks[:o] + toks[c + 1:])
        return True
    flags = binary_flags(toks, ctx)
    ops = [k for k, t in enumerate(toks) if flags[k] and t in PREC and t not in ("&&", "||")]
    if not ops:
        return False
    k = rng.choice(ops)
    side = rng.choice("lr")
    a, b = operand_span(toks, k, flags, side)
    oa, ob = operand_span(toks, k, flags, "r" if side == "l" else "l")
    if b <= a:
        return False
    # only arithmetic operands take an arithmetic cast; next to a pointer (pointer arithmetic or a pointer
    # comparison) only an integer cast compiles
    here = ctx.guess(toks[a:b], root, rng)
    other = ctx.guess(toks[oa:ob], root, rng)
    if not is_arith(here) or is_ptr(other) and (toks[k] not in ("+", "-") or side == "l"):
        return False
    types = [t for t in CAST_TYPES if t not in ("float", "double")] if is_ptr(other) or toks[k] in (
        "%", "&", "|", "^", "<<", ">>") else CAST_TYPES
    ty = rng.choice(types)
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
    """&X[i] <-> X + i, X[i] -> *(X + i), p->f -> (*p).f / p[0].f, X[i].f -> (X + i)->f / (&X[i])->f
    (the struct-reference forms of decomp-permuter's perm_struct_ref)."""
    slots = expr_slots(root)
    rng.shuffle(slots)
    for s, attr in slots:
        toks = getattr(s, attr)
        for st, e in chains(toks, ctx):
            if e - st >= 4 and toks[e - 1] == "]" and e + 1 < len(toks) and toks[e] == "." and is_id(toks[e + 1]) \
                    and rng.random() < 0.5:
                o = match_open(toks, e - 1)
                base, idx = toks[st:o], toks[o + 1:e - 1]
                if idx != ["0"]:
                    rep = (["("] + base + ["+"] + paren(idx, ctx) + [")"]) if rng.random() < 0.5 else \
                        (["(", "&"] + toks[st:e] + [")"])
                    setattr(s, attr, toks[:st] + rep + ["->"] + toks[e + 1:])
                    return True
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
                rep = ["(", "*", toks[st], ")"] if rng.random() < 0.6 else [toks[st], "[", "0", "]"]
                setattr(s, attr, toks[:st] + rep + [".", toks[st + 2]] + toks[e:])
                return True
    return False


@mutator(2)
def access_simplify(root, ctx, rng):
    """The reverse of access_form: (*p).f -> p->f, p[0].f -> p->f, (X + i)->f / (&X[i])->f -> X[i].f,
    *(X + i) -> X[i], (X + 0) -> X, &X[0]... -> plain forms."""
    slots = expr_slots(root)
    rng.shuffle(slots)
    for s, attr in slots:
        toks = getattr(s, attr)
        n = len(toks)
        for k in range(n - 4):
            # p [ 0 ] . f   ->   p -> f
            if is_id(toks[k]) and toks[k + 1:k + 4] == ["[", "0", "]"] and toks[k + 4] == "." and \
                    not (k + 5 < n and toks[k + 5] == "("):
                setattr(s, attr, toks[:k + 1] + ["->"] + toks[k + 5:])
                return True
            # ( X + i ) -> f   /   ( & X [ i ] ) -> f   ->   X [ i ] . f
            if toks[k] == "(" and not (k > 0 and (is_id(toks[k - 1]) and toks[k - 1] not in STMT_KW
                                                  or toks[k - 1] in (")", "]"))):
                c = match_close(toks, k)
                if c + 2 < n and toks[c + 1] == "->" and is_id(toks[c + 2]):
                    inner = toks[k + 1:c]
                    plus = top_ops(inner, binary_flags(inner, ctx), {"+"})
                    if len(plus) == 1 and not top_ops(inner, binary_flags(inner, ctx), set(PREC) - {"+"}) \
                            and inner[0] != "&":
                        j = plus[0]
                        rep = postfix_paren(inner[:j], ctx) + ["["] + strip_parens(inner[j + 1:]) + ["]"]
                        setattr(s, attr, toks[:k] + rep + ["."] + toks[c + 2:])
                        return True
                    if inner and inner[0] == "&" and inner[-1] == "]" and len(inner) > 4 and \
                            (1, len(inner)) in chains(inner, ctx):
                        setattr(s, attr, toks[:k] + inner[1:] + ["."] + toks[c + 2:])
                        return True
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
                    rep = (postfix_paren(base, ctx) + ["[", *idx, "]"]) if idx != ["0"] else ["*"] + paren(base, ctx)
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



# ------------------------------------------------------------------------------------------------
# Local-variable structure (esc46/esc47, docs/research/ltcg-matching.md): VC7.1 colours stack slots by the
# variables' structure, not by names or declaration order. One local reused for two disjoint roles vs two
# locals swaps slots (0x79BF0, 0x79DB0); block-scoped temporaries share slots, function-scope ones never do
# (0x159C90; frames of 0x1868A0, 0xCD350). These four mutators change that structure and nothing else. Each
# declines when it can't show the rewrite keeps the meaning: address taken, inline asm, goto/user labels,
# a loop or switch between the two regions, case labels after a new declaration, const/static/reference/
# array locals, aggregate initialisers.

LOOPS = ("for", "while", "do")


def _no_local_rewrites(root):
    """goto / user labels (a jump could enter a renamed region). Inline asm is fine: its operands are
    matched by word (_uses, _subst)."""
    for x in walk(root):
        if x.kind == "goto":
            return True
        if x.kind == "label" and x.toks and x.toks[0] not in ("case", "default"):
            return True
    return False


def _plain_local(toks):
    """(type tokens, name, init or None) of a single-declarator local that is not static/const/volatile/
    reference/array and has no aggregate initialiser, else None."""
    if not toks or not is_decl(toks):
        return None
    p = decl_parts(toks)
    if not p:
        return None
    ty, name, init = p
    if not ty or any(t in ("static", "const", "volatile", "extern", "register", "&", "typedef") for t in ty):
        return None
    if init is not None and (not init or "{" in init):
        return None
    return p


def _addr_taken(root, name):
    """`&name` in unary position anywhere in the function (the local's address may escape)."""
    for x in walk(root):
        for attr in ("toks", "cond", "init", "inc"):
            v = getattr(x, attr)
            if not v:
                continue
            for k in range(1, len(v)):
                if v[k] == name and v[k - 1] == "&":
                    prev = v[k - 2] if k > 1 else None
                    if prev is None or not (is_id(prev) and prev not in STMT_KW or is_num(prev) or prev in (")", "]")):
                        return True
    return False


def _word(name):
    return re.compile(r"(?<![\w.$@])" + re.escape(name) + r"(?![\w])")


def _uses(s, name):
    """References to identifier `name` in a statement subtree, including operands of `__asm` statements
    (one token each: matched as words)."""
    n = ident_uses(all_tokens(s), name)
    for x in walk(s):
        if x.kind == "asm":
            n += len(_word(name).findall(x.toks[0]))
    return n


def _subst(s, name, new):
    """subst_ident(s, name, [new]) that also renames the operand in `__asm` statements."""
    subst_ident(s, name, [new])
    for x in walk(s):
        if x.kind == "asm":
            x.toks = [_word(name).sub(new, x.toks[0])]


def _refs(stmts, name):
    return sum(_uses(s, name) for s in stmts)


def _ref_idx(L, name, lo=0):
    return [k for k in range(lo, len(L)) if _uses(L[k], name)]


def _subblocks(blk):
    """(block, path, via) for `blk` and every block below it: path = [(stmts list, index)] of the enclosing
    statements from `blk` down; via = the compound statements crossed (if/for/while/do/switch/bare block)."""
    out = []

    def rec(b, path, via):
        out.append((b, path, via))
        for k, s in enumerate(b.stmts):
            down(s, path + [(b.stmts, k)], via)

    def down(s, path, via):
        if s.kind == "block":
            rec(s, path, via + [s])
        else:
            for c in (s.body, s.els):
                if c is not None:
                    down(c, path, via + [s])

    rec(blk, [], [])
    return out


def _local_decls(blk):
    """(block, index, path, via, decl parts) of every plain local declared in `blk` or below it."""
    out = []
    for b, path, via in _subblocks(blk):
        for k, s in enumerate(b.stmts):
            if s.kind == "decl" and (p := _plain_local(s.toks)):
                out.append((b, k, path, via, p))
    return out


def _for_decls(s):
    """(for statement, decl parts) of every `for (T x = E; ...)` in the subtree of s."""
    return [(f, p) for f in walk(s) if f.kind == "for" and f.init and (p := _plain_local(f.init)) and p[2] is not None]


def _for_scope(f, name, rep):
    """Substitute in a for statement's condition, increment and body (the scope of its init declaration)."""
    for attr in ("cond", "inc"):
        v = getattr(f, attr)
        if v:
            setattr(f, attr, replace_seq(v, [name], rep)[0])
    _subst(f.body, name, rep[0])


def _pure_write(s, name):
    """E of a statement `name = E;` whose E doesn't read name, else None."""
    if s.kind == "expr" and len(s.toks) > 2 and s.toks[0] == name and s.toks[1] == "=" \
            and top_assigns(s.toks) == [1] and not ident_uses(s.toks[2:], name):
        return s.toks[2:]
    return None


def _for_write(f, name):
    """E of a `for (name = E; ...)` whose E doesn't read name, else None."""
    v = f.init
    if f.kind == "for" and v and len(v) > 2 and v[0] == name and v[1] == "=" and top_assigns(v) == [1] \
            and not ident_uses(v[2:], name):
        return v[2:]
    return None


@mutator(3)
def merge_locals(root, ctx, rng):
    """Use one local for two same-type locals with disjoint live ranges: the second's declaration goes (its
    initialiser becomes an assignment) and its uses take the first's name. One variable reused for two roles
    colours its stack slot differently from two packed variables (esc46: 0x79BF0, 0x79DB0)."""
    if _no_local_rewrites(root):
        return False
    cands = []
    for blk, ia, _, _, (ta, a, _) in _local_decls(root):
        L = blk.stmts
        if _addr_taken(root, a):
            continue
        last_a = max([ia] + _ref_idx(L, a, ia + 1))
        # b declared in the same list, every use of b after a's last use
        for k, s in enumerate(L):
            pb = _plain_local(s.toks) if s.kind == "decl" else None
            if not pb or k == ia or pb[1] == a or pb[0] != ta or _addr_taken(root, pb[1]):
                continue
            rb = _ref_idx(L, pb[1], k + 1)
            if not rb:
                continue
            j = k if k > last_a else min(rb)
            if last_a >= j or (k < j and pb[2] is not None):
                continue                # overlapping, or b's initialiser would run inside a's live range
            cands.append(("list", L, k, j, a, pb))
        # b declared deeper, inside a statement after a's last use (no reference to a from there on)
        for jb in range(last_a + 1, len(L)):
            for b2, kb, path, _, pb in _local_decls(block([L[jb]])):
                if path and pb[0] == ta and pb[1] != a and not _addr_taken(root, pb[1]):
                    cands.append(("list", b2.stmts, kb, kb, a, pb))
            for f, pb in _for_decls(L[jb]):
                if pb[0] == ta and pb[1] != a and not _addr_taken(root, pb[1]):
                    cands.append(("for", f, None, None, a, pb))
    if not cands:
        return False
    kind, holder, k, j, a, (tb, b, initb) = rng.choice(cands)
    if kind == "for":
        holder.init = [a, "="] + initb
        _for_scope(holder, b, [a])
        return True
    M = holder
    for st in M[k + 1:]:
        _subst(st, b, a)
    if initb is None:
        del M[k]
    else:
        M[k] = S("expr", toks=[a, "="] + initb)
    return True


@mutator(3)
def split_local(root, ctx, rng):
    """Give a later, independent use of a local its own new local: `x = E; ...x...` whose old value is dead
    from there on -> `T x_0 = E; ...x_0...`, and `for (x = E; ...)` -> `for (T x_0 = E; ...)` when x isn't
    read after the loop. The inverse of merge_locals."""
    if _no_local_rewrites(root):
        return False
    cands = []
    for blk, i, _, _, (ty, x, _) in _local_decls(root):
        if _addr_taken(root, x):
            continue
        L = blk.stmts
        total = _refs(L[i + 1:], x)    # uses after the declaration; the old name must keep at least one
        for M, path, via in _subblocks(blk):
            if M is not blk and (not path or path[0][1] <= i):
                continue                # only below statements after the declaration
            if any(v.kind in LOOPS or v.kind == "switch" for v in via):
                continue                # a loop could carry the old value into the renamed region
            if any(_refs(lst[idx + 1:], x) for lst, idx in path):
                continue                # x is read after the region
            lo = i + 1 if M is blk else 0
            for j in range(lo, len(M.stmts)):
                s = M.stmts[j]
                if (_pure_write(s, x) is not None or _asm_write(s, x)) and _refs(M.stmts[j + 1:], x) \
                        and total - _refs(M.stmts[j:], x) > 0:
                    if not any(t.kind == "label" for t in M.stmts[j + 1:]):
                        cands.append(("stmt", M.stmts, j, x, ty))
                elif s.kind == "for" and _for_write(s, x) is not None and not _refs(M.stmts[j + 1:], x) \
                        and total - _refs([s], x) > 0:
                    cands.append(("for", s, None, x, ty))
    if not cands:
        return False
    kind, holder, j, x, ty = rng.choice(cands)
    nx = fresh(root, ctx, x + "_")
    if kind == "for":
        holder.init = list(ty) + [nx, "="] + holder.init[2:]
        _for_scope(holder, x, [nx])
        return True
    M = holder
    for st in M[j + 1:]:
        _subst(st, x, nx)
    if M[j].kind == "asm":
        _subst(M[j], x, nx)
        M.insert(j, S("decl", toks=list(ty) + [nx]))
    else:
        M[j] = S("decl", toks=list(ty) + [nx, "="] + M[j].toks[2:])
    return True


ASM_STORE = re.compile(r"^_?_asm\s+(?:fstp|fst|fistp|fist|mov)\s+(?:(?:dword|word|byte|qword)\s+ptr\s+)?(\w+)\s*(?:,\s*\w+\s*)?$")


def _asm_write(s, name):
    """A one-line `__asm fstp x` / `__asm mov x, reg` that only stores to local x (no read of it)."""
    if s.kind != "asm":
        return False
    m = ASM_STORE.match(s.toks[0].strip())
    return bool(m and m.group(1) == name)


def _simple_init(init):
    return init is None or (len(init) == 1 and (is_num(init[0]) or init[0] in ("true", "false", "NULL"))) or \
        (len(init) == 2 and init[0] == "-" and is_num(init[1]))


@mutator(3)
def scope_local(root, ctx, rng):
    """Narrow a local's scope: wrap its declaration and all of its uses (contiguous statements) in a new
    `{ }` block, move its declaration into the inner block that holds every use, or into the for header
    that is its only use. Block-scoped temporaries share stack slots, function-scope ones never do (esc46
    0x159C90; esc47 0x1868A0, 0xCD350)."""
    if _no_local_rewrites(root):
        return False
    cands = []
    for blk, i, _, bvia, (ty, x, init) in _local_decls(root):
        L = blk.stmts
        if _addr_taken(root, x):
            continue
        r = _ref_idx(L, x, i + 1)
        if not r:
            continue
        k = max(r)
        rng_ = L[i:k + 1]
        # (a) a new block around L[i..k]: no declaration in it may be used after it, no labels or pins in it
        if not (i == 0 and k == len(L) - 1 and blk is not root) and not (bvia and bvia[-1].kind == "switch"):
            ok = True
            for s in rng_:
                if s.kind in ("label", "pp") or fixed(s, ctx) or any(t.kind == "label" for t in walk(s)):
                    ok = False
                    break
                if s.kind == "decl":
                    p = decl_parts(s.toks)
                    if not p or _refs(L[k + 1:], p[1]):
                        ok = False
                        break
            if ok:
                cands.append(("wrap", L, i, k, x))
        # (b) / (c): every use inside one statement
        if len(r) != 1:
            continue
        s0 = L[r[0]]
        if sum(1 for d in _local_decls(block([s0])) if d[4][1] == x) or any(p[1] == x for _, p in _for_decls(s0)):
            continue                    # shadowed below: leave it
        for M, path, via in _subblocks(block([s0])):
            if not path or _refs(M.stmts, x) != _refs([s0], x):
                continue
            if via and via[-1].kind == "switch":
                continue                # a declaration at the top of a switch body is never executed
            first = next(q for q in range(len(M.stmts)) if _uses(M.stmts[q], x))
            if any(t.kind == "label" for q in M.stmts[:first + 1] for t in walk(q)):
                continue
            loops = any(v.kind in LOOPS for v in via)
            if (not loops and _simple_init(init)) or (init is None and _pure_write(M.stmts[first], x) is not None):
                cands.append(("into", M.stmts, first, i, L, x))
        if s0.kind == "for" and _for_write(s0, x) is not None and _simple_init(init):
            cands.append(("for", s0, None, i, L, x))
    if not cands:
        return False
    c = rng.choice(cands)
    if c[0] == "wrap":
        _, L, i, k, x = c
        L[i:k + 1] = [block(L[i:k + 1])]
        return True
    kind, holder, first, i, L, x = c
    d = L[i]
    ty, _, _ = decl_parts(d.toks)
    if kind == "for":
        holder.init = list(ty) + holder.init
        del L[i]
        return True
    M = holder
    w = _pure_write(M[first], x)
    if w is not None and rng.random() < 0.7:
        M[first] = S("decl", toks=list(ty) + [x, "="] + w)
    else:
        M.insert(rng.choice([0, first]), d)
    L.remove(d)
    return True


@mutator(3)
def hoist_local(root, ctx, rng):
    """Move a block-scoped local (or a for-header declaration) to function scope: the declaration joins the
    function's leading declarations and its initialiser becomes an assignment (renamed when the name is used
    elsewhere). The inverse of scope_local."""
    if _no_local_rewrites(root):
        return False
    cands = []
    for blk, k, path, via, p in _local_decls(root):
        if blk is not root:
            cands.append(("decl", blk.stmts, k, p))
    for f, p in _for_decls(root):
        cands.append(("for", f, None, p))
    if not cands:
        return False
    kind, holder, k, (ty, x, init) = rng.choice(cands)
    if kind == "decl":
        scope = holder[k:]
        inside = _refs(scope, x)
    else:
        inside = ident_uses(holder.init, x) + _refs([S("expr", toks=(holder.cond or []) + (holder.inc or [])), holder.body], x)
    name = x
    if _uses(root, x) != inside or x in {n for _, n in ctx.params}:
        name = fresh(root, ctx, x + "_")
    if kind == "decl":
        for st in holder[k + 1:]:
            _subst(st, x, name)
        if init is None:
            del holder[k]
        else:
            holder[k] = S("expr", toks=[name, "="] + init)
    else:
        holder.init = [name, "="] + init
        _for_scope(holder, x, [name])
    p0 = 0
    while p0 < len(root.stmts) and (root.stmts[p0].kind == "pp" or fixed(root.stmts[p0], ctx)):
        p0 += 1
    p1 = p0
    while p1 < len(root.stmts) and root.stmts[p1].kind == "decl":
        p1 += 1
    root.stmts.insert(rng.randint(p0, p1), S("decl", toks=list(ty) + [name]))
    return True


# The mutators ported from decomp-permuter (registered into MUTATORS on import; low default weights).
from . import mutate_ported  # noqa: E402,F401
