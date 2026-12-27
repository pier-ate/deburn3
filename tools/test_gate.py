"""Unit tests for tools/gate.py pattern checks: python tools/test_gate.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gate  # noqa: E402


def scan(src, added=None, **kw):
    lines = src.split("\n")
    return gate.scan_source("src/x.cpp", lines, set(range(1, len(lines) + 1)) if added is None else added, **kw)


def rules(res, sev=None):
    return sorted(r for _, s, r, _ in res if sev is None or s == sev)


class MagicOffset(unittest.TestCase):
    def test_deref_cast_this(self):
        r = scan("// FUNCTION: 0x00001000\nint f() { return *(int *)((char *)this + 0x1D4); }")
        self.assertEqual(rules(r, "error"), ["magic-offset"])

    def test_u8_pointer_float(self):
        self.assertEqual(rules(scan("float g(void *p) { return *(float*)((u8*)p + 0x40); }")), ["magic-offset"])

    def test_paren_this_plus(self):
        self.assertEqual(rules(scan("char *q = ((char*)this)+0x10;")), ["magic-offset"])

    def test_clean_field(self):
        self.assertEqual(scan("int f() { return m_field + 1; }"), [])

    def test_nonmatching_scope_exempt(self):
        src = "// FUNCTION: 0x00001000 (NONMATCHING MVP draft)\nint f() { return *(int *)((char *)this + 0x8); }"
        self.assertEqual(scan(src), [])

    def test_matching_scope_not_exempt(self):
        src = "// FUNCTION: 0x00001000\nint f() { return *(int *)((char *)this + 0x8); }"
        self.assertEqual(rules(scan(src)), ["magic-offset"])

    def test_todo_merge_note_exempts(self):
        src = "// TODO(merge): CFoo +0x8 is padding\n// FUNCTION: 0x00001000\nint f() { return *(int *)((char *)this + 0x8); }"
        self.assertEqual(scan(src), [])

    def test_existing_tu_downgrades_to_warning(self):
        src = "int f() { return *(int *)((char *)this + 0x8); }"
        self.assertEqual(rules(scan(src, tu_had_magic=True), "warn"), ["magic-offset"])

    def test_only_added_lines(self):
        src = "int a = *(int *)((char *)this + 0x8);\nint b = 1;"
        self.assertEqual(scan(src, added={2}), [])

    def test_comment_ignored(self):
        self.assertEqual(scan("int b = 1; // was *(int*)((char*)this + 0x8)"), [])


class Placeholders(unittest.TestCase):
    def test_hard_markers(self):
        for w in ("TODO", "FIXME", "HACK", "XXX"):
            self.assertEqual(rules(scan(f"int a; // {w} fix this")), ["placeholder"], w)

    def test_qualified_todo_ok(self):
        self.assertEqual(scan("// TODO(merge): move to header\n// TODO(header): x\n// TODO(split): y"), [])

    def test_generated_todo_ok(self):
        self.assertEqual(scan("CVec4 g_a;  // 0x00408f10  TODO: initialised data at 0x00408f10 (type CVec4)"), [])

    def test_soft_words_warn(self):
        for w in ("guess", "probably", "maybe", "stub"):
            self.assertEqual(rules(scan(f"int a; // {w} this"), "warn"), ["placeholder"], w)

    def test_no_marker_in_code(self):
        self.assertEqual(scan("int stub_count = 0;"), [])


class Pragmas(unittest.TestCase):
    def test_allowed(self):
        src = '#pragma inline_depth(0)\n#pragma pack(push, 1)\n#pragma comment(linker, "/alternatename:a=b")'
        self.assertEqual(scan(src), [])

    def test_forbidden(self):
        for p in ("#pragma optimize(\"\", off)", "#pragma warning(disable:4244)", "#pragma comment(lib, \"x.lib\")",
                  "#pragma once"):
            self.assertEqual(rules(scan(p)), ["pragma"], p)


class InlineAsm(unittest.TestCase):
    def test_new_asm_flagged(self):
        self.assertEqual(rules(scan("void f() { __asm fld x }")), ["inline-asm"])

    def test_existing_tu_asm_allowed(self):
        self.assertEqual(scan("void f() { __asm fld x }", tu_had_asm=True), [])

    def test_asm_in_comment(self):
        self.assertEqual(scan("// no __asm here"), [])


class Annotation(unittest.TestCase):
    def test_match_claim_on_differing(self):
        r = scan("// FUNCTION: 0x00168BF0", differs={"0x00168bf0"})
        self.assertEqual(rules(r), ["annotation"])

    def test_nonmatching_ok(self):
        self.assertEqual(scan("// FUNCTION: 0x00168BF0 (NONMATCHING one reg)", differs={"0x00168bf0"}), [])

    def test_matching_ok(self):
        self.assertEqual(scan("// FUNCTION: 0x00168BF0", differs={"0x00168cf0"}), [])


class ClaimBaseline(unittest.TestCase):
    HEAD = ("// FUNCTION: 0x00001000\nvoid a();\n// FUNCTION: 0x00002000 (NONMATCHING reg)\nvoid b();\n"
            "// FUNCTION: 0x00003000\nvoid c();\n")

    def test_head_claims(self):
        self.assertEqual(gate.head_claims(self.HEAD), {"0x00001000", "0x00003000"})

    def test_regression_and_hidden(self):
        claims = {("src/x.cpp", va) for va in gate.head_claims(self.HEAD)}
        now = {("src/x.cpp", "0x00001000"): "MATCH", ("src/x.cpp", "0x00003000"): "differs"}
        cur = self.HEAD.replace("// FUNCTION: 0x00003000", "// FUNCTION: 0x00003000 (NONMATCHING oops)")
        r = gate.claim_regressions(claims, now, {"src/x.cpp": cur})
        self.assertEqual(len(r), 1)
        self.assertIn("re-annotated to hide a regression", r[0])
        r = gate.claim_regressions(claims, now, {"src/x.cpp": self.HEAD})
        self.assertEqual(len(r), 1)
        self.assertNotIn("hide", r[0])


class Helpers(unittest.TestCase):
    def test_parse_added(self):
        d = "@@ -3,0 +4,2 @@\n+a\n+b\n@@ -9 +11 @@\n-x\n+y\n@@ -20,2 +22,0 @@\n-p\n-q\n"
        self.assertEqual(gate.parse_added(d), {4, 5, 11})

    def test_header_removals(self):
        d = "--- a/x.h\n+++ b/x.h\n@@ -1 +1 @@\n-int f();\n+int f(int);\n@@ -5,0 +6 @@\n+int g();\n"
        self.assertEqual([l for _, l in gate.header_removals(d)], ["int f();"])
        self.assertEqual(gate.header_removals("@@ -5,0 +6 @@\n+int g();\n"), [])

    def test_never_path(self):
        for p in ("build/x.txt", "orig/default.xbe", "sdk/a/b.h", "disc.iso", "a/b.DLL", "x.lib", "x.obj", "t.exe"):
            self.assertTrue(gate.never_path(p), p)
        self.assertIsNone(gate.never_path("src/race/replaycamerastate.cpp", 100))
        self.assertTrue(gate.never_path("docs/big.txt", 2 << 20))

    def test_ws_problems(self):
        r = gate.ws_problems(["ok", "bad  ", "<<<<<<< HEAD", "======="], {1, 2, 3, 4})
        self.assertEqual([n for n, *_ in r], [2, 3, 4])
        self.assertEqual(gate.ws_problems(["bad  "], set()), [])


class AliasWarning(unittest.TestCase):
    SRC = {"g_slotStepBlend": [dict(file="src/audio/trafficaudio.cpp", line=5, spec="float", decl="g_slotStepBlend",
                                    addr=0x3EC31C, kind="extern")]}

    def test_extern_lines_only_added_externs(self):
        lines = ["extern float a;  // 0x3EC31C", "float f();", "    extern int b;", 'extern "C" {']
        self.assertEqual([n for _, n, _ in gate.extern_lines("src/x.cpp", lines, {1, 2, 3, 4})], [1, 3])
        self.assertEqual(gate.extern_lines("src/x.cpp", lines, {2}), [])

    def test_new_alias_warns(self):
        added = [("src/audio/trafficaudio.cpp", 9, "extern float g_vehSndLevel3EC31C;  // 0x3EC31C")]
        w = gate.alias_warnings(added, self.SRC, {})
        self.assertEqual(len(w), 1)
        self.assertIn("[alias]", w[0])
        self.assertIn("g_slotStepBlend", w[0])

    def test_same_name_no_warning(self):
        added = [("src/audio/x.cpp", 2, "extern float g_slotStepBlend;  // 0x3EC31C")]
        self.assertEqual(gate.alias_warnings(added, self.SRC, {}), [])

    def test_nothing_added(self):
        self.assertEqual(gate.alias_warnings([]), [])


if __name__ == "__main__":
    unittest.main()
