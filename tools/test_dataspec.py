"""Tests of tools/dataspec.py's pure parts (format parser, value writer, layout): python tools/test_dataspec.py"""
import os
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dataspec  # noqa: E402


def show(fmt, data):
    t = dataspec.parse(fmt)
    assert dataspec.size(t) == len(data)
    return dataspec.render(t, data, {0x3ECA68: "g_items"}.get, lambda a: None)[0]


class Formats(unittest.TestCase):
    def test_nested(self):
        self.assertEqual(dataspec.parse("2{i 3f}"), [(2, [(1, "i"), (3, "f")])])
        self.assertEqual(dataspec.size(dataspec.parse("100{2h2i*i}")), 2000)

    def test_values(self):
        d = struct.pack("<hhI2B", -2, 7, 0x3ECA68, 1, 255)
        self.assertEqual(show("2h*2B", d), ["-2", "7", "g_items", "1", "255"])
        self.assertEqual(show("f", struct.pack("<f", 2.5)), ["2.5f"])

    def test_start_value(self):
        self.assertEqual(show("F", struct.pack("<f", 22.352)), ["StartValue(22.352f)"])
        self.assertEqual(show("I", struct.pack("<f", 1.0)), ["StartValue((int)0x3F800000)"])

    def test_padding_is_checked(self):
        with self.assertRaises(ValueError):
            show("3Bx", b"\1\2\3\4")
        with self.assertRaises(ValueError):
            show("*", struct.pack("<I", 0x123456))                   # a pointer nobody can name


class Layout(unittest.TestCase):
    def test_zero_rows_at_the_end_are_left_out(self):
        v = ["{ 1, 0.0f }"] + ["{ 0, 0.0f }"] * 9
        self.assertEqual(dataspec.layout("S g_x[10]", v, False), "S g_x[10] = { { 1, 0.0f } };")
        self.assertEqual(dataspec.layout("int g_x[3]", ["1", "0", "0"], False), "int g_x[3] = { 1, 0, 0 };")

    def test_long_row_is_wrapped(self):
        s = dataspec.layout("S g_x[1]", ["{ %s }" % ", ".join(["1234567"] * 40)], False)
        self.assertTrue(all(len(l) <= 121 for l in s.split("\n")))
        self.assertEqual(s.count("1234567"), 40)


class Spec(unittest.TestCase):
    def test_read(self):
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, "s.txt")
            with open(p, "w") as f:
                f.write("# c\n0x001C5330 = HudDrawFontText\n0x003F7B88 src/a.cpp | void (__cdecl *g_hook)(int) | *\n"
                        "0x00387358 src/a.cpp | extern const CShapeDef g_shapeDefs[4] | 4{2i2*}\n")
            s = dataspec.read_spec(p)
        self.assertEqual([o["name"] for o in s], ["g_hook", "g_shapeDefs"])
        self.assertEqual(dataspec.NAMED[0x1C5330], "HudDrawFontText")
        self.assertEqual(s[1]["fmt"], "4{2i2*}")


if __name__ == "__main__":
    unittest.main()
