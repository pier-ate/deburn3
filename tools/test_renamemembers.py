"""Tests of renamemembers.py: python tools/test_renamemembers.py  (about 20 s: small trees through the real libclang and VC 7.1)"""
import contextlib
import io
import os
import re
import shutil
import sys
import tempfile
import unittest
import unittest.mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import renamemembers as R

HEADER = """#pragma once
class CFoo
{
public:
    void Step(int speed);
    int Get() { return m_1c; }          // m_1c of the class
    virtual void Slot1();
    char pad[0x1c];
    int m_1c;                           // +0x1C
    int m_20;                           // +0x20
    union { int m_24; float m_24f; };
};
class CFooKid : public CFoo
{
public:
    virtual void Slot1();
    int Twice() { return m_1c * 2; }
};
class CBar
{
public:
    int m_1c;
    virtual void Slot1();
    CFoo *m_foo;
};
extern int g_total;
"""


def row(scope, old, new, kind="member"):
    return dict(kind=kind, scope=scope, old=old, new=new, address="", evidence="", confidence="sure")


class Base(unittest.TestCase):
    def setUp(self):
        base = os.path.join(R.HERE, "build")
        os.makedirs(base, exist_ok=True)
        self.root = tempfile.mkdtemp(prefix="test_renamemembers_", dir=base)

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def go(self, rows, **files):
        """files: keyword = path with __ for / and _DOT_ for a dot. Returns the job and the new texts."""
        texts = {"include/foo.h": HEADER}
        texts.update({k.replace("__", "/").replace("_DOT_", "."): v for k, v in files.items()})
        for f, t in texts.items():
            R.write(os.path.join(self.root, f), t)
        job, edits, left = R.run(self.root, rows, os.path.join(self.root, "build", "work"), jobs=1, log=lambda *_a: None)
        self.job, self.left = job, left
        return {f: R.splice(t, edits.get(f, {})) for f, t in texts.items()}

    def clean(self):
        self.assertEqual(self.job.rejected, {})
        self.assertEqual(self.left, [])

    def notes(self, what):
        return [n for n in self.job.notes if n[0] == what]


class Members(Base):
    def test_namesakes(self):
        new = self.go([row("CFoo", "m_1c", "m_speed")], src__a_DOT_cpp="""#include "foo.h"
void CFoo::Step(int speed)
{
    m_1c += speed; this->m_1c++;
}
int f(CBar *b, CFooKid &k)
{
    return b->m_1c + b->m_foo->m_1c + k.m_1c + k.CFoo::m_1c;    // CBar::m_1c, CFooKid::m_1c, "m_1c"
}
int g(CBar *b) { return b->m_1c; }      // m_1c of the bar
""", harness__a_DOT_drv_DOT_cpp="""#include "foo.h"
#include <stddef.h>
int h(CFoo *f) { return *(int *)((char *)f + offsetof(CFoo, m_1c)); }
struct Own { int m_1c; };
int o(Own *f) { int m_1c = f->m_1c; return m_1c; }
""")
        self.clean()
        a = new["src/a.cpp"]
        self.assertIn("m_speed += speed; this->m_speed++;", a)
        self.assertIn('return b->m_1c + b->m_foo->m_speed + k.m_speed + k.CFoo::m_speed;    // CBar::m_1c, CFooKid::m_speed, "m_1c"', a)
        self.assertIn("return b->m_1c; }      // m_1c of the bar", a)
        self.assertIn("offsetof(CFoo, m_speed)", new["harness/a.drv.cpp"])
        self.assertIn("{ int m_1c = f->m_1c; return m_1c; }", new["harness/a.drv.cpp"])
        h = new["include/foo.h"]
        self.assertIn("return m_speed; }          // m_speed of the class", h)
        self.assertIn("int m_speed;                           // +0x1C", h)
        self.assertIn("return m_speed * 2", h)
        self.assertEqual(h.count("int m_1c;"), 1)

    def test_macros_and_arms(self):
        new = self.go([row("CFoo", "m_1c", "m_speed"), row("CFoo", "m_20", "m_gear")], src__a_DOT_cpp="""#include "foo.h"
#define SPEED(p) ((p)->m_1c + g_total)
#define MINE (m_20 * 2)
#define BARS(b) ((b)->m_1c)
int f(CFoo *p, CBar *b) { return SPEED(p) + BARS(b); }
void CFoo::Step(int)
{
    g_total = MINE;
#if defined(_M_IX86)
    g_total++;
#else
    g_total = m_20;
#endif
}
#if 0
int dead(CBar *b) { return b->m_1c + b->m_foo->m_1c; }
#elif defined(OTHER)
int dead2(CFoo *b) { return b->m_1c; }
#endif
""")
        self.clean()
        a = new["src/a.cpp"]
        for s in ("((p)->m_speed + g_total)", "MINE (m_gear * 2)", "((b)->m_1c)", "g_total = m_gear;", "b->m_1c + b->m_foo->m_speed;", "int dead2(CFoo *b) { return b->m_speed; }"):
            self.assertIn(s, a)

    def test_shared_macro_is_refused(self):
        self.go([row("CFoo", "m_1c", "m_speed")], src__a_DOT_cpp="""#include "foo.h"
#define GET(p) ((p)->m_1c)
int f(CFoo *p, CBar *b) { return GET(p) + GET(b); }
""")
        self.assertIn(0, self.job.rejected)

    def test_union_swap_and_scope(self):
        new = self.go([row("CFoo", "m_1c", "m_20"), row("CFoo", "m_20", "m_1c"), row("CFoo", "m_24", "m_count")], src__a_DOT_cpp="""#include "foo.h"
void CFoo::Step(int) { m_1c = m_20; m_24 = 1; for (int i = 0; i < 3; i++) m_24f = 0; this[i].m_24 = i; }
int f(CFoo *p) { p->m_24 = 2; return p[0].m_24; }
""")
        self.clean()
        self.assertIn("{ m_20 = m_1c; m_count = 1; for (int i = 0; i < 3; i++) m_24f = 0; this[i].m_count = i; }", new["src/a.cpp"])
        self.assertIn("{ p->m_count = 2; return p[0].m_count; }", new["src/a.cpp"])
        self.assertIn("int m_1c;                           // +0x20", new["include/foo.h"])

    def test_asm(self):
        new = self.go([row("CFoo", "m_1c", "m_speed")], src__a_DOT_cpp="""#include "foo.h"
int f(CFoo *p)
{
    int r;
    __asm mov ecx, p
    __asm mov eax, [ecx]CFoo.m_1c
    __asm mov r, eax
    return r;
}
""")
        if self.job.rejected or self.left:          # never silently wrong
            self.assertIn("m_1c", new["src/a.cpp"])
        else:
            self.assertIn("[ecx]CFoo.m_speed", new["src/a.cpp"])


class Hiding(Base):
    def test_local(self):
        new = self.go([row("CFoo", "m_1c", "speed"), row("CFoo", "m_20", "gear")], src__a_DOT_cpp="""#include "foo.h"
void CFoo::Step(int speed) { m_1c = speed; m_20 = 1; }
""")
        self.assertEqual(list(self.job.rejected), [0])
        self.assertIn("a.cpp:2", self.job.rejected[0])
        self.assertIn("{ m_1c = speed; gear = 1; }", new["src/a.cpp"])

    def test_global(self):
        self.go([row("CFoo", "m_1c", "g_total")], src__a_DOT_cpp="""#include "foo.h"
void CFoo::Step(int) { g_total = 1; }
""")
        self.assertEqual(list(self.job.rejected), [0])

    def test_port_local_in_an_arm(self):
        """No cl looks at port/, so clang alone must see it, also inside a conditional."""
        self.go([row("CFoo", "m_1c", "speed")], src__a_DOT_cpp='#include "foo.h"\nint f(CFoo *p) { return p->m_1c; }\n', port__src__b_DOT_cpp="""#include "foo.h"
#ifndef NEVER
void CFoo::Step(int speed) { m_1c = speed; }
#endif
""")
        self.assertEqual(list(self.job.rejected), [0])
        self.assertIn("port/src/b.cpp:3", self.job.rejected[0])

    def test_clash_and_wrong_scope(self):
        self.go([row("CFoo", "m_1c", "m_foo"), row("CFoo", "m_20", "m_24"), row("CFooKid", "m_1c", "m_x"), row("CFoo", "m_24f", "class"),
                 row("CBar", "m_1c", "m_ok")], src__a_DOT_cpp="""#include "foo.h"
int f(CFooKid *p, CBar *b) { return p->m_1c + b->m_1c; }
""")
        self.assertEqual(sorted(self.job.rejected), [1, 2, 3])
        self.assertIn("it comes from CFoo", self.job.rejected[2])


class Methods(Base):
    def test_virtual_family(self):
        new = self.go([row("CFooKid", "Slot1", "OnStart", "method"), row("CFoo", "Step", "Advance", "method")], src__a_DOT_cpp="""#include "foo.h"
// FUNCTION: 0x00011000 ?Slot1@CFoo@@UAEXXZ
void CFoo::Slot1() { Step(1); }
// FUNCTION: 0x00011010
void CFooKid::Slot1() { CFoo::Slot1(); }
void CBar::Slot1() { m_foo->Slot1(); }
void (CFoo::*g_step)(int) = &CFoo::Step;
#pragma comment(linker, "/include:?Step@CFoo@@QAEXH@Z")
""", harness__a_DOT_drv_DOT_cpp="""// TARGET 0x00011010 ?Slot1@CFooKid@@UAEXXZ
// TARGET 0x00011020 Slot1@CBar@@
class CFooKid { public: void Slot1(); };
void k(CFooKid *p) { p->Slot1(); }
""", config__symbols_DOT_csv="0x11000,CFoo::Slot1,func\n0x11020,CBar::Slot1,func\n0x11030,?Step@CFoo@@QAEXH@Z,x\n")
        self.clean()
        a = new["src/a.cpp"]
        self.assertIn("?OnStart@CFoo@@UAEXXZ", a)
        self.assertIn("void CFooKid::OnStart() { CFoo::OnStart(); }", a)
        self.assertIn("void CBar::Slot1() { m_foo->OnStart(); }", a)
        self.assertIn("= &CFoo::Advance;", a)
        self.assertIn('?Advance@CFoo@@QAEXH@Z', a)
        self.assertEqual(new["config/symbols.csv"], "0x11000,CFoo::OnStart,func\n0x11020,CBar::Slot1,func\n0x11030,?Advance@CFoo@@QAEXH@Z,x\n")
        d = new["harness/a.drv.cpp"]
        self.assertIn("?OnStart@CFooKid@@UAEXXZ", d)
        self.assertIn("Slot1@CBar@@", d)
        self.assertIn("p->OnStart()", d)

    def test_port(self):
        new = self.go([row("CFoo", "Step", "Advance", "method"), row("CFoo", "m_1c", "m_speed")], src__a_DOT_cpp="""#include "foo.h"
void CFoo::Step(int) { m_1c = 1; }
""", port__src__a_DOT_cpp="""#include "foo.h"
#define Step Step_original
#include PORT_ORIGINAL_TU
#undef Step
void CFoo::Step(int n) { m_1c = n; }
int p(CBar *b) { return b->m_1c; }
""", port__include__xtl_DOT_h="#pragma once\n")
        p = new["port/src/a.cpp"]
        self.assertIn("m_speed = n; }", p)
        self.assertIn("return b->m_1c;", p)
        self.assertTrue(self.job.rejected or any(n[1] == "port/src/a.cpp" for n in self.notes("left")), "a macro with the old name must be reported")


    def test_address_in_the_name(self):
        head = "#pragma once\nclass CAddr { public: void Func_12340(); void Func_45670(); };\nclass COther { public: void Func_45670(); };\n"
        new = self.go([row("CAddr", "Func_12340", "Start", "method"), row("CAddr", "Func_45670", "Stop", "method")], include__addr_DOT_h=head,
                      src__a_DOT_cpp='#include "addr.h"\nvoid CAddr::Func_12340() {}\nvoid CAddr::Func_45670() {}\nvoid f(COther *o) { o->Func_45670(); }\n',
                      src__b_DOT_cpp="// Func_12340 and Func_45670 run first; see harness/Func_12340.cpp\nint b;\n", config__x_DOT_csv="0x12340,Func_12340\n0x45670,Func_45670\n")
        self.clean()
        self.assertEqual(new["src/b.cpp"], "// Start and Func_45670 run first; see harness/Func_12340.cpp\nint b;\n")
        self.assertEqual(new["config/x.csv"], "0x12340,Start\n0x45670,Func_45670\n")

    def test_said_twice(self):
        new = self.go([row("CFoo", "Slot1", "OnStart", "method"), row("CFooKid", "Slot1", "OnStart", "method")], src__a_DOT_cpp="""#include "foo.h"
void CFoo::Slot1() {}
void CFooKid::Slot1() { CFoo::Slot1(); }
""")
        self.clean()
        self.assertIn("CFooKid::OnStart() { CFoo::OnStart(); }", new["src/a.cpp"])

    def test_macros_that_name_one_class(self):
        self.go([row("CFoo", "Slot1", "OnStart", "method"), row("CBar", "Slot1", "OnBar", "method")], src__a_DOT_cpp="""#include "foo.h"
void CFoo::Slot1() {}
void CBar::Slot1() {}
""", harness__a_DOT_drv_DOT_cpp="""#include "foo.h"
#define RUN(T, p) ((T *)(p))->Slot1()
void k(CFoo *a, CFooKid *b, CFoo *c) { RUN(CFoo, a); RUN(CFooKid, b); }
#define BOTH(p) (p)->Slot1()
void l(CBar *a) { BOTH(a); }
""")
        self.clean()


class Macros(Base):
    def test_declared_by_a_macro(self):
        """The widgets: DECLARE_WIDGET_METHODS holds the overrides."""
        new = self.go([row("CFoo", "Slot1", "OnStart", "method")], include__kids_DOT_h="""#pragma once
#include "foo.h"
#define DECLARE_KID public: void Slot1(); void Other();
class CKidA : public CFoo { DECLARE_KID };
class CKidB : public CFoo { DECLARE_KID };
""", src__a_DOT_cpp="""#include "kids.h"
void CFoo::Slot1() {}
void CKidA::Slot1() {}
void CKidB::Slot1() { CFoo::Slot1(); }
void f(CKidA *a, CFoo *b) { a->Slot1(); b->Slot1(); }
""")
        self.clean()
        self.assertIn("public: void OnStart(); void Other();", new["include/kids.h"])
        self.assertNotIn("Slot1", new["src/a.cpp"])

    def test_macro_or_template_for_two_rows(self):
        """Two classes get the same new name, so what serves both can have it."""
        new = self.go([row("CFoo", "m_1c", "m_speed"), row("CBar", "m_1c", "m_speed")], src__a_DOT_cpp="""#include "foo.h"
#define GET(p) ((p)->m_1c)
int f(CFoo *p, CBar *b) { return GET(p) + GET(b); }
template <class T> static __forceinline int Twice(T *t) { return t->m_1c * 2; }
int g(CFoo *p, CBar *b) { return Twice(p) + Twice(b); }
""")
        self.clean()
        self.assertNotIn("m_1c", new["src/a.cpp"])

    def test_parameter_in_a_macro_argument(self):
        new = self.go([row("CFoo", "m_1c", "speed0")], src__a_DOT_cpp="""#include "foo.h"
#define CONV(v) __asm { cmp v, 0 }
void CFoo::Step(int m_1c)
{
    CONV(m_1c);
    this->m_1c = m_1c;
}
""")
        self.clean()
        self.assertIn("CONV(m_1c);\n    this->speed0 = m_1c;", new["src/a.cpp"])

    def test_header_left_out_by_an_if(self):
        """libclang answers for a file that the unit does not read as well; the answer must not count."""
        more = '#pragma once\nclass CMore { public: int a, b, c; int m_1c; };\n'
        new = self.go([row("CMore", "m_1c", "m_state")], include__more_DOT_h=more, src__a_DOT_cpp="""#include "foo.h"
#ifdef NEVER
#include "more.h"
#endif
int f(CFoo *p) { return p->m_1c; }
int g(CBar *b) { return b->m_1c; }
""", src__b_DOT_cpp='#include "more.h"\nint h(CMore *m) { return m->m_1c; }\n')
        self.clean()
        self.assertEqual({x for (f, _i), v in self.job.facts.items() if f == "include/more.h" for x in v}, {("member", "CMore")})
        self.assertIn("p->m_1c", new["src/a.cpp"])

    def test_one_name_for_two_structs(self):
        new = self.go([row("CBox", "m_4", "m_size")], src__a_DOT_cpp="struct CBox { int m_4; };\nint f(CBox *b) { return b->m_4; }\n",
                      src__b_DOT_cpp="struct CBox { int m_size; };\nint g(CBox *b) { return b->m_size; }\n")
        self.clean()
        self.assertIn("b->m_size", new["src/a.cpp"])
        self.go([row("CBox", "m_4", "m_size")], src__a_DOT_cpp="struct CBox { int m_4, m_size; };\nint f(CBox *b) { return b->m_4; }\n")
        self.assertEqual(list(self.job.rejected), [0])


    def test_macro_behind_the_last_use(self):
        rows = [row("CFoo", "m_1c", "speed")]
        new = self.go(rows, src__a_DOT_cpp="""#include "foo.h"
int f(CFoo *p) { return p->m_1c; }
#define speed (g_total + 1)
int g() { return speed; }
""")
        self.clean()
        self.assertIn("p->speed; }", new["src/a.cpp"])
        self.go(rows, src__a_DOT_cpp="""#include "foo.h"
#define speed (g_total + 1)
int f(CFoo *p) { return p->m_1c + speed; }
""")
        self.assertEqual(list(self.job.rejected), [0])


class Plan(Base):
    A_CPP = '#include "foo.h"\r\nint f(CFoo *p) { return p->m_1c; }\r\n'

    def dry(self):
        R.write(os.path.join(self.root, "include/foo.h"), HEADER)
        R.write(os.path.join(self.root, "src/a.cpp"), self.A_CPP)
        R.write(os.path.join(self.root, "src/b.cpp"), "int b;\n")
        R.write(os.path.join(self.root, "names.csv"), "kind,scope,old,new,address,evidence,confidence\nmember,CFoo,m_1c,m_speed,,x,sure\n")
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(R.main([os.path.join(self.root, "names.csv"), "--root", self.root, "--jobs", "1"]), 0)
        self.assertEqual(self.text("src/a.cpp"), self.A_CPP)

    def text(self, f):
        return R.read(os.path.join(self.root, f))

    def apply(self):
        with contextlib.redirect_stdout(io.StringIO()):
            return R.main(["--root", self.root, "--apply-plan"])

    def test_apply(self):
        self.dry()
        R.write(os.path.join(self.root, "src/b.cpp"), "int b2;\n")      # does not matter
        self.assertEqual(self.apply(), 0)
        self.assertEqual(self.text("src/a.cpp"), self.A_CPP.replace("m_1c", "m_speed"))
        self.assertEqual(self.apply(), 2)       # not twice

    def test_changed_since(self):
        self.dry()
        R.write(os.path.join(self.root, "src/c.cpp"), '#include "foo.h"\nint c(CFoo *p) { return p->m_1c; }\n')
        self.assertEqual(self.apply(), 2)
        self.assertEqual((self.text("src/a.cpp"), self.text("include/foo.h")), (self.A_CPP, HEADER))

    def test_all_or_nothing(self):
        self.dry()
        real, n = R.shutil.copyfile, []

        def copy(a, b):
            n.append(b)
            if len(n) == 2:
                R.write(b, "half")
                raise OSError("disk full")
            return real(a, b)
        with unittest.mock.patch.object(R.shutil, "copyfile", copy), self.assertRaises(OSError):
            self.apply()
        self.assertEqual(len(n), 2)
        self.assertEqual((self.text("src/a.cpp"), self.text("include/foo.h")), (self.A_CPP, HEADER))


class Text(unittest.TestCase):
    def test_forced_keeps_offsets(self):
        t = "a\n#ifdef X  // why\nb\n#elif defined(Y) && \\\r\n  Z\nc\n#else\nd\n#endif\ne\n"
        i = R.Text(t)
        self.assertEqual(i.arms_at(t.index("c\n")), ((0, 1),))
        for arm, on in ((0, "b"), (1, "c"), (2, "d")):
            f = i.forced({0: arm})
            self.assertEqual(len(f), len(t))
            self.assertEqual(f.index(on + "\n"), t.index(on + "\n"))
            self.assertEqual(re.findall(r"#(?:el)?if ([01])", f), [["1"], ["0", "1"], ["0", "0"]][arm])
            self.assertNotIn("\\", f if arm else "")

    def test_lexer(self):
        i = R.Text("int a; // b\n/* c */ x = \"d\"; '\\'' ; e /* f")
        self.assertEqual([n for _o, n in i.code], ["int", "a", "x", "e"])
        self.assertEqual([n for _o, n in i.comments], ["b", "c", "f"])

    def test_helpers(self):
        self.assertEqual(R.qualifier("x CFoo::m", 8), "CFoo")
        self.assertEqual(R.qualifier("x p->m", 5), "p")
        self.assertIsNone(R.qualifier("x m", 2))
        self.assertEqual(R.method_class("int CFoo::A(int)\n{\n}\nvoid CBar::B()\n{\n  x\n}\n", 6), "CBar")
        self.assertEqual(R.splice("abc abc", {4: ("abc", "de")}), "abc de")

    def test_rest(self):
        import applynames as A
        with tempfile.TemporaryDirectory() as d:
            a, b = os.path.join(d, "a.csv"), os.path.join(d, "b.csv")
            R.write(a, "kind,scope,old,new,address,evidence,confidence\nmember,C,a,b,,x,sure\nfunction,,F,G,0x1,\"y, z\",sure\n")
            rows, rest = R.load([a])
            R.write_rest(b, rest)
            self.assertEqual((len(rows), [r["old"] for r in A.load(b, 1)]), (1, ["F"]))


if __name__ == "__main__":
    unittest.main()
