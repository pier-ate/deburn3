// Harness driver for src/app/app_002.cpp.
#include "app/appstate.h"

bool g_reqPauseOn, g_reqPause, g_reqPauseHold, g_reqPauseState, g_reqPauseOff, g_reqShow;
int  g_420C60, g_420C5C;
AppCallback g_appCallback;
CAppState g_app;                        // 0x004A4B90

static void (*volatile g_opaque)();
static volatile int g_sink;
void ResetDebugDisplay(CDebugDisplay *d) { g_sink = (int)d; g_opaque(); }
void AppCallback14470() { g_opaque(); }

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i)
        g_app.Init();                   // 0x15C56: mov esi,0x4A4B90
    else
        ApplyPauseRequests(&g_app);     // 0x16623: mov eax,0x4A4B90
}
