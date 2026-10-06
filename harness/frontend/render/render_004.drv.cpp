// Harness driver for src/frontend/render/render_004.cpp.
#include "render/eatrax.h"
#include "frontend/feicons.h"
#include "frontend/C_vt_003AB5D8.h"

CFont *g_font;
static void (*volatile g_clob)();
// 0xF7C20 / 0xF6DC0 draw callbacks (their addresses are taken: cdecl) and 0x20CD0.
void FeTextDrawA(CFeSprite *spr, void *ctx) { g_clob(); }
void FeTextDrawB(CFeSprite *spr, void *ctx) { g_clob(); }
void NullFunction() {}
static void (*volatile g_cbPin[3])(CFeSprite *, void *) = { FeTextDrawA, FeTextDrawB, (void (*)(CFeSprite *, void *))NullFunction };
float g_pad;
float g_widthSink;
// 0x58F80 calls it with the text in EAX and the flags pushed.
extern "C" __declspec(dllexport) void HarnessEntry(const unsigned short *text, unsigned char flags, CFeSprite *spr, const CVec2 *pos, const CVec4 *c1, const CVec4 *c2, float h, float sc, float mw, const CVec2 *pivot)
{
    spr->SetText(pos, c1, c2, h, sc, flags, mw, pivot, text);
    g_widthSink = MeasureFeText(text, flags | 0x40);
}
