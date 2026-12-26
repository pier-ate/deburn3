// Harness driver for src/frontend/screens/screens_012.cpp.
#define SS_GLOBALS
#define SS_R7B
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_F0EA0
#define SS_CD350
#define SS_CD350_SCRATCH
#include "screen_standins.h"

// g_fe_56B1D4: defined in src/frontend/screens/screens_012.cpp (tools/datadefs.py)
CVec2f g_fe_407888;
CVec2f g_fe_570D40;
// f42h: the two tally numbers (0x4D4960) are read through game/teamcrashtally.h's view of g_game.crashSetup2P.
volatile int g_drvSink;
// The game takes the addresses of the SetCurrentScreen globals elsewhere (screens_001's driver).
void *volatile g_drvEscape[] = { &g_feFade.m_screen, &g_feFade.m_startFlag, &g_feFade.m_timer, &g_feFade.m_phase, &g_feFade.m_19fd, &g_textBank };

// esc158: a second Activate site (the game has five, 0x6C849-0x6C895).
__declspec(noinline) void ActivateAgain(int n)
{
    g_screenMgr.m_s30D0.m_cursor = n + 1;
    g_drvSink = g_screenMgr.m_s30D0.Activate() + 1;
}

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    ALIGN_PROVIDER();
    ActivateAgain(n);
    // Callers 0x6C720 (jmp): this = &g_screenMgr.m_s30D0 in EAX after setting m_cursor.
    g_screenMgr.m_s30D0.m_cursor = n;
    g_drvSink = g_screenMgr.m_s30D0.Activate();
}
