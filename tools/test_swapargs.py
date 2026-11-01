"""Unit tests for tools/swapargs.py: python tools/test_swapargs.py"""
import os
import re
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import swapargs  # noqa: E402


def run(text, name='Alloc', arity=2, order=(1, 0), recv=None, excl=None, rename=None):
    report = []
    out, n = swapargs.rewrite(text, name, arity, list(order),
                              re.compile(recv) if recv else None,
                              re.compile(excl) if excl else None, 'x.cpp', report, rename)
    return out, n


class Swap(unittest.TestCase):
    def test_member_call(self):
        out, n = run('p = g_d.Alloc(a, f(b, c));')
        self.assertEqual((out, n), ('p = g_d.Alloc(f(b, c), a);', 1))

    def test_arity_filter(self):
        out, n = run('Alloc(a);')
        self.assertEqual((out, n), ('Alloc(a);', 0))

    def test_comment_skipped(self):
        src = '// Alloc(a, b)\n'
        self.assertEqual(run(src), (src, 0))


class Rename(unittest.TestCase):
    SRC = ('CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)\n{\n}\n'
           'void g() { g_feTexDict.Alloc(root, layer + 1); }\n')

    def test_rename_qualified_only(self):
        out, n = run(self.SRC, recv=r'^:*CFeTexDict$', rename='AllocNode')
        self.assertEqual(n, 1)
        self.assertIn('CFeTexDict::AllocNode(int layer, int parent)', out)
        self.assertIn('g_feTexDict.Alloc(root, layer + 1)', out)

    def test_rename_without_reorder(self):
        out, n = run(self.SRC, order=(0, 1), recv=r'^:*CFeTexDict$', rename='AllocNode')
        self.assertEqual(n, 1)
        self.assertIn('CFeTexDict::AllocNode(int parent, int layer)', out)

    def test_inline_definition(self):
        src = 'inline CFeSpriteDef *CFeTexDict::Alloc(int pool, int parentId)\n'
        out, _ = run(src, recv=r'^:*CFeTexDict$', rename='AllocNode')
        self.assertEqual(out, 'inline CFeSpriteDef *CFeTexDict::AllocNode(int parentId, int pool)\n')


if __name__ == '__main__':
    unittest.main()
