"""Unit tests for tools/aliasscan.py: python tools/test_aliasscan.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import aliasscan as al  # noqa: E402


def decl(name, spec, d, addr=None, f="src/x.cpp", line=1):
    return dict(file=f, line=line, spec=spec, decl=d, addr=addr, kind="extern")


def shapes(*items):
    return {n: {al.shape(n, decl(n, s, d))} for n, s, d in items}


class ParseLine(unittest.TestCase):
    def test_extern_with_address(self):
        self.assertEqual(al.parse_line("extern float g_slotStepBlend;  // 0x3EC31C"),
                         [("g_slotStepBlend", "float", "g_slotStepBlend", 0x3EC31C)])

    def test_multi_declarator_addresses(self):
        r = al.parse_line("extern float a, b;  // 0x3F7128, 0x3F712C")
        self.assertEqual([(x[0], x[3]) for x in r], [("a", 0x3F7128), ("b", 0x3F712C)])

    def test_prototype_skipped(self):
        self.assertEqual(al.parse_line("extern int Foo(int a);  // 0x123456"), [])

    def test_definition_only_when_asked(self):
        self.assertEqual(al.parse_line("float g_vehSndLevel3EC31C;"), [])
        self.assertEqual(al.parse_line("float g_vehSndLevel3EC31C;", definitions=True)[0][0], "g_vehSndLevel3EC31C")

    def test_indented_not_a_definition(self):
        self.assertEqual(al.parse_line("    int local;", definitions=True), [])


class Classify(unittest.TestCase):
    def test_same_type(self):
        self.assertEqual(al.classify(shapes(("a", "float", "a"), ("b", "float", "b")))[0], "same-type")

    def test_bounds_only(self):
        self.assertEqual(al.classify(shapes(("a", "int", "a[4]"), ("b", "int", "b[]"))),
                         ("different-type", "array bounds only"))

    def test_volatile_only(self):
        self.assertEqual(al.classify(shapes(("a", "volatile float", "a"), ("b", "float", "b"))),
                         ("different-type", "const/volatile only"))

    def test_struct_vs_scalar_is_member(self):
        self.assertEqual(al.classify(shapes(("a", "CFeFade", "a"), ("b", "CVec4", "b"), ("c", "float", "c")))[0],
                         "member-of-container")

    def test_array_vs_scalar_is_member(self):
        self.assertEqual(al.classify(shapes(("a", "float", "a[4]"), ("b", "float", "b")))[0], "member-of-container")

    def test_two_pointer_types(self):
        self.assertEqual(al.classify(shapes(("a", "char", "*a"), ("b", "CTextBank", "*b")))[0], "different-type")

    def test_char_blob(self):
        self.assertEqual(al.classify(shapes(("a", "char", "a[]"), ("b", "CB3GameMode", "b"))),
                         ("different-type", "char[] stand-in for a typed object"))


class Groups(unittest.TestCase):
    SYMS = {"g_slotStepBlend": 0x3EC31C}

    def src(self):
        return {"g_slotStepBlend": [decl("g_slotStepBlend", "float", "g_slotStepBlend", 0x3EC31C)],
                "g_vehSndLevel3EC31C": [decl("g_vehSndLevel3EC31C", "float", "g_vehSndLevel3EC31C", 0x3EC31C,
                                             "src/audio/trafficaudio.cpp", 9)],
                "g_alone": [decl("g_alone", "int", "g_alone", 0x41B000)]}

    def test_group_canonical_together(self):
        toks = {"src/audio/trafficaudio.cpp": {"g_slotStepBlend", "g_vehSndLevel3EC31C"}, "src/b.cpp": {"g_alone"}}
        gs = al.groups(src=self.src(), syms=self.SYMS, tokens=toks, counts={"g_slotStepBlend": 1, "g_vehSndLevel3EC31C": 5})
        self.assertEqual(len(gs), 1)
        g = gs[0]
        self.assertEqual((g["addr"], g["cls"], g["canonical"]), (0x3EC31C, "same-type", "g_slotStepBlend"))
        self.assertEqual(g["together"], ["src/audio/trafficaudio.cpp"])

    def test_descriptive_beats_hex_without_symbols(self):
        c = al.canonical(["g_44D150", "g_profileScore"], {}, 0x44D150, {"g_44D150": 9, "g_profileScore": 1})
        self.assertEqual(c, "g_profileScore")

    def test_harness_alias(self):
        harn = {"g_aloneStandIn": [dict(decl("g_aloneStandIn", "int", "g_aloneStandIn", 0x41B000), kind="def")]}
        gs = al.groups(src=self.src(), harn=harn, syms=self.SYMS, tokens={}, counts={})
        self.assertEqual([(g["addr"], g["cls"]) for g in gs], [(0x3EC31C, "same-type"), (0x41B000, "harness-alias")])

    def test_harness_escape_names_are_noise(self):
        harn = {n: [dict(decl(n, "void *volatile", n + "[]", 0x41B000), kind="def")]
                for n in ("harness_escape_41B000", "g_netEsc41B000", "g_alone_pad", "g_aloneStorage")}
        gs = al.groups(src=self.src(), harn=harn, syms=self.SYMS, tokens={}, counts={})
        self.assertEqual([g["addr"] for g in gs], [0x3EC31C])

    def test_code_tokens_skip_extern_and_comments(self):
        t = al.code_tokens("extern float g_a;  // 0x3EC31C\nfloat f() { return g_b; } // g_c")
        self.assertIn("g_b", t)
        self.assertNotIn("g_a", t)
        self.assertNotIn("g_c", t)


class GateWarnings(unittest.TestCase):
    def test_new_extern_for_declared_address(self):
        src = Groups.src(Groups())
        w = al.new_alias_warnings([("src/audio/trafficaudio.cpp", 9, "extern float g_vehSndLevel3EC31C;  // 0x3EC31C")],
                                  src, Groups.SYMS)
        self.assertEqual(len(w), 1)
        self.assertIn("g_slotStepBlend", w[0])

    def test_same_name_redeclared_is_fine(self):
        src = Groups.src(Groups())
        self.assertEqual(al.new_alias_warnings([("src/c.cpp", 3, "extern int g_alone;  // 0x41B000")], src, {}), [])

    def test_non_extern_ignored(self):
        self.assertEqual(al.new_alias_warnings([("src/c.cpp", 3, "int x = g_alone;")], Groups.src(Groups()), {}), [])


if __name__ == "__main__":
    unittest.main()
