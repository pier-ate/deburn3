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
        # esc358: modec.v02.standins.h, the prose line above cites the callers
        v = attribute(MODEC)
        self.assertEqual(v['CModeCOnline::Func_2A140'], 0x2A140)   # not 0x27DE0
        self.assertEqual(v['CModeCOnline::Func_2A160'], 0x2A160)
        self.assertEqual(v['CModeCOnline::Reset'], 0x2A600)         # own-name comment still wins


if __name__ == '__main__':
    unittest.main()
