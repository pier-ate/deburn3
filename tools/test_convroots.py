#!/usr/bin/env python3
"""Tests for tools/convroots.py's grouping core (no build needed): python tools/test_convroots.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import convroots  # noqa: E402


class Group(unittest.TestCase):
    def test_sole_and_shared(self):
        diff = {0x10, 0x20, 0x30}
        losers = {0x100, 0x200, 0x300, 0x30}
        callees = {0x100: [0x10, 0x99], 0x200: [0x10, 0x20], 0x300: [0x99], 0x30: [0x10, 0x30]}
        by_root, sole, per = convroots.group(diff, losers, callees)
        self.assertEqual(by_root[0x10], {0x100, 0x200, 0x30})
        self.assertEqual(by_root[0x20], {0x200})
        self.assertEqual(sole[0x10], {0x100})          # 0x200 has two roots, 0x30 differs itself
        self.assertEqual(per[0x300], [])               # no convention lead
        self.assertEqual(per[0x30], [0x10])            # a self call is not its own root

    def test_non_loser_caller_ignored(self):
        by_root, sole, per = convroots.group({0x10}, {0x100}, {0x100: [0x10], 0x500: [0x10]})
        self.assertEqual(by_root[0x10], {0x100})
        self.assertNotIn(0x500, per)


class BaseVirtual(unittest.TestCase):
    def test_signature(self):
        slots = {0x100: {1}, 0x200: {1}, 0x300: {4}}
        self.assertEqual(convroots.base_virtual("regs[ecx] stack[-] ret", [0x100, 0x200, 0x900], slots), "slot1 2/3")
        self.assertEqual(convroots.base_virtual("regs[eax ecx] stack[-] ret", [0x100, 0x200], slots), "")
        self.assertEqual(convroots.base_virtual("regs[ecx] stack[-] ret", [0x100, 0x300], slots), "")   # two indices
        self.assertEqual(convroots.base_virtual("regs[ecx] stack[-] ret", [0x900], slots), "")


if __name__ == "__main__":
    unittest.main()
