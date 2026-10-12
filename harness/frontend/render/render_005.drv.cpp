// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/render/render_005.cpp.
#include "frontend/textsprite.h"

CFont *g_font;
void NullFunction() {}
// DrawTextSpriteCb (0xF8B90) and BuildTextSpriteStrip (0xF86A0) are the real (draft) bodies in the source
// file (p559); their 2D-library callees are left unresolved.
void *volatile harness_escape[] = { (void *)&NullFunction };

CVec2 g_pos, g_pivot;
extern "C" __declspec(dllexport) void HarnessEntry(CTextSprite *spr, const wchar_t *text, float h, float mw)
{
    g_pos.x = h;
    g_pos.y = mw;
    SetupTextSprite(spr, &g_pos, &g_pivot, 60.0f, text, 384.0f);
}
