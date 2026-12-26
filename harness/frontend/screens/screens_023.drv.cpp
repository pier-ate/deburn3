// Harness driver for src/frontend/screens/screens_023.cpp.
#define SS_GLOBALS
#define SS_R7B
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_F0EA0
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/C_vt_003AB4C0.h"

extern float g_fe_56C238;
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
void *volatile g_drvEscape[] = { &g_fe_46889C, &g_fe_56C238, &g_feFade.m_screen, &g_feFade.m_19fd, &g_feFade.m_startFlag, &g_feFade.m_timer, &g_feFade.m_phase, &g_textBank };
volatile int g_drvSink;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    // Caller 0x69B35 (C_vt_003AC158::OnMessage): this = &g_screenMgr.m_s2324 in EAX.
    g_screenMgr.m_s2324.Activate();
}
