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

    def test_fast_sort(self):
        """(q29x) the written-out sort gives crt_qsort's order, equal elements included"""
        rnd = random.Random(3)
        for n in list(range(0, 60)) + [300, 2000, 5000]:
            for spread in (2, 9, 400):
                rows = [("", 0, rnd.randrange(spread), rnd.randrange(spread), 0) for _ in range(n)]
                a = list(range(n))
                linkicf.crt_qsort(a, lambda x, y: rows[x][2] - rows[y][2] or rows[x][3] - rows[y][3])
                self.assertEqual(linkicf.order(rows), a)

    def test_keys(self):
        rows = [("a", 1, 2, 5, 0), ("b", 1, 0, 90, 0), ("c", 1, 2, 4, 0)]       # relocations first, then the size
        self.assertEqual(linkicf.order(rows), [1, 2, 0])

    def test_pads(self):
        """(q27x) the number of COMDATs that puts the wanted copy first, counted with none in the list; textpad.obj's own rows do not count"""
        t = [("f%d.obj" % i, 1, i % 2, 16 + i % 5, 0) for i in range(60)] + [("fadesc.obj", 23, 2, 16, 0), ("buddyapi.obj", 7, 2, 16, 0)]
        saved, linkicf.CHOICES = linkicf.CHOICES, [(".text", "BuddyRosterName", [("buddyapi.obj", None)], [("fadesc.obj", 23)])]
        try:
            n, wrong = linkicf.pads([(".text", [("textpad.obj", 2, 0, 1, 0)] + t), (".rdata", t)], {"buddyapi.obj": 7})
            self.assertEqual(wrong, [])
            self.assertLessEqual({s for _n, s in n[".text"]}, {1})
            n = sum(k for k, _s in n[".text"])
            for k in range(n + 1):
                o = linkicf.order([("", 0, 0, 1, 0)] * k + t)
                self.assertEqual(o.index(k + 61) < o.index(k + 60), k == n)
            # (q29x) a copy the program does not refer to is no rival, and a group whose files are not there asks for nothing
            dead = [r[:4] + (0x60101020 if r[0] == "fadesc.obj" else 0x60103020,) for r in t]
            self.assertEqual(linkicf.pads([(".text", dead)], {"buddyapi.obj": 7}), ({".text": []}, []))
            self.assertEqual(linkicf.pads([(".text", t[:60])], {"buddyapi.obj": 7}), ({".text": []}, []))
        finally:
            linkicf.CHOICES = saved

    def test_two_sizes(self):
        """(q29x) where no number of one-byte COMDATs alone gives every choice, a second size does"""
        rnd = random.Random(7)
        t = [("f%d.obj" % i, 1, rnd.randrange(3), rnd.randrange(1, 40), 0) for i in range(400)]
        pairs = []
        for p in range(6):
            r, s = rnd.randrange(3), rnd.randrange(1, 40)
            t.insert(rnd.randrange(len(t)), ("w%d.obj" % p, 1, r, s, 0))
            t.insert(rnd.randrange(len(t)), ("l%d.obj" % p, 1, r, s, 0))
            pairs.append((".text", "pair %d" % p, [("w%d.obj" % p, 1)], [("l%d.obj" % p, 1)]))
        saved, linkicf.CHOICES = linkicf.CHOICES, pairs
        try:
            n, wrong = linkicf.pads([(".text", t)], {}, limit=20, seconds=60)
        finally:
            linkicf.CHOICES = saved
        self.assertEqual(wrong, [])
        front = [("", 0, 0, s, 0) for k, s in n[".text"] for _ in range(k)]
        o = linkicf.order(front + t)
        place = {(t[i - len(front)][0]): o.index(i) for i in range(len(front), len(front) + len(t))}
        self.assertTrue(all(place["w%d.obj" % p] < place["l%d.obj" % p] for p in range(6)))

    def test_choices(self):
        """every group's choices name no copy twice, and a name stands with the game's address"""
        for g, name, win, others in linkicf.CHOICES:
            self.assertFalse(set(win) & set(others), name)
            self.assertRegex(name, r" 0x[0-9A-F]{5,6}$")
            self.assertTrue(win and others, name)

    def test_choices_equal(self):
        """(q29x) EQUAL: every other referenced section with the same size, flags and checksum is a rival; "*": all sections of the object"""
        rnd = random.Random(5)
        t = [(" CIL module", i, 0, rnd.randrange(4, 9), 0x60503020, 100 + i) for i in range(500)]
        for i in range(0, 300, 20):
            t[i] = (" CIL module", i, 0, 6, 0x60503020, 7)              # ours, with the bytes of the library's function
        t[3] = (" CIL module", 3, 0, 6, 0x60501020, 7)                  # not referenced: no rival
        t[200:200] = [("rw.obj", k + 1, 0, 6, 0x60503020, 7) for k in range(30)]
        saved, linkicf.CHOICES = linkicf.CHOICES, [(".text", "_f 0x11000", [("rw.obj", "*")], linkicf.EQUAL)]
        try:
            n, wrong = linkicf.pads([(".text", t)], {})
            self.assertEqual(wrong, [])
            front = [("", 0, 0, s, 0) for k, s in n[".text"] for _ in range(k)]
            first = next(i for i in linkicf.order(front + t) if i >= len(front) and t[i - len(front)][5] == 7 and t[i - len(front)][4] & 0x2000)
            self.assertEqual(t[first - len(front)][0], "rw.obj")
            self.assertEqual(linkicf.pads([(".text", t[:200])], {}), ({".text": []}, []))       # the object is not there: nothing to ask for
        finally:
            linkicf.CHOICES = saved

    def test_shifts(self):
        """(q29x) runs of code at another place than the game's; a name our map lacks does not end a run"""
        sec = {".text": (0x11000, 0x1000), "XNET": (0x20000, 0x100)}
        starts = {".text": 0x401000, "XNET": 0x500000}
        names = {0x11000: "a", 0x11100: "b", 0x11200: "gone", 0x11300: "c", 0x11400: "d", 0x20010: "e", 0x90000: "outside"}
        sym = {"a": 0x401000, "b": 0x4010F0, "c": 0x4012F0, "d": 0x401400, "e": 0x500000, "outside": 0}
        self.assertEqual(linkicf.shifts(sym, starts, sec, names), [(0x11100, 0x11300, -0x10, 2), (0x20010, 0x20010, -0x10, 1)])

    def test_lists_file(self):
        """(q29x) a recorded list read back is the one that was written"""
        import tempfile
        res = [(".text", [("a.obj", 3, 0, 6, 0x60503020, 0x174A4D2), (" CIL module", 9, 2, 33, 0x60501020, 5)]), ("XNET", [("", 0, 0, 0, 0, 0)])]
        with tempfile.TemporaryDirectory() as d:
            linkicf.write_lists(res, os.path.join(d, "x.tsv"))
            self.assertEqual(linkicf.read_lists(os.path.join(d, "x.tsv")), res)

    def test_object_names(self):
        """(q29x) a stale text in another field of a module does not name it"""
        t = {i: ["", "", "f%d.obj" % i, ""] for i in range(9)}
        t[9] = ["", "race__placement.obj", "networkqueue.obj", ""]
        t[10] = ["", "", "", "CIL module"]
        n = linkicf.object_names(t)
        self.assertEqual((n[3], n[9], n[10]), ("f3.obj", "networkqueue.obj", "CIL module"))


if __name__ == "__main__":
    unittest.main()
