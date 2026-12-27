"""Tests of tools/objextent.py (no compiler, no link needed): python tools/test_objextent.py"""
import os
import sys
import unittest

import capstone

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import objextent as oe  # noqa: E402


def dis(code, va=0x20000):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    return list(md.disasm(bytes.fromhex(code), va))


def obj(a, name, *decls):
    o = oe.Obj(a, name, "comment")
    o.decls = [(f, ln, z, "T", fl) for f, ln, z, fl in decls]
    o.size, o.live = max(d[2] for d in o.decls), True
    return o


def rows(objs, ev=(), extra=(), room=0):
    return {(r[0], r[1]): r for r in oe.judge(objs, list(ev), extra, room)}


class Undefined(unittest.TestCase):
    def test_a_name_with_the_other_spelling(self):
        log = ['a__appstate.obj : error LNK2001: unresolved external symbol "struct CVec4 const g_vecX" (?g_vecX@@3UCVec4@@B)',
               'b.obj : error LNK2001: unresolved external symbol "float const g_k3A7F34__opaque" (?g_k3A7F34__opaque@@3MB)',
               'b.obj : error LNK2001: unresolved external symbol "void __cdecl F(int)" (?F@@YAXH@Z)',
               'game.exp : error LNK2001: unresolved external symbol "struct CVec2f s_border" (?s_border@@3UCVec2f@@A)',
               ' CIL library( CIL module) : error LNK2001: unresolved external symbol "struct CVec4 const g_vecX" (?g_vecX@@3UCVec4@@B)']
        self.assertEqual(oe.undefined(log), {"g_vecX": ["a__appstate"]})


class Apart(unittest.TestCase):
    A, B = obj(0x500000, "g_a", ("a.cpp", 1, 16, "d")), obj(0x500010, "g_b", ("a.cpp", 2, 64, "d"))

    def got(self, *ops):
        return [(r[0], r[4]) for r in oe.compare_operands(list(ops), [self.A, self.B], {"g_a": 0x1000, "g_b": 0x1010})]

    def test_same_place(self):
        self.assertEqual(self.got((0x20000, 0x20010, 0x500014, 0x1014, 4, "g_b+0x4")), [])

    def test_other_memory(self):
        self.assertEqual(self.got((0x20000, 0x20010, 0x500014, 0x9000, 4, "g_c")), [("APART", "g_b")])

    def test_an_index_with_a_base_in_front(self):       # g_b[i - 1]: the operand lies in g_a, the memory is g_b's
        self.assertEqual(oe.compare_operands([(0x20000, 0x20010, 0x50000C, 0x200C, 4, "x")], [self.A, self.B], {"g_a": 0x1000, "g_b": 0x2010}), [])


class Walk(unittest.TestCase):
    def test_loop_to_a_constant_address(self):      # mov esi,0x5A0000; L: mov [esi],eax; add esi,4; cmp esi,0x5A0040; jl L; ret
        ev = oe.walk(dis("be00005a00" "8906" "83c604" "81fe40005a00" "7cf3" "c3"), oe.LO, oe.HI)
        self.assertIn((0x5A0000, 0x5A0040, "loop"), [e[:3] for e in ev])

    def test_index_with_a_bound(self):              # xor ecx,ecx; L: mov eax,[ecx*4+0x5A0000]; inc ecx; cmp ecx,0x10; jl L; ret
        ev = oe.walk(dis("33c9" "8b048d00005a00" "41" "83f910" "7cf3" "c3"), oe.LO, oe.HI)
        self.assertIn((0x5A0000, 0x5A0040, "count"), [e[:3] for e in ev])

    def test_a_bound_that_is_no_loop(self):         # the same with the jump forward
        ev = oe.walk(dis("33c9" "8b048d00005a00" "41" "83f910" "7c01" "c3"), oe.LO, oe.HI)
        self.assertNotIn("count", [e[2] for e in ev])

    def test_plain_operand(self):                   # mov eax,[0x5A0004]
        self.assertEqual([e[:3] for e in oe.walk(dis("a104005a00"), oe.LO, oe.HI)], [(0x5A0004, 0x5A0008, "abs")])


class Judge(unittest.TestCase):
    def test_too_small(self):
        r = rows([obj(0x5A0000, "g_a", ("a.cpp", 1, 16, "d")), obj(0x5A1000, "g_b", ("a.cpp", 2, 4, "d"))], [(0x5A0000, 0x5A1000, "field", "f")])
        self.assertEqual(list(r), [("TOO-SMALL", 0x5A0000)])
        self.assertEqual(r["TOO-SMALL", 0x5A0000][3], 0x1000)

    def test_reach_over_the_next_object(self):
        r = rows([obj(0x5A0000, "g_a", ("a.cpp", 1, 16, "d")), obj(0x5A0020, "g_b", ("a.cpp", 2, 4, "d"))], [(0x5A0000, 0x5A0040, "copy", "f")])
        self.assertEqual(list(r), [("SPANS", 0x5A0000)])

    def test_big_enough(self):
        self.assertEqual(rows([obj(0x5A0000, "g_a", ("a.cpp", 1, 16, "d"))], [(0x5A0000, 0x5A0010, "copy", "f")]), {})

    def test_field_of_the_first_record(self):       # an array of 4 records of 16 bytes walked from the field at +8: the end is +8 behind the array's
        self.assertEqual(rows([obj(0x5A0000, "g_a", ("a.cpp", 1, 64, "d"))], [(0x5A0008, 0x5A0048, "loop", "f")]), {})

    def test_inside_and_twice(self):
        r = rows([obj(0x5A0000, "g_a", ("a.cpp", 1, 64, "d")), obj(0x5A0010, "g_b", ("b.cpp", 2, 4, "d")), obj(0x5A0010, "g_c", ("c.cpp", 3, 4, "d"))])
        self.assertEqual(sorted(r), [("INSIDE", 0x5A0010), ("TWICE", 0x5A0010)])

    def test_uneven(self):
        r = rows([obj(0x5A0000, "g_a", ("a.cpp", 1, 64, "d"), ("b.h", 2, 4, "e"), ("c.h", 2, 0, "e"))])
        self.assertEqual(list(r), [("UNEVEN", 0x5A0000)])

    def test_room(self):
        o = [obj(0x5A0000, "g_a", ("a.cpp", 1, 16, "d")), obj(0x5A1000, "g_b", ("a.cpp", 2, 4, "d"))]
        self.assertEqual(list(rows(o, room=64, extra=[0x5A1004])), [("ROOM", 0x5A0000)])
        self.assertEqual(rows(o, extra=[0x5A1004]), {})


class Decls(unittest.TestCase):
    TREE = ["TranslationUnitDecl 0x1 <<invalid sloc>> <invalid sloc>",
            "|-VarDecl 0x2 <C:/t/src/a.cpp:3:1, col:12> col:12 used g_a 'float[2]' cinit",
            "|-VarDecl 0x3 <line:4:1, col:12> col:12 g_b 'CThing' extern",
            "|-FunctionDecl 0x4 <line:6:1, line:9:1> line:6:5 F 'void ()'",
            "| `-CompoundStmt 0x5 <col:9, line:9:1>",
            "|   |-DeclStmt 0x6 <line:7:5, col:20>",
            "|   | `-VarDecl 0x7 <col:5, col:16> col:16 s_n 'int' static",
            "|   `-DeclStmt 0x8 <line:8:5, col:20>",
            "|     `-VarDecl 0x9 <col:5, col:16> col:9 local 'int'"]

    def test_tree(self):
        r = oe.parse_decls(self.TREE, 0, lambda f: True, lambda t: {"float[2]": 8, "int": 4}.get(t))
        self.assertEqual([(n, ln, z, fl) for n, _f, ln, z, _t, fl in r], [("g_a", 3, 8, "d"), ("g_b", 4, 0, "e"), ("s_n", 7, 4, "dsf")])


if __name__ == "__main__":
    unittest.main()
