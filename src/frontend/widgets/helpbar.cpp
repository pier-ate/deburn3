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

const float krHelpTextSlant = 0.6f;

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
#include "world/entitymgr.h"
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
const float krAmountPulseTime     = 0.8f;
const float krHalf            = 0.5f;
const float krFullScale       = 1.0f;

extern const float krHelpMidX = krMenuTotalWidth * 0.5f;                // 0x00570868 320
extern const float krHelpBarBaseY = krLayoutSizeY - 80.0f;              // 0x00570848 400
extern const float krHelpBarSizeX = krMenuTotalWidth - 32.0f;           // 0x0057087C 608
const CVec2 kInvBarExtent(1.0f / krHelpBarSizeX, 1.0f / krHelpBoxHeight); // 0x00407300 0.00164474
const float krIconSlant = krHelpTextSlant;                                 // 0x005708C4 0.6: a factor of the letters' slant too
const float krHelpHalfPulse = krFontScaleX;                         // 0x00570814 0.4 s: half of an amount's pulse

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants298(float r) { return r * krHelpIconGap + r * krHelpTextGap + r * krHelpBoxMargin + r * krHelpBarHeight + r * krFullScale; }

// The help box sprite's layout (a text sprite of the 2D library; only what is set here).
struct CFeHelpBox
{
    CVec2                 pos;          // +0x00
    CVec2                 size;         // +0x08
    CVec4                 colour;       // +0x10
    const unsigned short *text;         // +0x20
    float                 scrollTime;         // +0x24 how far it has scrolled, in seconds (100 pixels each)
    float                 width;        // +0x28 of the text and the gap
    float                 gap;         // +0x2C
    char                  m_pad30[0x3C - 0x30];
    PFN_FeSpriteDraw      draw;         // +0x3C

    void Setup(const unsigned short *text, bool restart, bool atLeft, float gapWidth);  // 0x000C9870
};

void DrawHelpBox(CFeSpriteDef *spr, void *ctx);     // 0x000C9990

// FUNCTION: 0x000c9870
// Puts a help text into the bar: `gapWidth` is the gap before it repeats, `restart` starts the scrolling again, and with
// `atLeft` the text begins at the left edge of the bar instead of coming in from the right.
void CFeHelpBox::Setup(const unsigned short *text, bool restart, bool atLeft, float gapWidth)
{
    CONV_STACK(text);
    CONV_STACK(gapWidth);
    CFeHelpBox *box = this;
    float cy = krHelpBarBaseY + 32.0f;      // krHelpBarHeight; must be a plain number here and in HelpDropY
    CVec2 size(krHelpBarSizeX, krHelpTextSize);
    float advance = MeasureFontAdvance(g_graphicsManager.m_font, text);
    box->gap = gapWidth;
    box->text = text;
    box->width = advance * krHelpTextSize + gapWidth;
    if (restart)
        box->scrollTime = atLeft ? (advance * krHalf + size.x) * 0.01f : 0.0f;
    CVec2 pivot(0.5f, 0.5f);
    CVec2 off = pivot * size;
    CVec2 anchor(krHelpMidX, cy);
    box->pos = anchor - off;
    box->size = size;
    box->colour = g_frontEndShared.m_colour30;
    box->draw = DrawHelpBox;
}

// FUNCTION: 0x000c9990
// Draw callback of the help text: lays it out word by word from the scroll offset on, and again behind itself until the bar
// is full; the words left of the bar are not drawn.
void DrawHelpBox(CFeSpriteDef *spr, void *ctxp)
{
    CFeHelpCtx *ctx = (CFeHelpCtx *)ctxp;
    float boxW = krHelpBarSizeX;
    CVec2 scale = spr->size * kInvBarExtent;
    CVec2 box = spr->pos + spr->size;
    const unsigned short *text = ctx->text;
    float off = ctx->scrollTime * kHundred - boxW;
    if (off > boxW) {
        float period = ctx->width;
        off -= (float)(int)(off / period) * period;
    }
    CVec2 pos(spr->pos.x - scale.x * off, spr->pos.y);
    for (;;) {
        int n = FeHelpLayoutLine(&scale, &pos, &text, spr, ctx);
        if (pos.x > spr->pos.x) {
            if (n > 0) {
                Set2DTexture((C2DTexture *)g_graphicsManager.m_font->texture);
                CVec2 origin(0.0f, 0.0f);
                Draw2DTexturedStrip(&spr->colour, &origin, g_2dCorners, n, g_2dUVs);   // 0x1C7710
            }
            if (pos.x > box.x)
                break;
        }
    }
}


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
// rewinds *text to ctx->text and adds the gap (scaled). Returns the point count.
// The order of the variables and the one test behind the loop must stay.
int FeHelpLayoutLine(CVec2 *scale, CVec2 *pos, const unsigned short **text, CFeSpriteDef *spr, CFeHelpCtx *ctx)
{
    const unsigned short *t = *text;
    const CFontGlyph *g = g_graphicsManager.m_font->Find(*t);
    CVec2 *u = g_2dUVs;                 // &g_2dCorners[n] / &g_2dUVs[n], walked with n
    float baseline = spr->size.y + spr->pos.y;
    float slant = krIconSlant * scale->x * krHelpTextSlant;
    CVec2 *c = g_2dCorners;
    unsigned n = 0;
    CVec2 texSize = g_graphicsManager.m_font->texSize;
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
        g = g_graphicsManager.m_font->Find(*t);
    }
    if (*t == 0) {
        *text = ctx->text;
        pos->x = ctx->gap * scale->x + pos->x;
        return n;
    }
    *text = t;
    return n;
}

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C the single help entry

// FUNCTION: 0x000c9f10
void CB3HelpBarComponent::SetHelpOne(const unsigned short *text, bool atLeft, float gap)
{
    g_singleHelp.text = text;
    g_singleHelp.list.pos = 0;
    g_singleHelp.list.count = 1;
    SetHelp(&g_singleHelp, gap,&g_singleHelp.list, atLeft);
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
    ((CGt2dFrame *)(block + 1))->parent = parent;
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
    ((CGt2dFrame *)(block + 1))->parent = parent;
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
    CGt2dFrame *root = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    m_sprites[0] = 0;
    m_mode = MODE_HELP;
    m_root = (CFeSpriteDef *)FeAddChildInlineG(root);
    float x = krHelpMidX;
    FeResetRect(m_root);
    float w = krHelpBarSizeX;
    m_root->pos = CVec2(x - w * krHalf, krHelpBarBaseY - 14.0f);
    m_root->size = CVec2(w, krHelpTextSize);
    g_frontEndShared.m_spritePool.m_layers[m_layer].m_clipNode = (CGt2dFrame *)m_root;
    return true;
}

// FUNCTION: 0x000ca090 ?SetHelp@CB3HelpBarComponent@@
// Opens the bar with help texts, one per entry of the menu; `list` says which entry is selected. Only the address of
// help->text is kept, as an array of texts: the main menu passes a plain array of pointers (mainmenu.cpp), the others the
// single text of g_singleHelp. `gap` is the room before a text repeats.
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float gap, CFeListPos *list, bool atLeft)
{
    m_active = true;
    m_0B = false;
    int tex = g_frontEndShared.m_spritePool.m_rootNode;
    m_gap = gap;
    m_sprites[0] = g_frontEndShared.m_spritePool.Alloc(tex, m_layer);
    m_root = (CFeSpriteDef *)FeAddChildInlineF((CGt2dFrame *)tex);
    FeResetRect(m_root);
    float w = krHelpBarSizeX;
    m_root->pos = CVec2(krHelpMidX - w * krHalf, krHelpBarBaseY - 14.0f);
    m_root->size = CVec2(w, krHelpTextSize);
    g_frontEndShared.m_spritePool.m_layers[m_layer].m_clipNode = (CGt2dFrame *)m_root;
    m_list = list;
    m_texts = &help->text;
    m_shown = -1;
    m_mode = MODE_HELP;
    ((CFeHelpBox *)m_sprites[0])->Setup(help->text, true, atLeft, m_gap);
    return true;
}

// FUNCTION: 0x000ca200 ?AwardPrepare@CB3HelpBarComponent@@QAE_NPBG@Z
// Opens the bar with one plain line of text in its middle.
bool CB3HelpBarComponent::AwardPrepare(const unsigned short *text)
{
    m_active = true;
    m_0B = false;
    int tex = g_frontEndShared.m_spritePool.m_rootNode;
    m_sprites[0] = g_frontEndShared.m_spritePool.Alloc(tex, m_layer);
    m_root = (CFeSpriteDef *)FeAddChildInlineH((CGt2dFrame *)tex);
    FeResetRect(m_root);
    // the constants must be used here directly, without local copies
    m_root->pos = CVec2(krHelpMidX - krHelpBarSizeX * krHalf, krHelpBarBaseY - 14.0f);
    m_root->size = CVec2(krHelpBarSizeX, krHelpTextSize);
    g_frontEndShared.m_spritePool.m_layers[m_layer].m_clipNode = (CGt2dFrame *)m_root;
    m_list = 0;
    m_texts = 0;
    m_shown = -1;
    m_mode = MODE_LINE;
    {
        CVec2 pivot(0.5f, 0.5f);
        CVec2 pos(krHelpMidX, krHelpBarBaseY);
        ((CHudSprite *)m_sprites[0])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_frontEndShared.m_white, 1, 1, 0, krHelpTextSize, (const wchar_t *)text, 0, FLT_MAX);
    }
    return true;
}

// FUNCTION: 0x000ca3a0
// Opens the bar for money: the label `text` on the left with an amount behind it and, when there is a `text2`, that label
// on the right with an amount before it. Both amounts begin at 0. Each SetText call must have a block of its own.
bool CB3HelpBarComponent::CrashScorePrepare(const unsigned short *text, const unsigned short *text2)
{
    int tex = g_frontEndShared.m_spritePool.m_rootNode;
    m_active = true;
    m_0B = false;
    unsigned short *t0 = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 16;                 // must be `+=`
    m_amountTexts[0] = t0;
    unsigned short *t1 = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 16;
    m_amountTexts[1] = t1;
    bool two = text2 != 0;
    m_sprites[0] = g_frontEndShared.m_spritePool.Alloc(tex, m_layer);
    m_sprites[1] = g_frontEndShared.m_spritePool.Alloc(tex, m_layer);
    if (two) {
        m_sprites[3] = g_frontEndShared.m_spritePool.Alloc(tex, m_layer);
        m_sprites[2] = g_frontEndShared.m_spritePool.Alloc(tex, m_layer);
    }
    m_root = (CFeSpriteDef *)FeAddChildInlineI((CGt2dFrame *)tex);
    FeResetRectB(m_root);
    float px = krHelpMidX;
    float w = krHelpBarSizeX;
    m_root->pos = CVec2(px - w * krHalf, krHelpBarBaseY - 14.0f);
    m_root->size = CVec2(w, krHelpTextSize);
    g_frontEndShared.m_spritePool.m_layers[m_layer].m_clipNode = (CGt2dFrame *)m_root;
    m_list = 0;
    m_texts = 0;
    m_shown = -1;
    m_mode = (two != 0) + MODE_ONE_AMOUNT;
    CVec4 colour = Lerp(g_hudManager.yellow, g_hudManager.orange, 0.25f);
    CVec4 colour2;
    colour2 = g_hudManager.orange;
    {
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(45.0f, krHelpBarBaseY);
        ((CFeSprite *)m_sprites[0])->SetText(&pos, &pivot, &colour, &colour2, 27.0f, krHelpTextStretch, text, FETEXT_OUTLINE, FLT_MAX);
    }
    SetAmount(0, false);
    if (two) {
        CVec2 pivot(0.0f, 0.5f);
        CVec2 pos(krMenuPageRightEdge - 120.0f, krHelpBarBaseY);
        ((CFeSprite *)m_sprites[3])->SetText(&pos, &pivot, &colour, &colour2, 27.0f, krHelpTextStretch, text2, FETEXT_OUTLINE, FLT_MAX);
        SetAmount(0, true);
    }
    for (int i = 0; i < 2; i++) {
        m_pulseStart[i] = -1.0f;
        m_pulsing[i] = false;
    }
    m_swapFrom[0] = 0.0f;
    m_swapFrom[1] = 0.0f;
    m_swapTo[0] = 0.0f;
    m_swapTo[1] = 0.0f;
    m_swapping = false;
    return true;
}

static CVec2 s_pivotLeft(0.0f, 0.5f);   // 0x407308
static CVec2 s_pivotRight(1.0f, 0.5f);  // 0x407310
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C (g_soundMgr+0x2E1C)

// FUNCTION: 0x000ca700
// Sets an amount of money: behind the left label or, with `right`, before the right one. The amount pulses, the counting
// sound starts if it is not running, and the engines are quieter for ten seconds.
void CB3HelpBarComponent::SetAmount(int amount, bool right)
{
    CONV_STACK_THIS();
    CONV_STACK(amount);
    CONV_STACK(right);
    UTF16 *text = right ? m_amountTexts[1] : m_amountTexts[0];
    CVec4 base;
    base = g_hudManager.yellow;
    CVec4 colour = Lerp(g_hudManager.yellow, g_hudManager.orange, 0.75f);
    FormatMoney(text, amount);
    if (!g_sfx.m_countBusy) {
        SfxPlayInline(0, SOUND_COUNT, 0.25f, 1.0f, false, 0.0f);
        g_sfx.m_countBusy = 2;
    }
    g_engineDuckTime = g_worldTime + kTen;
    if (right) {
        CVec2 at(m_sprites[3]->pos.x - kTwenty, krHelpBarBaseY);
        ((CFeSprite *)m_sprites[2])->SetText(&at, &s_pivotRight, &base, &colour, krPromptMargin, krHelpTextStretch, text, FETEXT_OUTLINE, FLT_MAX);
        m_pulsing[1] = true;
        m_pulseStart[1] = g_audioTime;
        m_baseSize[1] = m_sprites[2]->size;
        m_basePos[1] = m_sprites[2]->pos;
    } else {
        CVec2 at(m_sprites[0]->size.x + m_sprites[0]->pos.x + kTwenty, krHelpBarBaseY);
        ((CFeSprite *)m_sprites[1])->SetText(&at, &s_pivotLeft, &base, &colour, 30.0f, krHelpTextStretch, text, FETEXT_OUTLINE, FLT_MAX);
        m_pulsing[0] = true;
        m_pulseStart[0] = g_audioTime;
        m_baseSize[0] = m_sprites[1]->size;
        m_basePos[0] = m_sprites[1]->pos;
    }
}

#define g_crashSceneActive IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80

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
static __forceinline void HelpScrollText(CB3HelpBarComponent *bar, float dt)
{
    const unsigned short *selected = (const unsigned short *)bar->m_list;       // m_list->pos
    int shown = bar->m_shown;
    if (shown != (int)*selected) {
        signed char idx = (signed char)*selected;
        bar->m_shown = idx;
        const unsigned short *const *texts = bar->m_texts;
        ((CFeHelpBox *)bar->m_sprites[0])->Setup(texts[idx], false, false, bar->m_gap);
    } else {
        CFeSpriteDef *box = bar->m_sprites[0];
        CVec2 *scroll = &box->invSize;          // its y is CFeHelpBox::scrollTime
        // ONLY-MATCHING: equal arms, for 0xCA8F0
        scroll->y = (shown > 7 ? dt : dt) + scroll->y;
    }
}

// FUNCTION: 0x000ca8f0 ?UpdateFrame@CB3HelpBarComponent@@
// Slot 0, the per-frame update. While the screen opens or closes the bar slides in and out. While it is shown an amount
// pulses for 0.8 s after it was set (only while g_crashSceneActive says that a crash event shows its opening flight or its
// aftermath; amounts are set in the aftermath), the two amounts slide to each other's label (SwapAmounts), and the help text scrolls or
// changes. `pos` must be one variable for the whole function.
void CB3HelpBarComponent::UpdateFrame(int arg)
{
    CVec2 pos;
    CFeSpriteDef *box = m_sprites[0];
    if (!box || g_frontEndShared.m_phase < CFrontEndShared::PHASE_FADE_IN)
        return;
    if (g_frontEndShared.m_phase > CFrontEndShared::PHASE_BACK) {
        if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
            return;
        // the pulse: an amount grows for the first half and shrinks for the second, around its middle
        float half = krHelpHalfPulse;
        CB3HelpBarComponent *bar = this;    // must go through a pointer
        for (int i = 0; i < 2; i++) {
            if (!bar->m_pulsing[i] || !g_crashSceneActive)
                continue;
            float time = g_audioTime - bar->m_pulseStart[i];
            if (time > krAmountPulseTime) {
                bar->m_pulsing[i] = false;
                bar->m_sprites[1 + i]->size = bar->m_baseSize[i];
                bar->m_sprites[1 + i]->pos = bar->m_basePos[i];
            } else {
                float share;
                if (half < time)
                    share = (half - (time - half)) * krHalf;
                else
                    share = time * krHalf;
                CVec2 growth = bar->m_baseSize[i] * share;
                bar->m_sprites[1 + i]->size = growth + bar->m_baseSize[i];
                bar->m_sprites[1 + i]->pos = bar->m_basePos[i] + CVec2(growth.x * -0.5f, growth.y * -0.5f);
            }
        }
        // the left amount moves to the right and the right one to the left, both in a second
        if (m_swapping) {
            // the positions must go through a copy
            CFeSpriteDef *amount = m_sprites[1];
            pos = amount->pos;
            if (pos.x >= m_swapTo[0]) {
                pos.x = m_swapTo[0];
                amount->pos = pos;
                m_swapping = false;
            } else {
                pos.x = (m_swapTo[0] - m_swapFrom[0]) / (1.0f / *(float *)&arg) + pos.x;
                amount->pos = pos;
            }
            amount = m_sprites[2];
            pos = amount->pos;
            if (m_swapTo[1] >= pos.x) {
                pos.x = m_swapTo[1];
                amount->pos = pos;
                m_swapping = false;
            } else {
                pos.x = pos.x - (m_swapFrom[1] - m_swapTo[1]) / (1.0f / *(float *)&arg);
                amount->pos = pos;
            }
        }
        if (m_mode != MODE_HELP)
            return;
        HelpDropY(m_sprites[0], 1.0f, pos);
        HelpScrollText(this, *(float *)&arg);
    } else {
        // the bar slides with everything on it; this arm must stand last, and the mode must be read again for each test
        float t = g_frontEndShared.m_progress;
        HelpDropY(box, t, pos);
        if (m_mode == MODE_ONE_AMOUNT || m_mode == MODE_TWO_AMOUNTS) {
            CFeSpriteDef *left = m_sprites[1];      // must be a local
            HelpDropY(left, t, pos);
        }
        if (m_mode == MODE_TWO_AMOUNTS) {
            HelpDropY(m_sprites[3], t, pos);
            HelpDropY(m_sprites[2], t, pos);
        }
        if (m_mode != MODE_HELP)
            return;
        HelpScrollText(this, *(float *)&arg);
    }
}

// FUNCTION: 0x000cad00
// Changes the help text of the open bar; without a text the bar stays empty.
void CB3HelpBarComponent::SetText(const unsigned short *text, bool restart, bool atLeft, float gap)
{
    g_singleHelp.list.pos = 0;
    g_singleHelp.list.count = 1;
    g_singleHelp.text = text;
    int tex = g_frontEndShared.m_spritePool.m_rootNode;
    m_list = &g_singleHelp.list;
    m_texts = &g_singleHelp.text;
    m_shown = 0;
    m_gap = gap;
    if (m_sprites[0]) {
        g_frontEndShared.m_spritePool.Free(m_layer, m_sprites[0]);
        m_sprites[0] = 0;
    }
    if (text) {
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(tex, m_layer);
        m_sprites[0] = spr;
        ((CFeHelpBox *)spr)->Setup(*m_texts, restart, atLeft, m_gap);
    }
}

// FUNCTION: 0x000cad90
// Slot 1: free the sprites and the root node.
void CB3HelpBarComponent::Release()
{
    m_active = false;
    if (m_sprites[0]) {
        g_frontEndShared.m_spritePool.Free(m_layer, m_sprites[0]);
        m_sprites[0] = 0;
    }
    if (m_sprites[1]) {
        g_frontEndShared.m_spritePool.Free(m_layer, m_sprites[1]);
        m_sprites[1] = 0;
    }
    if (m_sprites[3]) {
        g_frontEndShared.m_spritePool.Free(m_layer, m_sprites[3]);
        m_sprites[3] = 0;
    }
    if (m_sprites[2]) {
        g_frontEndShared.m_spritePool.Free(m_layer, m_sprites[2]);
        m_sprites[2] = 0;
    }
    g_frontEndShared.m_spritePool.m_layers[m_layer].m_clipNode = 0;
    if (m_root) {
        FeFreeNode(m_root);
        m_root = 0;
    }
}

// FUNCTION: 0x000cae20
// Starts the slide in which the two amounts change places: from the present positions to the place before
// the right label and behind the left one.
void CB3HelpBarComponent::SwapAmounts()
{
    m_swapFrom[0] = m_sprites[1]->pos.x;
    m_swapFrom[1] = m_sprites[2]->pos.x;
    m_swapTo[0] = m_sprites[3]->pos.x - m_sprites[1]->size.x - kTwenty;
    m_swapTo[1] = m_sprites[0]->size.x + m_sprites[0]->pos.x + kTwenty;
    m_swapping = true;
}

#include "core/startvalue.h"
