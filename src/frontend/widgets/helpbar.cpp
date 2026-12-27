// CB3HelpBarComponent (g_widgetMgr+0xD08): the bar at the bottom of the menus. Mode 0 scrolls the help text of the
// selected entry; modes 1 and 2 show one or two labels, each with an amount of money; mode 3 is a plain line of text.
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
#include "frontend/helpbar.h"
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
#include "frontend/scrollbar.h"
#include "audio/sfxplayer.h"
#include "audio/soundmgr.h"
#include "debug/entitymgr.h"
#include "cg1/twod.h"
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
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

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants298(float r) { return r * krHelpIconGap + r * krHelpTextGap + r * krHelpBoxMargin + r * krHelpBarHeight + r * krFullScale; }

// The help box sprite's layout (a text sprite of the 2D library; only what is set here).
struct CFeHelpBox
{
    CVec2                 pos;          // +0x00
    CVec2                 size;         // +0x08
    CVec4                 colour;       // +0x10
    const unsigned short *text;         // +0x20
    float                 offset;         // +0x24 text offset
    float                 width;        // +0x28 text width
    float                 gap;         // +0x2C
    char                  m_30[0x3C - 0x30];
    PFN_FeSpriteDraw      draw;         // +0x3C

    void Setup(const unsigned short *text, bool a, bool b, float c);    // 0x000C9870
};

void DrawHelpBox(CFeSpriteDef *spr, void *ctx);     // 0x000C9990
// The start of the bitmap font (CFont of render/eatrax.h; hud/hudwidget.h has another CFont).
struct CFontView
{
    int         m_00;
    C2DTexture *texture;                // +0x04
};

// FUNCTION: 0x000c9870
// Puts a help text into the bar: `c` is the gap before it repeats, `a` starts the scrolling again, and with `b` a short
// text begins centred.
void CFeHelpBox::Setup(const unsigned short *text, bool a, bool b, float c)
{
    CONV_STACK(text);
    CONV_STACK(c);
    CFeHelpBox *box = this;
    float cy = krHelpBarBaseY + 32.0f;      // krHelpBarHeight; must be a plain number here and in HelpDropY
    CVec2 size(krHelpBarSizeX, krHelpTextSize);
    float adv = MeasureFontAdvance(g_graphicsManager.m_font, text);
    box->gap = c;
    box->text = text;
    box->width = adv * krHelpTextSize + c;
    if (a)
        box->offset = b ? (adv * krHalf + size.x) * 0.01f : 0.0f;
    CVec2 pivot(0.5f, 0.5f);
    CVec2 off = pivot * size;
    CVec2 anchor(krHelpMidX, cy);
    box->pos = anchor - off;
    box->size = size;
    box->colour = g_feFade.m_colour30;
    box->draw = DrawHelpBox;
}

// FUNCTION: 0x000c9990
// Draw callback of the help text: draws it word by word from the scroll offset on, and again behind itself until the
// bar is full.
void DrawHelpBox(CFeSpriteDef *spr, void *ctxp)
{
    CFeHelpCtx *ctx = (CFeHelpCtx *)ctxp;
    float boxW = krHelpBarSizeX;
    CVec2 scale = spr->size * kInvBarExtent;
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
                Draw2DTexturedStrip(&spr->colour, &origin, g_2dCorners, n, g_2dUVs);   // 0x1C7710
            }
            if (pos.x > box.x)
                break;
        }
    }
}


// The bitmap font and its glyphs, as render/eatrax.h has them.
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

// One corner of a glyph quad from the x of one point and the y of another. Must be an inline function.
static __forceinline void SetCorner(CVec2 &p, float x, float y)
{
    p.x = x;
    p.y = y;
}

// FUNCTION: 0x000c9b00 FeHelpLayoutLine
// Lays the help text out from *text at *pos into g_2dCorners/g_2dUVs as a strip of slanted glyph quads
// (5 points each: a joining duplicate, then bottom-left, bottom-right, top-left, top-right), advancing pos.x.
// Stops after a space (one word per call) with *text at the next character; at the end of the string it
// rewinds *text to ctx->text and adds the gap ctx+0xC (scaled). Returns the point count.
// The order of the variables and the one test behind the loop must stay.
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
            float &x3 = c[3].x;         // must be a reference taken here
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
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C the single help entry

// FUNCTION: 0x000c9f10
void CB3HelpBarComponent::SetHelpOne(const unsigned short *text, bool b, float width)
{
    g_singleHelp.text = text;
    g_singleHelp.list.pos = 0;
    g_singleHelp.list.count = 1;
    SetHelp(&g_singleHelp, width, &g_singleHelp.list, b);
}

// CGt2dFrame::AddChild (0x1C1530), inline: a new node under `parent`. The game's copies set the members in different
// orders, so each function below needs a form of its own; the forms A, B, C and E are not used.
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
// The parent is stored between the position and the size.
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
// Position, parent and size are stored relative to the block.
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
// The block pointer itself is advanced past the header before the colour.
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
// SetHelp's form.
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
// Prepare's form.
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
// AwardPrepare's form.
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
// CrashScorePrepare's form.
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
// FeResetRect as CrashScorePrepare needs it: the size must go through a pointer.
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

// FUNCTION: 0x000c9f50 ?Prepare@CB3HelpBarComponent@@QAE_NXZ
// Opens the bar empty: only its node, a child of the front end's root.
bool CB3HelpBarComponent::Prepare()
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
    g_feFade.m_texDict.m_layers[m_layer].m_clipNode = (int)m_root;
    return true;
}

// FUNCTION: 0x000ca090 ?SetHelp@CB3HelpBarComponent@@
// Opens the bar with help texts: `help` has one text per entry of the menu, and `list` says which entry is selected.
// `width` is the gap before a text repeats.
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
    g_feFade.m_texDict.m_layers[m_layer].m_clipNode = (int)m_root;
    Raw<CFeListPos *>(0xc) = list;
    Raw<const CFeHelpText *>(0x10) = help;
    Raw<signed char>(0x6d) = -1;
    Raw<bool>(0x6e) = false;
    ((CFeHelpBox *)m_sprites[0])->Setup(help->text, true, b, Raw<float>(0x50));
    return true;
}

// FUNCTION: 0x000ca200 ?AwardPrepare@CB3HelpBarComponent@@QAE_NPBG@Z
// Opens the bar with one plain line of text in its middle.
bool CB3HelpBarComponent::AwardPrepare(const unsigned short *text)
{
    m_active = true;
    m_0B = false;
    int tex = g_feFade.m_texDict.m_textureId;
    m_sprites[0] = g_feFade.m_texDict.Alloc(tex, m_layer);
    m_root = (CFeSpriteDef *)FeAddChildInlineH((CGt2dFrame *)tex);
    FeResetRect(m_root);
    // the constants must be used here directly, without local copies
    m_root->pos = CVec2(krHelpMidX - krHelpBarSizeX * krHalf, krHelpBarBaseY - 14.0f);
    m_root->size = CVec2(krHelpBarSizeX, krHelpTextSize);
    g_feFade.m_texDict.m_layers[m_layer].m_clipNode = (int)m_root;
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

// FUNCTION: 0x000ca3a0
// Opens the bar for money: the label `text` on the left with an amount behind it and, when there is a `text2`, that label
// on the right with an amount before it. Both amounts begin at 0. Each SetText call must have a block of its own.
bool CB3HelpBarComponent::CrashScorePrepare(const unsigned short *text, const unsigned short *text2)
{
    int tex = g_feFade.m_texDict.m_textureId;
    m_active = true;
    m_0B = false;
    unsigned short *t0 = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 16;                 // must be `+=`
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
    g_feFade.m_texDict.m_layers[m_layer].m_clipNode = (int)m_root;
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
    SetAmount(0, false);
    if (two) {
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(krMenuPageRightEdge - 120.0f, krHelpBarBaseY);
        ((CFeSprite *)m_sprites[3])->SetText(&pos, &pivot, &colour, &colour2, 27.0f, krHelpTextStretch, text2, 1, FLT_MAX);
        SetAmount(0, true);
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
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C (g_soundMgr+0x2E1C)

// FUNCTION: 0x000ca700
// Sets an amount of money (`pos`): behind the left label or, with `last`, before the right one. The amount pulses, and
// the counting sound starts if it is not running.
void CB3HelpBarComponent::SetAmount(int pos, bool last)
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

#define g_crashSceneActive IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80

// The pulse of the two amounts. UpdateFrame must use these arrays as members.
struct SHelpBarView
{
    char          m_00[0x14];
    CFeSpriteDef *sprites[4];           // +0x14 left label, left amount, right amount, right label
    CFeSpriteDef *root;                 // +0x24
    CVec2         baseSize[2];          // +0x28 the two amounts' rest size
    CVec2         basePos[2];           // +0x38 and rest position
    char          m_48[0x54 - 0x48];
    float         pulseStart[2];        // +0x54 g_audioTime when the amount was set
    char          m_5c[0x6f - 0x5c];
    bool          pulsing[2];           // +0x6F
};

// Slides a sprite up into the bar during the screen's opening: `t` = 0 is 32 pixels below its place, 1 is at it.
// `p` must be the caller's, and the sprite must be read through `slot` but written through `s`.
static __forceinline void HelpDropY(CFeSpriteDef *const &slot, float t, CVec2 &p)
{
    CFeSpriteDef *s = slot;
    p = slot->pos;
    const CVec2 &size = slot->size;
    p.y = ((krHelpBarBaseY + 32.0f) - size.y * krHalf) - t * 32.0f;
    s->pos = p;
}

// Scrolls the help text on, or sets the new one when another entry is selected.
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
        // ONLY-MATCHING: equal arms, for 0xCA8F0
        scroll->y = (shown > 7 ? dt : dt) + scroll->y;
    }
}

// FUNCTION: 0x000ca8f0 ?UpdateFrame@CB3HelpBarComponent@@
// Slot 0, the per-frame update. While the screen opens or closes (phase 2-4) the bar slides in and out. In phase 5 an
// amount pulses for 0.8 s after it was set, the two amounts slide to each other's label (SwapAmounts), and the help
// text scrolls or changes. `p` must be one variable for the whole function.
void CB3HelpBarComponent::UpdateFrame(int arg)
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
            if (!v->pulsing[i] || !g_crashSceneActive)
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
            // the positions must go through a copy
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
        // this arm must stand last, and the mode must be read again for each test
        float t = g_feFade.m_progress;
        HelpDropY(box, t, p);
        if (Raw<unsigned char>(0x6e) == 1 || Raw<unsigned char>(0x6e) == 2) {
            CFeSpriteDef *left = m_sprites[1];      // must be a local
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
// Changes the help text of the open bar; without a text the bar stays empty.
void CB3HelpBarComponent::SetText(const unsigned short *text, bool a, bool b, float width)
{
    g_singleHelp.list.pos = 0;
    g_singleHelp.list.count = 1;
    g_singleHelp.text = text;
    int tex = g_feFade.m_texDict.m_textureId;
    Raw<CFeListPos *>(0xc) = &g_singleHelp.list;
    Raw<CFeHelpText *>(0x10) = &g_singleHelp;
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
    g_feFade.m_texDict.m_layers[m_layer].m_clipNode = 0;
    if (m_root) {
        FeFreeRootSprite(m_root);
        m_root = 0;
    }
}

// FUNCTION: 0x000cae20
// Starts the slide in which the two amounts change places: from the present positions (+0x5C, +0x60) to the place before
// the right label (+0x64) and behind the left one (+0x68).
void CB3HelpBarComponent::SwapAmounts()
{
    Raw<float>(0x5c) = m_sprites[1]->pos.x;
    Raw<float>(0x60) = m_sprites[2]->pos.x;
    Raw<float>(0x64) = m_sprites[3]->pos.x - m_sprites[1]->size.x - g_k3A7950;
    Raw<float>(0x68) = m_sprites[0]->size.x + m_sprites[0]->pos.x + g_k3A7950;
    Raw<bool>(0x6c) = true;
}

#include "core/startvalue.h"
