#!/usr/bin/env python3
"""Tests for the pure parts of tools/hubscan.py and tools/gentables.py (esc682). No link, no XBE."""
import collections
import os
import struct
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gentables  # noqa: E402
import hubscan  # noqa: E402


class FakeCtx:
    def __init__(self, edges):
        self.callers = collections.defaultdict(set)
        for caller, callee in edges:
            self.callers[callee].add(caller)


class HubscanTests(unittest.TestCase):
    def test_layers_are_bfs_depths(self):
        # 1 <- 2 <- 3, 1 <- 4, 3 <- 4 (4 is depth 1, not depth 3), 2 <- 2 (self call)
        ctx = FakeCtx([(2, 1), (3, 2), (4, 1), (4, 3), (2, 2)])
        self.assertEqual(hubscan.layers(ctx, 1, 3), [{2, 4}, {3}, set()])

    def test_plan_layer_skips_base_and_culprits(self):
        self.assertEqual(hubscan.plan_layer(["a.obj"], {"a.obj", "c.obj", "b.obj", "d.obj"}, ["d.obj"]),
                         ["b.obj", "c.obj"])


class GentablesTests(unittest.TestCase):
    def test_render_u64(self):
        data = struct.pack("<QQ", 0x5B55839B95EB4000, 1)
        text = gentables.render("g_t", 0x39FC90, 2, "u64", data)
        lines = text.splitlines()
        self.assertTrue(lines[0].startswith("// g_t 0x0039FC90: 2 x u64."))
        self.assertEqual(lines[1], "    0x5B55839B95EB4000ui64,    // [0]")
        self.assertEqual(lines[2], "    0x0000000000000001ui64,    // [1]")
        self.assertTrue(text.endswith("\n"))

    def test_render_i32(self):
        text = gentables.render("g_i", 0x1000, 1, "i32", struct.pack("<i", -3))
        self.assertIn("    -3,    // [0]", text)


if __name__ == "__main__":
    unittest.main()
