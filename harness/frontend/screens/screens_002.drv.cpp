// Harness driver for src/frontend/screens/screens_002.cpp.
#define SS_R7B                          // SetText/Refresh/D4700/SetHelp count as aligned callees (R7b)
#define SS_GLOBALS
#define SS_FADE
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_C4AC0
#define SS_CA090
#define SS_CA090_HELPEBX                // esc142: keeps SetHelp's this=EAX, help=EBX
#define SS_FINDVEHICLE
#include "screen_standins.h"
#include "frontend/femode.h"
#include "assets/vehicledb.h"

bool g_fe_5A3759;
CFeHelpText g_fe_46889C;
volatile int g_drvSink;
// esc342: the screen state sits in the front-end object 0x557880 whose address the game takes
// (escapeaudit ADDR-TAKEN); escaped per driver, not in screen_standins.h (trades between TUs).
void *volatile g_esc342Fe[] = { &g_feCurrentScreen, &g_feFlag_55927F, &g_feScreenTimer, &g_feScreenPhase };

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    // Callers 0x66B70: this=ECX, canRestart=AL, b pushed.
    if (n == 1)
        g_drvSink = g_screenMgr.m_s0C0C.Open(false, true);
    else
        g_drvSink = g_screenMgr.m_s0C0C.Open(g_game.current->mode->CanRestart(), false);
}
