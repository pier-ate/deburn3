"""Tests for tools/earaw.py: python tools/test_earaw.py

Needs orig/default.xbe and the harness builds of src/eaonline (python tools/progress.py eaonline --no-map); without them
the tests are skipped. Every planted change is made in memory only.
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import earaw  # noqa: E402
import repo_paths  # noqa: E402


def ready():
    if not os.path.exists(repo_paths.orig("default.xbe")):
        return False
    for f in earaw.sources():
        tu = os.path.basename(f)[:-4]
        if not os.path.isdir(os.path.join(earaw.ROOT, "build", "harness", "src__eaonline__" + tu)):
            return False
    return True


@unittest.skipUnless(ready(), "no XBE or no harness builds of src/eaonline")
class Raw(unittest.TestCase):
    def rows(self, filters=(), **kw):
        out = []
        c, bad = earaw.run(filters, emit=out.append, **kw)
        return c, bad, out

    def test_every_function_is_the_games(self):
        c, bad, out = self.rows()
        self.assertEqual((bad, out[:3]), (0, []))
        self.assertEqual(earaw.aliases(c.where)[0], {})

    def test_planted_changes_are_reported(self):
        for tu in ("cryptmd5", "tagfield"):
            _, bad, _ = self.rows([tu], plant=True)
            self.assertGreater(bad, 0, tu)

    def test_one_changed_byte(self):
        f = next(p for p in earaw.sources() if p.endswith("cryptmd5.cpp"))
        rows = sorted(earaw.annotations(f))
        ob, _ = earaw.harness_object("cryptmd5", rows)
        va, name = rows[0]
        img = earaw.Image()
        self.assertEqual(earaw.Compare(img).function("cryptmd5", ob, va, name, {}), [])
        off = ob.sec[ob.find(name)[1] - 1][4]                    # the first byte of the function's section in the file
        ob.b = ob.b[:off] + bytes([ob.b[off] ^ 1]) + ob.b[off + 1:]
        self.assertEqual(len(earaw.Compare(img).function("cryptmd5", ob, va, name, {})), 1)


if __name__ == "__main__":
    unittest.main()
