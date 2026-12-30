// Harness driver for src/hud/crashstyle.cpp (Crash Breaker widget).
#include "hud/crashbreakerwidget.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;                  // 0x004A71A0 (current, sub)
float          g_hudGridBottom, g_hudGridTop;
CB3HUDManager g_hudManager;
CVec2          g_hudAnchors[9], g_hudSlideDirs[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CGtTexture      *g_2dTexture, *g_2dBoundTexture, *CB3HUDComponent::mpHUDAftertouchTexture;
unsigned int   g_2dBatchCount;

CB3CrashScore *g_breakerStatePtr;
class CB3CrashScore { public: int pad[4]; };

CB3HUDCrashStyle g_crashBreaker;     // 0x003FDF10 (owned by the HUD manager TU)
CB3HUDComponent *g_widget = &g_crashBreaker;
// esc506: g_padTime's address escapes in the game (0x4F220 reloads it after the m_size/m_centre stores)
void *volatile g_escPadTime = &g_padTime;
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i)
        g_crashBreaker.Init(0, 3, 2);   // 0x533B8: push this; edx=0; ecx=3; eax=2
    g_widget->Update(g_dt);             // vtable slot 0
}
