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

    def test_setting(self):
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, "pad.txt")
            self.assertEqual(linkpad.setting(p), 0)
            with open(p, "w") as f:
                f.write("# comment 12\n\n26   # chosen by i9t\n")
            self.assertEqual(linkpad.setting(p), 26)
            os.environ["B3_LTCGFULL_PAD"] = "65"
            self.assertEqual(linkpad.setting(p), 1)
            os.environ["B3_LTCGFULL_PAD"] = "x"
            self.assertRaises(ValueError, linkpad.setting, p)

    def test_source(self):
        self.assertEqual(linkpad.source(3).count("int linkpad_"), 3)

    def test_apply(self):
        lines = ['"C:\\o\\a.obj"', '"C:\\o\\rootorder.obj"', '"C:\\o\\b.obj"', "x.lib"]
        one = linkpad.apply_pad(lines, "D:\\p\\linkpad.obj")
        self.assertEqual(one[1], '"D:\\p\\linkpad.obj"')
        self.assertEqual(one[:1] + one[2:], lines)
        self.assertEqual(linkpad.apply_pad(one, None), lines)
        self.assertEqual(len(linkpad.apply_pad(one, "D:/q/linkpad.obj")), len(one))


if __name__ == "__main__":
    unittest.main()
