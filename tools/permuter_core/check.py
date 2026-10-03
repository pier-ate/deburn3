"""Cheap static checks on a mutated statement tree, run before a variant goes to the compiler.

Each check catches a class of mistakes the mutators can make and that a compiler would reject: unbalanced
brackets, a local used before (or outside) its declaration, a name declared twice in one scope, a
declaration with an initialiser jumped over by a `case` label, a `const` local that is written or not
initialised, `return` with or without a value against the function's return type, and `break`/`continue`
outside a loop. It knows C/C++ only, no compiler or project.

`problem(root, ctx, outer)` returns None for a plausible tree or a short reason string; `outer` is the set of
names visible from outside the body (globals, fields, functions) that a local may shadow.
"""
from .cparse import ASSIGN_OPS, is_id, walk
from .typeinfo import local_decls

PAIRS = {")": "(", "]": "[", "}": "{"}


def balanced(toks):
    st = []
    for t in toks:
        if t in ("(", "[", "{"):
            st.append(t)
        elif t in PAIRS:
            if not st or st.pop() != PAIRS[t]:
                return False
    return not st


def _exprs(s):
    for attr in ("toks", "cond", "init", "inc"):
        v = getattr(s, attr)
        if v:
            yield attr, v


def _uses(v):
    """Identifiers read or written (not member names after . -> ::, nor a qualifier before ::)."""
    for k, t in enumerate(v):
        if is_id(t) and not (k > 0 and v[k - 1] in (".", "->", "::")) and not (k + 1 < len(v) and v[k + 1] == "::"):
            yield k, t


def _writes(v, name):
    for k, t in _uses(v):
        if t != name:
            continue
        if k + 1 < len(v) and (v[k + 1] in ASSIGN_OPS or v[k + 1] in ("++", "--")):
            return True
        if k > 0 and v[k - 1] in ("++", "--"):
            return True
    return False


class _Checker:
    def __init__(self, root, ctx, outer):
        self.ctx = ctx
        self.root = root
        params = {n for _, n in ctx.params}
        self.declared = set()
        for s in walk(root):
            for attr, v in _exprs(s):
                if s.kind == "decl" or (s.kind == "for" and attr == "init"):
                    self.declared |= {n for _, n in local_decls(v)}
        # names that would be an error if used outside their declaration's scope: locals that can't
        # silently resolve to something outside the body
        self.tracked = self.declared - set(outer) - params
        self.consts = {}
        self.has_goto = any(s.kind == "goto" for s in walk(root))

    def run(self):
        params = {n for _, n in self.ctx.params}
        return self.block(self.root.stmts, [set(params)], loop=0, switch=0, top=True)

    def check_expr(self, v, scopes):
        if not balanced(v):
            return "unbalanced brackets"
        for _, t in _uses(v):
            if t in self.tracked and not any(t in sc for sc in scopes):
                return f"'{t}' used outside its declaration"
            if t in self.consts and _writes(v, t) and any(t in sc for sc in scopes):
                return f"const '{t}' written"
        return None

    def declare(self, v, scopes):
        for ty, n in local_decls(v):
            if n in scopes[-1]:
                return f"'{n}' declared twice"
            # the initialiser is checked before the name enters scope
            scopes[-1].add(n)
            if ty.startswith("const ") and not ty.rstrip().endswith("*"):
                if "=" not in v:
                    return f"const '{n}' without an initialiser"
                self.consts[n] = True
            else:
                self.consts.pop(n, None)
        return None

    def block(self, stmts, scopes, loop, switch, top=False, is_switch_body=False):
        scopes = scopes + [set()] if not top else scopes
        if top:
            scopes = scopes + [set()]
        for i, s in enumerate(stmts):
            r = self.stmt(s, scopes, loop, switch)
            if r:
                return r
            if s.kind == "decl" and "=" in s.toks and (is_switch_body or self.has_goto):
                later = {tuple(x.toks) for r in stmts[i + 1:] for x in walk(r) if x.kind == "label"}
                if is_switch_body and any(t[0] in ("case", "default") for t in later):
                    return "an initialised declaration jumped over by a case label"
                gotos = {tuple(x.toks) + (":",) for r in stmts[:i] for x in walk(r) if x.kind == "goto"}
                if gotos & later:
                    return "an initialised declaration jumped over by a goto"
        return None

    def stmt(self, s, scopes, loop, switch):
        k = s.kind
        if k == "block":
            return self.block(s.stmts, scopes, loop, switch)
        if k == "decl":
            eq = s.toks.index("=") if "=" in s.toks else len(s.toks)
            if not balanced(s.toks):
                return "unbalanced brackets"
            # every declarator enters scope before the initialisers are checked (`int a = 1, b = a;`)
            return self.declare(s.toks, scopes) or self.check_expr(s.toks[eq:], scopes)
        if k in ("expr", "goto"):
            return self.check_expr(s.toks or [], scopes)
        if k == "return":
            if self.ctx.void and s.toks:
                return "return with a value in a void function"
            if not self.ctx.void and not s.toks:
                return "return without a value"
            return self.check_expr(s.toks or [], scopes)
        if k in ("break", "continue"):
            if k == "continue" and not loop or k == "break" and not (loop or switch):
                return f"{k} outside a loop"
            return None
        if k == "if":
            r = self.check_expr(s.cond, scopes) or self.block(s.body.stmts, scopes, loop, switch)
            if r or s.els is None:
                return r
            return self.stmt(s.els, scopes, loop, switch) if s.els.kind == "if" else \
                self.block(s.els.stmts, scopes, loop, switch)
        if k in ("while", "do"):
            if k == "while":
                return self.check_expr(s.cond, scopes) or self.block(s.body.stmts, scopes, loop + 1, switch)
            return self.block(s.body.stmts, scopes, loop + 1, switch) or self.check_expr(s.cond, scopes)
        if k == "for":
            inner = scopes + [set()]
            if s.init:
                if local_decls(s.init):
                    eq = s.init.index("=") if "=" in s.init else len(s.init)
                    r = self.declare(s.init, inner) or self.check_expr(s.init[eq:], inner)
                else:
                    r = self.check_expr(s.init, inner)
                if r:
                    return r
            return (self.check_expr(s.cond or [], inner) or self.check_expr(s.inc or [], inner)
                    or self.block(s.body.stmts, inner, loop + 1, switch))
        if k == "switch":
            return self.check_expr(s.cond, scopes) or self.block(s.body.stmts, scopes, loop, switch + 1,
                                                                  is_switch_body=True)
        return None


def problem(root, ctx, outer=()):
    """None if the tree passes the static checks, else a short reason."""
    try:
        return _Checker(root, ctx, outer).run()
    except (IndexError, ValueError, KeyError, AttributeError, RecursionError):
        return None
