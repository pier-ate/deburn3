"""Unit tests for tools/symstarts.py classify(): python tools/test_symstarts.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import symstarts  # noqa: E402

BASE = 0x1000
# f1 @0x1000: mov eax,[esp+4] (4) ; mov ecx,1 (5) ; ret (1) ; int3 x6 -> 0x1010
# f2 @0x1010: push esi (1) ; mov esi,eax (2) ; pop esi (1) ; ret (1) ; then f3 @0x1015 unpadded: xor eax,eax ; ret
CODE = (bytes.fromhex("8b442404" "b901000000" "c3") + b"\xcc" * 6
        + bytes.fromhex("56" "8bf0" "5e" "c3") + bytes.fromhex("33c0" "c3") + b"\xcc" * 8
        + bytes.fromhex("8b442404" "c3"))   # 0x1020: not in any function (after padding)


def read(va, n):
    o = va - BASE
    if o < 0 or o >= len(CODE):
        return None
    return CODE[o:o + n]


def classify(addr, funcs, strong=frozenset()):
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    funcs = sorted(funcs)
    fvas = [f[0] for f in funcs]
    return symstarts.classify(addr, set(fvas), funcs, fvas, read, md, strong)[0]


class Classify(unittest.TestCase):
    def test_start(self):
        self.assertEqual(classify(0x1000, [(0x1000, 16), (0x1010, 5)]), "START")

    def test_misaligned(self):
        self.assertEqual(classify(0x1002, [(0x1000, 16)]), "MISALIGNED")

    def test_mid(self):
        self.assertEqual(classify(0x1004, [(0x1000, 16)]), "MID")

    def test_merged_after_ret(self):
        # Ghidra merged f3 into f2 (one function 0x1010..0x1018): 0x1015 follows a ret
        self.assertEqual(classify(0x1015, [(0x1010, 8)]), "MERGED")

    def test_gap_pad(self):
        self.assertEqual(classify(0x1020, [(0x1000, 16)]), "GAP-PAD")

    def test_gap_ret(self):
        self.assertEqual(classify(0x1015, [(0x1000, 16), (0x1010, 5)]), "GAP-RET")

    def test_fallin(self):
        # a Ghidra-only start right where the previous function falls through (no ret/jmp before it)
        self.assertEqual(classify(0x1004, [(0x1000, 4), (0x1004, 12)]), "FALLIN")
        # the same address known from a src annotation is a real start
        self.assertEqual(classify(0x1004, [(0x1000, 4), (0x1004, 12)], strong={0x1004}), "START")


if __name__ == "__main__":
    unittest.main()
