"""Tidy pass for an exact match: bring the matching variant's text back toward the original source.

A variant that scored 0 carries cosmetic noise the search accumulated for free: redundant casts, `++x;`,
yoda compares, extra parentheses and braces, spacing. None of it changes the code, but it is noise to read.
This pass removes it with the score as the oracle, greedily and one change at a time, so it costs about one
build per candidate:

 1. Guided reverts. Statements of the match are paired with statements of the ORIGINAL body (same kind, similar
    tokens). For every pair that differs, the original's form of each expression is tried whole, then hunk by
    hunk (token diff), and kept when the score stays 0.
 2. Generic normalisations on whatever is left (skipping expressions already equal to the original's): drop a
    cast whose target type equals the known type of its operand (typeinfo), drop parentheses around an atom or
    a whole sub-expression, put the constant on the right of a compare (yoda), `++x;` -> `x++;`.
 3. Text-only finishing, free of builds: arms that had no braces in the original lose them again (`S.nb`),
    and cast spacing follows the original's style. The final text is built once more as a check.

Nothing here knows the compiler: the caller passes `score(body_text) -> int | None` (None = build failure).
"""
import random
import re
from difflib import SequenceMatcher

from .cparse import (CMP_OPS, MIRROR_CMP, ParseError, STMT_KW, TYPE_KW, ASSIGN_OPS, InitSlot, binary_flags,
                     expr_slots, is_id, is_num, join, match_close, operand_span, render_body, walk)
from .source import parse_body
from .typeinfo import norm

ATTRS = ("toks", "cond", "init", "inc")
CONSTS = {"true", "false", "NULL"}
PREFIX = {"*", "&", "-", "!", "~", "+", "++", "--"}


# ------------------------------------------------------------------------------------------------
# expression helpers


def operand_end(toks, k):
    """End (exclusive) of the unary-level operand that starts at toks[k] (prefix operators, a primary, then a
    postfix chain), or None."""
    n = len(toks)
    j = k
    while j < n and toks[j] in PREFIX:
        j += 1
    if j >= n:
        return None
    t = toks[j]
    if t == "(":
        j = match_close(toks, j) + 1
    elif is_id(t) or is_num(t) or t[:1] in "'\"L":
        j += 1
    else:
        return None
    while j < n:
        t = toks[j]
        if t in (".", "->", "::") and j + 1 < n and is_id(toks[j + 1]):
            j += 2
        elif t in ("(", "["):
            j = match_close(toks, j) + 1
        elif t in ("++", "--"):
            j += 1
        else:
            break
    return min(j, n)


def is_const(toks):
    return ((len(toks) == 1 and (is_num(toks[0]) or toks[0] in CONSTS or toks[0][:1] == "'"))
            or (len(toks) == 2 and toks[0] == "-" and is_num(toks[1])))


def chain_only(inner):
    """inner is an atom followed by a postfix chain (no operators at depth 0)."""
    if not inner or not (is_id(inner[0]) or is_num(inner[0])) or inner[0] in STMT_KW - {"this", "true", "false", "NULL"}:
        return False
    e = operand_end(inner, 0)
    return e == len(inner) and not any(t in PREFIX for t in inner[:1])


# ------------------------------------------------------------------------------------------------
# generic edits (each yields (description, new token list))


def edits(toks, ctx, root, rng, stmt):
    n = len(toks)
    flags = binary_flags(toks, ctx)
    # yoda: `-1 == x` -> `x == -1`
    for k, t in enumerate(toks):
        if t in CMP_OPS and flags[k]:
            a, _ = operand_span(toks, k, flags, "l")
            _, b = operand_span(toks, k, flags, "r")
            left, right = toks[a:k], toks[k + 1:b]
            if left and right and is_const(left) and not is_const(right):
                yield "yoda", toks[:a] + right + [MIRROR_CMP[t]] + left + toks[b:]
    # doubled cast: `(T *)(T *)x` -> `(T *)x` (tidy1104: 0xF2220 carried four of them)
    for o, t in enumerate(toks):
        if t != "(":
            continue
        c = match_close(toks, o)
        if c + 1 < n and toks[c + 1] == "(" and ctx.is_cast(toks, o, c):
            c2 = match_close(toks, c + 1)
            if toks[o + 1:c] == toks[c + 2:c2] and ctx.is_cast(toks, c + 1, c2):
                yield "double cast", toks[:o] + toks[c + 1:]
    # chained self-assignment: `x = x = e;` -> `x = e;`. Build-checked like every edit here: it is NOT always
    # cosmetic (tidy1104: 0x168BF0 and 0x1C9DE0 need the chain), so the score decides
    if stmt:
        e = operand_end(toks, 0)
        if e and e + 1 < n and toks[e] == "=":
            e2 = e + 1 + e
            if toks[e + 1:e2] == toks[:e] and e2 < n and toks[e2] == "=":
                yield "self-chain", toks[:e + 1] + toks[e2 + 1:]
    # redundant casts: the target type is the operand's type
    for o, t in enumerate(toks):
        if t != "(":
            continue
        c = match_close(toks, o)
        if c >= n - 1 or not ctx.is_cast(toks, o, c):
            continue
        e = operand_end(toks, c + 1)
        if not e:
            continue
        ty = ctx.guess(toks[c + 1:e], root, rng)
        if ty and norm(ty) == norm(join(toks[o + 1:c])):
            yield f"cast ({join(toks[o + 1:c])})", toks[:o] + toks[c + 1:]
    # extra parentheses
    for o, t in enumerate(toks):
        if t != "(":
            continue
        c = match_close(toks, o)
        inner = toks[o + 1:c]
        if not inner or c >= n:
            continue
        prev = toks[o - 1] if o else None
        nxt = toks[c + 1] if c + 1 < n else None
        if prev is not None and (is_id(prev) and prev not in STMT_KW or prev in (")", "]")) and prev != "return":
            continue                    # a call, or `sizeof (x)`
        if prev == "sizeof" or (inner[0] == "(" and match_close(inner, 0) == len(inner) - 1):
            if inner[0] == "(":
                yield "parens", toks[:o] + inner + toks[c + 1:]       # ((x)) -> (x)
            continue
        delim_l = prev is None or prev in ("=", "return", ",", "(", "[", "?", ":", ";", "{") or prev in ASSIGN_OPS
        delim_r = nxt is None or nxt in (";", ",", ")", "]", "?", ":")
        if delim_l and delim_r:
            depth, comma = 0, False
            for u in inner:
                depth += u in ("(", "[")
                depth -= u in (")", "]")
                comma |= depth == 0 and u == ","
            if not comma:
                yield "parens", toks[:o] + inner + toks[c + 1:]
        elif chain_only(inner) and not ctx.is_cast(toks, o, c):
            yield "parens", toks[:o] + inner + toks[c + 1:]
    # `++x;` -> `x++;` as a statement
    if stmt and n > 1 and toks[0] in ("++", "--") and operand_end(toks, 1) == n and chain_only(toks[1:]):
        yield "postfix", toks[1:] + [toks[0]]


# ------------------------------------------------------------------------------------------------
# alignment with the original


def leaves(root):
    return [s for s in walk(root) if s.kind != "block"]


def attr_toks(s):
    return {a: getattr(s, a) for a in ATTRS if getattr(s, a, None)}


def similar(a, b):
    ta, tb = [t for t in a if t not in "()"], [t for t in b if t not in "()"]
    return SequenceMatcher(None, ta, tb, autojunk=False).ratio() if (ta or tb) else 1.0


def stmt_tokens(s):
    out = []
    for a in ATTRS:
        v = getattr(s, a, None)
        if v:
            out += v
    return out


def pair_statements(mine, orig, min_ratio=0.4):
    """[(my statement, original statement)] aligned by kind, then by token similarity."""
    sm = SequenceMatcher(None, [s.kind for s in mine], [s.kind for s in orig], autojunk=False)
    pairs = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            cand = list(zip(mine[i1:i2], orig[j1:j2]))
        elif tag == "replace":
            used, cand = set(), []
            for m in mine[i1:i2]:
                best = max(((similar(stmt_tokens(m), stmt_tokens(o)), j) for j, o in enumerate(orig[j1:j2])
                            if o.kind == m.kind and j not in used), default=(0, None))
                if best[1] is not None and best[0] >= min_ratio:
                    used.add(best[1])
                    cand.append((m, orig[j1 + best[1]]))
        else:
            continue
        pairs += [(m, o) for m, o in cand if similar(stmt_tokens(m), stmt_tokens(o)) >= min_ratio]
    return pairs


# ------------------------------------------------------------------------------------------------
# casts style


def _cast_re(type_names):
    return re.compile(r"\(((?:(?:const|unsigned|signed|struct|volatile) )*[A-Za-z_]\w*(?: ?\*+)*)\)( ?)(?=[A-Za-z_(*&~!\-\d])"), type_names


def cast_style(body, type_names):
    """'tight' if the body writes `(T *)p` more often than `(T *) p`, 'spaced' for the opposite, else None."""
    rx, names = _cast_re(type_names)
    tight = spaced = 0
    for m in rx.finditer(body):
        words = re.findall(r"[A-Za-z_]\w*", m.group(1))
        if "*" not in m.group(1) or not all(w in TYPE_KW or w in names for w in words):
            continue
        if m.group(2):
            spaced += 1
        else:
            tight += 1
    return "tight" if tight > spaced else "spaced" if spaced > tight else None


def apply_cast_style(body, style, type_names):
    if not style:
        return body
    rx, names = _cast_re(type_names)

    def fix(m):
        words = re.findall(r"[A-Za-z_]\w*", m.group(1))
        if "*" not in m.group(1) or not all(w in TYPE_KW or w in names for w in words):
            return m.group(0)
        return "(" + m.group(1) + ")" + ("" if style == "tight" else " ")
    body = rx.sub(fix, body)
    if style == "tight":
        # join() spaces `&`/`*` after `)` as binary operators: `(T *)& x` -> `(T *)&x` (tidy1104)
        rx2 = re.compile(r"\(((?:(?:const|unsigned|signed|struct|volatile) )*[A-Za-z_]\w*(?: ?\*+)+)\)([&*]) (?=[A-Za-z_(])")

        def fix2(m):
            words = re.findall(r"[A-Za-z_]\w*", m.group(1))
            if not all(w in TYPE_KW or w in names for w in words):
                return m.group(0)
            return "(" + m.group(1) + ")" + m.group(2)
        body = rx2.sub(fix2, body)
    return body


# ------------------------------------------------------------------------------------------------
# the pass


class Tidy:
    def __init__(self, ctx, score, say=print, seed=0):
        self.ctx, self.score_body, self.say = ctx, score, say
        self.rng = random.Random(seed)
        self.builds = 0
        self.log = []                   # [(kind, description)]
        self.pinned = set()             # (id(statement), attribute) already equal to the original's

    def ok(self, root):
        self.builds += 1
        return self.score_body(render_body(root)) == 0

    def trial(self, root, holder, attr, new):
        """Set holder.attr = new; keep it when the score stays 0, else undo."""
        old = getattr(holder, attr)
        setattr(holder, attr, list(new))
        if self.ok(root):
            return True
        setattr(holder, attr, old)
        return False

    # -- 1: revert toward the original ---------------------------------------------------------------

    def guided(self, root, orig_root):
        for m, o in pair_statements(leaves(root), leaves(orig_root)):
            for a in ATTRS:
                mt, ot = getattr(m, a, None), getattr(o, a, None)
                if not mt or not ot:
                    continue
                if mt == ot:
                    self.pinned.add((id(m), a))
                    continue
                if self.trial(root, m, a, ot):
                    self.log.append(("revert", f"{join(mt)}  ->  {join(ot)}"))
                    self.pinned.add((id(m), a))
                    continue
                cur = list(mt)
                for tag, i1, i2, j1, j2 in reversed(SequenceMatcher(None, mt, ot, autojunk=False).get_opcodes()):
                    if tag == "equal":
                        continue
                    new = cur[:i1] + ot[j1:j2] + cur[i2:]
                    if self.trial(root, m, a, new):
                        self.log.append(("hunk", f"{join(cur[i1:i2]) or '(nothing)'}  ->  {join(ot[j1:j2]) or '(nothing)'}"))
                        cur = new
                if getattr(m, a) == ot:
                    self.pinned.add((id(m), a))

    # -- 2: generic normalisations -------------------------------------------------------------------

    def generic(self, root):
        tried = set()
        changed = True
        while changed:
            changed = False
            for holder, attr in expr_slots(root):
                key = (id(holder.s if isinstance(holder, InitSlot) else holder), holder.attr if isinstance(holder, InitSlot) else attr)
                if key in self.pinned:
                    continue
                while True:
                    toks = list(holder.e) if isinstance(holder, InitSlot) else list(getattr(holder, attr))
                    stmt = not isinstance(holder, InitSlot) and getattr(holder, "kind", "") == "expr"
                    for why, new in edits(toks, self.ctx, root, self.rng, stmt):
                        sig = (key, why, tuple(new))
                        if sig in tried or new == toks:
                            continue
                        tried.add(sig)
                        before = join(toks)
                        if isinstance(holder, InitSlot):
                            holder.e = new
                            good = self.ok(root)
                            if not good:
                                holder.e = toks
                        else:
                            good = self.trial(root, holder, attr, new)
                        if good:
                            self.log.append((why, f"{before}  ->  {join(new)}"))
                            changed = True
                            break
                    else:
                        break

    # -- 3: braces ------------------------------------------------------------------------------------

    @staticmethod
    def braces(root, orig_root):
        for m, o in pair_statements(leaves(root), leaves(orig_root)):
            if m.kind in ("if", "while", "for") and m.kind == o.kind:
                m.body.nb = o.body.nb
                if m.kind == "if" and m.els is not None and o.els is not None and m.els.kind != "if" \
                        and o.els.kind != "if":
                    m.els.nb = o.els.nb


def tidy_body(best_body, orig_body, ctx, score, say=print, outer_types=None):
    """Tidy `best_body` (a matching body text) toward `orig_body` (the original text, or None for the generic
    normalisations only). `score(body)` returns the harness score or None on a build failure. Returns
    (body text, report dict). The result is checked once more and falls back to `best_body` if it isn't 0."""
    rep = dict(builds=0, edits=[], status="unchanged")
    try:
        root = parse_body(best_body)
        orig_root = parse_body(orig_body) if orig_body else None
    except (ParseError, RecursionError, IndexError) as e:
        rep["status"] = f"parse error ({e})"
        return best_body, rep
    t = Tidy(ctx, score, say)
    if score(render_body(root)) != 0:
        rep["status"] = "the re-rendered match doesn't score 0; left alone"
        return best_body, rep
    if orig_root is not None:
        t.guided(root, orig_root)
        t.braces(root, orig_root)
    t.generic(root)
    if orig_root is not None:
        t.braces(root, orig_root)
    plain = render_body(root)
    names = ctx.type_names
    style = cast_style(orig_body, names) if orig_body else None
    final = apply_cast_style(render_body(root, nb=orig_root is not None), style, names)
    t.builds += 1
    if score(final) != 0:
        t.builds += 1
        if score(plain) != 0:
            rep["status"] = "final check failed; left alone"
            return best_body, rep
        final = plain
    rep.update(builds=t.builds, edits=t.log, status="tidied" if t.log or final != best_body else "unchanged")
    return final, rep
