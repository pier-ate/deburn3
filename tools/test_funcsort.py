"""Unit tests for tools/funcsort.py and tools/cutfunc.py: python tools/test_funcsort.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cutfunc  # noqa: E402
import funcsort  # noqa: E402

HEAD = '#include "a.h"\n\nextern "C" {\n\nint g_x;\n\n'
HELPER = "// adds one\nstatic int Plus(int a)\n{\n    return a + 1;   // }\n}\n\n"
MACRO = "#define TWICE(a) \\\n    ((a) * 2)\n\n"
F1 = "// FUNCTION: 0x00001000 _First\nint First(void)\n{\n    return Plus(1);\n}\n\n"
F2 = "// FUNCTION: 0x00002000 _Second (a note; with a semicolon)\nint Second(void)\n{\n    return TWICE(Plus(2));\n}\n\n"
F3 = "// FUNCTION: 0x00003000 _Third\nint Third(void)\n{\n    return g_x;\n}\n\n"


class Items(unittest.TestCase):
    def test_items_are_the_file(self):
        t = HEAD + HELPER + MACRO + F2 + F1 + "}\n"
        self.assertEqual("".join(funcsort.items(t)), t)
        self.assertEqual(sum(1 for i in funcsort.items(t) if funcsort.ANN.search(i)), 2)

    def test_declares(self):
        self.assertEqual(funcsort.declares(HELPER), {"Plus"})
        self.assertEqual(funcsort.declares(MACRO), {"TWICE"})


class Resort(unittest.TestCase):
    def test_sorted_file_is_unchanged(self):
        t = HEAD + HELPER + F1 + MACRO + F2 + F3 + "}\n"
        self.assertEqual(funcsort.resort(t), (t, 0))

    def test_functions_move_and_take_what_they_need(self):
        t = HEAD + F3 + HELPER + MACRO + F2 + F1 + "}\n"
        new, moved = funcsort.resort(t)
        self.assertEqual(new, HEAD + HELPER + F1 + MACRO + F2 + F3 + "}\n")
        self.assertEqual(moved, 2)          # Second stays the middle one
        self.assertEqual(sorted(funcsort.items(new)), sorted(funcsort.items(t)))    # nothing lost, nothing doubled


class Cut(unittest.TestCase):
    T = HEAD + F1.replace("Plus(1)", "1") + HELPER + MACRO + F2 + F3 + "}\n"

    def test_own_helpers_go_too(self):
        new, gone = cutfunc.cut(self.T, {0x2000})
        self.assertEqual(new, HEAD + F1.replace("Plus(1)", "1") + F3 + "}\n")
        self.assertEqual(len(gone), 3)

    def test_a_shared_helper_stays(self):
        t = HEAD + F1.replace("Plus(1)", "1") + HELPER + F2.replace("TWICE", "") + F3.replace("g_x", "Plus(g_x)") + "}\n"
        new, gone = cutfunc.cut(t, {0x2000})
        self.assertIn("static int Plus", new)
        self.assertEqual(len(gone), 1)

    def test_unknown_function(self):
        self.assertRaises(ValueError, cutfunc.cut, self.T, {0x5000})


if __name__ == "__main__":
    unittest.main()
