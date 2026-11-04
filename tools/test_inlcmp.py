"""Unit tests for tools/inlcmp.py (no DLLs read): python tools/test_inlcmp.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import inlcmp  # noqa: E402


class Short(unittest.TestCase):
    def test_member(self):
        self.assertEqual(inlcmp.short("?Normalise@CVec4@@QAEXXZ"), "CVec4::Normalise")

    def test_operator(self):
        # operators keep their code glued to the class (`??4CVec4` = CVec4::operator=), as in esc419's tsv
        self.assertEqual(inlcmp.short("??4CVec4@@QAEAAU0@ABU0@@Z"), "??4CVec4")

    def test_free(self):
        self.assertEqual(inlcmp.short("?TransformPoint@@YA?AUCVec4@@ABUCMatrix@@ABU1@@Z"), "TransformPoint")

    def test_c(self):
        self.assertEqual(inlcmp.short("_PlayPart@8"), "PlayPart")


class Extra(unittest.TestCase):
    def test_extra_out_of_line(self):
        game = ["CPartDyn::Func_12E4D0(void)", "0x12abc"]
        ours = ["CPartDyn::Func_12E4D0", "TransformPoint", "CVec4::Length"]
        self.assertEqual(inlcmp.extra_calls(game, ours), ["CVec4::Length", "TransformPoint"])

    def test_no_surplus_no_row(self):
        self.assertEqual(inlcmp.extra_calls(["A::f()", "0x1"], ["A::f", "TransformPoint"]), [])

    def test_counts_names(self):
        # the game calls Length once; ours twice plus one more call: Length is extra
        self.assertEqual(inlcmp.extra_calls(["CVec4::Length()"], ["CVec4::Length", "CVec4::Length"]), ["CVec4::Length"])

    def test_hex_names_skipped(self):
        self.assertEqual(inlcmp.extra_calls([], ["0x10000000"]), [])


class DriverInlT(unittest.TestCase):
    def test_physics_002(self):
        self.assertEqual(inlcmp.driver_inlt("src/physics/physics_002.cpp"), "56")

    def test_missing(self):
        self.assertEqual(inlcmp.driver_inlt("src/no/such_tu.cpp"), "")


if __name__ == "__main__":
    unittest.main()
