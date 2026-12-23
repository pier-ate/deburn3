"""Tests for tools/storec.py (i3n). Run: python tools/test_storec.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import storec  # noqa: E402

F500, F110 = 0x43FA0000, 0x42DC0000
POOL = {0x3A0000: F500, 0x3A0004: F110}


class I:
    def __init__(self, addr, text):
        self.address = addr
        self.mnemonic, _, self.op_str = text.partition(' ')


def L(*lines):
    return [I(0x1000 + k, s) for k, s in enumerate(lines)]


def run(*lines):
    return storec.flow(L(*lines), POOL.get)


class Storec(unittest.TestCase):
    def test_wrong_width(self):
        # 0xEDDC0: the right value is stored elsewhere too, so constset.py sees nothing
        game = run('movss xmm1, dword ptr [0x3a0000]', 'movss dword ptr [esi + 8], xmm1',
                   'movss dword ptr [esi + 0x34], xmm1', 'ret')
        ours = run('movss xmm1, dword ptr [0x3a0000]', 'movss xmm2, dword ptr [0x3a0004]',
                   'movss dword ptr [esi + 8], xmm1', 'mov dword ptr [edi + 0x34], 0x42dc0000', 'ret')
        self.assertEqual(storec.compare(game, ours), [('FIELD', '+0x34', [F500], [F110], (0, 0))])
        self.assertEqual(storec.compare(game, game, True), [])

    def test_count_and_addresses(self):
        st = lambda *v: [('store', '+0x8', x) for x in v]
        self.assertEqual(storec.compare(st(F500, F110), st(F110, F110)), [('COUNT', '+0x8', [F500], [F110], (0, 0))])
        self.assertEqual(storec.compare(st(F500, F110, F110), st(F110, F500)), [])
        self.assertEqual(storec.compare(st(0x1C3750), st(0x10002750)), [])
        self.assertEqual(storec.compare(st(5, None), st(6)), [('FIELD?', '+0x8', [5], [6], (1, 0))])

    def test_join(self):
        # two paths bring different values: unknown, not a constant
        ev = run('mov eax, 1', 'je 0x1003', 'mov eax, 2', 'mov dword ptr [esi + 4], eax', 'ret')
        self.assertEqual(ev, [('store', '+0x4', None)])
        ev = run('mov eax, 1', 'je 0x1003', 'mov eax, 1', 'mov dword ptr [esi + 4], eax', 'ret')
        self.assertEqual(ev, [('store', '+0x4', 1)])

    def test_loop_and_call(self):
        ev = run('xor ebx, ebx', 'mov ecx, 3', 'mov dword ptr [esi], ebx', 'mov dword ptr [esi + 4], ecx', 'call 0x9000',
                 'jne 0x1002', 'ret')
        self.assertEqual(ev, [('store', '+0x0', 0), ('store', '+0x4', None)])

    def test_stack_temporary(self):
        # a CVec2 built in a stack slot before the `add esp` of the last call (0xA1AC0: 42 x 21, ours 15 x 21)
        ev = run('sub esp, 0x20', 'push 1', 'movss xmm3, dword ptr [0x3a0000]', 'movss dword ptr [esp + 0x14], xmm3',
                 'add esp, 4', 'mov ebx, dword ptr [esp + 0x10]', 'mov dword ptr [edi + 8], ebx', 'ret')
        self.assertEqual(ev[-1], ('store', '+0x8', F500))
        # a callee that gets the slot's address can change it; one that does not, cannot
        for arg, want in (('lea eax, [esp + 0x10]', None), ('lea eax, [esi + 0x10]', F500)):
            ev = run('mov dword ptr [esp + 0x10], 0x43fa0000', arg, 'call 0x9000', 'mov ecx, dword ptr [esp + 0x10]',
                     'mov dword ptr [edi + 8], ecx', 'ret')
            self.assertEqual(ev[-1], ('store', '+0x8', want))

    def test_switch(self):
        # blocks reached only through a jump table keep the state in front of it
        ev = run('or edi, 0xffffffff', 'jmp dword ptr [eax*4 + 0x2000]', 'mov dword ptr [esi], edi', 'ret',
                 'mov byte ptr [esi], 7', 'ret')
        self.assertEqual(ev, [('store', '+0x0', 0xFFFFFFFF), ('store', '+0x0', 7)])

    def test_field(self):
        self.assertIsNone(storec.field_of('esp + 0x10'))
        self.assertIsNone(storec.field_of('ebp - 0xc'))
        self.assertEqual(storec.field_of('eax + ecx*4 + 0x10'), '+0x10')
        self.assertEqual(storec.field_of('0x4d6170'), 'abs')
        self.assertEqual(storec.field_of('eax - 4'), '-0x4')

    def test_push_and_partial(self):
        self.assertEqual(run('push 0x43fa0000', 'mov al, 1', 'mov byte ptr [esi], al', 'ret'),
                         [('push', None, F500), ('store', '+0x0', None)])


if __name__ == '__main__':
    unittest.main()
