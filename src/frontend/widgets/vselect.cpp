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

const float krBarGapShare = 0.6f;

#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"         // CMenuItem
#include "frontend/felist.h"
#include "frontend/fecommon.h"
#include "frontend/barsprites.h"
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
// krSelectCursorPaddingPixels is how much wider than its text the gap between the bar's two arrows is.
const float krItemGap       = 2.0f;
const float krSlideShare    = 0.9f;
const float krSlideDistance = 320.0f;
const float krHalfWay       = 0.5f;
const float krBarWidth     = 640.0f;
const float krFullAlpha     = 1.0f;
const float krNoTime        = 0.0f;

const CVec2 kBarBorder(4.0f, 4.0f);                                     // 0x00408AF0
const float krHighlightRatio = krBarGapShare;                              // 0x00572188 0.6
const float krSelectCursorPaddingPixels = krHighlightRatio * 18.0f + kBarBorder.x; // 0x00572148 14.8
const float krItemWindow = 1.0f - krSlideShare;                         // 0x005721AC 0.1
const float krInvItemSpan = 1.0f / krItemWindow;                        // 0x00572150 10
const float krShowDuration = krFontScaleY;                              // 0x00572158 0.4

// Never called: it only keeps constants in the file that the game's file has too. Several of them stand as plain
// numbers in the code below and must stay so.
inline float UnplacedConstants327(float r) { return r * krSlideDistance + r * krFullAlpha + r * krNoTime + r * krPopupWidth; }

// FUNCTION: 0x000f0df0
void CB3VSelectComponent::Init()
{
    Register(4);
    for (int i = 0; i < 9; i++) {
        m_labels[i] = 0;
        m_newLabels[i] = 0;
    }
    m_slideTime = -1.0f;
}

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0

// FUNCTION: 0x000f0e70
void CB3VSelectComponent::SetupDefault(CFeListPos *list, CMenuItem *items, float width)
{
    Setup(krMenuIndent, 240.0f, krMenuGapX, krMenuGapY, list, items, false, width, false);
}

// FUNCTION: 0x000f1160 ?RefreshItem@CB3VSelectComponent@@QAEXH_NM@Z
// Redraws item `index` at the column `x`: its label (colour by state, shrunk to m_maxTextWidth) and, if the item has
// one, the "NEW" above it.
void CB3VSelectComponent::RefreshItem(int index, bool selected, float x)
{
    CONV_STACK_THIS();
    CVec2 pivot(0.0f, 0.5f);
    float y = (m_itemHeight + krItemGap) * (float)index + m_y;
    int style;
    float height;
    if (m_items[index].disabled) {
        style = 2;
    } else if (selected) {
        style = 1;
    } else {
        style = 0;
    }
    if (selected) {
        height = m_selectedHeight;
        m_pulseTime = 0.0f;
    } else {
        height = m_itemHeight;
    }
    CFont *font = g_graphicsManager.m_font;
    const unsigned short *text = m_items[index].text;
    float width = HudFontTextWidth(font, text);         // at a height of 1
    if (width * height > m_maxTextWidth)
        height = m_maxTextWidth / width;
    if (m_centred)
        pivot.x = 0.5f;
    CFeSpriteDef *spr = m_labels[index];
    CVec2 anchor(x, y);
    spr->SetupFontText(height, g_graphicsManager.m_font, &anchor, &pivot, &(&g_frontEndShared.colour)[style], text, DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->drawParam = -1.0f;
    if (m_newLabels[index]) {
        wchar_t *buf = (wchar_t *)m_newText;
        FormatTitleText(buf, (const wchar_t *)g_textBank->strings[TEXT_NEW], 0x20, false);
        CVec2 pivot2(0.5f, 1.15f);
        CVec2 pos(x, y);
        ((CHudSprite *)m_newLabels[index])->SetPromptText(g_graphicsManager.m_font, &pos, &pivot2, &g_frontEndShared.m_white, 1, 2, 0, m_itemHeight * 0.75f, buf, 0, FLT_MAX);
    }
}

// FUNCTION: 0x000f1320 ?MoveBar@CB3VSelectComponent@@QAEXM@Z
// Puts the bar, two arrows that point at the text from both sides, on the selected line; with `t` (0..1) the gap between
// them goes from more than the screen to a little more than the text. The order of the variables must stay.
void CB3VSelectComponent::MoveBar(float t)
{
    int idx = m_list->pos;
    CFeSpriteDef *item = m_labels[idx];
    float endGap = item->size.x + krSelectCursorPaddingPixels;
    float startGap = m_x * 2.0f + krMenuTotalWidth;
    float half = 0.0f;
    t = (endGap - startGap) * t + startGap;     // from here on the gap itself
    float diff = t - endGap;
    float width = diff + krBarWidth;
    float x = diff * -0.5f;
    if (m_centred)
        half = item->size.x * 0.5f;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(x - half, (m_itemHeight + krItemGap) * (float)idx + m_y);
    ((CFeSpriteSetup *)m_bar)->SetupBar(&anchor, &pivot, width, m_x, t, &g_frontEndShared.m_white);
}

// FeFreeNode (0x1C1610), inline: frees a node's children, then the node itself from its parent's list.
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
    int layer = m_layer;
    m_active = false;                   // must stand here
    int textLayer = layer + 1;
    int l2 = layer + 2;
    int l3 = layer + 3;
    int i = 0;
    do {
        if (m_newLabels[i]) {
            g_frontEndShared.m_spritePool.FreeInline(m_newLabels[i], l3);
            m_newLabels[i] = 0;
        }
        if (!m_labels[i])
            break;                      // the list ends at the first item without a sprite (0xF1E31 -> 0xF1E99)
        g_frontEndShared.m_spritePool.FreeInline(m_labels[i], l2);
        m_labels[i] = 0;
        i++;
    } while (i < 9);
    if (m_panel) {
        g_frontEndShared.m_spritePool.FreeInline(m_panel, layer);
        m_panel = 0;
    }
    // the game does not test the bar for null (0xF1EE8)
    g_frontEndShared.m_spritePool.FreeInline(m_bar, textLayer);
    m_bar = 0;
    FreeRootInline((CGt2dFrame *)m_root);
    m_root = 0;
}

// FUNCTION: 0x000f1f90
void CB3VSelectComponent::SetItemEnabled(int index, bool enabled)
{
    m_items[index].disabled = !enabled;
    RefreshItem(index, m_shown == index, m_x);
}

// FUNCTION: 0x000f1fc0
// Slides the menu out (`out`; with `keepSelected` the selected line stays and fades) or in again, while the screen stays
// open.
void CB3VSelectComponent::StartSlide(bool out, bool keepSelected)
{
    if (m_slideTime < 0.0f)
        m_slideTime = 0.0f;
    m_slidingOut = out;
    m_keepSelected = keepSelected;
    if (!out) {
        for (int i = 0; i < m_list->count; i++)
            RefreshItem(i, false, m_hiddenX);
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
// Opens the menu: a line per entry, `y` is the middle of the whole menu, `selectedH` the text height of the selected line
// (`itemH` of the others), `maxWidth` the longest a line may be. With `centred` the lines are centred on `x`, with
// `fromRight` they slide in from the right. An entry with `isNew` gets the word "NEW" above it.
bool CB3VSelectComponent::Setup(float x, float y, float itemH, float selectedH, CFeListPos *list,
                          CMenuItem *items, bool centred, float maxWidth, bool fromRight)
{
    m_active = true;                   // these two must come first
    m_0B = false;
    int layer = m_layer;
    int l2 = layer + 2;
    int l3 = layer + 3;
    int textLayer = layer + 1;
    m_menuFadeTime = 0.4f;
    m_maxTextWidth = maxWidth;
    m_menuFadingOut = false;
    m_fromRight = fromRight;
    m_x = x;
    m_hiddenX = fromRight ? x + 320.0f : x - 320.0f;
    m_pulseTime = -1.0f;
    m_itemHeight = itemH;
    m_list = list;
    m_items = items;
    m_shown = -1;
    m_selectedHeight = selectedH;
    CGt2dFrame *root = FrameAddChild((CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode);
    m_root = (CFeSpriteDef *)root;
    // must go through the member, not `root`
    CGt2dFrame *r = (CGt2dFrame *)m_root;
    r->pos.x = 0.0f;
    r->pos.y = 0.0f;
    r->size.x = 1.0f;
    r->size.y = 1.0f;
    r->colour.x = 1.0f;
    r->colour.y = 1.0f;
    r->colour.z = 1.0f;
    r->colour.w = 1.0f;
    m_y = y - ((float)m_list->count - 1.0f) * (m_itemHeight + krItemGap) * 0.5f;
    for (int i = 0; i < m_list->count; i++) {
        m_labels[i] = g_frontEndShared.m_spritePool.Alloc((int)m_root, l2);
        CFeSpriteDef *&title = m_newLabels[i];
        CFeSpriteDef *old = title;      // must be read before the test
        if (m_items[i].isNew && !old) {
            title = g_frontEndShared.m_spritePool.Alloc((int)m_root, l3);
        } else if (old) {
            g_frontEndShared.m_spritePool.FreeInline(old, l2);    // the game frees it in layer+2 and keeps the pointer
        }
        RefreshItem(i, false, m_hiddenX);
    }
    m_bar = g_frontEndShared.m_spritePool.Alloc((int)m_root, textLayer);
    MoveBar(0.0f);
    m_centred = centred;
    m_panel = 0;
    m_slidingOut = true;
    m_keepSelected = true;
    m_slideTime = -1.0f;
    return true;
}

#include "audio/sfxplayer.h"

// Sets a sprite's x through a copy of the whole pair.
static __forceinline void SetPosX(CFeSpriteDef *s, float x)
{
    CVec2 p = s->pos;
    p.x = x;
    s->pos = p;
}

// Centres the "NEW" on the left end of its line, whose sprite is nine entries before it.
static __forceinline void PlaceNewLineLabel(CFeSpriteDef **title)
{
    CFeSpriteDef *t = title[0];
    if (t)
        t->pos = CVec2(title[-9]->pos.x - 0.5f * t->size.x, t->pos.y);
}

// The items other than `keep` move together to the side by (1 - t) * 320; `keep` fades and flashes. `fadeTitle` (StartSlide's
// slide, not the screen's own) fades its "NEW" too.
static __forceinline void SlideLinesOut(CB3VSelectComponent *w, const float &t, int keep, bool fadeTitle, CVec2 &p)
{
    float u = t;
    if (w->m_shown >= 0) {
        w->m_shown = -1;
        int i = 0;
        if (i < w->m_list->count) {
            do {
                if (i == keep) {
                    w->RefreshItem(i, true, w->m_x);
                    w->m_labels[i]->drawParam = -1.0f;
                } else {
                    w->RefreshItem(i, false, w->m_x);
                }
                i++;
            } while (i < w->m_list->count);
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
    if (w->m_fromRight)
        x = off * 320.0f + w->m_x;
    else
        x = w->m_x - off * 320.0f;
    int i = 0;
    if (w->m_list->count > 0) {
        CFeSpriteDef **title = w->m_newLabels;
        do {
            if (i != keep) {
                CFeSpriteDef *label = title[-9];
                p = label->pos;
                if (w->m_centred && !fadeTitle)
                    p.x = x - label->size.x * 0.5f;
                else
                    p.x = x;
                label->pos = p;
                PlaceNewLineLabel(title);
            }
            i++;
            title++;
        } while (i < w->m_list->count);
    }
    if (keep >= 0) {
        CVec4 *colour = &w->m_labels[keep]->colour;
        CVec4 faded = *colour;
        faded.w = alpha;
        *colour = faded;
        // the flash value +0x2C, which must go through the sprite's draw data (+0x20, 0xF1658)
        float *drawData = (float *)&w->m_labels[keep]->invSize;
        drawData[3] = flash < 0.0f ? -1.0f : flash + 2.0f;
        CFeSpriteDef *newLabel = w->m_newLabels[keep];
        if (fadeTitle && newLabel)
            newLabel->colour = faded;
    }
}

// FUNCTION: 0x000f1410 ?UpdateFrame@CB3VSelectComponent@@
// Slot 0, the per-frame update: slides the lines in and out, with StartSlide (m_slideTime) or while the screen opens and
// closes. While it is shown: fades the whole menu out or in (m_menuFadeTime, m_menuFadingOut), and when the player moves to
// another line plays the sound, redraws the old and the new line, moves the bar and flashes the line (m_pulseTime).
// The order of the arms, and the x written out in each arm, must stay.
void CB3VSelectComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    CVec2 tmp;          // must be one variable for the function
    // the time of a slide that StartSlide began: out it stops at the end, in it is over then
    if (m_slideTime >= 0.0f)
        m_slideTime = dt + m_slideTime;
    if (m_slidingOut) {
        if (m_slideTime >= krShowDuration)
            m_slideTime = krShowDuration;
    } else if (m_slideTime >= krShowDuration) {
        m_slideTime = -1.0f;
    }
    if (m_slideTime >= 0.0f) {
        // sliding out (0xF14A1), else in
        if (m_slidingOut) {
            float t = (krShowDuration - m_slideTime) / krShowDuration;
            int keep = m_keepSelected ? (int)m_list->pos : -1;
            SlideLinesOut(this, t, keep, true, tmp);
            MoveBar(t);
            return;
        }
        {
            // the lines come in one after another
            float t = m_slideTime / krShowDuration;
            int count = m_list->count;
            float step = 0.9f / (float)count;
            int i = 0;
            if (count > 0) {
                do {
                    // must be indexed, with the title first
                    CFeSpriteDef *&title = m_newLabels[i];
                    const float start = (float)i * step;
                    const float now = ClampF(t, start, krItemWindow + start);
                    float away = 1.0f - (now - start) * krInvItemSpan;
                    CFeSpriteDef *label = m_labels[i];
                    CVec2 pos = label->pos;
                    if (m_fromRight)
                        pos.x = away * 320.0f + m_x;
                    else
                        pos.x = m_x - away * 320.0f;
                    label->pos = pos;
                    PlaceNewLineLabel(&title);
                    i++;
                } while (i < m_list->count);
            }
            MoveBar(t);
            return;
        }
    }
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_FADE_IN: {
        // The items slide in from the side, one after another (t: 0..1 of the whole slide).
        int count = m_list->count;
        float step = 0.9f / (float)count;
        float t = g_frontEndShared.m_progress;
        float half = 0.0f;
        int i = 0;
        if (count > 0) {
            do {
                CFeSpriteDef *&title = m_newLabels[i];
                float start = (float)i * step;
                float now = ClampF(t, start, start + krItemWindow);
                CFeSpriteDef *label = m_labels[i];
                float away = 1.0f - (now - start) * krInvItemSpan;
                tmp = label->pos;
                if (m_centred)
                    half = label->size.x * 0.5f;
                if (m_fromRight)
                    tmp.x = away * 320.0f + m_x - half;
                else
                    tmp.x = m_x - away * 320.0f - half;
                label->pos = tmp;
                PlaceNewLineLabel(&title);
                i++;
            } while (i < m_list->count);
        }
        MoveBar(t);
        return;
    }
    // the order of the cases must stay (0xF1D9C)
    case CFrontEndShared::PHASE_SHOWN: {
        // the whole menu fades out or in within 0.4 s
        CVec4 rootColour = g_frontEndShared.m_white;    // the alpha is set below
        float alpha;                        // first the time, then the alpha
        alpha = m_menuFadeTime;
        if (m_menuFadingOut) {
            alpha -= dt;
            m_menuFadeTime = alpha;
            if (alpha <= 0.0f) {
                alpha = 0.0f;
                m_menuFadeTime = alpha;
            } else {
                alpha *= krInvFontScaleX;
            }
        } else {
            alpha += dt;
            m_menuFadeTime = alpha;
            if (alpha >= 0.4f) {
                alpha = 1.0f;
                m_menuFadeTime = 0.4f;
            } else {
                alpha *= krInvFontScaleX;
            }
        }
        rootColour.w = alpha;
        m_root->colour = rootColour;
        // another line is selected now; the first time all lines go to their places
        int &sel = m_shown;
        if ((int)m_list->pos != sel) {
            if (sel < 0) {
                int i = 0;
                if (m_list->count > 0) {
                    CFeSpriteDef **title = m_newLabels;
                    do {
                        CFeSpriteDef *label = title[-9];
                        tmp = label->pos;
                        if (m_centred)
                            tmp.x = m_x - label->size.x * 0.5f;
                        else
                            tmp.x = m_x;
                        label->pos = tmp;
                        PlaceNewLineLabel(title);
                        i++;
                        title++;
                    } while (i < m_list->count);
                }
            } else {
                RefreshItem(sel, false, m_x);
            }
            g_sfx.PlayVertical();
            const float x = m_x;
            sel = m_list->pos;
            RefreshItem(sel, true, x);
            MoveBar(1.0f);
            // ONLY-MATCHING: dt again (volatile, equal arms)
            dt = (int)this > 0 ? *(MATCH_VOLATILE float *)&arg : *(MATCH_VOLATILE float *)&arg;
        }
        // the newly selected line flashes for 0.4 s
        if (m_pulseTime < 0.0f)
            return;
        m_pulseTime = dt + m_pulseTime;
        float flash = m_pulseTime;           // must be a local
        m_labels[sel]->drawParam = flash < 0.4f ? flash * krInvFontScaleY : -1.0f;
        return;
    }
    case CFrontEndShared::PHASE_FORWARD:
    case CFrontEndShared::PHASE_BACK: {
        float progress = g_frontEndShared.m_progress;
        int keep = g_frontEndShared.m_phase == CFrontEndShared::PHASE_FORWARD ? (int)m_list->pos : -1;
        SlideLinesOut(this, progress, keep, false, tmp);
        MoveBar(progress);
        return;
    }
    }
}

// The same without `fromRight`, for lists that are declared as two shorts.
void CB3VSelectComponent::Setup(float x, float y, float itemH, float selectedH, short *cursor, CMenuItem *items, bool centred,
                          float maxWidth)
{
    Setup(x, y, itemH, selectedH, (CFeListPos *)cursor, items, centred, maxWidth, false);
}

#include "core/startvalue.h"
