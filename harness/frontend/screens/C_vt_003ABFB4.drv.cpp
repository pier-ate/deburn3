// Harness driver for src/frontend/screens/C_vt_003ABFB4.cpp (Slot0, a virtual: no direct callers).
#define SS_R7B
#define SS_GLOBALS
#define SS_PLAY
#define SS_E9DA0
#define SS_SETTEXT
#define SS_D4700
#define SS_OWN_WIDGETMGR_STORAGE        // g_feLobby 0x5560F0 IS g_widgetMgr 0x54FF30 + 0x61C0 (below)
#include "screen_standins.h"
#include "frontend/felobby.h"
#include "frontend/flowscreens.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/C_vt_003AB4E0.h"
#include "frontend/C_vt_003AB4E8.h"

// ---- CExtrasCredits::Show 0x80BD0 (i1d) ----
// The lobby is the carousel widget of g_widgetMgr: one storage, as in C_vt_003AC044.drv.cpp (esc527).
#pragma section(".fel$a", read, write)
#pragma section(".fel$b", read, write)
#pragma section(".fel$c", read, write)
extern "C" __declspec(allocate(".fel$a")) __declspec(align(16)) char g_widgetMgrStorage[0x61C0] = { 1 };
__declspec(allocate(".fel$b")) __declspec(align(16)) CFeLobby g_feLobby = { { 1 } };
extern "C" __declspec(allocate(".fel$c")) char g_widgetMgrStorageTail[0x7640 - 0x61C0] = { 1 };
char g_feCameraTarget[0x40];
void *volatile g_showEscape[] = { &g_feLobby, &g_textBank, &g_widgetMgr, &g_feCurrentScreen, &g_feFlag_55927F, &g_feFlag_55927D,
                                  &g_feScreenTimer, &g_feScreenPhase, g_feCameraTarget };

// 0xBEA70: this=ECX, slot=EAX, returns EDX:EAX.
unsigned __int64 CFeLobby::SlotCar(int slot)
{
    g_ssSink[32] = slot;
    g_ssSink[33] <<= (int)this;
    g_ssClob();
    return ((unsigned __int64)g_ssSink[34] << 32) | (unsigned)g_ssSink[35];
}
// 0xBEB10: this=ECX, slot=EAX.
int CFeLobby::SlotIndex(int slot) { ALIGN_NEED(); g_ssSink[36] = slot; g_ssSink[37] <<= (int)this; g_ssClob(); return g_ssSink[38]; }
// 0xC9F50: this=ECX.
void CB3HelpBarComponent::Slot0(int arg) { g_ssSink[39] = arg; }
void CB3HelpBarComponent::Release() { g_ssSink[40] = 1; }
bool CB3HelpBarComponent::Func_C9F50() { ALIGN_NEED(); g_ssSink[41] <<= (int)this; g_ssClob(); return true; }
// 0xD3AF0: this=EDI (a second value live across the call takes ESI).
bool C_vt_003AB4A0::Refresh()
{
    int keep = g_ssSink[42];
    g_ssSink[43] = (int)this;
    g_ssClob();
    g_ssSink[44] = (int)m_0c + keep;
    g_ssSink[42] = keep;
    return true;
}
// 0xBFCB0: this=EBX, a=AL, b=CL: two locals live across the calls take ESI / EDI.
bool CB3CarViewComponent::Func_BFCB0(bool a, char b)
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
void CB3CarouselComponent::Func_BD5E0(int cls, int b, int c, int d, bool e, bool f, int g)
{
    CONV_STACK(b); CONV_STACK(c); CONV_STACK(d); CONV_STACK(e); CONV_STACK(f); CONV_STACK(g);
    ALIGN_NEED();
    m_state = 0;
    g_ssSink[54] = cls;
    g_ssClob();
    m_234 = b + c + d + g;
}
// 0xB9D10 / 0xBA1C0: this=ESI, the float on the stack, ret 4.
void CB3BackgroundComponent::FadeTo(float f) { CONV_STACK(f); ALIGN_NEED(); g_ssClob(); m_fade = f; m_fadeTime = f; }
void CB3BackgroundComponent::Func_BA1C0(float f) { CONV_STACK(f); ALIGN_NEED(); g_ssClob(); m_fadeTime = f; g_ssSink[55] = (int)this; }
// 0x63670: this=EAX.
void CFeFade::Reset() { g_ssSink[56] = (int)this; g_ssClob(); }

CB3Game *volatile g_raceEsc = &g_game;
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
// 0x17810 and friends: this=EDX, player=AL, returns AL.
bool CInput::MenuBack(char player) { g_ssSink[16] = player; MenuSink(1, (int)this); return g_ssSink[17] != 0; }
bool CInput::MenuUp(char player) { g_ssSink[16] = player; MenuSink(2, (int)this); return g_ssSink[18] != 0; }
bool CInput::MenuDown(char player) { g_ssSink[16] = player; MenuSink(3, (int)this); return g_ssSink[19] != 0; }
bool CInput::MenuLeft(char player) { g_ssSink[16] = player; MenuSink(4, (int)this); return g_ssSink[21] != 0; }
bool CInput::MenuRight(char player) { g_ssSink[16] = player; MenuSink(5, (int)this); return g_ssSink[22] != 0; }

// 0xEA640 C_vt_003AB520::Release (slot 1, called directly): this=ECX.
void C_vt_003AB520::Release() { ((CSsPinned *)this)->Touch(); }
void C_vt_003AB520::Slot0(int arg) { g_ssSink[1] = arg; }
void C_vt_003AB520::SelectPrev() { ALIGN_NEED(); g_ssSink[2] = ((char *)this)[0x64]; g_ssClob(); }
void C_vt_003AB520::SelectNext() { ALIGN_NEED(); g_ssSink[3] = ((char *)this)[0x65]; g_ssClob(); }
// 0xCB010 C_vt_003AB568::Next (this=EAX) and 0xCB040 Refresh (this=EBX, kept): both return EDX:EAX.
CgsID C_vt_003AB568::Next()
{
    ALIGN_NEED();
    g_ssSink[4] = (int)this;
    g_ssClob();
    return ((unsigned __int64)g_ssSink[5] << 32) | (unsigned)g_ssSink[6];
}
static int *volatile g_bfArr;
static volatile int g_bfN;
CgsID C_vt_003AB568::Refresh()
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
void C_vt_003AB568::Slot0(int arg) { g_ssSink[12] = arg; }
void C_vt_003AB568::Release() { g_ssSink[13] = 1; }

C_vt_003ABFB4 g_screenBFB4;         // keeps the vtable (and Slot0's declared convention) alive

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ALIGN_UNTRUSTED_CALL(g_screenBFB4.C_vt_003ABFB4::Slot0());
}

// The callers (0x69340 and the flow code) pass `this` on the stack.
extern "C" __declspec(dllexport) bool HarnessEntryShow()
{
    return ExtrasCredits().Show();
}
