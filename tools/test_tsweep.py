"""Unit tests for tools/tsweep.py (no compile): python tools/test_tsweep.py"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tsweep  # noqa: E402


class LinkExtra(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.TemporaryDirectory()
        self.drv = os.path.join(self.d.name, "x.drv.cpp")
        with open(self.drv, "w") as f:
            f.write('// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20" /FORCE:UNRESOLVED\n')

    def tearDown(self):
        self.d.cleanup()

    def test_drv_keeps_driver_flags(self):
        self.assertEqual(tsweep.link_extra([self.drv], "drv", 20, []), ["/d2:-inlT56 -inlfcsw20", "/FORCE:UNRESOLVED"])

    def test_threshold_replaces_d2(self):
        self.assertEqual(tsweep.link_extra([self.drv], "58", 20, []), ["/FORCE:UNRESOLVED", "/d2:-inlT58 -inlfcsw20"])

    def test_env_ignored_and_restored(self):
        os.environ["HARNESS_LINKFLAGS"] = '/d2:"-inlT99"'
        try:
            r = tsweep.link_extra([self.drv], "57", 30, ["/FORCE:UNRESOLVED", "/X"])
            self.assertEqual(r, ["/FORCE:UNRESOLVED", "/d2:-inlT57 -inlfcsw30", "/X"])
            self.assertEqual(os.environ["HARNESS_LINKFLAGS"], '/d2:"-inlT99"')
        finally:
            del os.environ["HARNESS_LINKFLAGS"]


class Summary(unittest.TestCase):
    RES = {"drv": {1: 0, 2: 10, 3: 5}, "57": {1: 0, 2: 10, 3: 5}, "58": {1: 4, 2: 0, 3: 7}, "60": None}

    def test_lines(self):
        lines = tsweep.summarise(["drv", "57", "58", "60"], self.RES)
        self.assertEqual(lines[0], "T=drv: 1/3 matched")
        self.assertEqual(lines[1], "T=57: 1/3 matched")
        self.assertEqual(lines[2], "T=58: 1/3 matched  LOST 0x1  gained 0x2  worse 0x3:5->7")
        self.assertEqual(lines[3], "T=60: link failed")

    def test_table_only_changing_rows(self):
        rows = tsweep.table(["drv", "57", "58", "60"], self.RES)
        self.assertEqual(len(rows), 4)          # header + all three vas change at T58
        res = {"drv": {1: 0, 2: 3}, "57": {1: 0, 2: 3}}
        self.assertEqual(len(tsweep.table(["drv", "57"], res)), 1)


class FindTu(unittest.TestCase):
    def test_by_path_and_va(self):
        p = tsweep.find_tu("render/skids")
        self.assertTrue(p.replace("\\", "/").endswith("src/render/skids.cpp"))
        self.assertEqual(tsweep.find_tu("0x3B430"), p)

    def test_cases_driver_first(self):
        rel, cases = tsweep.tu_cases(tsweep.find_tu("render/skids"))
        self.assertEqual(rel, "render/skids")
        self.assertTrue(cases[1].endswith("skids.drv.cpp"))


if __name__ == "__main__":
    unittest.main()
