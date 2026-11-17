"""Tests for tools/stmtsweep.py (w9a): run detection and the dependency check. Run: python tools/test_stmtsweep.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stmtsweep as S  # noqa: E402

BODY = """// FUNCTION: 0x14B3D0
void CAudioGame1150::Init()
{
    float a = 1.0f;
    Fld<float>(this, 0x530) = 55.0f;
    Fld<float>(this, 0x53C) = 5.5f;
    // comment travels with the statement below
    Fld<int>(this, 0x540) = 3;
    x = y + 1;

    z = x;
    if (z) {
        p = 1;
        q = 2;
    }
    Foo(&w,
        3);
}
""".split("\n")


def A(text, addr=()):
    return S.analyze(text, addr)


class Runs(unittest.TestCase):
    def test_runs(self):
        runs = S.find_runs(BODY)
        shapes = [[" ".join(it.text.split()) for it in r] for r in runs]
        # the declaration and the `if {` end runs; the braces' inner pair is its own run; Foo(..) is alone (min 2)
        self.assertEqual(len(runs), 2)
        self.assertEqual(shapes[0][0], "Fld<float>(this, 0x530) = 55.0f;")
        self.assertEqual(shapes[0][-1], "z = x;")
        self.assertEqual(len(runs[0]), 5)
        self.assertEqual(shapes[1], ["p = 1;", "q = 2;"])
        # the comment line belongs to the statement below it
        it = runs[0][2]
        self.assertTrue(BODY[it.start].strip().startswith("// comment"))
        self.assertEqual([" ".join(i.text.split()) for r in S.find_runs(BODY, 1) for i in r][-1], "Foo(&w, 3);")

    def test_decl_and_control(self):
        self.assertTrue(S.is_decl("float a = 1.0f;"))
        self.assertTrue(S.is_decl("const CVec2 *p = &q;"))
        self.assertTrue(S.is_decl("unsigned int n;"))
        self.assertFalse(S.is_decl("a = b;"))
        self.assertFalse(S.is_decl("p->x = 1;"))
        self.assertFalse(S.is_decl("Fld<int>(this, 4) = 1;"))
        lines = ["void f()", "{", "  a = 1;", "  b = 2;", "  return;", "  c = 3;", "  d = 4;", "}"]
        self.assertEqual([len(r) for r in S.find_runs(lines)], [2, 2])

    def test_variant_layout(self):
        runs = S.find_runs(BODY)
        run = runs[0]
        out = S.build_variant(BODY, run, (1, 0, 2, 3, 4))
        text = "\n".join(out)
        self.assertLess(text.index("0x53C"), text.index("0x530"))
        self.assertEqual(len(out), len(BODY))
        self.assertIn("\n\n    z = x;", text)   # blank gap kept in place


class Deps(unittest.TestCase):
    def c(self, a, b, addr=(), alias="text"):
        return S.conflict(A(a, addr), A(b, addr), addr, alias)

    def test_ident(self):
        self.assertTrue(self.c("x = 1;", "y = x;"))
        self.assertTrue(self.c("y = x;", "x = 1;"))
        self.assertTrue(self.c("x = 1;", "x = 2;"))
        self.assertTrue(self.c("x += 1;", "y = x;"))
        self.assertTrue(self.c("x++;", "y = x;"))
        self.assertFalse(self.c("x = 1;", "y = 2;"))
        self.assertFalse(self.c("x = a;", "y = a;"))

    def test_memory(self):
        self.assertFalse(self.c("Fld<float>(this, 0x53C) = 15.0f;", "Fld<float>(this, 0x544) = 5.5f;"))
        self.assertTrue(self.c("Fld<float>(this, 0x53C) = 15.0f;", "Fld<int>(this, 0x53C) = 5;"))
        self.assertTrue(self.c("Fld<float>(this, 0x53C) = 1.0f;", "v = Fld<float>(this, 0x53C);"))
        self.assertTrue(self.c("Fld<float>(this, 0x53C) = 1.0f;", "Fld<float>(this, i) = 2.0f;"))
        self.assertFalse(self.c("a->x = 1;", "a->y = 2;"))
        self.assertTrue(self.c("a->x = 1;", "b = a->x;"))
        self.assertTrue(self.c("a->x = 1;", "a->x.q = 2;"))
        self.assertTrue(self.c("a[i] = 1;", "a[j] = 2;"))
        self.assertFalse(self.c("a[1] = 1;", "a[2] = 2;"))
        self.assertTrue(self.c("*(p + 4) = 1;", "q->x = 2;"))      # computed address: unknown target
        self.assertFalse(self.c("*p = 1;", "q->x = 2;"))            # text mode: different roots are distinct
        self.assertTrue(self.c("p->v = x * 2;", "x = 3;"))
        self.assertFalse(self.c("p->v = 1;", "x = 3 * y;"))      # binary * is not a deref
        self.assertTrue(self.c("a->x = 1;", "b->y = 2;", alias="strict"))

    def test_value_fields(self):
        self.assertFalse(self.c("v.x = a.x;", "v.y = a.y;"))
        self.assertTrue(self.c("v.x = 1;", "w = v.x;"))
        self.assertTrue(self.c("v.x = 1;", "v = w;"))
        self.assertTrue(self.c("v.x = 1;", "Foo(v);"))
        self.assertTrue(self.c("v.x = 1;", "v.x += 2;"))
        self.assertFalse(self.c("v.x = 1;", "p->y = 2;"))
        self.assertTrue(self.c("v.x = 1;", "p->y = 2;", addr={"v"}))   # &v is taken: p may point at it
        self.assertFalse(self.c("*a = 1.0f;", "*b = 1.0f;"))
        self.assertTrue(self.c("*a = 1.0f;", "*a = 2.0f;"))
        self.assertTrue(self.c("*a = 1.0f;", "*(p + 1) = 2.0f;"))

    def test_loose(self):
        self.assertFalse(self.c("Foo(1);", "p->x = 2;", alias="loose"))
        self.assertTrue(self.c("Foo(1);", "Bar(2);", alias="loose"))
        self.assertTrue(self.c("p->x = 1;", "y = p->x;", alias="loose"))
        self.assertTrue(self.c("x = 1;", "y = x;", alias="loose"))

    def test_calls(self):
        self.assertTrue(self.c("Foo(1);", "Bar(2);"))
        self.assertTrue(self.c("Foo(1);", "p->x = 2;"))
        self.assertFalse(self.c("Foo(1);", "x = 2;"))
        self.assertTrue(self.c("Foo(&w);", "w = 2;", addr={"w"}))
        self.assertTrue(self.c("Foo(1);", "w = 2;", addr={"w"}))   # a call may write an address-taken local
        self.assertFalse(self.c("v = CVec2(1.0f, 2.0f);", "x = 2;"))   # constructors are not calls
        self.assertFalse(self.c("x = (float)y;", "z = sizeof(int);"))
        self.assertTrue(self.c("this->m_a = 1;", "b = m_a;"))

    def test_moves(self):
        st = [A("Fld<float>(this, 0x530) = 55.0f;"), A("Fld<float>(this, 0x53C) = 5.5f;"),
              A("Fld<int>(this, 0x540) = 3;"), A("x = y;"), A("y = 2;")]
        mv = S.moves(st)
        got = {(i, j) for i, j, _ in mv}
        self.assertIn((0, 1), got)            # (1, 0) is the same variant and is dropped
        self.assertIn((0, 2), got)
        self.assertIn((0, 3), got)            # x = y is independent of the stores
        self.assertNotIn((3, 4), got)         # y = 2 after x = y would change... x = y reads y, y = 2 writes y
        self.assertNotIn((4, 3), got)
        # adjacent swaps are one variant, not two
        orders = [o for _, _, o in mv]
        self.assertEqual(len(orders), len(set(orders)))


if __name__ == "__main__":
    unittest.main()
