"""Tests of tools/gametext.py (no disc image needed)."""
import os
import struct
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gametext  # noqa: E402


class Parse(unittest.TestCase):
    def test_bank(self):
        head = struct.pack("<8sII", b"", 3, 16)
        table = struct.pack("<III", 28, 0, 34)
        data = head + table + "Go".encode("utf-16-le") + b"\0\0" + "\xe9".encode("utf-16-le") + b"\0\0"
        self.assertEqual(gametext.parse(data), ["Go", None, "\xe9"])

    def test_text_at_the_end_without_a_zero(self):
        data = struct.pack("<8sIII", b"", 1, 16, 20) + "ab".encode("utf-16-le")
        self.assertEqual(gametext.parse(data), ["ab"])


if __name__ == "__main__":
    unittest.main()
