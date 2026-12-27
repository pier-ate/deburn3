"""(q1x) Tests of tools/hdrlink.py: the switch, the split of the start-up table, the final link's plan. python tools/test_hdrlink.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hdrlink as L  # noqa: E402

SRC = os.path.join(L.ROOT, "src", "hud", "laptimer.cpp")


class Switch(unittest.TestCase):
    def setUp(self):
        self.old = os.environ.pop("B3_HEADER_CONSTS", None)

    def tearDown(self):
        os.environ.pop("B3_HEADER_CONSTS", None)
        if self.old is not None:
            os.environ["B3_HEADER_CONSTS"] = self.old

    def test_switch(self):
        self.assertEqual(L.cl_flags(SRC), ["-DB3_HEADER_CONSTS"])
        os.environ["B3_HEADER_CONSTS"] = "0"
        self.assertEqual(L.cl_flags(SRC), [])

    def test_every_file_has_its_lines(self):
        without = [tu for tu in L.rows() if not L.OWN_INCLUDE.search(open(os.path.join(L.ROOT, "src", tu + ".cpp"), encoding="utf-8", errors="replace").read())]
        self.assertEqual(without, [])

    def test_no_row_and_scratch_copy(self):
        os.environ["B3_HEADER_CONSTS"] = "1"
        self.assertEqual(L.cl_flags(os.path.join(L.ROOT, "src", "core", "zerodata.cpp")), [])
        self.assertIsNone(L.tu_of(os.path.join(L.ROOT, "build", "x", "laptimer.cpp")))
        L.ALIAS[L.norm(os.path.join(L.ROOT, "build", "x", "laptimer.cpp"))] = "hud/laptimer"
        self.assertEqual(L.tu_of(os.path.join(L.ROOT, "build", "x", "laptimer.cpp")), "hud/laptimer")

    def test_rows(self):
        r = L.rows()
        self.assertEqual(len({id(q) for q in r.values()}), len(r))      # one file per row, one row per file
        self.assertGreaterEqual(sum(1 for tu in r if os.path.exists(os.path.join(L.ROOT, "src", tu + ".cpp"))), 486)


class Table(unittest.TestCase):
    def test_lcs(self):
        self.assertEqual(L.lcs("abcxd", "abzcd"), [(0, 0), (1, 1), (2, 3), (4, 4)])
        self.assertEqual(L.lcs("", "ab"), [])

    def test_split(self):
        # two files with the header functions a b and a b c, functions of their own behind them, one in front of all
        per, parts = L.split_table(list("gabxabcyy"), [("one", list("ab")), ("two", list("abc"))])
        self.assertEqual(per, {"one": [1, 2], "two": [4, 5, 6]})
        self.assertEqual(parts, {"one": (1, 4), "two": (4, 9)})

    def test_split_missing(self):
        per, parts = L.split_table(list("ab"), [("one", list("azb"))])
        self.assertEqual(per, {"one": [0, None, 1]})


class FinalLink(unittest.TestCase):
    def plan(self):
        p = L.Plan([])
        p.next = {0x100: 0x110, 0x110: 0x130, 0x200: 0x210, 0x300: 0x320}
        p.pieces, p.hits, p.cut = [[0x200], [0x100, 0x110]], {0x300}, {0x400}
        return p

    def test_regions(self):
        r = L.init_regions(self.plan(), 7)
        self.assertEqual([(q["name"], q["start"], q["end"]) for q in r], [("g_000200", 0x200, 0x210), ("xcu_init", 0x100, 0x130)])

    def test_keep_reloc(self):
        p, r = self.plan(), lambda t: (L.XCU, "DIR32", t, "", "")
        self.assertEqual([L.keep_reloc(p, r(t)) for t in (0x100, 0x300, 0x400, L.INIT_CODE[1])], [True, False, False, False])


if __name__ == "__main__":
    unittest.main()
