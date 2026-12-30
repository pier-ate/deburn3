"""Tests of tools/filesplit.py and tools/filemerge.py on small texts (no files, no compiler): python tools/test_filesplit.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import filemerge  # noqa: E402
from filesplit import Refused, kind, pieces, prototype, seated, split  # noqa: E402

A = '''// head
#include "a.h"
#include "b.h"

#define PART(x) (x)
static const int kOne = 1;
static const int kTwo = 2;
class CState;
class CMine : public CState { public: void Go(); };
int g_shared = 3;
int g_only = 4;
static inline int Twice(int a) { return a * 2; }

// FUNCTION: 0x00001000
int First() { return kOne + g_shared; }

// FUNCTION: 0x00001010 ?Get@CX@@
HEADER_INLINE(int CX::Get())

// FUNCTION: 0x00001020
// text
void CMine::Go() { g_shared = Twice(g_only) + PART(kTwo); }
'''


class T(unittest.TestCase):
    def test_pieces(self):
        p = pieces(A)
        self.assertEqual("".join(p), A)
        self.assertEqual(sum("// FUNCTION" in x for x in p), 3)
        t = "#pragma inline_depth(0)\n// FUNCTION: 0x00001000\nint F() { return 1; }\n#pragma inline_depth()\nint g;\n"
        self.assertEqual(len(pieces(t)), 2)

    def test_kind(self):
        for t, k in (("int g_a[3];\n", "object"), ("extern int g_a;\n", "copy"), ("extern const int g_a[2] = { 1, 2 };\n", "object"), ("static int s_n;\n", "static"),
                     ("static const float k = 1.0f;\n", "copy"), ("void F(int a);\n", "copy"), ("void F(int a) { }\n", "function"), ("static int F() { return 1; }\n", "copy"),
                     ("#define X 1\n", "directive"), ("struct A; struct B;\n", "copy"), ("#pragma once\n", "pragma"), ("static void (*volatile g_fp)();\n", "static")):
            self.assertEqual(kind(t), k, t)

    def test_split(self):
        old, new, notes = split(A, {0x1020}, "// new\n")
        for t in ('#include "a.h"', "class CMine", "kTwo", "Twice", "int g_only = 4;", "extern int g_shared;", "#define PART"):
            self.assertIn(t, new)
        self.assertNotIn("kOne", new)
        self.assertNotIn("First", new)
        for t in ("class CMine", "kTwo", "Twice", "g_only", "0x00001020"):
            self.assertNotIn(t, old)
        for t in ("int g_shared = 3;", "First", "HEADER_INLINE"):
            self.assertIn(t, old)

    def test_static_of_both(self):
        t = "static int s_n;\n// FUNCTION: 0x00001000\nint A() { return s_n; }\n// FUNCTION: 0x00001010\nint B() { return ++s_n; }\n"
        self.assertRaises(Refused, split, t, {0x1010}, "")

    def test_order(self):
        t = "// FUNCTION: 0x00001030\nint C() { return 1; }\n// FUNCTION: 0x00001010\nint B() { return C(); }\n// FUNCTION: 0x00001000\nint A() { return 0; }\n"
        new = split(t, {0x1030, 0x1010}, "")[1]
        self.assertLess(new.index("int C();"), new.index("int B()"))
        self.assertLess(new.index("int B()"), new.index("0x00001030"))

    def test_prototype(self):
        self.assertEqual(prototype("int F(int a)\n{ return a; }\n"), "int F(int a);\n")
        self.assertEqual(prototype("extern const int g_a[2] = { 1, 2 };\n"), "extern const int g_a[2];\n")

    def test_merge(self):
        a = '#include "a.h"\n#include "x.h"\nextern int g_n;\n// FUNCTION: 0x00001000\nint A() { return g_n; }\n'
        b = '#include "a.h"\nextern int g_n;\n// FUNCTION: 0x00002000\nint B() { return g_n; }\n'
        t = filemerge.source(a, b, "a")
        self.assertEqual((t.count("extern int g_n;"), t.count('"a.h"'), t.count('"x.h"')), (1, 1, 1))
        self.assertLess(t.index("0x00001000"), t.index("0x00002000"))
        t = filemerge.source(b, a, "b")
        self.assertLess(t.index("0x00001000"), t.index("0x00002000"))
        self.assertEqual(t.count("extern int g_n;"), 1)

    def test_defines(self):
        self.assertEqual(filemerge.defines("void CX::Go(int a, int b) { }\n"), {"CX::Go/2"})
        self.assertEqual(filemerge.defines("float g_a, g_b;\n"), {"g_a", "g_b"})
        self.assertEqual(filemerge.defines("extern int g_a;\n"), set())

    def test_q5x(self):
        # one pair of inline_depth around two functions, an annotation in front of a declaration, a plain function of the other half
        t = ("#pragma inline_depth(0)\n// FUNCTION: 0x00001000\nvoid One()\n{\n}\n// FUNCTION: 0x00002000\nvoid Two()\n{\n    One();\n}\n#pragma inline_depth()\n"
             "// FUNCTION: 0x00003000\n// text\nextern int g_x;\n\nvoid Three()\n{\n    g_x = 1;\n}\n")
        old, new, _ = split(t, {0x2000}, "// h\n")
        self.assertIn("void One();", new)
        self.assertEqual(new.count("inline_depth(0)"), new.count("inline_depth()"))
        self.assertNotIn("Two", old)
        s = seated(pieces("// FUNCTION: 0x00003000\n// text\nextern int g_x;\n\nvoid Three()\n{\n}\n"))
        self.assertLess("".join(s).index("g_x"), "".join(s).index("FUNCTION"))

    def test_else_brace(self):
        t = "void A()\n{\n#if X\n    if (a) {\n#else\n    if (b) {\n#endif\n    }\n}\nstruct S\n{\n    int i;\n};\n"
        self.assertEqual(len(pieces(t)), 2)


if __name__ == "__main__":
    unittest.main()
