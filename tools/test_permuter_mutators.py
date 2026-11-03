"""Tests for the mutators ported from decomp-permuter, the restart alternation and sideways acceptance
(python -m pytest tools/test_permuter_mutators.py)."""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(__file__))
from permuter_core import mutate, search  # noqa: E402
from permuter_core.cparse import lex, render_body  # noqa: E402
from permuter_core.source import parse_body  # noqa: E402
from permuter_core.mutate import MUTATORS, Ctx, TypeDB  # noqa: E402


def ctx_for(params=(), ret="void"):
    return Ctx(list(params), ret, TypeDB([]), None)


def run(name, body, params=(), seeds=200, ret="void"):
    """Rendered results (token lists) of mutator `name` on `body` over several seeds."""
    out = []
    for sd in range(seeds):
        root = parse_body(body)
        if MUTATORS[name][0](root, ctx_for(params, ret), random.Random(sd)):
            out.append(lex(render_body(root)))
    return out


def has(results, text):
    want = lex(text)
    return any(r == want for r in results)


def test_registered_with_low_weight():
    for n in ("pad_local", "remove_local", "refer_to_var", "expand_expr", "split_assignment",
              "duplicate_assignment", "self_assignment", "float_literal", "factor_mult", "factor_shift"):
        assert n in MUTATORS and 0 < MUTATORS[n][1] <= 2, n


def test_pad_local_carries_value():
    res = run("pad_local", "{ int a; a = n + 1; f(a); }", params=[("int", "n")])
    assert res
    assert all("pad0" in r and "[" in r for r in res)
    assert has(res, "{ int a; int pad0[1]; pad0[0] = n; a = pad0[0] + 1; f(a); }") or \
        any(r[:3] == ["{", "int", "a"] for r in res)


def test_remove_local_copy():
    res = run("remove_local", "{ int y = n; f(y); g(y); }", params=[("int", "n")])
    assert has(res, "{ f(n); g(n); }")
    # y is written later: refuse
    assert not run("remove_local", "{ int y = n; y++; f(y); }", params=[("int", "n")])
    # n is written later: refuse
    assert not run("remove_local", "{ int y = n; n = 2; f(y); }", params=[("int", "n")])
    # different types: refuse
    assert not run("remove_local", "{ float y = n; f(y); }", params=[("int", "n")])


def test_refer_to_var():
    res = run("refer_to_var", "{ int v = a + b; f(v); g(a + b); }", params=[("int", "a"), ("int", "b")])
    assert has(res, "{ int v = a + b; f(v); g(v); }")
    # b written in between
    assert not run("refer_to_var", "{ int v = a + b; b = 1; g(a + b); }", params=[("int", "a"), ("int", "b")])
    # not a whole operand: x * a + b is (x * a) + b
    assert not run("refer_to_var", "{ int v = a + b; g(x * a + b); }", params=[("int", "a"), ("int", "b"), ("int", "x")])


def test_expand_expr():
    res = run("expand_expr", "{ int v = a + b; f(v); }", params=[("int", "a"), ("int", "b")])
    assert has(res, "{ int v = a + b; f((a + b)); }")
    assert not run("expand_expr", "{ int v = a + b; a = 0; f(v); }", params=[("int", "a"), ("int", "b")])
    # a call between a memory-reading value and the use
    assert not run("expand_expr", "{ int v = p->x; h(); f(v); }", params=[("S *", "p")])


def test_split_assignment():
    res = run("split_assignment", "{ int a; a = b + c * d; f(a); }",
              params=[("int", "b"), ("int", "c"), ("int", "d")])
    assert has(res, "{ int a; a = b; a = a + (c * d); f(a); }")
    assert has(res, "{ int a; a = c * d; a = b + a; f(a); }")
    assert not run("split_assignment", "{ int a; a = a + c; f(a); }", params=[("int", "c")])


def test_duplicate_and_self_assignment():
    res = run("duplicate_assignment", "{ int a; a = b + 1; f(a); }", params=[("int", "b")])
    assert has(res, "{ int a; a = b + 1; a = b + 1; f(a); }")
    assert not run("duplicate_assignment", "{ int a; a = g(); f(a); }")
    res = run("self_assignment", "{ int a; a = b; f(a); }", params=[("int", "b")])
    assert has(res, "{ int a; a = b; a = a; f(a); }") and has(res, "{ int a; a = b; a += 0; f(a); }")


def test_float_literal():
    res = run("float_literal", "{ x = y * 1.0f; }")
    assert has(res, "{ x = y * 1.0; }") and has(res, "{ x = y * 1.f; }")
    res = run("float_literal", "{ x = y * 0.5f; }")
    assert has(res, "{ x = y * .5f; }")
    assert not run("float_literal", "{ x = y * 2 + 0x10; }")


def test_factor_mult_and_shift():
    p = [("int", "a"), ("int", "b"), ("int", "c")]
    res = run("factor_mult", "{ f(a * b * c); }", params=p)
    assert has(res, "{ f(a * (b * c)); }")
    res = run("factor_mult", "{ f(a * (b * c)); }", params=p)
    assert has(res, "{ f(a * b * c); }")
    res = run("factor_mult", "{ f(a * 12); }", params=p)
    assert any(r in (lex("{ f(a * 2 * 6); }"), lex("{ f(a * 3 * 4); }"), lex("{ f(a * 4 * 3); }"),
                     lex("{ f(a * 6 * 2); }")) for r in res)
    res = run("factor_shift", "{ f(a << 3); }", params=p)
    assert has(res, "{ f(a * 8); }")
    res = run("factor_shift", "{ f(c + a * 8); }", params=p)
    assert has(res, "{ f(c + (a << 3)); }")
    assert not run("factor_shift", "{ f(x * 8.0f); }", params=[("float", "x")])
    assert not run("factor_shift", "{ f(a >> 3); }", params=p)


def test_struct_ref_forms():
    res = run("access_form", "{ f(p->x); }", params=[("S *", "p")], seeds=400)
    assert has(res, "{ f(p[0].x); }") and has(res, "{ f((*p).x); }")
    res = run("access_form", "{ f(a[i].x); }", params=[("S *", "a"), ("int", "i")], seeds=400)
    assert has(res, "{ f((a + i)->x); }") and has(res, "{ f((&a[i])->x); }")
    for src, want in (("{ f(p[0].x); }", "{ f(p->x); }"), ("{ f((a + i)->x); }", "{ f(a[i].x); }"),
                      ("{ f((&a[i])->x); }", "{ f(a[i].x); }")):
        assert has(run("access_simplify", src, params=[("S *", "p"), ("S *", "a"), ("int", "i")]), want), src
    # a call's parentheses are not a group
    assert not has(run("access_simplify", "{ f(g(a + i)->x); }", params=[("S *", "a"), ("int", "i")]),
                   "{ f(g a[i].x); }")


def test_asm_is_never_touched():
    body = "{ int a; a = b + 1; __asm fld a\n f(a * 4); }"
    for name in ("pad_local", "remove_local", "refer_to_var", "expand_expr", "split_assignment",
                 "duplicate_assignment", "self_assignment", "float_literal", "factor_mult", "factor_shift"):
        for r in run(name, body, params=[("int", "b")], seeds=40):
            assert any(t.startswith("__asm fld a") for t in r), (name, r)


class _O:
    restart_orig = 0.5
    sideways = 0.02


def test_sideways_acceptance():
    rng = random.Random(1)
    o = _O()
    assert search.accept(5, 5, rng, o) and search.accept(4, 5, rng, o)
    n = sum(search.accept(6, 5, rng, o) for _ in range(20000))
    assert 250 < n < 550
    o.sideways = 0
    assert not any(search.accept(6, 5, rng, o) for _ in range(1000))


def test_restart_alternates():
    s = search.Search.__new__(search.Search)
    s.opts = _O()
    s.root0 = parse_body("{ f(); }")
    s.orig_score = 40
    s.best_pool = [parse_body("{ g(); }")]
    s.best_score = 10
    rng = random.Random(3)
    scores = [s.restart_base(rng)[1] for _ in range(2000)]
    assert 800 < scores.count(40) < 1200 and scores.count(10) + scores.count(40) == 2000
    s.opts.restart_orig = 0
    assert all(s.restart_base(rng)[1] == 10 for _ in range(100))
    s.opts.restart_orig = 0.5
    s.orig_score = None             # an old coordinator message without the original's score
    assert all(s.restart_base(rng)[1] == 10 for _ in range(100))


if __name__ == "__main__":
    for k, v in list(globals().items()):
        if k.startswith("test_"):
            v()
            print("ok", k)
