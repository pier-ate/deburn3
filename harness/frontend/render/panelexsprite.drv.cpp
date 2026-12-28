// Harness driver for src/frontend/render/panelexsprite.cpp (shaped like render/boxsprite's driver).
#include "frontend/barsprites.h"

CVec2 g_barTipSize;
static volatile int g_sink;
void DrawFePanel(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr + (int)ctx; }
#include "common/pin.h"
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_sink = (int)spr - (int)ctx; }
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr ^ (int)ctx; }

CFeSpriteSetup g_spr[2];
CVec4 g_colour;
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, float t)
{
    CVec2 size(x, y), pivot(0.0f, 0.0f), anchor(t, x);
    g_spr[0].SetupPanelEx(&anchor, &pivot, &size, (int)t, 0x1b);
    CVec2 size2(y, y), pivot2(0.5f, t), anchor2(x, 0.5f);
    g_spr[1].SetupPanelEx(&anchor2, &pivot2, &size2, (int)x, 0);
}
