// Harness driver for src/frontend/screens/screens_021.cpp.
#include "gamemodes/racestats.h"
extern int g_language;               // 0x0045B9BC (audio/musicplayerdata.h pulls in <xtl.h>)
#define SS_GLOBALS
#define SS_FADE
#define SS_OPEN
#define SS_PLAY
#define SS_D4700
#include "screen_standins.h"
#include "../flow/w4a_align.h"
#include "cg1/wstring.h"
#include "score/scoremessage.h"

int   g_language;
UTF16 g_thousandSep = ',';
UTF16 g_minusSign = '-';
int   g_goalNameIds[30];
bool  g_savedGoalMet[kNumGoals];

// 0x589E0: value=EAX, dst/fmt on the stack, caller-pop; calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_ssSink[0] = *value + 1;
    g_ssClob();
    g_ssPtr = (float *)dst;
    g_ssPtr = (float *)fmt;
}

// 0x1B2EF0 IntToWStr: dst=EAX, value=ECX, minDigits/separator on the stack (cdecl); a leaf.
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    UTF16 digits[16];
    int length = 0;
    do {
        unsigned rest = value / 10;
        digits[length++] = (UTF16)(value - rest * 10 + '0');
        value = rest;
    } while (value != 0 && length < 12);
    for (int i = length; i < minDigits; i++)
        *dst++ = '0';
    while (length > 0)
        *dst++ = digits[--length] + separator;
    *dst = 0;
    return dst;
}

// 0x1B2E60 WStrCat: dst=EAX, src=ECX; a leaf (the real body).
void WStrCat(UTF16 *dst, const UTF16 *src)
{
    while (*dst != 0)
        dst++;
    *dst = *src;
    while (*src != 0)
        *++dst = *++src;
}

// 0x81BB0: goal=ECX, mode=EDX (a pinned __fastcall pair), out on the stack, caller-pop.
static CVec4 *volatile g_alignedPtr4;
static __declspec(noinline) void Aligned16Leaf()
{
    CVec4 v;
    g_alignedPtr4 = &v;
}
static void __fastcall SsSinkGoal(int goal, int mode) { g_ssSink[1] = goal + mode; g_ssClob(); }
PIN_FUNC(SsSinkGoal);
void FormatGoalText(int goal, int mode, UTF16 *out)
{
    CONV_STACK(out);
    SsSinkGoal(goal, mode);
    CVec4 aligned;                      // a 16-aligned local: callers get `and esp,-16`
    g_alignedPtr4 = &aligned;
    Aligned16Leaf();
    g_ssPtr = (float *)out;
}

// 0xC9240 SetText: this=ECX, style=EAX, text on the stack (ret 4); reaches an aligned frame.
bool C_vt_003AB490::SetText(int style, const unsigned short *text)
{
    CONV_STACK(text);
    g_ssSink[3] = style;
    g_ssSink[4] = (int)this;
    W4A_NEEDS_ALIGNED();
    g_ssClob();
    g_ssSink[5] = (int)text;
    return true;
}

// 0xD3AF0 Refresh: this=EDI; reaches an aligned frame.
bool C_vt_003AB4A0::Refresh()
{
    W4A_NEEDS_ALIGNED();
    volatile int *p = &g_ssSink[g_ssSink[6]];
    g_ssClob();
    p[0] = (int)m_0c;
    g_ssClob();
    p[1] = (int)m_10;
    return true;
}

int g_feArrowsEnabled;              // 0x4A1D70
// 0x17810 MenuBack / 0x17850 MenuUp / 0x17890 MenuDown: this=EDX (a pinned __fastcall sink).
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
bool CInput::MenuBack(char player) { g_ssSink[16] = player; MenuSink(6, (int)this); return g_ssSink[17] != 0; }
bool CInput::MenuUp(char player) { g_ssSink[16] = player; MenuSink(2, (int)this); return g_ssSink[18] != 0; }
bool CInput::MenuDown(char player) { g_ssSink[16] = player; MenuSink(3, (int)this); return g_ssSink[19] != 0; }
// 0x141400 (this=EAX).
void CSfxPlayer::Func_141400() { m_enabled = false; g_ssClob(); }
// 0xED8A0 SetArrows: this=ECX, which on the stack, ret 4.
void C_vt_003AB4A8::SetArrows(int which) { CONV_STACK(which); ((CSsPinned *)this)->Touch(); g_ssSink[21] = which; }

// 0xECB60 (this and five arguments on the stack, a=EAX, b=ECX, ret 0x18).
void C_vt_003AB4A8::Func_ECB60(int a, void *b, void *c, void *d, bool flag, const void *e, const void *f)
{
    CONV_STACK_THIS(); CONV_STACK(c); CONV_STACK(d); CONV_STACK(flag); CONV_STACK(e); CONV_STACK(f);
    g_ssSink[8] = a;
    g_ssClob();
    g_ssSink[10] = (int)b;
    g_ssSink[11] = (int)b + 1;
    g_ssSink[9] = (int)c + (int)d + flag + (int)e + (int)f;
}
CVec4 g_feColourSelected;
float g_fe_56BD78;
CFont *g_fontSmall;
void DrawFeCellFitB() { g_ssSink[12] = 1; }
void FeDrawCellText() { g_ssSink[13] = 1; }
void *volatile g_goalEsc[] = { &g_feColourSelected, &g_fe_56BD78, &g_fontSmall };

void C_vt_003ABEB4::Slot1() {}
void C_vt_003AC004::Slot0() {}
void C_vt_003AC004::Slot1() {}
C_vt_003ABEB4 g_goalScreen;
C_vt_003AC004 g_groupScreen;

extern "C" __declspec(dllexport) bool HarnessEntry(UTF16 *buf, int value, float metres)
{
    Aligned16Leaf();
    FormatCountText(buf, value);
    FormatDistanceText(buf, metres);
    g_goalScreen.Show();
    g_goalScreen.Slot0();
    RefreshGoalTexts(&g_goalScreen);
    return g_groupScreen.AllGoalsMet();
}
