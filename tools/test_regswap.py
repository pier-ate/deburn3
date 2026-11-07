"""Unit tests for tools/regswap.py classify(): python tools/test_regswap.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import regswap  # noqa: E402


def R(kind, off, game, ours):
    return (kind, off, game, ours)


class Classify(unittest.TestCase):
    def test_scratch_only(self):
        self.assertTrue(regswap.scratch_only("mov edx, dword ptr [edi]", "mov eax, dword ptr [edi]"))
        self.assertTrue(regswap.scratch_only("setne al", "setne cl"))
        self.assertFalse(regswap.scratch_only("mov esi, eax", "mov edi, eax"))
        self.assertFalse(regswap.scratch_only("mov eax, 1", "mov eax, 1"))

    def test_pure(self):
        rows = [R(" ", 0, "push esi", "push esi"),
                R("r", 2, "mov ecx, dword ptr [esp + 8]", "mov eax, dword ptr [esp + 8]")]
        self.assertEqual(regswap.classify(rows)[0:3], ("pure", 2, "-"))

    def test_temp_c0080(self):
        # 0xC0080: the game recomputes the pointer from two stack loads; ours adds 4 to the old one
        rows = [R("<", 0xdb, "mov eax, dword ptr [esp + 0x124]", ""),
                R("<", 0xe2, "mov ecx, dword ptr [esp + 0x128]", ""),
                R(" ", 0xe9, "push ebx", "push ebx"),
                R("<", 0xfb, "lea ebp, [eax + ecx*8 + 0x14]", ""),
                R(">", None, "", "add ebp, 4"),
                R("r", 0x11e, "mov edx, dword ptr [edi]", "mov eax, dword ptr [edi]")]
        cl, first, kinds, temps = regswap.classify(rows)
        self.assertEqual((cl, first, kinds), ("temp", 0x11e, "<<<>"))
        self.assertEqual(len(temps), 4)

    def test_moved_89a20(self):
        # 0x89A20: the same movzx one row earlier in ours, in another scratch register
        rows = [R(" ", 0x17c, "inc edx", "inc edx"),
                R(">", None, "", "movzx ecx, dx"),
                R(" ", 0x17d, "mov word ptr [eax + 0xc], dx", "mov word ptr [eax + 0xc], dx"),
                R("<", 0x181, "movzx edx, dx", ""),
                R("r", 0x184, "mov dword ptr [eax + 0x68], edx", "mov dword ptr [eax + 0x68], ecx")]
        self.assertEqual(regswap.classify(rows)[0], "moved")

    def test_other_and_none(self):
        rows = [R("i", 0, "mov eax, 1", "mov eax, 2"), R("r", 5, "mov ecx, eax", "mov edx, eax")]
        self.assertEqual(regswap.classify(rows)[0], "other")
        self.assertIsNone(regswap.classify([R("r", 0, "mov esi, eax", "mov edi, eax")]))


if __name__ == "__main__":
    unittest.main()
