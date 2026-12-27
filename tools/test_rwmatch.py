"""Tests of tools/rwmatch.py and tools/rwvary.py (rw1). Run: python tools/test_rwmatch.py  (needs the XDK and orig/default.xbe for the last class)"""
import glob
import os
import re
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import rwmatch  # noqa: E402
import rwvary  # noqa: E402

BABBOX = os.path.join(rwmatch.SRC, "src", "babbox.c")


class Text(unittest.TestCase):
    def ann(self, text):
        d = tempfile.mkdtemp(dir=self.dir)
        p = os.path.join(d, "x.c")
        with open(p, "w") as h:
            h.write(text)
        return [(k, v, n, note) for k, v, n, _l, note in rwmatch.annotations(p)]

    @classmethod
    def setUpClass(cls):
        os.makedirs(rwmatch.OUT, exist_ok=True)
        cls.tmp = tempfile.TemporaryDirectory(dir=rwmatch.OUT)
        cls.dir = cls.tmp.name

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def test_annotations(self):
        a = self.ann("// FUNCTION: 0x001DCF80\nRwBool\nRwFrameA(RwFrame *f)\n{\n}\n"
                     "// GLOBAL: 0x0041AAE0\nstatic RwModuleInfo frameModule;\n"
                     "// GLOBAL: 0x003C0A24\nRwPluginRegistry list = {sizeof(X), 1, 0};\n"
                     "/* GLOBAL: 0x007592A0 */\nextern RwGlobals rwEngineInstance;\n"
                     "// EXTERN: 0x001E0FD0\nRwFreeList *Create(RwInt32 size,\n  RwInt32 n);\n"
                     "// GLOBAL: 0x00000010\nstatic RwUInt8 table[4][8] = {\n")
        self.assertEqual([x[2] for x in a], ["RwFrameA", "frameModule", "list", "rwEngineInstance", "Create", "table"])
        self.assertEqual(a[0][:2], ("FUNCTION", 0x1DCF80))

    def test_nonmatching_note(self):
        a = self.ann("// FUNCTION: 0x001DCF80\n// NONMATCHING: 2 rows, registers\n// more\nvoid F(void)\n{\n}\n// FUNCTION: 0x001DCF90\nvoid G(void)\n{\n}\n")
        self.assertEqual([x[3] for x in a], ["2 rows, registers", None])
        self.assertEqual([x[2] for x in a], ["F", "G"])

    def test_plain(self):
        self.assertEqual(rwmatch.plain("_RwFrameCreate"), "RwFrameCreate")
        self.assertEqual(rwmatch.plain("__rwFrameInit"), "_rwFrameInit")
        self.assertEqual(rwmatch.plain("_D3DDevice_Swap@4"), "D3DDevice_Swap")
        self.assertEqual(rwmatch.plain("__real@3f800000"), "__real@3f800000")

    def test_code_end(self):
        b = b"\x90" * 5 + b"\xff\x24\x85" + (16).to_bytes(4, "little") + b"\xc3" * 4 + bytes(8)
        self.assertEqual(rwmatch.code_end(b, lambda o: int.from_bytes(b[o:o + 4], "little")), 16)
        self.assertEqual(rwmatch.code_end(b"\x90\xc3", lambda o: None), 2)

    def test_expand(self):
        t = "a {{x<|>y || z<|>}} b {{1<|>2}}"
        self.assertEqual([len(c) for c in rwvary.choices(t)], [3, 2])
        self.assertEqual(rwvary.expand(t, (1, 0)), "a y || z b 1")
        self.assertEqual(rwvary.expand(t, (2, 1)), "a  b 2")

    def test_the_game_tools_do_not_see_renderware(self):
        """progress, ltcgfull, finallink and the map take src/**/*.cpp: RenderWare is C and must stay C"""
        self.assertEqual(glob.glob(os.path.join(rwmatch.SRC, "**", "*.cpp"), recursive=True), [])
        for t in ("progress.py", "ltcgfull.py", "finallink.py", "progressmap.py"):
            s = open(os.path.join(rwmatch.ROOT, "tools", t), encoding="utf-8").read()
            self.assertIsNone(re.search(r"""["']\*\.c["']""", s), t)

    def test_srcsets(self):
        import srcsets
        L = ["src/hud/crashstyle.cpp", "src/eaonline/lobby.cpp", "src/renderware/src/baframe.c", "src/renderware/x.cpp"]
        self.assertEqual(srcsets.whole_program(L), L[:1])
        self.assertEqual([r[0] for r in srcsets.regions()], ["EA online SDK"])


@unittest.skipUnless(os.path.exists(repo_paths.orig("default.xbe")), "no XBE")
class Game(unittest.TestCase):
    """a matching file, then the same file with one mistake each"""

    def run_copy(self, change=lambda t: t):
        text = open(BABBOX, encoding="utf-8").read()
        new = change(text)
        p = os.path.join(rwmatch.OUT, f"test_{os.getpid()}.c")
        with open(p, "w", encoding="utf-8") as h:
            h.write(new)
        try:
            f = rwmatch.File(p, rwmatch.Names([p]), None, p[:-2] + ".obj")
            self.assertIsNotNone(f.obj, f.log)
            return f, f.results[0], text != new
        finally:
            for x in (".c", ".obj"):
                if os.path.exists(p[:-2] + x):
                    os.remove(p[:-2] + x)

    def test_match(self):
        self.assertTrue(self.run_copy()[1]["ok"])

    def test_wrong_code(self):
        f, r, changed = self.run_copy(lambda t: t.replace("+ 1", "+ 2").replace("numVerts--", "numVerts -= 2").replace("sup.x", "sup.y"))
        self.assertTrue(changed)
        self.assertFalse(r["ok"])
        self.assertGreater(rwmatch.diff(r, f)[1], 0)

    def test_order(self):
        head = '#include "renderware/rwcore.h"\n'
        f1 = "// FUNCTION: 0x001E1000\nint First(int a) { return a + 1; }\n"
        f2 = "// FUNCTION: 0x001E1010\nint Second(int a) { return a * 3; }\n"
        d1 = "// GLOBAL: 0x003C0B00\nint one = 1;\n"
        d2 = "// GLOBAL: 0x003C0B04\nint two = 2;\n"
        for text, n in ((f1 + f2 + d1 + d2, 0), (f2 + f1 + d1 + d2, 1), (f1 + f2 + d2 + d1, 1), (f2 + f1 + d2 + d1, 2)):
            f, _r, _c = self.run_copy(lambda t: head + text)
            self.assertEqual(len(rwmatch.order_problems(f)), n, text)

    def test_wrong_target(self):
        p = os.path.join(rwmatch.SRC, "src", "plcore", "bacolor.c")
        n = rwmatch.Names()
        self.assertTrue(all(r["ok"] for r in rwmatch.File(p, n, None, os.path.join(rwmatch.OUT, "test.obj")).results))
        text = open(p, encoding="utf-8").read()
        q = os.path.join(rwmatch.OUT, f"test_{os.getpid()}.c")
        g = re.search(r"GLOBAL: (0x[0-9A-F]+)\nstatic RwModuleInfo", text).group(1)
        with open(q, "w", encoding="utf-8") as h:
            h.write(text.replace(g, "0x0041AD40"))
        try:
            rs = rwmatch.File(q, rwmatch.Names([q]), None, q[:-2] + ".obj").results
        finally:
            os.remove(q)
            os.remove(q[:-2] + ".obj")
        self.assertTrue(any(r["bytes_ok"] and r["targets"] and not r["ok"] for r in rs))

    def test_game_size(self):
        self.assertEqual(rwmatch.game_size(0x1DE7B0, 64), 48)          # fills its last 16 bytes: no padding behind it
        self.assertEqual(rwmatch.game_size(0x24D5A0, 64), 56)


if __name__ == "__main__":
    unittest.main(warnings="ignore")
