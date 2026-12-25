"""Tests of tools/opsort.py that need no link."""
import os
import struct
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opsort  # noqa: E402


class Mem:
    """a fake process: {address: dword}"""

    def __init__(self, m):
        self.m = m

    def rd(self, a, n):
        return b"".join(struct.pack("<I", self.m.get(a + i, 0)) for i in range(0, n, 4))

    def u32(self, a):
        return self.m.get(a, 0)


class T(unittest.TestCase):
    def test_last_sort_of_each_pair(self):
        a, b, c = (0x14008, "[t#785+0]", [0x785]), (0x10220, "v#11", [0x11]), (0x10008, "[t#954+0]", [0x954])
        ev = [(0x2B, 0x27A, [b, a]), (0x2B, 0x27A, [a, b]), (0x2E, 0x27A, [b, c]), (0x2E, 0x27A, [b])]
        self.assertEqual(opsort.last_sorts(ev), [ev[1], ev[2]])

    def test_by_number(self):
        load, comp, big, imm = (0x14008, "", [1]), (0x10220, "", [2]), (0x2030220, "", [3]), (0x4, "", [])
        self.assertTrue(opsort.by_number((1, 0x278, [load, comp])))
        self.assertFalse(opsort.by_number((1, 0x278, [big, comp])))        # decided by the height of the subtree
        self.assertFalse(opsort.by_number((1, 0x278, [comp, imm])))

    def test_operands(self):
        n, s, q = 0x60001000, 0x60002000, 0x60003000
        m = {n + 4: 0x24F, n + 16: 0x14008, n + 24: s, s + 4: 3, s + 28: 0x785}
        self.assertEqual(opsort.operand(Mem(m), n), (0x14008, "t#785", [0x785]))
        m.update({q + 4: 0x252, q + 16: 0x1C008, q + 48: 0xFFFFFFFC, q + 52: n})
        self.assertEqual(opsort.operand(Mem(m), q), (0x1C008, "[t#785-4]", [0x785]))

    def test_pairs(self):
        a, b, c = (0x1C008, "[t#7+0]", [7]), (0x14008, "[t#5+0]", [5]), (0x4, "imm 1", [])
        ev = [(3, 0x278, [a, b, c]), (3, 0x278, [a, b, c]), (4, 0x27A, [a, a])]
        self.assertEqual(opsort.pairs(ev), [(3, 0x278, 5, 7)])      # the constant and a value against itself are no decisions

    def test_turned(self):
        q = [(0x1C008, "", [7]), (0x18008, "", [6]), (0x14008, "", [5])]
        self.assertEqual(opsort.turned(q, [(3, 0x278, 5, 7)], 3, 0x278), [2, 0, 1])
        self.assertIsNone(opsort.turned(q, [(3, 0x278, 7, 5)], 3, 0x278))      # stands so already
        self.assertIsNone(opsort.turned(q, [(4, 0x278, 5, 7)], 3, 0x278))      # another line
        self.assertIsNone(opsort.turned(q, [(3, 0x278, 9, 7)], 3, 0x278))      # not in this list

    def test_indices(self):
        self.assertEqual(opsort.indices("0-2,5,9", 6), [0, 1, 2, 5])
        self.assertEqual(opsort.indices("", 3), [0, 1, 2])

    def test_only_watches_one_function(self):
        class D(Mem):
            c, bps = 0, {}

            def g32(self, a):
                return self.c

            def cstr(self, a, n=0):
                return self.m[a]

            def addbp(self, p, f):
                self.bps[p] = f

            def delbp(self, p):
                self.bps.pop(p, None)
        d = D({0x60000004: 1, 0x60000104: 2, 1: "?Other@@", 2: "?DrawList@CStreak@@"})
        q = opsort.only("DrawList", {opsort.SORTED: print})
        d.bps = dict(q)
        d.c = 0x60000000
        q[opsort.START](d, None)
        self.assertEqual((q.hit, list(d.bps)), (False, [opsort.START]))
        d.c = 0x60000100
        q[opsort.START](d, None)
        self.assertEqual((q.hit, set(d.bps)), (True, {opsort.START, opsort.DONE, opsort.SORTED}))
        d.bps[opsort.DONE](d, None)
        self.assertEqual(d.bps, {})

    def test_chain_is_bounded(self):
        self.assertEqual(len(opsort.chain(Mem({0x60000000: 0x60000000}), 0x60000000)), 8)
        self.assertEqual(opsort.chain(Mem({}), 0), [])


if __name__ == "__main__":
    unittest.main()
