"""Tests of tools/partmember.py: python tools/test_partmember.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import partmember as pm  # noqa: E402

P = {"g_part": ("g_box.m_part", "a/box.h"), "g_two": ("g_box.m_two", "a/box.h"), "g_ptr": ("((char *)g_box.m_ptr)", "a/box.h")}


def rw(text, f="src/x.cpp"):
    why = []
    new, need = pm.rewrite(text, P, why, f)
    return new, need, why


class Rewrite(unittest.TestCase):
    def test_use(self):
        self.assertEqual(rw("    g_part = g_part2 + x.g_part;\n")[0], "    g_box.m_part = g_part2 + x.g_part;\n")
        self.assertEqual(rw("    g_part = 1;\n")[1], {"a/box.h"})

    def test_declarations_go(self):
        self.assertEqual(rw("extern int g_part;   // 0x00400000\nint x;\n")[0], "int x;\n")
        self.assertEqual(rw("extern int g_part, g_other;\n")[0].split("//")[0].strip(), "extern int g_other;")
        self.assertEqual(rw("#define g_part IN_OBJECT(g_box, 4, int *)\n")[0], "")

    def test_own_macro_is_reported(self):
        new, _n, why = rw("#define g_part ((SFont *)g_view)\n")
        self.assertIn("#define g_part", new)
        self.assertEqual(len(why), 1)

    def test_comment_and_string(self):
        new, _n, why = rw('f("g_part");  // g_two\n')
        self.assertEqual(new, 'f("g_part");  // g_box.m_two\n')
        self.assertEqual(len(why), 1)

    def test_the_containers_own_definition_stays(self):
        p, why = {"g_box": ("g_box", "a/box.h")}, []
        self.assertEqual(pm.rewrite("CBox g_box;    // 0x00400000\n", p, why, "src/x.cpp"), ("CBox g_box;    // 0x00400000\n", {"a/box.h"}))
        self.assertEqual(pm.rewrite("extern CBox g_box;\nint x;\n", p, why, "src/x.cpp")[0], "int x;\n")
        self.assertEqual(why, [])

    def test_harness_definition_leaves_a_mark(self):
        self.assertIn(pm.MARK + "g_box", rw("int g_part;\n", "harness/x.drv.cpp")[0])


class Config(unittest.TestCase):
    def test_symbols(self):
        t = "0x00400004,g_part,data,int,low,p1,size\n0x00400008,g_other,data,,low,p1,\n0x0040000C,g_ptr,data,,low,p1,\"a, b\"\n"
        self.assertEqual(pm.config_rows(t, "symbols.csv", P).split("\n")[:3],
                         ["0x00400004,g_box.m_part,data,int,low,p1,was g_part; size", "0x00400008,g_other,data,,low,p1,",
                          "0x0040000C,g_box.m_ptr,data,,low,p1,\"was g_ptr; a, b\""])

    def test_others_dropped(self):
        self.assertEqual(pm.config_rows("name,definition\ng_part,int g_part;\n", "harness_objects.csv", P), "name,definition\n")
        self.assertEqual(pm.config_rows("0x1,g_part,why\n0x2,g_z,why\n", "data_noescape.csv", P), "0x2,g_z,why\n")


if __name__ == "__main__":
    unittest.main()
