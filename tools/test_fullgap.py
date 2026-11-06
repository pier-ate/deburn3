"""Unit tests for tools/fullgap.py (aligns, ancestors, cmp): python tools/test_fullgap.py"""
import contextlib
import io
import json
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fullgap  # noqa: E402


class Img:
    def __init__(self, base, code):
        self.base, self.code = base, code

    def read(self, va, n):
        o = va - self.base
        return self.code[o:o + n]


class TestAligns(unittest.TestCase):
    def test_aligned_frame(self):
        # push ebp; mov ebp,esp; and esp,-8; sub esp,0x10; ret
        img = Img(0x1000, bytes.fromhex("55" "8bec" "83e4f8" "83ec10" "c3"))
        self.assertTrue(fullgap.aligns(img, 0x1000))

    def test_plain_frame(self):
        # push ebp; mov ebp,esp; sub esp,8; mov esp,ebp; pop ebp; ret
        img = Img(0x1000, bytes.fromhex("55" "8bec" "83ec08" "8be5" "5d" "c3"))
        self.assertFalse(fullgap.aligns(img, 0x1000))

    def test_and_after_ret_ignored(self):
        # xor eax,eax; push ebp; pop ebp; ret; and esp,-8 (the next function's prologue)
        img = Img(0x1000, bytes.fromhex("33c0" "55" "5d" "c3" "83e4f8"))
        self.assertFalse(fullgap.aligns(img, 0x1000))


class TestAncestors(unittest.TestCase):
    def test_bfs_distance_and_next_hop(self):
        ctx = fullgap.Ctx.__new__(fullgap.Ctx)
        ctx.callers = {3: {2}, 2: {1, 4}, 1: set(), 4: {1}}
        anc = ctx.ancestors(3, 6)
        self.assertEqual(anc[2], (1, 3))
        self.assertEqual(anc[1], (2, 2))     # shortest path 1 -> 2 -> 3
        self.assertEqual(anc[4], (2, 2))
        self.assertEqual(ctx.ancestors(3, 1), {2: (1, 3)})


class TestCmp(unittest.TestCase):
    def test_gained_lost(self):
        with tempfile.TemporaryDirectory() as d:
            a, b = os.path.join(d, "a.json"), os.path.join(d, "b.json")
            json.dump({"matched": 1, "files": {"src/x.cpp": {"0x00001000": "MATCH", "0x00002000": "differs"}}},
                      open(a, "w"))
            json.dump({"matched": 1, "files": {"src/x.cpp": {"0x00001000": "differs", "0x00002000": "MATCH"}}},
                      open(b, "w"))
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                fullgap.cmp(a, b)
            text = out.getvalue()
            self.assertIn("gained 1\n  0x2000 src/x.cpp", text)
            self.assertIn("lost 1\n  0x1000 src/x.cpp", text)


if __name__ == "__main__":
    unittest.main()
