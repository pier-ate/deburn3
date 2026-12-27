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


class HubscanTryTests(unittest.TestCase):
    ROWS = [
        {"va": "0x1c9e50", "reg": "ebx", "depth": "0", "kind": "BASE", "objects": "audio__sfx.obj"},
        {"va": "0x1c9e50", "reg": "ebx", "depth": "1", "kind": "BASE", "objects": "a__b.obj c__d.obj"},
        {"va": "0x1c9e50", "reg": "ebx", "depth": "2", "kind": "CULPRIT", "objects": "hud__crashtimer.obj"},
        {"va": "0x1c9e50", "reg": "ebx", "depth": "2", "kind": "BASE", "objects": "e__f.obj"},
        {"va": "0x1c9e50", "reg": "ebx", "depth": "3", "kind": "SETCULPRIT", "objects": "x__y.obj z__w.obj"},
        {"va": "0x1b2ef0", "reg": "eax", "depth": "1", "kind": "BASE", "objects": "other.obj"},
    ]

    def test_tu_of_obj(self):
        self.assertEqual(hubscan.tu_of_obj("frontend__widgets__rewardtext.obj"), "frontend/widgets/rewardtext")
        self.assertEqual(hubscan.tu_of_obj("hud/crashtimer"), "hud/crashtimer")

    def test_tsv_depths_one_hub_only(self):
        self.assertEqual(hubscan.tsv_depths(self.ROWS, "0x1c9e50"), {"hud/crashtimer": 2, "x/y": 3, "z/w": 3})

    def test_tsv_base_is_below_the_depth(self):
        self.assertEqual(hubscan.tsv_base(self.ROWS, "0x1c9e50", 2), ["audio__sfx.obj", "a__b.obj", "c__d.obj"])
        self.assertEqual(hubscan.tsv_base(self.ROWS, "0x1c9e50", 3)[-1], "e__f.obj")
        self.assertEqual(hubscan.tsv_base(self.ROWS, "0x1b2ef0", 1), [])

    def test_parse_try_spec(self):
        self.assertEqual(hubscan.parse_try_spec("hud/crashtimer"), ("hud/crashtimer", None, None))
        self.assertEqual(hubscan.parse_try_spec("hud/crashtimer:3"), ("hud/crashtimer", 3, None))
        self.assertEqual(hubscan.parse_try_spec("a/b:2=build/x/c.cpp"), ("a/b", 2, "build/x/c.cpp"))
        self.assertEqual(hubscan.parse_try_spec("a/b=D:/x/c.cpp"), ("a/b", None, "D:/x/c.cpp"))

    def test_call_variant(self):
        self.assertEqual(hubscan.call_variant("    g_sfx.Play(1, id);"), "    ;")
        self.assertEqual(hubscan.call_variant("    int n = Count(a, b);"), "    int n = 0;")
        self.assertEqual(hubscan.call_variant("    case 2: Foo(); break;"), "    ; break;")
        self.assertIsNone(hubscan.call_variant("    if (Foo(a))"))
        self.assertIsNone(hubscan.call_variant("    // Foo(a);"))
        self.assertIsNone(hubscan.call_variant("    x = y + 1;"))
        self.assertIsNone(hubscan.call_variant("    return Foo(a);"))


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
