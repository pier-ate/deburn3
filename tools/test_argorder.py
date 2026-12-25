"""Unit tests for tools/argorder.py --pinned helpers (esc661): python tools/test_argorder.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import argorder as A  # noqa: E402


class Names(unittest.TestCase):
    def test_mangled_conv(self):
        self.assertEqual(A.mangled_conv('?FindListener@@YIPAUCListenerRef@@PBMPAX@Z'), ('free', 'fastcall'))
        self.assertEqual(A.mangled_conv('?Draw@@YAXH@Z'), ('free', 'cdecl'))
        self.assertEqual(A.mangled_conv('?Draw@@YGXH@Z'), ('free', 'stdcall'))
        self.assertEqual(A.mangled_conv('?Find@CListenerSet@@QAEPAUCListenerRef@@PBM@Z'), ('member', 'thiscall'))
        self.assertEqual(A.mangled_conv('?Get@CFoo@@QBEHXZ'), ('member', 'thiscall'))
        self.assertEqual(A.mangled_conv('?Make@CFoo@@SIPAU1@H@Z'), ('static', 'fastcall'))
        self.assertEqual(A.mangled_conv('@RwFree@4'), ('free', 'fastcall'))
        self.assertEqual(A.mangled_conv('_RwFree@4'), ('free', 'stdcall'))
        self.assertEqual(A.mangled_conv('_RwFree'), ('free', 'cdecl'))
        self.assertEqual(A.mangled_conv('?g_x@@3HA'), (None, None))

    def test_pins(self):
        pins = A.pin_names(['?harness_pin_FindListener@@3RAXA', '?harness_pin_CObj_SetState@@3P8CObj@@AEXH@ZA',
                            '?Other@@YAXXZ', '_harness_pin_CFunc'])
        self.assertEqual(pins, {'FindListener', 'CObj_SetState', 'CFunc'})
        self.assertTrue(A.is_pinned('?FindListener@@YIPAUCListenerRef@@PBMPAX@Z', pins))
        self.assertTrue(A.is_pinned('?SetState@CObj@@QAEXH@Z', pins))
        self.assertTrue(A.is_pinned('_CFunc', pins))
        self.assertFalse(A.is_pinned('?FindListenerB@@YAXXZ', pins))
        self.assertFalse(A.is_pinned('?SetState@CObj2@@QAEXH@Z', pins))


class Votes(unittest.TestCase):
    def test_pair_votes_sets_stack_temps_aside(self):
        # esc659: two plain sites pos (ECX) first, two sites whose pos is a stack temp built late
        sigs = [['ecx', 'edx'], ['ecx', 'edx'], ['edx', 'ecx*'], ['edx', 'ecx*'], ['edx']]
        self.assertEqual(A.pair_votes(sigs, ['ecx', 'edx']), {('ecx', 'edx'): [2, 0, 3]})

    def test_pair_votes_skips_xmm(self):
        v = A.pair_votes([['xmm1', 'eax', 'esi'], ['esi', 'eax', 's1']], ['eax', 'esi', 'xmm1'])
        self.assertEqual(v, {('eax', 'esi'): [1, 1, 0]})

    def test_expected(self):
        self.assertEqual(A.expected_votes('free', 'fastcall', ['ecx', 'edx']), {('ecx', 'edx'): [0, 1, 0]})
        self.assertEqual(A.expected_votes('free', 'cdecl', ['ecx', 'edx']), {})
        self.assertEqual(A.expected_votes('free', 'fastcall', ['eax', 'ecx']), {})


class Verdict(unittest.TestCase):
    P = ('ecx', 'edx')

    def v(self, game, ours, kind='free', conv='fastcall', pinned=True, cdiff=False):
        return A.pinned_verdict(kind, conv, pinned, {self.P: game}, {self.P: ours} if ours else {}, cdiff)[0]

    def test_member_candidate_1ca270(self):
        self.assertEqual(self.v([2, 0, 2], [0, 4, 0]), 'MEMBER-CANDIDATE')
        self.assertEqual(A.pinned_verdict('free', 'fastcall', True, {self.P: [2, 0, 2]}, {self.P: [0, 4, 0]},
                                          False), ('MEMBER-CANDIDATE', 'ecx,edx'))

    def test_swap_for_member_or_ltcg_convention(self):
        self.assertEqual(self.v([3, 0, 0], [0, 2, 0], kind='member', conv='thiscall'), 'SWAP-CANDIDATE')
        self.assertEqual(self.v([3, 0, 0], [0, 2, 0], conv='cdecl', pinned=False), 'SWAP-CANDIDATE')

    def test_mixed_is_scheduling(self):
        self.assertEqual(self.v([6, 2, 0], [4, 4, 0]), 'MIXED')
        self.assertEqual(self.v([6, 0, 0], [1, 3, 0]), 'MIXED')

    def test_agree_and_empty(self):
        self.assertEqual(self.v([0, 5, 1], [0, 3, 0]), 'AGREE')
        self.assertEqual(self.v([0, 0, 4], [0, 3, 0]), 'NO-PLAIN')
        self.assertEqual(self.v([2, 0, 0], None), 'NO-OURS')
        self.assertEqual(self.v([2, 0, 0], [0, 2, 0], cdiff=True), 'CONV')

    def test_role_swap_5ec40(self):
        def sl(*texts):
            return [((t.split()[1].rstrip(','),), t.startswith('push'), False, t) if not t.startswith('push')
                    else ((), True, False, t) for t in texts]
        game = sl('push 0', 'push ebx', 'xor ecx, ecx', 'mov eax, esi')
        ours = sl('push 0', 'push ebx', 'xor eax, eax', 'mov ecx, esi')
        self.assertEqual(A.reg_classes(game, ('eax', 'ecx')), {'ecx': 'zero', 'eax': 'reg'})
        sw = A.role_swaps([(game, ours), (game, ours)], ['eax', 'ecx'])
        self.assertEqual(sw, {('eax', 'ecx'): [2, 0]})
        self.assertEqual(A.pinned_verdict('free', 'stdcall', False, {}, {}, False, sw), ('ROLE-SWAP', 'eax,ecx'))
        self.assertEqual(A.role_swaps([(game, game)], ['eax', 'ecx']), {('eax', 'ecx'): [0, 1]})
        both_lea = sl('lea eax, [esi + 0x10]', 'lea ecx, [ebx + 0x10]')
        self.assertEqual(A.role_swaps([(both_lea, both_lea)], ['eax', 'ecx']), {('eax', 'ecx'): [0, 0]})

    # --open (m45x)
    def test_tok_info_and_order_votes(self):
        sl = [(('eax',), False, False, 'mov eax, dword ptr [esi + 4]'), ((), True, False, 'push 0'),
              (('ecx',), False, False, 'mov ecx, edi'), ((), True, False, 'push eax')]
        inf = A.tok_info(sl, ('eax', 'ecx'), 2)
        self.assertEqual({k: v[0] for k, v in inf.items()}, {'eax': 0, 'ecx': 2, 's1': 3, 's2': 1})
        self.assertEqual((inf['s2'][1], inf['s1'][1]), ('imm', 'reg'))
        votes = A.order_votes([inf], False)
        self.assertNotIn(('s1', 's2'), votes)               # the ABI fixes the order of two pushes
        self.assertEqual(votes[('ecx', 's1')], [1, 0])
        self.assertEqual(votes[('ecx', 's2')], [0, 1])
        clean = A.order_votes([dict(inf, eax=(0, 'mem'))], True)
        self.assertNotIn(('eax', 'ecx'), clean)             # a load goes first by its priority: no vote

    def test_strongest_pair_wins(self):
        game = {('eax', 'ecx'): [3, 0, 0], ('eax', 'esi'): [0, 3, 0]}
        ours = {('eax', 'ecx'): [3, 0, 0], ('eax', 'esi'): [2, 0, 0]}
        self.assertEqual(A.pinned_verdict('member', 'thiscall', False, game, ours, False),
                         ('SWAP-CANDIDATE', 'eax,esi'))


if __name__ == '__main__':
    unittest.main()
