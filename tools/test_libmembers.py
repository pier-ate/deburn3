#!/usr/bin/env python3
"""Tests for tools/libmembers.py (no build needed): python tools/test_libmembers.py"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import libmembers  # noqa: E402


class Config(unittest.TestCase):
    def test_globals_is_the_last_row(self):
        rows = libmembers.read_config(libmembers.CONFIG)
        self.assertEqual(rows[-1], ("d3d8ltcg.lib", r"obj\i386\globals.obj"))      # final-link.md "f41d"
        self.assertEqual(len(rows), len(set(rows)))
        self.assertIn(("xgraphicsltcg.lib", r"obj\i386\header.obj"), rows)

    def test_obj_name_keeps_the_path(self):
        self.assertEqual(libmembers.obj_name(r"obj\i386\debug.obj"), "obj__i386__debug.obj")


class Expand(unittest.TestCase):
    def setUp(self):
        c = libmembers.CACHE
        self.a, self.b, self.g = (os.path.join(c, "d3d8ltcg", "a.obj"), os.path.join(c, "xgraphicsltcg", "b.obj"),
                                  os.path.join(c, "d3d8ltcg", "g.obj"))
        self.objs = {"d3d8ltcg.lib": [self.a, self.g], "xgraphicsltcg.lib": [self.b], "*": [self.a, self.b, self.g]}
        self.lines = ['"x\\obj\\game.obj"', '"support.lib"', '"d3d8ltcg.lib"', '"xgraphicsltcg.lib"',
                      '"x\\nativerefs.obj"', "/EXPORT:f"]

    def test_one_block_in_config_order_before_the_first_library(self):
        out = libmembers.expand_lines(self.lines, self.objs)
        self.assertEqual(out, self.lines[:2] + ['"%s"' % o for o in (self.a, self.b, self.g)] + self.lines[2:])

    def test_idempotent_and_removable(self):
        once = libmembers.expand_lines(self.lines, self.objs)
        self.assertEqual(libmembers.expand_lines(once, self.objs), once)
        self.assertEqual(libmembers.expand_lines(once, {}), self.lines)

    def test_no_library_line_no_members(self):
        self.assertEqual(libmembers.expand_lines(self.lines[:2], self.objs), self.lines[:2])


class Pulled(unittest.TestCase):
    def test_map_rows(self):
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, "game.map")
            with open(p, "w") as f:
                f.write(" 0001:00000010       _XGMatrixMultiply@12       10001010 f   xgraphicsltcg:xgmath.obj\n"
                        " 0001:00000020       _Func                      10001020 f   game.obj\n"
                        " 0001:00000030       _KeTickCount               10001030 f   xboxkrnl:xboxkrnl.exe\n"
                        " 0001:00000040       ?F@D3D@@YGXXZ              10001040 f i d3d8ltcg:pusher.obj\n")
            rows = [("d3d8ltcg.lib", "x"), ("xgraphicsltcg.lib", "y")]
            self.assertEqual(libmembers.pulled(p, rows), ["d3d8ltcg:pusher.obj", "xgraphicsltcg:xgmath.obj"])


if __name__ == "__main__":
    unittest.main()
