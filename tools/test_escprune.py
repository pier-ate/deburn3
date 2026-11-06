"""Unit tests for tools/escprune.py's escape-array parser: python tools/test_escprune.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import escprune  # noqa: E402

SRC = """// void *volatile g_old[] = { &g_commented };
void *volatile harness_escape[] = { &g_a, g_b /* , &g_c */, (void *)&F(1, 2) };
static int x = 1;
void *volatile g_pins[] = {
    &g_one,   // a comment, with a comma
    &g_two,
};
void *volatile g_single[] = { &g_only };
"""


class Parse(unittest.TestCase):
    def test_find(self):
        arrs = escprune.find_arrays(SRC)
        self.assertEqual([a[0] for a in arrs], ["harness_escape", "g_pins", "g_single"])
        self.assertEqual([e[0] for e in arrs[0][2]], ["&g_a", "g_b", "(void *)&F(1, 2)"])
        self.assertEqual([e[0] for e in arrs[1][2]], ["&g_one", "&g_two"])
        self.assertEqual(arrs[0][1], 2)
        self.assertEqual(arrs[1][1], 4)

    def test_remove(self):
        arrs = escprune.find_arrays(SRC)
        out = escprune.remove_entries(SRC, arrs[0], {1})
        self.assertIn("harness_escape[] = { &g_a, (void *)&F(1, 2) };", out)
        out = escprune.remove_entries(SRC, arrs[2], {0})
        self.assertIn("g_single[] = { 0 };", out)
        self.assertEqual([e[0] for e in escprune.find_arrays(out)[0][2]], ["&g_a", "g_b", "(void *)&F(1, 2)"])

    def test_scalar(self):
        src = "void *volatile g_escape463D4E = &g_fe_463D4E;\nvoid *volatile g_z = 0;\nvoid *volatile *p = q;\n"
        arrs = escprune.find_arrays(src)
        self.assertEqual([(a[0], [e[0] for e in a[2]]) for a in arrs], [("g_escape463D4E", ["&g_fe_463D4E"])])
        out = escprune.remove_entries(src, arrs[0], {0})
        self.assertTrue(out.startswith("void *volatile g_escape463D4E = 0 ;"))

    def test_remove_two_arrays(self):
        arrs = escprune.find_arrays(SRC)
        out = SRC
        for a, idx in sorted([(arrs[0], {0}), (arrs[1], {1})], key=lambda t: -t[0][3]):
            out = escprune.remove_entries(out, a, idx)
        got = escprune.find_arrays(out)
        self.assertEqual([e[0] for e in got[0][2]], ["g_b", "(void *)&F(1, 2)"])
        self.assertEqual([e[0] for e in got[1][2]], ["&g_one"])


if __name__ == "__main__":
    unittest.main()
