// CB3VSelectComponent (g_widgetMgr+0xAC4): the standard menu of the front end: up to nine lines of text, one below the
// other, with a bar behind the selected one. A line can have the word "NEW" above it.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"

const float krBarScale = 0.6f;

#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"         // CMenuItem
#include "frontend/felist.h"
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "cg1/fenode.h"
#include "frontend/feicons.h"
#include "hud/hudwidget.h"
#include "hud/timerwidget.h"          // FormatTitleText
#include "core/textbank.h"
#include <float.h>
#include "core/conv.h"
#include "core/maths.h"                 // ClampF (the staggered slide clamp)
#include "render/graphicsmgr.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "frontend/scrollbar.h"           // CFeSprite, g_iconRects
#include "frontend/menudesc.h"
#include "core/vec2init.h"
#include "cg1/wstring.h"
#include "track/texdict.h"
#include "frontend/fesprite.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krItemGap       = 2.0f;
const float krSlideShare    = 0.9f;
const float krSlideDistance = 320.0f;
const float krHalfWay       = 0.5f;
const float krBarTravel     = 640.0f;
const float krFullAlpha     = 1.0f;
const float krNoTime        = 0.0f;

const CVec2 kBarBorder(4.0f, 4.0f);                                     // 0x00408AF0
const float krHighlightRatio = krBarScale;                              // 0x00572188 0.6
const float krSelectCursorPaddingPixels = krHighlightRatio * 18.0f + kBarBorder.x; // 0x00572148 14.8
const float krItemWindow = 1.0f - krSlideShare;                         // 0x005721AC 0.1
const float krInvItemSpan = 1.0f / krItemWindow;                        // 0x00572150 10
const float krShowDuration = krFontScaleY;                              // 0x00572158 0.4

// Never called: it only keeps constants in the file that the game's file has too. Several of them stand as plain
// numbers in the code below and must stay so.
inline float UnplacedConstants327(float r) { return r * krSlideDistance + r * krFullAlpha + r * krNoTime + r * krPopupWidth; }

// CB3VSelectComponent as Init uses it.
struct C558Init
{
    char  m_00[0x14];
    void *sprites[2][9];                // +0x14
    char  m_5C[0xC4 - 0x5C];
    float slideTime;                         // +0xC4
};

// FUNCTION: 0x000f0df0
void CB3VSelectComponent::Init()
{
    Register(4);
    C558Init *d = (C558Init *)this;
    for (int i = 0; i < 9; i++) {
        d->sprites[0][i] = 0;
        d->sprites[1][i] = 0;
    }
    d->slideTime = -1.0f;
}

// The layout of m_data (the object starts at +0x0C).
struct C558Data
{
    CFeListPos   *list;                 // +0x0C
    CMenuItem    *items;                // +0x10
    CFeSpriteDef *sprites[18];          // +0x14 the nine lines, then their "NEW" labels
    CFeSpriteSetup *bar;                // +0x5C
    CFeSpriteDef *m_60;                 // +0x60 (layer)
    char          newText[0xA8 - 0x64];
    CFeSpriteDef *root;                 // +0xA8
    float         hiddenX;                 // +0xAC
    float         itemH;                // +0xB0
    float         selectedHeight;                 // +0xB4 height of the selected item
    float         y;                    // +0xB8
    float         width;                // +0xBC
    float         maxTextWidth;
    float         slideTime;                 // +0xC4
    float         pulseTime;                 // +0xC8
    float         glowTime;                 // +0xCC (glow timer)
    bool          glowFading;                 // +0xD0 (glow direction)
    bool          fromRight;                 // +0xD1 (items slide in from the right: Setup's `flag`)
    bool          slidingOut;                 // +0xD2
    bool          keepSelected;                 // +0xD3
    bool          centred;              // +0xD4
};

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0

// FUNCTION: 0x000f0e70
void CB3VSelectComponent::SetupDefault(CFeListPos *list, CMenuItem *items, float width)
{
    Setup(krMenuIndent, 240.0f, krMenuGapX, krMenuGapY, list, items, false, width, false);
}

// FUNCTION: 0x000f1160 ?RefreshItem@CB3VSelectComponent@@QAEXH_NM@Z
// Redraws item `index`: its label (colour by state, shrunk to fit width maxTextWidth) and, if the item has
// one, the "NEW" above it. `width` is really the x position. (`enabled` of an item means greyed out.)
void CB3VSelectComponent::RefreshItem(int index, bool selected, float width)
{
    CONV_STACK_THIS();
    C558Data &d = *(C558Data *)m_data;
    CVec2 pivot(0.0f, 0.5f);
    float y = (d.itemH + krItemGap) * (float)index + d.y;
    int style;
    float height;
    if (d.items[index].enabled) {
        style = 2;
    } else if (selected) {
        style = 1;
    } else {
        style = 0;
    }
    if (selected) {
        height = d.selectedHeight;
        d.pulseTime = 0.0f;
    } else {
        height = d.itemH;
    }
    CFont *font = g_graphicsManager.m_font;
    const unsigned short *text = d.items[index].text;
    float w = HudFontTextWidth(font, text);
    if (w * height > d.maxTextWidth)
        height = d.maxTextWidth / w;
    if (d.centred)
        pivot.x = 0.5f;
    CFeSpriteDef *spr = d.sprites[index];
    CVec2 anchor(width, y);
    spr->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &(&g_feFade.colour)[style], text, DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
    if (d.sprites[9 + index]) {
        wchar_t *buf = (wchar_t *)d.newText;
        FormatTitleText(buf, (const wchar_t *)g_textBank->strings[0xF4], 0x20, false);
        CVec2 pivot2(0.5f, 1.15f);
        CVec2 pos(width, y);
        ((CHudSprite *)d.sprites[9 + index])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot2, &g_feFade.m_white, 1, 2, 0, d.itemH * 0.75f, buf, 0, FLT_MAX);
    }
}

// FUNCTION: 0x000f1320 ?MoveBar@CB3VSelectComponent@@QAEXM@Z
// Puts the bar behind the selected line; `t` (0..1) goes from full width to the width of the text.
// The order of the variables must stay.
void CB3VSelectComponent::MoveBar(float t)
{
    C558Data &d = *(C558Data *)m_data;
    int idx = d.list->pos;
    CFeSpriteDef *item = d.sprites[idx];
    float top = item->size.x + krSelectCursorPaddingPixels;
    float base = d.width * 2.0f + krMenuTotalWidth;
    float half = 0.0f;
    t = (top - base) * t + base;
    float diff = t - top;
    float width = diff + krBarTravel;
    float x = diff * -0.5f;
    if (d.centred)
        half = item->size.x * 0.5f;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(x - half, (d.itemH + krItemGap) * (float)idx + d.y);
    d.bar->SetupBar(&anchor, &pivot, width, d.width, t, &g_feFade.m_white);
}

// FeFreeRootSprite (0x1C1610), inline: frees a node's children, then the node itself from its parent's list.
static __forceinline void FreeRootInline(CGt2dFrame *node)
{
    node->FreeChildren();
    CFeBlock *block = (CFeBlock *)node - 1;
    CFeBlockList *list = &node->parent->kids;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next ? block->next : 0;     // ONLY-MATCHING: the test changes nothing
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x000f1db0
// Slot 1: closes the menu: frees the lines, their "NEW" labels, the bar and the root node.
void CB3VSelectComponent::Release()
{
    C558Data &d = *(C558Data *)m_data;
    int layer = m_layer;
    m_active = false;                   // must stand here
    int textLayer = layer + 1;
    int l2 = layer + 2;
    int l3 = layer + 3;
    int i = 0;
    do {
        if (d.sprites[i + 9]) {
            g_feFade.m_texDict.FreeInline(d.sprites[i + 9], l3);
            d.sprites[i + 9] = 0;
        }
        if (!d.sprites[i])
            break;                      // the list ends at the first item without a sprite (0xF1E31 -> 0xF1E99)
        g_feFade.m_texDict.FreeInline(d.sprites[i], l2);
        d.sprites[i] = 0;
        i++;
    } while (i < 9);
    if (d.m_60) {
        g_feFade.m_texDict.FreeInline(d.m_60, layer);
        d.m_60 = 0;
    }
    // the game does not test the bar for null (0xF1EE8)
    g_feFade.m_texDict.FreeInline(d.bar, textLayer);
    d.bar = 0;
    FreeRootInline((CGt2dFrame *)d.root);
    d.root = 0;
}

// FUNCTION: 0x000f1f90
void CB3VSelectComponent::SetItemDisabled(int index, bool disabled)
{
    C558Data &d = *(C558Data *)m_data;
    d.items[index].enabled = !disabled;
    RefreshItem(index, *(int *)(m_data + 0x98) == index, d.width);
}

// FUNCTION: 0x000f1fc0
// Slides the menu out (`a`; with `b` the selected line stays and fades) or in again, while the screen stays open.
void CB3VSelectComponent::StartSlide(bool a, bool b)
{
    C558Data &d = *(C558Data *)m_data;
    if (d.slideTime < 0.0f)
        d.slideTime = 0.0f;
    d.slidingOut = a;
    d.keepSelected = b;
    if (!a) {
        for (int i = 0; i < d.list->count; i++)
            RefreshItem(i, false, d.hiddenX);
    }
}

// CGt2dFrame::AddChild (0x1C1530), inline: a new node under `f`. The order of the stores and the pointers must stay.
static __forceinline CGt2dFrame *FrameAddChild(CGt2dFrame *f)
{
    CFeBlockList *k = &f->kids;
    CFeBlock *block = k->heap->freeList;
    if (!block)
        block = 0;                              // ONLY-MATCHING: changes nothing
    else {
        k->heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = k->used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        k->used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    block++;
    n = (CGt2dFrame *)block;
    n->parent = f;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    CVec4 *col = &n->colour;
    col->x = 1.0f;
    col->y = 1.0f;
    col->z = 1.0f;
    col->w = 1.0f;
    return n;
}

// FUNCTION: 0x000f0ea0 ?Setup@CB3VSelectComponent@@QAE_NMMMMPAUCFeListPos@@PAUCMenuItem@@_NM2@Z
// Opens the menu: a line per entry, `y` is the height of its middle, `gap` the text height of the selected line (`itemH`
// of the others), `width` the longest a line may be. With `b1C` the lines are centred on `x`, with `flag` they slide in
// from the right. An entry with `highlight` gets the word "NEW" above it.
bool CB3VSelectComponent::Setup(float x, float y, float itemH, float gap, CFeListPos *list,
                          CMenuItem *items, bool b1C, float width, bool flag)
{
    // must be a macro, not a reference
#define d (*(C558Data *)m_data)
    m_active = true;                    // these two must come first
    m_0B = false;
    int layer = m_layer;
    int l2 = layer + 2;
    int l3 = layer + 3;
    int textLayer = layer + 1;
    *(float *)(m_data + 0xCC - 0x0C) = 0.4f;
    d.maxTextWidth = width;
    *(bool *)(m_data + 0xD0 - 0x0C) = false;
    *(bool *)(m_data + 0xD1 - 0x0C) = flag;
    d.width = x;
    d.hiddenX = flag ? x + 320.0f : x - 320.0f;
    d.pulseTime = -1.0f;
    d.itemH = itemH;
    d.list = list;
    d.items = items;
    *(int *)(m_data + 0xA4 - 0x0C) = -1;
    d.selectedHeight = gap;
    CGt2dFrame *root = FrameAddChild((CGt2dFrame *)g_feFade.m_texDict.m_textureId);
    d.root = (CFeSpriteDef *)root;
    // must go through the member, not `root`
    CGt2dFrame *r = (CGt2dFrame *)d.root;
    r->pos.x = 0.0f;
    r->pos.y = 0.0f;
    r->size.x = 1.0f;
    r->size.y = 1.0f;
    r->colour.x = 1.0f;
    r->colour.y = 1.0f;
    r->colour.z = 1.0f;
    r->colour.w = 1.0f;
    d.y = y - ((float)d.list->count - 1.0f) * (d.itemH + krItemGap) * 0.5f;
    for (int i = 0; i < d.list->count; i++) {
        d.sprites[i] = g_feFade.m_texDict.Alloc((int)d.root, l2);
        CFeSpriteDef *&title = d.sprites[9 + i];
        CFeSpriteDef *old = title;      // must be read before the test
        if (d.items[i].highlight && !old) {
            title = g_feFade.m_texDict.Alloc((int)d.root, l3);
        } else if (old) {
            g_feFade.m_texDict.FreeInline(old, l2);    // the game frees it in layer+2 and keeps the pointer
        }
        RefreshItem(i, false, d.hiddenX);
    }
    d.bar = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc((int)d.root, textLayer);
    MoveBar(0.0f);
    d.centred = b1C;
    d.m_60 = 0;
    d.slidingOut = true;
    d.keepSelected = true;
    d.slideTime = -1.0f;
    return true;
}
#undef d

#include "audio/sfxplayer.h"

// Sets a sprite's x through a copy of the whole pair.
static __forceinline void SetPosX(CFeSpriteDef *s, float x)
{
    CVec2 p = s->pos;
    p.x = x;
    s->pos = p;
}

// Centres the "NEW" on its line, whose sprite is nine entries before it.
static __forceinline void C558PlaceTitle(CFeSpriteDef **title)
{
    CFeSpriteDef *t = title[0];
    if (t)
        t->pos = CVec2(title[-9]->pos.x - 0.5f * t->size.x, t->pos.y);
}

// The items other than `keep` move together to the side by (1 - t) * 320; `keep` fades and flashes.
static __forceinline void C558SlideOut(CB3VSelectComponent *w, C558Data &d, const float &t, int keep, bool fadeTitle,
                                       CVec2 &p)
{
    float u = t;
    if (*(int *)((char *)&d + 0x98) >= 0) {
        *(int *)((char *)&d + 0x98) = -1;
        int i = 0;
        if (i < d.list->count) {
            do {
                if (i == keep) {
                    w->RefreshItem(i, true, d.width);
                    d.sprites[i]->m_2C = -1.0f;
                } else {
                    w->RefreshItem(i, false, d.width);
                }
                i++;
            } while (i < d.list->count);
            // ONLY-MATCHING: the same value again (volatile, equal arms)
            u = (int)w > 0 ? *(MATCH_VOLATILE const float *)&t : *(MATCH_VOLATILE const float *)&t;
        }
    }
    float flash, alpha;
    if (u < krHalfWay) {             // this arm must be the first (0xF1554)
        alpha = u * 2.0f;
        flash = 1.0f - alpha;
    } else {
        alpha = 1.0f;
        flash = -1.0f;
    }
    float x;
    const float off = 1.0f - u;
    if (d.fromRight)
        x = off * 320.0f + d.width;
    else
        x = d.width - off * 320.0f;
    int i = 0;
    if (d.list->count > 0) {
        CFeSpriteDef **title = &d.sprites[9];
        do {
            if (i != keep) {
                CFeSpriteDef *s = title[-9];
                p = s->pos;
                if (d.centred && !fadeTitle)
                    p.x = x - s->size.x * 0.5f;
                else
                    p.x = x;
                s->pos = p;
                C558PlaceTitle(title);
            }
            i++;
            title++;
        } while (i < d.list->count);
    }
    if (keep >= 0) {
        CVec4 *colour = &d.sprites[keep]->colour;
        CVec4 c = *colour;
        c.w = alpha;
        *colour = c;
        // the flash value +0x2C, which must go through the sprite's draw data (+0x20, 0xF1658)
        float *drawData = (float *)&d.sprites[keep]->invSize;
        drawData[3] = flash < 0.0f ? -1.0f : flash + 2.0f;
        CFeSpriteDef *t2 = d.sprites[9 + keep];
        if (fadeTitle && t2)
            t2->colour = c;
    }
}

// FUNCTION: 0x000f1410 ?UpdateFrame@CB3VSelectComponent@@
// Slot 0, the per-frame update: the slide in/out of the items (timer +0xC4, or
// the screen transition in phases 2-4), and in phase 5 the pulse of the root's alpha, the selection change (sound, the
// old and new items redrawn, the bar moved) and the flash of the selected item (+0xC8).
// The order of the arms, and the x written out in each arm, must stay.
void CB3VSelectComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    CVec2 tmp;          // must be one variable for the function
#define d (*(C558Data *)m_data)
    if (d.slideTime >= 0.0f)
        d.slideTime = dt + d.slideTime;
    if (d.slidingOut) {
        if (d.slideTime >= krShowDuration)
            d.slideTime = krShowDuration;
    } else if (d.slideTime >= krShowDuration) {
        d.slideTime = -1.0f;
    }
    if (d.slideTime >= 0.0f) {
        // sliding out (0xF14A1), else in
        if (d.slidingOut) {
            float t = (krShowDuration - d.slideTime) / krShowDuration;
            int keep = d.keepSelected ? (int)d.list->pos : -1;
            C558SlideOut(this, d, t, keep, true, tmp);
            MoveBar(t);
            return;
        }
        {
            float t = d.slideTime / krShowDuration;
            int n = d.list->count;
            float step = 0.9f / (float)n;
            int i = 0;
            if (n > 0) {
                do {
                    // must be indexed, with the title first
                    CFeSpriteDef *&title = d.sprites[9 + i];
                    const float off = (float)i * step;
                    const float v = ClampF(t, off, krItemWindow + off);
                    float x = 1.0f - (v - off) * krInvItemSpan;
                    CFeSpriteDef *s = d.sprites[i];
                    CVec2 p = s->pos;
                    if (d.fromRight)
                        p.x = x * 320.0f + d.width;
                    else
                        p.x = d.width - x * 320.0f;
                    s->pos = p;
                    C558PlaceTitle(&title);
                    i++;
                } while (i < d.list->count);
            }
            MoveBar(t);
            return;
        }
    }
    switch (g_feFade.m_phase) {
    case 2: {
        // The items slide in from the side, one after another (t: 0..1 of the whole slide).
        int n = d.list->count;
        float step = 0.9f / (float)n;
        float t = g_feFade.m_progress;
        float half = 0.0f;
        int i = 0;
        if (n > 0) {
            do {
                CFeSpriteDef *&title = d.sprites[9 + i];
                float off = (float)i * step;
                float v = ClampF(t, off, off + krItemWindow);
                CFeSpriteDef *s = d.sprites[i];
                float x = 1.0f - (v - off) * krInvItemSpan;
                tmp = s->pos;
                if (d.centred)
                    half = s->size.x * 0.5f;
                if (d.fromRight)
                    tmp.x = x * 320.0f + d.width - half;
                else
                    tmp.x = d.width - x * 320.0f - half;
                s->pos = tmp;
                C558PlaceTitle(&title);
                i++;
            } while (i < d.list->count);
        }
        MoveBar(t);
        return;
    }
    // the order of the cases must stay (0xF1D9C)
    case 5: {
        CVec4 glow = g_feFade.m_white;      // the root's colour, alpha set below
        float a;
        a = d.glowTime;
        if (d.glowFading) {
            a -= dt;
            d.glowTime = a;
            if (a <= 0.0f) {
                a = 0.0f;
                d.glowTime = a;
            } else {
                a *= krInvFontScaleX;
            }
        } else {
            a += dt;
            d.glowTime = a;
            if (a >= 0.4f) {
                a = 1.0f;
                d.glowTime = 0.4f;
            } else {
                a *= krInvFontScaleX;
            }
        }
        glow.w = a;
        d.root->colour = glow;
        int &sel = *(int *)(m_data + 0xA4 - 0x0C);
        if ((int)d.list->pos != sel) {
            if (sel < 0) {
                int i = 0;
                if (d.list->count > 0) {
                    CFeSpriteDef **title = &d.sprites[9];
                    do {
                        CFeSpriteDef *s = title[-9];
                        tmp = s->pos;
                        if (d.centred)
                            tmp.x = d.width - s->size.x * 0.5f;
                        else
                            tmp.x = d.width;
                        s->pos = tmp;
                        C558PlaceTitle(title);
                        i++;
                        title++;
                    } while (i < d.list->count);
                }
            } else {
                RefreshItem(sel, false, d.width);
            }
            g_sfx.PlayVertical();
            const float width = d.width;
            sel = d.list->pos;
            RefreshItem(sel, true, width);
            MoveBar(1.0f);
            // ONLY-MATCHING: dt again (volatile, equal arms)
            dt = (int)this > 0 ? *(MATCH_VOLATILE float *)&arg : *(MATCH_VOLATILE float *)&arg;
        }
        if (d.pulseTime < 0.0f)
            return;
        d.pulseTime = dt + d.pulseTime;
        float flash = d.pulseTime;           // must be a local
        d.sprites[sel]->m_2C = flash < 0.4f ? flash * krInvFontScaleY : -1.0f;
        return;
    }
    case 3:
    case 4: {
        float progress = g_feFade.m_progress;
        int keep = g_feFade.m_phase == 3 ? (int)d.list->pos : -1;
        C558SlideOut(this, d, progress, keep, false, tmp);
        MoveBar(progress);
        return;
    }
    }
}
#undef d

// The same without `flag` (used by modeselect.cpp).
void CB3VSelectComponent::Setup(float x, float y, float itemH, float gap, short *cursor, CMenuItem *items, bool flag,
                          float width)
{
    Setup(x, y, itemH, gap, (CFeListPos *)cursor, items, flag, width, false);
}

#include "core/startvalue.h"
