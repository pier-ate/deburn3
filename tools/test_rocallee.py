"""Tests for rocallee.py's memory-write verdict (esc372).

python tools/test_rocallee.py
"""
import os
import struct
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import rocallee as R  # noqa: E402
import xmmclobber as XC  # noqa: E402

FRAME = bytes.fromhex('558bec')            # push ebp; mov ebp, esp
RET = bytes.fromhex('c3')


def first_store(code, va=0x1000):
    ins = [i for i in XC.md.disasm(code, va) if i.id]
    store, _ = R.first_write(ins, va, va + len(code))
    return store


class Image:
    """A tiny image: {va: bytes}; functions end where the next one starts."""

    def __init__(self, funcs, ltcg=None):
        self.funcs = funcs
        self.ltcg = ltcg if ltcg is not None else set(funcs)

    def side(self):
        starts = sorted(self.funcs)

        def read(va, n):
            for s in starts:
                b = self.funcs[s]
                if s <= va < s + len(b):
                    return b[va - s:va - s + n]
            return b''
        return R.RoSide(read, starts, lambda va: va in self.ltcg,
                        {s: s + len(self.funcs[s]) for s in starts})


def call(frm, to):
    return b'\xe8' + struct.pack('<i', to - (frm + 5))


class StoreTests(unittest.TestCase):
    def test_out_pointer_store_through_stack_arg(self):
        # 0x1C0766..0x1C0785 UiListExtent: mov eax,[ebp+8] ... mov [eax],ecx / mov [eax+4],edx (frame function)
        code = FRAME + bytes.fromhex('8b4508' '8908' '895004') + RET
        self.assertEqual(first_store(code), 0x1000 + 3 + 3)

    def test_frame_locals_are_not_writes(self):
        # 0x1C06C2 mov [ebp-0x38],ebx / 0x1C06D0 movss [ebp-4],xmm5 after push ebp; mov ebp,esp
        code = FRAME + bytes.fromhex('895dc8' 'f30f116dfc') + RET
        self.assertIsNone(first_store(code))

    def test_esp_locals_are_not_writes(self):
        # 0x4A4C5 movss [esp+0xc],xmm2
        self.assertIsNone(first_store(bytes.fromhex('f30f1154240c') + RET))

    def test_absolute_store(self):
        self.assertEqual(first_store(bytes.fromhex('a3941e4a00') + RET), 0x1000)

    def test_fpo_ebp_is_a_pointer(self):
        # no frame: ebp is a general register, [ebp+4] is an object field
        self.assertEqual(first_store(bytes.fromhex('894504') + RET), 0x1000)

    def test_lea_stack_register(self):
        # lea eax,[esp+0x10]; mov [eax],ecx -> a local struct written through a register
        self.assertIsNone(first_store(bytes.fromhex('8d442410' '8908') + RET))
        # ... but not once eax is reloaded from memory
        self.assertEqual(first_store(bytes.fromhex('8d442410' '8b00' '8908') + RET), 0x1006)

    def test_string_ops(self):
        self.assertIsNone(first_store(bytes.fromhex('8d7c2410' 'f3a5') + RET))   # rep movsd into a local
        self.assertEqual(first_store(bytes.fromhex('8b7e04' 'f3a5') + RET), 0x1003)

    def test_push_and_reads(self):
        # push / cmp mem / test mem are not writes
        self.assertIsNone(first_store(bytes.fromhex('56' '833d941e4a0000' '8500') + RET))


class TransitiveTests(unittest.TestCase):
    def test_read_only_chain(self):
        a, b = 0x1000, 0x1100
        img = Image({a: call(a, b) + RET, b: bytes.fromhex('8b4004') + RET})
        self.assertIsNone(img.side().wr(a))

    def test_writing_callee(self):
        a, b = 0x1000, 0x1100
        img = Image({a: call(a, b) + RET, b: bytes.fromhex('a3941e4a00') + RET})
        self.assertEqual(img.side().wr(a), 'callee@0x1100')

    def test_library_callee_writes(self):
        a, b = 0x1000, 0x1100
        img = Image({a: call(a, b) + RET, b: RET}, ltcg={a})
        self.assertEqual(img.side().wr(a), 'call-lib@0x1100')

    def test_pure_crt_helper(self):
        # a call to _ftol2 (0x244DF0, outside LTCG) does not make the caller a writer
        a, b = 0x1000, 0x1100
        img = Image({a: call(a, b) + RET, b: RET}, ltcg={a})
        s = img.side()
        s.pure = {b}
        self.assertIsNone(s.wr(a))
        self.assertTrue(R.PURE.match('__ftol2') and R.PURE.match('_CIacos') and R.PURE.match('__aullshr'))
        self.assertFalse(R.PURE.match('_stricmp'))

    def test_indirect_call_writes(self):
        self.assertTrue(Image({0x1000: bytes.fromhex('ff15941e4a00') + RET}).side().wr(0x1000).startswith('indirect'))

    def test_opaque_function(self):
        a, b = 0x1000, 0x1100
        img = Image({a: call(a, b) + RET, b: RET})
        s = img.side()
        s.opaque = {b}
        self.assertTrue(s.wr(a).startswith('opaque-fn'))


class ReloadTests(unittest.TestCase):
    """The esc370 signature at 0x10EFB0: the game keeps m_matrix (mov edi,[esi+0x5A0]) across WorldSectionAt and
    reads [edi+0x30] after it; ours (writing stand-in) reloads [esi+0x5A0] after the call."""
    T = 0x2000

    def ins(self, code):
        return [i for i in XC.md.disasm(code, 0x1000) if i.id]

    def site(self, before, after):
        call_at = 0x1000 + len(before)
        return self.ins(before + call(call_at, self.T) + after + RET)

    def test_game_keeps(self):
        before = bytes.fromhex('8bbea0050000' '8d4730' '50')        # mov edi,[esi+0x5a0]; lea eax,[edi+0x30]; push eax
        after = bytes.fromhex('8b4730')                             # mov eax,[edi+0x30]
        self.assertEqual(R.reloads(self.site(before, after), self.T), 0)

    def test_ours_reloads(self):
        before = bytes.fromhex('8bbea0050000' '8d4730' '50')
        after = bytes.fromhex('8b8ea0050000')                       # mov ecx,[esi+0x5a0] again
        self.assertEqual(R.reloads(self.site(before, after), self.T), 1)

    def test_rebased_register_is_not_a_reload(self):
        before = bytes.fromhex('8b8ea0050000')                      # mov ecx,[esi+0x5a0]
        after = bytes.fromhex('8b7604' '8b8ea0050000')              # mov esi,[esi+4]; mov ecx,[esi+0x5a0]
        self.assertEqual(R.reloads(self.site(before, after), self.T), 0)

    def test_scratch_base_is_ignored(self):
        before = bytes.fromhex('8b4830')                            # mov ecx,[eax+0x30]: eax dies at the call
        after = bytes.fromhex('8b4830')
        self.assertEqual(R.reloads(self.site(before, after), self.T), 0)


@unittest.skipUnless(os.path.exists(repo_paths.orig('default.xbe')), 'needs orig/default.xbe')
class GameTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import harness
        import repo_paths
        from xbe import Xbe
        orig = Xbe(repo_paths.orig('default.xbe'))
        cls.game = R.RoSide(lambda va, n: orig.read_va(va, n), harness.original_function_starts(), XC.in_ltcg)

    def test_world_section_at_is_read_only(self):
        self.assertIsNone(self.game.wr(0x1AD4A0))    # esc370: WorldSectionAt (+ BlockContains)

    def test_ui_list_extent_writes(self):
        self.assertTrue(self.game.wr(0x1C0680).startswith('store'))


if __name__ == '__main__':
    unittest.main()
