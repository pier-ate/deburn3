// Front-end widget CB3HelpBarComponent (config/tu_split.csv tu 299, 0xC9870-0xCAE70, .CRT$XCU segment
// 284: headers H1 H2 H3 H5 H4 H6). 13 functions; only Release is decompiled so far.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"

const float krIconSlant = 0.6f;

#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/inobject.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "core/vec2.h"
#include "core/conv.h"
#include <float.h>
#include "core/vec4.h"
#include "hud/hudwidget.h"
#include "frontend/fetext.h"
#include "frontend/C_vt_003AB5D8.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "debug/entitymgr.h"
#include "cg1/twod.h"
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 298 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krHelpBarHeight   = 32.0f;
const float krHelpTextSize    = 28.0f;
const float krHelpIconGap     = 15.0f;
const float krHelpTextGap     = 20.0f;
const float krHelpTextStretch = 1.25f;
const float krHelpBoxMargin   = 100.0f;
const float krHelpBoxHeight   = 28.0f;
const float krFadeInShare     = 0.8f;
const float krHalf            = 0.5f;
const float krFullScale       = 1.0f;

extern const float krHelpMidX = krMenuTotalWidth * 0.5f;                // 0x00570868 320
extern const float krHelpBarBaseY = krLayoutSizeY - 80.0f;              // 0x00570848 400
extern const float krHelpBarSizeX = krMenuTotalWidth - 32.0f;           // 0x0057087C 608
const CVec2 kInvBarExtent(1.0f / krHelpBarSizeX, 1.0f / krHelpBoxHeight); // 0x00407300 0.00164474
const float krIconScaleX = krIconSlant;                                 // 0x005708C4 0.6
const float krHelpSlideDuration = krFontScaleX;                         // 0x00570814 0.4

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants298(float r) { return r * krHelpIconGap + r * krHelpTextGap + r * krHelpBoxMargin + r * krHelpBarHeight + r * krFullScale; }

// The help box sprite's layout (a text sprite of the 2D library; only what is set here).
struct CFeHelpBox
{
    CVec2                 pos;          // +0x00
    CVec2                 size;         // +0x08
    CVec4                 colour;       // +0x10
    const unsigned short *text;         // +0x20
    float                 m_24;         // +0x24 text offset
    float                 width;        // +0x28 text width
    float                 m_2C;         // +0x2C
    char                  m_30[0x3C - 0x30];
    PFN_FeSpriteDraw      draw;         // +0x3C

    void Setup(const unsigned short *text, bool a, bool b, float c);    // 0x000C9870
};

void DrawHelpBox(CFeSpriteDef *spr, void *ctx);     // 0x000C9990
// hud/hudwidget.h declares a different `struct CFont`, so the bitmap font's texture (render/eatrax.h
// CFont +0x04) is read through this view.
struct CFontView
{
    int         m_00;
    C2DTexture *texture;                // +0x04
};
// 0x407300. x is 0.0 in the image and 1/608 (1 / the help box width g_fe_57087C) after the .CRT$XCU initialisers
// (xcu_snapshot, mvploop10); with 0 the help text never advances and DrawHelpBox loops forever.
static CVec2 s_helpScale(1.0f / 608.0f, 1.0f / 28.0f);

// FUNCTION: 0x000c9870
// (esc245: matches once the driver stops escaping g_fe_570868: the game loads it after the box stores, so its
// address is not taken anywhere; escaped, our load moved one instruction earlier, score 6.)
void CFeHelpBox::Setup(const unsigned short *text, bool a, bool b, float c)
{
    CONV_STACK(text);
    CONV_STACK(c);
    CFeHelpBox *box = this;
    float cy = krHelpBarBaseY + 32.0f;      // the bar's height; a literal here and in HelpDropY: the value's address is the pool's (q24x)
    CVec2 size(krHelpBarSizeX, krHelpTextSize);
    float adv = MeasureFontAdvance(g_graphicsManager.m_font, text);
    box->m_2C = c;
    box->text = text;
    box->width = adv * krHelpTextSize + c;
    if (a)
        box->m_24 = b ? (adv * krHalf + size.x) * 0.01f : 0.0f;
    CVec2 pivot(0.5f, 0.5f);
    CVec2 off = pivot * size;
    CVec2 anchor(krHelpMidX, cy);
    box->pos = anchor - off;
    box->size = size;
    box->colour = g_feFade.m_colour30;
    box->draw = DrawHelpBox;
}

// FUNCTION: 0x000c9990
// Draw callback of the help box sprite: scrolls the text (ctx: text, offset, width) across the box
// in lines laid out by 0xC9B00, binds the font's texture and draws the glyph rectangles of each.
void DrawHelpBox(CFeSpriteDef *spr, void *ctxp)
{
    CFeHelpCtx *ctx = (CFeHelpCtx *)ctxp;
    float boxW = krHelpBarSizeX;
    CVec2 scale = spr->size * s_helpScale;
    CVec2 box = spr->pos + spr->size;
    const unsigned short *text = ctx->text;
    float off = ctx->offset * g_k3A2928 - boxW;
    if (off > boxW) {
        float period = ctx->width;
        off -= (float)(int)(off / period) * period;
    }
    CVec2 pos(spr->pos.x - scale.x * off, spr->pos.y);
    for (;;) {
        int n = FeHelpLayoutLine(&scale, &pos, &text, spr, ctx);
        if (pos.x > spr->pos.x) {
            if (n > 0) {
                Set2DTexture(((CFontView *)g_graphicsManager.m_font)->texture);
                CVec2 origin(0.0f, 0.0f);
                Draw2DTexturedStrip(&spr->colour, &origin, g_2dCorners, n, g_2dUVs);   // the strip 0x1C7710 (call 0xC9AD5)
            }
            if (pos.x > box.x)
                break;
        }
    }
}


// render/eatrax.h's CFontGlyph/CFont layout (this TU sees hud/hudwidget.h's CFont).
struct SGlyph { CVec2 uv, uvSize, offset; float advance; unsigned short code; };
struct SFont
{
    int m_00; void *texture; CVec2 texSize; char pad10[0xC]; SGlyph *last; SGlyph *buckets[128];
    const SGlyph *Find(unsigned short ch) const
    {
        const SGlyph *gl = buckets[ch & 0x7F];
        while (gl->code != ch && gl != last)
            gl++;
        return gl;
    }
};

// One corner of a glyph quad from the x of one point and the y of another (h12w: two member stores in an
// inline: the x goes through a GPR and the y through an XMM register, as in the game).
static __forceinline void SetCorner(CVec2 &p, float x, float y)
{
    p.x = x;
    p.y = y;
}

// FUNCTION: 0x000c9b00 FeHelpLayoutLine (MATCH in the harness since m12w, 8 -> 0: `float &x3 = c[3].x;` in front of `c[0] = c[1]`, as in 0x1C1CB0 / 0x4E960; plain C++. Older: m10w 8 unchanged, 12 forms (named corners, equal arms on c[2] / c[3], `+=` for the slants). h12w 526 -> 8 (295 insns both): (1) the mixed corners go through
// SetCorner; (2) one `break` for all three loop exits and one `if (*t == 0) {rewind; return n;}` after the loop;
// (3) c, u advanced before n, u declared before baseline, c before n; (4) `!(uv.x >= 0)` for the space test (the game's
// jb, not ja); (5) no CONV_STACK pins. Left: 4 rows, two orders between the c+3 pointer (EDI) and the c+2 one (EBX):
// their initialisation at 0xC9C00 and their `add r,0x28` at 0xC9DEB; every other statement order, operand order, a
// CVec2 reference for c[3] and SetCorner by reference are 8 or worse. Older: w60f (stays 543, analysis only): w60f's dome lesson (BuildEffectDome 0x32020: separate walked pointers per field are kept as separate IVs, while indexing or one cursor merges them) was not applied here: the game's per-k pointers also serve the .y reads through k0 + 0xC/0x14/0x1C/0x24, which needs a source that reads y and x of one point through different pointers, and no plausible form was found; w52f (stays 543): the game writes c[1] / u[1] / c[4] / u[4] with NO CVec2 temporary: x copied through a GPR (`mov ebx,[edi]; mov [eax],ebx`), y through XMM (`movss xmm2,[ecx+0x14]; movss [eax+4],xmm2`), and reads every .y as [k0 + 0xC/0x14/0x1C/0x24] while x and whole-point stores use the per-k pointers; member-by-member stores (`c[1].x = c[3].x; c[1].y = c[2].y;` x4) give insns 337 -> 312 (game 295) and stack-slot rows 59 -> 4 but score 544 (the y copy is a GPR pair in ours, XMM in the game; a float local for the y changes nothing: VC folds it); `c[1] = CVec2(c[3].x, c[1].y); c[1].y = c[2].y;` scores 487 / 483 with the redundant store (forbidden form, shows the y must go through XMM); tried no change: k=4 through `(c+3)[1]` (543), g_2dCorners[n+4] indexed (554), all indexed + local c/u (545), .y reads through a separate `r = &g_2dCorners[n]` (564); w49u 602 -> 543: the strip is written through two walked pointers `c = &g_2dCorners[n]`, `u = &g_2dUVs[n]` (c[k] / u[k], advanced with n) instead of g_2dCorners[n + k]; insns 337 vs the game's 295 (was 314), frame 0x98 vs 0x68, still more IVs than the game's 10; corners walked + UVs indexed 557 (worse). w33b 604 -> 602: `unsigned n` (the game's `ja` on the 0x1F7 limit). Left (structure, skeleton diff 141 of 295): the game has 10 walked IVs (corners k=-1..3, UVs k=-1..3) and reaches k=4 as `[C0+0x20]` / `[U0+0x20]` and the slant reads as `[C0+0xC/0x14/0x1C/0x24]`, with n itself in a stack slot ([ebp-4]); ours makes 12 IVs (k=4 too) and reads six values as `[n*8+abs]` because n sits in EAX. Moving the size/baseline/slant statements (texSize first): 624, worse. Older: NONMATCHING MVP draft from the Ghidra pseudo-C (mvploop10); esc478 715 -> 604:
// arrays indexed directly (g_2dCorners[n + k]) and CVec2 scale products. Left: the game copies font->texSize to a
// stack slot through EBX/EDI and multiplies from the slot (a by-value operand: ours reads it from the font), frame
// 0x68 vs ours 0xa0, and ours keeps some [n+4] accesses as `[n*8 + base]` instead of the game's per-index walked pointers)
// Lays the help text out from *text at *pos into g_2dCorners/g_2dUVs as a strip of slanted glyph quads
// (5 points each: a joining duplicate, then bottom-left, bottom-right, top-left, top-right), advancing pos.x.
// Stops after a space (one word per call) with *text at the next character; at the end of the string it
// rewinds *text to ctx->text and adds the gap ctx+0xC (scaled). Returns the point count.
int FeHelpLayoutLine(CVec2 *scale, CVec2 *pos, const unsigned short **text, CFeSpriteDef *spr, CFeHelpCtx *ctx)
{
    const unsigned short *t = *text;
    const SGlyph *g = ((const SFont *)g_graphicsManager.m_font)->Find(*t);
    CVec2 *u = g_2dUVs;                 // &g_2dCorners[n] / &g_2dUVs[n], walked with n
    float baseline = spr->size.y + spr->pos.y;
    float slant = krIconScaleX * scale->x * krIconSlant;
    CVec2 *c = g_2dCorners;
    unsigned n = 0;
    CVec2 texSize = ((const SFont *)g_graphicsManager.m_font)->texSize;
    CVec2 size = *scale * texSize * krHelpTextSize;
    for (;;) {
        if (g->uv.x >= 0.0f) {
            if (n > 0x1F7)
                break;
            c[3] = *pos + g->offset * size;
            u[3] = g->uv;
            c[2] = c[3] + g->uvSize * size;
            u[2] = CVec2(g->uv.x + g->uvSize.x, g->uvSize.y + g->uv.y);
            SetCorner(c[1], c[3].x, c[2].y);
            SetCorner(u[1], u[3].x, u[2].y);
            SetCorner(c[4], c[2].x, c[3].y);
            SetCorner(u[4], u[2].x, u[3].y);
            c[1].x = (baseline - c[1].y) * slant + c[1].x;
            c[2].x = (baseline - c[2].y) * slant + c[2].x;
            float &x3 = c[3].x;         // m12w: taken here, one statement early, as in 0x1C1CB0 and 0x4E960 (8 -> 0)
            c[0] = c[1];
            x3 = (baseline - c[3].y) * slant + x3;
            c[4].x = (baseline - c[4].y) * slant + c[4].x;
            u[0] = u[1];
            c += 5;
            u += 5;
            n += 5;
        }
        pos->x += g->advance * size.x;
        t++;
        if (*t == 0)
            break;
        if (!(g->uv.x >= 0.0f))         // a space: its glyph has no texture area
            break;
        c[0] = c[-1];
        u[0] = u[-1];
        c++;
        u++;
        n++;
        g = ((const SFont *)g_graphicsManager.m_font)->Find(*t);
    }
    if (*t == 0) {
        *text = ctx->text;
        pos->x = *(const float *)((const char *)ctx + 0xC) * scale->x + pos->x;
        return n;
    }
    *text = t;
    return n;
}

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C the single help entry

// FUNCTION: 0x000c9f10
void CB3HelpBarComponent::SetHelpOne(const unsigned short *text, bool b, float width)
{
    g_fe_46889C.text = text;
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    SetHelp(&g_fe_46889C, width, &g_fe_46889C.list, b);
}

// 0x1C1530 CGt2dFrame::AddChild inlined into the widget (as in C_vt_003AB4A0.cpp).
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (block) {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
// The same helper as SetHelp inlines it: the parent is stored between the position and the size.
static __forceinline CGt2dFrame *FeAddChildInlineB(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (block) {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->parent = parent;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
// The same helper as the game inlines it into 0xCA200: pos, parent and size are stored relative to the
// block (the game adds the 8-byte header only before the colour).
static __forceinline CGt2dFrame *FeAddChildInlineC(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (block) {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    float *raw = (float *)block;
    raw[2] = 0.0f;
    raw[3] = 0.0f;
    *(CGt2dFrame **)((char *)block + 0x50) = parent;
    raw[4] = 1.0f;
    raw[5] = 1.0f;
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
// SetHelp's form: the block pointer itself is advanced past the header before the colour stores.
static __forceinline CGt2dFrame *FeAddChildInlineE(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (block) {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    float *raw = (float *)block;
    raw[2] = 0.0f;
    raw[3] = 0.0f;
    *(CGt2dFrame **)((char *)block + 0x50) = parent;
    raw[4] = 1.0f;
    raw[5] = 1.0f;
    block++;
    CGt2dFrame *n = (CGt2dFrame *)block;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
// SetHelp's form (esc288, after C_vt_003AB510's FeAddChildBlock): pos, parent and size through n, then the
// block pointer advanced past the header and n re-formed from it for the colour stores.
static __forceinline CGt2dFrame *FeAddChildInlineF(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (block) {
        parent->kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    CGt2dFrame **par = &n->parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    *par = parent;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    block++;
    n = (CGt2dFrame *)block;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
static __forceinline CFeBlock *FeTakeBlock(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (!block)
        return 0;
    parent->kids.heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlock *u = parent->kids.used;
    if (!u)
        block->next = u;
    else {
        block->next = u;
        u->prev = block;
    }
    parent->kids.used = block;
    return block;
}
// Func_C9F50's form (esc291): parent and pos through n, then the block pointer advanced past the header and
// n re-formed from it for the size and colour stores (the game stores pos block-relative before `add eax,8`).
static __forceinline CGt2dFrame *FeAddChildInlineG(CGt2dFrame *parent)
{
    CFeBlock *block = FeTakeBlock(parent);
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    block++;
    n = (CGt2dFrame *)block;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
// Func_CA200's form (esc612): FeAddChildInlineG's early-return FeTakeBlock with SetHelp's store order (pos, the
// parent through a named slot, size, then `block++` before the colour).
static __forceinline CGt2dFrame *FeAddChildInlineH(CGt2dFrame *parent)
{
    CFeBlock *block = FeTakeBlock(parent);
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    CGt2dFrame **par = &n->parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    *par = parent;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    block++;
    n = (CGt2dFrame *)block;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
// Func_CA3A0's form (esc612): FeAddChildInlineH with the parent stored first.
static __forceinline CGt2dFrame *FeAddChildInlineI(CGt2dFrame *parent)
{
    CFeBlock *block = FeTakeBlock(parent);
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    CGt2dFrame **par = &n->parent;
    *par = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    block++;
    n = (CGt2dFrame *)block;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}
// FeResetRect with the size pair through a named CVec2 pointer (esc612: keeps the pos zeros ahead of it, Func_CA3A0)
static __forceinline void FeResetRectB(CFeSpriteDef *n)
{
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
}
static __forceinline void FeResetRect(CFeSpriteDef *n)
{
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
}

// FUNCTION: 0x000c9f50 ?Func_C9F50@CB3HelpBarComponent@@QAE_NXZ
// esc612 MATCH (7 -> 0): FeAddChildInlineG stores the size pair through a named CVec2 pointer (`CVec2 *sz =
// &n->size`), which keeps the g_fe_570868 load two size stores later, as in the game; no escape needed.
// History (esc573: MATCH with g_fe_570868 in the
// driver's escape array AND x read inside the AddChild expansion between the size and colour stores (a TU-local
// FeAddChildInlineX(parent, float &x)), but escaping it costs 0xC9870 (6: its x load one instruction early); 10
// C9870 forms with the escape (anchor first/temp/set, ax at the top/before pivot/before off, no off, off direct-init,
// cy inline, a pos local) all 6-43, so kept unescaped (7). Earlier: control flow now = game: the null-block arm `jne body; xor eax,eax; jmp` comes from an early-return FeTakeBlock helper (score 31 -> 17; try it in Func_CA200/SetHelp/CA3A0 too). Left: the AddChild's first pos zeros are stored block-relative before `add eax,8` in the game, ours after; tried: raw block stores for parent+pos (worse 71), pos as CVec2 temp (38), pos before parent (same), x = g_fe_570868 hoisted (same score, fewer operand rows); esc291 17 -> 7: the suspect confirmed, FeAddChildInlineG stores parent+pos through n, then `block++; n = block` for size and colour (gives the block-relative pos stores and `add eax,8`); left: g_fe_570868 loads right after the add in ours, two size stores later in the game; x after FeResetRect / x inline in the expression (7), x at the top (13), size before the advance (7, moved rows); the global is deliberately not in the driver's escape array (esc245, 0xC9870); escaping it: 8 here and loses 0xC9870; esc303: g_fe_570848/57087C/570820 no longer escaped either (direct movss only in the XBE): same 7 here, CA200/CA3A0 better; the x load's position does not follow source position (x read inside the AddChild between size and colour: same 7), CVec4 colour / CVec2 size in AddChild, a local n for the reset, named px/py, pos/size CVec2 locals: 7-16; best score 7)
// Builds the help box's root node: a child of the front end's root, placed above the help text.
bool CB3HelpBarComponent::Func_C9F50()
{
    m_active = true;
    m_0B = false;
    CGt2dFrame *root = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    m_sprites[0] = 0;
    Raw<bool>(0x6E) = false;
    m_root = (CFeSpriteDef *)FeAddChildInlineG(root);
    float x = krHelpMidX;
    FeResetRect(m_root);
    float w = krHelpBarSizeX;
    m_root->pos = CVec2(x - w * krHalf, krHelpBarBaseY - 14.0f);
    m_root->size = CVec2(w, krHelpTextSize);
    g_feFade.m_texDict.m_layers[m_layer].m_0C = (int)m_root;
    return true;
}

// FUNCTION: 0x000ca090 ?SetHelp@CB3HelpBarComponent@@
// esc612 MATCH (15 -> 0): FeAddChildInlineF writes the parent through a named slot (`CGt2dFrame **par = &n->parent`)
// between the pos and size stores; a plain `n->parent = parent` there had sunk below the size stores.
// History (esc288 16 -> 15 with FeAddChildInlineF (`block++; n = block` before
// the colour, as C_vt_003AB510's FeAddChildBlock): the parent store moved up to right after the size; left: the game stores the
// parent between pos and size and does `add eax,8` before the colour stores (ours after them); parent-first gives the same code; entry (this=EAX, help=EBX, width=XMM0, ret 8), frame and the Alloc call match (esc76: promoted out of B3_MVP, SetHelpOne 0xC9F10 keeps MATCH with this body; the old R7d re-homing is gone). Left: the inlined AddChild: the game stores the parent and the first two colour floats block-relative, then the rest through n (after `add eax,8`), and loads 0x570868 earlier; the tail: the game returns true (`mov al,1`: `bool SetHelp`, needs every SetHelp stand-in changed with it; esc146 made `b` bool, which fixed the raw push of b: 43 -> 24); tried: parent store between pos and size, n->colour = CVec4 temp, CVec4 *c = &n->colour, colour through a CFeSpriteDef cast, FeAddChildInlineC (worse 59: EAX/ECX swap of block/list), FeAddChildInlineE = C with `block++` before the colour (59, same swap); suspect: the original helper's node/block variable structure; best score 24)
// Lays out a help box: a root node placed above the help text, and the text box sprite on it.
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    m_active = true;
    m_0B = false;
    int tex = g_feFade.m_texDict.m_textureId;
    Raw<float>(0x50) = width;
    m_sprites[0] = g_feFade.m_texDict.Alloc(tex, m_layer);
    m_root = (CFeSpriteDef *)FeAddChildInlineF((CGt2dFrame *)tex);
    FeResetRect(m_root);
    float w = krHelpBarSizeX;
    m_root->pos = CVec2(krHelpMidX - w * krHalf, krHelpBarBaseY - 14.0f);
    m_root->size = CVec2(w, krHelpTextSize);
    g_feFade.m_texDict.m_layers[m_layer].m_0C = (int)m_root;
    Raw<CFeListPos *>(0xc) = list;
    Raw<const CFeHelpText *>(0x10) = help;
    Raw<signed char>(0x6d) = -1;
    Raw<bool>(0x6e) = false;
    ((CFeHelpBox *)m_sprites[0])->Setup(help->text, true, b, Raw<float>(0x50));
    return true;                        // esc204/esc206: the game ends `mov al,1`, like Func_CA200
}

// FUNCTION: 0x000ca200 ?Func_CA200@CB3HelpBarComponent@@QAE_NPBG@Z
// f38b MATCH (5 -> 0): no px / w locals, each use reads the global (g_fe_570868 twice, g_fe_57087C twice). VC gives
// XMM homes in definition order: with `float px = ..; float w = ..;` px took XMM0, w XMM1 and the 0.5 XMM2; read
// inside `a - b * 0.5f` the tree is evaluated right to left (0.5 -> XMM0, w -> XMM1, px -> XMM2, the game's homes) and
// the second reads are CSE'd (the globals do not escape, so the node stores do not kill them). One local is not
// enough: w only 25, px only 15; a local declared before FeResetRect pins its load there (15-38).
// History: (w21d (twins 0xCA090/0xC9F50 already ported: same FeAddChildInline family; the 5 rows = the game loads px into XMM2 at the first free load slot after `add eax,8` and 0.5 late, ours the reverse: SetHelp matches with px used once; here px and 0.5 are each used twice (root pos + SetPromptText args); tried 9 more: no px local (25), px/py/w locals (40, 48), w before px (28), pivot/pos block order (6), px in pivot block only, `half` local (5), member-wise pos.x/pos.y (77), (x = px - w*0.5f) local (6): 5 stays); esc612 17 -> 5:FeAddChildInlineH
// (G's early-return FeTakeBlock with SetHelp's pos, slot-parent, size order before `block++`) puts `add eax,8` after
// the size stores; left: the game loads px into XMM2 right after the add and 0.5 (0x3B1684) into XMM0 late, ours
// hoists 0.5 into XMM2 and loads px late (5 regalloc rows); tried: 0.5f * w, a `half` local, pos before pivot (6),
// w read first (27), the root pos through a CVec2 pointer, FeResetRectB, G + FeResetRectB, a CVec4 colour pointer: 5.
// esc338 49 -> 17: Func_C9F50's FeAddChildInlineG (early-return FeTakeBlock null arm) 28, then the SetPromptText pos/pivot in their own block, pivot declared first (frame 0x14 = game); left: the same leftover as C9F50: `add eax,8` and the g_fe_570868 load after the size stores in the game (XMM0/XMM2 swap of 0.5 and px follows); esc338 also tried: size stored before the advance (34), raw block stores + FeTakeBlock (52: block/list EAX/ECX swap), px before FeResetRect (37), px after w (39); earlier: ebp frame, convention and the SetPromptText call match; left: the inlined AddChild null arm (game `jne body; xor eax,eax; jmp tail`, same as Func_C9F50/SetHelp) and its colour stores through n after `add eax,8`, plus which of 570868/570848/0.5/28.0 stay in XMM registers; tried: AddChildInlineB, block-relative raw stores + n colour (FeAddChildInlineC), px/py locals, px only)
// Builds the one-line prompt box: a root node placed above the prompt (a child of the front end's
// root) and the text sprite laid out by CHudSprite::SetPromptText on it (this=ESI, text on the
// stack, ret 4). Like SetHelp (0xCA090) without the help list.
bool CB3HelpBarComponent::Func_CA200(const unsigned short *text)
{
    m_active = true;
    m_0B = false;
    int tex = g_feFade.m_texDict.m_textureId;
    m_sprites[0] = g_feFade.m_texDict.Alloc(tex, m_layer);
    m_root = (CFeSpriteDef *)FeAddChildInlineH((CGt2dFrame *)tex);
    FeResetRect(m_root);
    // f38b: the box globals are read where they are used, with no px / w locals (see the note above)
    m_root->pos = CVec2(krHelpMidX - krHelpBarSizeX * krHalf, krHelpBarBaseY - 14.0f);
    m_root->size = CVec2(krHelpBarSizeX, krHelpTextSize);
    g_feFade.m_texDict.m_layers[m_layer].m_0C = (int)m_root;
    Raw<int>(0xc) = 0;
    Raw<int>(0x10) = 0;
    Raw<signed char>(0x6d) = -1;
    Raw<signed char>(0x6e) = 3;
    {
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(krHelpMidX, krHelpBarBaseY);
        ((CHudSprite *)m_sprites[0])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_feFade.m_white, 1, 1, 0, krHelpTextSize, (const wchar_t *)text, 0, FLT_MAX);
    }
    return true;
}

// FUNCTION: 0x000ca3a0 (esc624 38 -> MATCH: the heap bump as `t0 = g_feTextHeap; g_feTextHeap += 16;` (a compound
// assignment on the global gives the game's `mov ecx,eax; add eax,0x20`; `g_feFade.m_strings.m_next = t0 + 16` gave lea and
// moved the member stores). History: esc612 61 -> 38:FeAddChildInlineI (slot parent first, size through a CVec2
// pointer) and FeResetRectB (size through a CVec2 pointer) keep the pos zeros ahead of the size stores in both
// groups; I with plain size stores 65 (the pos zeros sink after the add); left: the heap bump (`mov ecx,eax; add
// eax,0x20`, ours lea) and the member stores after it; slot pointers for the 0x48/0x4C stores (either, both,
// declared at the top): 38. esc382 102 -> 61: BEHAVIOUR FIX, the second Func_CA700 call is (0, true) (the game pushes 1 then 0; ours had (1, false)), and the 0x6E byte as `(two != 0) + 1` (game: test/setne/inc). Left: the heap bump's `mov ecx,eax; add eax,0x20` (ours lea; also tried: member = heap then heap += 16 (66: reload), a post-increment through a 32-byte element pointer (66), an in-place `h += 16` local (61, same code)), the AddChild size stores before `add eax,8` (an AddChild with size through n before the advance: 104, it moves the pos zeros after the size stores) and FeResetRect's pos zeros stored last in ours; tried esc530 (31 differing lines base): the bump as `g_feFade.m_strings.m_next += 16; member = g_feFade.m_strings.m_next - 16` (36), through a local h (36), `(g_feFade.m_strings.m_next += 16) - 16` (36), `&t0[16]` (31), px read before FeResetRect as Func_CA200 (31), px and w both before it (40); esc338 231 -> 102: each SetText call with its own pivot/pos block (133), then FeAddChildInlineG (the early-return FeTakeBlock null arm, as Func_C9F50/Func_CA200); not retried after: the frame and heap-bump items below; earlier: convention (this=EBX, ret 8), prologue and Alloc/SetText/CA700 call shapes agree; left: frame 0x58 vs 0x48 (extra stack locals), g_feFade.m_strings.m_next bump (game: load, ecx=copy, add, store, then store member; ours lea form), the inlined AddChild null arm (game `jne body; xor eax,eax; jmp`, same as Func_CA200/SetHelp) and its colour stores; tried: named t0/t1 heap copies, ++ form, tex first, shared pos/pivot locals, FeAddChildInlineC)
// Builds the two-line prompt box (this=EBX, text and optional text2 on the stack, ret 8): up to four
// sprites on the layer, a root node (a child of the front end's root) and the two text lines laid out
// by CFeSprite::SetText, the second one on the right.
bool CB3HelpBarComponent::Func_CA3A0(const unsigned short *text, const unsigned short *text2)
{
    int tex = g_feFade.m_texDict.m_textureId;
    m_active = true;
    m_0B = false;
    unsigned short *t0 = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 16;                 // esc624: compound assignment on the global (`mov ecx,eax; add eax,0x20`)
    Raw<unsigned short *>(0x48) = t0;
    unsigned short *t1 = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 16;
    Raw<unsigned short *>(0x4c) = t1;
    bool two = text2 != 0;
    m_sprites[0] = g_feFade.m_texDict.Alloc(tex, m_layer);
    m_sprites[1] = g_feFade.m_texDict.Alloc(tex, m_layer);
    if (two) {
        m_sprites[3] = g_feFade.m_texDict.Alloc(tex, m_layer);
        m_sprites[2] = g_feFade.m_texDict.Alloc(tex, m_layer);
    }
    m_root = (CFeSpriteDef *)FeAddChildInlineI((CGt2dFrame *)tex);
    FeResetRectB(m_root);
    float px = krHelpMidX;
    float w = krHelpBarSizeX;
    m_root->pos = CVec2(px - w * krHalf, krHelpBarBaseY - 14.0f);
    m_root->size = CVec2(w, krHelpTextSize);
    g_feFade.m_texDict.m_layers[m_layer].m_0C = (int)m_root;
    Raw<int>(0xc) = 0;
    Raw<int>(0x10) = 0;
    Raw<signed char>(0x6d) = -1;
    Raw<signed char>(0x6e) = (two != 0) + 1;
    CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
    CVec4 colour2;
    colour2 = g_hudManager.colourHi;
    {
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(45.0f, krHelpBarBaseY);
        ((CFeSprite *)m_sprites[0])->SetText(&pos, &pivot, &colour, &colour2, 27.0f, krHelpTextStretch, text, 1, FLT_MAX);
    }
    Func_CA700(0, false);
    if (two) {
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(krMenuPageRightEdge - 120.0f, krHelpBarBaseY);
        ((CFeSprite *)m_sprites[3])->SetText(&pos, &pivot, &colour, &colour2, 27.0f, krHelpTextStretch, text2, 1, FLT_MAX);
        Func_CA700(0, true);            // esc382: the game pushes 1 (last) then 0 (pos); was (1, false)
    }
    for (int i = 0; i < 2; i++) {
        Raw<float>(0x54 + i * 4) = -1.0f;
        Raw<char>(0x6f + i) = 0;
    }
    Raw<float>(0x5c) = 0.0f;
    Raw<float>(0x60) = 0.0f;
    Raw<float>(0x64) = 0.0f;
    Raw<float>(0x68) = 0.0f;
    Raw<char>(0x6c) = 0;
    return true;
}

static CVec2 s_pivotLeft(0.0f, 0.5f);   // 0x407308
static CVec2 s_pivotRight(1.0f, 0.5f);  // 0x407310
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C (g_soundMgr+0x2E1C, placeholder)

// FUNCTION: 0x000ca700
// Shows an amount of money in the money box: the text goes on the right of the last box or on the
// left of the first, in the HUD colour, and the sound count cue starts if it is not running.
void CB3HelpBarComponent::Func_CA700(int pos, bool last)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    CONV_STACK(last);
    UTF16 *text = last ? Raw<UTF16 *>(0x4C) : Raw<UTF16 *>(0x48);
    CVec4 base;
    base = g_hudManager.colourLo;
    CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.75f);
    FormatMoney(text, pos);
    if (!g_sfx.m_countBusy) {
        SfxPlayInline(0, 0x5B5CED8476000000ui64, 0.25f, 1.0f, false, 0.0f);
        g_sfx.m_countBusy = 2;
    }
    g_engineDuckTime = g_worldTime + g_k3A7F34;
    if (last) {
        CVec2 at(m_sprites[3]->pos.x - g_k3A7950, krHelpBarBaseY);
        ((CFeSprite *)m_sprites[2])->SetText(&at, &s_pivotRight, &base, &colour, krPromptMargin, krHelpTextStretch, text, 1, FLT_MAX);
        Raw<bool>(0x70) = true;
        Raw<float>(0x58) = g_audioTime;
        Raw<CVec2>(0x30) = m_sprites[2]->size;
        Raw<CVec2>(0x40) = m_sprites[2]->pos;
    } else {
        CVec2 at(m_sprites[0]->size.x + m_sprites[0]->pos.x + g_k3A7950, krHelpBarBaseY);
        ((CFeSprite *)m_sprites[1])->SetText(&at, &s_pivotLeft, &base, &colour, 30.0f, krHelpTextStretch, text, 1, FLT_MAX);
        Raw<bool>(0x6F) = true;
        Raw<float>(0x54) = g_audioTime;
        Raw<CVec2>(0x28) = m_sprites[1]->size;
        Raw<CVec2>(0x38) = m_sprites[1]->pos;
    }
}

#define g_752D80 IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80

// The help bar's pulse state as this-relative member arrays (esc476: the phase-5 loop walks
// &pulsing[i], &sprites[1 + i] and &baseSize[i] as the game does only when they are members, esc473).
struct SHelpBarView
{
    char          m_00[0x14];
    CFeSpriteDef *sprites[4];           // +0x14
    CFeSpriteDef *root;                 // +0x24
    CVec2         baseSize[2];          // +0x28 the two arrows' rest size
    CVec2         basePos[2];           // +0x38 and rest position
    char          m_48[0x54 - 0x48];
    float         pulseStart[2];        // +0x54 g_audioTime of the last press
    char          m_5c[0x6f - 0x5c];
    bool          pulsing[2];           // +0x6F
};

// One sprite's slide during the screen transition: pos copied out, y replaced, copied back (esc474).
// `p` is the caller's: the game uses one CVec2 slot for this and for the arrows' slide.
// m42x, m45x: `t` = 1 is the whole slide of 32 px. The sprite is read through the slot and stored through a local: two bases, so each load
// has one possible alias more for the scheduler, which gives the game's load order in all five expansions.
static __forceinline void HelpDropY(CFeSpriteDef *const &slot, float t, CVec2 &p)
{
    CFeSpriteDef *s = slot;
    p = slot->pos;
    const CVec2 &size = slot->size;
    p.y = ((krHelpBarBaseY + 32.0f) - size.y * krHalf) - t * 32.0f;
    s->pos = p;
}

// The help text step of Slot0 (w28c: the game has this block twice, after the phase-5 arm and after the
// transition arm, and reads the frame time from the stack at each: an inlined helper called from both arms).
static __forceinline void HelpScrollText(CB3HelpBarComponent *c, float dt)
{
    const unsigned short *cur = (const unsigned short *)c->Raw<CFeListPos *>(0xc);
    int shown = c->Raw<signed char>(0x6d);
    if (shown != (int)*cur) {
        signed char idx = (signed char)*cur;
        c->Raw<signed char>(0x6d) = idx;
        const unsigned short *const *texts = c->Raw<const unsigned short *const *>(0x10);
        ((CFeHelpBox *)c->m_sprites[0])->Setup(texts[idx], false, false, c->Raw<float>(0x50));
    } else {
        CFeSpriteDef *b = c->m_sprites[0];
        CVec2 *scroll = &b->invSize;
        // m45x: equal arms, needed for the MATCH of 0xCA8F0 only: they add one temporary, which turns the sum in the phase-5 copy (dt first).
        scroll->y = (shown > 7 ? dt : dt) + scroll->y;
    }
}

// FUNCTION: 0x000ca8f0 ?Slot0@CB3HelpBarComponent@@ (MATCH m45x, 16 -> 0: m42x's one drop helper for all sprites (17), then the operand order of the two `dt + y`
// sums computed from the numbers of the compiler's temporaries (a load's key: rule in build/reports/m45x.txt). Below: history. m35x 16 unchanged, 7 builds: dead reads of the two globals, 32.0 or size.y in front 16, drop scaled first 22. m28w 16 unchanged, 9 builds: drop before cy 24, size references for the box 19-20, cy formed behind the size read 39-85, 32.0 under two names 16. m21w 16 unchanged, 10 builds: the centre in equal arms 18-75, 32.0 from a g_k object 24-41, a BLOCK_BORDER behind the three position reads 59 (phase 5: the loads' order is right there, the registers and one store are not) / 60. m14w 16 unchanged, 11 new forms: height, y, x, 32.0 as volatile reads in the game's order 47 (phase 5) / 51-65 (transition), 32.0 as a writable global 16-36. m12w 16 unchanged, 21 forms: the centre formed inside the drop helper 19-38 (phase 5) and 40-99 (transition), 32.0 as a volatile pool read 17-94. m9w 16 unchanged, 33 forms. h6w 57 -> 16: the harness escapes &g_752D80 (30: the pulse loop's rotation gone), a size reference in two of the arrow drops (18), cy / drop read first and scaled after (16); left: 32.0 loaded after pos.x in the phase-5 drop, and the load order at 0xCABDB (g_feFade.m_progress, 32.0, size.y, pos.y, g_fe_570848); 60 forms of the helper, the two scalars and the scroll sum: 16-141. h5w 98 -> 57:one function-scope CVec2 p for the arrows' slide and every HelpDropY (83: the frame is right), the scroll through `CVec2 *scroll = &b->invSize` (the game's add ecx,0x20), the shown index in an int local, `g + baseSize`; left: a pure rotation of the pulse loop's registers (pulsing / sprites / temp = ESI / EDX / EDI, ours EDI / ESI / EDX) and two late 32.0 loads; tried on the loop: reference / pointer locals, nested tests, counter position, array views; w28c 415 -> 98: the pulse scale as a per-arm named float (`k = (half - (t - half)) * 0.5f` / `k = t * 0.5f`: the game multiplies by 0.5 inside both arms), pos = basePos + CVec2(g.x * -0.5f, g.y * -0.5f) (no product temp), the frame time read from the parameter at each use and the help-text step as one __forceinline helper (HelpScrollText) called from both arms (the game has the block twice and `b->invSize.y = dt + b->invSize.y` via add ecx,0x20), update branch order `!= -> Setup, else scroll`; left: the frame (0x2c vs 0x3c: HelpDropY's temp slot sits above the pulse temps in ours, the game's below), XMM/GP numbering of the pulse loop (pulsing/sprites/counter IV registers esi/edx/edi vs ours edi/esi/edx), dt hoisted into XMM6 at entry in ours; was: MVP draft from the disassembly and the Ghidra pseudo-C; esc474 791 -> 642: the pulse in CVec2 operator form (`g = size * (t * 0.5f)`, `size + g`, `pos + g * -0.5f`: the scalar `gx * -0.5f` was folded to a subtract, constset showed the game's -0.5 missing), `phase > 4` as the first arm (the game's fall-through), the transition arm's pos copied through a CVec2 local (HelpDropY) with the mode byte re-read per test; esc476 642 -> 415: the phase-5 loop over SHelpBarView member arrays (pulsing/sprites/baseSize/basePos/pulseStart: the game's walked esi/edx/eax and pulseStart at [edx+0x3c] follow), `t > 0.8f` expiry as the first arm, sprites[1+i] re-read per store, the 0x6c block's pos through CVec2 copies with the clamp arm first, the mode byte read at its test, the box's tail drop through HelpDropY; left: frame 0x3c vs 0x2c, dt loaded at entry (ours) and XMM/GP numbering;
// this=ECX, dt on the stack (ret 4), EBP frame with `and esp, -8`)
// Slot 0, the per-frame update of the help box. During the screen transition (phase 2-4) the box slides down by
// 32 px times the transition progress; in phase 5 the two arrow sprites pulse for 0.8 s after a press, the
// arrows slide back to their rest x, and the help text scrolls (+0x24 of the text sprite) or is set up again
// when the help list's current entry changed.
void CB3HelpBarComponent::Slot0(int arg)
{
    CVec2 p;
    CFeSpriteDef *box = m_sprites[0];
    if (!box || g_feFade.m_phase < 2)
        return;
    if (g_feFade.m_phase > 4) {
        if (g_feFade.m_phase != 5)
            return;
        float half = krHelpSlideDuration;
        SHelpBarView *v = (SHelpBarView *)this;
        for (int i = 0; i < 2; i++) {
            if (!v->pulsing[i] || !g_752D80)
                continue;
            float t = g_audioTime - v->pulseStart[i];
            if (t > krFadeInShare) {
                v->pulsing[i] = false;
                v->sprites[1 + i]->size = v->baseSize[i];
                v->sprites[1 + i]->pos = v->basePos[i];
            } else {
                float k;
                if (half < t)
                    k = (half - (t - half)) * krHalf;
                else
                    k = t * krHalf;
                CVec2 g = v->baseSize[i] * k;
                v->sprites[1 + i]->size = g + v->baseSize[i];
                v->sprites[1 + i]->pos = v->basePos[i] + CVec2(g.x * -0.5f, g.y * -0.5f);
            }
        }
        if (Raw<bool>(0x6c)) {
            // each arrow's pos goes through a CVec2 copy (the game's int copy-outs of both lanes)
            CFeSpriteDef *s = m_sprites[1];
            p = s->pos;
            if (p.x >= Raw<float>(0x64)) {
                p.x = Raw<float>(0x64);
                s->pos = p;
                Raw<bool>(0x6c) = false;
            } else {
                p.x = (Raw<float>(0x64) - Raw<float>(0x5c)) / (1.0f / *(float *)&arg) + p.x;
                s->pos = p;
            }
            s = m_sprites[2];
            p = s->pos;
            if (Raw<float>(0x68) >= p.x) {
                p.x = Raw<float>(0x68);
                s->pos = p;
                Raw<bool>(0x6c) = false;
            } else {
                p.x = p.x - (Raw<float>(0x60) - Raw<float>(0x68)) / (1.0f / *(float *)&arg);
                s->pos = p;
            }
        }
        if (Raw<unsigned char>(0x6e) != 0)
            return;
        HelpDropY(m_sprites[0], 1.0f, p);
        HelpScrollText(this, *(float *)&arg);
    } else {
        // esc474: the game lays the transition arm out last (phase > 4 is the fall-through) and copies
        // each sprite's pos through a CVec2 local (HelpDropY); the mode byte is re-read after the stores.
        float t = g_feFade.m_progress;
        HelpDropY(box, t, p);
        if (Raw<unsigned char>(0x6e) == 1 || Raw<unsigned char>(0x6e) == 2) {
            CFeSpriteDef *left = m_sprites[1];      // m45x: a local here gives two temporaries fewer, so the second HelpScrollText keeps its order
            HelpDropY(left, t, p);
        }
        if (Raw<unsigned char>(0x6e) == 2) {
            HelpDropY(m_sprites[3], t, p);
            HelpDropY(m_sprites[2], t, p);
        }
        if (Raw<unsigned char>(0x6e) != 0)
            return;
        HelpScrollText(this, *(float *)&arg);
    }
}

// FUNCTION: 0x000cad00
void CB3HelpBarComponent::SetText(const unsigned short *text, bool a, bool b, float width)
{
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    g_fe_46889C.text = text;
    int tex = g_feFade.m_texDict.m_textureId;
    Raw<CFeListPos *>(0xc) = &g_fe_46889C.list;
    Raw<CFeHelpText *>(0x10) = &g_fe_46889C;
    Raw<bool>(0x6d) = false;
    Raw<float>(0x50) = width;
    if (m_sprites[0]) {
        g_feFade.m_texDict.Free(m_layer, m_sprites[0]);
        m_sprites[0] = 0;
    }
    if (text) {
        CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(tex, m_layer);
        m_sprites[0] = spr;
        ((CFeHelpBox *)spr)->Setup(Raw<CFeHelpText *>(0x10)->text, a, b, Raw<float>(0x50));
    }
}

// FUNCTION: 0x000cad90
// Slot 1: free the sprites and the root node.
void CB3HelpBarComponent::Release()
{
    m_active = false;
    if (m_sprites[0]) {
        g_feFade.m_texDict.Free(m_layer, m_sprites[0]);
        m_sprites[0] = 0;
    }
    if (m_sprites[1]) {
        g_feFade.m_texDict.Free(m_layer, m_sprites[1]);
        m_sprites[1] = 0;
    }
    if (m_sprites[3]) {
        g_feFade.m_texDict.Free(m_layer, m_sprites[3]);
        m_sprites[3] = 0;
    }
    if (m_sprites[2]) {
        g_feFade.m_texDict.Free(m_layer, m_sprites[2]);
        m_sprites[2] = 0;
    }
    g_feFade.m_texDict.m_layers[m_layer].m_0C = 0;
    if (m_root) {
        FeFreeRootSprite(m_root);
        m_root = 0;
    }
}

// FUNCTION: 0x000cae20
void CB3HelpBarComponent::UpdateBounds()
{
    Raw<float>(0x5c) = m_sprites[1]->pos.x;
    Raw<float>(0x60) = m_sprites[2]->pos.x;
    Raw<float>(0x64) = m_sprites[3]->pos.x - m_sprites[1]->size.x - g_k3A7950;
    Raw<float>(0x68) = m_sprites[0]->size.x + m_sprites[0]->pos.x + g_k3A7950;
    Raw<bool>(0x6c) = true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
