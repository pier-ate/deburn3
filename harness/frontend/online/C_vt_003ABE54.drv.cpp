// Harness driver for src/frontend/online/C_vt_003ABE54.cpp.
#include "frontend/online/screens_C_vt_003ABE54.h"
#define SS_GLOBALS
#define SS_ALIGNED_CALLEE
#define SS_CDDD0
#define SS_POLL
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
// 0x988D0: this=EBX (kept), calls out.
void COnlineScreen3ABE54::Func_988D0()
{
    SS_ALIGNED_FRAME();
    char *p = (char *)this;
    int a = g_ssSink[9], b = g_ssSink[10];
    g_ssClob();
    g_ssSink[11] = p[1] + a + b;
    g_ssClob();
    g_ssSink[13] = p[2] + a + b;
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
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    SS_ALIGNED_FRAME();
    AlignedCaller(n);
    AlignedCaller2(n);
    CScreen *s = &g_screenKeyboard;
    s->Slot0();
}
