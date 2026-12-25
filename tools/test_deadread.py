"""tests for deadread.py (no compiler needed)"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import deadread  # noqa: E402


class T(unittest.TestCase):
    def kinds(self, g, o):
        return [x[0] for x in deadread.order_rows(g, o)]

    def test_sib(self):
        self.assertEqual(self.kinds(["mov eax, dword ptr [ecx + esi + 4]"], ["mov eax, dword ptr [esi + ecx + 4]"]), ["SIB"])

    def test_role(self):
        g = ["ret", "movss xmm0, [esi + 4]", "mulss xmm0, xmm1", "ret"]
        o = ["ret", "movaps xmm0, xmm1", "mulss xmm0, [esi + 4]", "ret"]
        self.assertEqual(self.kinds(g, o), ["ROLE"])

    def test_mem_and_dest(self):
        g = ["movss xmm0, [esi + 4]", "mulss xmm0, [esi + 8]"]
        o = ["movss xmm0, [esi + 8]", "mulss xmm0, [esi + 4]"]
        self.assertEqual(self.kinds(g, o), ["MEM"])
        self.assertEqual(self.kinds(["addss xmm0, xmm1"], ["addss xmm1, xmm0"]), ["DEST"])

    def test_other_difference(self):
        self.assertEqual(self.kinds(["mov eax, [esi]"], ["mov ecx, [esi]"]), [])

    def test_insert(self):
        t = "// FUNCTION: 0x00001234\nvoid F()\n{\n    a();\n    b();\n}\n"
        self.assertIn("{\n    { float z = s.x; }\n    a();", deadread.insert(t, 0x1234, "s.x@top"))
        r = deadread.insert(t, 0x1234, "s.x + 1@4+int:i@5")
        self.assertIn("{ float z = s.x + 1; }\n    a();\n    { int z = i; }\n    b();", r)


if __name__ == "__main__":
    unittest.main()
