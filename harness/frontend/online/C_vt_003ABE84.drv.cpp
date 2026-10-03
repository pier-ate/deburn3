// Harness driver for src/frontend/online/C_vt_003ABE84.cpp.
#include "frontend/online/screens_C_vt_003ABE84.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_ALIGNED_CALLEE
#include "online_standins.h"

void COnlineScreen3ABE84::Slot1() {}
COnlineScreen3ABE84 g_screenBE84;

// 0xB2860: this=EDI (kept), calls out.
void COnlineScreen3ABE84::Func_B2860()
{
    ONL_ALIGNED_FRAME();
    char *p = (char *)this;
    g_onlClob();
    for (int i = 0; i < 4; i++) { g_onlClob(); g_onlSink[0] += p[i]; }
    g_onlSink[1] = p[5];
}
// 0xB2B90: this on the stack, ret 4.
void COnlineScreen3ABE84::Func_B2B90() { CONV_STACK_THIS(); ONL_ALIGNED_FRAME(); g_onlSink[2] = m_650; g_onlClob(); }

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ONL_ALIGNED_FRAME();
    CScreen *s = &g_screenBE84;
    s->Slot0();
}
