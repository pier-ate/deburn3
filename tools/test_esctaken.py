"""Tests for tools/esctaken.py (no compile, no XBE).

python tools/test_esctaken.py
"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import esctaken as E  # noqa: E402


class Names(unittest.TestCase):
    def test_base_name(self):
        self.assertEqual(E.base_name("&g_a"), ("g_a", False))
        self.assertEqual(E.base_name("g_arr"), ("g_arr", False))
        self.assertEqual(E.base_name("(void *)&g_a.m_b"), ("g_a", True))
        self.assertEqual(E.base_name("(void *)&g_arr[3]"), ("g_arr", True))
        self.assertEqual(E.base_name("(void *)(&g_a)"), ("g_a", False))
        self.assertEqual(E.base_name("(void*)(char *)&g_a"), ("g_a", False))
        self.assertEqual(E.base_name("&CFoo::ms_x"), ("CFoo::ms_x", False))

    def test_undecorate(self):
        self.assertEqual(E.undecorate("?g_x@@3HA"), "g_x")
        self.assertEqual(E.undecorate("_g_x"), "g_x")
        self.assertIsNone(E.undecorate("??_7CFoo@@6B@"))

    def test_tu(self):
        self.assertEqual(E.tu_of("harness/a/b/x.drv.cpp"), "a/b/x.cpp")
        self.assertEqual(E.tu_of("src/a/x.cpp"), "a/x.cpp")
        self.assertEqual(E.tu_of("harness/common/x.h"), "")


class Verdicts(unittest.TestCase):
    def test_words(self):
        self.assertEqual(E.verdict(1, 0, 5, "", True), "yes")
        self.assertEqual(E.verdict(0, 1, 0, "", True), "yes")
        self.assertEqual(E.verdict(0, 0, 5, "g_game@0x4A71A0", True), "member")
        self.assertEqual(E.verdict(0, 0, 5, "", True), "no")
        self.assertEqual(E.verdict(0, 0, 5, "", False), "no?")
        self.assertEqual(E.verdict(0, 0, 0, "", True), "noref")


class Sites(unittest.TestCase):
    def test_site_kind(self):
        for b, k in ((b"\x90\xa1", "direct"), (b"\x90\xa3", "direct-st"), (b"\x90\x68", "imm"), (b"\x90\xbe", "imm"),
                     (b"\x8b\x0d", "direct"), (b"\x10\x05", "direct"), (b"\x8b\x04\x85", "indexed"), (b"\x8d\x04\x8d", "lea"),
                     (b"\x8d\x0d", "lea"), (b"\x90\x05", "code?"), (b"", "code?")):
            self.assertEqual(E.site_kind(b), k, b)


class Lists(unittest.TestCase):
    def test_arrays_and_exports(self):
        os.makedirs(os.path.join(E.ROOT, "build"), exist_ok=True)
        with tempfile.TemporaryDirectory(dir=os.path.join(E.ROOT, "build")) as d:
            f = os.path.join(d, "x.cpp")
            with open(f, "w") as fh:
                fh.write("void *volatile g_esc[] = { &g_a, /* &g_no */ g_b };\nvoid *volatile g_linkEscapeX[] = { 0 };\n")
            got = E.array_entries([f])
            self.assertEqual([(g[1], g[2], g[3]) for g in got], [(1, "g_esc", "&g_a"), (1, "g_esc", "g_b")])
            self.assertEqual(E.array_entries([f], r"^g_linkEscape"), [])
            os.makedirs(os.path.join(d, "standins"))
            with open(os.path.join(d, "link.rsp"), "w") as fh:
                fh.write("/EXPORT:?g_a@@3HA,DATA\n/EXPORT:?F@@YAXXZ\n")
            with open(os.path.join(d, "standins", "s.cpp"), "w") as fh:
                fh.write('#pragma comment(linker, "/EXPORT:?g_b@@3MA,DATA")\n')
            self.assertEqual(sorted(E.link_exports(d)), ["?g_a@@3HA", "?g_b@@3MA"])


if __name__ == "__main__":
    unittest.main()
