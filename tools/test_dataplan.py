"""Tests for tools/dataplan.py (python tools/test_dataplan.py); no link and no game data needed."""
import os
import random
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import datalayout  # noqa: E402
import dataplan  # noqa: E402
from dataplan import Obj  # noqa: E402


def objs(*rows):
    return [Obj(ours, game, 4, name, file) for ours, game, name, file in rows]


class Parts(unittest.TestCase):
    def test_names(self):
        self.assertEqual(dataplan.file_name("b3:core__objdata.obj"), "core/objdata")
        self.assertEqual(dataplan.plain("?g_sum@@3HA"), "g_sum")
        self.assertEqual(dataplan.plain("_g_c"), "g_c")
        self.assertEqual(dataplan.plain("??_7CFoo@@6B@"), "??_7CFoo@@6B@")

    def test_longest_run(self):
        rnd = random.Random(2)
        for _ in range(200):
            seq = [rnd.randrange(12) for _ in range(rnd.randrange(12))]
            for equal in (False, True):
                got = dataplan.lis(seq, equal)
                self.assertEqual(got, sorted(got))
                v = [seq[i] for i in got]
                self.assertTrue(all(a < b or equal and a == b for a, b in zip(v, v[1:])))
                best = [0] * len(seq)                   # the slow way: the longest run that ends at each place
                for i, x in enumerate(seq):
                    best[i] = 1 + max([best[j] for j in range(i) if seq[j] < x or equal and seq[j] == x], default=0)
                self.assertEqual(len(got), max(best, default=0))


class Blocks(unittest.TestCase):
    def test_own_blocks(self):
        """our image is divided where the most objects are in the game's block: one const object of the game's block A stands in ours in K"""
        o = {b: [] for b, _lo, _hi in dataplan.BLOCKS}
        o["K"] = objs((0x1000, 0x383100, "?k1@@3HB", "a"), (0x1010, 0x383104, "?k2@@3HB", "a"))
        o["S"] = objs((0x1100, 0x3A8400, "??_C@x", "a"))
        o["A"] = objs((0x1008, 0x3C7F80, "?wrong@@3HB", "a"), (0x2000, 0x3C7F90, "?a1@@3HA", "a"))
        o["D"] = objs((0x2100, 0x420B00, "?d1@@3HA", "a"))
        got = dataplan.own_blocks(o, (0x1000, 0x2000))
        self.assertEqual(got, {0x1000: "K", 0x1008: "K", 0x1010: "K", 0x1100: "S", 0x2000: "A", 0x2100: "D"})

    def test_own_blocks_link_order(self):
        """a block runs through the files once: three values of the LAST file, which the game has in B, still stand at the end of our block A"""
        o = {b: [] for b, _lo, _hi in dataplan.BLOCKS}
        o["A"] = objs((0x2000, 0x3C7F80, "?a1@@3HA", "a"), (0x2010, 0x3C7F90, "?a2@@3HA", "c"))
        o["B"] = objs((0x2020, 0x3F7CB0, "?v1@@3HA", "z"), (0x2028, 0x3F7CC0, "?v2@@3HA", "z"), (0x2030, 0x3F7CD0, "?v3@@3HA", "z"),
                      (0x2040, 0x3F7CE0, "?b1@@3HA", "a"), (0x2050, 0x3F7CF0, "?b2@@3HA", "c"))
        o["C"] = objs((0x2060, 0x4182A0, "?c1@@3HA", "b"))
        got = dataplan.own_blocks(o, (0x1000, 0x2000), {"a": 1, "b": 2, "c": 3, "z": 9})
        self.assertEqual("".join(got[a] for a in sorted(got)), "AAAAABBC")
        self.assertEqual("".join(v for _a, v in sorted(dataplan.own_blocks(o, (0x1000, 0x2000)).items())), "AABBBBBC")

    def test_plan(self):
        """the longest rising run stays; an object of another block needs another form; the file wanted is the one both neighbours come from"""
        l = objs((0x10, 1, "?a@@3HA", "one"), (0x40, 2, "?late@@3HA", "one"), (0x20, 3, "?b@@3HA", "one"), (0x5000, 4, "?zero@@3HA", "one"),
                 (0x30, 5, "?c@@3HA", "two"))
        own = {0x10: "A", 0x40: "A", 0x20: "A", 0x30: "A", 0x5000: "D"}
        rows = dataplan.plan(l, "A", {"one": 0, "two": 1}, own)
        self.assertEqual([r[0] for r in rows], ["stay", "move", "stay", "form", "stay"])
        self.assertEqual(rows[1][2:5], ["one", "?a@@3HA", "?b@@3HA"])
        self.assertIn("ours is in block D", rows[3][5])
        self.assertEqual(rows[3][2], "one")             # its own file lies between the neighbours' files

    def test_plan_literal(self):
        """a literal of ours where the game has a named constant"""
        l = objs((0x10, 1, "?a@@3MB", "one"), (0x900, 2, "__real@3f800000", "one"), (0x20, 3, "?b@@3MB", "one"))
        rows = dataplan.plan(l, "K", {"one": 0}, {0x10: "K", 0x900: "P", 0x20: "K"})
        self.assertEqual(rows[1][0], "form")
        self.assertIn("a named constant", rows[1][5])

    def test_names_of_block_d(self):
        """inside a file the buckets of the names must rise: the fewest names go, and the row says which buckets fit"""
        name = {}
        for i in range(4000):
            name.setdefault(datalayout.bucket("g_v%d" % i), "g_v%d" % i)
        b = sorted(name)
        low, mid, high = b[10], b[len(b) // 2], b[-10]
        dec = lambda q: "?%s@@3HA" % name[q]            # noqa: E731
        l = objs((0x10, 1, dec(low), "one"), (0x20, 2, dec(high), "one"), (0x30, 3, dec(mid), "one"), (0x40, 4, dec(high - 1 if high - 1 in name else b[-11]), "one"))
        rows = dataplan.plan(l, "D", {"one": 0}, {o.ours: "D" for o in l})
        self.assertEqual([r[0] for r in rows], ["stay", "rename", "stay", "stay"])
        self.assertIn("bucket %d, needs %d..%d" % (high, low, mid), rows[1][5])

    def test_link_order(self):
        """objects without /GL come first: all their data stands in front of LTCG's"""
        with tempfile.TemporaryDirectory() as d:
            for n, head in (("a__gl.obj", b"\0\0\xff\xff"), ("b__native.obj", b"\x4c\x01\x02\0"), ("c__gl.obj", b"\0\0\xff\xff")):
                with open(os.path.join(d, n), "wb") as f:
                    f.write(head + bytes(20))
            with open(os.path.join(d, "link_folded.rsp"), "w") as f:
                f.write("".join('"%s"\n' % os.path.join(d, n) for n in ("a__gl.obj", "b__native.obj", "c__gl.obj")) + "/ALTERNATENAME:x=y\n")
            r = dataplan.link_order(d, None)
        self.assertEqual(sorted(r, key=r.get), ["b/native", "a/gl", "c/gl"])


if __name__ == "__main__":
    unittest.main()
