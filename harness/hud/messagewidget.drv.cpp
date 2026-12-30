// Harness driver for src/hud/messagewidget.cpp (message widget).
#include "hud/messagewidget.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;                  // 0x004A71A0 (current, sub)
float          g_hudGridBottom, g_hudGridTop;
CB3HUDManager g_hudManager;
CVec2          g_hudAnchors[9], g_hudSlideDirs[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
CGtTexture      *g_2dTexture, *g_2dBoundTexture, *CB3HUDComponent::mpHUDAftertouchTexture;
unsigned int   g_2dBatchCount;

float *volatile g_timeStepAddr = &g_timeStep;   // the game takes its address somewhere

CMessageWidget g_messageWidget;         // 0x003FE4B8 (owned by the HUD manager TU)
CB3HUDComponent *g_widget = &g_messageWidget;
float g_dt;

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    g_widget->Update(g_dt);             // vtable slot 0
}
