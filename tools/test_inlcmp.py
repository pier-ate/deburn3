"""Unit tests for tools/inlcmp.py (no DLLs read): python tools/test_inlcmp.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import inlcmp  # noqa: E402


class Short(unittest.TestCase):
    def test_member(self):
        self.assertEqual(inlcmp.short("?Normalise@CVec4@@QAEXXZ"), "CVec4::Normalise")

    def test_operator(self):
        # operators keep their code glued to the class (`??4CVec4` = CVec4::operator=), as in esc419's tsv
        self.assertEqual(inlcmp.short("??4CVec4@@QAEAAU0@ABU0@@Z"), "??4CVec4")

    def test_free(self):
        self.assertEqual(inlcmp.short("?TransformPoint@@YA?AUCVec4@@ABUCMatrix@@ABU1@@Z"), "TransformPoint")

    def test_c(self):
        self.assertEqual(inlcmp.short("_PlayPart@8"), "PlayPart")


class Extra(unittest.TestCase):
    def test_extra_out_of_line(self):
        game = ["CPartDyn::Func_12E4D0(void)", "0x12abc"]
        ours = ["CPartDyn::Func_12E4D0", "TransformPoint", "CVec4::Length"]
        self.assertEqual(inlcmp.extra_calls(game, ours), ["CVec4::Length", "TransformPoint"])

    def test_no_surplus_no_row(self):
        self.assertEqual(inlcmp.extra_calls(["A::f()", "0x1"], ["A::f", "TransformPoint"]), [])

    def test_counts_names(self):
        # the game calls Length once; ours twice plus one more call: Length is extra
        self.assertEqual(inlcmp.extra_calls(["CVec4::Length()"], ["CVec4::Length", "CVec4::Length"]), ["CVec4::Length"])

    def test_hex_names_skipped(self):
        self.assertEqual(inlcmp.extra_calls([], ["0x10000000"]), [])


class LocalMode(unittest.TestCase):
    """esc447 --local: calls to our own TU statics / header inlines the game's copy does not make."""

    def test_hex_paired(self):
        # 0x655A0: our CB3HeadingComponent::SetText call sits where the game calls the unnamed 0xC9240
        game = ["A::f()", "0xc9240", "B::g()"]
        ours = ["A::f", "CB3HeadingComponent::SetText", "B::g"]
        self.assertEqual(inlcmp.hex_paired(game, ours), {"SetText"})

    def test_named_pair_not_hex(self):
        # esc444 0x194EE0: our MvpScorePoints sat where the game calls Max (named): still a lead
        game = ["Foo()", "Max(int,int)", "Bar()"]
        ours = ["Foo", "MvpScorePoints", "Bar"]
        self.assertEqual(inlcmp.hex_paired(game, ours), set())

    def test_source_defs_keywords(self):
        path = os.path.join(inlcmp.ROOT, "build", "agent_test_inlcmp_src.cpp")
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as f:
            f.write("static int Helper(int a)\n{\n    return a;\n}\n\n"
                    "static __forceinline int Forced(int a) { return a; }\n\n"
                    "// FUNCTION: 0x00194ee0\nvoid Caller()\n{\n    Helper(1);\n}\n")
        try:
            defs, _ = inlcmp.source_defs(path)
        finally:
            os.remove(path)
        self.assertEqual(defs["Helper"][0][1], None)
        self.assertEqual(defs["Helper"][0][2], ["static"])
        self.assertEqual(defs["Forced"][0][2], ["__forceinline", "static"])
        self.assertEqual(defs["Caller"][0][1], 0x194EE0)

    def test_depth_at(self):
        s = "a\n#pragma inline_depth(0)\nb\n#pragma inline_depth()\nc"
        self.assertEqual(inlcmp.depth_at(s, s.index("b")), "0")
        self.assertEqual(inlcmp.depth_at(s, s.index("c")), "")


class DriverInlT(unittest.TestCase):
    def test_physics_002(self):
        self.assertEqual(inlcmp.driver_inlt("src/physics/physics_002.cpp"), "56")

    def test_missing(self):
        self.assertEqual(inlcmp.driver_inlt("src/no/such_tu.cpp"), "")


if __name__ == "__main__":
    unittest.main()
