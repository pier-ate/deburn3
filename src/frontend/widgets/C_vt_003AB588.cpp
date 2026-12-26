// Front-end widget CB3ScrollVSelectComponent (config/tu_split.csv tu 321, 0xE2D30-0xE3AF0, .CRT$XCU segment 303:
// headers H1 H2 H3 H5 H4 H6). A list of menu entries (up to m_count rows); Init heads the TU
// (called with this=EAX from 0x60779 on g_widgetMgr+0xC8C).
//
// q6x: the header constants stand here in the file's own order (python tools/hdrconsts.py include), because three of the
// file's constants stand between them. The names of the derived constants decide their places in .bss: change one only with
// python tools/ownconsts.py fit (docs/research/header-constants.md "q6x").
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
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"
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
#include "frontend/C_vt_003AB5D8.h"       // CFeSprite::SetImage, g_iconRects, g_feArrowTexture
#include "frontend/fesprite.h"          // Draw2DImage (esc449: SetupSetImage)
#include "render/graphicsmgr.h"

#include "core/vec4init.h"

// The file's own constants, in the game's order (row 317 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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

// esc449: CFeSprite::SetImage 0x1C19A0 (render2d_005.cpp, 72 out-of-line game callers) is expanded in
// Setup (the game stores the Draw2DImage callback 0x1C1A60 itself, no call): a copy of its body without
// the CONV_STACK pins, used only there.
static __forceinline void SetupSetImage(CFeSprite *spr, const CVec2 &pos, const CVec2 &pivot,
                                        const CVec2 &size, const CVec4 *colour, CTexture *texture,
                                        const CVec2 *uv0, const CVec2 *uv1, int flags)
{
    int *raw = (int *)spr;
    raw[0xC] = (int)texture;
    raw[0xD] = flags;
    CVec2 *uv = (CVec2 *)&raw[8];       // h10w: both corners through one pointer (Setup 16 -> MATCH)
    uv[0] = *uv0;
    uv[1] = *uv1;
    CVec2 off = size * pivot;
    spr->pos = pos - off;
    spr->size = size;
    spr->colour = *colour;
    spr->draw = (PFN_FeSpriteFn)Draw2DImage;
}

// FUNCTION: 0x000e2d80 ?Setup@CB3ScrollVSelectComponent@@QAE_NPAUCFeListPos@@PAUCMenuItem@@@Z (MATCH since h10w: SlideBar reads +0x44 / +0x4C through one pointer to +0x40 (39 -> 16), SetupSetImage copies both UV corners through one CVec2 pointer (16 -> 0). Older notes: w52g 261 -> 257: returns bool true as the game (`mov al,1` at 0xE312A; decorated name now _N); esc449 368 -> 296: SetImage expanded through the TU-local SetupSetImage copy (call list now the game's: Alloc x4, Func_E3140, 0xFB810), conv SAME; earlier: first transcription, 393 diff lines: ours takes items on the stack (game list=ECX, items=EDX, tex kept in EBX across the Alloc calls), frame 0x48 vs 0x28 (the game inlines CFeSprite::SetImage and MoveBar(0) with the colour CVec4 spilled; ours calls out-of-line SetImage in the harness); tried: one transcription only, 4 harness fixes)
// esc473 296 -> 262: BEHAVIOUR FIX (down arrow y has no +0x4C factor, see at2), the up arrow's y computed
// into a local before the colour test (the game: cvtsi2ss..subss before `jne`), and +0x4C written from a
// `slide` local so its 0.0 stays in XMM5 across the Alloc/Func_E3140 calls (the game multiplies by the
// register, ours re-read [esi+0x4C]). Left: the game keeps each arrow colour in a stack CVec4 ([esp+0x20],
// movaps store in both arms, reload for the sprite store) where ours keeps it in XMM3, which shifts the
// frame (the loop's spilled sprite pointer/layer at [esp+8]/[esp+0x10] vs ours [esp+0x10]/[esp+0x1C]).
// w50c: 262 -> 261 (g_feFade.m_progress escaped in the driver); the game's Setup ends `mov al, 1` (0xE2D80 +0x3AA: it returns
// true; w52g: now bool in the header, here and in the two harness stand-ins, 261 -> 257); `static inline` instead of __forceinline for SetupSetImage and one `colour` local
// for both arrows: no change (261/262). The 10-instruction gap = the up arrow's colour kept in a stack CVec4
// ([esp+0x20], movaps store before and in the branch) because the game holds 8 XMM values there (pitch, slide, 8.5,
// 4.5, 17, 9 hoisted) where ours holds fewer.
// w57d 257 -> 52: (1) SetupSetImage takes pos / pivot / size as `const CVec2 &` and the calls pass CVec2(..) expression
// temporaries (w50): the 17 x 9 and 0.5 constants now stay in XMM registers as the game (no named size / pivot / at
// locals); (2) the pitch local is gone (it made a movaps copy of g_fe_5718AC, the game uses one register); (3) the
// down arrow's y2 is computed after colour2 is loaded and before its test, like the up arrow; (4) the driver escapes
// g_feArrowTexture (the game re-reads it per arrow, ours kept one load: 160 -> 67); (5) y before colour for the up
// arrow, `y2 = n * pitch + top; y2 += g_fe_57190C` (the add order of the +0x40 / 0x57190C operands). Left: the 17.0 / 9.0
// loads sit two instructions later than the game's, and the inlined SlideBar tail (the MoveBar 22 SetupBar-argument
// scheduling, see MoveBar).
// Opens the vertical menu: one label sprite per row (7), the up/down arrows at the ends and the
// highlight bar under the selected row.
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
        Func_E3140(i);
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
    // esc473 behaviour fix: the down arrow sits below the LAST row, (count - 1) * pitch with no +0x4C factor
    // (game 0xE2F9C: cvtsi2ss; mulss pitch; addss [+0x40]; addss [0x57190C]); the draft multiplied by +0x4C
    // (0.0 here) as for the up arrow, which put the down arrow over the top row.
    SetupSetImage((CFeSprite *)Raw<CFeSpriteDef *>(0x34),
                  CVec2(Raw<float>(0x48), y2), CVec2(krArrowPivotX, krArrowPivotY), CVec2(krArrowWidth, krArrowHeight), &colour2, g_feArrowTexture[0],
                  &g_iconRects[14].uv0, &g_iconRects[14].uv1, 0);
    Raw<CFeSpriteDef *>(0x38) = g_feFade.m_texDict.Alloc(tex, layer);
    SlideBar(this, 0.0f);               // esc298: the game inlines MoveBar(0) here (547 -> 428)
    return true;                        // w52g: `mov al, 1` at 0xE312A
}

// FUNCTION: 0x000e3140 ?Func_E3140@CB3ScrollVSelectComponent@@QAEXH@Z
// Redraws the label of row `row`: the colour fades with the distance from the selected row, the
// selected one is bigger, and the text shrinks to fit the width at +0x50. The distance is maths.h's
// asm AbsInt (esc392: delta and |delta| go through stack slots, and the asm block makes the compiler
// re-read +0x5A/+0xC after the switch); y is computed before delta.
void CB3ScrollVSelectComponent::Func_E3140(int row)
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
        text = (const unsigned short *)L" ";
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

// FUNCTION: 0x000e32f0 (h7w 22 -> MATCH: SetupBar 0xFB810 takes (anchor, pivot, width, a, b, colour). Older notes, w20d: twin 0xEFED0 (CB3VOptionsSelectComponent::MoveBar) differs only in `push 68.0f` where this one computes the width into a stack arg: the diff is 22 = the `diff + 640` XMM1 argument scheduled before the pushes (ours: after the colour push) and the m_4C product in XMM0 instead of XMM1; w20d tried (all 22 or worse): width `a` computed before top/base, width as an argument expression with `rowTop * m_4C`, `float width = diff + 640` local, reading row->size.x twice (49); stmtsweep: no valid moves; esc627: 22; `640.0f + diff`, a `w = diff; w += 640` copy, anchor/pivot field stores, t through a new local all 22; the game's other SetupBar caller 0x95E49 computes width before the `this` push, so the declaration order is not the cause (esc620 does not apply); older: only instruction scheduling of the SetupBar arguments: the game pushes colour and t before computing the 4th float and the width last; tried: row/bar/arg locals, width local before/after a, a inline in the call, operand order, inline bar cast; suspect: the included NONMATCHING SetupBar 0xFB810 body or callee-side XMM use changes the scheduler, source order has no effect; best score 22; esc298: SetupBar now matches and is the real callee, still 22 (game: width diff+640 computed after the pushes, ours before them, and the m_4C product in XMM1 vs XMM0); tried: `a` inline in the call with rowTop*m_4C (22), removing the driver's extra CallMoveBar site (22: the game has one site, in Slot0); Setup 0xE2D80 still calls MoveBar(0) out of line where the game inlines it (a second site): SlideBar(this, 0.0f) there leaves MoveBar at 22 (kept: Setup 547 -> 428))
// Slides the highlight bar t of the way to the selected row (same shape as CB3VOptionsSelectComponent::MoveBar).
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

// The bar slide of MoveBar, expanded in Slot0's phases 2-4 (the phase 5 site calls the out-of-line copy).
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
    // h10w: the placement floats (+0x40 top, +0x44 x, +0x4C align) read through one pointer (Setup 39 -> 16)
    const float *place = &w->Raw<float>(0x40);
    float a = place[1] - place[3] * rowTop;
    ((CFeSpriteSetup *)w->Raw<void *>(0x38))->SetupBar(&anchor, &pivot, diff + krBarExtraWidth, a, t, &g_feFade.m_white);
}

// The two arrows fade with the slide time (the first and last row show them highlighted). The game re-reads
// g_feFade.m_progress for each arrow (0xE34BD, 0xE3528), not the slot's local t.
static __forceinline void FadeDownArrow(CB3ScrollVSelectComponent *w)
{
    CFeSpriteDef *down = w->Raw<CFeSpriteDef *>(0x34);
    CVec4 c;
    c = down->colour;
    float alpha = w->Raw<CFeListPos *>(0xC)->pos != w->Raw<CFeListPos *>(0xC)->count - 1 ? g_feFade.colour.w : g_feFade.m_highlight.w;
    // m1x: the volatile read keeps the fade's load behind the test, a register of its own (0xE3528, 0xE37F9, 0xE3841)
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

// The same in the slide-in phase, where the game loads the up arrow's fade in front of the test (0xE34BD) and multiplies
// into its register: one product per arm. m1x: both arms of `up ? x : x` are the same read; it leaves no instruction and
// only turns the product's operands.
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

// esc683: the move cue through an inline candidate. Slot0 is an aligned frame; its direct call took FindSound
// 0x1C9E50's id out of EBX for the whole program (hubscan depth 3). esc568's rule.
static __forceinline void ScrollMoveCue()
{
    g_sfx.Func_141400();
}

// k2t: the arrow colours through this helper: the whole-program link calls CVec4's operator= 0x116A0 at the four plain
// copies in Slot0, the game has them in line (link 105 -> 38, the harness score).
static __forceinline void CopyColour(CVec4 &dst, const CVec4 &src) { dst.v = src.v; }

// w50c 364 -> 332: (1) the arrows re-read g_feFade.m_progress (no t parameter) AND the driver now escapes g_feFade.m_progress
// (harness/.../C_vt_003AB588.drv.cpp g_escape588): the game reloads it after the case-2 loop's pointer stores, ours kept
// it in a register (CSE across the loop); with the escape the ClampF loop of case 2 is instruction-identical to the game
// (without the escape the same source was 393); (2) SlideBar's anchor is initialised before the pivot (game case 3/4
// stores the pivot after the pushes): 349 -> and the escape/inline FadeArrows 332. Left: the game's case 2 and case 3/4
// SlideBar copies are NOT merged (case 2 row in ECX / bar in EAX / t in EDX, case 3/4 row in EDX / bar in ECX / t in EAX,
// so only `movaps xmm1,xmm0; addss 640; lea; lea; call SetupBar` is shared at 0xE3946); ours is identical in both and
// VC merges everything after the pivot stores (23 instructions fewer); the up arrow's t is loaded first (0xE3 +0x10D,
// `movss xmm0,[g]` before the colour read) where ours folds it as `mulss xmm0,[g]`; tried: local t at the top of
// FadeArrows (364), t2 local for the down arrow (352), pivot before anchor (354 vs 349)
// h9w 322 -> 87 (climbs, ~1900 builds): SlideBar with the pivot first and no bar local (MoveBar's body), one product per
// arm in FadeArrows, `1.0f - t` hoisted and * 320 in the loop, the flash written through the draw-data pointer. Left: the
// game loads g_feFade.m_progress into a register for the arrows' products (`movss xmm1,[g]; mulss xmm1,xmm0`), ours folds it
// (`mulss xmm0,[g]`), which also shifts phase 3/4's XMM1/XMM2; reading it through a volatile pointer gives the game's
// form (75), not kept because it does not match either.
// h10w 87 -> 53: FadeArrows' down arrow reads the fade and the alpha into locals and multiplies after the arms join. Left:
// the up arrow's product (game `mulss t,k`, ours `mulss k,t`; the same locals there 109-138), the down arrow's fade is
// loaded before the test (game after the join), and in case 3/4's slide loop i / the row pointer are ECX / EDX (game EDX /
// ECX) with p's two stores crossed (13 forms of that loop: none better).
// FUNCTION: 0x000e33b0 ?Slot0@CB3ScrollVSelectComponent@@UAEXH@Z (MATCH, m1x 38 -> 0: the arrows' fade read volatile behind
// the test (25), equal-arm ternaries on `a` (2) and on the up arrow's fade with its alpha in a local per arm (0). History: 53 since h10w; esc478 784 -> 364: the phase-5 body moved into
// the switch between case 2 and case 3/4 (arm order 2, 5, 3/4 from jump table 0xE3968) and the arrow ternaries test `!=`
// with the fade value first; reading g_feFade.m_progress in FadeArrows instead of t: 393/375 (worse). Left: case 2 builds the
// SlideBar arguments itself and jumps into a shared call tail (0xE35E1 jmp), ours shares the whole SlideBar; older note:
// 331 diff lines, frame 0x34 and the switch/phase structure agree; the game loads t after the 0.9/n divide and copies it to XMM7 (arrows re-read the global), ours hoists the load above the divide and keeps t in XMM7 only; tried: arrows via global vs t, ternary vs if-assign for the arrow scale, MoveBar body as static forceinline SlideBar)
// Slot 0, the per-frame update (this=ECX, dt on the stack): phase 2 slides the labels in (staggered
// by row), phases 3/4 slide them out (3 keeps the selected label and fades it), phase 5 redraws the
// labels when the selection moved, then runs the selected label's flash.
void CB3ScrollVSelectComponent::Slot0(int arg)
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
            // q6x: krSlideDistance (320) stands as a number here and in case 3 / 4: by name it takes the other register of the two
            // the loop keeps, 1.0 and 320 (score 10)
            p.x = Raw<float>(0x44) - (1.0f - (v - off) * krInvSlideSpan) * 320.0f - spr->size.x * Raw<float>(0x4C);
            spr->pos = p;
        }
        FadeArrowsIn(this);
        SlideBar(this, t);
        return;
    }
    case 5: {   // esc478: the arms are laid out 2, 5, 3/4 (jump table 0xE3968), so case 5 sits here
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
                Func_E3140(i);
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
            a = keep >= 0 ? 1.0f - b : 1.0f - b;    // m1x: equal arms, no instruction; turns XMM1 / XMM2 (25 -> 2)
        } else {
            b = 1.0f;
            a = -1.0f;
        }
        float left = 1.0f - t;
        for (int i = 0; i < Raw<char>(0x58); i++) {
            if (i != keep) {
                // i3x: the label read off the array at each use, no sprite local (53 -> 44), x before the copy (38)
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

// FUNCTION: 0x000e3980 ?Func_E3980@CB3ScrollVSelectComponent@@QAEXXZ
// MATCH i5x: i4w's null test in FreeInline (60 -> 2) and the last slot through a reference. Older notes (h14w 60, no change: ReleaseFree (0xEE490) or FreeInLoop for the singles 60, layer + 1 written in the loop 100, layer read after the loop 103; older: h13w 90 -> 60: FreeInLoop in the row loop (66), the loop indexed (60); left: only the layer's home, ESI for the game's EDI (narrow / const / unsigned layer locals, (layer, mem) or (mem, layer) helpers, 5 other Free bodies: 60). Older: layer register (game edi, mine esi) and the hoisted (layer+1)*16 + 4 (game keeps the +4 in the loop lea); tried: layer+1 inline, int/short layer local, rowLayer local, m_layer reread; esc376: `rowLayer = layer + 1` declared BEFORE the count guard gives the game's early `lea eax,[edi+1]` (93 -> 90), but ours still hoists rowLayer*16 + 4 (`add eax,4`) where the game hoists only rowLayer*16; also tried (no change, 93): a local FreeInline copy with a LayerAt() pointer helper, an unsigned layer param; best score 90)
// f38n (still 90; docs/research/batches/f38n.md): with a two-pointer copy of Free (`slot = &m_layers[layer];
// list = &slot->blocks;`, heap accesses through slot->blocks.heap) the loop hoists only rowLayer*16 as the game does
// (66; left: layer in ESI against the game's EDI and the second single's load order). Not applied: that body is not
// the original's (it breaks 0x1C68C0 and conditional single expansions). See 0xCD560's note.
// Frees the per-row sprites (layer m_layer + 1), then the three extra blocks (+0x30, +0x34, +0x38) on m_layer.
void CB3ScrollVSelectComponent::Func_E3980()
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
    void *&bar = Raw<void *>(0x38);     // i5x: the last slot through a reference (2 -> 0: the store to +0x34 first)
    g_feFade.m_texDict.FreeInline(bar, layer);
    bar = 0;
}

#ifdef B3_WHOLE_PROGRAM
// p5x: vtable 0x3AB588 slot 1 is 0xE3980 itself: one function under two names (as CB3TableComponent's, widgets_007.cpp).
#pragma comment(linker, "/alternatename:?Release@CB3ScrollVSelectComponent@@UAEXXZ=?Func_E3980@CB3ScrollVSelectComponent@@QAEXXZ")
#endif

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec4init.h"
float g_fe_5718C8 = StartValue(640.0f);                  // 0x005718C8   // q6x: until C_vt_003ABEBC.cpp, C_vt_003ABF94.cpp, C_vt_003ABFAC.cpp read their inlined copy of the code that reads this file's krMenuTotalWidth
float g_fe_571950 = StartValue(14.8f);                   // 0x00571950   // q6x: until C_vt_003ABEBC.cpp, C_vt_003ABF94.cpp, C_vt_003ABFAC.cpp read krScrollBarClearance
float g_fe_5718E0 = StartValue(112.0f);                  // 0x005718E0   // q6x: until C_vt_003ABEBC.cpp read krLeftMenuArrowPositionX
float g_fe_57191C = StartValue(64.0f);                   // 0x0057191C   // q6x: until C_vt_003ABEBC.cpp read krLeftRowX
float g_fe_571970 = StartValue(240.0f);                  // 0x00571970   // q6x: until C_vt_003ABEBC.cpp read krMenuLeftBarMidY
float g_fe_571968 = g_fe_5718C8 * 0.5f;                  // 0x00571968   // q6x: until C_vt_003ABF94.cpp, C_vt_003ABFAC.cpp read krOnlineDownArrowAnchorX
float g_fe_571920 = g_fe_5718C8 * 0.5f;                  // 0x00571920   // q6x: until C_vt_003ABF94.cpp, C_vt_003ABFAC.cpp read krLobbyLabelPivotX
float g_fe_5718A4 = StartValue(288.0f);                  // 0x005718A4   // q6x: until C_vt_003ABF94.cpp, C_vt_003ABFAC.cpp read krScrollLobbyAnchorY
float g_fe_5718AC = StartValue(32.0f);                   // 0x005718AC   // q6x: until C_vt_003ABEBC.cpp, C_vt_003ABF94.cpp, C_vt_003ABFAC.cpp read krRowPitch
float g_fe_57190C = StartValue(32.0f);                   // 0x0057190C   // q6x: until C_vt_003ABEBC.cpp, C_vt_003ABF94.cpp, C_vt_003ABFAC.cpp read krVSelectScrollArrowOffset
// ==== end of data ====
