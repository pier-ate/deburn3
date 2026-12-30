// Harness driver for src/hud/crashtimer.cpp (countdown widget).
#include "hud/countdownwidget.h"
#include "hud/signstyle.h"
#include "frontend/feicons.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;                  // 0x004A71A0 (current, sub)
float          g_hudGridBottom, g_hudGridTop;
CB3HUDManager g_hudManager;
CVec2          g_hudAnchors[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CGtTexture      *g_2dTexture, *g_2dBoundTexture, *CB3HUDComponent::mpHUDAftertouchTexture;
unsigned int   g_2dBatchCount;

SHudSignStyle  g_signStyle[3];          // 0x0054F510
void DrawFeCaptionTextB(CFeSpriteDef *spr, void *ctx) { ((CHudSprite *)spr)->v = 4.0f; }   // 0x1C5500

CB3HUDCrashTimer g_countdownWidget;     // 0x003FDF70
CB3HUDComponent *g_widget = &g_countdownWidget;
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i == 1)
        g_countdownWidget.Init(0, 0, 3, false);     // 0x53488: push 0; eax=3; ecx=0; edi=0
    else if (i == 2)
        g_countdownWidget.Init(0, 0, 3, true);      // 0x534BC
    g_widget->Update(g_dt);
}
