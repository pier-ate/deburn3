"""Tests for tools/fullbuild.py and finallink.py's --steers that need no link (python tools/test_fullbuild.py)."""
import json
import os
import re
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import finallink  # noqa: E402
import fullbuild  # noqa: E402
import linkpad  # noqa: E402


class Pads(unittest.TestCase):
    def test_proven(self):
        self.assertEqual(fullbuild.tie_pads("setting 1: x\nPROVEN by the relink: 33@app/feloadtask,49@game/eventrecords\n"),
                         "33@app/feloadtask,49@game/eventrecords")
        self.assertEqual(fullbuild.tie_pads("not it: 0x1\nPROVEN by the relink: none\n"), "")

    def test_none_proven(self):
        self.assertIsNone(fullbuild.tie_pads("every tie holds in the snapshot as it stands\n"))


class Sources(unittest.TestCase):
    def test_port_tools_unused(self):
        """state() leaves tools/port* out: no tool that the build runs may import one, directly or through another, or start it by name"""
        folder = os.path.dirname(os.path.abspath(__file__))
        with open(os.path.join(folder, "fullbuild.py"), encoding="utf-8") as f:
            todo = ["fullbuild"] + re.findall(r'"(\w+)\.py"', f.read())
        self.assertLessEqual({"ltcgfull", "finallink", "tiepads", "finaldiff", "imagestatus"}, set(todo))
        seen = set()
        while todo:
            name = todo.pop()
            path = os.path.join(folder, name + ".py")
            if name in seen or not os.path.exists(path):
                continue
            seen.add(name)
            self.assertFalse(name.startswith("port"), name)
            with open(path, encoding="utf-8") as f:
                text = f.read()
            for names in re.findall(r"^\s*import ([\w., ]+)", text, re.M):
                todo += [n.split(" as ")[0].strip() for n in names.split(",")]
            todo += re.findall(r"^\s*from (\w+) import", text, re.M) + re.findall(r"""["'](?:tools/)?(\w+)\.py["']""", text)
        self.assertGreater(len(seen), 15)


class Steers(unittest.TestCase):
    def test_missing_file(self):
        self.assertEqual(finallink.read_steers(None), {})
        self.assertEqual(finallink.read_steers("no/such/file.json"), {})

    def test_saved_reads_back(self):
        found = dict(late={"_a": "lib"}, bad=[], folded=[("_f", "_g")], icf={".text": [(6, 1)]}, pad=0)
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, "s.json")
            with open(p, "w") as f:
                f.write(fullbuild.saved(found, "3@x"))
            got = finallink.read_steers(p)
        self.assertEqual((got["late"], got["folded"], got["icf"], got["tie_pads"]), ({"_a": "lib"}, [["_f", "_g"]], {".text": [[6, 1]]}, "3@x"))

    def test_order(self):
        """second names directly behind their function; those of a function that is gone are left out"""
        self.assertEqual(finallink.order_with_twins(["a", "b", "c"], [("b", "b2"), ("b", "b3"), ("gone", "x")]), ["a", "b", "b2", "b3", "c"])

    def test_config(self):
        """the file in config/ is complete and its pads can be read"""
        with open(fullbuild.STEERS, encoding="utf-8") as f:
            s = json.load(f)
        self.assertLessEqual({"icf", "tie_pads"}, set(s))
        linkpad.parse(s["tie_pads"])


if __name__ == "__main__":
    unittest.main()
