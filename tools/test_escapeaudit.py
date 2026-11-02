"""Tests for escapeaudit.py --reescape's array edit (esc360: the trailing-comma / trailing-comment bug esc339 found).

python tools/test_escapeaudit.py
"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import escapeaudit as E  # noqa: E402

DB4E0 = '''\
void *volatile g_dbEscData[] = {
    g_fe56FDB0, g_fe56FE08,
    &g_fe5715C8, &g_fe4080D0, &g_fe4080D8, &g_fe4080E0, /* esc284: g_fe4131C0/g_fe41A4A8 unescaped (game W0 A0) */
};'''


class AppendEntries(unittest.TestCase):
    def test_plain(self):
        self.assertEqual(E.append_entries("void *volatile g_e[] = { &g_a, &g_b };", ["g_c"]),
                         "void *volatile g_e[] = { &g_a, &g_b, &g_c };")

    def test_placeholder(self):
        self.assertEqual(E.append_entries("void *volatile g_e[] = { 0 };", ["g_c", "g_d"]),
                         "void *volatile g_e[] = { &g_c, &g_d };")

    def test_trailing_comma(self):
        self.assertEqual(E.append_entries("void *volatile g_e[] = { &g_a, };", ["g_c"]),
                         "void *volatile g_e[] = { &g_a, &g_c };")

    def test_trailing_comma_then_block_comment(self):   # the esc339 case (C2143 before the fix)
        out = E.append_entries(DB4E0, ["g_fe4A1D60"])
        self.assertNotIn(",,", out.replace(" ", ""))
        self.assertNotIn("*/,", out.replace(" ", ""))
        self.assertIn("&g_fe4080E0, /* esc284: g_fe4131C0/g_fe41A4A8 unescaped (game W0 A0) */ &g_fe4A1D60", out)
        self.assertTrue(out.rstrip().endswith("};"))

    def test_block_comment_no_comma(self):
        self.assertEqual(E.append_entries("void *volatile g_e[] = { &g_a /* x, y */ };", ["g_c"]),
                         "void *volatile g_e[] = { &g_a, /* x, y */ &g_c };")

    def test_line_comment_last(self):   # the new entry must not land inside the // comment
        arr = "void *volatile g_e[] = {\n    &g_a, &g_b // note, with a comma\n};"
        out = E.append_entries(arr, ["g_c"])
        self.assertEqual(out, "void *volatile g_e[] = {\n    &g_a, &g_b, // note, with a comma\n    &g_c\n};")

    def test_comment_with_brace_char_ignored_for_separator(self):
        arr = "void *volatile g_e[] = { &g_a, /* {x */ };"
        self.assertEqual(E.append_entries(arr, ["g_c"]), "void *volatile g_e[] = { &g_a, /* {x */ &g_c };")

    def test_last_code_index(self):
        self.assertEqual(E._last_code_index("a, // b\n /* c */ "), 1)
        self.assertEqual(E._last_code_index("  /* only */ // comment"), -1)


class ReescapeOnCopy(unittest.TestCase):
    """--reescape end to end on a throwaway tree (never the real harness/)."""

    def test_reescape_db4e0_and_retired_name(self):
        with tempfile.TemporaryDirectory() as root:
            tu = "frontend/widgets/X_test.cpp"
            hdir = os.path.join(root, "harness", "frontend", "widgets")
            os.makedirs(hdir)
            os.makedirs(os.path.join(root, "src", "frontend", "widgets"))
            open(os.path.join(root, "src", tu), "w").write("// nothing\n")
            drv = os.path.join(hdir, "X_test.db4e0.cpp")
            with open(drv, "w", newline="") as f:
                f.write("float g_fe4A1D60;\n"
                        "// esc305: not escaped (game never takes the address, stores it directly; "
                        "tools/escapeaudit.py DIRECT-RW): g_fe4A1D60, g_retiredName\n" + DB4E0 + "\n")
            old = E.ROOT, E.BAK_RE
            E.ROOT, E.BAK_RE = root, os.path.join(root, "build", "bak")
            try:
                E.reescape(tu, {"g_fe4A1D60", "g_retiredName"}, "esc360t")
            finally:
                E.ROOT, E.BAK_RE = old
            out = open(drv).read()
            self.assertIn("&g_fe4A1D60 };", out)
            self.assertNotIn("&g_retiredName", out)
            self.assertIn("DIRECT-RW): g_retiredName\n", out)   # the note keeps the name it did not put back
            self.assertIn("// esc360t: re-escaped g_fe4A1D60", out)


if __name__ == "__main__":
    unittest.main()
