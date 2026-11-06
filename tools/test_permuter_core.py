"""Tests for tools/permuter_core parsing fixes (python -m pytest tools/test_permuter_core.py, or run directly)."""
import glob
import os
import random
import sys

sys.path.insert(0, os.path.dirname(__file__))
from permuter_core import cparse  # noqa: E402
from permuter_core.cparse import is_id, join, lex, postfix_paren  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def test_template_call_is_one_token():
    assert lex("At<char>(0x13A8) = 0;") == ["At<char>", "(", "0x13A8", ")", "=", "0", ";"]
    assert lex("lobby->GetGameParams(&At<SLobbyGameParams>(0x131C));")[5] == "At<SLobbyGameParams>"
    assert lex("Field<unsigned short *>(p, 8)")[0] == "Field<unsigned short*>"
    assert is_id("At<char>")


def test_comparisons_stay_comparisons():
    assert lex("if (a < b && c > d) x = 1;") == ["if", "(", "a", "<", "b", "&&", "c", ">", "d", ")", "x", "=", "1", ";"]
    assert lex("while (i < n) i++;")[3] == "<"
    assert lex("x = a < b;")[3] == "<"


def test_postfix_base_gets_parens():
    ctx = None
    assert postfix_paren(lex("(char *)&g"), ctx) == ["(", "(", "char", "*", ")", "&", "g", ")"]
    assert postfix_paren(lex("&g"), ctx) == ["(", "&", "g", ")"]
    assert postfix_paren(lex("p"), ctx) == ["p"]
    assert postfix_paren(lex("(p)"), ctx) == ["(", "p", ")"]


def test_access_simplify_keeps_cast_scope():
    from permuter_core import mutate
    from permuter_core.cparse import S

    s = S("expr", toks=lex("x = *((char *)&g_netSession + 5);"))
    root = S("block", stmts=[s])
    ctx = mutate.Ctx({}, "void", mutate.TypeDB([]), None)
    assert mutate.access_simplify(root, ctx, random.Random(0))
    assert lex(join(s.toks)) == lex("x = ((char *)&g_netSession)[5];")


def test_tidy_mechanical_edits():
    """tidy1104: the doubled-cast and `x = x = e` candidate edits (build-checked by the pass), and the text-only
    `case X:` / `(T *)&x` rendering."""
    from permuter_core import mutate, tidy
    from permuter_core.cparse import S

    db = mutate.TypeDB([])
    db.type_names.add("CFeButtonCtx")
    ctx = mutate.Ctx({}, "void", db, None)
    root = S("block", stmts=[])
    toks = lex("g = ((CFeButtonCtx *)(CFeButtonCtx *)ctxp)->glyph;")
    got = [join(new) for why, new in tidy.edits(toks, ctx, root, random.Random(0), True) if why == "double cast"]
    assert got == [join(lex("g = ((CFeButtonCtx *)ctxp)->glyph;"))], got
    toks = lex("list->head = list->head = tmp3;")
    got = [join(new) for why, new in tidy.edits(toks, ctx, root, random.Random(0), True) if why == "self-chain"]
    assert got == [join(lex("list->head = tmp3;"))], got
    toks = lex("a = b = 0;")
    assert not [1 for why, _ in tidy.edits(toks, ctx, root, random.Random(0), True) if why == "self-chain"]
    lab = S("label", toks=lex("case STATEMSG_ENTER :"))
    assert cparse.render_body(S("block", stmts=[S("switch", cond=lex("m"), body=S("block", stmts=[lab]))])).count(
        "case STATEMSG_ENTER:") == 1
    assert tidy.apply_cast_style("f((CDebugBox *)& box0);", "tight", {"CDebugBox"}) == "f((CDebugBox *)&box0);"
    assert tidy.apply_cast_style("x = (a)& b;", "tight", set()) == "x = (a)& b;"


def test_src_lex_is_stable():
    """lex(join(lex(text))) == lex(text) for every src file: rendering never fuses or splits tokens."""
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        toks = [t for t in lex(open(f, encoding="utf-8", errors="replace").read()) if not cparse.is_special(t)]
        assert lex(join(toks)) == toks, f


def test_lex_msvc_i64_literal():
    """esc565/esc566: `0x...ui64` was lexed as a number plus an identifier `i64`, so the function didn't parse."""
    toks = [t for t in lex("Set(0x94413EA3518C496Cui64, 5i64, 7ui64, 1e5f);") if t.strip()]
    assert toks[2] == "0x94413EA3518C496Cui64" and toks[4] == "5i64" and toks[6] == "7ui64" and toks[8] == "1e5f", toks


if __name__ == "__main__":
    for k, v in list(globals().items()):
        if k.startswith("test_"):
            v()
            print("ok", k)
