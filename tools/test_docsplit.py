"""Tests for tools/docsplit.py on a small synthetic doc (python tools/test_docsplit.py)."""
import contextlib
import io
import os
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(__file__))
import docsplit  # noqa: E402

PREAMBLE = "# Title\n\nPreamble text.\n\n"


def make_doc(n=12, body=400):
    secs = []
    for i in range(1, n + 1):
        name = "Early notes" if i == 1 else f"esc{i * 10}: rule {i} | with a pipe (2026-10-{i:02d})"
        fence = "```\n## not a heading (inside a fence)\n```\n" if i == 3 else ""
        secs.append(f"## {name}\n\n{fence}{'x' * body}\n\n")
    return PREAMBLE + "".join(secs), secs


class DocSplitTest(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.mkdtemp(prefix="docsplit_test_")
        self.doc = os.path.join(self.dir, "notes.md")
        self.orig = os.path.join(self.dir, "orig.md")
        self.text, self.secs = make_doc()
        for p in (self.doc, self.orig):
            docsplit.write(p, self.text)

    def tearDown(self):
        shutil.rmtree(self.dir, ignore_errors=True)

    def run_split(self, *extra):
        # sections are ~420 bytes: target ~1.2 KB per part, keep ~1 KB current, split above 2 KB
        with contextlib.redirect_stdout(io.StringIO()):
            return docsplit.main(["--doc", self.doc, "--target-kb", "1.2", "--keep-kb", "1", "--max-current-kb", "2",
                                  *extra])

    def test_parse_roundtrip_and_fence(self):
        pre, secs = docsplit.parse_sections(self.text)
        self.assertEqual(pre, PREAMBLE)
        self.assertEqual(len(secs), 12)  # the fenced `## ` line is body text
        self.assertEqual(pre + "".join(secs), self.text)

    def test_dry_run_writes_nothing(self):
        self.assertEqual(self.run_split("--dry-run"), 0)
        self.assertFalse(os.path.exists(docsplit.part_path(self.doc, 1)))
        self.assertEqual(docsplit.read(self.doc), self.text)

    def test_split_and_check(self):
        self.assertEqual(self.run_split(), 0)
        self.assertTrue(os.path.exists(docsplit.part_path(self.doc, 1)))
        self.assertTrue(os.path.exists(docsplit.part_path(self.doc, 2)))
        main = docsplit.read(self.doc)
        self.assertTrue(main.startswith(PREAMBLE + docsplit.INDEX_BEGIN))
        self.assertTrue(main.endswith(self.secs[-1]))  # newest section stays at the end of the main file
        self.assertIn("rule 5 \\| with a pipe", main)  # every heading in the index, pipes escaped
        probs, files, added = docsplit.check(self.doc, self.orig)
        self.assertEqual(probs, [])
        self.assertEqual(added, [])
        self.assertEqual(sum(len(s) for _, s in files), 12)
        # parts concatenated in order give the original sections back exactly
        self.assertEqual([s for _, secs in files for s in secs], self.secs)

    def test_rerun_is_stable_and_indexes_new_sections(self):
        self.run_split()
        p1 = docsplit.read(docsplit.part_path(self.doc, 1))
        with open(self.doc, "a", encoding="utf-8", newline="") as f:
            f.write("## esc999: appended later\n\nnew\n\n")
        probs, _, _ = docsplit.check(self.doc)
        self.assertTrue(any("index out of date" in p for p in probs))
        self.assertEqual(self.run_split(), 0)
        probs, _, added = docsplit.check(self.doc, self.orig)
        self.assertEqual(probs, [])
        self.assertEqual(added, ["esc999: appended later"])
        self.assertEqual(docsplit.read(docsplit.part_path(self.doc, 1)), p1)

    def test_rollover_archives_into_a_new_part(self):
        self.run_split()
        nparts = sum(1 for n in range(1, 20) if os.path.exists(docsplit.part_path(self.doc, n)))
        with open(self.doc, "a", encoding="utf-8", newline="") as f:
            for i in range(6):
                f.write(f"## esc{2000 + i}: more\n\n{'y' * 400}\n\n")
        self.assertEqual(self.run_split(), 0)
        n2 = sum(1 for n in range(1, 20) if os.path.exists(docsplit.part_path(self.doc, n)))
        self.assertGreater(n2, nparts)
        probs, _, added = docsplit.check(self.doc, self.orig)
        self.assertEqual(probs, [])
        self.assertEqual(len(added), 6)

    def test_rewrite_headers_keeps_sections(self):
        self.run_split()
        p = docsplit.part_path(self.doc, 1)
        t = docsplit.read(p)
        docsplit.write(p, t.replace("(archive)", "(old header)", 1))
        self.assertEqual(self.run_split("--rewrite-headers"), 0)
        self.assertEqual(docsplit.read(p), t)
        self.assertEqual(docsplit.check(self.doc, self.orig)[0], [])

    def test_check_catches_a_changed_section(self):
        self.run_split()
        p = docsplit.part_path(self.doc, 1)
        t = docsplit.read(p)
        docsplit.write(p, t.replace("xxxx", "xxxy", 1))
        probs, _, _ = docsplit.check(self.doc, self.orig)
        self.assertTrue(any("found 0 times" in q for q in probs))


if __name__ == "__main__":
    unittest.main()
