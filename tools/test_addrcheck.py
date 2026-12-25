"""Tests for tools/addrcheck.py: the wrong operands batches b2x and b3x found by hand must all be reported on a whole-program
link made before the fixes (build/ltcgfull_i21; skipped when that folder is gone), and corrected neighbours must not.

usage: python tools/test_addrcheck.py
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import addrcheck as ac  # noqa: E402
import undefobj  # noqa: E402

I21 = os.path.join(ac.ROOT, "build", "ltcgfull_i21")
# function -> {instruction: class}
BUGS = {
    0x6E4C0: {0x6E547: "WRONG-CALLEE", 0x6E558: "WRONG-CALLEE", 0x6E569: "WRONG-CALLEE", 0x6E57A: "WRONG-CALLEE"},   # b2x
    0x6DAC0: {0x6DCAC: "WRONG-MEMBER"},                                                                             # b2x
    0xAA4D0: {0xAAAA9: "WRONG-MEMBER"},                                                                             # b2x
    0x80290: {0x80297: "WRONG-MEMBER"},                                                                             # b2x
    0x68D00: {0x68DC4: "WRONG-MEMBER"},                                                                             # b3x
}


class Pure(unittest.TestCase):
    def test_allowlist(self):
        ex = ac.ignored()
        self.assertTrue(ex(("NAME", 0, "", "0x1", "0x11b10 CMatrix::GetQuat", "", "")))
        self.assertTrue(ex(("UNLISTED", 0, "", "0x1", "0x754808 s_halfWidth", "", "")))
        self.assertFalse(ex(("UNLISTED", 0, "", "0x1", "0x754c78 x", "", "")))
        self.assertTrue(ex(("WRONG-CASE", 0, "", "0x1bde00#0", "", "", "")))
        self.assertFalse(ex(("WRONG-CALLEE", 0, "", "0x6e547", "0x11b10 x", "", "")))

    def test_library(self):
        lib = ac.library()
        self.assertEqual(lib["_strncmp"], 0x2439B0)
        self.assertEqual(lib["__strnicmp"], 0x244BB1)
        self.assertEqual(len(lib), len(set(lib.values())))

    def test_stub_object(self):
        self.assertTrue(undefobj.is_data("?g_flow47A104@@3_NA"))
        self.assertFalse(undefobj.is_data("?Slot0@C_vt_003ABE4C@@UAEXXZ"))
        self.assertTrue(undefobj.in_source("?Slot0@C_vt_003ABE4C@@UAEXXZ", "void C_vt_003ABE4C::Slot0()"))
        b = undefobj.coff(["_ceil", "?g_flow47A104@@3_NA"])
        self.assertEqual(b[:4], b"\x4c\x01\x02\x00")


@unittest.skipUnless(os.path.exists(os.path.join(I21, "game.dll")), "no build/ltcgfull_i21")
class OnI21(unittest.TestCase):
    def test_known_bugs(self):
        ln = ac.Link(I21)
        rows, _ = ac.check(ln, ac.Names(), sorted(BUGS), tables=False)
        got = {int(r[3], 16): r[0] for r in rows if "#" not in r[3]}
        for va, want in BUGS.items():
            for place, cls in want.items():
                self.assertEqual(got.get(place), cls, "%#x in %#x" % (place, va))
        # 0x68D00 used the wrong page object at 23 more places; nothing else in these functions is wrong
        known = {p for w in BUGS.values() for p in w}
        self.assertEqual([r for r in rows if r[0].startswith("WRONG") and r[1] != 0x68D00 and int(r[3], 16) not in known], [])


if __name__ == "__main__":
    unittest.main()
