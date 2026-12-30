"""Tests of tools/libtables.py: an object whose tables are moved. No SDK, no original.   python tools/test_libtables.py"""
import os
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import libtables as lt  # noqa: E402
from coff import Coff  # noqa: E402

A, B, C, D = b"AAAA", b"BBBBBBBB", b"\0\0\0\0\1\0\0\0", b"DDDD"


def sample():
    """.rdata with four tables; the third has a pointer to the second, the code one to each"""
    c = Coff()
    r = c.section(".rdata", A + B + C + D, Coff.RDATA)
    t = c.section(".text", bytes(16), Coff.CODE)
    for n, at in (("_a", 0), ("_b", 4), ("_c", 12), ("_d", 20)):
        c.symbol(n, r, at)
    for i, n in enumerate(("_a", "_b", "_c", "_d")):
        c.reloc(t, 4 * i, n)
    c.reloc(r, 12, "_b")
    p = os.path.join(tempfile.mkdtemp(), "x.obj")
    c.write(p)
    with open(p, "rb") as f:
        return f.read()


def moved(places, game):
    d = sample()
    o = lt.Object(d)
    tables = lt.chunks([(i, n, v, c, x) for i, n, v, c, x in o.defined(0)], o.sections[0]["size"])
    return tables, lt.Object(lt.rearranged(d, 0, tables, places, game, 4))


class Tables(unittest.TestCase):
    def test_round_trip(self):
        d = sample()
        o = lt.Object(lt.Object(d).write())
        self.assertEqual([bytes(s["body"]) for s in o.sections], [bytes(s["body"]) for s in lt.Object(d).sections])
        self.assertEqual(o.defined(0), lt.Object(d).defined(0))

    def test_reversed(self):
        tables, o = moved({0: 20, 4: 12, 12: 4, 20: 0}, D + C + B + A)
        self.assertEqual([t[:2] for t in tables], [(0, 4), (4, 12), (12, 20), (20, 24)])
        self.assertEqual(bytes(o.sections[0]["body"]), D + C + B + A)
        self.assertEqual({n: v for _i, n, v, _c, _x in o.defined(0)}, {".rdata": 0, "_a": 20, "_b": 12, "_c": 4, "_d": 0})
        self.assertEqual([r[0] for r in o.sections[0]["relocs"]], [4])
        self.assertEqual(len(o.sections), 2)

    def test_left_out(self):
        """a table the game does not have goes into a COMDAT of its own, and the code's address follows it"""
        _t, o = moved({4: 0, 12: 8, 20: 16}, B + C + D)
        self.assertEqual(bytes(o.sections[0]["body"]), B + C + D)
        self.assertTrue(o.sections[2]["chars"] & lt.COMDAT)
        self.assertEqual(bytes(o.sections[2]["body"])[:4], A)
        self.assertEqual([o.name(o.syms[r[1]]) for r in o.sections[1]["relocs"]], ["_a", "_b", "_c", "_d"])
        self.assertEqual(struct.unpack_from("<Ih", o.syms[o.sections[1]["relocs"][0][1]], 8), (0, 3))

    def test_not_the_game(self):
        with self.assertRaises(AssertionError):
            moved({0: 20, 4: 12, 12: 4, 20: 0}, D + C + b"BBBBBBBX" + A)

    def test_find(self):
        """a number that stands inside a longer table too is found where no other table is"""
        body = b"\1\2\3\4\5\6\7\x08" + b"\5\6\7\x08"
        tables = [(0, 8, ["_t"]), (8, 12, ["_n"])]
        self.assertEqual(lt.find(tables, body, [], b"\5\6\7\x08" + b"\1\2\3\4\5\6\7\x08", 0x1000, lambda n: []), {0: 4, 8: 0})


if __name__ == "__main__":
    unittest.main()
