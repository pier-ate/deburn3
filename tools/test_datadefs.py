"""Tests of tools/datadefs.py standin_lines (k1). Run: python tools/test_datadefs.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import datadefs  # noqa: E402


class StandinLines(unittest.TestCase):
    def test_scalar(self):
        self.assertEqual(datadefs.standin_lines(0x406A90, "CVec4 g_a;"), ["CVec4 g_a;  // 0x00406a90"])
        self.assertEqual(datadefs.standin_lines(None, "int g_a;", "?g_a@@3HA"),
                         ["int g_a;", '#pragma comment(linker, "/EXPORT:?g_a@@3HA,DATA")'])

    def test_array_apart(self):
        out = datadefs.standin_lines(0x570088, "CVec2 g_pos[2];", "?g_pos@@3PAUCVec2@@A")
        self.assertEqual(out[0], '#pragma bss_seg(".bss$x00570088")')
        self.assertEqual(out[1], "CVec2 g_pos[2];  // 0x00570088")
        self.assertIn("/EXPORT:?g_pos@@3PAUCVec2@@A,DATA", out[2])       # directly behind: ltcgfull._retry_standin drops both
        self.assertEqual([out[3], out[5]], ['#pragma bss_seg(".bss$x00570088z")', "#pragma bss_seg()"])
        self.assertRegex(out[4], r"^char standin_end_g_pos_00570088_[0-9a-f]{8}\[16\];$")
        self.assertNotEqual(out[4], datadefs.standin_lines(0x570088, "CVec4 g_pos[1];")[3])     # another type: another name
        self.assertLess(".bss$x00570088", ".bss$x00570088z")
        self.assertLess(".bss$x00570088z", ".bss$x00570089")

    def test_left_alone(self):
        for t in ("extern const float g_k[2] = {1};", "extern T x[]; T x[(0x10 + sizeof(x[0]) - 1) / sizeof(x[0])];", "const int g_c[4];"):
            self.assertEqual(len(datadefs.standin_lines(0x400000, t)), 1, t)
        self.assertEqual(len(datadefs.standin_lines(None, "int g_a[4];")), 1)
        self.assertEqual(len(datadefs.standin_lines(0x400000, "const char *g_names[4];")), 5)


if __name__ == "__main__":
    unittest.main()
