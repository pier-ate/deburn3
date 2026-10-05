// Harness driver for src/frontend/online/C_vt_003ABE54.cpp.
#include "frontend/online/screens_C_vt_003ABE54.h"
#define SS_GLOBALS
#define SS_ALIGNED_CALLEE
#define SS_CDDD0
#define SS_POLL
#define SS_PLAY
#define SS_PROMPTTEXTS
#include "../screens/screen_standins.h"

// 0xCCC90 C_vt_003AB5A0::Func_CCC90: this=ECX; calls out.
void C_vt_003AB5A0::Func_CCC90() { ((CSsPinned *)this)->Touch(); g_ssSink[14] = 1; }

// 0x983E0: this=EDI (kept), calls out.
void COnlineScreen3ABE54::Func_983E0()
{
    SS_ALIGNED_FRAME();
    char *p = (char *)this;
    g_ssClob();
    for (int i = 0; i < 4; i++) { g_ssClob(); g_ssSink[0] += p[i]; }
    g_ssSink[1] = p[5];
}
// 0x98680: this on the stack, ret 4.
void COnlineScreen3ABE54::Func_98680() { CONV_STACK_THIS(); CVec2 v(1.0f, 2.0f); g_ssAlignedPtr = &v; g_ssSink[2] = m_e0; g_ssClob(); }
// 0x98BC0: this=EAX, ECX unused, calls out (the tail of 0x988D0).
// 0x988D0's callees.
#include "common/xmmparam.h"
static void __fastcall MenuSink(int a, int b) { g_ssSink[20] = a + b; g_ssClob(); }
PIN_FUNC(MenuSink);
CRaceObj *volatile g_raceEsc = &g_race;
float g_fe_572104[16];
int g_buttonTextIds[10];
CPromptButtons g_promptButtons[8];
void *volatile g_promptEsc[] = { g_buttonTextIds, g_promptButtons };
void *volatile g_fe572104Esc = g_fe_572104;
bool CInput::MenuLeft(char player) { g_ssSink[16] = player; MenuSink(4, (int)this); return g_ssSink[21] != 0; }
bool CInput::MenuRight(char player) { g_ssSink[16] = player; MenuSink(5, (int)this); return g_ssSink[22] != 0; }
void CSfxPlayer::Func_141400() { m_enabled = false; g_ssClob(); }
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void C_vt_003AB4C8::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    SS_ALIGNED_FRAME();
    g_ssF[2] = scale;
    XmmBusy5();
    g_ssF[3] = scale;
    g_ssSink[6] = item + on;
    g_ssClob();
}
void COnlineScreen3ABE54::Slot1() {}
COnlineScreen3ABE54 g_screenKeyboard;

void AlignedCaller(int n)
{
    SS_ALIGNED_FRAME();
    if (n == 0)
        g_screenKeyboard.PollConfirm();     // called from Slot0's state handler (0x983BA)
    else
        g_screenKeyboard.ClearResult();     // called by the online flow (0x6D2AA, this in EAX)
}
void AlignedCaller2(int n)
{
    SS_ALIGNED_FRAME();
    g_widgetMgr.m_w0F40.Func_CDDD0(true, n);       // another of CDDD0's many callers
    g_screenKeyboard.ClearResult();
    g_screenKeyboard.PollConfirm();
}
static __declspec(noinline) void HarnessAligned(int n)
{
    SS_ALIGNED_FRAME();
    AlignedCaller(n);
    AlignedCaller2(n);
    CScreen *s = &g_screenKeyboard;
    s->Slot0();
}
static __declspec(noinline) void Call989F0()
{
    g_screenKeyboard.Func_989F0();      // 0x6D292 (this in EDI): not an aligned frame
}
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    HarnessAligned(n);
    Call989F0();
}
