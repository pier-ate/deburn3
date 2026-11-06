"""Tests for tools/datacheck.py's --report classifier (esc578). python tools/test_datacheck.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(__file__))
import datacheck  # noqa: E402


def row(va, kind, det, status="MATCH", conf="", tu="nosuch/tu.cpp"):
    return (va, tu, status, conf, kind, det)


class Classify(unittest.TestCase):
    def test_rotation_is_order(self):
        # esc576's 0xB4B10: three globals of one sum, each read at another's position
        rows = [row(1, "WRONG", "orig 0x44d1d0 (a); ours b+0x0 = 0x44d1f8"),
                row(1, "WRONG", "orig 0x44d1f8 (b); ours c+0x0 = 0x44d220"),
                row(1, "WRONG", "orig 0x44d220 (c); ours a+0x0 = 0x44d1d0")]
        self.assertEqual([r[0] for r in datacheck.classify(rows)], ["ORDER"] * 3)

    def test_other_object_is_wrong(self):
        rows = [row(2, "WRONG", "orig 0x44d1d0 (a); ours z+0x0 = 0x500000")]
        self.assertEqual(datacheck.classify(rows)[0][0], "WRONG")

    def test_order_is_per_function(self):
        rows = [row(3, "WRONG", "orig 0x10 (a); ours b+0x0 = 0x20"),
                row(4, "WRONG", "orig 0x20 (b); ours a+0x0 = 0x10")]
        self.assertEqual([r[0] for r in datacheck.classify(rows)], ["WRONG", "WRONG"])

    def test_info_and_low(self):
        rows = [row(5, "STATIC", "orig 0x39cb90 = ours k+0x40 (unlisted read-only static, same value)"),
                row(5, "WRONG?", "orig 0x754b84 (g); ours h+0x1c = 0x40ae0c"),
                row(6, "WRONG", "orig 0x1 (x); ours y+0x0 = 0x2", status="differs", conf="lo"),
                row(7, "FLOAT", "orig 0x3b1684 = 3f000000 (0.5); ours __real@40000000 (2)", status="differs",
                    conf="swap")]
        self.assertEqual([r[0] for r in datacheck.classify(rows)], ["INFO", "LOW", "LOW", "ORDER?"])


if __name__ == "__main__":
    unittest.main()
