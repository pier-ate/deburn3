"""Tests of tools/objcensus.py (no link needed): python tools/test_objcensus.py"""
import os
import sys
import unittest

import capstone

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import objcensus as oc  # noqa: E402


class Img:
    """one function from its bytes, as convprobe's image gives it"""
    def __init__(self, code, va=0x20000):
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        md.detail = True
        self.ins = list(md.disasm(bytes.fromhex(code), va))

    def func(self, _va):
        return self.ins

    def ret_bytes(self, _va):
        return 0


class Extents(unittest.TestCase):
    def test_field_through_an_address(self):        # mov eax, 0x557880; mov dword ptr [eax+0x1F0], ecx; ret
        s = oc.analyse(Img("b880785500" "8988f0010000" "c3"), 0x20000)
        self.assertEqual([(a, b, c) for a, b, _at, c, _m in s.abs], [(0x557880, 0x557880 + 0x1F4, False)])

    def test_clear_with_a_constant_count(self):     # xor eax,eax; mov ecx,0x1E; mov edi,0x44CAA8; rep stosd; ret
        s = oc.analyse(Img("33c0" "b91e000000" "bfa8ca4400" "f3ab" "c3"), 0x20000)
        self.assertEqual([(a, b, c) for a, b, _at, c, _m in s.abs], [(0x44CAA8, 0x44CB20, True)])

    def test_field_through_an_argument(self):       # mov byte ptr [esi+0x74], 1; ret
        s = oc.analyse(Img("c6467401" "c3"), 0x20000)
        self.assertEqual(s.arg["esi"][0][0], 0x75)


class RefClass(unittest.TestCase):
    def test_classes(self):
        self.assertEqual([oc.ref_class(k) for k in (set(), {"READ"}, {"WRITE"}, {"READ", "WRITE"}, {"DATA"})],
                         ["none", "read", "write", "mixed", "mixed"])


if __name__ == "__main__":
    unittest.main()
