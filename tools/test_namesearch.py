"""Unit tests for tools/namesearch.py (esc670), no compiler needed: python tools/test_namesearch.py"""
import itertools
import os
import random
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import namesearch as N  # noqa: E402

SRC = """#include "core/defs.h"
static inline int Helper(int a) { return a + 1; }

// FUNCTION: 0x00001000 First
int First(int a)
{
    return Helper(a);
}

static int g_between = 3;

// FUNCTION: 0x00002000 (NONMATCHING note) Second
// a comment
void Second(CSlot *slot)
{
    CVec4 cx, cy;   // columns
    CVec4 lo, hi, mid;
    int n = First(2);
    cx.x = slot->x;       // slot->x and .x are members, not the local x
    lo.v = Mul(cx.v, n);
    hi.v = Mul(cy.v, n);
    CVec4 r = Min(hi, lo);
    Store(&mid, r);
}

// FUNCTION: 0x00003000 Third
void Third()
{
    g_between = 0;
}
"""


class Cut(unittest.TestCase):
    def test_span_and_name(self):
        sp = N.func_span(SRC, 0x2000)
        self.assertTrue(SRC[sp[0]:].startswith("// FUNCTION: 0x00002000"))
        self.assertEqual(SRC[sp[1]], "{")
        self.assertTrue(SRC[:sp[2]].rstrip().endswith("}"))
        self.assertEqual(N.func_name(SRC, sp), "Second")
        self.assertIsNone(N.func_span(SRC, 0x9999))

    def test_cut_keeps_callees_and_globals(self):
        text, kept, dropped = N.cut_tu(SRC, 0x2000)
        self.assertEqual(kept, [0x1000, 0x2000])       # Second names First
        self.assertEqual(dropped, [0x3000])
        self.assertIn("g_between = 3", text)           # text between functions stays
        self.assertNotIn("0x00003000", text)           # annotation and body gone
        self.assertNotIn("g_between = 0", text)
        text, kept, dropped = N.cut_tu(SRC, 0x3000)
        self.assertEqual(kept, [0x3000])
        self.assertIn("static inline int Helper", text)


class Locals(unittest.TestCase):
    def body(self):
        sp = N.func_span(SRC, 0x2000)
        return SRC[sp[1]:sp[2]]

    def test_pick(self):
        # hi, lo, r are passed bare; mid has its address taken; cx/cy only have members read; n is scalar
        self.assertEqual(sorted(N.pick_locals(self.body())), ["hi", "lo", "mid", "r"])

    def test_groups(self):
        g = [x[3] for x in N.decl_groups(self.body(), {"lo", "hi", "mid"})]
        self.assertEqual(g, [["lo", "hi", "mid"]])

    def test_render(self):
        sp = N.func_span(SRC, 0x2000)
        out = N.render(SRC, (sp[1], sp[2]), {"lo": "x", "hi": "zb", "mid": "mid"}, [["mid", "hi", "lo"]])
        self.assertIn("    CVec4 mid, zb, x;", out)
        self.assertIn("x.v = Mul(cx.v, n);", out)
        self.assertIn("CVec4 r = Min(zb, x);", out)
        self.assertIn("cx.x = slot->x;", out)          # member names untouched
        self.assertIn("CVec4 cx, cy;   // columns", out)
        self.assertIn("int First(int a)", out)         # outside the region: untouched
        self.assertEqual(N.render(SRC, (sp[1], sp[2]), {"lo": "lo"}, [["lo", "hi", "mid"]]), SRC)


class Solve(unittest.TestCase):
    def simulate(self, names, rho, want, assign):
        """Slot map of a build: local i carries assign[i]; a name sits on slot rho[name]; local i belongs on
        game slot want[i]. Unsearched slots (0x0, 0x100) agree."""
        pi = {0x0: 0x0, 0x100: 0x100}
        for i, nm in enumerate(assign):
            pi[rho[nm]] = want[i]
        return pi

    def test_candidates_contain_the_solution(self):
        rng = random.Random(7)
        for K in (2, 3, 6, 9):
            for _ in range(20):
                names = ["n%d" % i for i in range(K)]
                slots = [0x20 + 0x10 * i for i in range(K)]
                rho = dict(zip(names, rng.sample(slots, K)))
                want = rng.sample(slots, K)
                pi0 = self.simulate(names, rho, want, names)
                pi1 = self.simulate(names, rho, want, names[1:] + names[:1])
                cands = N.solve_candidates(names, pi0, pi1)
                self.assertTrue(cands)
                self.assertLessEqual(len(cands), K + 2)
                good = [c for c in cands if all(rho[c[i]] == want[i] for i in range(K))]
                self.assertEqual(len(good), 1, (K, cands))

    def test_inconsistent_maps(self):
        self.assertEqual(N.solve_candidates(["a", "b"], {0x20: 0x30, 0x30: 0x30}, {0x20: 0x30, 0x30: 0x30}), [])

    def test_slot_map(self):
        orig = [("movaps", "xmmword ptr [esp + 0x40], xmm2"), ("lea", "edx, [esp + 0x44]"),
                ("movaps", "xmmword ptr [esp + 0x50], xmm3"), ("mov", "eax, dword ptr [esp + 8]")]
        ours = [("movaps", "xmmword ptr [esp + 0x30], xmm2"), ("lea", "edx, [esp + 0x34]"),
                ("movaps", "xmmword ptr [esp + 0x70], xmm3"), ("mov", "eax, dword ptr [esp + 8]")]
        self.assertEqual(N.slot_map(orig, ours, 16), {0x30: 0x40, 0x70: 0x50, 0x0: 0x0})
        # a row whose other operands differ does not vote
        ours[2] = ("movaps", "xmmword ptr [esp + 0x70], xmm5")
        self.assertNotIn(0x70, N.slot_map(orig, ours, 16))


class Names(unittest.TestCase):
    def test_random_names_are_identifiers(self):
        rng = random.Random(1)
        for _ in range(500):
            n = N.random_name("lo", rng)
            self.assertRegex(n, r"^[A-Za-z_]\w*$")
        self.assertFalse(N.valid("for", set()))
        self.assertFalse(N.valid("a", {"a"}))
        self.assertTrue(N.valid("zb", {"a"}))


if __name__ == "__main__":
    unittest.main()
