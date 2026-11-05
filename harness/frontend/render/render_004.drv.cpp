// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/render/render_004.cpp.
#include "render/eatrax.h"
#include "frontend/feicons.h"
#include "frontend/C_vt_003AB5D8.h"

CFont *g_font;
static void (*volatile g_clob)();
// esc100: 0x1C7710 / 0x1C7430 in the game's order (colour=ECX pinned by a shift count, corners=EAX stored
// first, origin/count/uvs on the stack; Draw2DRects has an `and esp,-8` frame). Were unresolved (/FORCE).
#include "core/conv.h"
#include "common/align.h"
static volatile int g_poly[6];
int g_polyColourShift, g_rectsColourShift;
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
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_poly[0] = (int)corners;
    g_rectsColourShift <<= (int)colour;
    g_clob();
    g_poly[2] = (int)origin + count + (int)uvs;
}
// 0xF7C20 / 0xF6DC0 draw callbacks (their addresses are taken: cdecl) and 0x20CD0.
void FeTextDrawA(CFeSprite *spr, void *ctx);   // src (p567)
void FeTextDrawB(CFeSprite *spr, void *ctx);   // src (p567)
void NullFunction() {}
static void (*volatile g_cbPin[3])(CFeSprite *, void *) = { FeTextDrawA, FeTextDrawB, (void (*)(CFeSprite *, void *))NullFunction };
float g_pad;
float g_widthSink;
CVec2 g_2dCorners[508], g_2dUVs[508];     // 0x0049FAD0, 0x004A0AB0
void *volatile g_pin2d[] = { g_2dCorners, g_2dUVs };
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
    spr->SetText(pos, c1, c2, h, sc, flags, mw, pivot, text);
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
