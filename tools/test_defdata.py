"""Tests for tools/undefdata.py and tools/defdata.py (b5x): the parts that need neither a link folder nor the XBE."""
import struct
import unittest

import defdata
import undefdata


class Literals(unittest.TestCase):
    def test_floaty(self):
        self.assertTrue(undefdata.floaty(struct.pack("<f", 12.5)))
        self.assertFalse(undefdata.floaty(struct.pack("<i", 958)))
        self.assertFalse(undefdata.floaty(b"\0\0\0\0"))

    def test_literal(self):
        self.assertEqual(undefdata.literal(struct.pack("<f", 0.5), "float"), "0.5f")
        self.assertEqual(undefdata.literal(struct.pack("<H", 0x2D), "UTF16"), "'-'")
        self.assertEqual(undefdata.literal(struct.pack("<Q", 0xC4BD58A3C4BD4000), "CgsID"), "0xC4BD58A3C4BD4000ui64")


class Block(unittest.TestCase):
    def test_split(self):
        text = "int f();\n\n%s\nint g_a = 1;  // 0x003EB0D0\nint g_b[2] = {  // 0x003EB0D4\n    1, 2,\n};\n%s\n" % (defdata.BEGIN, defdata.END)
        head, ent, tail = defdata.split_block(text)
        self.assertEqual(head, "int f();\n\n")
        self.assertEqual([defdata.entry_addr(e) for e in ent], [0x3EB0D0, 0x3EB0D4])
        self.assertEqual(tail, "")

    def test_no_block(self):
        self.assertEqual(defdata.split_block("int a;\n"), ("int a;\n", [], ""))


class Harness(unittest.TestCase):
    def test_to_extern(self):
        h = defdata.Harness.__new__(defdata.Harness)
        h.stmts = {}
        h.text = {"x": "float g_a = 1.0f, g_b[4];\n"}
        self.assertTrue(h.to_extern("x", 0, len("float g_a = 1.0f, g_b[4];"), "g_b"))
        self.assertEqual(h.text["x"], "float g_a = 1.0f;  extern float g_b[];\n")


class Macros(unittest.TestCase):
    def test_rewrite(self):
        m = defdata.Macros.__new__(defdata.Macros)
        m.harness = {}
        m.text = {"src/a.cpp": "extern CVec2 g_p, g_q;  // 0x004053C0 / 0x004053C8\n"}

        class R:
            decls = {"g_q": [{"file": "src/a.cpp"}]}
        r = {"name": "g_q", "owner": "src/a.cpp", "users": ["src/a.cpp"], "addr": 0x4053C8, "defn": "SVec2Init g_qData = { 1.0f, 2.0f };"}
        self.assertIsNone(m.rewrite(R, r))
        self.assertIn("extern CVec2 g_p;", m.text["src/a.cpp"])
        self.assertIn("extern SVec2Init g_qData;  // 0x004053C8", m.text["src/a.cpp"])
        self.assertIn("#define g_q ((CVec2 &)g_qData)", m.text["src/a.cpp"])


if __name__ == "__main__":
    unittest.main()
