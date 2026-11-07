"""Tests for driftnotes.py's note parsing (esc360). Cases are real notes (shortened) that the first version
(build/driftnotes.py, min over every number) misread.

python tools/test_driftnotes.py
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import driftnotes as D  # noqa: E402


def best(note, va=0x10000):
    r = D.noted_best(note, va)
    return r and r[0]


class NoteOf(unittest.TestCase):
    def test_parenthetical_only(self):   # 0x175B10: `0 -> 1 -> 2 -> 4` in the description is not a score
        lines = ["// FUNCTION: 0x00175b10 ?UpdateTarget@CAIPlanner@@QAEXXZ (NONMATCHING draft; not tuned)",
                 "// advances the lane-change state m_1f8 (0 -> 1 -> 2 -> 4) when the car passes"]
        self.assertEqual(D.note_of(lines, 0), "(NONMATCHING draft; not tuned)")
        self.assertIsNone(D.noted_best(D.note_of(lines, 0), 0x175B10))

    def test_continuation_until_balanced(self):
        lines = ["// FUNCTION: 0x00016ef0 (NONMATCHING esc91: first part",
                 "// best score 28; more)",
                 "// Description 5 -> 1."]
        self.assertEqual(best(D.note_of(lines, 0)), 28)


class Events(unittest.TestCase):
    def test_diff_lines_are_not_scores(self):   # 0xD0890, 0x1434E0
        self.assertIsNone(D.noted_best("(NONMATCHING p590: gives `and esp,-16` (diff lines 317 -> 309, this)", 1))
        self.assertIsNone(D.noted_best("(NONMATCHING tried: cfg temp (3401 -> 3372 diff lines))", 1))

    def test_other_function_address(self):   # 0x15F10's score inside another function's note
        self.assertEqual(best("(NONMATCHING best score 496; esc339: escaped, 0x15F10 559 -> 557)", 0x165F0), 496)
        self.assertEqual(best("(NONMATCHING esc345 70 -> 42; the out-of-line Func_166DA0 costs it 31 -> 54)",
                              0x1664E0), 42)

    def test_own_address_counts(self):
        self.assertEqual(best("(NONMATCHING esc350: 0x114730 192 -> 159)", 0x114730), 159)

    def test_unlanded_variant(self):   # 0x96520: measured under a /D define, never landed
        note = ("(NONMATCHING; esc347: the default build's score (467) is the stand-in; esc194, measured with "
                "/DXBL_POLLAUTH_DRAFT (the driver drops its stand-in; Slot0 is 25 there): 244 -> 85: helper)")
        self.assertIsNone(D.noted_best(note, 0x96520))
        self.assertIsNone(D.noted_best("(NONMATCHING racers[i].pos instead: 213 -> 219 (worse))", 1))

    def test_latest_by_esc_tag_not_minimum(self):   # 0x53A10: the newest note was prepended
        note = "(NONMATCHING esc344 68 -> 10: a `bool on` local; esc228: tried x, y; best score 68)"
        self.assertEqual(best(note, 0x53A10), 10)

    def test_latest_by_position_without_tags(self):   # 0x509B0
        note = "(NONMATCHING best score 7. Driver now aligned; esc123 (score 15) also tried; esc156: unchanged at 15)"
        self.assertEqual(best(note, 0x509B0), 15)

    def test_best_with_variant_skipped(self):   # 0x340E0: 0 only with a reverted header change
        self.assertIsNone(D.noted_best("(NONMATCHING best score 0 with header change, 19 without)", 0x340E0))

    def test_probe_is_unlanded(self):   # 0x12CEF0 (esc646): a probe's score inside the note is not the function's
        note = ("(NONMATCHING esc545 168 -> 111: `float ey` read once; The probe below is selective in the game: "
                "EdgeAnchor 0x12D460 keeps m_model in EDI across PartAnchor (probe: 26 -> 40), so PartAnchor is opaque)")
        self.assertEqual(best(note, 0x12CEF0), 111)

    def test_chain_final_value_and_match(self):
        self.assertEqual(best("(NONMATCHING esc300 60 -> 51 -> 43)"), 43)
        self.assertEqual(best("(NONMATCHING esc300 12 -> MATCH in the harness; esc301 MATCH -> 4)"), 4)

    def test_clause_ignores_nested_semicolon(self):
        note = "(NONMATCHING a (x; y) 30 -> 20; later)"
        self.assertEqual(D.clause_of(note, note.index("30"), note.index("20") + 2), "NONMATCHING a (x; y) 30 -> 20")


if __name__ == "__main__":
    unittest.main()
