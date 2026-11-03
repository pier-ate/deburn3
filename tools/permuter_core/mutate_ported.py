"""Mutators ported from decomp-permuter's randomizer (perm_* functions) and adapted to MSVC 7.1 /O2.

Registered in mutate.MUTATORS at low default weight; the adaptive weights (Search.adapt) raise the ones that
build and improve. Ported: pad_local (perm_pad_var_decl), remove_local (perm_remove_var, the copy form),
refer_to_var (re-use a variable that already holds an expression), expand_expr (perm_expand_expr),
split_assignment (perm_split_assignment), duplicate_assignment (perm_duplicate_assignment), self_assignment
(perm_add_self_assignment), float_literal (perm_float_literal), factor_mult / factor_shift (perm_factor_mult,
perm_factor_shift). The struct-reference forms of perm_struct_ref extend mutate.access_form/access_simplify.

Skipped on purpose: add_mask, xor_zero, mult_zero, sameline, empty_stmt, dummy_comma_expr (no-ops /O2 folds
before register allocation) and perm_inline (changes the LTCG function set). A plain unused local is dropped
by VC7.1 /O2 (build/agent_tools1103/pad: `int pad0;`, `int pad0 = 0;`, `V4 pad0;` all gave the same code as
none), so pad_local makes its pad carry a value: an array local holding one operand, which keeps a stack slot.

Every mutator works on the statement tree only (asm statements are never edited: they are kind "asm" and hold
no expression slots) and declines when it can't see that the rewrite keeps the meaning.
"""
from .cparse import (ASSIGN_OPS, PREC, S, binary_flags, block_lists, chains, decl_parts, expr_slots,
                     has_call, ident_uses, is_id, is_lvalue_use, is_num, operand_span, paren, strip_parens,
                     top_ops, walk)
from .mutate import fresh, mutator, pick_list, stmt_expr_slots, stmt_flags, sub_candidates, top_assigns, \
    type_tokens, control_flow
from .typeinfo import is_arith, is_ptr

ATTRS = ("toks", "cond", "init", "inc")
OPEN_CTX = {"(", ",", "?", ":", "return", "[", "&&", "||", None} | ASSIGN_OPS
CLOSE_CTX = {")", ",", "?", ":", "]", "&&", "||", None}


def _plain_name(name, ctx, root):
    """A local or parameter of non-reference type."""
    return is_id(name) and name in ctx.local_types(root) and \
        not any(n == name and "&" in t for t, n in ctx.params)


def _top_prec(toks, ctx):
    """Lowest precedence among the top-level binary operators of toks (99 if none)."""
    flags = binary_flags(toks, ctx)
    ops = top_ops(toks, flags, PREC)
    return min((PREC[toks[k]] for k in ops), default=99)


def _whole(toks, s, e, ctx, eprec, flags=None):
    """toks[s:e] is a complete operand where it stands (not part of a larger operand of higher precedence)."""
    flags = flags if flags is not None else binary_flags(toks, ctx)
    before = toks[s - 1] if s > 0 else None
    after = toks[e] if e < len(toks) else None
    if before in (".", "->", "::"):
        return False
    if is_lvalue_use(toks, s, e) or after in (".", "->", "[", "("):
        return False
    lok = before in OPEN_CTX or (flags[s - 1] and PREC.get(before, 99) < eprec)
    rok = after in CLOSE_CTX or (flags[e] and PREC.get(after, 99) <= eprec)    # left-associative
    if eprec == 99:          # a postfix chain / single term: any binary neighbour is fine
        lok = lok or (s > 0 and flags[s - 1])
        rok = rok or (e < len(toks) and flags[e])
    return lok and rok


def _reads_memory(toks, ctx, root):
    """The expression may read memory a call or a store could change (fields, derefs, globals)."""
    lt = ctx.local_types(root)
    for k, t in enumerate(toks):
        if t in ("->", ".", "["):
            return True
        if t == "*" and not binary_flags(toks, ctx)[k]:
            return True
        if is_id(t) and t not in lt and not is_num(t) and t not in ("true", "false", "NULL", "sizeof") \
                and not (k + 1 < len(toks) and toks[k + 1] == "("):
            if not (t.isupper() and len(t) > 1):      # enum-style constants are not memory
                return True
    return False


def _value_stmt(s):
    """(name, value tokens, is_decl) of `T v = E;` or `v = E;` (single top-level =), else None."""
    if s.kind == "decl" and (p := decl_parts(s.toks)) and p[2] and "{" not in p[2] \
            and "static" not in p[0] and "&" not in p[0]:
        return p[1], p[2], True
    if s.kind == "expr" and s.toks and len(s.toks) > 2 and is_id(s.toks[0]) and s.toks[1] == "=" \
            and top_assigns(s.toks) == [1]:
        return s.toks[0], s.toks[2:], False
    return None


def _impure(toks):
    return any(t in ("++", "--") or t in ASSIGN_OPS for t in toks)


def _blocks_value(s, name, deps, mem, ctx):
    """A statement between a value's definition and a use that may change the value."""
    if control_flow(s) or s.kind in ("asm", "pp", "label"):
        return True
    _, writes, _, call, memw = stmt_flags(s, ctx)
    if name in writes or writes & deps:
        return True
    return mem and (call or memw)


# ------------------------------------------------------------------------------------------------


@mutator(1)
def pad_local(root, ctx, rng):
    """Carry one int/float operand through a new array local (`T pad0[k]; pad0[0] = E;` ... pad0[0]): keeps a
    stack slot and shifts the frame (a plain unused local is dropped by /O2)."""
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
    if not is_arith(ty) or _impure(sub):
        return False
    name = fresh(root, ctx, "pad")
    k = rng.choice(["1", "2", "4"])
    setattr(s, attr, toks[:a] + [name, "[", "0", "]"] + toks[b:])
    L[i:i] = [S("decl", toks=type_tokens(ty) + [name, "[", k, "]"]),
              S("expr", toks=[name, "[", "0", "]", "="] + list(sub))]
    return True


@mutator(1)
def remove_local(root, ctx, rng):
    """Remove a local that only copies another variable (`T y = x;`, neither written afterwards): use x."""
    lists = [l for _, l in block_lists(root)]
    rng.shuffle(lists)
    lt = ctx.local_types(root)
    for L in lists:
        idx = list(range(len(L)))
        rng.shuffle(idx)
        for i in idx:
            s = L[i]
            if s.kind != "decl" or not (p := decl_parts(s.toks)) or not p[2] or "static" in p[0] or "&" in p[0]:
                continue
            ty, y, init = p
            init = strip_parens(init)
            if len(init) != 1 or not _plain_name(init[0], ctx, root) or init[0] == y:
                continue
            x = init[0]
            if lt.get(x) != lt.get(y):
                continue
            rest = L[i + 1:]
            ok = True
            for r in rest:
                for st in walk(r):
                    if st.kind in ("asm", "goto"):
                        ok = False
                    for attr in ATTRS:
                        v = getattr(st, attr)
                        if not v:
                            continue
                        for k, t in enumerate(v):
                            if t in (x, y) and not (k > 0 and v[k - 1] in (".", "->", "::")) \
                                    and is_lvalue_use(v, k, k + 1):
                                ok = False
                        if st.kind == "decl" and attr == "toks" and (q := decl_parts(v)) and q[1] in (x, y):
                            ok = False          # shadowed
            if not ok or not any(ident_uses(v, y) for r in rest for st in walk(r) for v in
                                 (getattr(st, a) for a in ATTRS) if v):
                continue
            for r in rest:
                for st in walk(r):
                    for attr in ATTRS:
                        v = getattr(st, attr)
                        if v and y in v:
                            setattr(st, attr, [x if (t == y and not (k > 0 and v[k - 1] in (".", "->", "::")))
                                               else t for k, t in enumerate(v)])
            del L[i]
            return True
    return False


def _occurrences(stmt, pat, ctx):
    """(holder, attr, start) of every whole-operand occurrence of token list pat in a statement subtree."""
    out = []
    eprec = _top_prec(pat, ctx)
    m = len(pat)
    for holder, attr in expr_slots(stmt):
        v = getattr(holder, attr)
        if not v or len(v) < m:
            continue
        flags = binary_flags(v, ctx)
        for k in range(len(v) - m + 1):
            if v[k:k + m] == pat and _whole(v, k, k + m, ctx, eprec, flags):
                out.append((holder, attr, k))
    return out


@mutator(2)
def refer_to_var(root, ctx, rng):
    """Use a variable that already holds an expression instead of recomputing it: `v = E; ... E ...` ->
    `v = E; ... v ...` (no store to v or to what E reads in between)."""
    lists = [l for _, l in block_lists(root)]
    rng.shuffle(lists)
    for L in lists:
        defs = [(i, d) for i, s in enumerate(L) if (d := _value_stmt(s))]
        rng.shuffle(defs)
        for i, (v, e, _) in defs:
            e = strip_parens(e)
            if len(e) < 2 or has_call(e, ctx) or _impure(e) or not _plain_name(v, ctx, root) or v in e:
                continue
            if ctx.guess(e, root, rng) != ctx.local_types(root).get(v):
                continue                # v converted E's value: v is not E
            deps = {t for t in e if is_id(t)}
            mem = _reads_memory(e, ctx, root)
            for j in range(i + 1, len(L)):
                occ = _occurrences(L[j], e, ctx)
                if occ and not (stmt_flags(L[j], ctx)[1] & (deps | {v})) and not (
                        mem and any(f for f in stmt_flags(L[j], ctx)[3:])):
                    holder, attr, k = rng.choice(occ)
                    tv = getattr(holder, attr)
                    setattr(holder, attr, tv[:k] + [v] + tv[k + len(e):])
                    return True
                if _blocks_value(L[j], v, deps, mem, ctx):
                    break
    return False


@mutator(2)
def expand_expr(root, ctx, rng):
    """Substitute a variable's value back at one later read: `v = E; ... v ...` -> `v = E; ... (E) ...`
    (the variable stays; no store to v or to what E reads in between)."""
    lists = [l for _, l in block_lists(root)]
    rng.shuffle(lists)
    for L in lists:
        defs = [(i, d) for i, s in enumerate(L) if (d := _value_stmt(s))]
        rng.shuffle(defs)
        for i, (v, e, _) in defs:
            e = strip_parens(e)
            if has_call(e, ctx) or _impure(e) or not _plain_name(v, ctx, root) or v in e or "{" in e:
                continue
            if ctx.guess(e, root, rng) != ctx.local_types(root).get(v):
                continue                # v converted E's value: (E) would not be v
            deps = {t for t in e if is_id(t)}
            mem = _reads_memory(e, ctx, root)
            for j in range(i + 1, len(L)):
                fl = stmt_flags(L[j], ctx)
                if not (fl[1] & (deps | {v})) and not (mem and (fl[3] or fl[4])) and not control_flow(L[j]):
                    uses = []
                    for holder, attr in expr_slots(L[j]):
                        tv = getattr(holder, attr)
                        for k, t in enumerate(tv or []):
                            if t == v and not (k > 0 and tv[k - 1] in (".", "->", "::")) \
                                    and not is_lvalue_use(tv, k, k + 1):
                                uses.append((holder, attr, k))
                    if uses:
                        holder, attr, k = rng.choice(uses)
                        tv = getattr(holder, attr)
                        setattr(holder, attr, tv[:k] + ["("] + list(e) + [")"] + tv[k + 1:])
                        return True
                if _blocks_value(L[j], v, deps, mem, ctx):
                    break
    return False


@mutator(1)
def split_assignment(root, ctx, rng):
    """`a = b op c;` -> `a = b; a = a op c;` (or `a = c; a = b op a;` for a commutative op), also from a
    declaration `T a = b op c;`. Only for a plain local a that c doesn't read, with b of a's type."""
    lists = [l for _, l in block_lists(root)]
    rng.shuffle(lists)
    for L in lists:
        idx = list(range(len(L)))
        rng.shuffle(idx)
        for i in idx:
            d = _value_stmt(L[i])
            if not d:
                continue
            a, e, is_decl_ = d
            e = strip_parens(e)
            if not _plain_name(a, ctx, root) or ident_uses(e, a) or (is_decl_ and "const" in L[i].toks[:2]):
                continue
            flags = binary_flags(e, ctx)
            ops = top_ops(e, flags, set(PREC) - {"&&", "||"} - set(("<", ">", "<=", ">=", "==", "!=")))
            if not ops:
                continue
            p = min(PREC[e[k]] for k in ops)
            k = max(k for k in ops if PREC[e[k]] == p)      # left-associative: the last lowest operator
            left, op, right = e[:k], e[k], e[k + 1:]
            ta = ctx.local_types(root).get(a)
            if ctx.guess(left, root, rng) != ta and ctx.guess(right, root, rng) != ta:
                continue
            swap = op in ("+", "*", "&", "|", "^") and ctx.guess(right, root, rng) == ta and rng.random() < 0.5
            if not swap and ctx.guess(left, root, rng) != ta:
                continue
            first, second = (right, left + [op, a]) if swap else (left, [a, op] + paren(right, ctx))
            head = L[i].toks[:L[i].toks.index("=") + 1] if is_decl_ else [a, "="]
            L[i:i + 1] = [S("decl" if is_decl_ else "expr", toks=head + list(first)),
                          S("expr", toks=[a, "="] + second)]
            return True
    return False


@mutator(1)
def duplicate_assignment(root, ctx, rng):
    """Repeat an assignment `x = E;` right after itself (E without calls or side effects, not reading x)."""
    cands = []
    for _, L in block_lists(root):
        for i, s in enumerate(L):
            if s.kind == "expr" and s.toks and len(top_assigns(s.toks)) == 1:
                k = top_assigns(s.toks)[0]
                lhs, e = s.toks[:k], s.toks[k + 1:]
                if lhs and not has_call(s.toks, ctx) and not _impure(e) and not _impure(lhs) \
                        and not any(t in e for t in lhs if is_id(t)) \
                        and (len(lhs) == 1 and _plain_name(lhs[0], ctx, root) or not _reads_memory(e, ctx, root)):
                    cands.append((L, i))
    if not cands:
        return False
    L, i = rng.choice(cands)
    L.insert(i + 1, S("expr", toks=list(L[i].toks)))
    return True


@mutator(1)
def self_assignment(root, ctx, rng):
    """Add `x = x;` (or `x += 0;`) after a statement that stores to local x."""
    cands = []
    for _, L in block_lists(root):
        for i, s in enumerate(L):
            d = _value_stmt(s)
            if d and _plain_name(d[0], ctx, root):
                cands.append((L, i, d[0]))
    if not cands:
        return False
    L, i, x = rng.choice(cands)
    ty = ctx.local_types(root).get(x) or ""
    toks = [x, "+=", "0"] if rng.random() < 0.3 and (is_arith(ty) or is_ptr(ty)) else [x, "=", x]
    L.insert(i + 1, S("expr", toks=toks))
    return True


def _float_forms(t):
    """Other spellings of a decimal floating literal token (perm_float_literal): drop/add the f suffix
    (float <-> double: a real type change, which the score judges), N.0f <-> N.f, 0.5 <-> .5."""
    low = t.lower()
    if low.startswith("0x") or not any(c in low for c in ".e") or low.endswith("l"):
        return []
    out = []
    f = low.endswith("f")
    core = t[:-1] if f else t
    out.append(core if f else core + "f")
    if core.endswith(".0"):
        out.append(core[:-1] + ("f" if f else ""))
    elif core.endswith("."):
        out.append(core + "0" + ("f" if f else ""))
    if core.startswith("0."):
        out.append(core[1:] + ("f" if f else ""))
    elif core.startswith("."):
        out.append("0" + core + ("f" if f else ""))
    return [o for o in out if o != t]


@mutator(1)
def float_literal(root, ctx, rng):
    """1.0f <-> 1.0 <-> 1.f, 0.5f <-> .5f in an expression."""
    cands = []
    for holder, attr in expr_slots(root):
        v = getattr(holder, attr)
        for k, t in enumerate(v or []):
            if is_num(t) and _float_forms(t):
                cands.append((holder, attr, k))
    if not cands:
        return False
    holder, attr, k = rng.choice(cands)
    v = getattr(holder, attr)
    setattr(holder, attr, v[:k] + [rng.choice(_float_forms(v[k]))] + v[k + 1:])
    return True


def _int_const(t):
    try:
        return int(t.rstrip("uUlL"), 0)
    except ValueError:
        return None


@mutator(1)
def factor_mult(root, ctx, rng):
    """Regroup products: a * b * c <-> a * (b * c); x * C -> x * c1 * c2 for an integer constant C = c1*c2."""
    slots = expr_slots(root)
    rng.shuffle(slots)
    for holder, attr in slots:
        toks = getattr(holder, attr)
        flags = binary_flags(toks, ctx)
        ks = [k for k, t in enumerate(toks) if flags[k] and t == "*"]
        rng.shuffle(ks)
        for k in ks:
            la, lb = operand_span(toks, k, flags, "l")
            ra, rb = operand_span(toks, k, flags, "r")
            L, R = toks[la:lb], toks[ra:rb]
            lf = binary_flags(L, ctx)
            lin = [m for m in top_ops(L, lf, {"*"})]
            if lin:                                     # (a * b) * c -> a * (b * c)
                m = lin[-1]
                new = L[:m] + ["*", "("] + L[m + 1:] + ["*"] + R + [")"]
                setattr(holder, attr, toks[:la] + new + toks[rb:])
                return True
            Rs = strip_parens(R)
            if Rs != R and top_ops(Rs, binary_flags(Rs, ctx), set(PREC)) == top_ops(Rs, binary_flags(Rs, ctx), {"*"}) \
                    and top_ops(Rs, binary_flags(Rs, ctx), {"*"}):
                setattr(holder, attr, toks[:la] + L + ["*"] + Rs + toks[rb:])   # a * (b * c) -> a * b * c
                return True
            c = _int_const(R[0]) if len(R) == 1 else None
            if c is not None and abs(c) >= 4:
                fs = [f for f in range(2, min(abs(c), 21)) if c % f == 0 and abs(c // f) >= 2]
                if fs:
                    f = rng.choice(fs)
                    setattr(holder, attr, toks[:ra] + [str(f), "*", str(c // f)] + toks[rb:])
                    return True
    return False


@mutator(1)
def factor_shift(root, ctx, rng):
    """x << k <-> x * 2^k for integer x (never >>: signed division rounds differently)."""
    slots = expr_slots(root)
    rng.shuffle(slots)
    for holder, attr in slots:
        toks = getattr(holder, attr)
        flags = binary_flags(toks, ctx)
        ks = [k for k, t in enumerate(toks) if flags[k] and t in ("<<", "*")]
        rng.shuffle(ks)
        for k in ks:
            la, lb = operand_span(toks, k, flags, "l")
            ra, rb = operand_span(toks, k, flags, "r")
            L, R = toks[la:lb], toks[ra:rb]
            c = _int_const(R[0]) if len(R) == 1 else None
            if c is None:
                continue
            ty = ctx.guess(L, root, rng)
            if not ty or not is_arith(ty) or ty in ("float", "double", "bool"):
                continue
            if toks[k] == "<<" and 1 <= c <= 30:
                new = paren(L, ctx) + ["*", str(1 << c)]
            elif toks[k] == "*" and c >= 2 and c & (c - 1) == 0:
                new = paren(L, ctx) + ["<<", str(c.bit_length() - 1)]
            else:
                continue
            new = ["("] + new + [")"] if (la > 0 and toks[la - 1] not in ("(", ",", "=", "return")
                                          or rb < len(toks) and toks[rb] not in (")", ",")) else new
            setattr(holder, attr, toks[:la] + new + toks[rb:])
            return True
    return False
