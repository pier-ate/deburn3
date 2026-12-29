"""Tests of the recorded reviews in tools/qualitymap.py (python tools/test_reviews.py)."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import qualitymap as q  # noqa: E402

PATH, TEXT = "src/x/engine.cpp", "int Speed()\n{\n    return 3;\n}\n"
WHY = "Followed the speed from the pad to the gearbox in engine.cpp and its two callers; the names agree with what they hold."


def review(text=TEXT, evidence=WHY, path=PATH):
    return {"sha256": q.fingerprint(text, q.flags(path, text)), "evidence": evidence}


class Reviews(unittest.TestCase):
    def take(self, new, text=TEXT, old=None):
        return q.record(new, old or {}, lambda p: text if p == PATH else None)

    def state(self, reviews, text):
        return q.review_state(reviews, PATH, text, q.flags(PATH, text))

    def test_recorded(self):
        reviews, refused = self.take({PATH: review()})
        self.assertEqual(refused, [])
        self.assertEqual(self.state(reviews, TEXT), "reviewed")

    def test_open_findings_are_not_reviewed(self):
        text = "int Speed(CCar *car)\n{\n    return car->m_4C;\n}\n"
        reviews, refused = self.take({PATH: review(text)}, text=text)
        self.assertEqual(refused, [])
        self.assertEqual(self.state(reviews, text), "open")

    def test_none(self):
        self.assertEqual(self.state({}, TEXT), "")

    def test_any_change_ends_it(self):
        reviews, _ = self.take({PATH: review()})
        self.assertEqual(self.state(reviews, TEXT.replace("3", "4")), "changed")
        self.assertEqual(self.state(reviews, "// a comment\n" + TEXT), "changed")

    def test_a_new_finding_ends_it(self):
        """a better check may find something in a file that has not changed"""
        self.assertNotEqual(q.fingerprint(TEXT, {"names": []}), q.fingerprint(TEXT, {"names": [1]}))

    def test_file_changed_while_it_was_read(self):
        reviews, refused = self.take({PATH: review()}, text=TEXT + "\n")
        self.assertEqual((reviews, len(refused)), ({}, 1))

    def test_empty_words(self):
        self.assertEqual(len(self.take({PATH: review(evidence="Looks good.")})[1]), 1)

    def test_unknown_file(self):
        self.assertEqual(len(self.take({"src/x/gone.cpp": review()})[1]), 1)

    def test_others_stay(self):
        old = {"src/a.cpp": {"sha256": "0", "evidence": WHY}}
        self.assertEqual(sorted(self.take({PATH: review()}, old=old)[0]), ["src/a.cpp", PATH])


if __name__ == "__main__":
    unittest.main()
