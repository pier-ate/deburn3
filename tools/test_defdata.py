"""Tests for tools/undefdata.py and tools/defdata.py (b5x): the parts that need neither a link folder nor the XBE."""
import struct
import unittest

import defdata
import tablesize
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
        self.assertIn("extern CVec2 g_p;  // 0x004053C0\n", m.text["src/a.cpp"])
        self.assertIn("extern SVec2Init g_qData;  // 0x004053C8", m.text["src/a.cpp"])
        self.assertIn("#define g_q ((CVec2 &)g_qData)", m.text["src/a.cpp"])


class SplitAddresses(unittest.TestCase):
    """b6x: `extern CVec4 a, b, c, d;  // four addresses` lost a, b, c and kept all four: the PC build bound d to the first."""
    def test_list(self):
        f, t = defdata.own_addresses, "  // 0x00407D30, 0x00407D40, 0x004A33F0"
        self.assertEqual(f(t, ["a", "b", "d"], ["d"], 0x407D30), "  // 0x004A33F0")
        self.assertEqual(f(t, ["a", "b", "d"], ["a", "d"], 0x407D40), "  // 0x00407D30, 0x004A33F0")

    def test_uneven(self):
        f = defdata.own_addresses
        self.assertEqual(f("  // 0x00407D30, 0x004A33F0", ["a", "b", "d"], ["b", "d"], 0x407D30), "  // 0x004A33F0")
        self.assertEqual(f("  // 0x00407D30 and more", ["a", "b"], ["b"], 0x407D30), "")
        self.assertEqual(f("  // colours", ["a", "b"], ["b"], 0x407D30), "  // colours")


class TableSize(unittest.TestCase):
    """b6x: g_fePageIds 0x3973C4 was written with 5 of its 10 entries."""
    CONSTS = struct.pack("<4f", 2.2369363, 0.44704, 3.28084, 0.00062137)

    def short(self, data, n, unit=4, isfloat=False, ptr=False, used=()):
        return tablesize.short(0, n * unit, unit, isfloat, ptr, len(data), lambda a, z: data[a:a + z], "g_x", used)

    def test_more_behind(self):
        self.assertIn("more of it", self.short(struct.pack("<10i", *range(1, 11)) + self.CONSTS, 5))
        self.assertIsNone(self.short(struct.pack("<10i", *range(1, 11)) + self.CONSTS, 10))

    def test_index(self):
        self.assertIn("g_x[6, 7]", self.short(struct.pack("<5i", *range(5)), 5, used={2, 6, 7}))
        self.assertIsNone(self.short(struct.pack("<5i", *range(5)), 5, used={4}))

    def test_swallowed(self):
        own = struct.pack("<8f", 120, 180, 290, 180, 120, 310, 290, 310)
        self.assertIsNone(tablesize.swallowed(0x4131C8, own, 8))
        self.assertIn("entry 5", tablesize.swallowed(0x4131C8, own + struct.pack("<8f", 0, 0, 1, 0, 0, 0, 0, 1), 8))
        self.assertIn("another object", tablesize.swallowed(0x4131C8, own, 8, {0x4131D8}))

    def test_other_objects(self):
        self.assertIsNone(self.short(struct.pack("<2i", 7, 8) + b"loading_bars\0\0\0\0", 2))
        self.assertIsNone(self.short(struct.pack("<2i", 7, 8) + bytes(16) + struct.pack("<i", 9), 2))
        self.assertIsNone(self.short(struct.pack("<2f", 7, 8) + struct.pack("<8f", 1, 0, 0, 0, 0, 1, 0, 0), 2, isfloat=True))


if __name__ == "__main__":
    unittest.main()
