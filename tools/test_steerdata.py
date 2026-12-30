"""Unit tests for the pure parts of tools/steerdata.py and tools/krows.py (q37x). No link, no compile:
python tools/test_steerdata.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import krows  # noqa: E402
import namedconsts as N  # noqa: E402
import steerdata as S  # noqa: E402


def rows(*l):
    """(name, file) in the game's order"""
    return [S.Row(i, n, f, "table" if n.startswith("t") else "text") for i, (n, f) in enumerate(l)]


def rank(*names):
    return {n: i for i, n in enumerate(names)}


class TestOrder(unittest.TestCase):
    def test_rising(self):
        self.assertEqual(S.rising([]), [])
        self.assertEqual(S.rising([3, 1, 2, 4]), [1, 2, 3])
        self.assertEqual(S.rising([0, 1, 2]), [0, 1, 2])

    def test_right_order_needs_nothing(self):
        r = rows(("a", "A"), ("b", "A"), ("c", "B"))
        self.assertEqual(S.fronts(r, rank("a", "b", "c"), {"A": 0, "B": 1}), {})

    def test_front_end_up_to_the_last_wrong_place(self):
        # the game has a b c d in file A, we have a c b d: a and c (or b) must be written down, d follows by itself
        r = rows(("a", "A"), ("b", "A"), ("c", "A"), ("d", "A"))
        got = S.fronts(r, rank("a", "c", "b", "d"), {"A": 0})
        self.assertEqual(list(got), ["A"])
        front, late = got["A"]
        self.assertEqual(front, ["a", "b"])
        self.assertEqual(late, [])

    def test_text_an_earlier_file_must_have(self):
        # x stands between two texts of A in the game, ours has it only in B behind A: A gets it
        r = rows(("a", "A"), ("x", "B"), ("b", "A"), ("c", "B"))
        front, late = S.fronts(r, rank("a", "b", "x", "c"), {"A": 0, "B": 1})["A"]
        self.assertEqual(front, ["a", "x"])
        self.assertEqual(late, [])

    def test_late(self):
        # x stands among the texts of B in the game, but the file A in front of it has it already: no file in front can move it back
        r = rows(("a", "A"), ("b", "B"), ("b2", "B"), ("x", "A"), ("c", "B"))
        got = S.fronts(r, rank("a", "x", "b", "b2", "c"), {"A": 0, "B": 1})
        self.assertEqual(got["B"][1], ["x"])

    def test_parts_follow_the_link_line(self):
        r = rows(("a", "A"), ("b", "B"), ("c", "C"))
        self.assertEqual(S.regions(r, rank("a", "b", "c"), {"A": 0, "B": 1, "C": 2}), ["A", "B", "C"])

    def test_runs(self):
        k = {"t1": "table", "a": "text", "b": "text", "t2": "table", "c": "text"}
        self.assertEqual(S.runs(["t1", "a", "b", "t2", "c"], k), [["t1"], ["a", "b"], ["t2"], ["c"]])


class TestText(unittest.TestCase):
    def test_length(self):
        self.assertEqual(S.text_length("??_C@_03GBGANLPD@?$CFs?$AA@"), 4)
        self.assertEqual(S.text_length("??_C@_0BA@ABCDEFGH@x@"), 16)

    def test_c_text(self):
        self.assertEqual(S.c_text(b'a"\\\n?', False), '"a\\042\\134\\012\\077"')
        self.assertEqual(S.c_text("a\u2026b".encode("utf-16-le"), True), 'L"a\\x2026" L"b"')

    def test_float(self):
        self.assertEqual(S.c_float("__real@3f800000"), ("1f", 4))
        self.assertEqual(S.dotted("1f"), "1.0f")
        self.assertEqual(S.dotted("1e+07f"), "1e+07f")
        self.assertEqual(S.dotted("0.5"), "0.5")
        self.assertEqual(S.c_float("__real@3fe0000000000000"), ("0.5", 8))

    def test_number_bits(self):
        self.assertEqual(S.number_bits("1.0f / 2.0f"), 0x3F000000)
        self.assertEqual(S.number_bits("(float)3"), 0x40400000)
        self.assertIsNone(S.number_bits("StartValue(1.0f)"))

    def test_float_file_is_written_backwards(self):
        t = S.float_file(["__real@3f800000", "__real@40000000", "__real@00000000", "__real@40400000"])
        self.assertLess(t.index("3.0f"), t.index("0.0f)"))         # the last value of the game stands in the first function
        self.assertLess(t.index("0.0f)"), t.index("2.0f"))
        self.assertLess(t.index("2.0f"), t.index("*f = 1.0f"))

    def test_file_name(self):
        self.assertEqual(S.file_name("D:/x/rep_x__core__objdata.obj"), "core/objdata")
        self.assertEqual(S.file_name("cg1__string__unicode.obj"), "cg1/string/unicode")
        self.assertEqual(S.file_name("rep_x__audio__trackaudio.obj"), "audio/trackaudio")
        self.assertEqual(S.file_name("d3d8.lib:shader.obj"), "shader")


class TestNames(unittest.TestCase):
    def test_extern_needs_no_copy(self):
        out, text = S.wrappers([("a/b", "g_k123456", "extern")], {})
        self.assertEqual(list(out), [])
        self.assertIn("*f = g_k123456;", text)

    def test_header_constant_gets_a_name_of_the_file(self):
        out, text = S.wrappers([("a/b", "krPi", "header"), ("a/b", "krPi", "header")], {})
        self.assertIn("#define krPi krPi_of_a_b", out["a/b"][0])
        self.assertEqual(text.count("*f = krPi_of_a_b;"), 1)

    def test_joined(self):
        out, text = S.wrappers([], {"a/b": ["a/c"]})
        self.assertEqual(out["a/b"][1], ["a/b", "a/c"])
        self.assertIsNone(text)

    def test_insert(self):
        lines = ['"D:/x/linkpad1.obj"', '"D:/x/a__b.obj"', '"D:/x/a__c.obj"', '"D:/x/nativerefs.obj"', "/EXPORT:f"]
        got = S.insert(lines, [("steer_1", "t", "a/b"), ("steer_2", None, "a/c"), ("steer_f", "t", S.END)], {"steer_1": "s1.obj", "steer_f": "sf.obj"})
        self.assertEqual(got, ['"s1.obj"', lines[0], lines[1], lines[2], '"sf.obj"', lines[3], lines[4]])


class TestNamedConsts(unittest.TestCase):
    TEXT = "const float krX = 0.1f;\n// FUNCTION: 0x00001000\nvoid A()\n{\n    a = 0.1f;   // 0.2f\n    b = krX;\n}\n// FUNCTION: 0x00002000\nvoid B() { c = g_k3A69C4 * 2.5e-1f; }\n"

    def test_functions(self):
        self.assertEqual(N.functions(self.TEXT), [(0x1000, 1, 6), (0x2000, 7, 9)])

    def test_holders(self):
        lines = self.TEXT.split("\n")
        tenth, quarter = N.bits(0.1), N.bits(0.25)
        self.assertEqual(N.holders(lines, 1, 6, tenth, "krX", lambda va: None), [(5, "number"), (6, "name")])
        self.assertEqual(N.holders(lines, 1, 6, N.bits(0.2), "krY", lambda va: None), [])          # only in a comment
        self.assertEqual(N.holders(lines, 7, 9, tenth, "krX", lambda va: tenth if va == 0x3A69C4 else None), [(9, "g_k")])
        self.assertEqual(N.holders(lines, 7, 9, quarter, "krQ", lambda va: None), [(9, "number")])


class TestRows(unittest.TestCase):
    def test_tok(self):
        self.assertEqual([krows.tok(v) for v in (0, 0x80000000, 0x3F800000, 7, 0xFFFFFFFF)], ["0", "-0", "1", "#7", "xffffffff"])

    def test_two_pointers_are_equal(self):
        self.assertEqual(krows.compare([1, 0x3B0000], [1, 0x10280000], (0x11000, 0x5B0000), (0x10000000, 0x10500000)), [])
        self.assertEqual(krows.compare([1, 2, 3], [1, 3], (0x11000, 0x5B0000), (0x10000000, 0x10500000)), [("delete", 1, 2, 1, 1)])


if __name__ == "__main__":
    unittest.main()
