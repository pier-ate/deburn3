"""Tests for tools/symscan.py (no compiler)."""
import os, sys, unittest
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import symscan as s  # noqa: E402

T = """int g;
// FUNCTION: 0x00011000
int F(int a)
{
    if (a) {
        return 1;
    }
    a *= 3;
    return a + g;
}

// FUNCTION: 0x00012000
void G()
{
    g = 1;
}
"""


class Test(unittest.TestCase):
    def test_none(self):
        self.assertEqual(s.pad(T, 0x11000, 0), T)
        self.assertIsNone(s.pad(T, 0x13000, 5))

    def test_end_before_last_return(self):
        t = s.pad(T, 0x11000, 3)
        self.assertLess(t.index("a *= 3;"), t.index("int zz3"))
        self.assertLess(t.index("int zz3"), t.index("return a + g;"))
        self.assertNotIn("zz4", t)
        self.assertEqual(t.replace("    { int zz0; int zz1 = zz0 * 3 + zz0; int zz2 = zz1 * 3 + zz0; int zz3 = zz2 * 3 + zz0; }\n", ""), T)

    def test_end_void(self):
        t = s.pad(T, 0x12000, 1)
        self.assertLess(t.index("g = 1;"), t.index("zz1"))
        self.assertTrue(t.endswith("}\n}\n"))

    def test_start(self):
        t = s.pad(T, 0x11000, 2, "start")
        self.assertLess(t.index("zz2"), t.index("if (a)"))
        self.assertGreater(t.index("zz2"), t.index("int F(int a)"))

    def test_crossed(self):
        r = [("mov eax, dword ptr [ecx + esi - 0x48]", "mov eax, dword ptr [esi + ecx - 0x48]"),
             ("mov eax, dword ptr [ecx + esi]", "mov eax, dword ptr [ecx + esi]"),
             ("mov eax, dword ptr [ecx + 4]", "mov eax, dword ptr [edx + 4]"),
             ("lea eax, [ecx + edi + 8]", "lea eax, [edi + ecx + 4]")]
        self.assertEqual(s.crossed(r), 1)


if __name__ == "__main__":
    unittest.main()
