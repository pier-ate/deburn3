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


def test_src_lex_is_stable():
    """lex(join(lex(text))) == lex(text) for every src file: rendering never fuses or splits tokens."""
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        toks = [t for t in lex(open(f, encoding="utf-8", errors="replace").read()) if not cparse.is_special(t)]
        assert lex(join(toks)) == toks, f


if __name__ == "__main__":
    for k, v in list(globals().items()):
        if k.startswith("test_"):
            v()
            print("ok", k)
