// Harness driver for src/cg1/render2d/render2d_005.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "cg1/fenode.h"
#include "frontend/fedraw.h"
#include "frontend/fesprite.h"
#include "frontend/C_vt_003AB5D8.h"
#include "common/conv.h"
#include "common/pin.h"
#include "render/eatrax.h"
#include "cg1/twod.h"
#include "common/align.h"
#include "common/xmmparam.h"
#include "cg1/spheretree.h"
#include "frontend/screenmgr.h"
#include "frontend/fetextpos.h"
// Real d3d8ltcg.lib for D3DDevice_SetPalette (RULES 17).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED

CFont *g_font;
static volatile int g_feSink[16];
static CVec2 *volatile g_feAligned;
static void DrawStub(CFeSpriteDef *spr, void *ctx) { g_feSink[0] = (int)spr; }
PFN_FeSpriteDraw const g_2dTextDraw[] = { DrawStub, DrawStub };
PFN_FeSpriteDraw const g_2dTextDrawB[] = { DrawStub, DrawStub };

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
// 0x1C28E0: scale2=EAX, font=ECX, size=XMM0, scale=XMM3, four on the stack (caller-pop); 8-aligned frame.
const float g_2dTextAlign[4] = { 0.0f, 0.0f, 1.0f, 0.5f };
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
void *volatile g_esc;
struct CFeStyledCell;
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);
void FeDrawCellTextA(CVec2 *out, int unused, CFeStyledCell *cell);
void DrawFeCellTextXformA(const CVec2 *pos, const CVec2 *offset, int unused, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x1C3DB0
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x1C3750
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x1C3A80
void DrawFeCellTextFit(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeTextCell *cell);   // 0x1C4030
int InitPoolView2D(int size, int layers, CSpriteView *view);   // 0x1C17F0 (src: render2d_005.cpp)

// 0x1BEF30 CPool::Init: align=EAX, size=EBX, this=ESI, count/init/memory on the stack (ret 0xC).
static volatile int g_ret;
void CPool::Init(int align, int size, int count, const void *init, void *memory)
{
    CONV_STACK(count);
    CONV_STACK(init);
    CONV_STACK(memory);
    g_sink = align;
    m_block = (SPoolNode *)memory;
    m_count = count;
    m_free = (SPoolNode *)init;
    int t = g_ret;
    g_fp();
    m_stride = size;
    m_align = t;
    g_fp();
    m_align = size;
    m_count = t;
    m_free = (SPoolNode *)this;
    m_block = (SPoolNode *)this;
    g_ret = t;
    m_stride = (int)this;
}
static float g_tcF, g_tcF2;
// 0x1C1060 FeWrapLine: cursor=ECX, text=EDX, font=EDI, scale=XMM3, next and flag on the stack (ret 8).
static volatile int g_wrapSink[8];
static void (*volatile g_fpWrap)();
static __declspec(noinline) void __fastcall WrapSink(int a, int b) { g_wrapSink[0] = a; g_wrapSink[1] = b; }
void *volatile g_wrapSinkPin[] = { (void *)&WrapSink };
float __stdcall FeWrapLine(const unsigned short **cursor, const unsigned short *text, CFont *font, float scale,
                          const unsigned short **next, bool flag)
{
    CONV_STACK(next);
    CONV_STACK(flag);
    WrapSink((int)cursor, (int)text);
    int t = g_wrapSink[6];
    g_tcF = scale;
    XmmBusy3();
    g_tcF2 = scale;
    g_fpWrap();
    g_wrapSink[3] = (int)font;
    g_wrapSink[4] = (int)font + t;
    g_wrapSink[7] = t;
    g_wrapSink[6] = t + 1;
    XmmBusy6();
    *next = (const unsigned short *)g_wrapSink[5];
    return g_tcF2;
}

// 0x1C35B0 draw callback (address taken) and 0x1C4A60 (sprite=ESI, caller-pop; 8-aligned frame).
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr)
{
    ALIGN_NEED();
    g_fp();
    spr->m_28 = 0;
    g_fp();
    spr->m_2C = 0;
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
void *volatile harness_escape[] = {&g_owner, (void *)&FeDrawCellText, (void *)&FeDrawCellTextA};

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

struct CHudSprite;
void HudDrawFontText(CHudSprite *spr, void *ctx);

struct CFeTextBoxCtx;
void Draw2DTextBoxA(CFeSpriteDef *spr, CFeTextBoxCtx *ctx);
// Draw callbacks sit in a data table in the game (no aligned entry, R7c).
void Draw2DTextBoxShadowA(CFeSpriteDef *spr, CFeTextBoxCtx *ctx);     // 0x1C2D90
void Draw2DTextBoxOutlineA(CFeSpriteDef *spr, CFeTextBoxCtx *ctx);    // 0x1C3020
void *volatile g_textBoxPin[] = { (void *)&Draw2DTextBoxA, (void *)&Draw2DTextBoxShadowA, (void *)&Draw2DTextBoxOutlineA };

static __declspec(noinline) void EntryAligned(int which, CFeSpriteDef *node, CVec2 *out, CFeIconData *data,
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
    case 26: ALIGN_TAKE(g_alignTaken = (void *)&HudDrawFontText); break;
    case 27: ALIGN_TAKE(g_alignTaken = (void *)&Draw2DTextOutlineA); break;
    case 16: FontEqualiseDigits(g_font); break;
    case 40: DrawFontString(g_font, (const wchar_t *)text, v2->x, v2->y, col->x, (const float *)col); break;
    case 18: node->SetupRect(v2, v2 + 1, v2 + 2, col); break;
    case 19: FeTextCellSize(out, 0, (CFeTextCell *)data); break;
    case 20: ALIGN_TAKE(g_alignTaken = (void *)&FeTextCellSize); break;
    case 21: node->SetupAnchoredRect(v2, v2 + 1, out, v2 + 2, col); break;
    case 24: FeDrawCellText(out, 0, (CFeStyledCell *)data); break;
    case 25: FeDrawCellTextA(out, 0, (CFeStyledCell *)data); break;
    case 22: g_sink = (int)FeTextCharPos(node, out, style); break;
    case 23: g_sink = (int)FeTextCharSize(node, out, style); break;
    case 10: g_sink = (int)MeasureFontAdvance(g_font, text); break;
    case 41: DrawFeIconAnchored((const CFeImageBox *)data, (const CFeIconXform *)col, out, v2); break;
    case 42: DrawFeCellTextXformA(out, v2, g_sink, (const CFeIconXform *)col, (CFeStyledCell *)data); ALIGN_TAKE(g_alignTaken = (void *)&DrawFeCellTextXformA); break;
    case 43: DrawFeCellTextFit(out, v2, (unsigned short *)text, (const CFeIconXform *)col, (CFeTextCell *)data); ALIGN_TAKE(g_alignTaken = (void *)&DrawFeCellTextFit); break;
    case 44: DrawFeCellFitB(out, v2, (unsigned short *)text, (const CFeIconXform *)col, (CFeStyledCell *)data); ALIGN_TAKE(g_alignTaken = (void *)&DrawFeCellFitB); break;
    case 45: DrawFeCellFitA(out, v2, (unsigned short *)text, (const CFeIconXform *)col, (CFeStyledCell *)data); ALIGN_TAKE(g_alignTaken = (void *)&DrawFeCellFitA); break;
    case 28: DrawFeIcon(out, v2, g_sink, (int)col, (CFeIconRow *)data); ALIGN_TAKE(g_alignTaken = (void *)&DrawFeIcon); break;
    }
}

// InitPoolView2D's real caller has no aligned frame: call it from an unaligned entry (RULES R7d).
extern "C" __declspec(dllexport) void HarnessEntry(int which, CFeSpriteDef *node, CVec2 *out, CFeIconData *data,
                                                   const unsigned short *text, CVec2 *v2, CVec4 *col, CFeNode *parent, int style, CFeSprite *spr)
{
    if (which == 17)
        g_sink = InitPoolView2D((int)node, style, (CSpriteView *)parent);
    else
        EntryAligned(which, node, out, data, text, v2, col, parent, style, spr);
}
