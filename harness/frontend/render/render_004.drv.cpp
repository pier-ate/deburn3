// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/render/render_004.cpp.
#include "render/eatrax.h"
#include "frontend/feicons.h"
#include "frontend/C_vt_003AB5D8.h"
#include "render/graphicsmgr.h"

CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
static void (*volatile g_clob)();
// esc100: 0x1C7710 / 0x1C7430 in the game's order (colour=ECX pinned by a shift count, corners=EAX stored
// first, origin/count/uvs on the stack; Draw2DRects has an `and esp,-8` frame). Were unresolved (/FORCE).
#include "core/conv.h"
#include "common/align.h"
#include "frontend/textsprite.h"
#include "cg1/twod.h"
static volatile int g_poly[6];
int g_polyColourShift, g_rectsColourShift;
// esc676: Draw2DTexturedStrip = the real render2d_006.cpp body (r2d6 case file).
// esc676: Draw2DRects = the real render2d_006.cpp body (r2d6 case file).
// 0xF7C20 / 0xF6DC0 draw callbacks (their addresses are taken: cdecl) and 0x20CD0.
void FeTextDrawA(CFeSprite *spr, void *ctx);   // src (p567)
void FeTextDrawB(CFeSprite *spr, void *ctx);   // src (p567)
void NullFunction() {}
static void (*volatile g_cbPin[3])(CFeSprite *, void *) = { FeTextDrawA, FeTextDrawB, (void (*)(CFeSprite *, void *))NullFunction };
float g_pad;
float g_widthSink;
// (q31x) Unused: without some bytes in front of g_2dScratch the constant of 0x57254C lies exactly where g_2dCorners[-4] would be, and the
// comparison of 0xF8B90's addresses takes the two for one. Uninitialised globals are ordered by a hash of the name
// (docs/research/bss-order.md): this one comes right before g_2dScratch.
// It is as large because the large ones come last.
extern S2dScratch g_spare119;
S2dScratch g_spare119;
void *volatile harness_escape_spare[] = { &g_spare119 };
S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]
void *volatile g_pin2d[] = { g_2dCorners, g_2dUVs };
// esc690 (tools/escadd.py --each): g_graphicsManager.m_font escapes as in the whole-program link (FeTextDrawA 0xF7C20 700 -> 631,
// FeTextDrawB 0xF6DC0 1098 -> 1040 = their ltcgfull scores per esc676; nothing else moves).
void *volatile g_escFont690[] = { &g_graphicsManager.m_font };
struct SFeTextTail;
int BuildFeTextRects(CFeSprite *spr, SFeTextTail *tail);   // 0xF6B40 (spr=EAX, tail on the stack; src)
// 0xF6E2E (FeTextDrawB): count = BuildFeTextRects(spr, tail).
static __declspec(noinline) void CallRects(CFeSprite *spr, void *ctx)
{
    g_widthSink = (float)BuildFeTextRects(spr, (SFeTextTail *)ctx);
}
int BuildFeTextStrip(CFeSprite *spr, SFeTextTail *tail);   // 0xF7710 (spr=EAX, tail on the stack; src, p560)
// 0xF7C97 (FeTextDrawA): count = BuildFeTextStrip(spr, tail).
static __declspec(noinline) void CallStrip(CFeSprite *spr, void *ctx)
{
    g_widthSink = (float)BuildFeTextStrip(spr, (SFeTextTail *)ctx);
}
// esc455: MeasureFeText 0xF67B0 is not AE in the game (`and esp,-8` for its CVec2; its callers 0x58F80 and
// SetText are realign16). Since esc440/esc453 made CallRects/CallStrip NEED, HarnessEntry is an `and esp,-8`
// provider, and its direct calls to SetText and MeasureFeText gave MeasureFeText an aligned entry (15 -> 52).
// Both calls go through helpers reached only by data-initialised pointers (no aligned edge).
static __declspec(noinline) void CallSetText(const unsigned short *text, unsigned char flags, CFeSprite *spr,
                                             const CVec2 *pos, const CVec4 *c1, const CVec4 *c2, float h, float sc,
                                             float mw, const CVec2 *pivot)
{
    spr->SetText(pos, pivot, c1, c2, h, sc, text, flags, mw);
}
static void (*volatile g_setTextPin)(const unsigned short *, unsigned char, CFeSprite *, const CVec2 *, const CVec4 *,
                                     const CVec4 *, float, float, float, const CVec2 *) = CallSetText;
// 0x58F80 calls it with the text in EAX and the flags pushed.
static __declspec(noinline) void CallMeasure(const unsigned short *text, unsigned char flags)
{
    g_widthSink = MeasureFeText(text, flags | 0x40);
}
static void (*volatile g_measurePin)(const unsigned short *, unsigned char) = CallMeasure;
extern "C" __declspec(dllexport) void HarnessEntry(const unsigned short *text, unsigned char flags, CFeSprite *spr, const CVec2 *pos, const CVec4 *c1, const CVec4 *c2, float h, float sc, float mw, const CVec2 *pivot)
{
    g_setTextPin(text, flags, spr, pos, c1, c2, h, sc, mw, pivot);
    g_measurePin(text, flags);
    CallRects(spr, (void *)text);
    CallStrip(spr, (void *)text);
}

// ---- the driver of render_005.cpp before the merge (tools/filemerge.py) ----
void NullFunction();
// esc676: Draw2DTexturedStrip = the real render2d_006.cpp body (r2d6 case file).
// DrawTextSpriteCb (0xF8B90) and BuildTextSpriteStrip (0xF86A0) are the real (draft) bodies in the source
// file (p559); their 2D-library callees are left unresolved.
void *volatile harness_escape[] = { (void *)&NullFunction };

CVec2 g_pos, g_pivot;
extern "C" __declspec(dllexport) void HarnessEntry_render_005(CTextSprite *spr, const wchar_t *text, float h, float mw)
{
    g_pos.x = h;
    g_pos.y = mw;
    SetupTextSprite(spr, &g_pos, &g_pivot, 60.0f, text, 384.0f);
}
