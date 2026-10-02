// Harness driver for src/net/net_005.cpp (shaped like render_010's driver).
#include "net/fesprites.h"

CVec4 g_feWhite;
float g_barHeight;
static volatile int g_sink;
void DrawFePanel(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr + (int)ctx; }
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr - (int)ctx; }
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr ^ (int)ctx; }

CFeSpriteSetup g_spr[2];
CVec4 g_colour;
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, float t)
{
    CVec2 size(x, y), pivot(0.0f, 0.0f), anchor(t, x);
    g_spr[0].SetupBar(&anchor, &pivot, t, x - t, &g_colour, x + 1.0f);
    CVec2 pivot2(0.5f, t), anchor2(x, 0.5f);
    g_spr[1].SetupBar(&anchor2, &pivot2, y, t, &g_colour, y * 2.0f);
}
