// Harness driver for src/frontend/render/render_007.cpp.
#include "frontend/feicons.h"

C2DTexture *g_feIconTextures[200];
int       g_feIconRemap[64];

C2DTexture *volatile g_icon[4];
static volatile int g_sink;
void DrawFeIconSprite(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr + (int)ctx; }
CVec4 g_col;
CFeSpriteDef g_spr[2];
extern "C" __declspec(dllexport) void HarnessEntry(int id, int kind, char *p)
{
    // 0xBEA4F: id in ESI, kind from a struct
    g_icon[0] = GetFeIcon(id, *(int *)(p + 0x234));
    g_icon[1] = GetFeIcon(id + 1, 2);
    CVec2 size(1.0f, 2.0f), pivot(0.0f, 0.0f), anchor(3.0f, 4.0f);
    g_spr[0].SetupIcon(&anchor, &pivot, &size, id, kind, &g_col, true);
}
