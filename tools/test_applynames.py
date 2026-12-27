"""Tests of applynames.py: python tools/test_applynames.py"""
import contextlib
import io
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import applynames as A


def row(kind, old, new, scope="", batch="1"):
    return dict(kind=kind, scope=scope, old=old, new=new, address="", evidence="", confidence="sure", batch=batch, order_risk="")


def ren(*rows):
    return A.Renamer(list(rows))


CLS = row("class", "C_vt_003AB500", "CB3PostEventComponent")
FN = row("function", "Func_E59A0", "ShowStandings")


class Decorated(unittest.TestCase):
    def t(self, before, after, *rows):
        self.assertEqual(ren(*(rows or (CLS, FN))).line(before), after)

    def test_method(self):
        self.t("// FUNCTION: 0x000e59a0 ?Run@C_vt_003AB500@@QAEXXZ", "// FUNCTION: 0x000e59a0 ?Run@CB3PostEventComponent@@QAEXXZ")

    def test_parameter_and_name(self):
        self.t("?Func_E59A0@@YA_NPAVC_vt_003AB500@@@Z", "?ShowStandings@@YA_NPAVCB3PostEventComponent@@@Z")

    def test_glued_codes(self):
        self.t("?F@@YGXPAVC_vt_003AB500@@HABUC_vt_003AB500@@@Z", "?F@@YGXPAVCB3PostEventComponent@@HABUCB3PostEventComponent@@@Z")
        self.t("?g@@3VC_vt_003AB500@@A", "?g@@3VCB3PostEventComponent@@A")

    def test_special_members(self):
        self.t("??0C_vt_003AB500@@QAE@XZ ??1C_vt_003AB500@@ ??_7C_vt_003AB500@@6B@ ??_GC_vt_003AB500@@",
               "??0CB3PostEventComponent@@QAE@XZ ??1CB3PostEventComponent@@ ??_7CB3PostEventComponent@@6B@ ??_GCB3PostEventComponent@@")

    def test_enum(self):
        self.t("?Hit@C@@QAEXW4EBoostDrain@@@Z", "?Hit@C@@QAEXW4EDamageType@@@Z", row("class", "EBoostDrain", "EDamageType"))

    def test_back_references_stay(self):
        self.t("?Add@C_vt_003AB500@@QAEXPAV1@0@Z", "?Add@CB3PostEventComponent@@QAEXPAV1@0@Z")
        self.t("?m@0C_vt_003AB500@@QAEXXZ", "?m@0CB3PostEventComponent@@QAEXXZ")

    def test_template(self):
        self.t("??0?$TList@VC_vt_003AB500@@$02@@QAE@XZ", "??0?$TList@VCB3PostEventComponent@@$02@@QAE@XZ")

    def test_not_inside_a_longer_name(self):
        self.t("?m@MyVC_vt_003AB500@@ C_vt_003AB500_2 XC_vt_003AB500", "?m@MyVC_vt_003AB500@@ C_vt_003AB500_2 XC_vt_003AB500")

    def test_alternatename(self):
        self.t('#pragma comment(linker, "/alternatename:?Slot0@C_vt_003AB500@@UAEXXZ=?Func_E59A0@@YAXXZ")',
               '#pragma comment(linker, "/alternatename:?Slot0@CB3PostEventComponent@@UAEXXZ=?ShowStandings@@YAXXZ")')

    def test_c_linkage(self):
        self.t("/alternatename:_g_feLobby=_g_x", "/alternatename:_g_carousel=_g_x", row("global", "g_feLobby", "g_carousel"))

    def test_repeated_fragment_is_reported(self):
        r = ren(row("function", "Func_E59A0", "Reset"))
        r.line("?Func_E59A0@Reset@@QAEXXZ")
        self.assertEqual(r.repeats, {"?Reset@Reset@@QAEXXZ"})
        r = ren(CLS)
        r.line("?F@@YAXPAVC_vt_003AB500@@@Z")
        self.assertEqual(r.repeats, set())


class Text(unittest.TestCase):
    def test_swap_and_chain(self):
        r = ren(row("constant", "kA", "kB"), row("constant", "kB", "kA"), row("constant", "kC", "kD"), row("constant", "kD", "kE"))
        self.assertEqual(r.line("kA kB kC kD kE"), "kB kA kD kE kE")

    def test_paths_stay(self):
        r = ren(CLS)
        for s in ('#include "frontend/C_vt_003AB500.h"', "// see widgets/C_vt_003AB500.cpp", "harness/x/C_vt_003AB500.drv.cpp",
                  "src\\x\\C_vt_003AB500.cpp", "C_vt_003AB500.r2d6.cpp"):
            self.assertEqual(r.line(s), s)
        self.assertEqual(r.line('#include "a/C_vt_003AB500.h"  // C_vt_003AB500'), '#include "a/C_vt_003AB500.h"  // CB3PostEventComponent')
        self.assertEqual(r.line("//C_vt_003AB500 does it. C_vt_003AB500."), "//CB3PostEventComponent does it. CB3PostEventComponent.")

    def test_members_through_objects(self):
        r = ren(row("method", "Func_E59A0", "Show", "CX"))
        self.assertEqual(r.line("p->Func_E59A0(); x.Func_E59A0(); CX::Func_E59A0"), "p->Show(); x.Show(); CX::Show")

    def test_kept_column(self):
        r = ren(CLS)
        self.assertEqual(r.text('va,placeholder_name,note\r\n1,C_vt_003AB500,"C_vt_003AB500, b"\r\n', ("placeholder_name",)),
                         'va,placeholder_name,note\r\n1,C_vt_003AB500,"CB3PostEventComponent, b"\r\n')


class Checks(unittest.TestCase):
    H = {"include/a.h": "class CBase { public: virtual void Slot5(); int m_x; };\nclass CDer : public CBase { void Slot5(); void Update(); };\n"
                        "struct SOther { void Slot5(); float m_y, m_z[3]; };\n#define FOO(x) \\\n   { x }\n",
         "src/a.cpp": "void Func_12345() {}\nvoid Taken() {}\n"}

    def errors(self, *rows):
        return A.check(list(rows), self.H)[0]

    def test_shared_method(self):
        self.assertIn("SOther", self.errors(row("method", "Slot5", "OnEnd", "CBase"))[0])

    def test_family_is_fine(self):
        h = dict(self.H)
        h["include/a.h"] = h["include/a.h"].replace("struct SOther { void Slot5();", "struct SOther {")
        self.assertEqual(A.check([row("method", "Slot5", "OnEnd", "CBase")], h)[0], [])

    def test_hides_a_derived_member(self):
        self.assertIn("CDer has that name", " ".join(self.errors(row("method", "m_x", "Update", "CBase"))))

    def test_members(self):
        self.assertEqual(self.errors(row("member", "m_y", "m_speed", "SOther"), row("member", "m_z", "m_pos", "SOther")), [])

    def test_existing_name(self):
        self.assertIn("exists", self.errors(row("function", "Func_12345", "Taken"))[0])
        self.assertEqual(self.errors(row("function", "Func_12345", "Taken"), row("function", "Taken", "Other")), [])

    def test_scope_follows_an_applied_batch(self):
        every = [row("class", "COld", "CBase"), row("class", "CGone", "CDer"), row("method", "m_x", "m_n", "COld", batch="2")]
        A.current_scopes(every[2:], every, 2, {"src/a.cpp": "CBase CDer // x/COld.cpp CGone.cpp"})
        self.assertEqual(every[2]["scope"], "CBase")
        every[2]["scope"] = "COld"
        A.current_scopes(every[2:], every, 2, {"src/a.cpp": "COld CGone"})
        self.assertEqual(every[2]["scope"], "COld")

    def test_two_to_one(self):
        self.assertTrue(self.errors(row("function", "Func_12345", "New"), row("function", "Taken", "New")))


class Run(unittest.TestCase):
    def test_dry_apply_and_again(self):
        with tempfile.TemporaryDirectory() as d:
            for p in ("src", "include", "config"):
                os.mkdir(os.path.join(d, p))
            src = b"// FUNCTION: 0x1 ?A@C_vt_003AB500@@\r\nvoid C_vt_003AB500::A() { /* \xe9 */ }\r\n"
            self.put(d, "src/a.cpp", src)
            self.put(d, "config/class_renames.csv", b"old,new,kind,notes\n")
            self.put(d, "config/name_renames.csv", b"kind,scope,old,new,address,evidence,confidence,batch,order_risk\n"
                                                   b"class,,C_vt_003AB500,CB3PostEventComponent,,,sure,1,\n")
            run = ["--root", d, "--batch", "1"]
            self.assertEqual(self.main(run), 0)
            self.assertEqual(self.get(d, "src/a.cpp"), src)
            self.assertEqual(self.main(run + ["--apply"]), 0)
            self.assertEqual(self.get(d, "src/a.cpp"), src.replace(b"C_vt_003AB500", b"CB3PostEventComponent"))
            self.assertIn(b"C_vt_003AB500,CB3PostEventComponent,class,", self.get(d, "config/class_renames.csv"))
            self.assertEqual(self.main(run + ["--apply"]), 1)

    @staticmethod
    def put(d, p, b):
        with open(os.path.join(d, p), "wb") as f:
            f.write(b)

    @staticmethod
    def get(d, p):
        with open(os.path.join(d, p), "rb") as f:
            return f.read()

    @staticmethod
    def main(argv):
        with contextlib.redirect_stdout(io.StringIO()):
            return A.main(argv)


if __name__ == "__main__":
    unittest.main()
