// Harness driver for src/cg1/render2d/render2d_005.cpp.
#include "cg1/fenode.h"
#include "frontend/fesprite.h"
#include "frontend/C_vt_003AB5D8.h"
#include "common/conv.h"
#include "common/pin.h"
#include "render/eatrax.h"

CFont *g_font;
static volatile int g_feSink[16];
static CVec2 *volatile g_feAligned;
static void DrawStub(CFeSpriteDef *spr, void *ctx) { g_feSink[0] = (int)spr; }
PFN_FeSpriteDraw const g_2dTextDraw[] = { DrawStub, DrawStub };
PFN_FeSpriteDraw const g_2dTextDrawB[] = { DrawStub, DrawStub };

// 0x1C0F50 stand-in: the width of a string in a font (font=EDI, text=EDX, XMM0; leaf, keeps XMM2).
static __declspec(noinline) float MeasureFontText(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}

// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14.
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text,
                                 PFN_FeSpriteDraw draw, float height)
{
    CONV_STACK(anchor);
    CONV_STACK(pivot);
    CONV_STACK(colour);
    CONV_STACK(text);
    CONV_STACK(draw);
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
}

static void (*volatile g_fp)();
static int g_sink;
void *volatile g_esc;

// 0x1C1670: this=ECX, one stack arg (ret 4); the real one has an aligned frame.
void CFeNode::ApplyClip(const CVec2 *clip)
{
    CVec4 aligned;
    g_esc = &aligned;
    g_esc = (void *)clip;
    g_sink = (int)pos.x;
    g_fp();
}
typedef void (CFeNode::*PFN_ApplyClip)(const CVec2 *);
PIN_METHOD(CFeNode, ApplyClip, PFN_ApplyClip);


// 0x1C75C0 Draw2DFlatRects: rects=EAX, colour=ECX, origin and count on the stack; reads its
// inputs and clobbers like the real one.
void Draw2DFlatRects(const CVec2 *rects, const CVec4 *colour, const CVec2 *origin, int count)
{
    CONV_STACK(origin);
    CONV_STACK(count);
    g_sink = (int)(rects->x + colour->x + origin->x) + count;
    g_fp();
}
// 0x1C23E0 / 0x1C5500: draw callbacks (address taken).
void DrawFeCaptionText(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr + 1; }
void DrawFeCaptionTextB(CFeSpriteDef *spr, void *ctx) { g_sink = (int)spr + 2; }
#include "frontend/widgets/fe_setimage.h"

PIN_FUNC(FeDrawIconTextAt);
CFeNodeOwner g_owner;
void *volatile harness_escape[] = {&g_owner};

// The game's callers of these helpers have 8-aligned frames (named CVec2 locals).
#define FE_ALIGNED_FRAME() CVec2 fe_v(1.0f, 2.0f); g_feAligned = &fe_v
static __declspec(noinline) void Call6(CFeSpriteDef *node, const unsigned short *text, CVec2 *v2, CVec4 *col, int style)
{ FE_ALIGNED_FRAME(); node->SetupStyledText(0.f, 0.f, g_feSink[0], 2, text, v2, v2, v2 + 1, col, g_font); }
static __declspec(noinline) void Call7(CFeSpriteDef *node, const unsigned short *text, CVec2 *v2, CVec4 *col, int style)
{ FE_ALIGNED_FRAME(); node->SetupStyledTextB(0.f, 0.f, g_feSink[2], 2, text, v2, v2, v2 + 1, col, g_font); }
static __declspec(noinline) void Call8(CFeSpriteDef *node, const unsigned short *text, CVec2 *v2, CVec4 *col, int style)
{ FE_ALIGNED_FRAME(); node->SetupCaptionText(0.f, 0.f, g_feSink[1], text, col, v2, v2 + 1, g_font, style); }
static __declspec(noinline) void Call9(CFeSpriteDef *node, const unsigned short *text, CVec2 *v2, CVec4 *col, int style)
{ FE_ALIGNED_FRAME(); node->SetupCaptionTextB(0.f, 0.f, g_feSink[3], text, col, v2, v2 + 1, g_font, style); }

extern "C" __declspec(dllexport) void HarnessEntry(int which, CFeSpriteDef *node, CVec2 *out, CFeIconData *data,
                                                   const unsigned short *text, CVec2 *v2, CVec4 *col, CFeNode *parent, int style, CFeSprite *spr)
{
    FE_ALIGNED_FRAME();
    switch (which) {
    case 0: FeFreeRootSprite(node); break;
    case 1: g_owner.SaveRect(); break;
    case 2: FeDrawIconTextAt(out, 0, data); break;
    case 3: g_sink = (int)parent->AddChild(); break;
    case 4: g_sink = (int)parent->AddChildAt(v2, v2 + 1, col); break;
    case 5: Draw2DSprite(spr, 0); break;
    case 6: Call6(node, text, v2, col, style); break;
    case 7: Call7(node, text, v2, col, style); break;
    case 8: Call8(node, text, v2, col, style); break;
    case 9: Call9(node, text, v2, col, style); break;
    case 10: g_sink = (int)MeasureFontAdvance(g_font, text); break;
    }
}
