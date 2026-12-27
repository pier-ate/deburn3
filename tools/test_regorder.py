"""Tests of tools/regorder.py's model (no compiler): python tools/test_regorder.py; --build also traces a toy (a few seconds)."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import regorder as r  # noqa: E402

GPR = [1, 2, 3, 7, 8, 4, 6]
TOY = """
struct T { int q[8]; };
extern char g_obj[64]; extern void *g_dst; extern int g_x;
struct Obj { int a; void Set() { g_dst = this; } };
__declspec(noinline) void Call(int n) { for (int i = 0; i < n; i++) g_x += n ^ i; }
__declspec(noinline) void F000(T *t) { t->q[1] = (int)g_obj; Call(3); g_dst = g_obj; }
__declspec(noinline) void F001(T *t) { t->q[1] = (int)g_obj; Call(3); ((Obj *)g_obj)->Set(); }
char g_obj[64]; void *g_dst; int g_x;
extern "C" __declspec(dllexport) void HarnessEntry(T *t) { F000(t); F001(t); }
"""


class Model(unittest.TestCase):
    def test_same_name(self):
        """rwaK: a trace of the variant Name took NameReal of the included file; C names count as a whole, any part of a C++ name will do"""
        from c2dbg import same_name
        self.assertTrue(same_name("_Name", "_Name") and same_name("_Name", "_Name@8") and same_name("?F000@", "?F000@@YAXPAUT@@@Z"))
        self.assertFalse(same_name("_Name", "_NameReal") or same_name("_Name", "__Name") or same_name("?F000@", "?F001@@YAXPAUT@@@Z"))

    def test_order(self):
        # 0x21790: key, then the larger pos (inside a block: the earlier definition, each block is walked from its end), then the higher web number
        self.assertEqual(r.key_order([(3, 10, 0), (9, 10, 0), (13, 42, 7), (10, 25, 0)]), [13, 10, 9, 3])
        self.assertEqual(r.key_order([(36, 80, 201), (34, 80, 203)]), [34, 36])
        # m52x, 0x18F060: tags (5, a parameter: the entry block) and b (69, set in two arms: later blocks); the later block goes first
        self.assertEqual(r.key_order([(5, 22, 58), (69, 22, 61)]), [69, 5])
        # m52x, 0x48C00's loop body, one block: the products of lines 58 (361) and 59 (352, 349) in code order
        self.assertEqual(r.key_order([(67, 1440, 352), (64, 1440, 361), (68, 1440, 349)]), [64, 67, 68])

    def test_choose(self):
        self.assertEqual(r.choose({7, 8, 6}, GPR, {}), 7)
        self.assertEqual(r.choose({7, 8, 6}, GPR, {7: 1}), 8)
        self.assertEqual(r.choose({1, 4}, GPR, {4: -1}), 4)
        self.assertIsNone(r.choose(set(), GPR, {}))

    def test_costs(self):
        c = r.costs([(7, 1)], [(6, {4, 7}, [(7, 2), (3, 1)]), (1, {6}, []), (0, {8}, [(8, 5)])])
        self.assertEqual(c, {7: 1, 6: 100})

    def test_check(self):
        ev = [["round", 0], ["use", 1, 2, 1, 0xB, 0, 1, 5], ["blk", 1, 2, 3, 1, 0xB], ["thru", 1, 0, 2, 1, 0xC],
              ["list", 0, [dict(no=1, key=4, pos=0)]], ["take", dict(no=1, key=4, pos=0, saving=2, sym=0)],
              ["pick", 1, 0, GPR, [1, 7], {}, [], 1, []]]
        self.assertEqual(r.check(dict(ev=ev)), ([2, 2], [1, 1]))
        ev[2][2] = 3
        self.assertEqual(r.check(dict(ev=ev))[0], [1, 2])


@unittest.skipUnless("--build" in sys.argv, "--build")
class Build(unittest.TestCase):
    def test_this_is_another_constant(self):
        import slotorder
        os.makedirs("build/regorder", exist_ok=True)
        p = "build/regorder/test_toy.cpp"
        with open(p, "w") as f:
            f.write(TOY)
        cmd, _, d = slotorder.build(None, None, p, out="build/regorder")
        n = []
        for s in ("?F000@", "?F001@"):
            t = r.trace(cmd, s)
            k, c = r.check(t)
            self.assertEqual((k[0], c[0]), (k[1], c[1]))
            n.append(any("g_obj" in w.get("const", "") for e in t["ev"] if e[0] == "list" for w in e[2]))
        self.assertEqual(n, [True, False])


if __name__ == "__main__":
    unittest.main(argv=[a for a in sys.argv if a != "--build"])
