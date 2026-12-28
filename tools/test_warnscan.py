"""Tests for warnscan.py's warning parsing and FUNCTION attribution (esc635).

python tools/test_warnscan.py
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import warnscan as W  # noqa: E402


class Parse(unittest.TestCase):
    def test_c4701_line(self):   # real esc634 row (0x111CD0)
        out = W.parse_warnings(
            "entitytable.cpp\n"
            "c:\\users\\x\\src\\vehicle\\entitytable.cpp(2938) : warning C4701: local variable 'fA' may be used "
            "without having been initialized\n")
        self.assertEqual(len(out), 1)
        path, line, num, msg = out[0]
        self.assertTrue(path.endswith("entitytable.cpp"))
        self.assertEqual((line, num), (2938, 4701))
        self.assertEqual(W.VAR_RE.search(msg).group(1), "fA")

    def test_other_lines_ignored(self):
        out = W.parse_warnings("Microsoft (R) C/C++ Optimizing Compiler\n"
                               "x.cpp(3) : error C2065: 'q' : undeclared identifier\n"
                               "x.cpp(4) : warning C4706: assignment within conditional expression\n")
        self.assertEqual([o[2] for o in out], [4706])


class ForScope(unittest.TestCase):   # esc635: the note line says which definition VC7.1 picked
    OUT = ("fs.cpp(7) : warning C4288: nonstandard extension used : 'i' : loop control variable declared in the "
           "for-loop is used outside the for-loop scope; it conflicts with the declaration in the outer scope\n"
           "        fs.cpp(6) : definition of 'i' used\n"
           "        fs.cpp(4) : definition of 'i' ignored\n")
    LINES = ["extern int ext[16];", "int Probe(int n) {", "{",
             "    for (int i = 0; i < n; i++) ext[i] = 0;", "", "    int i = ext[15] + 7;", "    return ext[i];"]

    def test_used_line_folded(self):
        out = W.parse_warnings(self.OUT)
        self.assertEqual(len(out), 1)
        self.assertIn("[used L6]", out[0][3])

    def test_later_declaration_is_benign(self):
        self.assertFalse(W.c4288_risky(self.LINES, W.parse_warnings(self.OUT)[0][3]))

    def test_for_variable_is_risky(self):
        self.assertTrue(W.c4288_risky(self.LINES, "... [used L4]"))
        self.assertTrue(W.c4288_risky(self.LINES, "no note line"))


class Attribute(unittest.TestCase):
    LINES = ["#include <x.h>",
             "// FUNCTION: 0x00111cd0 ?Func_111CD0@@YAXXZ (NONMATCHING)",
             "void Func_111CD0() {",
             "    float fA;",
             "}",
             "// FUNCTION: 0x17DD20 Func_17DD20",
             "void Func_17DD20() {}"]

    def test_enclosing(self):
        self.assertEqual(W.enclosing_function(self.LINES, 4), (0x111CD0, "?Func_111CD0@@YAXXZ"))
        self.assertEqual(W.enclosing_function(self.LINES, 7), (0x17DD20, "Func_17DD20"))

    def test_before_any_function(self):
        self.assertEqual(W.enclosing_function(self.LINES, 1), (None, ""))

    def test_annotation_line_itself(self):
        self.assertEqual(W.enclosing_function(self.LINES, 2)[0], 0x111CD0)


if __name__ == "__main__":
    unittest.main()
