// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/render/render_005.cpp.
#include "frontend/textsprite.h"

CFont *g_font;
void NullFunction() {}
// esc100: 0x1C7710 in the game's order (colour=ECX pinned by a shift count, corners=EAX stored first,
// origin/count/uvs on the stack). Was unresolved (/FORCE).
#include "cg1/twod.h"
#include "core/conv.h"
static void (*volatile g_clob)();
static volatile int g_poly[6];
int g_polyColourShift;
void Draw2DTexturedStrip(const CVec4 *colour, const CVec2 *origin, const CVec2 *corners, int count,
                         const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    g_poly[0] = (int)corners;
    g_polyColourShift <<= (int)colour;
    g_clob();
    g_poly[2] = (int)origin;
    g_poly[3] = count;
    g_poly[4] = (int)uvs;
}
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
