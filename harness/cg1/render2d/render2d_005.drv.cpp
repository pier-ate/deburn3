// Harness driver for src/cg1/render2d/render2d_005.cpp.
#include "cg1/fenode.h"
#include "frontend/fesprite.h"
#include "frontend/C_vt_003AB5D8.h"
#include "common/conv.h"
#include "common/pin.h"
#include "render/eatrax.h"
#include "cg1/twod.h"
#include "common/align.h"
// Real d3d8ltcg.lib for D3DDevice_SetPalette (RULES 17).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED

CFont *g_font;
static volatile int g_feSink[16];
static CVec2 *volatile g_feAligned;
static void DrawStub(CFeSpriteDef *spr, void *ctx) { g_feSink[0] = (int)spr; }
PFN_FeSpriteDraw const g_2dTextDraw[] = { DrawStub, DrawStub };
PFN_FeSpriteDraw const g_2dTextDrawB[] = { DrawStub, DrawStub };

// 0x1C0F50 stand-in: the width of a string in a font (font=EDI, text=EDX, XMM0; leaf, keeps XMM2).
__declspec(noinline) float HudFontTextWidth(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}

static int g_sink;
static void *volatile g_esc2;
static void (*volatile g_fp)();
C2DTexture *g_2dTexture;
C2DTexture *g_2dBoundTexture;
unsigned int g_2dBatchCount;
CVec2 g_2dCorners[508], g_2dUVs[508];
CVec2 g_2dZero;                         // 0x004A42C0
void Flush2D() { g_fp(); g_2dBatchCount = 0; }
// 0x1C7430: corners=EAX, colour=ECX, three on the stack.
void Draw2DRects(const CVec2 *corners, const C2DColour *colour, const CVec2 *origin, int count, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_esc2 = (void *)corners;
    g_esc2 = (void *)colour;
    g_fp();
    g_esc2 = (void *)origin;
    g_esc2 = (void *)uvs;
    g_esc2 = (void *)count;
}
// 0x1C7710: corners=EAX, colour=ECX, three on the stack.
void Draw2DPoly(const CVec2 *corners, const CVec4 *colour, const CVec2 *origin, int count, const CVec2 *uvs)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs);
    ALIGN_NEED();
    g_esc2 = (void *)corners;
    g_esc2 = (void *)colour;
    g_fp();
    g_esc2 = (void *)origin;
    g_esc2 = (void *)uvs;
    g_esc2 = (void *)count;
}
// 0x1C1CB0 (spr=EAX, ctx on the stack) and 0x1C4FA0 (both on the stack): the rect builders.
int FeTextRectsA(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    CONV_STACK(ctx);
    ALIGN_NEED();
    g_esc2 = (void *)spr;
    g_esc2 = (void *)ctx;
    g_fp();
    return g_sink;
}
int FeTextRectsB(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    CONV_STACK(spr); CONV_STACK(ctx);
    ALIGN_NEED();
    g_esc2 = (void *)spr;
    g_esc2 = (void *)ctx;
    g_fp();
    return g_sink;
}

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
    case 11: ALIGN_TAKE(g_alignTaken = (void *)&Draw2DImage); break;
    case 12: ALIGN_TAKE(g_alignTaken = (void *)&Draw2DTextA); break;
    case 13: ALIGN_TAKE(g_alignTaken = (void *)&Draw2DTextB); break;
    case 14: ALIGN_TAKE(g_alignTaken = (void *)&Draw2DTextShadowA); break;
    case 15: ALIGN_TAKE(g_alignTaken = (void *)&Draw2DTextShadowB); break;
    case 10: g_sink = (int)MeasureFontAdvance(g_font, text); break;
    }
}
