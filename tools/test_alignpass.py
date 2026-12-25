"""Tests of alignpass.py's model of the stack-alignment pass (no compiler needed): python tools/test_alignpass.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import alignpass as ap  # noqa: E402


def node(name, edges=(), own=False, s20=0, s69=0):
    """edges: (callee, call sites)"""
    return [name, s20, s69 | (ap.OWN if own else 0), 0, 0, [[c, n, 0] for c, n in edges]]


def kinds(nodes, roots):
    w = ap.weights(nodes)
    return w, [ap.kind(f) for f in ap.flags({"nodes": nodes, "roots": roots}, w)]


class Weights(unittest.TestCase):
    def test_own_object(self):
        self.assertEqual(ap.weights([node("with", own=True), node("without")]), [2, 0])

    def test_call_sites_count(self):
        self.assertEqual(ap.weights([node("caller", [(1, 3)]), node("leaf", own=True)]), [5, 2])

    def test_held_at_seven(self):
        self.assertEqual(ap.weights([node("caller", [(1, 40)], own=True), node("leaf", own=True)]), [7, 2])

    def test_callee_that_the_outside_reaches_is_left_out(self):
        self.assertEqual(ap.weights([node("caller", [(1, 3)]), node("exported", own=True, s20=0x2000)]), [0, 2])

    def test_override(self):
        self.assertEqual(ap.weights([node("caller", [(1, 3)]), node("leaf", own=True)], {1: False}), [0, 0])


class Flags(unittest.TestCase):
    def test_provider_and_its_callee(self):
        w, k = kinds([node("root", [(1, 1)]), node("p", [(2, 3)], own=True), node("c", own=True)], [0])
        self.assertEqual((w, k), ([6, 7, 2], ["-", "provider", "entry"]))

    def test_two_weighted_callees_make_a_provider(self):
        n = [node("root", [(1, 1)]), node("p", [(2, 3), (3, 1)]), node("c", own=True), node("d", own=True)]
        self.assertEqual(kinds(n, [0])[1], ["-", "provider", "entry", "entry"])

    def test_one_weighted_callee_does_not(self):
        n = [node("root", [(1, 1)]), node("p", [(2, 9)]), node("c", own=True)]
        self.assertEqual(kinds(n, [0]), ([6, 7, 2], ["-", "-", "-"]))

    def test_entry_that_calls_an_entry_pads(self):
        n = [node("root", [(1, 1)]), node("p", [(2, 3)], own=True), node("c", [(3, 1)], own=True), node("d", own=True)]
        self.assertEqual(kinds(n, [0])[1], ["-", "provider", "entry+pad", "entry"])

    def test_no_realign(self):
        n = [node("root", [(1, 1)]), node("p", [(2, 3)], own=True, s20=0x1000), node("c", own=True)]
        self.assertEqual(kinds(n, [0])[1], ["-", "-", "-"])

    def test_provider_reached_from_an_aligned_caller_too(self):
        """0xAA2F0: both flags are set, the frame is the aligned entry's"""
        n = [node("root", [(1, 1)]), node("p", [(2, 3)], own=True), node("c", own=True), node("q", [(1, 1)], own=True), node("root2", [(3, 1)])]
        w = ap.weights(n)
        f = ap.flags({"nodes": n, "roots": [0, 4]}, w)
        self.assertTrue(f[1] & ap.PROVIDER and f[1] & ap.ENTRY)
        self.assertEqual(ap.kind(f[1]), "entry+pad")

    def test_the_model_agrees_with_the_compiler(self):
        """on the newest dumped graph, if there is one"""
        try:
            g = ap.load(ap.newest())
        except (SystemExit, OSError, ValueError, TypeError):
            self.skipTest("no dumped graph (alignpass.py --dump LINKDIR)")
        w = ap.weights(g["nodes"])
        f = ap.flags(g, w)
        self.assertEqual([n[0] for n, a in zip(g["nodes"], w) if n[3] != a], [])
        mask = ap.PROVIDER | ap.PADS | ap.ENTRY
        self.assertEqual([n[0] for n, a in zip(g["nodes"], f) if (n[4] ^ a) & mask], [])


if __name__ == "__main__":
    unittest.main()
