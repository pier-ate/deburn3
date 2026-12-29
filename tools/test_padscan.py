"""Tests of tools/padscan.py's pure parts. Run: python tools/test_padscan.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import padscan  # noqa: E402


class T(unittest.TestCase):
    def test_norm_tu(self):
        self.assertEqual(padscan.norm_tu("src\\render\\carmeshdraw.cpp"), "render/carmeshdraw")
        self.assertEqual(padscan.norm_tu("render/carmeshdraw"), "render/carmeshdraw")

    def test_edits(self):
        self.assertEqual(padscan.apply_edits("a b c", [("b", "x"), ("x c", "y")]), "a y")
        with self.assertRaises(ValueError):
            padscan.apply_edits("a a", [("a", "b")])
        with self.assertRaises(ValueError):
            padscan.apply_edits("a", [("z", "b")])

    def test_summary(self):
        per = [{1: 0, 2: 0, 3: 5}, {1: 0, 2: 4, 3: 5}]
        self.assertEqual([r[0] for r in padscan.summary(per)], [2])
        self.assertEqual([r[0] for r in padscan.summary(per, show_all=True)], [2, 3])
        self.assertEqual([r[0] for r in padscan.summary(per, vas={1})], [1])
        self.assertEqual(padscan.summary(per)[0][2], [0, 4])


if __name__ == "__main__":
    unittest.main()
