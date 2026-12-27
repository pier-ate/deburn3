"""Tests of tools/rwphases.py. Run: python tools/test_rwphases.py  (the last class needs the XDK and orig/default.xbe, about 10 s)"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opsort  # noqa: E402
import repo_paths  # noqa: E402
import rwphases as P  # noqa: E402
import rwtrace as T  # noqa: E402


class Text(unittest.TestCase):
    def test_calls(self):
        at = [c.split(":")[0] for c in P.CALLS]
        self.assertEqual(len(at), len(set(at)))
        self.assertLessEqual({c.split(":")[1] for c in P.CALLS}, {"ebx", "esi", "edi"})

    def test_changes(self):
        log = [("a", [(1, "x"), (2, "y")]), ("b", [(1, "x"), (3, "z")]), ("c", [(9, "x"), (8, "z")])]     # b moves the tuples, no text
        self.assertEqual(P.changes(log), [("a", ["..", " x", "-y", "+z"])])
        self.assertEqual(P.changes(log, ["b"]), [])


@unittest.skipUnless(os.path.exists(repo_paths.orig("default.xbe")), "no XBE")
class Compiler(unittest.TestCase):
    def test_listener(self):
        """0x1F73C0: the code comes in as many products as the source has, and the pointer check of opsort is put back"""
        keep = opsort.ptr
        job = T.Job("audio/core/rwalistener.c", "0x1F73C0")
        self.addCleanup(job.close)
        log = P.passes(job)
        self.assertIs(opsort.ptr, keep)
        self.assertGreater(len(log), 40)
        self.assertEqual(log[0][0], "1076056a")
        self.assertTrue(all(rows for _n, rows in log))
        self.assertTrue(P.changes(log))
        self.assertTrue(job.result()[0]["ok"])                      # looking changes nothing


if __name__ == "__main__":
    unittest.main(warnings="ignore")
