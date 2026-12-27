"""Unit tests for tools/ltcgfull.py's per-TU opaque constants (esc598): python tools/test_ltcgfull.py"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ltcgfull  # noqa: E402


class OpaqueConsts(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = self.tmp.name
        self.old_root = ltcgfull.ROOT
        ltcgfull.ROOT = self.root
        self.env = {k: os.environ.pop(k) for k in ("LTCGFULL_NO_OPAQUE", "LTCGFULL_OPAQUE_STRICT") if k in os.environ}
        for d in ("src/race", "harness/race"):
            os.makedirs(os.path.join(self.root, d))
        self.src = os.path.join(self.root, "src", "race", "crashcamera.cpp")
        self.write("src/race/crashcamera.cpp", "float f() { return g_k38994C * g_k3A2928 + g_k3A7950 + g_k3A1248; }\n")
        self.write("harness/race/crashcamera.rdata.nogl.cpp",
                   "extern const float g_k38994C = 2.2369363f;   // 0x0038994C link-opaque\n"
                   "  extern const double g_k3A2928 = 100.0;  // link-opaque\n"
                   "extern const float g_k3A7F34 = 10.0f;   // only the harness hides it\n"
                   "extern const float g_k3A3408[2];\n")
        self.write("harness/race/crashcamera.drv.cpp", "extern const float g_k3A7950 = 20.0f;\n")
        self.write("harness/race/race_0010.rdata.nogl.cpp", "extern const float g_k111111 = 1.0f;\n")

    def tearDown(self):
        ltcgfull.ROOT = self.old_root
        os.environ.pop("LTCGFULL_OPAQUE_STRICT", None)
        os.environ.update(self.env)
        self.tmp.cleanup()

    def write(self, rel, text):
        open(os.path.join(self.root, rel), "w").write(text)

    def test_nogl_definitions_only(self):
        # valued definitions in the TU's own .nogl files; not the /GL driver, not another TU's prefix-sharing file
        self.assertEqual(ltcgfull.opaque_consts(self.src), ["g_k38994C", "g_k3A2928"])

    def test_old_rule(self):
        os.environ["LTCGFULL_OPAQUE_ALL"] = "1"
        try:
            self.assertEqual(ltcgfull.opaque_consts(self.src), ["g_k38994C", "g_k3A2928", "g_k3A7F34"])
        finally:
            os.environ.pop("LTCGFULL_OPAQUE_ALL")

    def test_cut_file_includes_the_old_harness(self):
        # tools/filesplit.py: the new file's harness only includes the old file's
        self.write("src/race/flowrecord.cpp", "float g() { return g_k38994C; }\n")
        self.write("harness/race/flowrecord.rdata.nogl.cpp", "// cut from race/crashcamera\n#include \"crashcamera.rdata.nogl.cpp\"\n")
        self.assertEqual(ltcgfull.opaque_consts(os.path.join(self.root, "src", "race", "flowrecord.cpp")), ["g_k38994C", "g_k3A2928"])

    def test_strict_adds_unvalued_reads(self):
        os.environ["LTCGFULL_OPAQUE_STRICT"] = "1"
        self.assertEqual(ltcgfull.opaque_consts(self.src), ["g_k38994C", "g_k3A1248", "g_k3A2928"])

    def test_off_switch(self):
        os.environ["LTCGFULL_NO_OPAQUE"] = "1"
        try:
            self.assertEqual(ltcgfull.opaque_consts(self.src), [])
        finally:
            os.environ.pop("LTCGFULL_NO_OPAQUE")

    def test_outside_src(self):
        self.assertEqual(ltcgfull.opaque_consts(os.path.join(self.root, "build", "x.cpp")), [])


class RowOrder(unittest.TestCase):
    """q23x: the object order `rows`"""
    FILES = {"a/late.cpp": 0x3000, "a/early.cpp": 0x5000, "a/part.cpp": 0x1000, "a/two.cpp": 0x4000, "a/data.cpp": None}
    CSV = ("order,row,src,present,note\n0,0,src/a/x.cpp,src/a/late.cpp,\n1,1,src/a/early.cpp,src/a/early.cpp,\n"
           "2,2,src/a/late.cpp,src/a/late.cpp src/a/two.cpp src/a/part.cpp,\n3,,src/a/data.cpp,src/a/data.cpp,place not known\n")

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.saved = ltcgfull.ROOT, ltcgfull.ROWS
        ltcgfull.ROOT, ltcgfull.ROWS = self.tmp.name, os.path.join(self.tmp.name, "rows.csv")
        os.makedirs(os.path.join(self.tmp.name, "src", "a"))
        for n, va in self.FILES.items():
            with open(os.path.join(self.tmp.name, "src", *n.split("/")), "w") as f:
                f.write("// FUNCTION: 0x%08X\nvoid f() {}\n" % va if va else "int g;\n")
        with open(ltcgfull.ROWS, "w") as f:
            f.write(self.CSV)

    def tearDown(self):
        ltcgfull.ROOT, ltcgfull.ROWS = self.saved
        self.tmp.cleanup()

    def order(self, how):
        return [os.path.relpath(s, os.path.join(self.tmp.name, "src")).replace("\\", "/") for s in ltcgfull.ordered_sources(how)]

    def test_own_row_before_part_of_a_row(self):
        self.assertEqual(ltcgfull.source_rows(), {"src/a/late.cpp": 2, "src/a/early.cpp": 1, "src/a/two.cpp": 2, "src/a/part.cpp": 2})

    def test_rows(self):
        # one row: by address; no row: last
        self.assertEqual(self.order("rows"), ["a/early.cpp", "a/part.cpp", "a/late.cpp", "a/two.cpp", "a/data.cpp"])

    def test_addr(self):
        self.assertEqual(self.order("addr"), ["a/part.cpp", "a/late.cpp", "a/two.cpp", "a/early.cpp", "a/data.cpp"])


if __name__ == "__main__":
    unittest.main()
