"""Tests for the pure parts of constset.py, constdiff.py and deadscan.py (esc349 scripts promoted in esc360).

python tools/test_constscan.py
"""
import os
import struct
import sys
import unittest
from collections import Counter, namedtuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import constdiff  # noqa: E402
import constset  # noqa: E402
import deadscan  # noqa: E402

Ins = namedtuple("Ins", "mnemonic op_str")


class ConstSet(unittest.TestCase):
    MEM = {0x3B1700: struct.pack("<f", 0.5), 0x3B1704: struct.pack("<f", 1.25),
           0x3A0000: struct.pack("<d", 2.0), 0x3B1710: bytes.fromhex("ffffff7f")}

    def read(self, a, n):
        b = self.MEM.get(a)
        return b if b and len(b) == n else None

    def test_values(self):
        insns = [Ins("fmul", "dword ptr [0x3b1700]"), Ins("movss", "xmm0, dword ptr [0x3b1704]"),
                 Ins("mulss", "xmm1, dword ptr [0x3b1700]"), Ins("fld", "qword ptr [0x3a0000]"),
                 Ins("mov", "eax, dword ptr [0x3b1700]"),            # not a float instruction
                 Ins("fld", "dword ptr [eax + 0x3b1700]"),           # not absolute
                 Ins("andps", "xmm0, xmmword ptr [0x3b1710]"),       # size 4 read of a NaN mask -> bits
                 Ins("fadd", "dword ptr [0x3b9999]")]                # unreadable
        c = constset.const_values(insns, self.read)
        self.assertEqual(c, Counter({0.5: 2, 1.25: 1, 2.0: 1, "0x7fffffff": 1}))

    def test_compare(self):
        g, n, cnt = constset.compare(Counter({0.5: 2, 1.0: 1}), Counter({0.5: 1, 3.0: 1}))
        self.assertEqual((g, n, cnt), ([1.0], [3.0], {0.5: (2, 1)}))


SRC = """\
// FUNCTION: 0x00010000
void A() { float x = 0.8f * g_k3B1700; int n = 0x10; /* 9.5f */ }
// FUNCTION: 0x00010100
void B()
{
    int k = 3;   // 7
}
"""


class ConstDiff(unittest.TestCase):
    def test_body_and_consts(self):
        b = constdiff.body(SRC, 0x10000)
        self.assertNotIn("9.5", b)
        fl, it = constdiff.consts(b, lambda a: 0.5 if a == 0x3B1700 else None)
        self.assertEqual(fl, Counter({round(constdiff.f32(0.8), 5): 1, 0.5: 1}))
        self.assertEqual(it, Counter({16: 1}))          # 0x10; the float's digits and the g_k name don't count
        self.assertIsNone(constdiff.body(SRC, 0x20000))

    def test_changed_functions(self):
        diff = "@@ -5,1 +5,1 @@\n-    int k = 2;\n+    int k = 3;\n"
        self.assertEqual(constdiff.changed_functions(SRC, diff), [0x10100])
        self.assertEqual(constdiff.changed_functions(SRC, "@@ -2 +2 @@\n"), [0x10000])
        self.assertEqual(constdiff.changed_functions(SRC, "@@ -1,0 +0,0 @@\n"), [])   # before any annotation


class DeadScan(unittest.TestCase):
    def kinds(self, body):
        return [k for k, _ in deadscan.scan_body(body)]

    def test_dead_copy(self):   # the 0x2F380 / 0x35A80 shape
        self.assertEqual(self.kinds("{ CVec4 tmp = x; tmp.w = 0; Use(x); }"), ["DEAD-COPY"])

    def test_read_is_fine(self):
        self.assertEqual(self.kinds("{ CVec4 tmp = x; tmp.w = 0; Use(tmp); }"), [])

    def test_tail_store(self):
        self.assertEqual(self.kinds("{ CVec2 o; o.y = 1; Use(o); o.x = 2; }"), ["TAIL-STORE"])

    def test_unused_and_member(self):
        self.assertEqual(self.kinds("{ CLock lock; Go(); }"), ["UNUSED"])
        self.assertEqual(self.kinds("struct S { CVec4 m_30; };"), [])   # a member, not a local
        self.assertEqual(self.kinds("{ int n; float f; }"), [])          # scalars are ignored

    def test_boolidx(self):
        self.assertEqual(self.kinds("{ return m->row[(bool)3]; }"), ["BOOLIDX"])

    def test_scan_text(self):
        rows = deadscan.scan_text("// FUNCTION: 0x2F380\nvoid F() { CRect r = g; r.x = 0; Use(g); }\n"
                                  "// FUNCTION: 0x2F400\nvoid G() { }\n")
        self.assertEqual([(va, k) for va, k, _ in rows], [(0x2F380, "DEAD-COPY")])


if __name__ == "__main__":
    unittest.main()
