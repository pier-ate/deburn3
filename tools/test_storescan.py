"""Unit tests for tools/storescan.py (pure parts, no builds): python tools/test_storescan.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import storescan  # noqa: E402


class Classify(unittest.TestCase):
    def test_addchild(self):
        rows = [(" ", 0, "push esi", "push esi"),
                ("o", 4, "add eax, 8", "add eax, 8"),
                ("i", 8, "mov dword ptr [eax + 0x48], ecx", "mov dword ptr [eax + 0x48], edx"),
                ("i", 12, "mov dword ptr [eax + 0x4c], ecx", "mov dword ptr [eax + 0x4c], edx")]
        tags = storescan.classify(rows, "addchild")
        self.assertEqual(len(tags), 3)
        self.assertTrue(tags[0].startswith("AC:o:add eax, 8"))

    def test_addchild_vertex_walk_is_not_a_lead(self):
        # esc613: 0x1C81C0's uv pointer increment, no parent store nearby
        rows = [("i", 0, "add ecx, 8", "add eax, 8"), ("i", 4, "add eax, 0x18", "add ecx, 0x18"),
                ("r", 8, "movss dword ptr [ecx], xmm0", "movss dword ptr [eax], xmm0")]
        self.assertEqual(storescan.classify(rows, "addchild"), [])

    def test_moved_skips_stack_and_absolute(self):
        rows = [("o", 0, "mov dword ptr [esp + 0x10], eax", None),
                ("o", 4, "mov dword ptr [0x4d6170], eax", None),
                ("o", 8, "movss dword ptr [esi + 0x20], xmm0", None),
                ("o", 12, None, "add ecx, 8"),
                ("r", 16, "movss dword ptr [edi + 4], xmm1", "movss dword ptr [esi + 4], xmm1")]
        self.assertEqual(storescan.classify(rows, "moved"), ["movss dword ptr [esi + 0x20], xmm0", "ADD8"])

    def test_vec_pairs(self):
        rows = [("o", 0, "movss dword ptr [eax + 0x20], xmm7", None),
                ("o", 4, None, "movss dword ptr [eax + 0x24], xmm6"),
                ("o", 8, "movss dword ptr [eax + 0x40], xmm1", None),
                ("o", 12, "movss dword ptr [ecx + 0x44], xmm1", None)]
        tags = storescan.classify(rows, "vec")
        self.assertEqual(len(tags), 1)
        self.assertIn("[eax+0x20/+0x24]", tags[0])

    def test_intfloat_order(self):
        # esc622 SetView 0x2F380 shape: the game stores the int depth before the floats, ours sinks it
        rows = [("x", 0, "mov dword ptr [esi + 0x10], eax", "movss dword ptr [eax + 0x14], xmm0"),
                ("x", 4, "movss dword ptr [esi + 0x14], xmm0", "movss dword ptr [eax + 0x18], xmm1"),
                ("x", 8, "movss dword ptr [esi + 0x18], xmm1", "mov dword ptr [eax + 0x10], ecx")]
        tags = storescan.classify(rows, "intfloat")
        self.assertEqual(len(tags), 1)
        self.assertTrue(tags[0].startswith("IF:I dword[R + 0x10] before F dword[R + 0x14]"), tags)

    def test_intfloat_same_order_is_not_a_lead(self):
        rows = [("r", 0, "mov byte ptr [esi + 0x10], al", "mov byte ptr [edi + 0x10], cl"),
                ("r", 4, "movss dword ptr [esi + 0x14], xmm0", "movss dword ptr [edi + 0x14], xmm0"),
                ("o", 8, "mov dword ptr [esp + 0x10], eax", None)]
        self.assertEqual(storescan.classify(rows, "intfloat"), [])

    def test_intfloat_moved_int_near_float(self):
        rows = [("o", 0, "mov word ptr [ecx + 0x20], ax", None),
                (" ", 4, "movss dword ptr [ecx + 0x24], xmm0", "movss dword ptr [ecx + 0x24], xmm0"),
                ("o", 8, None, "mov word ptr [ecx + 0x30], ax")]
        tags = storescan.classify(rows, "intfloat")
        self.assertEqual(tags, ["IFo:mov word ptr [ecx + 0x20], ax", "IFo:mov word ptr [ecx + 0x30], ax"])

    def test_intfloat_crossed_pair(self):
        # esc622 0x17EE00 rng.a/rng.b: same stores, registers crossed
        rows = [("r", 0, "mov dword ptr [esi + 0x8], eax", "mov dword ptr [esi + 0x8], ecx"),
                ("r", 4, "mov dword ptr [esi + 0xc], ecx", "mov dword ptr [esi + 0xc], eax")]
        tags = storescan.classify(rows, "intfloat")
        self.assertEqual(len(tags), 1)
        self.assertTrue(tags[0].startswith("SWAP:I dword[R + 0x8]=eax"))


    def test_constload(self):
        # esc636 0xB5770 shape: FeAddChildInline's pos zero (xorps) moved against the node stores
        rows = [("o", 0, "xorps xmm1, xmm1", None),
                (" ", 4, "mov dword ptr [eax + 0x48], ecx", "mov dword ptr [eax + 0x48], ecx"),
                ("o", 8, None, "movss xmm2, dword ptr [0x10003000]"),
                ("o", 12, None, "xorps xmm1, xmm1"),
                (" ", 16, "movss dword ptr [eax], xmm1", "movss dword ptr [eax], xmm1")]
        tags = storescan.classify(rows, "constload")
        self.assertEqual(tags, ["CL:xorps xmm1, xmm1 (stores 2)", "CL:>movss xmm2, dword ptr [0x10003000] (stores 2)",
                                "CL:>xorps xmm1, xmm1 (stores 2)"])

    def test_constload_needs_a_store_and_a_constant(self):
        # 0xF2010 shape: a constant in a pre-header with no store nearby; xorps of two registers is no constant
        rows = [("o", 0, "xorps xmm0, xmm0", None), (" ", 4, "push esi", "push esi"),
                (" ", 8, "mov dword ptr [esp + 0x10], eax", "mov dword ptr [esp + 0x10], eax"),
                ("o", 12, "xorps xmm0, xmm1", None), ("o", 16, None, "movss xmm0, dword ptr [esi + 4]")]
        self.assertEqual(storescan.classify(rows, "constload"), [])
        # an absolute (static object) store is no lead either (esc638: no address tuple); a pointer store is
        rows[1] = (" ", 4, "movss dword ptr [0x550c20], xmm0", "movss dword ptr [0x10004000], xmm0")
        self.assertEqual(storescan.classify(rows, "constload"), [])
        rows[1] = (" ", 4, "movss dword ptr [ecx + 0x20], xmm0", "movss dword ptr [ecx + 0x20], xmm0")
        self.assertEqual(storescan.classify(rows, "constload"), ["CL:xorps xmm0, xmm0 (stores 1)"])


class Source(unittest.TestCase):
    SRC = ["#include \"x.h\"", "// FUNCTION: 0x000ca090", "void F(N *n)", "{",
           "    n->size.x = 1.0f;", "    // n->pos.x = 0;", "    if (a == b) n->parent = p;", "}",
           "// FUNCTION: 0x000ca200", "void G() {}"]

    def test_body_and_writes(self):
        line, body = storescan.body_of(self.SRC, 0xCA090)
        self.assertEqual(line, 2)
        self.assertEqual(len(body), 7)
        self.assertEqual(storescan.member_writes(body), ["n->size.x", "n->parent"])
        self.assertEqual(storescan.body_of(self.SRC, 0x1234), (None, []))


if __name__ == "__main__":
    unittest.main()
