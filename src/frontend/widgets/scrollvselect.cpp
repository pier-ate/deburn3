// CB3ScrollVSelectComponent (g_widgetMgr+0xC8C): a menu that scrolls. Seven rows are visible, the selected entry is always
// the middle one with a bar behind it, and the labels fade with the distance from it. Arrows show where the list goes on.
// Three of the file's constants must stand between the includes, as below.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"

const float krArrowScale  = 0.6f;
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
// This file's krMenuTotalWidth (0x005718C8) has a name of its own because three screen files (CB3CrashJunctionSelectPage, CB3OnlineBuddiesMenuPageStorage
// and CB3OnlineDupNameMenuPageStorage) read it too and have a krMenuTotalWidth themselves. The name must stay.
extern const float krScrollListMenuExtentX;
#define krMenuTotalWidth krScrollListMenuExtentX
#include "core/consts/layout.h"
#include <stdlib.h>
#include "core/maths.h"                 // ClampF
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "frontend/feheaploop.h"        // FreeInLoop
#include "frontend/fecommon.h"
#include "net/fesprites.h"
#include "frontend/screenmgr.h"
#include "frontend/felist.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "frontend/scrollbar.h"           // CFeSprite::SetImage, g_iconRects, g_feArrowTexture
#include "frontend/fesprite.h"          // Draw2DImage
#include "render/graphicsmgr.h"

#include "core/vec4init.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
#include "core/vec4init.h"
const float krSelectedLabelHeight = 40.0f;
const float krSlideInShare        = 0.9f;                               // of the fade, spread over the rows
const float krSlideDistance       = 320.0f;
const float krHalf                = 0.5f;
const float krBarExtraWidth       = 640.0f;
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
const float krIconFraction = krArrowScale;                              // 0x005718EC 0.6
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
    m_layer = (short)g_feFade.m_nextLayer;
    g_feFade.m_nextLayer += 2;
    m_next = g_feFade.m_widgets;
    g_feFade.m_widgets = this;
    int i = 0;
    if (Raw<char>(0x58) > 0) {
        int *row = &Raw<int>(0x14);             // per-row sprite slots
        do {
            *row = 0;
            i++;
            row++;
        } while (i < Raw<char>(0x58));          // m_count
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
// highlight bar under the selected row. The order of the arrows' `y`, `colour` and tests must stay, and their positions
// and sizes must be written inside the calls.
bool CB3ScrollVSelectComponent::Setup(CFeListPos *list, CMenuItem *items)
{
    int layer = m_layer;
    float width = krMenuPageRightEdge - 30.0f - 64.0f;
    m_active = true;
    m_0B = false;
    int tex = g_feFade.m_texDict.m_textureId;
    Raw<float>(0x50) = width;
    Raw<float>(0x48) = krLeftMenuArrowPositionX;
    Raw<float>(0x44) = krLeftRowX;
    float slide = 0.0f;
    Raw<float>(0x4C) = slide;
    Raw<char>(0x58) = 7;
    Raw<CFeListPos *>(0xC) = list;
    Raw<CMenuItem *>(0x10) = items;
    Raw<bool>(0x5A) = false;
    Raw<char>(0x59) = 3;
    Raw<int>(0x3C) = -1;
    Raw<float>(0x40) = krMenuLeftBarMidY - krRowPitch * 3.0f;
    Raw<float>(0x54) = -1.0f;
    for (int i = 0; i < Raw<char>(0x58); i++) {
        Raw<CFeSpriteDef *>(0x14 + i * 4) = g_feFade.m_texDict.Alloc(tex, layer + 1);
        LayoutLabel(i);
    }
    Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(tex, layer);
    Raw<CFeSpriteDef *>(0x34) = g_feFade.m_texDict.Alloc(tex, layer);
    float y = (float)(Raw<char>(0x58) - 1) * krRowPitch * slide + Raw<float>(0x40) - krVSelectScrollArrowOffset;
    CVec4 colour;
    colour = g_feFade.colour;
    if (Raw<CFeListPos *>(0xC)->pos == 0)
        colour = g_feFade.m_highlight;
    SetupSetImage((CFeSprite *)Raw<CFeSpriteDef *>(0x30), CVec2(Raw<float>(0x48), y), CVec2(krArrowPivotX, krArrowPivotY),
                  CVec2(krArrowWidth, krArrowHeight), &colour, g_feArrowTexture[0],
                  &g_iconRects[13].uv0, &g_iconRects[13].uv1, 0);
    CVec4 colour2;
    colour2 = g_feFade.colour;
    float y2 = (float)(Raw<char>(0x58) - 1) * krRowPitch + Raw<float>(0x40);
    y2 += krVSelectScrollArrowOffset;
    if (Raw<CFeListPos *>(0xC)->pos == Raw<CFeListPos *>(0xC)->count - 1)
        colour2 = g_feFade.m_highlight;
    // the down arrow, below the last row (0xE2F9C)
    SetupSetImage((CFeSprite *)Raw<CFeSpriteDef *>(0x34),
                  CVec2(Raw<float>(0x48), y2), CVec2(krArrowPivotX, krArrowPivotY), CVec2(krArrowWidth, krArrowHeight), &colour2, g_feArrowTexture[0],
                  &g_iconRects[14].uv0, &g_iconRects[14].uv1, 0);
    Raw<CFeSpriteDef *>(0x38) = g_feFade.m_texDict.Alloc(tex, layer);
    SlideBar(this, 0.0f);
    return true;                        // 0xE312A
}

// FUNCTION: 0x000e3140 ?LayoutLabel@CB3ScrollVSelectComponent@@QAEXH@Z
// Redraws the label of row `row`: the colour fades with the distance from the selected row, the
// selected one is bigger, and the text shrinks to fit the width at +0x50. AbsInt must be the one of maths.h, and `y` must
// be computed first.
void CB3ScrollVSelectComponent::LayoutLabel(int row)
{
    float y = (float)row * krRowPitch + Raw<float>(0x40);
    int delta = row - Raw<signed char>(0x59);
    int index = Raw<CFeListPos *>(0xC)->pos + delta;
    float height = krRowSize;
    CVec4 colour;
    if (!Raw<bool>(0x5A)) {
        switch (AbsInt(delta)) {
        case 0:
            colour = g_feFade.m_selected;
            height = krSelectedLabelHeight;
            break;
        case 1:
            colour = g_feFade.colour;
            break;
        case 2:
            colour = g_feFade.colour * kFarRowColour;
            break;
        case 3:
            colour = g_feFade.colour * kEdgeRowColour;
            break;
        }
    } else if (delta == 0) {
        colour = g_feFade.m_selected;
        height = krSelectedLabelHeight;
    } else {
        colour = g_feFade.colour;
    }
    const unsigned short *text;
    if (index >= 0 && index < Raw<CFeListPos *>(0xC)->count) {
        CMenuItem *item = &Raw<CMenuItem *>(0x10)[index];
        text = item->text;
        if (Raw<bool>(0x5A) && item->enabled)
            colour = g_feFade.m_highlight;
    } else {
        text = kSpaceText;
    }
    CFont *font = g_graphicsManager.m_font;
    float w = HudFontTextWidth(font, text);
    if (w * height > Raw<float>(0x50))
        height = Raw<float>(0x50) / w;
    CVec2 pivot(Raw<float>(0x4C), krArrowPivotY);
    CVec2 anchor(Raw<float>(0x44), y);
    CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x14 + row * 4);
    spr->SetupFontText(height, font, &anchor, &pivot, &colour, text, DrawFeMenuText);
    CVec2 inv(1.0f / spr->size.x, 1.0f / spr->size.y);
    *(CVec2 *)&spr->textScale = inv;
    spr->m_2C = -1.0f;
}

// FUNCTION: 0x000e32f0
// Puts the bar behind the selected row; `t` (0..1) goes from full width to the width of the label.
void CB3ScrollVSelectComponent::MoveBar(float t)
{
    int idx = Raw<signed char>(0x59);
    CFeSpriteDef *row = Raw<CFeSpriteDef *>(0x14 + idx * 4);
    float rowTop = row->size.x;
    float top = krScrollBarClearance + rowTop;
    CFeSpriteSetup *bar = (CFeSpriteSetup *)Raw<void *>(0x38);
    float base = krMenuTotalWidth;
    t = (top - base) * t + base;
    float diff = t - top;
    CVec2 pivot(krBarPivotX, krBarPivotY);
    CVec2 anchor(diff * -krHalf, (float)idx * krRowPitch + Raw<float>(0x40));
    float a = Raw<float>(0x44) - Raw<float>(0x4C) * rowTop;
    bar->SetupBar(&anchor, &pivot, diff + krBarExtraWidth, a, t, &g_feFade.m_white);
}

// MoveBar, inline, for Setup and for phases 2-4 of UpdateFrame.
static __forceinline void SlideBar(CB3ScrollVSelectComponent *w, float t)
{
    int idx = w->Raw<signed char>(0x59);
    CFeSpriteDef *row = w->Raw<CFeSpriteDef *>(0x14 + idx * 4);
    float rowTop = row->size.x;
    float top = krScrollBarClearance + rowTop;
    float base = krMenuTotalWidth;
    t = (top - base) * t + base;
    float diff = t - top;
    CVec2 pivot(krBarPivotX, krBarPivotY);
    CVec2 anchor(diff * -krHalf, (float)idx * krRowPitch + w->Raw<float>(0x40));
    // +0x44 x, +0x4C alignment; must be read through one pointer
    const float *place = &w->Raw<float>(0x40);
    float a = place[1] - place[3] * rowTop;
    ((CFeSpriteSetup *)w->Raw<void *>(0x38))->SetupBar(&anchor, &pivot, diff + krBarExtraWidth, a, t, &g_feFade.m_white);
}

// The two arrows fade with the slide time (at the first and the last entry they have the grey of disabled items). Each must
// read g_feFade.m_progress itself.
static __forceinline void FadeDownArrow(CB3ScrollVSelectComponent *w)
{
    CFeSpriteDef *down = w->Raw<CFeSpriteDef *>(0x34);
    CVec4 c;
    c = down->colour;
    float alpha = w->Raw<CFeListPos *>(0xC)->pos != w->Raw<CFeListPos *>(0xC)->count - 1 ? g_feFade.colour.w : g_feFade.m_highlight.w;
    // ONLY-MATCHING: volatile keeps the read behind the test (0xE3528, 0xE37F9, 0xE3841)
    c.w = *(MATCH_VOLATILE float *)&g_feFade.m_progress * alpha;
    down->colour = c;
}

static __forceinline void FadeArrows(CB3ScrollVSelectComponent *w)
{
    CFeSpriteDef *up = w->Raw<CFeSpriteDef *>(0x30);
    CVec4 c;
    c = up->colour;
    float alpha = w->Raw<CFeListPos *>(0xC)->pos != 0 ? g_feFade.colour.w : g_feFade.m_highlight.w;
    c.w = *(MATCH_VOLATILE float *)&g_feFade.m_progress * alpha;
    up->colour = c;
    FadeDownArrow(w);
}

// The same for the slide-in phase, which needs one product per arm (0xE34BD).
// ONLY-MATCHING: the equal arms of `up ? x : x`.
static __forceinline void FadeArrowsIn(CB3ScrollVSelectComponent *w)
{
    CFeSpriteDef *up = w->Raw<CFeSpriteDef *>(0x30);
    CVec4 c;
    c = up->colour;
    if (w->Raw<CFeListPos *>(0xC)->pos != 0) {
        float alpha = g_feFade.colour.w;
        c.w = (up ? g_feFade.m_progress : g_feFade.m_progress) * alpha;
    } else {
        float alpha = g_feFade.m_highlight.w;
        c.w = (up ? g_feFade.m_progress : g_feFade.m_progress) * alpha;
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
// Slot 0, the per-frame update: phase 2 slides the labels in (staggered
// by row), phases 3/4 slide them out (3 keeps the selected label and fades it), phase 5 redraws the
// labels when the selection moved, then runs the selected label's flash.
void CB3ScrollVSelectComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    switch (g_feFade.m_phase) {
    case 2: {
        int n = Raw<char>(0x58);
        float step = krSlideInShare / (float)n;
        float t = g_feFade.m_progress;
        for (int i = 0; i < Raw<char>(0x58); i++) {
            float off = (float)i * step;
            float v = ClampF(t, off, krSlideDuration + off);
            CFeSpriteDef *spr = Raw<CFeSpriteDef *>(0x14 + i * 4);
            CVec2 p = spr->pos;
            // krSlideDistance (320) must be a plain number here and in case 3 / 4
            p.x = Raw<float>(0x44) - (1.0f - (v - off) * krInvSlideSpan) * 320.0f - spr->size.x * Raw<float>(0x4C);
            spr->pos = p;
        }
        FadeArrowsIn(this);
        SlideBar(this, t);
        return;
    }
    case 5: {   // the order of the cases must stay (0xE3968)
        if ((int)Raw<CFeListPos *>(0xC)->pos != Raw<int>(0x3C)) {
            if (Raw<CFeListPos *>(0xC)->pos == 0)
                CopyColour(Raw<CFeSpriteDef *>(0x30)->colour, g_feFade.m_highlight);
            else
                CopyColour(Raw<CFeSpriteDef *>(0x30)->colour, g_feFade.colour);
            if (Raw<CFeListPos *>(0xC)->pos == Raw<CFeListPos *>(0xC)->count - 1)
                CopyColour(Raw<CFeSpriteDef *>(0x34)->colour, g_feFade.m_highlight);
            else
                CopyColour(Raw<CFeSpriteDef *>(0x34)->colour, g_feFade.colour);
            for (int i = 0; i < Raw<char>(0x58); i++)
                LayoutLabel(i);
            Raw<float>(0x54) = 0.0f;
            MoveBar(1.0f);
            if (Raw<int>(0x3C) != -1)
                ScrollMoveCue();
            Raw<int>(0x3C) = Raw<CFeListPos *>(0xC)->pos;
        }
        if (Raw<float>(0x54) < 0.0f)
            return;
        Raw<float>(0x54) += dt;
        float f = FlashValue(Raw<float>(0x54));
        Raw<CFeSpriteDef *>(0x14 + Raw<signed char>(0x59) * 4)->m_2C = f;
        return;
    }
    case 3:
    case 4: {
        float t = g_feFade.m_progress;
        int keep = g_feFade.m_phase == 3 ? (int)Raw<signed char>(0x59) : -1;
        if (Raw<int>(0x3C) >= 0) {
            Raw<int>(0x3C) = -1;
            for (int i = 0; i < Raw<char>(0x58); i++) {
                if (i == keep)
                    Raw<CFeSpriteDef *>(0x14 + i * 4)->m_2C = -1.0f;
            }
        }
        float a, b;
        if (t < krHalf) {
            b = t * 2.0f;
            a = keep >= 0 ? 1.0f - b : 1.0f - b;    // ONLY-MATCHING: equal arms
        } else {
            b = 1.0f;
            a = -1.0f;
        }
        float left = 1.0f - t;
        for (int i = 0; i < Raw<char>(0x58); i++) {
            if (i != keep) {
                // the sprite must be read from the array at each use, and `x` must come before the copy
                float x = Raw<float>(0x44) - left * 320.0f - Raw<CFeSpriteDef *>(0x14 + i * 4)->size.x * Raw<float>(0x4C);
                CVec2 p = Raw<CFeSpriteDef *>(0x14 + i * 4)->pos;
                p.x = x;
                Raw<CFeSpriteDef *>(0x14 + i * 4)->pos = p;
            }
        }
        FadeArrows(this);
        if (keep >= 0) {
            SetColourAlpha(Raw<CFeSpriteDef *>(0x14 + keep * 4)->colour, b);
            float *ctx = (float *)&Raw<CFeSpriteDef *>(0x14 + keep * 4)->invSize;      // the label's draw data
            if (a < 0.0f)
                ctx[3] = -1.0f;
            else
                ctx[3] = a + 2.0f;
        }
        SlideBar(this, t);
        return;
    }
    }
}

// FUNCTION: 0x000e3980 ?DoRelease@CB3ScrollVSelectComponent@@QAEXXZ
// Slot 1: closes the menu: frees the labels, the two arrows (+0x30, +0x34) and the bar (+0x38).
void CB3ScrollVSelectComponent::DoRelease()
{
    m_active = false;
    int layer = m_layer;
    int rowLayer = layer + 1;
    for (int i = 0; i < Raw<char>(0x58); i++) {
        FreeInLoop(rowLayer, (&Raw<void *>(0x14))[i]);
        (&Raw<void *>(0x14))[i] = 0;
    }
    g_feFade.m_texDict.FreeInline(Raw<void *>(0x30), layer);
    Raw<void *>(0x30) = 0;
    g_feFade.m_texDict.FreeInline(Raw<void *>(0x34), layer);
    Raw<void *>(0x34) = 0;
    void *&bar = Raw<void *>(0x38);     // must be a reference
    g_feFade.m_texDict.FreeInline(bar, layer);
    bar = 0;
}

#ifdef B3_WHOLE_PROGRAM
// Slot 1 of the vtable 0x3AB588 is 0xE3980 itself: one function under two names.
#pragma comment(linker, "/alternatename:?Release@CB3ScrollVSelectComponent@@UAEXXZ=?DoRelease@CB3ScrollVSelectComponent@@QAEXXZ")
#endif
