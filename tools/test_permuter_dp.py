"""Tests for tools/permuter_dp.py (perm2): header trimming, names, splicing. No decomp-permuter needed, except the
last test, which is skipped when it isn't installed.

    python tools/test_permuter_dp.py
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import permuter_dp as dp  # noqa: E402
import permuter_gen  # noqa: E402


class T(unittest.TestCase):
    def test_func_name(self):
        self.assertEqual(dp.func_name("bool CB3HUDCrashStyle::Init(int player, int anchor, int flags)"),
                         "CB3HUDCrashStyle::Init")
        # __declspec(noinline) once gave the name `__declspec` (ai/aiplanner 0x175930)
        self.assertEqual(dp.func_name("extern inline __declspec(noinline) float CRoadSeg::Distance(unsigned short n)"),
                         "CRoadSeg::Distance")
        self.assertEqual(dp.func_name("#pragma optimize(\"\", on)\nstatic void Foo(void)"), "Foo")

    def test_splice_finds_definition_not_call(self):
        # a body calling Base::Init( must not be taken for the definition (hud/crashstyle 0x4F020: 0/8 spliced)
        v = "bool C::Init(int a)\n{\n  B::Init(a);\n  return true;\n}\n"
        body, why = dp.splice(v, "C::Init")
        self.assertIsNone(why)
        self.assertTrue(body.startswith("{") and "B::Init(a)" in body)

    def test_splice_helper(self):
        v = "static int helper(int x)\n{\n  return x;\n}\n\nint f(int a)\n{\n  return helper(a);\n}\n"
        self.assertEqual(dp.splice(v, "f"), (None, "helper"))

    def test_without_bodies(self):
        t = "struct S { int a; void m() { a = 1; } };\nint f(int x) { return x; }\nint g = 3;\n"
        out = dp.without_bodies(t)
        self.assertIn("int f(int x);", out)
        self.assertIn("int a;", out)
        self.assertNotIn("return x", out)
        self.assertNotIn("a = 1", out)

    def test_trim_keeps_used_chain(self):
        hdr = "struct A { int x; };\nstruct B { A a; };\nstruct C { int unused; };\nint g(B *b);\n"
        out = dp.trimmed_header(hdr, "int f(B *p) { return g(p); }")
        self.assertIn("struct A", out)
        self.assertIn("struct B", out)
        self.assertNotIn("struct C", out)

    def test_pointer_to_array_param_is_no_call(self):
        # render/viewrender 0x41480: `T (*q)[4]` made type_names think T was a function, so T got no typedef
        hdr = "struct V { float x; };\nvoid Two(V (*q)[4], int w);\n"
        self.assertIn("typedef struct V V;", permuter_gen.type_names(hdr, ""))

    @unittest.skipUnless(dp.dp_dir(), "decomp-permuter not installed")
    def test_generator_roundtrip(self):
        g = dp.Generator(dp.dp_dir())
        try:
            vs, err = g.batch({"header": "struct S { int a; int b; };", "function": "f", "family": "base",
                               "source": "int f(S *s, int k)\n{\n  int t = s->a + k;\n  return t * s->b;\n}\n",
                               "seed": 1, "count": 4})
        finally:
            g.close()
        self.assertIsNone(err)
        self.assertTrue(vs)
        self.assertTrue(all(dp.splice(v, "f")[0] for v in vs))

    @unittest.skipUnless(dp.dp_dir(), "decomp-permuter not installed")
    def test_generator_ui64_literal(self):
        # esc565/esc566: a 64-bit `0x...ui64` literal in the body (gamemodes/crashmode SetState(0x94413EA3518C496Cui64, 0))
        g = dp.Generator(dp.dp_dir())
        try:
            vs, err = g.batch({"header": "struct S { int a; };\nvoid Set(unsigned __int64 k, int n);",
                               "function": "f", "family": "base",
                               "source": "void f(S *s)\n{\n  if (s->a)\n    Set(0x94413EA3518C496Cui64, 0);\n"
                                         "  Set(0x5A48FEB638600000ui64, s->a);\n}\n",
                               "seed": 1, "count": 4})
        finally:
            g.close()
        self.assertIsNone(err)
        self.assertTrue(vs)
        self.assertTrue(all("ui64" in v and "ULL" not in v for v in vs))


if __name__ == "__main__":
    unittest.main(verbosity=1)
