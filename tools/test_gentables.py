"""Tests for tools/gentables.py's struct tables (q3x). run: python tools/test_gentables.py   (no inputs needed; < 1 s)"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gentables as gt  # noqa: E402


def main():
    assert gt.fields("3{x}2i") == [(3, [(1, "x")]), (2, "i")]
    assert gt.fields("2{4{f}}s") == [(2, [(4, [(1, "f")])]), (1, "s")]

    for v, want in ((0.1, "0.1f"), (1.0, "1.0f"), (480.0, "480.0f"), (0.049166668, "0.04916667f"), (-29.400002, "-29.400002f"),
                    (1e-6, "1e-06f"), (100000.0, "100000.0f")):
        t = gt.ftext(struct.unpack("<f", struct.pack("<f", v))[0])
        assert t == want, (v, t)
        assert struct.pack("<f", float(t[:-1])) == struct.pack("<f", v)

    img = b"\0" * 16 + struct.pack("<I?3xi2f", 40, True, -3, 0.5, 2.0) + b"\0" * 4 + b"fxsmoke\0"
    text, at = gt.record(img, 16, gt.fields("s?i2{f}"))
    assert text == '{ "fxsmoke", true, -3, { 0.5f, 2.0f } }' and at == 36, (text, at)
    img = struct.pack("<4f", 1, 2, 3, 4)
    assert gt.record(img, 0, gt.fields("2{2{f}}"))[0] == "{ { { 1.0f, 2.0f }, { 3.0f, 4.0f } } }"      # one brace per array

    text, at = gt.render_records("g_t", 0, 2, "2h", struct.pack("<4h", 1, 2, 3, -4))
    assert text.splitlines()[1:] == ["    { 1, 2 },    // [0]", "    { 3, -4 },    // [1]"] and at == 8
    print("test_gentables: ok")


if __name__ == "__main__":
    main()
