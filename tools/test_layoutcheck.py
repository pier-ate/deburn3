"""Unit tests for tools/layoutcheck.py's text parts, no compile: python tools/test_layoutcheck.py
python tools/test_layoutcheck.py --build also compiles one small struct with the XDK compiler (about a second)."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layoutcheck  # noqa: E402

BUILD = "--build" in sys.argv
if BUILD:
    sys.argv.remove("--build")

SRC = """struct SCar;
struct SCar : public SBase
{
    int         m_a;            // +0x00 first
    const char *m_name;         // 0x4 { a brace in a comment
    short       m_n[4];         /* +0x08 */
    int         m_plain;        // no offset
    struct { int q; } in;       // +0x14
    void Go() { int x; /* +0x99 */ }
    int         m_b;            // +0x18
};
void F() { struct SLocal { int z; /* +0x10 */ }; }
"""


class TestParse(unittest.TestCase):
    def test_members(self):
        rows = [(s, m, v) for s, m, v, *_ in layoutcheck.structs(SRC)]
        self.assertEqual(rows, [("SCar", "m_a", 0), ("SCar", "m_name", 4), ("SCar", "m_n", 8), ("SCar", "m_b", 0x18)])

    def test_line_numbers(self):
        self.assertEqual([r[3] for r in layoutcheck.structs(SRC)], [4, 5, 6, 10])

    def test_strip_keeps_length(self):
        self.assertEqual(len(layoutcheck.strip(SRC)), len(SRC))


class TestFindings(unittest.TestCase):
    ROWS = ["a.h:1 SV::m_a comment 0x10 real 0x0   int m_a;", "a.h:2 SV::m_b comment 0x14 real 0x4   int m_b;",
            "a.h:3 SV::m_c comment 0x20 real 0x8   int m_c;"]

    def test_a_shifted_view_is_not_a_finding(self):
        self.assertEqual(layoutcheck.findings(self.ROWS), self.ROWS[2:])
        self.assertEqual(layoutcheck.findings(self.ROWS, True), self.ROWS)

    def test_a_single_row_is_a_finding(self):
        self.assertEqual(layoutcheck.findings(self.ROWS[:1]), self.ROWS[:1])


@unittest.skipUnless(BUILD, "needs --build")
class TestCompile(unittest.TestCase):
    def test_wrong_offset(self):
        os.makedirs(layoutcheck.WORK, exist_ok=True)
        p = os.path.join(layoutcheck.WORK, "selftest.h")
        with open(p, "w") as f:
            f.write("struct SSelf\n{\n    int a;   // +0x0\n    char b;  // +0x4\n    int c;   // +0x5\n};\n")
        _rel, n, rows, err = layoutcheck.check(p)
        self.assertEqual((n, len(rows), err), (3, 1, ""))
        self.assertIn("SSelf::c comment 0x5 real 0x8", rows[0])


if __name__ == "__main__":
    unittest.main()
