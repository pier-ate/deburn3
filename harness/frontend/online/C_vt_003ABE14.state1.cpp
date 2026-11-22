// Stand-ins for the callees of COnlineScreen3ABE14::Activate (0xAF7B0) and State1 (0xAFF30).
#include "frontend/online/screens_C_vt_003ABE14.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB5A8.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "audio/sfxplayer.h"
#include "cg1/buddyclient.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#include "common/xmmparam.h"

static void (*volatile g_s1Clob)();
static void (*volatile g_s1Clob2)();
static volatile int g_s1Sink[40];
static volatile float g_s1F[8];
static const void *volatile g_s1Esc;
static CVec4 *volatile g_s1Aligned;
#include "core/vec4.h"

volatile float g_timeNow;
CB3Game *volatile g_s1RaceEsc = &g_game;
#include "../../../src/game/game_002.cpp"       // GetPads, MenuRight, MenuPressed12/13 (matching)

#include "../../../src/game/game_001.cpp"       // MenuAccept/Back/Up/Down (matching)

// The 0xF40 widget's page selectors (this=EAX, call out) and CF2E0 (type/index on the stack, ret 8).
void CB3OnScreenKeyboardComponent::SelectPage2() { g_s1Sink[0] = (int)this; g_s1Clob(); }
void CB3OnScreenKeyboardComponent::SelectPage3() { g_s1Sink[1] = (int)this; g_s1Clob(); }
void CB3OnScreenKeyboardComponent::SelectPage4() { g_s1Sink[2] = (int)this; g_s1Clob(); }
void CB3OnScreenKeyboardComponent::Func_CDF80() { g_s1Sink[3] = (int)this; g_s1Clob(); }
void CB3OnScreenKeyboardComponent::Func_CE080() { g_s1Sink[4] = (int)this; g_s1Clob(); }
void CB3OnScreenKeyboardComponent::Func_CE140() { g_s1Sink[5] = (int)this; g_s1Clob(); }
void CB3OnScreenKeyboardComponent::Func_CE200() { g_s1Sink[6] = (int)this; g_s1Clob(); }
void CB3OnScreenKeyboardComponent::Func_CE250() { g_s1Sink[7] = (int)this; g_s1Clob(); }
void CB3OnScreenKeyboardComponent::Func_CF2E0(int type, int index)
{
    CONV_STACK(type);
    CONV_STACK(index);
    g_s1Sink[8] = (int)this;
    g_s1Clob();
    g_s1Sink[9] = type + index;
}
// 0xCD7F0: this=ECX (kept), calls out.
struct CS1Pinned { __declspec(noinline) void Touch() { g_s1Sink[11] = (int)this; g_s1Clob(); } };
typedef void (CS1Pinned::*PFN_S1Touch)();
PIN_METHOD(CS1Pinned, Touch, PFN_S1Touch);
bool CB3OnScreenKeyboardComponent::Func_CD7F0() { ALIGN_NEED(); ((CS1Pinned *)this)->Touch(); g_s1Sink[10] = 1; return true; }

// Sound cues (this=EAX); Play comes from fe_standins.h (FE_STANDIN_PLAY).
void CSfxPlayer::PlayKbMove() { g_s1Sink[12] = (int)this; g_s1Clob(); }
void CSfxPlayer::PlayKbSelect() { g_s1Sink[13] = (int)this; g_s1Clob(); }

// Activate's callees (shapes of awarddebug.activate.cpp: 0xB9620, 0xC9240, 0xD3AF0 hold aligned frames).

static void __fastcall S1SinkFast(int a, int b) { g_s1Sink[8] = a + b; g_s1Clob2(); }
PIN_FUNC(S1SinkFast);
// 0xC9240: this=ECX, style=EAX, text on the stack, ret 4.
bool CB3HeadingComponent::SetText(int style, const unsigned short *text)
{
    ALIGN_NEED();
    CONV_STACK(text);
    g_s1Sink[3] = style;
    g_s1Sink[4] = (int)this;
    g_s1Clob();
    g_s1Sink[5] = (int)text;
    return true;
}
// 0xB9620 Open: this and mode on the stack, ret 8.
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_s1Clob();
    m_style = (char)mode;
    return true;
}
// 0xD4700: this, a, b on the stack, c in EDX, ret 0xC.
bool CB3PromptsComponent::Func_D4700(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    S1SinkFast(0, c);
    g_s1Sink[9] = a + b + (int)this;
    return true;
}
// 0xD3AF0: this=EDI.
bool C_vt_003AB4A0::Refresh()
{
    ALIGN_NEED();
    volatile int *p = &g_s1Sink[g_s1Sink[6]];
    g_s1Clob();
    p[0] = (int)m_0c;
    g_s1Clob();
    p[1] = (int)m_10;
    return true;
}
// 0xF0EA0: this=ESI, flag=CL, eight stack arguments, ret 0x20.
bool CB3VSelectComponent::Setup(float x, float y, float itemH, float gap, CFeListPos *list,
                          CMenuItem *items, bool b1C, float width, bool flag)
{
    CONV_STACK(x); CONV_STACK(y); CONV_STACK(itemH); CONV_STACK(gap);
    CONV_STACK(list); CONV_STACK(items); CONV_STACK(b1C); CONV_STACK(width);
    CVec4 av; av.x = 1.0f;
    g_s1Aligned = &av;
    g_s1Sink[26] = 1 << flag;
    g_s1Clob();
    char *p = (char *)this;
    g_s1Sink[27] = p[8] + p[9];
    g_s1Sink[29] = p[10];
    g_s1Sink[28] = (int)(x + y + itemH + gap + width) + (int)list + (int)items + b1C;
    return true;
}
// 0xBC4F0: this=EDI, three strings on the stack, ret 0xC.
bool C_vt_003AB508::Func_BC4F0(const char *a, const char *b, const char *c)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    g_s1Esc = a;
    g_s1Esc = b;
    g_s1Esc = c;
    char *p = (char *)this;
    int keep = g_s1Sink[41];
    g_s1Clob();
    g_s1Sink[34] = p[4] + keep;
    g_s1Clob();
    g_s1Sink[39] = keep;
    g_s1Clob();
    g_s1Sink[38] = p[5] + keep;
    return true;
}
// 0x211440 (EA buddy library, non-LTCG cdecl).
extern "C" {
int BuddyRosterKind(BuddyRosterT *e) { g_s1Esc = e; g_s1Clob(); return g_s1Sink[35]; }
}
PIN_FUNC(BuddyRosterKind);
// 0x63670 CFeFade::Reset: this=EAX, calls out (the game's g_feFade is escaped by the driver).
void CFeFade::Reset() { char *d = (char *)this; d[0] = 0; d[1] = 0; g_s1Clob(); }
bool CPad::IsComboHeld() { g_s1Clob(); return g_s1Sink[36] != 0; }
void *volatile g_s1FadeEsc = &g_feFade;

// 0xD0120 CB3OnScreenKeyboardComponent::Func_D0120: this=ECX, value=EAX, tail-called by State0; calls out.
void CB3OnScreenKeyboardComponent::Func_D0120(int value) { g_s1Sink[14] = value; g_s1Sink[15] = (int)this; g_s1Clob(); }
