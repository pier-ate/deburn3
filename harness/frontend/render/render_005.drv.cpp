// Harness driver for src/frontend/render/render_005.cpp.
#include "frontend/textsprite.h"

CFont *g_font;
static void (*volatile g_clob)();
void NullFunction() {}
void DrawTextSpriteCb(CTextSprite *spr, void *ctx) { g_clob(); }
void *volatile harness_escape[] = { (void *)&NullFunction, (void *)&DrawTextSpriteCb };

CVec2 g_pos, g_pivot;
extern "C" __declspec(dllexport) void HarnessEntry(CTextSprite *spr, const wchar_t *text, float h, float mw)
{
    g_pos.x = h;
    g_pos.y = mw;
    SetupTextSprite(spr, &g_pos, &g_pivot, 60.0f, text, 384.0f);
}
