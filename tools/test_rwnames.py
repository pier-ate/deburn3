"""Tests of tools/rwnames.py. Run: python tools/test_rwnames.py  (the last class needs the XDK and orig/default.xbe, about 40 s)"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import rwnames as N  # noqa: E402

DEFINED, WORDS = {"RwFrameCreate"}, {"RwFrameCreate", "_rwPalQuantInit"}


class Text(unittest.TestCase):
    def test_rw37_names(self):
        with tempfile.TemporaryDirectory() as d:
            self.assertEqual(N.rw37_names(d), (None, None))
            with open(os.path.join(d, "a.c"), "w") as h:
                h.write("extern int FnG(int);\nRwFrame *\nFnF(RwFrame *x)\n{\n    return FnH(x);\n}\n")
            defined, words = N.rw37_names(d)
            self.assertEqual(defined, {"FnF"})
            self.assertLessEqual({"FnF", "FnG", "FnH", "RwFrame"}, words)

    def test_grade(self):
        self.assertEqual(N.grade("RwFrameCreate", False, DEFINED, WORDS, None)[0], "exact")
        self.assertEqual(N.grade("_rwPalQuantInit", False, DEFINED, WORDS, None)[0], "high")
        self.assertEqual(N.grade("_rwXbSpan", False, DEFINED, WORDS, None)[0], "guess")
        self.assertEqual(N.grade("RwFrameCreate", True, DEFINED, WORDS, None)[0], "guess")          # audio: no other source
        old = dict(name="f", confidence="exact", evidence="name known from RenderWare 3.7; x")
        self.assertEqual(N.grade("f", False, None, None, old), ("exact", "name known from RenderWare 3.7"))
        self.assertEqual(N.grade("g", False, None, None, old)[0], "guess")

    def test_function_rows(self):
        old = {0x10: dict(name="a", confidence="guess", evidence="public API; Ghidra splits it at 0x18"), 0x20: dict(name="b", confidence="guess", evidence="public API")}
        rows = N.function_rows([(0x20, 5, "driver/x.c", "c"), (0x10, 8, "driver/x.c", "a")], old, {0x20: "Old", 0x10: "a"}, (DEFINED, WORDS))
        self.assertEqual([r[0] for r in rows], ["0x00000010", "0x00000020"])
        self.assertTrue(rows[0][5].endswith("; public API; Ghidra splits it at 0x18"))
        self.assertNotIn("public API;", rows[1][5])                                                 # that was said about the old name
        self.assertTrue(rows[1][5].endswith("; Old in config/symbols.csv"))

    def test_differences(self):
        old, new = [["0x1", "4", "a"], ["0x2", "4", "b"]], [["0x1", "4", "c"], ["0x3", "4", "b"]]
        self.assertEqual(N.differences(old, new), ["- 0x2,4,b", "+ 0x3,4,b", "  0x1: a -> c"])
        self.assertEqual(N.differences([["f.c", ".bss", "0x1"]], [["f.c", ".bss", "0x2"], ["f.c", ".data", "0x9"]]), ["+ f.c,.data,0x9", "  f.c .bss: 0x1 -> 0x2"])
        self.assertEqual(N.differences(new, new), [])

    def test_contradictions(self):
        rows = [(1, "a", "func"), (2, "x", "func"), (3, "END", "label"), (4, "y", "func")]
        self.assertEqual(N.contradictions({1: {"a", "b"}, 2: {"c"}, 3: {"d"}}, rows), [(2, "x", ["c"])])


@unittest.skipUnless(os.path.exists(repo_paths.orig("default.xbe")), "no XBE")
class Tables(unittest.TestCase):
    def test_in_step(self):
        self.assertEqual(N.main([]), 0, "run python tools/rwnames.py --write")


if __name__ == "__main__":
    unittest.main(warnings="ignore")
