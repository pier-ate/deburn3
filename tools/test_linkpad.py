"""Tests of tools/linkpad.py (no compile, no link)."""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import linkpad  # noqa: E402


class TestPad(unittest.TestCase):
    def setUp(self):
        self.saved = os.environ.pop("B3_LTCGFULL_PAD", None)

    def tearDown(self):
        os.environ.pop("B3_LTCGFULL_PAD", None)
        if self.saved is not None:
            os.environ["B3_LTCGFULL_PAD"] = self.saved

    def test_parse(self):
        self.assertEqual(linkpad.parse(""), [])
        self.assertEqual(linkpad.parse("0"), [])
        self.assertEqual(linkpad.parse("65"), [(1, None)])
        self.assertEqual(linkpad.parse("6, 14@frontend/online/trackrankings"), [(6, None), (14, "frontend/online/trackrankings")])
        self.assertEqual(linkpad.text(linkpad.parse("6,14@a/b")), "6,14@a/b")
        self.assertRaises(ValueError, linkpad.parse, "x")
        self.assertRaises(ValueError, linkpad.parse, "3@")

    def test_settings(self):
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, "pad.txt")
            self.assertEqual(linkpad.settings(p), [])
            with open(p, "w") as f:
                f.write("# comment 12\n\n26   # chosen by i9t\n4@game/eventrecords\n")
            self.assertEqual(linkpad.settings(p), [(26, None), (4, "game/eventrecords")])
            os.environ["B3_LTCGFULL_PAD"] = "65"
            self.assertEqual(linkpad.settings(p), [(1, None)])
            os.environ["B3_LTCGFULL_PAD"] = "0"
            self.assertEqual(linkpad.settings(p), [])
            os.environ["B3_LTCGFULL_PAD"] = "x"
            self.assertRaises(ValueError, linkpad.settings, p)

    def test_write_keeps_comments(self):
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, "pad.txt")
            linkpad.write("7,9@x/y", p)
            with open(p) as f:
                self.assertTrue(f.readline().startswith("#"))
            linkpad.write("8", p, "q23x")
            self.assertEqual(linkpad.settings(p), [(8, None)])
            with open(p) as f:
                self.assertEqual(len(f.readlines()), 2)

    def test_source(self):
        """a pad's own section takes one of its n numbers"""
        for n in (0, 1, 2, 3, 14):
            s = linkpad.source(n, "_1")
            self.assertEqual(s.count("int linkpad_1_") + s.count("bss_seg"), n)

    def test_apply(self):
        lines = ['"C:\\o\\a.obj"', '"C:\\o\\rootorder.obj"', '"C:\\o\\game__B.obj"', "x.lib"]
        one = linkpad.apply_pads(lines, [("D:\\p\\linkpad.obj", None)])
        self.assertEqual(one[1], '"D:\\p\\linkpad.obj"')
        self.assertEqual(one[:1] + one[2:], lines)
        self.assertEqual(linkpad.apply_pads(one, []), lines)
        two = linkpad.apply_pads(one, [("D:/q/linkpad.obj", None), ("D:/q/linkpad_1.obj", "game/b")])
        self.assertEqual(two, [lines[0], '"D:/q/linkpad.obj"', lines[1], '"D:/q/linkpad_1.obj"', lines[2], lines[3]])
        self.assertEqual(linkpad.apply_pads(two, []), lines)
        self.assertRaises(LookupError, linkpad.apply_pads, lines, [("D:/q/linkpad_0.obj", "game/none")])

    def test_apply_to_paths(self):
        self.assertEqual(linkpad.apply_pads(["o/a.obj", "o/b.obj"], [("p/linkpad_0.obj", "b")]), ["o/a.obj", "p/linkpad_0.obj", "o/b.obj"])

    def test_key(self):
        for s in ("game/eventrecords", "src/game/eventrecords.cpp", '"C:\\o\\game__eventrecords.obj"', "game__eventrecords.obj"):
            self.assertEqual(linkpad.key(s), "game__eventrecords")


if __name__ == "__main__":
    unittest.main()
