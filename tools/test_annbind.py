"""Unit tests for tools/annbind.py scan_text(): python tools/test_annbind.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import annbind  # noqa: E402


def hits(text, names=None):
    return [(h[2], h[3]) for h in annbind.scan_text(text, names)]


class ScanText(unittest.TestCase):
    def test_helper_between_mangled(self):
        t = ("// FUNCTION: 0x00001000 ?Update@CFoo@@QAEXXZ (NONMATCHING)\n"
             "// comment\n"
             "static __forceinline void Helper(CFoo *f)\n{\n    f->x = 1;\n}\n\n"
             "void CFoo::Update()\n{\n    Helper(this);\n}\n")
        self.assertEqual(hits(t), [("Helper", "mangled name wants Update")])

    def test_helper_above_is_ok(self):
        t = ("static __forceinline void Helper(CFoo *f)\n{\n    f->x = 1;\n}\n\n"
             "// FUNCTION: 0x00001000 ?Update@CFoo@@QAEXXZ\n"
             "void CFoo::Update()\n{\n    Helper(this);\n}\n")
        self.assertEqual(hits(t), [])

    def test_annotated_inline_member_is_the_function(self):
        t = ("// FUNCTION: 0x00001000 ?Reset@CFoo@@QAEXXZ\n"
             "inline void CFoo::Reset()\n{\n    m_x = 0;\n}\n")
        self.assertEqual(hits(t), [])

    def test_annotated_inline_member_followed_by_next_annotation(self):
        t = ("// FUNCTION: 0x00001000 Reset\n"
             "inline void CFoo::Reset()\n{\n    m_x = 0;\n}\n\n"
             "// FUNCTION: 0x00001010 Other\n"
             "void Other()\n{\n}\n")
        self.assertEqual(hits(t), [])

    def test_unmangled_static_then_function(self):
        t = ("// FUNCTION: 0x00001000 (NONMATCHING)\n"
             "static inline int Pick(int a) { return a; }\n"
             "int Real(int a)\n{\n    return Pick(a);\n}\n")
        self.assertEqual(hits(t), [("Pick", "another definition follows")])

    def test_unmangled_symbols_name_agrees(self):
        t = ("// FUNCTION: 0x00001000 (NONMATCHING)\n"
             "static inline int Pick(int a) { return a; }\n"
             "int Real(int a)\n{\n    return Pick(a);\n}\n")
        self.assertEqual(hits(t, {0x1000: "Pick"}), [])

    def test_header_inline_macro_is_the_function(self):
        t = ("// FUNCTION: 0x00001000 ?CurrentStateId@@\n"
             "HEADER_INLINE(CgsID CurrentStateId(const CStateMachine *sm))\n\n"
             "static inline void CopyName(unsigned short *d)\n{\n}\n")
        self.assertEqual(hits(t), [])

    def test_extern_inline_function_is_not_a_scope(self):
        t = ("// FUNCTION: 0x00001000 ?RandBox@@YAXXZ\n"
             "extern inline void RandBox()\n{\n}\n\n"
             "static __forceinline void After()\n{\n}\n")
        self.assertEqual(hits(t), [])

    def test_ctor_and_operator_names(self):
        t = ("// FUNCTION: 0x00001000 ??0CFoo@@QAE@XZ\n"
             "inline CFoo::CFoo()\n{\n}\n\n"
             "// FUNCTION: 0x00001010 ??4SView@@QAEAAU0@ABU0@@Z\n"
             "inline SView &SView::operator=(const SView &s)\n{\n    return *this;\n}\n")
        self.assertEqual(hits(t), [])

    def test_declspec_noinline_and_comments_in_strings(self):
        t = ("// FUNCTION: 0x00001000 ?Reset@SPeer@@QAEXH@Z\n"
             "inline __declspec(noinline)\nvoid SPeer::Reset(int id)\n{\n    const char *s = \"// }\";\n}\n")
        self.assertEqual(hits(t), [])

    def test_non_helper_next_definition_is_ok(self):
        t = ("// FUNCTION: 0x00001000 ?Update@CFoo@@QAEXXZ\n"
             "void CFoo::Update()\n{\n}\n\n"
             "static inline void Later()\n{\n}\n")
        self.assertEqual(hits(t), [])


if __name__ == "__main__":
    unittest.main()
