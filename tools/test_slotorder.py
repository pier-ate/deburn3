"""Tests of tools/slotorder.py: python tools/test_slotorder.py [--build]
The slot lists are read from C2.Dll 13.10.3077's own memory in front of and behind its sort (batch s1x). --build traces the
compiler on five functions and compares it with the model (~20 s, needs the SDK)."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import slotorder as so  # noqa: E402

# (name, size, count) in list order, and the names from the lowest address up
F12B390 = ("6 1 4|3 4 9|2 4 9|4 4 10|5 4 8|9 4 6|34 4 12|10 4 2|11 4 2|12 4 2|13 4 2|14 4 2|15 4 2|16 4 2|17 4 2|18 4 4|19 4 4|20 4 4|21 4 4|"
           "22 4 4|23 4 4|24 4 4|25 4 4|28 4 6|35 4 4|26 16 11|36 16 3|39 16 3|30 16 2|33 16 4|29 32 15|1 64 13|38 64 5|41 64 5|37 64 3|40 64 3|7 128 61",
           "6 34 4 3 2 5 9 28 21 25 20 22 18 23 19 35 24 26 11 16 12 13 15 14 17 10 7 29 33 1 39 36 30 41 38 40 37")
F2C640 = ("5 1 6|4 4 6|2 4 6|1 4 12|16 4 2|17 4 2|6 16 16|0 32 42|3 64 80|9 192 150", "5 1 4 2 0 3 6 9 16 17")


class Sort(unittest.TestCase):
    def check(self, f):
        rows = [r.split() for r in f[0].split("|")]
        rows = [(a, int(b), int(c)) for a, b, c in rows]
        so.quicksort(rows, lambda r: so.density(r[2], r[1]))
        self.assertEqual(" ".join(r[0] for r in rows), f[1])

    def test_12b390(self):
        self.check(F12B390)

    def test_2c640(self):
        self.check(F2C640)

    def test_density(self):
        self.assertEqual(so.density(11, 16), 687)
        self.assertLess(so.density(3000000, 4), 0)          # 32-bit overflow, as in the compiler


class Lists(unittest.TestCase):
    def test_ties_first_to_reach_the_count(self):
        size = dict(a=4, b=4, c=8)
        lst, cnt = so.list_order([("a", 1), ("b", 1), ("c", 1), ("b", 1), ("a", 1)], size)
        self.assertEqual(lst, ["b", "a", "c"])              # both have 2, b reached 2 first; small sizes first
        lst, cnt = so.list_order([("c", 1), ("a", 1), ("b", 1), ("b", 1), ("a", 1), ("a", 1)], size)
        self.assertEqual((lst, cnt["a"]), (["a", "b", "c"], 3))

    def test_sharing(self):
        size, align = dict(a=4, b=4, c=16), dict(a=4, b=4, c=4)
        cnt = dict(a=3, b=2, c=1)
        s, total = so.colour(["a", "b", "c"], cnt, size, align, dict(a=[], b=[], c=[]))
        self.assertEqual(([r["syms"] for r in s], s[0]["count"], total), ([["a", "b"], ["c"]], 5, 20))   # c: more than twice as big
        s, total = so.colour(["a", "b"], cnt, size, align, dict(a=["b"], b=["a"]))
        self.assertEqual([r["syms"] for r in s], [["a"], ["b"]])

    def test_small_frames_are_not_sorted(self):
        sym = lambda n, z: dict(size=z, align=4, kind=3)  # noqa: E731
        t = dict(syms=dict(a=sym(0, 4), b=sym(1, 8)), refs=[("a", 1), ("b", 1), ("b", 1), ("b", 1)], conflict=dict(a=["b"], b=["a"]), start=0, ebp=False)
        slots, off, *_ = so.model(t)
        self.assertEqual(([r["syms"][0] for r in slots], off), (["a", "b"], [-12, -8]))
        t["syms"]["b"]["size"] = 0x80                       # now 0x84 bytes: by density, a stays first (250 against 23)
        self.assertEqual([r["syms"][0] for r in so.model(t)[0]], ["a", "b"])


class Compiler(unittest.TestCase):
    @unittest.skipUnless("--build" in sys.argv, "--build")
    def test_against_c2(self):
        for va in (0x2C640, 0x54700, 0x12B390, 0x5CA10, 0x11D460):
            cmd, name, _ = so.build(va, out="build/slotorder/test")
            t = so.trace(cmd, name)
            self.assertEqual(so.check(t)[:2], (True, True), hex(va))


if __name__ == "__main__":
    unittest.main(argv=[a for a in sys.argv if a != "--build"])
