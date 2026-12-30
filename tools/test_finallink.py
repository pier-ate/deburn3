"""Tests for parts of tools/finallink.py that need no link (python tools/test_finallink.py)."""
import csv
import os
import struct
import sys
import tempfile
import unittest
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import finallink  # noqa: E402
import linkicf  # noqa: E402
import repo_paths  # noqa: E402


class Folded(unittest.TestCase):
    def test_functions(self):
        """(q29x) the functions of RenderWare that the game's class tables name: `return 1` and `return 4`, and linkicf.py checks the place of both"""
        p = repo_paths.build_map("relocs.csv")
        if not os.path.exists(p):
            self.skipTest("no relocs.csv")
        with open(p) as f:
            rel = [(int(r["site_va"], 16), r["type"], int(r["target_va"], 16)) for r in csv.DictReader(f)]
        got = finallink.folded_functions(rel)
        self.assertEqual(got, [(0x1E8760, 0x1E8766, 0x1E8770), (0x1F30D0, 0x1F30D6, 0x1F30E0)])
        checked = {c[1].split(" ")[0] for c in linkicf.CHOICES if c[3] == linkicf.EQUAL}
        self.assertEqual(checked, {f"_f_{lo:08x}" for lo, _hi, _next in got})
        self.assertEqual({c[2][0][0] for c in linkicf.CHOICES if c[3] == linkicf.EQUAL}, {f"code_{lo:06x}.obj" for lo, _hi, _next in got})

    def test_compiler_helper(self):
        """(q29x) a name of ours for the vector constructor iterator is the same function only with the same calling convention"""
        own = "??_H@YGXPAXIHP6EPAX0@Z@Z"
        self.assertTrue(finallink.compiler_helper("?ConstructArray@@YGXPAVUnk@@HHP81@AEXXZ@Z", own))
        self.assertFalse(finallink.compiler_helper("?ConstructArray@@YAXPAVUnk@@HHP81@AEXXZ@Z", own))
        self.assertFalse(finallink.compiler_helper("?Init@CFoo@@QAEXXZ", own))
        self.assertFalse(finallink.compiler_helper("?ConstructArray@@YGXPAX@Z", "?Other@@YGXPAX@Z"))

    def test_object(self):
        """the function and its copies: COMDATs with the compiler's checksum, all named by .idref, so the linker keeps one of them"""
        data = b"\xb8\1\0\0\0\xc3"
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, "x.obj")
            finallink.fold_object(p, ["_f_001e8760", "?Slot1@CFoo@@UAEHXZ"], data)
            with open(p, "rb") as f:
                b = f.read()
        n = struct.unpack_from("<H", b, 2)[0]
        self.assertEqual(n, finallink.FOLD_COPIES + 2)
        secs = [struct.unpack_from("<8sIIIIIIHHI", b, 20 + 40 * i) for i in range(n)]
        self.assertTrue(all(s[0].rstrip(b"\0") == b".text" and s[3] == 6 and b[s[4]:s[4] + 6] == data and s[9] == 0x60501020 for s in secs[:-1]))
        self.assertEqual((secs[-1][0].rstrip(b"\0"), secs[-1][7]), (b".idref", n - 1))
        self.assertEqual(b.count(struct.pack("<I", zlib.crc32(data, 0xFFFFFFFF) ^ 0xFFFFFFFF)), n - 1)
        self.assertIn(b"?Slot1@CFoo@@UAEHXZ", b)


class Header(unittest.TestCase):
    """(q32x) what makes the header's list of libraries and .XTLID come out as the original's"""

    def test_set_qfe(self):
        rec = lambda name, v: name + struct.pack("<4H", 1, 0, 5849, v)
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, "x.lib")
            with open(p, "wb") as f:
                f.write(b"abc" + rec(b"XONLINES", 0x2001) + b"-" + rec(b"XONLINES", 0x2001) + rec(b"XVOICE\0\0", 0x4001))
            self.assertEqual(finallink.set_qfe(p, *finallink.LIBRARY_QFE["xonlines.lib"]), 2)
            with open(p, "rb") as f:
                self.assertEqual(f.read(), b"abc" + rec(b"XONLINES", 0x2007) + b"-" + rec(b"XONLINES", 0x2007) + rec(b"XVOICE\0\0", 0x4001))

    def test_qfe_numbers(self):
        """the numbers are the original header's"""
        p = repo_paths.orig("default.xbe")
        if not os.path.exists(p):
            self.skipTest("no original")
        flags = {n: f for n, _a, _b, _c, f in finallink.Xbe(p).libs}
        for name, _old, new in finallink.LIBRARY_QFE.values():
            self.assertEqual(flags[name.rstrip(b"\0").decode()], new)

    def test_map(self):
        head = [" default\n", "\n"]
        a, b = " 0006:00001091       _htons@4   007297b1 f   xonlines:sock.obj\n", " 0006:00001091       _ntohs@4   007297b1 f   xonlines:sock.obj\n"
        for lines, want, moved in (([a, b], [b, a], True), ([b, a], [b, a], False), ([a], [a], False)):
            with tempfile.TemporaryDirectory() as d:
                p = os.path.join(d, "default.map")
                with open(p, "w") as f:
                    f.writelines(head + lines)
                q, swapped = finallink.imagebld_map(p)
                self.assertEqual(swapped, moved)
                self.assertEqual(os.path.basename(q), finallink.PE_NAME + ".map")
                with open(q) as f:
                    self.assertEqual(f.readlines(), [f" {finallink.PE_NAME}\n", "\n"] + want)


if __name__ == "__main__":
    unittest.main()
