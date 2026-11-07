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
