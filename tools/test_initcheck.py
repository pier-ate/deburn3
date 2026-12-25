"""Tests for tools/initcheck.py's pure parts (b4x): python tools/test_initcheck.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import initcheck  # noqa: E402


class ImportTest(unittest.TestCase):
    def test_sizes(self):
        self.assertEqual(initcheck.z_deco("?g_unitXData@@3USVec4Init@@A"), 16)
        self.assertEqual(initcheck.z_deco("?g_forceCapSpin@@3MA"), 4)
        self.assertEqual(initcheck.z_deco("?g_x@@3UCVec4@@A"), 0)

    def test_doc_names_every_class(self):
        src = open(initcheck.__file__, encoding="utf-8").read()
        for c in ("VALUE", "CTOR", "STATIC-HERE", "POINTER", "STANDIN"):
            self.assertIn(c, initcheck.__doc__)
            self.assertGreater(src.count('"%s"' % c), 0, c)


if __name__ == "__main__":
    unittest.main()
