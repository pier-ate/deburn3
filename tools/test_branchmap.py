"""Tests for tools/branchmap.py (k1x). Run: python tools/test_branchmap.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import branchmap  # noqa: E402


class I:
    def __init__(self, address, text):
        self.address = address
        self.mnemonic, _, self.op_str = text.partition(' ')


def L(base, *lines):
    """A listing with one address per line; `@n` in a branch is line n."""
    out = []
    for k, s in enumerate(lines):
        head, _, n = s.partition(' @')
        out.append(I(base + k, s if not n else '%s 0x%x' % (head, base + int(n))))
    return out


GAME = ('mov esi, ecx', 'cmp dword ptr [esi + 4], 0', 'je @9', 'mov eax, dword ptr [esi + 8]', 'test eax, eax', 'jbe @7',
        'inc dword ptr [eax]', 'add esi, 0x10', 'dec dword ptr [esi + 0x20]', 'xor eax, eax', 'pop esi', 'ret')
G, U = 0x20000, 0x10001000


def edit(**k):
    r = list(GAME)
    for n, s in k.items():
        r[int(n[1:])] = s
    return r


def run(ours, slack=0):
    return branchmap.compare(L(G, *GAME), L(U, *ours), slack=slack)[1]


class BranchMap(unittest.TestCase):
    def test_equal(self):
        self.assertEqual(run(GAME), [])

    def test_registers_do_not_matter(self):
        self.assertEqual(run(edit(l0='mov edi, ecx', l1='cmp dword ptr [edi + 4], 0')), [])

    def test_target(self):
        # the j1x case: the game's je leaves the loop, ours only skips the statement
        self.assertEqual(run(edit(l2='je @7')), [('TARGET', G + 2, 'je', 'je', G + 9, G + 7)])
        self.assertEqual(run(edit(l2='je @7'), slack=2), [])

    def test_shifted_target_is_fine(self):
        ours = ['mov esi, ecx', 'nop'] + [s.replace('@9', '@10').replace('@7', '@8') for s in GAME[1:]]
        self.assertEqual(run(ours), [])

    def test_condition(self):
        self.assertEqual(run(edit(l5='jb @7')), [('COND:STRICT', G + 5, 'jbe', 'jb', G + 7, G + 7)])
        self.assertEqual(run(edit(l2='jne @9')), [('COND:INVERTED', G + 2, 'je', 'jne', G + 9, G + 9)])
        self.assertEqual(branchmap.cond_class('ja', 'jb'), 'SWAP')
        self.assertEqual(branchmap.cond_class('jl', 'jb'), 'SIGN')

    def test_lack_and_extra(self):
        ours = [s.replace('@9', '@7').replace('@7', '@7') for s in GAME[:4] + GAME[6:]]
        rows = run(ours)
        self.assertEqual([r for r in rows if r[0] == 'LACK'], [('LACK', G + 5, 'jbe', '', G + 7, 0)])
        back = branchmap.compare(L(G, *ours), L(U, *GAME), slack=0)[1]
        self.assertEqual([(r[0], r[3]) for r in back if r[0] == 'EXTRA'], [('EXTRA', 'jbe')])

    def test_tail_copy_and_jump_chain(self):
        tail = ('xor eax, eax', 'pop esi', 'pop edi', 'ret')
        game = L(G, 'test eax, eax', 'je @7', 'inc ebx', *(tail + tail))
        ours = L(U, 'test eax, eax', 'je @3', 'inc ebx', *(tail + tail))
        self.assertEqual(branchmap.compare(game, ours, slack=0)[1], [])
        g = L(G, 'test eax, eax', 'je @3', 'inc ebx', 'jmp @5', 'dec ebx', 'ret')
        u = L(U, 'test eax, eax', 'je @5', 'inc ebx', 'jmp @5', 'dec ebx', 'ret')
        self.assertEqual(branchmap.compare(g, u, slack=0)[1], [])

    def test_harness_match_proves_targets(self):
        """harness.compare() must reject a wrong target or condition at equal sizes (the docstring's claim)."""
        import capstone
        import harness
        code = bytes.fromhex('85c0740240904875f8c3')     # test/je +2/inc/nop/dec/jne/ret
        img, new = (0x10000, 0x800000), (0x10000000, 0x11000000)
        ins = lambda c, va: harness.func_insns(c, va, va + len(c))
        self.assertTrue(harness.compare(ins(code, G), ins(code, U), img, new, False, quiet=True))
        for n, v in ((3, 1), (8, 0xF9), (2, 0x75)):
            bad = code[:n] + bytes([v]) + code[n + 1:]
            self.assertFalse(harness.compare(ins(code, G), ins(bad, U), img, new, False, quiet=True))
            self.assertGreater(harness.score(ins(code, G), ins(bad, U), img, new), 0)
        self.assertTrue(capstone)


if __name__ == '__main__':
    unittest.main()
