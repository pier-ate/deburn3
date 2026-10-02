// Harness driver for src/frontend/render/render_001.cpp.
#include "frontend/feicons.h"

CVec4 g_feWhite;
CVec2 g_feButtonSizes[16];
static volatile int g_sink;
void DrawFeButtonSprite(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr + (int)ctx; }

CFeSpriteDef g_spr[8];
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, int id)
{
    CVec2 pivot(x, x), anchor(y, x);
    g_spr[id].SetupButton(&anchor, &pivot, id);
    g_spr[1].SetupButton(&anchor, &pivot, 3);
}
