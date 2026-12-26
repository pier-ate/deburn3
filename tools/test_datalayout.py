"""Tests of tools/datalayout.py, dataaddr.name_address and finaldata's new address sources (p9x): python tools/test_datalayout.py"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dataaddr  # noqa: E402
import datalayout  # noqa: E402
import finaldata  # noqa: E402


class Form(unittest.TestCase):
    """form(initialiser, constructor arguments, class has a constructor, const) -> the block LTCG puts the object in"""

    def check(self, want, init=None, args=None, ctor=False, const=False):
        self.assertEqual(datalayout.form(init, args, ctor, const), want, (init, args))

    def test_plain(self):
        self.check("A", "1.5f")
        self.check("A", '"sound\\\\fe.awd"')
        self.check("A", "{ 0.0f, 0.5f }")
        self.check("K", "1.5f", const=True)
        self.check("D")
        self.check("E", "0")
        self.check("E", "{ 0 }")
        self.check("E", "false")

    def test_constructor(self):
        self.check("B", args="64.0f, 112.0f", ctor=True)
        self.check("B", args="StartValue(64.0f), 1.0f", ctor=True)
        self.check("F", args="0.0f, 0.0f", ctor=True)
        self.check("F", args="StartValue(64.0f), 0.0f", ctor=True)
        self.check("G", ctor=True)

    def test_start_up(self):
        self.check("G", "StartValue(1.0f)")
        self.check("C", "{ StartValue(1.5f), 1.0f }")


class Address(unittest.TestCase):
    def test_blocks(self):
        for a, b in ((0x387464, "K"), (0x3EC068, "A"), (0x3FBD10, "B"), (0x479DA0, "D"), (0x4A1DC0, "E"), (0x4A3210, "F"), (0x5A8558, "G")):
            self.assertEqual(datalayout.block(a), b, hex(a))

    def test_name(self):
        self.assertEqual(dataaddr.name_address("g_ps3E8288"), 0x3E8288)
        self.assertEqual(dataaddr.name_address("g_vsDecl38756C"), 0x38756C)
        self.assertEqual(finaldata.name_address("g_fe44CFC0_"), 0x44CFC0)
        self.assertIsNone(dataaddr.name_address("g_session"))

    def test_paired(self):
        d = tempfile.mkdtemp()
        p = os.path.join(d, "dataaddr.tsv")
        rows = ["ours\tgame\tsection\tsymbol\tobject\thow\tnote",
                "0x1\t0x0038FEC0\t.rdata\t?kPlayMovie3@@3QBHB\tx.obj\tcode 4\t",
                "0x2\t0x0038FBD0\t.rdata\t?ms_states@CMenuFlow@@0QBUCStateEntry@@B\tx.obj\tcode 9\tCONFLICT 0x38fbd0 x9 0x38cf70 x8",
                "0x3\t0x0036B7F4\tD3D_URW\t?g_Channel@D3D@@3KA\tx.obj\tcode 1\t",
                "0x4\t\t.rdata\t?g_x@@3HB\tx.obj\t\tno address"]
        with open(p, "w", encoding="utf-8") as f:
            f.write("\n".join(rows) + "\n")
        self.assertEqual(finaldata.paired_addresses(p), {"?kPlayMovie3@@3QBHB": 0x38FEC0})
        os.remove(p)
        os.rmdir(d)

    def test_slots(self):
        b = b"".join(v.to_bytes(4, "little") for v in (0x11000, 0x20000, 0x30000, 5))
        self.assertEqual(finaldata.n_slots(b, 0x383000, 0x383000), 3)


if __name__ == "__main__":
    unittest.main()
