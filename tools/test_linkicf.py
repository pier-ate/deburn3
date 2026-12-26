"""Tests for tools/linkicf.py's copy of the linker's sort (python tools/test_linkicf.py)."""
import os
import random
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import linkicf  # noqa: E402


class Sort(unittest.TestCase):
    def test_sorts(self):
        rnd = random.Random(1)
        for n in list(range(0, 40)) + [500, 3000]:
            a = [rnd.randrange(12) for _ in range(n)]
            b = list(a)
            linkicf.crt_qsort(b, lambda x, y: x - y)
            self.assertEqual(b, sorted(a))

    def test_not_stable(self):
        """equal elements do not keep their order: which copy of a function comes first depends on the others"""
        rows = [("", 0, i % 3, 16, 0) for i in range(30)]
        o = linkicf.order(rows)
        self.assertEqual([rows[i][2] for i in o], sorted(r[2] for r in rows))
        self.assertNotEqual(o, sorted(range(30), key=lambda i: rows[i][2]))

    def test_keys(self):
        rows = [("a", 1, 2, 5, 0), ("b", 1, 0, 90, 0), ("c", 1, 2, 4, 0)]       # relocations first, then the size
        self.assertEqual(linkicf.order(rows), [1, 2, 0])


if __name__ == "__main__":
    unittest.main()
