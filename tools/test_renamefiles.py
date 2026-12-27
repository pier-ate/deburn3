"""Tests of tools/renamefiles.py: python tools/test_renamefiles.py"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import renamefiles as R

ROWS = [("src/flow/C_vt_003AC044", "src/flow/carselect"), ("src/screens/C_vt_003AC0AA", "src/screens/carselect"),
        ("include/screens/C_vt_003AC0AA", "include/screens/carselect"), ("src/ai/ai_001", "src/race/replaycamera"),
        ("src/net/net_001", "src/frontend/render/metersprite"), ("src/render/render_004", "src/render/skydome"),
        ("src/frontend/render/render_004", "src/frontend/render/textsprites")]
FILES = {
    "src/flow/C_vt_003AC044.cpp": '#include "screens/C_vt_003AC0AA.h"   // the screen\n// FUNCTION: 0x00070000\nvoid C_vt_003AC044::Go() {}\n',
    "src/screens/C_vt_003AC0AA.cpp": "// see C_vt_003AC044.cpp and render_004\n",
    "include/screens/C_vt_003AC0AA.h": "#ifndef SCREENS_C_VT_003AC0AA_H\n#define SCREENS_C_VT_003AC0AA_H\nclass C_vt_003AC0AA;\n#endif\n",
    "src/ai/ai_001.cpp": "int ai_001;\n// FUNCTION: 0x00015000\n",
    "src/ai/b.cpp": "#ifndef SCREENS_C_VT_003AC0AA_H\n#endif\n",
    "src/net/net_001.cpp": '#include "net_001.inc"\n',
    "src/net/net_001.inc": "",
    "src/render/render_004.cpp": "// FUNCTION: 0x00041000\n",
    "src/frontend/render/render_004.cpp": "// FUNCTION: 0x000F7000\n",
    "harness/net/net_001.drv.cpp": '#include "../../src/net/net_001.cpp"\n#include "../ai/ai_001.x.cpp"\n',
    "harness/ai/ai_001.x.cpp": '#include "b.b_src.cpp"\n#include "../../src/ai/ai_001.cpp"\n',
    "harness/ai/b.b_src.cpp": "",
    "harness/ai/b.ai_001_src.cpp": '#include "../../src/ai/ai_001.cpp"\n',
    "harness/ai/b.m.cpp": "",
    "docs/matching-notes/src/ai/ai_001.cpp.md": "# Matching notes: src/ai/ai_001.cpp\n",
    "docs/a.md": "The class `C_vt_003AC044` (flow/C_vt_003AC044.cpp:12), render_004 at 0x41000, frontend/render/render_004.cpp,\n"
                 "build/x/obj/ai__ai_001.obj, harness/ai/b.ai_001_src.cpp, game_001/net_001, C_vt_003AC0AA::Go,\n\n\n\nrender_004 alone\n",
    "docs/research/batches/x.md": "ai_001\n",
    "tools/t.py": 'x = {"src/net/net_001.cpp": 1, "C_vt_003AC044.drv.cpp": 2, "C_vt_003AC044": 3}\n',
}


def plan(files=FILES, rows=ROWS):
    return R.Plan("", [R.Row(a, b) for a, b in rows], files, files.__getitem__)


class Moves(unittest.TestCase):
    def test_everything_of_a_row_moves(self):
        m = plan().moves
        self.assertEqual(m["src/ai/ai_001.cpp"], "src/race/replaycamera.cpp")
        self.assertEqual(m["harness/ai/ai_001.x.cpp"], "harness/race/replaycamera.x.cpp")
        self.assertEqual(m["harness/ai/b.ai_001_src.cpp"], "harness/ai/b.replaycamera_src.cpp")
        self.assertEqual(m["docs/matching-notes/src/ai/ai_001.cpp.md"], "docs/matching-notes/src/race/replaycamera.cpp.md")
        self.assertEqual(m["src/net/net_001.inc"], "src/frontend/render/metersprite.inc")
        self.assertNotIn("src/ai/b.cpp", m)

    def test_collisions_are_errors(self):
        self.assertTrue(plan(rows=[("src/ai/ai_001", "src/ai/b")]).errors)
        self.assertTrue(plan(rows=[("src/ai/ai_001", "src/ai/x"), ("src/net/net_001", "src/ai/x")]).errors)
        self.assertTrue(plan(rows=[("src/ai/ai_009", "src/ai/x")]).errors)
        self.assertFalse(plan().errors)

    def test_stand_ins_of_one_new_name_get_the_folder(self):
        f = dict(FILES)
        f["harness/ai/b.C_vt_003AC044_src.cpp"] = f["harness/ai/b.C_vt_003AC0AA_src.cpp"] = ""
        m = plan(f).moves
        self.assertEqual(m["harness/ai/b.C_vt_003AC044_src.cpp"], "harness/ai/b.flow_carselect_src.cpp")
        self.assertEqual(m["harness/ai/b.C_vt_003AC0AA_src.cpp"], "harness/ai/b.screens_carselect_src.cpp")

    def test_a_changed_order_of_stand_ins_is_told(self):
        o = plan().harness_orders()
        self.assertEqual([x[0] for x in o], ["src/ai/b.cpp"])
        self.assertEqual(o[0][2], ["harness/ai/b.b_src.cpp", "harness/ai/b.m.cpp", "harness/ai/b.ai_001_src.cpp"])

    def test_link_order(self):
        p = plan()
        self.assertEqual(len(p.link_orders(lambda s: [], {})), 1)   # no file has an address: one run in the order of the paths
        # with addresses nothing changes
        va = {s: [i] for i, s in enumerate(p.files)}
        self.assertEqual(p.link_orders(va.__getitem__, {}), [])


class Text(unittest.TestCase):
    def setUp(self):
        self.p = plan()
        self.e = self.p.edits()

    def test_include_and_class(self):
        t = self.e["src/flow/C_vt_003AC044.cpp"]
        self.assertIn('#include "screens/carselect.h"', t)
        self.assertIn("// the screen", t)
        self.assertIn("C_vt_003AC044::Go", t)                       # the class keeps its name

    def test_include_of_a_file_that_goes_deeper(self):
        t = self.e["harness/net/net_001.drv.cpp"]
        self.assertEqual(t, '#include "../../../src/frontend/render/metersprite.cpp"\n#include "../../race/replaycamera.x.cpp"\n')
        t = self.e["harness/ai/ai_001.x.cpp"]
        self.assertEqual(t, '#include "../ai/b.b_src.cpp"\n#include "../../src/race/replaycamera.cpp"\n')
        self.assertEqual(self.e["src/net/net_001.cpp"], '#include "metersprite.inc"\n')

    def test_guard(self):
        t = self.e["include/screens/C_vt_003AC0AA.h"]
        self.assertTrue(t.startswith("#ifndef SCREENS_CARSELECT_H\n#define SCREENS_CARSELECT_H\nclass C_vt_003AC0AA;"))

    def test_guard_of_another_file(self):
        self.assertEqual(self.e["src/ai/b.cpp"], "#ifndef SCREENS_CARSELECT_H\n#endif\n")

    def test_comments(self):
        t = self.e["src/screens/C_vt_003AC0AA.cpp"]
        self.assertIn("see flow/carselect.cpp", t)                   # two files are called carselect
        self.assertIn("render_004", t)                              # two files: not decided
        self.assertTrue(any("src/screens/C_vt_003AC0AA.cpp:1" in x for x in self.p.unclear))
        self.assertNotIn("src/ai/ai_001.cpp", self.e)               # an identifier in code
        self.assertTrue(self.p.notes)

    def test_docs(self):
        t = self.e["docs/a.md"]
        for x in ("class `C_vt_003AC044` (flow/carselect.cpp:12)", "render/skydome at 0x41000", "frontend/render/textsprites.cpp",
                  "obj/race__replaycamera.obj", "harness/ai/b.replaycamera_src.cpp", "game_001/render/metersprite", "C_vt_003AC0AA::Go",
                  "render_004 alone"):
            self.assertIn(x, t)
        self.assertNotIn("docs/research/batches/x.md", self.e)
        self.assertEqual(self.e["tools/t.py"], 'x = {"src/frontend/render/metersprite.cpp": 1, "carselect.drv.cpp": 2, "C_vt_003AC044": 3}\n')


class Apply(unittest.TestCase):
    def test_on_disk(self):
        with tempfile.TemporaryDirectory() as d:
            for f, t in FILES.items():
                os.makedirs(os.path.dirname(os.path.join(d, f)), exist_ok=True)
                with open(os.path.join(d, f), "w", newline="") as h:
                    h.write(t)
            rows = [R.Row(a, b) for a, b in ROWS]
            p = R.Plan(d, rows)
            p.apply(p.edits())
            self.assertTrue(os.path.exists(os.path.join(d, "src/race/replaycamera.cpp")))
            self.assertFalse(os.path.exists(os.path.join(d, "src/ai/ai_001.cpp")))
            left = {(f, n) for f, n, _t in R.left(d, rows)}
            self.assertEqual(left, {("src/race/replaycamera.cpp", 1), ("src/screens/carselect.cpp", 1), ("docs/a.md", 6)})


if __name__ == "__main__":
    unittest.main()
