"""Tests of tools/datadefs.py standin_lines (k1). Run: python tools/test_datadefs.py"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import datadefs  # noqa: E402


class ExportedData(unittest.TestCase):
    """(q19x) the whole-program link exports the rows of config/data_export.csv, wherever the object is defined"""
    KEYS = ("DATADEFS_ESCAPE", "DATADEFS_ESCAPE_EXTRA", "DATADEFS_DENY_EXTRA")

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root, datadefs.ROOT = datadefs.ROOT, self.tmp.name
        self.old = {k: os.environ.pop(k, None) for k in self.KEYS}
        os.makedirs(os.path.join(self.tmp.name, "config"))
        with open(os.path.join(self.tmp.name, "config", "data_export.csv"), "w") as f:
            f.write("address,name,evidence\n0x004A71A0,g_game,x\n")

    def tearDown(self):
        datadefs.ROOT = self.root
        for k, v in self.old.items():
            os.environ.pop(k, None)
            if v is not None:
                os.environ[k] = v
        self.tmp.cleanup()

    def test_rows_only(self):
        self.assertEqual(datadefs.exported_data({0x4A71A0, 0x3A2808}), {0x4A71A0})
        self.assertEqual(datadefs.exported_data({0x3A2808}), set())

    def test_extra(self):
        os.environ["DATADEFS_ESCAPE_EXTRA"] = "0x3A2808"
        os.environ["DATADEFS_DENY_EXTRA"] = "0x4A71A0"
        self.assertEqual(datadefs.exported_data({0x4A71A0, 0x3A2808}), {0x3A2808})


class Declarators(unittest.TestCase):
    def names(self, s):
        return [n for n, _ in datadefs._declarators(s)[1]]

    def test_initialiser_is_not_the_name(self):
        # q23x: 0xEB5E0's krFirstX got krSecondX's address
        self.assertEqual(self.names("const float krSecondX = krTrackBoxWidth + krFirstX"), ["krSecondX"])
        self.assertEqual(self.names("const float g_a = 1.0f"), ["g_a"])
        self.assertEqual(self.names("float a = b, c = d"), ["a", "c"])
        self.assertEqual(datadefs._declarators("const float g_a = x")[0], "const float")

    def test_plain(self):
        self.assertEqual(datadefs._declarators("bool a, *b[3]"), ("bool", [("a", "a"), ("b", "*b[3]")]))
        self.assertEqual(datadefs._no_init("float x[N == 2 ? 1 : 3]"), "float x[N == 2 ? 1 : 3]")


class StandinLines(unittest.TestCase):
    def test_scalar(self):
        self.assertEqual(datadefs.standin_lines(0x406A90, "CVec4 g_a;"),
                         ['#pragma bss_seg(".bss$x00406a90")', "CVec4 g_a;  // 0x00406a90", "#pragma bss_seg()"])      # (pb2) not among the game's own
        self.assertEqual(datadefs.standin_lines(None, "int g_a;", "?g_a@@3HA"),
                         ['#pragma bss_seg(".bss$x00000000")', "int g_a;", '#pragma comment(linker, "/EXPORT:?g_a@@3HA,DATA")', "#pragma bss_seg()"])

    def test_array_apart(self):
        out = datadefs.standin_lines(0x570088, "CVec2 g_pos[2];", "?g_pos@@3PAUCVec2@@A")
        self.assertEqual(out[0], '#pragma bss_seg(".bss$x00570088")')
        self.assertEqual(out[1], "CVec2 g_pos[2];  // 0x00570088")
        self.assertIn("/EXPORT:?g_pos@@3PAUCVec2@@A,DATA", out[2])       # directly behind: ltcgfull._retry_standin drops both
        self.assertEqual([out[3], out[5]], ['#pragma bss_seg(".bss$x00570088z")', "#pragma bss_seg()"])
        self.assertRegex(out[4], r"^char standin_end_g_pos_00570088_[0-9a-f]{8}\[16\];$")
        self.assertNotEqual(out[4], datadefs.standin_lines(0x570088, "CVec4 g_pos[1];")[3])     # another type: another name
        self.assertLess(".bss$x00570088", ".bss$x00570088z")
        self.assertLess(".bss$x00570088z", ".bss$x00570089")

    def test_left_alone(self):
        for t in ("extern const float g_k[2] = {1};", "const int g_c[4];", "const float g_k;", "float g_k = 1.0f;"):
            self.assertEqual(len(datadefs.standin_lines(0x400000, t)), 1, t)
        self.assertEqual(len(datadefs.standin_lines(0x400000, "extern T x[]; T x[(0x10 + sizeof(x[0]) - 1) / sizeof(x[0])];")), 3)
        self.assertEqual(len(datadefs.standin_lines(None, "int g_a[4];")), 3)
        self.assertEqual(len(datadefs.standin_lines(0x400000, "const char *g_names[4];")), 5)


class OwnDefines(unittest.TestCase):
    """b7x (m56x merge item 4): a kept name needs OWN_<name> above the header, or its stand-in is the header's macro."""

    def test_kept_names(self):
        d = tempfile.mkdtemp()
        p = os.path.join(d, "keep.txt")
        with open(p, "w") as f:
            f.write("# g_c  a comment\ng_b   a/b  # why\ng_a   c/d\ng_z   e/f\n")
        self.assertEqual(datadefs.own_defines(["CTextBank *g_a;", "extern T g_b[]; T g_b[(4 + sizeof(g_b[0]) - 1) / sizeof(g_b[0])];",
                                               "int g_c;", "int g_zz;"], p), ["#define OWN_g_a", "#define OWN_g_b"])
        self.assertEqual(datadefs.own_defines(["int g_c;"], p), [])
        self.assertEqual(datadefs.own_defines(["int g_a;"], os.path.join(d, "none.txt")), [])

    def test_context_leaves_tables_out(self):
        """(q38x) a table in an .inc file (render/shaderdata.inc) stays the source file's: a stand-in with it would define every row a second time"""
        d = tempfile.mkdtemp()
        p = os.path.join(d, "a.cpp")
        for n in ("t.inc", "h.h", "b.cpp"):
            with open(os.path.join(d, n), "w") as f:
                f.write("int x;\n")
        with open(p, "w") as f:
            f.write('#include "h.h"\n#include "t.inc"\n#include "b.cpp"\nextern int g_a;\n')
        text = "\n".join(str(l) for l in datadefs._cpp_context(p))
        self.assertIn("h.h", text)
        self.assertNotIn(".inc", text)
        self.assertNotIn("b.cpp", text)

    def test_real_list(self):
        self.assertEqual(datadefs.own_defines(["CTextBank *g_textBank;"]), ["#define OWN_g_textBank"])


if __name__ == "__main__":
    unittest.main()
