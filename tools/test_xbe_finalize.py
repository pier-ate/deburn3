"""Tests for tools/xbe_finalize.py (python tools/test_xbe_finalize.py). They change copies of the original in memory; without orig/default.xbe they skip."""
import os
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import xbe_finalize as xf  # noqa: E402
from xbe import XOR_ENTRY, XOR_THUNK, Xbe  # noqa: E402

ORIG = repo_paths.orig("default.xbe")


@unittest.skipUnless(os.path.exists(ORIG), "no original")
class Finalize(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.ref = Xbe(ORIG)

    def built(self, change=None, path="D:\\out\\Burnout3_External.exe"):
        """the original as imagebld would have written it here: debug keys, our folder, none of the copied fields"""
        d = bytearray(self.ref.d)
        struct.pack_into("<I", d, xf.ENTRY, self.ref.entry ^ XOR_ENTRY["debug"])
        struct.pack_into("<I", d, xf.THUNK, self.ref.kthunk ^ XOR_THUNK["debug"])
        for off, n, _name, _why in xf.COPIED:
            d[off:off + n] = bytes(n)
        self.assertIsNone(xf.set_path(d, self.ref, path))
        if change:
            change(d)
        with tempfile.TemporaryDirectory() as t:
            p = os.path.join(t, "x.xbe")
            with open(p, "wb") as f:
                f.write(d)
            return Xbe(p)

    def test_equal(self):
        new = self.built()
        self.assertEqual(new.kind, "debug")
        self.assertNotEqual(new.hdr["size_headers"], self.ref.hdr["size_headers"])      # the path is shorter
        out, copied, problems = xf.finalize(self.ref, new)
        self.assertEqual(problems, [])
        self.assertEqual(out, self.ref.d)
        self.assertEqual({c[2] for c in copied}, {f[2] for f in xf.COPIED} | {"debug path: folder"})
        self.assertFalse(any(c[4] for c in copied))

    def test_other_name(self):
        out, copied, _problems = xf.finalize(self.ref, self.built(path="D:\\out\\default.exe"))
        self.assertEqual(out, self.ref.d)
        self.assertIn("debug path", {c[2] for c in copied})

    def test_refuses_everything_else(self):
        """one byte of any field that is not in the list, or of the body, or between two sections"""
        r = self.ref
        libs, secs, text = r.hdr["libs_addr"] - r.base, r.hdr["section_hdrs_addr"] - r.base, r.section(".text")
        gap = r.section("XMV")["raw"] + r.section("XMV")["rsize"]
        for off, want in ((libs + 4 * 16 + 14, "header: library XONLINES"), (secs + 4, "header: section .text: va"), (0x124, "header: init_flags"),
                          (xf.CERT + 8, "header: certificate: title_id"), (secs + 36, "header: section .text: digest"), (text["raw"] + 5, ".text: digest mismatch"),
                          (gap, "file offset")):
            def flip(d, off=off):
                d[off] ^= 1
            out, _copied, problems = xf.finalize(r, self.built(flip))
            self.assertIsNone(out, want)
            self.assertTrue(any(p.startswith(want) for p in problems), (want, problems))

    def test_layout(self):
        """the rule for the addresses behind the list of libraries gives the original's own"""
        h, x = self.ref.hdr, self.ref
        name, path = x.cstr(h["debug_file_addr"]), x.cstr(h["debug_path_addr"])
        got = xf.layout(h["libs_addr"] + 16 * len(x.libs), name, path, h["logo_size"])
        self.assertEqual(got, {xf.UFILE: h["debug_ufile_addr"], xf.PATH: h["debug_path_addr"], xf.FILE: h["debug_file_addr"], xf.LOGO: h["logo_addr"],
                               xf.HEADERS: x.base + h["size_headers"]})

    def test_provenance(self):
        """a body without a record is called a copy; one of tools/finallink.py is counted"""
        with tempfile.TemporaryDirectory() as t:
            self.assertIn("take ALL", xf.provenance(t)[0])
            with open(os.path.join(t, "data_places.csv"), "w") as f:
                f.write("first,end,state,object\n0x10,0x20,copied,\n0x20,0x120,tool,x\n0x120,0x124,wrong,y\n")
            with open(os.path.join(t, "data_places.json"), "w") as f:
                f.write('{"library": {"library, moved": 44, "library, in place": 5}}')
            with open(os.path.join(t, "summary.json"), "w") as f:
                f.write('{"libs": ["b3rw.lib"], "qfe_blobs": {"xvoice.lib:localtalker.obj": [".text 0x24f200-0x24f300", ".bss 0x42068c-0x420690"]}}')
            s = "\n".join(xf.provenance(t))
            for want in ("20 bytes of data", "about 300 bytes", "RenderWare", "1 library files of another version (256 bytes)", "title pictures"):
                self.assertIn(want, s)

    def test_fields(self):
        """no field twice; a new row changes the number on purpose"""
        got = set()
        for off, n, _name, reason in xf.COPIED:
            self.assertTrue(reason)
            self.assertFalse(got & set(range(off, off + n)))
            got |= set(range(off, off + n))
        self.assertEqual(len(got), 552)


if __name__ == "__main__":
    unittest.main()
