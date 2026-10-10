// Harness driver for src/frontend/widgets/widgets_010.cpp.
#include "frontend/widgetmgr.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
#include "frontend/screenmgr.h"
#include "frontend/fetextpos.h"
#include "../../../src/net/net_004.cpp"
#define FE_FEFREE
#define FE_ALLOC
#define FE_SETUPTEXT
#include "widget_standins.h"
#include "common/align.h"
#include "common/xmmparam.h"
#include "core/textbank.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"

extern "C" int __cdecl _purecall() { return 0; }
// 0x1C1B20 stand-in (the real body of widget_standins.h's FE_FONTTEXT) that also clobbers XMM0-XMM3 like the
// original (EDC70 keeps its constant 1.0 in XMM4 across the call).
CFont *g_font;
static void DrawStub(CFeSpriteDef *spr, void *ctx) { g_feSink[0] = (int)spr; }
PFN_FeSpriteDraw const g_2dTextDraw[] = { DrawStub, DrawStub };
PFN_FeSpriteDraw const g_2dTextDrawB[] = { DrawStub, DrawStub };
static float MeasureFontText(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text,
                                 PFN_FeSpriteDraw draw, float height)
{
    float w = MeasureFontText(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    *(float *)&m_28 = 1.0f / w;
    float sw = w * height;
    CVec2 sz(sw, height);
    CVec2 off(pivot->x * sw, pivot->y * height);
    pos = CVec2(anchor->x - off.x, anchor->y - off.y);
    size = sz;
    this->colour = *colour;
    this->draw = draw;
    XmmBusy4();
}
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_feSink[2] = (int)spr; }
void DrawFeCaptionText(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_feSink[3] = (int)spr; }
int g_feScreenPhase;
CFeFade g_feFade;
CTextBank *g_textBank;
CFeTextBoxParams g_feTextBoxParams;
char g_feCameraTarget[16];
int g_feTextureId;
CFeHeapLayer *g_feHeapLayers;
// g_font is g_graphicsManager+0x10 (address-taken in the game): escaped, so the a10 arm's m_30 store stays
// above the g_font load as in 0xEDAF0 (m24).
void *volatile g_w010Escape[] = { &g_feHeapLayers, &g_feTextureId, &g_feTextBoxParams, &g_feFade, &g_textBank,
                                  &g_font };

void C_vt_003AB550::Slot0(int arg) {}
C_vt_003AB590 g_w590;
C_vt_003AB550 g_w550;

// esc36: 0xED960 (Slot0) is only reached through the vtable and realigns as a provider, so it is called
// from the non-aligned HarnessEntry; the aligned frame (+provider) that gives EDA80 its aligned entry
// lives in a separate noinline helper.
static __declspec(noinline) void AlignedCalls(int arg)
{
    FE_ALIGNED_FRAME();
    ALIGN_PROVIDER();                   // provides an aligned entry to EDA80 (R7b: dead push ecx pad)
    static const CVec2 v0(0, 168), v1(0.5f, 0.5f), v2(64, 112), v3(0, 0), v4(513, 113);
    g_w550.Func_EDC70(&v0, &v1, arg, 28.0f);
    g_w550.Func_EDA80(3, &v0, &v1, &v2, &v3, &v4, arg, 32.0f, true, 1.0f, 0x67, 0);
}
extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int arg)
{
    w->Slot0(arg);
    w->Release();
    g_w590.Slot0(arg);
    g_w590.Release();
    g_w550.Release();
    AlignedCalls(arg);
}
