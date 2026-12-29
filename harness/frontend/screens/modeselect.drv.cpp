// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/modeselect.cpp.
#define SS_GLOBALS
#define SS_R7B
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_F0EA0
#define SS_PLAY
#define SS_F1160
#include "frontend/screens/screen_standins.h"
#include "frontend/fecommon.h"
#include "screen_standins.h"
#include "../../../src/input/menuinput.cpp"
#include "../../../src/app/padcombo.cpp"

volatile int g_drvSink;
// The game takes the addresses of the SetCurrentScreen globals elsewhere (screens/newtrophy's driver).
void *volatile g_drvEscape[] = { &g_frontEndShared.m_screen, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_timer, &g_frontEndShared.m_phase, &g_frontEndShared.m_loading, &g_textBank };

// Callers like 0x6A0A0: set the cursor, then tail-jump with this in EAX.
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    ALIGN_PROVIDER();
    g_screenMgr.m_genericVSelect.m_cursor = n;
    g_drvSink = g_screenMgr.m_genericVSelect.Activate();
}

// ---- the driver of cheats.cpp until q2x (tools/filemerge.py) ----
CB3GenericVSelectPage g_screen;
extern "C" __declspec(dllexport) void HarnessEntry_cheats()
{
    CScreen *s = &g_screen;
    s->Update();
}
