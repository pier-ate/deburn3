// Harness driver for src/frontend/screens/raceintro.cpp.
#define SS_R7B                          // SetText/Refresh/D4700/SetHelp count as aligned callees (R7b)
#define SS_GLOBALS
#define SS_FADE
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_C4AC0
#define SS_CA090
#define SS_CA090_HELPEBX                // esc142: keeps SetHelp's this=EAX, help=EBX
#define SS_PLAY
#include "screen_standins.h"
#include "frontend/femode.h"
#include "assets/progressiondata.h"
#include "frontend/fescreen.h"
// 0x157720 FindCrashEventIndex: the real body (src/assets/assets_008.cpp, where it is `inline`; other files call the
// out-of-line copy). esc674: screen_standins.h's SS_FINDVEHICLE model (xor of the id halves + LEAF_CLOBBER) kept
// 0x722C0 at 13 (EAX/ECX/EDX roles around the call) while it matched in the whole-program link.
extern const CgsID g_crashEventIds[kNumCrashEventIds] = { 1 };
int FindCrashEventIndex(CgsID id)
{
    for (int i = 0; i < kNumCrashEventIds; i++)
        if (g_crashEventIds[i] == id)
            return i;
    return -1;
}
PIN_FUNC(FindCrashEventIndex);

volatile int g_drvSink;
// esc342: the screen state sits in the front-end object 0x557880 whose address the game takes
// (escapeaudit ADDR-TAKEN); escaped per driver, not in screen_standins.h (trades between TUs).
void *volatile g_esc342Fe[] = { &g_frontEndShared.m_screen, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase };

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    // Callers 0x66B70: this=ECX, closesItself=AL, b pushed.
    if (n == 1)
        g_drvSink = g_screenMgr.m_challengeInfo.Open(false, true);
    else
        g_drvSink = g_screenMgr.m_challengeInfo.Open(g_game.current->mode->HasRollingStart(), false);
}

// ---- the driver of screens_003.cpp until q2x (tools/filemerge.py) ----
void FeExitScreenWhenIdle();
extern "C" __declspec(dllexport) void HarnessEntry_screens_003(char *mode)
{
    if (!mode[0x54]) {
        FeExitScreenWhenIdle();
        mode[0x54] = 1;
    }
}
