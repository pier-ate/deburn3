// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/render/render_005.cpp.
#include "frontend/textsprite.h"
#include "render/graphicsmgr.h"

CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
void NullFunction() {}
// esc100: 0x1C7710 in the game's order (colour=ECX pinned by a shift count, corners=EAX stored first,
// origin/count/uvs on the stack). Was unresolved (/FORCE).
#include "cg1/twod.h"
#include "core/conv.h"
static void (*volatile g_clob)();
static volatile int g_poly[6];
int g_polyColourShift;
// esc676: Draw2DTexturedStrip = the real render2d_006.cpp body (r2d6 case file).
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
