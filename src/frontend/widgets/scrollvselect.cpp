// CB3ScrollVSelectComponent (g_widgetMgr+0xC8C): a menu that scrolls. Seven rows are visible (five on the two online pages
// that set it up themselves), the selected entry is always the middle one, between the two arrows of the bar, and the labels
// fade with the distance from it. An arrow above and one below go dim where the list ends. Three of the file's constants must
// stand between the includes, as below.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

const float krBarGapShare  = 0.6f;
const float krArrowWidth  = 17.0f;
const float krArrowHeight = 9.0f;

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
// This file's krMenuTotalWidth (0x005718C8) has a name of its own because three screen files (CB3CrashJunctionSelectPage, CB3OnlineBuddiesMenuPage
// and CB3OnlineDupNameMenuPage) read it too and have a krMenuTotalWidth themselves. The name must stay.
extern const float krScrollListMenuExtentX;
#define krMenuTotalWidth krScrollListMenuExtentX
#include "core/consts/layout.h"
#include <stdlib.h>
#include "core/maths.h"                 // ClampF
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feheaploop.h"        // FreeInLoop
#include "frontend/fecommon.h"
#include "frontend/barsprites.h"
#include "frontend/screenmgr.h"
#include "frontend/felist.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "frontend/scrollbar.h"           // CFeSprite::SetImage, g_iconRects, g_feSharedIconTextures
#include "frontend/fesprite.h"          // Draw2DImage
#include "render/graphicsmgr.h"

#include "core/vec4init.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
// krBarWidth is the width of the bar at rest. krScrollBarClearance is how much wider than the label the gap between the bar's
// two arrows is: krBarGapShare (above) of two arrow heights, and the border.
#include "core/vec4init.h"
const float krSelectedLabelHeight = 40.0f;
const float krSlideInShare        = 0.9f;                               // of the fade, spread over the rows
const float krSlideDistance       = 320.0f;
const float krHalf                = 0.5f;
const float krBarWidth       = 640.0f;
const float krBarPivotX           = 0.0f;
const float krBarPivotY           = 0.5f;
const float krArrowPivotX         = 0.5f;
const float krArrowPivotY         = 0.5f;
static const unsigned short kSpaceText[] = { ' ', 0 };                  // 0x00398258; must not be a literal

// "extern": also read by the pages into which the game expanded Setup and SlideBar (0x73CE0, 0x90FC0, 0x95510).
const float krLabelsIndentX = krMenuIndent;                             // 0x00571948 84
const CVec2 kBarBorder(4.0f, 4.0f);                                     // 0x00408300
const float krLabelPulseTime = krFontScaleX;                            // 0x005718C0 0.4 the flash of the selected label
const float krInvLabelPulsePeriod = krInvFontScaleY;                    // 0x00571888 2.5
const float krIconFraction = krBarGapShare;                              // 0x005718EC 0.6
const float krRowSize = krMenuGapX;                                     // 0x005718C4 30 the label height
extern const float krScrollBarClearance = krIconFraction * (krArrowHeight * 2.0f) + kBarBorder.x; // 0x00571950 14.8
const float krSlideDuration = 1.0f - krSlideInShare;                    // 0x00571940 0.1 one row's slide
const float krInvSlideSpan = 1.0f / krSlideDuration;                    // 0x005718B4 10
const float krLabelOutsideX = krLabelsIndentX - krSlideDistance;        // 0x005718FC -236
extern const float krLeftMenuArrowPositionX = krTilePixels * 7.0f;      // 0x005718E0 112
extern const float krLeftRowX = krTilePixels * 4.0f;                    // 0x0057191C 64
extern const float krMenuLeftBarMidY = krLayoutSizeY * krHalf;          // 0x00571970 240
extern const float krOnlineDownArrowAnchorX = krMenuTotalWidth * krHalf; // 0x00571968 320
extern const float krLobbyLabelPivotX = krMenuTotalWidth * krHalf;      // 0x00571920 320
extern const float krScrollLobbyAnchorY = krTilePixels * 18.0f;         // 0x005718A4 288
const CVec4F kFarRowColour(1.0f, 1.0f, 1.0f, 2.0f / 3.0f);              // 0x00408310 colour scale of rows two away
const CVec4F kEdgeRowColour(1.0f, 1.0f, 1.0f, 1.0f / 3.0f);             // 0x00408320 .. three away
const float krLowListArrowCentre = krMenuTotalWidth * krHalf;           // 0x0057193C 320
const float krLowerRowPositionX = krMenuTotalWidth * krHalf;            // 0x00571964 320
const float krScrollLowerLabelY = krTilePixels * 19.0f;                 // 0x0057197C 304
const float krBottomArrowCentrePosX = krMenuTotalWidth * krHalf;        // 0x00571914 320
const float krBottomListTextAxisX = krMenuTotalWidth * krHalf;          // 0x00571980 320
const float krBottomBarMidY = krTilePixels * 21.0f;                     // 0x00571900 336
extern const float krRowPitch = krTilePixels * 2.0f;                    // 0x005718AC 32
extern const float krVSelectScrollArrowOffset = krTilePixels * 2.0f;    // 0x0057190C 32 the arrows above and below the rows

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx);      // 0x000F29B0

// FUNCTION: 0x000e2d30 ?Init@CB3ScrollVSelectComponent@@QAEXXZ
void CB3ScrollVSelectComponent::Init()
{
    m_active = false;
    m_0B = false;
    m_layer = (short)g_frontEndShared.m_nextLayer;
    g_frontEndShared.m_nextLayer += 2;
    m_next = g_frontEndShared.m_widgets;
    g_frontEndShared.m_widgets = this;
    int i = 0;
    if (m_rows > 0) {
        CFeSpriteDef **row = m_labels;
        do {
            *row = 0;
            i++;
            row++;
        } while (i < m_rows);
    }
}

static __forceinline void SlideBar(CB3ScrollVSelectComponent *w, float t);  // defined after MoveBar

// CFeSprite::SetImage (0x1C19A0), inline, as Setup has it: the sprite shows a part of a texture (drawn by Draw2DImage,
// 0x1C1A60). The parameters must be references.
static __forceinline void SetupSetImage(CFeSprite *spr, const CVec2 &pos, const CVec2 &pivot,
                                        const CVec2 &size, const CVec4 *colour, CTexture *texture,
                                        const CVec2 *uv0, const CVec2 *uv1, int flags)
{
    int *raw = (int *)spr;
    raw[0xC] = (int)texture;
    raw[0xD] = flags;
    CVec2 *uv = (CVec2 *)&raw[8];       // both corners must go through one pointer
    uv[0] = *uv0;
    uv[1] = *uv1;
    CVec2 off = size * pivot;
    spr->pos = pos - off;
    spr->size = size;
    spr->colour = *colour;
    spr->draw = (PFN_FeSpriteFn)Draw2DImage;
}

// FUNCTION: 0x000e2d80 ?Setup@CB3ScrollVSelectComponent@@QAE_NPAUCFeListPos@@PAUCMenuItem@@@Z
// Opens the vertical menu: one label sprite per row (7), the up/down arrows at the ends and the
// bar of the selected row. The order of the arrows' `y`, `colour` and tests must stay, and their positions
// and sizes must be written inside the calls.
bool CB3ScrollVSelectComponent::Setup(CFeListPos *list, CMenuItem *items)
{
    int layer = m_layer;
    float width = krMenuPageRightEdge - 30.0f - 64.0f;
    m_active = true;
    m_0B = false;
    int tex = g_frontEndShared.m_spritePool.m_rootNode;
    m_maxTextWidth = width;
    m_arrowX = krLeftMenuArrowPositionX;
    m_x = krLeftRowX;
    float slide = 0.0f;
    m_pivotX = slide;
    m_rows = 7;
    m_list = list;
    m_items = items;
    m_showGreyed = false;
    m_centreRow = 3;
    m_shown = -1;
    m_top = krMenuLeftBarMidY - krRowPitch * 3.0f;
    m_pulseTime = -1.0f;
    for (int i = 0; i < m_rows; i++) {
        m_labels[i] = g_frontEndShared.m_spritePool.Alloc(tex, layer + 1);
        LayoutLabel(i);
    }
    m_upArrow = g_frontEndShared.m_spritePool.Alloc(tex, layer);
    m_downArrow = g_frontEndShared.m_spritePool.Alloc(tex, layer);
    float y = (float)(m_rows - 1) * krRowPitch * slide + m_top - krVSelectScrollArrowOffset;
    CVec4 colour;
    colour = g_frontEndShared.colour;
    if (m_list->pos == 0)
        colour = g_frontEndShared.m_dimmed;
    SetupSetImage((CFeSprite *)m_upArrow, CVec2(m_arrowX, y), CVec2(krArrowPivotX, krArrowPivotY),
                  CVec2(krArrowWidth, krArrowHeight), &colour, g_feSharedIconTextures[0],
                  &g_iconRects[13].uv0, &g_iconRects[13].uv1, 0);
    CVec4 colour2;
    colour2 = g_frontEndShared.colour;
    float y2 = (float)(m_rows - 1) * krRowPitch + m_top;
    y2 += krVSelectScrollArrowOffset;
    if (m_list->pos == m_list->count - 1)
        colour2 = g_frontEndShared.m_dimmed;
    // the down arrow, below the last row (0xE2F9C)
    SetupSetImage((CFeSprite *)m_downArrow,
                  CVec2(m_arrowX, y2), CVec2(krArrowPivotX, krArrowPivotY), CVec2(krArrowWidth, krArrowHeight), &colour2, g_feSharedIconTextures[0],
                  &g_iconRects[14].uv0, &g_iconRects[14].uv1, 0);
    m_bar = g_frontEndShared.m_spritePool.Alloc(tex, layer);
    SlideBar(this, 0.0f);
    return true;                        // 0xE312A
}

// FUNCTION: 0x000e3140 ?LayoutLabel@CB3ScrollVSelectComponent@@QAEXH@Z
// Redraws the label of row `row`: the colour fades with the distance from the selected row, the
// selected one is bigger, and the text shrinks to fit m_maxTextWidth. AbsInt must be the one of maths.h, and `y` must
// be computed first.
void CB3ScrollVSelectComponent::LayoutLabel(int row)
{
    float y = (float)row * krRowPitch + m_top;
    int delta = row - m_centreRow;
    int index = m_list->pos + delta;
    float height = krRowSize;
    CVec4 colour;
    if (!m_showGreyed) {
        switch (AbsInt(delta)) {                // how many rows from the selected one
        case ROW_SELECTED:
            colour = g_frontEndShared.m_selected;
            height = krSelectedLabelHeight;
            break;
        case ROW_NEIGHBOUR:
            colour = g_frontEndShared.colour;
            break;
        case ROW_FAR:
            colour = g_frontEndShared.colour * kFarRowColour;
            break;
        case ROW_AT_EDGE:
            colour = g_frontEndShared.colour * kEdgeRowColour;
            break;
        }
    } else if (delta == 0) {
        colour = g_frontEndShared.m_selected;
        height = krSelectedLabelHeight;
    } else {
        colour = g_frontEndShared.colour;
    }
    const unsigned short *text;
    if (index >= 0 && index < m_list->count) {
        CMenuItem *item = &m_items[index];
        text = item->text;
        if (m_showGreyed && item->disabled)
            colour = g_frontEndShared.m_dimmed;
    } else {
        text = kSpaceText;
    }
    CFont *font = g_graphicsManager.m_font;
    float width = HudFontTextWidth(font, text);
    if (width * height > m_maxTextWidth)
        height = m_maxTextWidth / width;
    CVec2 pivot(m_pivotX, krArrowPivotY);
    CVec2 anchor(m_x, y);
    CFeSpriteDef *spr = m_labels[row];
    spr->SetupFontText(height, font, &anchor, &pivot, &colour, text, DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->drawParam = -1.0f;
}

// FUNCTION: 0x000e32f0
// Puts the bar, two arrows that point at the label from both sides, on the selected row; with `t` (0..1) the gap between
// them goes from the width of the screen to a little more than the label.
void CB3ScrollVSelectComponent::MoveBar(float t)
{
    int idx = m_centreRow;
    CFeSpriteDef *row = m_labels[idx];
    float labelWidth = row->size.x;
    float endGap = krScrollBarClearance + labelWidth;
    CFeSpriteSetup *bar = (CFeSpriteSetup *)m_bar;
    float startGap = krMenuTotalWidth;
    t = (endGap - startGap) * t + startGap;     // from here on the gap itself
    float diff = t - endGap;
    CVec2 pivot(krBarPivotX, krBarPivotY);
    CVec2 anchor(diff * -krHalf, (float)idx * krRowPitch + m_top);
    float labelLeft = m_x - m_pivotX * labelWidth;
    bar->SetupBar(&anchor, &pivot, diff + krBarWidth, labelLeft, t, &g_frontEndShared.m_white);
}

// MoveBar, inline, for Setup and for the slides in and out of UpdateFrame.
static __forceinline void SlideBar(CB3ScrollVSelectComponent *w, float t)
{
    int idx = w->m_centreRow;
    CFeSpriteDef *row = w->m_labels[idx];
    float labelWidth = row->size.x;
    float endGap = krScrollBarClearance + labelWidth;
    float startGap = krMenuTotalWidth;
    t = (endGap - startGap) * t + startGap;
    float diff = t - endGap;
    CVec2 pivot(krBarPivotX, krBarPivotY);
    CVec2 anchor(diff * -krHalf, (float)idx * krRowPitch + w->m_top);
    // m_x and m_pivotX must be read through one pointer
    const float *place = &w->m_top;
    float labelLeft = place[1] - place[3] * labelWidth;
    ((CFeSpriteSetup *)w->m_bar)->SetupBar(&anchor, &pivot, diff + krBarWidth, labelLeft, t, &g_frontEndShared.m_white);
}

// The two arrows fade with the slide time (at the first and the last entry they are as dim as disabled items). Each must
// read g_frontEndShared.m_progress itself.
static __forceinline void FadeDownArrow(CB3ScrollVSelectComponent *w)
{
    CFeSpriteDef *down = w->m_downArrow;
    CVec4 c;
    c = down->colour;
    float alpha = w->m_list->pos != w->m_list->count - 1 ? g_frontEndShared.colour.w : g_frontEndShared.m_dimmed.w;
    // ONLY-MATCHING: volatile keeps the read behind the test (0xE3528, 0xE37F9, 0xE3841)
    c.w = *(MATCH_VOLATILE float *)&g_frontEndShared.m_progress * alpha;
    down->colour = c;
}

static __forceinline void FadeArrows(CB3ScrollVSelectComponent *w)
{
    CFeSpriteDef *up = w->m_upArrow;
    CVec4 c;
    c = up->colour;
    float alpha = w->m_list->pos != 0 ? g_frontEndShared.colour.w : g_frontEndShared.m_dimmed.w;
    c.w = *(MATCH_VOLATILE float *)&g_frontEndShared.m_progress * alpha;
    up->colour = c;
    FadeDownArrow(w);
}

// The same for the slide-in phase, which needs one product per arm (0xE34BD).
// ONLY-MATCHING: the equal arms of `up ? x : x`.
static __forceinline void FadeArrowsIn(CB3ScrollVSelectComponent *w)
{
    CFeSpriteDef *up = w->m_upArrow;
    CVec4 c;
    c = up->colour;
    if (w->m_list->pos != 0) {
        float alpha = g_frontEndShared.colour.w;
        c.w = (up ? g_frontEndShared.m_progress : g_frontEndShared.m_progress) * alpha;
    } else {
        float alpha = g_frontEndShared.m_dimmed.w;
        c.w = (up ? g_frontEndShared.m_progress : g_frontEndShared.m_progress) * alpha;
    }
    up->colour = c;
    FadeDownArrow(w);
}

static __forceinline void SetColourAlpha(CVec4 &colour, float alpha)
{
    CVec4 c = colour;
    c.w = alpha;
    colour = c;
}

// The flash value of the selected label: the scaled time while the flash runs, then -1 (off).
static __forceinline float FlashValue(float timer)
{
    return timer < krLabelPulseTime ? timer * krInvLabelPulsePeriod : -1.0f;
}

// Must stay a wrapper: a direct call from UpdateFrame changes the registers of FindSound (0x1C9E50).
static __forceinline void ScrollMoveCue()
{
    g_sfx.PlayVertical();
}

// A plain assignment would become a call of CVec4's operator= (0x116A0) here.
static __forceinline void CopyColour(CVec4 &dst, const CVec4 &src) { dst.v = src.v; }

// FUNCTION: 0x000e33b0 ?UpdateFrame@CB3ScrollVSelectComponent@@UAEXH@Z
// Slot 0, the per-frame update. The labels slide in one after the other; while the menu is shown they follow the selection,
// and the selected one flashes; at the end they slide out, but forward the chosen one stays and fades.
void CB3ScrollVSelectComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_FADE_IN: {
        int rows = m_rows;
        float step = krSlideInShare / (float)rows;
        float t = g_frontEndShared.m_progress;
        for (int i = 0; i < m_rows; i++) {
            float off = (float)i * step;
            float own = ClampF(t, off, krSlideDuration + off);      // the time of this row
            CFeSpriteDef *spr = m_labels[i];
            CVec2 pos = spr->pos;
            // krSlideDistance (320) must be a plain number here and in the slide out
            pos.x = m_x - (1.0f - (own - off) * krInvSlideSpan) * 320.0f - spr->size.x * m_pivotX;
            spr->pos = pos;
        }
        FadeArrowsIn(this);
        SlideBar(this, t);
        return;
    }
    case CFrontEndShared::PHASE_SHOWN: {   // the order of the cases must stay (0xE3968)
        // the selection has moved: an arrow is dim at the end of the list, and every row shows another entry
        if ((int)m_list->pos != m_shown) {
            if (m_list->pos == 0)
                CopyColour(m_upArrow->colour, g_frontEndShared.m_dimmed);
            else
                CopyColour(m_upArrow->colour, g_frontEndShared.colour);
            if (m_list->pos == m_list->count - 1)
                CopyColour(m_downArrow->colour, g_frontEndShared.m_dimmed);
            else
                CopyColour(m_downArrow->colour, g_frontEndShared.colour);
            for (int i = 0; i < m_rows; i++)
                LayoutLabel(i);
            m_pulseTime = 0.0f;
            MoveBar(1.0f);
            if (m_shown != -1)
                ScrollMoveCue();
            m_shown = m_list->pos;
        }
        if (m_pulseTime < 0.0f)
            return;
        m_pulseTime += dt;
        float flash = FlashValue(m_pulseTime);
        m_labels[m_centreRow]->drawParam = flash;
        return;
    }
    case CFrontEndShared::PHASE_FORWARD:
    case CFrontEndShared::PHASE_BACK: {
        float t = g_frontEndShared.m_progress;
        int keep = g_frontEndShared.m_phase == CFrontEndShared::PHASE_FORWARD ? (int)m_centreRow : -1;
        if (m_shown >= 0) {
            m_shown = -1;
            for (int i = 0; i < m_rows; i++) {
                if (i == keep)
                    m_labels[i]->drawParam = -1.0f;
            }
        }
        float flash, alpha;             // of the chosen label
        if (t < krHalf) {
            alpha = t * 2.0f;
            flash = keep >= 0 ? 1.0f - alpha : 1.0f - alpha;    // ONLY-MATCHING: equal arms
        } else {
            alpha = 1.0f;
            flash = -1.0f;
        }
        float left = 1.0f - t;
        for (int i = 0; i < m_rows; i++) {
            if (i != keep) {
                // the sprite must be read from the array at each use, and `x` must come before the copy
                float x = m_x - left * 320.0f - m_labels[i]->size.x * m_pivotX;
                CVec2 pos = m_labels[i]->pos;
                pos.x = x;
                m_labels[i]->pos = pos;
            }
        }
        FadeArrows(this);
        if (keep >= 0) {
            SetColourAlpha(m_labels[keep]->colour, alpha);
            // the flash value +0x2C, which must go through the sprite's draw data (+0x20)
            float *drawData = (float *)&m_labels[keep]->invSize;
            if (flash < 0.0f)
                drawData[3] = -1.0f;
            else
                drawData[3] = flash + 2.0f;
        }
        SlideBar(this, t);
        return;
    }
    }
}

// FUNCTION: 0x000e3980 ?DoRelease@CB3ScrollVSelectComponent@@QAEXXZ
// Slot 1: closes the menu: frees the labels, the two arrows and the bar.
void CB3ScrollVSelectComponent::DoRelease()
{
    m_active = false;
    int layer = m_layer;
    int rowLayer = layer + 1;
    for (int i = 0; i < m_rows; i++) {
        FreeInLoop(rowLayer, m_labels[i]);
        m_labels[i] = 0;
    }
    g_frontEndShared.m_spritePool.FreeInline(m_upArrow, layer);
    m_upArrow = 0;
    g_frontEndShared.m_spritePool.FreeInline(m_downArrow, layer);
    m_downArrow = 0;
    CFeSpriteDef *&bar = m_bar;         // must be a reference
    g_frontEndShared.m_spritePool.FreeInline(bar, layer);
    bar = 0;
}

#ifdef B3_WHOLE_PROGRAM
// Slot 1 of the vtable 0x3AB588 is 0xE3980 itself: one function under two names.
#pragma comment(linker, "/alternatename:?Release@CB3ScrollVSelectComponent@@UAEXXZ=?DoRelease@CB3ScrollVSelectComponent@@QAEXXZ")
#endif
