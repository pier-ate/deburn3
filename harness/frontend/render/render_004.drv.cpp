// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/render/render_004.cpp.
#include "render/eatrax.h"
#include "frontend/feicons.h"
#include "frontend/C_vt_003AB5D8.h"

CFont *g_font;
static void (*volatile g_clob)();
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
// 0x58F80 calls it with the text in EAX and the flags pushed.
extern "C" __declspec(dllexport) void HarnessEntry(const unsigned short *text, unsigned char flags, CFeSprite *spr, const CVec2 *pos, const CVec4 *c1, const CVec4 *c2, float h, float sc, float mw, const CVec2 *pivot)
{
    spr->SetText(pos, c1, c2, h, sc, flags, mw, pivot, text);
    g_widthSink = MeasureFeText(text, flags | 0x40);
    CallRects(spr, (void *)text);
    CallStrip(spr, (void *)text);
}
