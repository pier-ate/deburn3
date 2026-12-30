// Harness driver for src/hud/aftertouchicon.cpp (boost icon renderer).
#include "hud/hudwidget.h"

// Stand-ins for globals owned by other TUs.
CB3Game       g_game;                  // 0x004A71A0 (current, sub)
float          g_hudGridBottom, g_hudGridTop;
CB3HUDManager g_hudManager;
CVec2          g_hudAnchors[9];
int            g_language;
wchar_t        g_minusSign, g_decimalPoint;
extern CGtTexture *g_2dTexture;
CGtTexture *g_2dBoundTexture, *CB3HUDComponent::mpHUDAftertouchTexture;
unsigned int   g_2dBatchCount;

CHudSprite g_icon;

// 0x4FCA0 is only ever stored into CHudSprite::draw (hud/buttonprompt, 0x51583) and called through it.
HudDrawFn g_draw = HudDrawAftertouchDPad;

extern "C" __declspec(dllexport) void HarnessEntry(void *ctx)
{
    g_draw(&g_icon, ctx);
}
