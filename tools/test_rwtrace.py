"""Tests of tools/rwtrace.py (rw3d). Run: python tools/test_rwtrace.py  (the last class needs the XDK and orig/default.xbe, about 20 s)"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import rwtrace as T  # noqa: E402

LIGHTS, FORMATS = "world/pipe/p2/xbox/xblights.c", "world/pipe/p2/xbox/xbvtxfmt.c"
LISTENER, WAVE = "audio/core/rwalistener.c", "audio/core/rwawave.c"


class Text(unittest.TestCase):
    def test_keys(self):
        self.assertEqual(T.parse_keys("header+30, _format/48@4-10,t#1be@2+5"),
                         [("header", None, None, 30), ("format", 48, 4, -10), ("t#1be", None, 2, 5)])
        self.assertRaises(SystemExit, T.parse_keys, "header")

    def test_template(self):
        t = "#include <a.h>\n//# n = {{1<|>2}}\n//@ 0x001F34F0 f\nint f(void) { {{x();<|>y();}} return $n$; }\n"
        self.assertEqual(T.template(t, [1, 1])[1:], (0x1F34F0, "f"))
        self.assertIn("int f(void) { y(); return 2; }", T.template(t, [1, 1])[0])
        self.assertIn("int f(void) { x(); return 1; }", T.template(t, [])[0])         # what is left out is 0
        self.assertIsNone(T.template("int f(void);\n", []))


@unittest.skipUnless(os.path.exists(repo_paths.orig("default.xbe")), "no XBE")
class Compiler(unittest.TestCase):
    def job(self, file, va):
        j = T.Job(file, va)
        self.addCleanup(j.close)
        return j

    def test_numbers_given_back(self):
        """0x1F3D40: three locals leave no code; the values that live round the loop take their numbers, the last one first"""
        ev = T.numbers(self.job(LIGHTS, "0x1F3D40"))
        first = ev[:ev.index("round")]
        back = [int(x.split()[0]) for x in first if "given back:" in x]
        self.assertEqual(len(back), 3)
        split = [int(x.split()[0]) for x in ev[len(first) + 1:] if "split" in x]
        self.assertEqual(split[:3], back[::-1])
        self.assertEqual(sorted(split[:4]), [split[2], split[1], split[0], split[3]])        # blue green red alpha

    def test_changes(self):
        j = self.job(FORMATS, "0x1F34F0")
        _ranks, moved = T.changed(j)
        self.assertTrue(j.result()[0]["ok"])
        self.assertEqual(len(moved), 1)
        ranks, _moved = T.changed(j, T.parse_keys("header-40"))
        self.assertTrue(ranks and not j.result()[0]["ok"])
        _ranks, none = T.changed(j, (), "all")
        self.assertTrue(not none and not j.result()[0]["ok"])

    def test_colour_and_code(self):
        import regorder
        j = self.job(FORMATS, "_rpXbInstanceVertices")
        t = regorder.trace(j.command(), "_" + j.name, limit=100)
        got = [x for x in T.colour(t) if x.strip().startswith(("header/", "mem/"))]
        self.assertTrue("-> esi" in got[0] and "-> edi" in got[1], got)
        self.assertIn("rank", T.colour(t, {"header"}, j.line0)[0])
        text = open(j.src, encoding="utf-8").read().splitlines()
        line = next(i for i, s in enumerate(text, 1) if i > j.line0 and "if (positions != NULL)" in s)
        self.assertTrue(any(x.startswith("line %d " % line) and "positions" in x for x in T.code(j, 1)))

    def test_ranks_and_slots(self):
        """0x1FAE90: size is split and does not show in --colour under its own number; piece never shares a slot with what lives round it"""
        import regorder
        j = self.job(WAVE, "0x1FAE90")
        got = T.all_ranks(regorder.trace(j.command(), "_" + j.name, limit=100), j.line0)
        rank = [int(x.split("rank")[1].split()[0]) for x in got]
        self.assertEqual(rank, sorted(rank, reverse=True))
        size = next(x for x in got if x.startswith("size/"))
        self.assertEqual(size.split("pos")[1].split()[1], "-")
        self.assertEqual(len(size.split("read")[1].split("  ")[0].split()), 3)              # for the memory, the test, the call
        slots = T.slots(j)
        self.assertTrue(any(x.startswith("piece ") and "28 bytes" in x and "write" in x.split("lives with")[1] for x in slots), slots)
        self.assertIn("slot of 4 bytes: wave write", " | ".join("slot of 4 bytes: " + " ".join(sorted(x.split(": ")[1].split())) for x in slots if x.startswith("slot of 4")))

    def test_sched_and_operands(self):
        """0x1F73C0: the model gives the compiler's order for every region; the first product's factors are sorted by number"""
        import schedorder
        j = self.job(LISTENER, "0x1F73C0")
        t = T.sched(j)
        a, b, c, d = schedorder.check(t)
        self.assertTrue(b and a == b and c >= d - 1, (a, b, c, d))
        self.assertEqual(t["game"], {})                                                      # it matches, so no row differs
        ops = [x for x in T.operands(j) if " *    " in x]
        self.assertGreaterEqual(len(ops), 6)                                                 # six products, sorted by more than one pass
        for x in ops:
            keys = [int(k.split()[0], 16) for k in x.split(" *    ")[1].split("  >  ")]
            self.assertEqual(keys, sorted(keys, reverse=True))


if __name__ == "__main__":
    unittest.main(warnings="ignore")
