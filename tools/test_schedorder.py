"""Tests of the models in tools/schedorder.py and tools/scratchorder.py (no compiler): python tools/test_schedorder.py;
--build also traces a toy through the compiler (a few seconds)."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import schedorder as s  # noqa: E402
import scratchorder as c  # noqa: E402

TOY = """
struct T { int q[8]; };
extern T g_a, g_b;
__declspec(noinline) void F000(T *t, T *u) { t->q[0] = u->q[1]; t->q[2] = u->q[3]; t->q[4] = u->q[5]; g_a.q[1] = u->q[6]; g_b.q[2] = t->q[7]; }
T g_a, g_b;
extern "C" __declspec(dllexport) void HarnessEntry(T *t, T *u) { F000(t, u); }
"""


def region(nodes, edges):
    """nodes = [(flags, unit)] between an entry and an exit node; edges = [(from, to, latency)] numbered from 1"""
    n = len(nodes)
    e = [[0, i, 1, 0, 0] for i in range(1, n + 1)] + [[a, b, 1, lat, 0] for a, b, lat in edges] + [[i, n + 1, 1, 0, 0] for i in range(1, n + 1)]
    N = [dict(fl=f, unit=u, occ=1, seq=i, cls=1) for i, (f, u) in enumerate([(0, 0)] + list(nodes) + [(0, 0)])]
    r = dict(nodes=N, edges=e, units=[0, 1, 2], caps=[1, 1, 1], width=3)
    h, succ = s.heights(r)
    for i, q in enumerate(N):
        q["h"], q["succ"] = h[i], len(succ[i])
        q["prio"] = s.priority(q["fl"], h[i], len(succ[i]))
    return r


def order(r):
    return [i for g in s.run(r)[0] for i in g]


class Scheduler(unittest.TestCase):
    def test_priority(self):
        self.assertEqual(s.priority(0, 3, 2), 5 * 1024)
        self.assertEqual(s.priority(4, 3, 2), 37 * 1024)                    # reads memory: + 32
        self.assertEqual(s.priority(2, 3, 2), 5 * 1024 + (1 << 23))         # feeds the compare before the jump

    def test_equal_keeps_source_order(self):
        self.assertEqual(order(region([(0, 0), (0, 0), (0, 0)], [])), [1, 2, 3])

    def test_load_rises_store_sinks(self):
        self.assertEqual(order(region([(8, 1), (4, 1)], [])), [2, 1])       # store, load on one unit

    def test_successor_decides_two_loads(self):
        self.assertEqual(order(region([(4, 1), (4, 1), (8, 1)], [(2, 3, 1)]))[0], 2)    # 0x17FB10: a store that may alias


class Scratch(unittest.TestCase):
    RING = [1, 2, 3]

    def test_ring(self):
        self.assertEqual(c.step(self.RING, 0, {1, 2, 3}), (1, 1, "ring"))
        self.assertEqual(c.step(self.RING, 0, {2, 3}), (2, 2, "ring"))      # EAX in use: skipped (0xDDCF0 row 18)
        self.assertEqual(c.step(self.RING, 1, {1, 3}), (3, 0, "ring"))      # a web lives in ECX (0x11ECF0 `setne dl`)
        self.assertEqual(c.step(self.RING, 2, {1, 2}), (1, 1, "ring"))

    def test_wish_leaves_the_ring(self):
        self.assertEqual(c.step(self.RING, 2, {1, 2, 3}, wish=2), (2, 2, "wish"))
        self.assertEqual(c.step(self.RING, 0, {1, 3}, wish=2), (1, 1, "ring"))

    def test_first_free(self):
        self.assertEqual(c.step(self.RING, 1, {4, 7}, 0, [1, 2, 3, 7, 8, 4]), (7, 1, "first free"))


@unittest.skipUnless("--build" in sys.argv, "--build")
class Build(unittest.TestCase):
    def test_toy(self):
        import slotorder
        os.makedirs("build/schedorder", exist_ok=True)
        p = "build/schedorder/test_toy.cpp"
        with open(p, "w") as f:
            f.write(TOY)
        cmd, _, d = slotorder.build(None, None, p, out="build/schedorder")
        g, n, a, b = s.check(s.trace(cmd, "?F000@"))
        self.assertEqual((g, a), (n, b))
        t = c.trace(cmd, "?F000@")
        self.assertGreater(len(t["picks"]), 2)
        self.assertEqual(*c.check(t))


if __name__ == "__main__":
    unittest.main(argv=[a for a in sys.argv if a != "--build"])
