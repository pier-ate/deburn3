"""Unit tests for tools/rootorder.py (f42o) and relink.apply_root_order. No link; --build compiles the generated
source with the XDK compiler:
    python tools/test_rootorder.py [--build]"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import relink  # noqa: E402
import rootorder  # noqa: E402

BUILD = "--build" in sys.argv
if BUILD:
    sys.argv.remove("--build")

SYMS = ["?Slot0@COnlineScreen3ABF84@@UAEXXZ",
        "?Init@CFoo@@QAEXPAV1@HABUCVec2@@0_N@Z",
        "?F@@YGXPAVCBar@@M@Z",
        "?G@CFoo@@SAHXZ",
        "?P@CFoo@@AAEPBDQAH@Z"]


class TestDecl(unittest.TestCase):
    def test_virtual_member(self):
        d = rootorder.decl_for(SYMS[0])
        self.assertEqual((d["cls"], d["name"], d["access"], d["virtual"], d["ret"], d["args"]),
                         ("COnlineScreen3ABF84", "Slot0", "public", True, "void", []))

    def test_back_references(self):
        d = rootorder.decl_for(SYMS[1])
        self.assertEqual([t for t, _k in d["args"]], ["CFoo *", "int", "const CVec2 &", "CFoo *", "bool"])
        self.assertEqual(d["args"][2][1], "ref")
        self.assertEqual(d["tags"], {"CFoo": "class", "CVec2": "struct"})

    def test_free_and_static(self):
        d = rootorder.decl_for(SYMS[2])
        self.assertEqual((d["cls"], d["cc"], [t for t, _k in d["args"]]), (None, "__stdcall", ["CBar *", "float"]))
        d = rootorder.decl_for(SYMS[3])
        self.assertEqual((d["static"], d["cc"], d["ret"], d["args"]), (True, "__cdecl", "int", []))

    def test_private_const_pointer(self):
        d = rootorder.decl_for(SYMS[4])
        self.assertEqual((d["access"], d["ret"], d["args"]), ("private", "const char *", [("int *const", "val")]))

    def test_unsupported(self):
        for s in ("?H@CFoo@@QAEXVCBar@@@Z",          # class by value
                  "??0CFoo@@QAE@XZ",                # constructor
                  "?f@Inner@Outer@@QAEXXZ",         # nested scope
                  "?f@CFoo@@QBEXXZ",                # const member
                  "?f@@YAXW4EKind@@@Z",             # enum
                  "?f@@YAXHZZ",                     # varargs
                  "_main"):
            with self.assertRaises(rootorder.Unsupported, msg=s):
                rootorder.decl_for(s)


class TestSource(unittest.TestCase):
    def test_calls_in_list_order(self):
        text, skipped = rootorder.source(SYMS + ["?H@CFoo@@QAEXVCBar@@@Z"])
        self.assertEqual([s for s, _w in skipped], ["?H@CFoo@@QAEXVCBar@@@Z"])
        body = text[text.rindex("B3RootOrder(void *b3_rootorder_p)\n{"):]
        self.assertNotIn("volatile", text)                  # no data symbol of its own
        pos = [body.index("// " + s) for s in SYMS]
        self.assertEqual(pos, sorted(pos))
        self.assertIn("((COnlineScreen3ABF84 *)b3_rootorder_p)->COnlineScreen3ABF84::Slot0();", body)
        self.assertIn("public: virtual void Slot0(void);", text)
        self.assertIn("class CFoo {", text)                 # the key its `V` uses elsewhere
        self.assertIn("*(const CVec2 *)b3_rootorder_p", body)
        self.assertNotIn("__thiscall", text)

    def test_class_key_conflict_is_skipped(self):
        _text, skipped = rootorder.source(["?F@@YAXPAVCBar@@@Z", "?G@@YAXPAUCBar@@@Z"])
        self.assertEqual([s for s, _w in skipped], ["?G@@YAXPAUCBar@@@Z"])

    @unittest.skipUnless(BUILD, "--build compiles with the XDK")
    def test_compiles(self):
        import xdk
        with tempfile.TemporaryDirectory() as d:
            obj, skipped = rootorder.build(d, SYMS, ["/O2", "/GL"], xdk.run)
            self.assertTrue(obj and os.path.exists(obj))
            self.assertEqual(skipped, [])


class TestList(unittest.TestCase):
    def test_read_list_and_setting(self):
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, "l.txt")
            with open(p, "w") as f:
                f.write("# c\n0x96A90   # why\n\n0x11000\n0x96a90\n")
            self.assertEqual(rootorder.read_list(p), [0x96A90, 0x11000])
            old = os.environ.get(rootorder.ENV)
            try:
                for v, want in (("0", None), ("", None), ("1", rootorder.CONFIG), (p, p)):
                    os.environ[rootorder.ENV] = v
                    self.assertEqual(rootorder.setting(), want)
            finally:
                os.environ.pop(rootorder.ENV, None)
                if old is not None:
                    os.environ[rootorder.ENV] = old

    def test_config_parses(self):
        self.assertIn(0x96A90, rootorder.read_list())


class TestRelinkLines(unittest.TestCase):
    RSP = ['"D:\\x\\obj\\race__replaycamerastate.obj"', '"D:\\x\\rootorder.obj"', '"D:\\x\\support.lib"', "/EXPORT:foo"]

    def test_remove_and_insert(self):
        self.assertEqual(relink.apply_root_order(self.RSP, None), [self.RSP[0]] + self.RSP[2:])
        out = relink.apply_root_order(self.RSP, "D:\\y\\obj\\rootorder.obj")
        self.assertEqual(out, [self.RSP[0], '"D:\\y\\obj\\rootorder.obj"'] + self.RSP[2:])      # second on the line


if __name__ == "__main__":
    unittest.main()
