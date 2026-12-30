// Harness driver for src/hud/timer.cpp (start-timer widget, title text).
#include "hud/timerwidget.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;                  // 0x004A71A0 (current, sub)
float          g_hudGridBottom, g_hudGridTop;
CB3HUDManager g_hudManager;
CVec2          g_hudAnchors[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CGtTexture      *g_2dTexture, *g_2dBoundTexture, *CB3HUDComponent::mpHUDAftertouchTexture;
unsigned int   g_2dBatchCount;

CB3HUDTimer g_timerWidget;            // 0x003FDFA8 (owned by the HUD manager TU)

CB3HUDComponent *g_widget = &g_timerWidget;
float g_dt;
wchar_t g_titleBuf[64];
const wchar_t *g_titleSrc;
int g_titleSize;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    if (i == 1)
        g_timerWidget.Init(0, 7, 1, false);     // 0x52D2C: push 0; eax=1; ecx=7; edx=0; esi=this
    else if (i == 2)
        FormatTitleText(g_titleBuf, g_titleSrc, g_titleSize, i == 3);
    g_widget->Update(g_dt);             // Update is only reached through the vtable
}
