// Harness driver for src/frontend/screens/records.cpp (Slot0, a virtual: no direct callers).
#define SS_R7B
#define SS_GLOBALS
#define SS_PLAY
#define SS_E9DA0
#define SS_SETTEXT
#define SS_D4700
#define SS_OWN_WIDGETMGR_STORAGE        // g_carousel 0x5560F0 IS g_widgetMgr 0x54FF30 + 0x61C0 (below)
#define SS_FADE
#define SS_OPEN
#define SS_REFRESH

#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[8])  // 0x00559F8C
#include "screen_standins.h"
#include "frontend/carpictures.h"
#include "frontend/flowscreens.h"
#include "frontend/helpbar.h"
#include "frontend/carousel.h"
#include "frontend/carview.h"
#include "core/inobject.h"
#include "frontend/trackselector.h"

// ---- CB3MyBurnoutRewardsCarPage::Show 0x80BD0 (i1d) ----
// The lobby is the carousel widget of g_widgetMgr: one storage, as in carselect.drv.cpp (esc527).
// (b6x) g_carousel is a place in g_widgetMgr now (core/inobject.h): one plain block is enough.
extern "C" __declspec(align(16)) char g_widgetMgrStorage[0x7640] = { 1 };
void *volatile g_showEscape[] = { &g_carousel, &g_textBank, &g_widgetMgr, &g_frontEndShared.m_screen, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_loading,
                                  &g_frontEndShared.m_timer, &g_frontEndShared.m_phase, &g_frontEndShared.m_white };

// 0xBEA70: this=ECX, slot=EAX, returns EDX:EAX.
unsigned __int64 CB3CarouselComponent::SlotCar(int slot)
{
    g_ssSink[32] = slot;
    g_ssSink[33] <<= (int)this;
    g_ssClob();
    return ((unsigned __int64)g_ssSink[34] << 32) | (unsigned)g_ssSink[35];
}
// 0xBEB10: this=ECX, slot=EAX.
int CB3CarouselComponent::SlotColour(int slot) { ALIGN_NEED(); g_ssSink[36] = slot; g_ssSink[37] <<= (int)this; g_ssClob(); return g_ssSink[38]; }
// 0xC9F50: this=ECX.
void CB3HelpBarComponent::UpdateFrame(int arg) { g_ssSink[39] = arg; }
void CB3HelpBarComponent::Release() { g_ssSink[40] = 1; }
bool CB3HelpBarComponent::Prepare() { ALIGN_NEED(); g_ssSink[41] <<= (int)this; g_ssClob(); return true; }
// 0xBFCB0: this=EBX, a=AL, b=CL: two locals live across the calls take ESI / EDI.
bool CB3CarViewComponent::Prepare(bool a, char b)
{
    g_ssSink[45] = a;
    g_ssSink[46] = b;
    g_ssClob();
    int x = g_ssSink[47];
    int y = g_ssSink[48];
    g_ssClob();
    g_ssSink[49] = (int)this + x;
    g_ssClob();
    g_ssSink[50] = x * y;
    g_ssClob();
    g_ssSink[51] = x - y + (int)this;
    g_ssSink[52] = x ^ y;
    g_ssClob();
    g_ssSink[53] = x | y;
    return true;
}
// 0xBD5E0: cls=EAX, this=ESI, the rest on the stack, ret 0x18.
void CB3CarouselComponent::PrepareCarSelect(int cls, int b, int c, int d, bool e, bool f, int g)
{
    CONV_STACK(b); CONV_STACK(c); CONV_STACK(d); CONV_STACK(e); CONV_STACK(f); CONV_STACK(g);
    ALIGN_NEED();
    m_state = 0;
    g_ssSink[54] = cls;
    g_ssClob();
    m_kind = b + c + d + g;
}
// 0xB9D10 / 0xBA1C0: this=ESI, the float on the stack, ret 4.
void CB3BackgroundComponent::FadeTo(float f) { CONV_STACK(f); ALIGN_NEED(); g_ssClob(); m_fade = f; m_fadeTime = f; }
void CB3BackgroundComponent::FadePatternTo(float f) { CONV_STACK(f); ALIGN_NEED(); g_ssClob(); m_fadeTime = f; g_ssSink[55] = (int)this; }

CB3Game *volatile g_raceEsc = &g_game;
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
// 0x17810 and friends: this=EDX, player=AL, returns AL.
bool CInput::MenuBack(char player) { g_ssSink[16] = player; MenuSink(1, (int)this); return g_ssSink[17] != 0; }
bool CInput::MenuUp(char player) { g_ssSink[16] = player; MenuSink(2, (int)this); return g_ssSink[18] != 0; }
bool CInput::MenuDown(char player) { g_ssSink[16] = player; MenuSink(3, (int)this); return g_ssSink[19] != 0; }
bool CInput::MenuLeft(char player) { g_ssSink[16] = player; MenuSink(4, (int)this); return g_ssSink[21] != 0; }
bool CInput::MenuRight(char player) { g_ssSink[16] = player; MenuSink(5, (int)this); return g_ssSink[22] != 0; }

// 0xEA640 CB3TabbedDisplayComponent::Release (slot 1, called directly): this=ECX.
void CB3TabbedDisplayComponent::Release() { ((CSsPinned *)this)->Touch(); }
void CB3TabbedDisplayComponent::UpdateFrame(int arg) { g_ssSink[1] = arg; }
void CB3TabbedDisplayComponent::SelectPrev() { ALIGN_NEED(); g_ssSink[2] = ((char *)this)[0x64]; g_ssClob(); }
void CB3TabbedDisplayComponent::SelectNext() { ALIGN_NEED(); g_ssSink[3] = ((char *)this)[0x65]; g_ssClob(); }
// 0xCB010 CB3HSelectComponent::Next (this=EAX) and 0xCB040 Refresh (this=EBX, kept): both return EDX:EAX.
CgsID CB3HSelectComponent::Next()
{
    ALIGN_NEED();
    g_ssSink[4] = (int)this;
    g_ssClob();
    return ((unsigned __int64)g_ssSink[5] << 32) | (unsigned)g_ssSink[6];
}
static int *volatile g_bfArr;
static volatile int g_bfN;
CgsID CB3HSelectComponent::Refresh()
{
    ALIGN_NEED();
    g_ssClob();
    g_ssSink[7] = m_count;
    int *p = g_bfArr;
    for (int n = g_bfN; n; n--, p++) {
        g_ssClob();
        *p = n;
    }
    g_ssSink[8] = m_index;
    g_ssSink[9] = m_mode;
    return ((unsigned __int64)g_ssSink[10] << 32) | (unsigned)g_ssSink[11];
}
void CB3HSelectComponent::UpdateFrame(int arg) { g_ssSink[12] = arg; }
void CB3HSelectComponent::Release() { g_ssSink[13] = 1; }

CB3MyBurnoutRecordsPage g_screenBFB4;         // keeps the vtable (and Slot0's declared convention) alive

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ALIGN_UNTRUSTED_CALL(g_screenBFB4.CB3MyBurnoutRecordsPage::Update());
}

// The callers (0x69340 and the flow code) pass `this` on the stack.
extern "C" __declspec(dllexport) bool HarnessEntryShow()
{
    return g_screenMgr.m_myBurnoutRewardsCar.Show();
}

// ---- the driver of screens_020.cpp until q2x (tools/filemerge.py) ----
// 0xCAE70 CB3HSelectComponent::Init: this=EDX, mode=EAX, region=ECX, index on the stack, ret 4.
static void __fastcall InitSink(int a, int b) { g_ssSink[7] = a + b; g_ssClob2(); }
PIN_FUNC(InitSink);
bool CB3HSelectComponent::Init(int mode, int region, int index)
{
    CONV_STACK(index);
    SS_NEED();
    g_ssSink[6] = mode;
    InitSink(region, (int)this);
    g_ssSink[8] = index;
    return true;
}

static CB3MyBurnoutRecordsPage g_detail;
static volatile int g_inA, g_inB;
void *volatile g_p20Escape[] = { g_fe_559F8C, &g_detail };

extern "C" __declspec(dllexport) void HarnessEntry_screens_020()
{
    ALIGN_PROVIDER();               // the caller (0x69210) has an `and esp,-8` frame
    OpenDetail(&g_detail, g_inA, g_inB);
}
