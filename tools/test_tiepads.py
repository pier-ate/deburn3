"""(q23x) Tests of tools/tiepads.py's model, on small made-up tables (no compile, no link): python tools/test_tiepads.py"""
import os
import re
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tiepads as T  # noqa: E402


def table(sym, number, value=10):
    """two variables #1 and #2, an integer constant in chain `value` (live range 1) and the global `sym` (live range 2): #1 < #2 holds while the global's
    chain is not above the integer's"""
    return dict(vars=[dict(sym=1, pieces=1, name="_a"), dict(sym=2, pieces=1, name="_b")], fresh=3,
                consts=[dict(kind="int", name="0x%x" % value, gnum=value, chain=value, num=1, drop=True),
                        dict(kind="addr", name=sym + "+0x4", gnum=number, chain=number & 63, num=2, drop=True)])


def chain(n):
    return n & 63


class Model(unittest.TestCase):
    def test_numbers(self):
        self.assertEqual(T.numbers(table("g", -60)), [1, 2])             # -60 & 63 = 4, below 10
        self.assertEqual(T.numbers(table("g", -40)), [2, 1])             # 24, above
        self.assertEqual(T.numbers(table("g", -60), 57), [2, 1])         # 57 symbols more: 4 - 57 & 63 = 11
        self.assertEqual(T.numbers(table("g", -40), {"g": 14}), [1, 2])  # 24 - 14 = 10: both in one chain, the newer constant is dropped first
        self.assertEqual(T.numbers(table("g", -40), {"h": 14}), [2, 1])  # another symbol moves, not this one

    def test_rule_text(self):
        t = table("g", -60)
        self.assertEqual(T.ruled("1<2", t), ((0, 1),))
        self.assertEqual(T.ruled("1<2 2<1", t), ((0, 1), (1, 0)))
        self.assertIsNone(T.ruled("1<7", t))
        t["vars"][1]["pieces"] = 2
        self.assertEqual(T.ruled("2.1<1", t), ((2, 0),))

    def test_explain(self):
        t = table("g", -60)
        row = [T.numbers(t, k + 2 if k else 0) == [1, 2] for k in range(64)]
        self.assertTrue(any(row) and not all(row))
        self.assertIn(((0, 1), (0, 1)), T.explain(t, row))
        self.assertEqual(T.explain(t, [not x for x in row]), [((1, 0), (1, 0))])

    def test_config(self):
        rules = T.ties(col="rule")
        self.assertEqual(set(rules), set(T.ties()))
        for va, r in rules.items():
            self.assertRegex(va, r"^0x[0-9a-f]+$")
            for p in r.split():
                self.assertTrue(re.fullmatch(r"[0-9a-f]+(\.\d)?<[0-9a-f]+(\.\d)?", p), va)


class Solve(unittest.TestCase):
    def tie(self, sym, number, obj, rule=((0, 1),)):
        t = table(sym, number)
        return T.Tie("0x" + sym, t, [rule], {sym: obj})

    def test_nothing_to_do(self):
        self.assertEqual(T.solve([self.tie("a", -60, 1)]), [[]])

    def test_one_pad(self):
        got = T.solve([self.tie("a", -40, 3), self.tie("b", -60, 1)], sizes=range(3, 30))
        self.assertTrue(got)
        for s in got:
            self.assertEqual(len(s), 1)
            self.assertEqual(s[0][0], 3)                                 # behind b's object, or b would move too and be lost
            self.assertTrue(14 <= s[0][1] <= 24, s)                      # a: 24 - k in 0..10

    def test_margin(self):
        ts = [self.tie("a", -40, 1)]                                     # good while 24 - k is in 0..10: k = 14..24
        self.assertEqual([T.margin(ts, [(1, k)]) for k in (14, 15, 19, 23)], [0, 1, 5, 1])
        self.assertEqual(T.solve(ts)[0], [(1, 19)])                      # the middle of the window comes first

    def test_two_pads(self):
        # a and b need opposite chains from the same number, so one pad for both cannot do
        a, b = self.tie("a", -40, 1), self.tie("b", -40, 3, ((1, 0),))
        got = T.solve([a, b], sizes=range(3, 64))
        self.assertTrue(got)
        for s in got:
            self.assertEqual([o for o, _ in s], [1, 3])
            self.assertEqual(T.numbers(a.t, s[0][1]), [1, 2])
            self.assertEqual(T.numbers(b.t, s[0][1] + s[1][1]), [2, 1])
        self.assertEqual(T.solve([a, b], max_pads=1), [])

    def test_three_pads(self):
        ts = [self.tie("a", -40, 1), self.tie("b", -40, 3, ((1, 0),)), self.tie("c", -40, 6)]
        got = T.solve(ts, want=3)
        self.assertEqual(len(got), 3)
        for s in got:
            self.assertEqual([o for o, _ in s], [1, 3, 6])
            self.assertTrue(all(t.under(s) == 1 for t in ts))
        self.assertEqual(T.solve(ts, max_pads=2), [])

    def test_tie_that_never_moves(self):
        t = T.Tie("0x1", dict(table("g", -60), consts=table("g", -60)["consts"][:1]), [((0, 1),)], {})
        self.assertEqual(T.solve([t, self.tie("a", -60, 1)]), [[]])      # only integers: no pad reaches it, the search leaves it out

    def test_runs(self):
        self.assertEqual(T.runs([5, 1, 2, 3]), "1-3 5")
        self.assertEqual(T.runs([]), "none")


class Unpad(unittest.TestCase):
    def test_padded_trace_is_taken_back(self):
        plain = dict(objects=["first", "x", "y", "z"], starts=[-2, -10, -50, -90], tables={"0x1": table("s", -12), "0x2": table("u", -95)})
        self.assertEqual(T.unpad(plain), (plain, []))
        # a pad of 5 numbers in front of x and one of 7 in front of z
        padded = dict(objects=["first", "linkpad_0", "x", "y", "linkpad_1", "z"], starts=[-2, -10, -15, -55, -95, -102],
                      tables={"0x1": table("s", -17), "0x2": table("u", -107 & 0xFFFFFFFF)})
        got, pads = T.unpad(padded)
        self.assertEqual(pads, [(1, 5), (3, 7)])
        self.assertEqual(T.say(pads, got["objects"]), "3@x,5@z")
        self.assertEqual((got["objects"], got["starts"]), (plain["objects"], plain["starts"]))
        for va, sym, obj in (("0x1", "s", 1), ("0x2", "u", 3)):
            c, p = got["tables"][va]["consts"][1], plain["tables"][va]["consts"][1]
            self.assertEqual((c["chain"], T.signed(c["gnum"])), (p["chain"], p["gnum"]))
            self.assertEqual(T.positions(got, va), {sym: obj})
        self.assertEqual(T.signed(0xFFFFFFFE), -2)
        self.assertEqual(T.signed(-2), -2)


if __name__ == "__main__":
    unittest.main()
