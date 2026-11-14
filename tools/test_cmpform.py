"""Tests for tools/cmpform.py (esc662). Run: python tools/test_cmpform.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cmpform  # noqa: E402


class I:
    def __init__(self, text):
        self.mnemonic, _, self.op_str = text.partition(' ')
        if self.mnemonic == 'rep':
            self.mnemonic, self.op_str = text, ''
            self.mnemonic = 'rep movsd' if 'movsd' in text else text


def L(*lines):
    return [I(s) for s in lines]


class CmpForm(unittest.TestCase):
    def test_norm(self):
        self.assertEqual(cmpform.norm_mem('dword ptr [edi + 0x10]'), '[r + 0x10]')
        self.assertEqual(cmpform.norm_mem('dword ptr [0x4d6170]'), '[abs]')
        self.assertEqual(cmpform.norm_mem('dword ptr [esp + 0x14]'), '[stk]')
        self.assertEqual(cmpform.norm_mem('byte ptr [eax + ecx*4 + 2]'), 'b [r + r*4 + 2]')

    def test_mr(self):
        # 0x18510: game `mov edx,[ecx]; cmp [edi],edx`, ours `mov edx,[edi]; cmp edx,[ecx]`
        game = L('mov edx, dword ptr [ecx + 8]', 'cmp dword ptr [edi + 4], edx', 'jne 0x10')
        ours = L('mov edx, dword ptr [ecx + 8]', 'cmp edx, dword ptr [esi + 4]', 'jne 0x10')
        self.assertEqual(cmpform.compare(game, ours), [('MR', 1, ['[r + 4]'])])
        self.assertEqual(cmpform.compare(ours, game), [('RM', 1, ['[r + 4]'])])
        self.assertEqual(cmpform.compare(game, game), [])

    def test_mr_needs_same_operand(self):
        game = L('cmp dword ptr [edi + 4], edx')
        ours = L('cmp edx, dword ptr [esi + 8]')
        self.assertEqual(cmpform.compare(game, ours), [])

    def test_imm_ignored(self):
        self.assertEqual(cmpform.compare(L('cmp dword ptr [edi + 4], 3'), L('cmp eax, dword ptr [edi + 4]')), [])

    def test_rr(self):
        # 0x2AF10: the game loads both sides (a struct copy), ours compares with memory
        game = L('mov edi, dword ptr [eax*8 + 0x64b2b0]', 'mov ebx, dword ptr [ecx]', 'cmp ebx, edi')
        ours = L('mov ecx, dword ptr [eax]', 'cmp ecx, dword ptr [eax + ebp]')
        self.assertEqual(cmpform.compare(game, ours), [])
        self.assertEqual(cmpform.compare(game, ours, loose=True), [('RR', 1, ['[r + r]'])])
        self.assertEqual(cmpform.compare(game, game, loose=True), [])

    def test_movs(self):
        # 0x18440: memcpy = count, source, destination; struct assignment = source, count, destination
        game = L('mov esi, dword ptr [esp + 0x10]', 'mov ecx, 0x127', 'add esi, 0xe390', 'mov edi, ebx',
                 'rep movsd')
        ours = L('mov esi, dword ptr [esp + 0x10]', 'add esi, 0xe390', 'mov ecx, 0x127', 'mov edi, ebx',
                 'rep movsd')
        self.assertEqual(cmpform.compare(game, ours), [('CS', 1, ['ecx=0x127'])])
        self.assertEqual(cmpform.compare(ours, game), [('SC', 1, ['ecx=0x127'])])
        self.assertEqual(cmpform.compare(ours, ours), [])

    def test_movs_other_count(self):
        game = L('mov ecx, 0x10', 'lea esi, [eax + 4]', 'rep movsd')
        ours = L('lea esi, [eax + 4]', 'mov ecx, 0x20', 'rep movsd')
        self.assertEqual(cmpform.compare(game, ours), [])

    def test_movs_window_stops_at_call(self):
        game = L('mov ecx, 0x10', 'call 0x1234', 'lea esi, [eax + 4]', 'rep movsd')
        self.assertEqual(sum(cmpform.scan_movs(game).values()), 0)


if __name__ == '__main__':
    unittest.main()
