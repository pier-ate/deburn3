// Harness driver for src/frontend/online/C_vt_003ABE54.cpp.
#include "frontend/online/screens_C_vt_003ABE54.h"
#define SS_GLOBALS
#define SS_ALIGNED_CALLEE
#define SS_CDDD0
#define SS_POLL
#include "../screens/screen_standins.h"

// 0xCCC90 C_vt_003AB5A0::Func_CCC90: this=ECX; calls out.
void C_vt_003AB5A0::Func_CCC90() { ((CSsPinned *)this)->Touch(); g_ssSink[14] = 1; }

void COnlineScreen3ABE54::Slot0() {}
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
    AlignedCaller(n);
    AlignedCaller2(n);
}
