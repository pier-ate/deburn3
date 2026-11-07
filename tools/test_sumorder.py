"""Unit tests for tools/sumorder.py scan()/compare(): python tools/test_sumorder.py"""
import os
import sys
import unittest
from collections import namedtuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sumorder  # noqa: E402

I = namedtuple('I', 'mnemonic op_str')

# 0xEB5E0's y0: the game loads the global and adds the hoisted constant (xmm6) ...
GAME = [I('movss', 'xmm0, dword ptr [0x571b2c]'), I('addss', 'xmm0, xmm6'),
        I('movss', 'xmm1, dword ptr [edi + 0x108]'), I('addss', 'xmm1, xmm0')]
# ... ours copied the constant and added the memory operand
OURS = [I('movaps', 'xmm0, xmm6'), I('addss', 'xmm0, dword ptr [0x10012340]'),
        I('movss', 'xmm1, dword ptr [edi + 0x108]'), I('addss', 'xmm1, xmm0')]


class T(unittest.TestCase):
    def test_counts(self):
        self.assertEqual(sumorder.counts(GAME), (2, 0))
        self.assertEqual(sumorder.counts(OURS), (1, 1))

    def test_abs_normalised(self):
        g, o = sumorder.scan(OURS)
        self.assertEqual(o, ['[abs]'])
        self.assertEqual(g, ['[edi + 0x108]'])

    def test_compare_lead(self):
        r = sumorder.compare(GAME, OURS)
        self.assertEqual(r[:5], (1, 2, 1, 0, 1))
        self.assertEqual(r[5], ['[abs]'])

    def test_no_lead_when_equal(self):
        self.assertIsNone(sumorder.compare(GAME, GAME))

    def test_window_breaks_on_reuse(self):
        # xA is overwritten before the add: not a pair
        ins = [I('movss', 'xmm0, dword ptr [esp + 4]'), I('cvtsi2ss', 'xmm0, eax'), I('addss', 'xmm0, xmm1')]
        self.assertEqual(sumorder.counts(ins), (0, 0))

    def test_gp(self):
        game = [I('mov', 'eax, dword ptr [esi + 0x10]'), I('add', 'eax, ecx')]
        ours = [I('mov', 'eax, ecx'), I('add', 'eax, dword ptr [esi + 0x10]')]
        self.assertEqual(sumorder.counts(game, gp=True), (1, 0))
        self.assertEqual(sumorder.counts(ours, gp=True), (0, 1))
        self.assertEqual(sumorder.counts(ours), (0, 0))
        self.assertEqual(sumorder.compare(game, ours, gp=True)[5], ['[esi + 0x10]'])

    def test_mem_pairs(self):
        # 0x1C3750's size.x product: game xf->scale.x first, ours out.size.x first (esc596)
        game = [I('movss', 'xmm1, dword ptr [eax + 0x28]'), I('mulss', 'xmm1, dword ptr [esp + 0x38]')]
        ours = [I('movss', 'xmm1, dword ptr [esp + 0x38]'), I('mulss', 'xmm1, dword ptr [eax + 0x28]')]
        self.assertEqual(sumorder.scan_mem(game), [('[eax + 0x28]', '[esp + 0x38]')])
        r = sumorder.compare_mem(game, ours)
        self.assertEqual(r[0], 1)
        self.assertEqual(r[5], ['[eax + 0x28]*[esp + 0x38]'])
        self.assertIsNone(sumorder.compare_mem(game, game))

    def test_subss_ignored(self):
        ins = [I('movaps', 'xmm0, xmm6'), I('subss', 'xmm0, dword ptr [esp + 4]')]
        self.assertEqual(sumorder.counts(ins), (0, 0))


if __name__ == '__main__':
    unittest.main()
