"""Tests for standinaudit.py's stand-in -> game VA attribution (esc352).

python tools/test_standinaudit.py
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import standinaudit as S  # noqa: E402

ONLINE_003 = '''\
CFont *g_font;
// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14.
static __declspec(noinline) float MeasureFontText(const CFont *font, const unsigned short *text)
{
    return 1.0f;
}
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text,
                                 PFN_FeSpriteDraw draw, float height)
{
    CONV_STACK(text);
}
'''

SINK = '''\
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX, size on the stack.
static void __fastcall Utf8Sink(int a, const char *src) { g_sink[24] += *src + a; }
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    Utf8Sink(size, src);
}
// 0x2D4B0 CSeries::Restart: undo=AL, this=EDX.
static void __fastcall RestartSink(int a, int b) { g_sink[4] = a + b; }
'''

MENU = '''\
// Callees of FlowOptionsResult (0x674A0).
// 0x17790 MenuAccept: this=ESI, player=AL; 0x17810 MenuBack /
// 0x178D0 MenuLeft / 0x17910 MenuRight: this=EDX.
bool CInput::MenuAccept(char player)
{
    return player != 0;
}
bool CInput::MenuLeft()
{
    return true;
}
'''

WIDGET = '''\
// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14.
// The real body.
void CFeSpriteDef::SetupFontText(CFont *font, float height)
{
    draw = 0;
}
'''

MODEC = '''\
// esc330: the `+ k` / `!= k` constants keep these bodies distinct: identical ones were folded by the linker into
// one address (tools/foldaudit.py FOLD/CALL/icf in 0x27DE0, 0x284E0, 0x2B690: e.g. Func_2A160 = Start = Func_FE410).
bool CModeCOnline::Func_2A140() { g_v02s = (int)this + 1; g_fp(); return g_v02s != 0; }
void CModeCOnline::Func_2A160() { g_v02s = (int)this + 2; g_fp(); }
// 0x2A600 Reset: this=ESI.
void CModeCOnline::Reset() { g_fp(); }
'''


def defs_of(text):
    path = os.path.join(os.environ.get('TEMP', '/tmp'), 'test_standinaudit_%d.cpp' % os.getpid())
    with open(path, 'w', encoding='utf-8') as f:
        f.write(text)
    try:
        return {d['name']: d for d in S.iter_defs(path)}, list(S.iter_defs(path))
    finally:
        os.remove(path)


def attribute(text):
    by, lst = defs_of(text)
    named, defined = S.file_named_vas(lst)
    return {n: S.standin_va(d, {}, {}, named, defined)[0] for n, d in by.items()}


class Attribution(unittest.TestCase):
    def test_comment_naming_the_next_function(self):
        # esc351/esc352: the VA above the static helper belongs to the stand-in the comment names
        v = attribute(ONLINE_003)
        self.assertIsNone(v['MeasureFontText'])
        self.assertEqual(v['CFeSpriteDef::SetupFontText'], 0x1C1B20)

    def test_sink_behind_named_wrapper(self):
        v = attribute(SINK)
        self.assertIsNone(v['Utf8Sink'])                  # the wrapper it serves is the stand-in
        self.assertEqual(v['Utf8ToUnicode'], 0x1B2C60)
        self.assertEqual(v['RestartSink'], 0x2D4B0)       # named function not defined here: keep the address

    def test_block_lines(self):
        v = attribute(MENU)
        self.assertEqual(v['CInput::MenuAccept'], 0x17790)   # not 0x178D0 (MenuLeft) nor 0x674A0 (prose)
        self.assertEqual(v['CInput::MenuLeft'], 0x178D0)

    def test_two_line_block(self):
        self.assertEqual(attribute(WIDGET)['CFeSpriteDef::SetupFontText'], 0x1C1B20)

    def test_decl_block_above_multiline_member(self):
        d = S.decl_vas()     # include/frontend/feicons.h, struct CFeSpriteDef
        self.assertEqual(d.get('CFeSpriteDef::SetupFontText'), {0x1C1B20})
        self.assertEqual(d.get('CFeSpriteDef::SetupStyledText'), {0x1C1BF0})
        self.assertEqual(d.get('CFeSpriteDef::SetupStyledTextB'), {0x1C4EE0})

    def test_hex_suffix_name_beats_prose_caller(self):
        # esc358: onlinemodeglobals.v02.standins.h, the prose line above cites the callers
        v = attribute(MODEC)
        self.assertEqual(v['CModeCOnline::Func_2A140'], 0x2A140)   # not 0x27DE0
        self.assertEqual(v['CModeCOnline::Func_2A160'], 0x2A160)
        self.assertEqual(v['CModeCOnline::Reset'], 0x2A600)         # own-name comment still wins


    def test_slash_lists_pair_by_position(self):
        # esc433: `0xB9C30 / 0xBA100 Start / Update` gave Start 0xBA100 (six false DIFF rows)
        v = attribute(BGCOMP)
        self.assertEqual(v['CB3BackgroundComponent::Start'], 0xB9C30)
        self.assertEqual(v['CB3BackgroundComponent::Update'], 0xBA100)

    def test_file_named_slash_list(self):
        # esc433: p23_standins.h's Start sits under `#ifdef`, so the file-wide `0x.. Name` map must pair positionally
        v = attribute(BGCOMP_IFDEF)
        self.assertEqual(v['CB3BackgroundComponent::Start'], 0xB9C30)

    def test_comment_pairs(self):
        p = S.comment_pairs('// 0x17810 MenuBack / 0x178D0 MenuLeft / 0x17910 MenuRight: this=EDX.')
        self.assertEqual([(va, n) for va, n, _ in p], [(0x17810, 'MenuBack'), (0x178D0, 'MenuLeft'),
                                                       (0x17910, 'MenuRight')])
        p = S.comment_pairs('// 0xB9C30 / 0xBA100 CB3BackgroundComponent::Start / Update (this=ESI)')
        self.assertEqual([(va, n) for va, n, _ in p], [(0xB9C30, 'CB3BackgroundComponent::Start'),
                                                       (0xBA100, 'Update')])
        p = S.comment_pairs('// 0x141010 (channel=EAX, ret 0x18); 0x141150 / 0x140D30 (this=ESI, level=EAX).')
        self.assertEqual([va for va, _, _ in p], [0x141010, 0x141150, 0x140D30])
        self.assertTrue(p[0][2])
        self.assertFalse(p[1][2])

    @unittest.skipUnless(S.func_starts(), 'needs build/map/functions.csv')
    def test_prose_address_of_another_function(self):
        # esc433: `lost 0x4F630 MATCH` (SetCount) above IntToWStr; `inlined by the game at 0x3D57A` (not a start)
        names = {'CB3HUDCrashStyle::SetCount': {0x4F630}, 'SetCount': {0x4F630}}
        by, lst = defs_of(INTTOWSTR)
        named, defined = S.file_named_vas(lst)
        self.assertEqual(S.standin_va(by['IntToWStr'], {}, names, named, defined)[0], 0x1B2EF0)
        by, lst = defs_of(SETTILE)
        self.assertIsNone(S.standin_va(by['D3DDevice_SetTile'], {}, {}, *S.file_named_vas(lst))[0])


BGCOMP = '''\
// 0xB9C30 / 0xBA100 CB3BackgroundComponent::Start / Update (this=ESI); Start holds a 16-aligned local.
void CB3BackgroundComponent::Start(int mode)
{
    g_fp();
}
void CB3BackgroundComponent::Update()
{
    g_fp();
}
'''

BGCOMP_IFDEF = '''\
// 0xB9C30 / 0xBA100 CB3BackgroundComponent::Start / Update (this=ESI).
#ifdef P23_FADERUPD
void CB3BackgroundComponent::Start(int mode)
{
    g_fp();
}
#endif
'''

INTTOWSTR = '''\
// ---- 0x1B2EF0 IntToWStr (out=EAX, value=ECX, minDigits and separator on the stack, cdecl)
volatile int g_fmtMin;
// esc186: the real body took dst on the stack in this harness and lost 0x4F630 MATCH (0->54).
wchar_t *IntToWStr(wchar_t *out, unsigned value, int minDigits, wchar_t separator)
{
    return out;
}
'''

SETTILE = '''\
// D3DDevice_SetTile (0x0034E1B0-ish), inlined by the game at 0x3D57A.
__forceinline void WINAPI D3DDevice_SetTile(DWORD index, CONST D3DTILE *tile)
{
    g_fp();
}
'''


import convprobe as C  # noqa: E402


def image(funcs, lo=0x10000, hi=0x20000):
    """A convprobe Image over hand-assembled functions {va: bytes} (instruction bytes copied from real code)."""
    mem = bytearray(b'\xCC' * (hi - lo))
    for va, code in funcs.items():
        mem[va - lo:va - lo + len(code)] = code

    def read(va, n):
        if not lo <= va < hi:
            raise ValueError(hex(va))
        return bytes(mem[va - lo:va - lo + n])
    C._CONV.clear()
    C._CLOB.clear()
    return C.Image(read, sorted(funcs), {}, lo, hi)


def call(at, target):
    return b'\xE8' + ((target - (at + 5)) & 0xFFFFFFFF).to_bytes(4, 'little')


def conv(reg_in=(), stack=(), ret=0, maybe=(), why=None):
    return {'reg_in': list(reg_in), 'xmm_in': [], 'maybe': list(maybe), 'why': why or {}, 'stack': list(stack),
            'ret': ret, 'tail': False}


class Conventions(unittest.TestCase):
    """esc365: standinaudit --conv DIFF false positives (esc355/esc357/esc359/esc362/esc364)."""

    def test_push_ecx_reserve_after_and_esp(self):
        # 0x174740 CRoadSeg::Point: push ebp; mov ebp,esp; and esp,-16; push ecx; push ebx; mov ebx,[ebp+8];
        # movzx eax,ax ... -> EAX is the param, the push ecx only reserves a slot
        code = bytes.fromhex('558bec83e4f051538b5d080fb7c05b8be55dc20800')
        c = C.analyse(image({0x10000: code}), 0x10000)
        self.assertEqual(c['reg_in'], ['eax'])
        self.assertIn('ecx', c['maybe'])

    def test_push_reserve_for_float_argument(self):
        # 0x1CBA60: push ecx; mov ecx,[esi+0x16c]; movss [esp],xmm0; push ecx; call 0x1F9460 -> the first push
        # reserves the float argument's slot, ECX is not read
        code = bytes.fromhex('f30f10442404' '51' '8b8e6c010000' 'f30f110424' '51') + call(0x10013, 0x30000000) + \
            bytes.fromhex('83c408c3')
        c = C.analyse(image({0x10000: code}), 0x10000)
        self.assertEqual(c['reg_in'], ['esi'])

    def test_push_reserve_across_branch(self):
        # esc609, 0x135350 CSoundMgr::ApplyOptions: sub esp,0x58; push esi; mov esi,eax; push ecx; je L;
        # movss [esp],xmm0; L: movss [esp],xmm0; call -> both arms overwrite the slot, ECX is not read
        code = bytes.fromhex('83ec58' '56' '8bf0' '51' '7405' 'f30f110424' 'f30f110424') + \
            call(0x10014, 0x30000000) + bytes.fromhex('5e83c45cc3')
        c = C.analyse(image({0x10000: code}), 0x10000)
        self.assertEqual(sorted(c['reg_in']), ['eax'])

    def test_push_read_on_one_arm_is_an_argument(self):
        # the same with the fall-through arm reading the pushed value: ECX stays a param
        code = bytes.fromhex('83ec58' '56' '8bf0' '51' '7404' '8b0424' '90' 'f30f110424') + \
            call(0x10013, 0x30000000) + bytes.fromhex('5e83c45cc3')
        c = C.analyse(image({0x10000: code}), 0x10000)
        self.assertIn('ecx', c['reg_in'])

    def test_save_pushes_are_not_arguments(self):
        # 0x3BFB0 CShapeParticlePool::CreateShape: sub esp,0xc; push ebx/ebp/esi; mov eax,[esp+0x20]; push eax;
        # call <out of image, callee-pop 4>; mov eax,[esp+0x1c] = the first stack arg (+4), not +0x10 (the saves
        # were counted as callee-popped args: stack[+8,+10])
        code = bytes.fromhex('83ec0c5355568b44242050') + call(0x1000B, 0x30000000) + \
            bytes.fromhex('8b44241c5e5d5b83c40cc3')
        c = C.analyse(image({0x10000: code}), 0x10000)
        self.assertEqual(c['stack'], [4, 8])

    def test_lea_esp_padding_keeps_stack_tracking(self):
        # 0x149A39 `lea esp,[esp]` (loop alignment) made every later [esp+k] untracked
        code = bytes.fromhex('8da42400000000' '8b442404' 'c3')
        self.assertEqual(C.analyse(image({0x10000: code}), 0x10000)['stack'], [4])

    def test_deferred_add_esp_after_indirect_call(self):
        # Draw2DRects 0x1C7430's stand-in: push 0; call ecx(g_fp); mov edx,[esp+0xc]; mov eax,[esp+8]; ...;
        # add esp,4 -> the args are +8/+4, not +0xc/+8 (the callee was assumed to pop the push)
        code = bytes.fromhex('8b0d00000100' '6a00' 'ffd1' '8b54240c' '8b442408' '03c2' '83c404' 'c3')
        c = C.analyse(image({0x10000: code}), 0x10000)
        self.assertEqual(c['stack'], [4, 8])

    def test_register_param_read_after_call_that_keeps_it(self):
        # 0x150480 CTrackAudio::Func_150480: reads its EDX param after `call 0x1CD180`, which writes only
        # ECX/XMM: LTCG callers know a direct callee's GPR clobbers exactly
        f = bytes.fromhex('568bf0') + call(0x10003, 0x10100) + bytes.fromhex('f30f10025ec3')
        g = bytes.fromhex('33c9c3')    # xor ecx,ecx; ret
        c = C.analyse(image({0x10000: f, 0x10100: g}), 0x10000)
        self.assertIn('edx', c['reg_in'])

    def test_hidden_result_pointer_read_after_call(self):
        # 0x486E0 SinCosVec2 / 0x163C90 PosAt: the EAX result slot is written after a call that leaves EAX alone
        f = call(0x10000, 0x10100) + bytes.fromhex('c70001000000c3')    # call g; mov dword [eax],1; ret
        g = bytes.fromhex('33c9c3')
        c = C.analyse(image({0x10000: f, 0x10100: g}), 0x10000)
        self.assertEqual(c['reg_in'], ['eax'])

    def test_indirect_tail_jump_clobbers(self):
        # S0Pinned::Touch stand-in: mov eax,[g_fp]; jmp eax -> clobbers like a call, so EDX after `call Touch`
        # is not the caller's param
        t = bytes.fromhex('a100000100ffe0')
        f = call(0x10000, 0x10100) + bytes.fromhex('f30f1002c3')
        img = image({0x10000: f, 0x10100: t})
        self.assertTrue({'eax', 'ecx', 'edx'} <= C.clobbers(img, 0x10100))
        self.assertEqual(C.analyse(img, 0x10000)['reg_in'], [])

    def test_fixed_thiscall_passthrough(self):
        # esc364: CLobbyClient::StartGame (virtual) only forwards ECX to a pinned Touch: regs[-] in our build
        self.assertTrue(S.fixed_thiscall('?StartGame@CLobbyClient@@UAEXXZ', {}))
        rg = '?RecordGoals@CB3GameMode@@QAEXPBUCRaceEvent@@PAUCRacer@@@Z'
        self.assertFalse(S.fixed_thiscall(rg, {}))
        self.assertTrue(S.fixed_thiscall(rg, {'?harness_pin_CB3GameMode_RecordGoals@@3R8CB3GameMode@@AEXXZQ1@': 1}))
        self.assertFalse(S.fixed_thiscall('?Func@@YAXXZ', {}))
        o, n = conv(['ecx'], ret=0), conv([], ret=0)
        self.assertEqual(S.conv_status(o, n, C, 0x1BB920, '?StartGame@CLobbyClient@@UAEXXZ', {}), 'SAME')
        self.assertEqual(S.conv_status(o, n, C, 0x1BB920, rg, {}), 'DIFF:regs')

    def test_int64_param_halves(self):
        # esc359 IsBonusEvent 0x1585A0 (CgsID by value): game reads +4,+8, the stand-in one half
        by, _ = defs_of('bool IsBonusEvent(CgsID id)\n{\n    return (int)id != 0;\n}\n'
                        'void ByRef(const CgsID &id)\n{\n}\nvoid ByPtr(CgsID *id, int n)\n{\n}\n')
        self.assertTrue(S.sig_has_int64(by['IsBonusEvent']))
        self.assertFalse(S.sig_has_int64(by['ByRef']))
        self.assertFalse(S.sig_has_int64(by['ByPtr']))
        o, n = conv(stack=[4, 8]), conv(stack=[4])
        self.assertEqual(S.conv_status(o, n, C, 0x1585A0, int64=True), 'DIFF?:stack64')
        self.assertEqual(S.conv_status(o, n, C, 0x1585A0), 'DIFF?:stack?')

    def test_caller_pop_same_highest_slot(self):
        # DrawFeIcon 0x1C4320: the game skips its +C param, our stand-in reads all five: same caller-pop shape
        self.assertEqual(S.conv_status(conv(stack=[4, 8, 0x10, 0x14]), conv(stack=[4, 8, 0xC, 0x10, 0x14]), C,
                                       0x1C4320), 'DIFF?:stack?')
        self.assertEqual(S.conv_status(conv(stack=[4, 8]), conv(stack=[4, 8, 0xC]), C, 0x1C4320), 'DIFF:stack')

    def test_library_callee(self):
        # esc357 BuddyApiSendText 0x2120C0 (DirtySock, outside LTCG): standard convention, not a DIFF
        o, n = conv(stack=[]), conv(stack=[4, 8, 0xC])
        self.assertEqual(S.conv_status(o, n, C, 0x2120C0), 'LIB:stack')
        self.assertEqual(S.conv_status(conv(stack=[4], ret=0), conv(stack=[4, 8], ret=8), C, 0x243215), 'LIB:ret')
        # a library stand-in that takes a register param is a real problem (RULES 8: pin it cdecl)
        self.assertEqual(S.conv_status(o, conv(['eax'], stack=[4]), C, 0x2120C0), 'DIFF:regs+stack')
        # d3d8ltcg.lib is LTCG too: D3D_DestroyResource 0x34C750 takes a register param in the game
        self.assertEqual(S.conv_status(conv(['eax']), conv([], stack=[4]), C, 0x34C750), 'DIFF:regs+stack')


if __name__ == '__main__':
    unittest.main()
