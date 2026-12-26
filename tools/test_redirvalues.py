"""(q23x) Tests of tools/redirvalues.py's pure parts: python tools/test_redirvalues.py"""
import os
import struct
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import redirvalues as R  # noqa: E402


class Fake:
    """an image whose addresses are its offsets"""
    def __init__(self, words, sites):
        self.d, self.sites = bytearray(struct.pack("<%dI" % len(words), *words)), sites

    def highlow_sites(self):
        return iter(self.sites)


class Values(unittest.TestCase):
    def test_numbers_are_compared_by_dword(self):
        a, b = struct.pack("<ff", 64.0, 1.0), struct.pack("<ff", 96.0, 1.0)
        self.assertFalse(R.same(a, b))                              # both begin with two zero bytes: not a string end
        self.assertTrue(R.same(a, struct.pack("<ff", 64.0, 2.0)))   # the neighbour does not matter

    def test_strings_up_to_their_end(self):
        self.assertTrue(R.same(b"ja\0us\0", b"ja\0en\0", "string"))
        self.assertFalse(R.same(b"ja\0", b"us\0", "string"))
        self.assertFalse(R.same(b"ja\0us\0", b"ja\0en\0"))
        self.assertEqual(R.text_end("ab\0c".encode("utf-16le"), True), "ab\0".encode("utf-16le"))
        self.assertEqual(R.text_end(b"abc", False), b"abc")

    def test_changed_sites(self):
        self.assertEqual(R.changed_sites(Fake([5, 6, 7], [0, 4, 8]), Fake([5, 9, 7], [0, 4, 8])), [(4, 6, 9)])

    def test_reads_place(self):
        import capstone
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        md.detail = True

        def one(h):
            return next(md.disasm(bytes.fromhex(h), 0x1000))
        self.assertTrue(R.reads_place(one("f30f1005d4c3b200"), 0xB2C3D4))       # movss xmm0, [0xb2c3d4]
        self.assertTrue(R.reads_place(one("a1d4c3b200"), 0xB2C3D4))             # mov eax, [0xb2c3d4]
        self.assertFalse(R.reads_place(one("3dd4c3b200"), 0xB2C3D4))            # cmp eax, 0xb2c3d4: the end of a table
        self.assertFalse(R.reads_place(one("8b0485d4c3b200"), 0xB2C3D4))        # mov eax, [eax*4 + 0xb2c3d4]
        self.assertFalse(R.reads_place(one("8d05d4c3b200"), 0xB2C3D4))          # lea eax, [0xb2c3d4]


if __name__ == "__main__":
    unittest.main()
