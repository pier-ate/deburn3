// Front-end widget CB3PostEventComponent (config/tu_split.csv tu 322, 0xE3AF0-0xE9DA0, .CRT$XCU segment
// 304: headers H1 H2 H3 H4 H5 H6). A row of up to eight items. Only part of the TU is decompiled.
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "frontend/fetally.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fetext.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "game/racers.h"
#include "audio/sfxplayer.h"
#include "frontend/C_vt_003AB5D8.h"
#include "game/raceobj.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"           // Draw2DTextA / Draw2DTextOutlineA
#include "frontend/loadscreen.h"
#include "hud/timerwidget.h"            // FormatTitleText
#include "gamemodes/gamemode.h"
#include "gamemodes/modec.h"
#include "net/netsession_min.h"
#include "cg1/fenode.h"
#include "camera/cartables.h"
#include <float.h>
#include "score/scoremessage.h"
#include "profile/calculateddata.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 318 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
#include "core/vec4init.h"
const float krRowInset         = 40.0f;
const float krWideRowWidth     = 480.0f;
const float krMediumRowWidth   = 380.0f;
const float krRowEndIndent     = 340.0f;
const float krNarrowRowWidth   = 300.0f;
const float krRowBarHeight     = 30.0f;
const float krPromptIndent     = 30.0f;
const float krPromptTextSize   = 30.0f;
const float krCaptionGap       = 20.0f;
const float krEndSpriteGap     = 50.0f;
const float krLabelGap         = 20.0f;
const float krSmallTextSize    = 22.0f;
const float krCaptionTextSize  = 28.0f;
const float krEndTextSize      = 28.0f;
const float krLabelTextSize    = 36.0f;
const float krEndIconSize      = 30.0f;
const float krHiddenRowX       = -190.0f;
const float krRaceIconX        = 410.0f;
const float krRoadRageIconX    = 370.0f;
const float krMedalIconX       = 270.0f;
const float krScoreColumnX     = 294.0f;
const float krScoreInset       = 60.0f;
const float krUnusedColumn     = 0.0f;
const float krRowSlideTime     = 0.4f;
const float krRowFadeTime      = 0.25f;
const float krRowFlashTime     = 0.2f;
const float krIconShrinkTime   = 0.8f;
const float krIconGrowth       = 2.0f;
const float krIconSwapTime     = 0.25f;
const float krPulseHeight      = 1.0f;
const float krPulseRate        = 1.0f;
const float krPulseIntroTime   = 2.0f;
const float krRowTileWidth     = 38.0f;
const float krRowsLeft         = 232.0f;
const float krRacerNameX       = 90.0f;
const float krRowsCentreY      = 240.0f;
const float krRowsPitch        = 44.0f;
const float krPlaceInset       = 60.0f;
const float krPromptInset      = 60.0f;
const float krIntroFadeTime    = 1.0f;
const float krIntroRampTime    = 0.25f;
const float krIntroFallTime    = 0.25f;
const float krFirstRowsY       = 150.0f;
const float krFirstRowsPitch   = 34.0f;
const float krTotalRowY        = 50.0f;
const float krTotalRowX        = 330.0f;
const float krTotalRowGap      = 50.0f;
const float krTotalLabelX      = 340.0f;
const float krTotalLabelPitch  = 44.0f;
const float krScoreRowsY       = 180.0f;
const float krScoreRowsPitch   = 34.0f;
const float krSummaryRowsY     = 180.0f;
const float krSummaryRowsPitch = 34.0f;
const float krUpperRowsY       = 200.0f;
const float krLowerRowsY       = 350.0f;
const float krLowerRowsX       = 340.0f;
const float krResultRowsPitch  = 40.0f;
const float krSmallIconHeight  = 28.0f;
const float krSmallIconWidth   = 36.0f;
const float krIconSheetWidth   = 256.0f;
const float krIconSheetHeight  = 128.0f;
const float krIconWidth        = 64.0f;
const float krIconHeight       = 64.0f;
const float krLargeIconWidth   = 128.0f;
const float krLargeIconHeight  = 128.0f;
const float krIconSpacing      = 40.0f;
const float krIconFullAlpha    = 1.0f;
const float krIconFlashTime    = 0.2f;
const float krFlashGrowth      = 0.08f;
const float krFlashFade        = 6.0f;
const float krFlashEnd         = 0.05f;

const CVec2 kRowTextScale(1.2f, 1.2f);                                  // 0x004083D0
const float krBarEndX = krMenuTotalWidth - krRowInset;                  // 0x00571A14 600
const float krRowFullWidth = krMenuTotalWidth - krRowInset * 2.0f;      // 0x005719C8 560
extern const float krLabelPlace = -krRowBarHeight;                      // 0x00571A54 -30
const float krRowPageDistanceDefault = krMenuTotalWidth;                // 0x00571A70 640
extern const float krPulseRowOutAnchorX = krRowPageDistanceDefault;     // 0x0057198C 640
extern const float krLeftRowsLeftX = -krRowPageDistanceDefault;         // 0x005719D4 -640
const float krInvRowSpan = 1.0f / krRowSlideTime;                       // 0x005719CC 2.5
const float krInvRowInSeconds = 1.0f / krRowFadeTime;                   // 0x005719BC 4
const float krInvFlashLength = 1.0f / krRowFlashTime;                   // 0x00571A08 5
const float krRowStartInPixels = krIconSwapTime;                        // 0x00571A0C 0.25
const float krResultTurnRate = krTwoPi * 0.6f;                          // 0x00571AA4 3.76991
const float krIconRate = 1.0f / krIconShrinkTime;                       // 0x005719DC 1.25
const float krLargeFactorValue = krIconShrinkTime * krIconGrowth;       // 0x00571A80 1.6
const float krSwapFactor = 1.0f / krIconSwapTime;                       // 0x005719F0 4
const float krIconZoom = krPulseHeight;                                 // 0x00571998 1
const float krBeatSpeed = krPulseRate;                                  // 0x00571990 1
const CVec2 kRowEndPadding(40.0f, 0.0f);                                // 0x004083D8
const CVec4F kRowColour(0.8f, 0.8f, 0.8f, 1.0f);                        // 0x004083E0
const CVec4F kRowShadowColour(0.0f, 0.0f, 0.0f, 0.4f);                  // 0x004083F0
const float krIntroSpan = krPulseIntroTime;                             // 0x00571A7C 2
const float krIconInvIntroTime = krIntroFadeTime;                       // 0x00571A50 1
const float krIconInversePulseRampDuration = 1.0f / krIntroRampTime;    // 0x00571A38 4
const float krIconSymbolBreadth = krRowInset * 2.0f;                    // 0x00571A24 80
const CFeUVRect kUpperUV = { CVec2(0.5f, 0.0f), CVec2(0.75f, 0.5f) };   // 0x005719F8 ? ? ? ?
const CFeUVRect kPulseSmallIconTextureInPixels = { CVec2(0.25f, 0.0f), CVec2(0.5f, 0.5f) }; // 0x00571A88 ? ? ? ?
const CVec4F kSelectedRowColour(1.0f, 1.0f, 0.3f, 1.0f);                // 0x00408400

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants318(float r) { return r * krSmallTextSize + r * krEndIconSize + r * krHiddenRowX + r * krUnusedColumn + r * krRowTileWidth + r * krRowsLeft + r * krRowsCentreY + r * krRowsPitch + r * krIntroFallTime + r * krTotalRowX + r * krTotalLabelX + r * krTotalLabelPitch + r * krLowerRowsX + r * krSmallIconHeight + r * krSmallIconWidth + r * krIconSheetWidth + r * krIconSheetHeight + r * krLargeIconWidth + r * krLargeIconHeight + r * krIconSpacing + r * krIconFullAlpha + r * krIconFlashTime + r * krFlashEnd + r * krPopupWidth; }

static inline int WLen(const UTF16 *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}

// esc665 (esc500/esc568 wrapper): AddTime's aligned callers in this object carried their context through its direct
// FormatTime call down to FormatArgs 0x641C0, which then took `b` on the stack in the whole-program link (game:
// a/b/c = EAX/ECX/EDX). Found with 2-object sublinks flow_001 + each FormatTime caller (`ebxhunt.py sub --ltcgfull`);
// the second edge is screens_030's BoardApplyTime.
static __forceinline void FeAddFormatTime(unsigned short *out, float seconds)
{
    FormatTime(out, seconds);
}

// esc683: this component's sound cues through inline candidates (its Play calls use sfxplayer.h's SfxPlayInline).
// Six of its functions have a realigned frame (0xE5570, 0xE6CB0, 0xE6F60, 0xE7640, 0xE8BC0, Slot0 0xE9900); a
// direct call from one of them, or from a function they call, to a CSfxPlayer cue took FindSound 0x1C9E50's id
// out of EBX for the whole program (hubscan depth 2). esc568's rule.
static __forceinline void PostEventIntroCue() { g_sfx.PlayIntro(); }
static __forceinline void PostEventCue1421A0() { g_sfx.Func_1421A0(); }
static __forceinline void PostEventCue141F90() { g_sfx.Func_141F90(0.75f, 1.25992f); }
static __forceinline void PostEventMoveCue() { g_sfx.Func_141400(); }
static __forceinline void PostEventCue141FF0() { g_sfx.Func_141FF0(); }
static __forceinline void PostEventSwooshCue() { g_sfx.PlaySwoosh(); }
static __forceinline void PostEventCashCue() { g_sfx.PlayCash(); }
static __forceinline void PostEventCue1423C0() { g_sfx.Func_1423C0(); }
static __forceinline void PostEventCue1421D0() { g_sfx.Func_1421D0(); }
static __forceinline void PostEventCountdownCue(int step) { g_sfx.PlayCountdown(step); }
#define g_feTexture464650 IN_OBJECT(g_carSlots, 0x638, struct CTexture **)  // 0x00464650

#include "core/vec2init.h"
#include "core/vec4init.h"

#include "game/teamcrashtally.h"        // the two numbers shown by the crash-breaker screen (0x004D4960; f42h: was `extern int g_fe_4D4960[2]`)

#include "profile/records.h"

// ---- mvp_loop55: the RACE RESULTS rows (BURNOUT POINTS, TAKEDOWNS, ...) ----
#include "fx/fxtypes.h"                 // BreakerKind

// MVP drafts (round 65): the race-summary rows 0xE6F60 (harness-visible since p564) and their per-frame reveal 0xE8BC0 (still B3_MVP only).
#include <math.h>

// FUNCTION: 0x000e3af0
// CFeStringPool::AddTime (0x64180) with the pool reached from the front-end object at 0x557880.
unsigned short *CFeFrontEnd::AddTime(float seconds)
{
    unsigned short *s = m_next;
    FeAddFormatTime(s, seconds);
    m_next += WLen(s) + 1;
    return s;
}

// FUNCTION: 0x000e3b30
unsigned short *CFeFrontEnd::AddMoney(int value)
{
    unsigned short *s = m_next;
    FormatMoney(s, value);
    m_next += WLen(s) + 1;
    return s;
}


// Draw callback of the row text: an outline pass, grown by params[1] * 0.2 (draw 0x1C2210), then a
// fading pass grown by params[0] with the alpha scaled by cos(params[0] * 90 degrees) (draw 0x1C2080).
// `ctx` is the CFeTextCtx; the +0xC dword is a pointer to the two fade values.
struct CFeRowTextRect { CVec2 pos; CVec2 size; CVec4 colour; };
void DrawFeRowText(CFeSpriteDef *spr, void *ctx);   // 0xE3B70 (row text draw callback)
// FUNCTION: 0x000e3b70 (h1j 89 -> MATCH: the first block's 0.2 goes through a double conversion (35 -> 0). 89 -> 35: the second block's growth is `(size * params[0]) * 1.0f`, the first block's expression with a scale of 1 (the game's extra copy of a copy through [esp+0x18]/[esp+0x28]); left: block 1's params[1] stays in XMM0 in the game (ours copies it to XMM1) and its `temp + size` addss operand roles; tried for that: an inline GrowText(size, amount, scale) helper, by reference, named grow, a K local (all 35), params[1] through a local 33, `sum + r.size` 62, member-wise 87. History: frame 0x44, calls, constants and control flow match; the CVec2 temporaries differ: the game keeps the grown size in XMM registers (stored to r.size after the pos sub) where ours stores it first and reloads; tried: one expression per statement, named grow/grow2/d/h, named ns stored after pos, separate second local (frame +0x20, fixed by reusing r); esc422: `r.size += ..; r.pos += ..;` (CVec2::operator+=) in both blocks keeps the sums in XMM and stores them straight into r: 209 -> 89; member-wise `r.size.x = g.x + r.size.x` 135 (both blocks) / 122 (first block only), `r.size += r.size * params[0]` without grow = with grow; left: block 1 adds size.x + g.x (game loads the scaled temp then adds the register: `addss xmm0,xmm1`), block 2 lacks the game's second round trip of grow through [esp+0x18]/[esp+0x28] (a copy of a copy), XMM0/XMM1 swapped in block 1; best score 89)
void DrawFeRowText(CFeSpriteDef *spr, void *ctx)
{
    const float *params = *(const float * *)((char *) ctx + 0xC);
    {
        CFeRowTextRect r = *(CFeRowTextRect *) spr;
        if (params && (params[1]) >= 0.0f) {
            // esc422: compound `+=` (CVec2::operator+=): the sum stays in XMM registers and goes straight
            // into r, where `r.size = x + r.size` built a temporary first (209 -> 89)
            // h1j: the factor converted through double keeps the scale in its own register (35 -> MATCH; found by the permuter)
            r.size += (r.size * params[1]) * (double)g_k3A69B4;
            r.pos += (spr->size - r.size) * 0.5f;
        }
        Draw2DTextOutlineA((CFeSpriteDef *) & r, (CFeTextCtx *) ctx);
        if (params && params[0] >= 0.0f) {
            // m15w: two statements, so 90 is multiplied first as in the game (0xE3CF3; one expression swaps the two constants)
            float angle = params[0] * 9e+01f;
            angle *= g_k3A1248;
            float c = Cos(angle);
            r.pos = spr->pos;
            r.size = spr->size;
            r.colour = spr->colour;
            r.size += (r.size * params[0]) * 1.0f;      // h1j: the first pass's form with a scale of 1 (89 -> 35)
            r.colour.x = spr->colour.x;
            r.colour.y = spr->colour.x;
            r.colour.z = spr->colour.x;
            r.colour.w = spr->colour.w * c;
            CVec2 h = (spr->size - r.size) * 0.5f;
            r.pos += h;
            Draw2DTextA((CFeSpriteDef *) & r, (CFeTextCtx *) ctx);
        }
    }
}

// FUNCTION: 0x000e3e90
void CB3PostEventComponent::Init()
{
    Register(5);
    m_12c = 0;
    m_130 = 0;
    m_134 = 0;
    for (int i = 0; i < 8; i++) {
        CFeRowItem *item = &m_items[i];
        item->m_00 = 0;
        item->m_04 = 0;
        item->m_08 = 0;
        item->m_0C = 0;
        m_1c8[i] = 0xc;
        m_1c8[8 + i] = 5;
        for (int j = 0; j < 5; j++)
            item->m_10[j] = 0;
    }
}

struct CTexture;
#define g_feTexture464634 IN_OBJECT(g_carSlots, 0x61c, struct CTexture **)  // 0x00464634
struct CTexture;

extern float g_hudGridRight;            // 0x0054F374
extern float g_hudGridLeft;             // 0x0054F394
struct CHudSprite;
void DrawSplitBar(CHudSprite *spr, void *ctx);        // 0x48430
void FeCopySprite(const CFeSpriteDef *src, CFeSpriteDef *dst);     // 0xD3CB0

// The same with the 1.0f (pool 0x3B168C) passed in: SetRowType loads it once into a register at entry and
// stores it for both the node and the row (esc255; six g_k3B168C[0] reads reload it per store, 143 vs 24).
static __forceinline CGt2dFrame *FeAddChildRowK(CGt2dFrame *parent, float one)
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
    n->size.x = one;
    n->size.y = one;
    n->colour.x = one;
    n->colour.y = one;
    n->colour.z = one;
    n->colour.w = one;
    return n;
}

// 0x1C1530 CGt2dFrame::AddChild inlined (as FeAddChildInline below, declared before its first use here).
static __forceinline CGt2dFrame *FeAddChildRow(CGt2dFrame *parent)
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

// FeFree with the layer table read straight from g_feFade.m_texDict.m_layers (0x557A4C)
static __forceinline void FreeSpriteLayer(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_feFade.m_texDict.m_layers[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}
static __forceinline void FeResetRectRow(CFeSpriteDef *n)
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
struct CHudSprite;

void FeCopySprite(const CFeSpriteDef *src, CFeSpriteDef *dst);  // 0xD3CB0 (dst=EAX, src=ECX; src/frontend/widgets/C_vt_003AB4A0.cpp)

// FUNCTION: 0x000e3f20 ?SetRowType@CB3PostEventComponent@@QAEXHHH@Z
// esc610 24 -> MATCH: invSize written through a named `CVec2 *invSize = &spr->invSize` (the esc590 slot form on
// the sub-object; a float* slot on x alone, on y, or on both stays 24). History (esc306 behaviour fix: invSize.x (+0x20) is k*38/width*30 and invSize.y (+0x24) k*19/width*30 [game 0xE4093/0xE409B: xmm0 = k*19 -> +0x24, xmm7 = k*38 -> +0x20]; the old body had them swapped and scored 24 only because the harness masks the pool addresses; the fixed body also scores 24, same rows; tried after the fix: x store between the pos temporary and the pos store (60+), y-then-x statement order (25); score 24 again (esc255: esc240's incomplete-array g_k3B168C made every read a reload, 143; one `const float one = g_k3B168C[0]` local for the node, row and k/inv, scale its own copy); esc202: 119 -> 24: `CVec2 sz(width, 30.0f)` first with a literal height (the game folds pivot.y*30 = 15.0f), k*19/k*38 as ky/kx locals, inv = 1/sz.x, invSize = k? * inv * sz.y, `pos = anchor - pivot * sz` through the CVec2 operators (the game's stack temporaries), and item->m_04 re-read after FeCopySprite; left: only the invSize.x multiply/store is scheduled before the pos store where the game puts it after pos.x; tried: y before x (25), x after pos/size (79), x after pivot/anchor (25), CVec2(kx*.., ky*..) ctor (44), CVec2(kx,ky) * s (91-107), h local (123); best score 24)
// Makes item `index` a row of kind `b` (a is its type): a centre node under the row's root and a
// background bar sprite (width by kind), plus a dimmed copy for types from 6 up.
void CB3PostEventComponent::SetRowType(int index, int a, int b)
{
    int layer = m_layer + 1;
    CFeRowItem *item = &m_items[index];
    float width;
    const float one = 1.0f;         // one load at entry (the game's xmm1); scale is its own copy (xmm6)
    float scale = one;
    float centre = krBarEndX;
    CGt2dFrame *n = FeAddChildRowK((CGt2dFrame *)m_12c, one);
    item->m_08 = (int)n;
    CFeSpriteDef *rs = (CFeSpriteDef *)item->m_08;
    rs->pos.x = 0.0f;
    rs->pos.y = 0.0f;
    rs->size.x = one;
    rs->size.y = one;
    rs->colour.x = one;
    rs->colour.y = one;
    rs->colour.z = one;
    rs->colour.w = one;
    m_1c8[index] = (signed char)a;
    m_1c8[8 + index] = (signed char)b;
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(item->m_08, layer);
    item->m_00 = spr;
    switch (b) {
    case 0:
        width = krNarrowRowWidth;
        break;
    case 1:
        width = krRowEndIndent;
        break;
    case 2:
        width = krMediumRowWidth;
        break;
    case 3:
        width = krWideRowWidth;
        scale = 0.5f;
        centre = 320.0f;
        break;
    case 4:
        width = krRowFullWidth;
        break;
    }
    CVec2 sz(width, krRowBarHeight);
    float k = one / ((g_hudGridRight - g_hudGridLeft) * 32.0f);
    float ky = k * 19.0f;
    float kx = k * 38.0f;
    float inv = one / sz.x;
    CVec2 *invSize = &spr->invSize;     // esc610: through a named pointer the x store lands before pos.x (24 -> MATCH)
    invSize->x = kx * inv * sz.y;
    invSize->y = ky * inv * sz.y;
    CVec2 pivot(scale, 0.5f);
    CVec2 anchor(centre, 0.0f);
    spr->pos = anchor - pivot * sz;
    spr->size = sz;
    spr->colour = g_feFade.m_white;
    spr->draw = (PFN_FeSpriteDraw)DrawSplitBar;
    if (a >= 6) {
        CFeSpriteDef *second = g_feFade.m_texDict.Alloc(item->m_08, m_layer);
        item->m_04 = second;
        FeCopySprite(item->m_00, second);
        item->m_04->colour = kRowShadowColour;
        item->m_00->colour = kRowColour;
    }
}

// FUNCTION: 0x000e41a0
// Gives item `index` a 22 high text sprite (slot `slot`) in the selected colour, `scale` as the pivot x.
void __fastcall FeRowSetText(CB3PostEventComponent *w, int index, int slot, const unsigned short *text, float scale, float y)
{
    int layer = w->m_layer + 2;
    CFeRowItem *item = &w->m_items[index];
    CFeSpriteDef *ref = item->m_00;
    float x = ref->pos.x;
    float width = ref->size.x;
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(item->m_08, layer);
    item->m_10[slot] = spr;
    CVec2 pivot(scale, 0.5f);
    CVec2 anchor(width * scale + x + y, 0.0f);
    spr->SetupFontText(g_k388F08, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_selected, text, g_2dTextDraw[2]);
    CFeTextScale ts = { kRowTextScale.x / spr->size.x, kRowTextScale.y / spr->size.y };
    spr->textScale = ts;
}

// FUNCTION: 0x000e4270 ?FeRowSetCaption@@YIXPAVCB3PostEventComponent@@HHH@Z
// esc277: matched by the harness, not the body: the order of the zero (xorps xmm1) and 0.5 (movss xmm2) loads
// after the Alloc call followed the callee SetupFontText's body; the TU's stand-in file now uses the game's
// body (FE_FONTTEXT_GAMEBODY). Before that ~20 source shapes (declaration order, named zero, field stores,
// helpers) all scored 6.
// Gives item `index` a 28 high caption sprite (text id `textId`) at its left edge + 20.
void __fastcall FeRowSetCaption(CB3PostEventComponent *w, int index, int slot, int textId)
{
    int layer = w->m_layer + 2;
    CFeRowItem *item = &w->m_items[index];
    CFeSpriteDef *ref = item->m_00;
    float x = ref->pos.x;
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(item->m_08, layer);
    item->m_10[slot] = spr;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(x + krCaptionGap, 0.0f);
    PFN_FeSpriteDraw draw = g_2dTextDraw[2];
    const unsigned short *text = g_textBank->strings[textId + 0x24b];
    spr->SetupFontText(krCaptionTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_caption, text, draw);
    CFeTextScale ts = { kRowTextScale.x / spr->size.x, kRowTextScale.y / spr->size.y };
    spr->textScale = ts;
}

// FUNCTION: 0x000e4340 ?FeRowSetLabel@@YIXPAVCB3PostEventComponent@@HPAUCFeSpriteDef@@HMM@Z
// esc195: spr (EBX) was re-homed on the stack by the aligned callers' direct calls; every caller now goes through
// the FeRowLabel wrapper below (no aligned object), E6CB0 calls Func_E6C40 through FeRowSetup, and the driver no
// longer calls E6C40 directly from its aligned helpers. spr third in the declaration = the game's set-up order.
// Gives item `index` a 36 high text sprite (`spr` is really the string; slot `slot`) right of its first sprite.
void __fastcall FeRowSetLabel(CB3PostEventComponent *w, int index, CFeSpriteDef *spr, int slot, float scale, float offset)
{
    if (!spr)
        return;
    int layer = w->m_layer + 2;
    CFeRowItem *item = &w->m_items[index];
    CFeSpriteDef *ref = item->m_00;
    float x = ref->pos.x;
    float width = ref->size.x;
    CFeSpriteDef *s = g_feFade.m_texDict.Alloc(item->m_08, layer);
    item->m_10[slot] = s;
    CVec2 pivot(scale, 0.5f);
    CVec2 anchor(width + x + offset, 0.0f);
    s->SetupFontText(krLabelTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_caption, (const unsigned short *)spr, DrawFeRowText);
    CFeTextScale ts = { kRowTextScale.x / s->size.x, kRowTextScale.y / s->size.y };
    s->textScale = ts;
    *(int *)&s->m_2C = 0;
}

// FUNCTION: 0x000e4410 ?FeAddPromptSprite@@YGX_NPAVCB3PostEventComponent@@HHH@Z
// (esc195 FeRowPrompt wrapper put w in EBX; esc196: the layer read before the item address gives flag=AL,
// index=ECX like the game: MATCH)
// Adds a prompt text sprite (slot `dst`) at the right end of sprite `src` of item `index`.
void __stdcall FeAddPromptSprite(bool flag, CB3PostEventComponent *w, int index, int dst, int src)
{
    if (!flag)
        return;
    int layer = w->m_layer + 3;
    CFeRowItem *item = &w->m_items[index];
    CFeSpriteDef *ref = item->m_10[src];
    float x = ref->pos.x;
    float sw = ref->size.x;
    float y = ref->pos.y;
    CHudSprite *spr = (CHudSprite *)g_feFade.m_texDict.Alloc(item->m_08, layer);
    item->m_10[dst] = (CFeSpriteDef *)spr;
    CVec2 pivot(1.0f, 0.7f);
    CVec2 pos(sw + x - krEndSpriteGap, y);
    spr->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_feFade.m_white, 1, 1, 1, krEndTextSize, (const wchar_t *)w->m_130, 0, FLT_MAX);
}

// esc195 (esc44 form): every caller calls FeRowSetLabel through this wrapper, which holds no aligned object.
// Called directly from the aligned bodies (E5570/E68F0/E7640/E6F60 CVec2/CVec4 locals, E5270's dead CVec2),
// LTCG re-homes the string param `spr` on the stack (`push ebx; mov ebx,[ebp+8]`, ret 0xC) for every caller;
// the game passes it in EBX (ret 8). The pre-inlining direct caller decides, so the wrapper keeps EBX.
// The same wrapper for FeRowSetNames 0xE79A0 (index=EBX in the game): E6200 124 -> 88, E6B70 46 -> 37, E79A0
// 82 -> 75 (E9C50 110 -> 113).
static __forceinline void FeRowNames(int a, CB3PostEventComponent *w, int index)
{
    FeRowSetNames(w, a, index);
}
static __forceinline void FeRowLabel(CFeSpriteDef *spr, CB3PostEventComponent *w, int index, int slot, float scale, float offset)
{
    FeRowSetLabel(w, index, spr, slot, scale, offset);
}

// The text part of a HUD sprite (CHudSprite +0x20, src/game/game_010.cpp's CPromptTextView: same layout).
// MERGE ITEM (game_010 owner): move CPromptTextView, g_hudPromptTable and g_uiFadeTable into a header.
struct CPromptTextView
{
    struct CFont  *font;                // +0x00
    const wchar_t *text;                // +0x04
    float          scale;               // +0x08 1 / the text's width factor
    float          m_0c;                // +0x0C
    unsigned char  m_10;                // +0x10
    char           type;                // +0x11 selects the draw callback (0-3)
    unsigned char  m_12;                // +0x12
    unsigned char  m_13;                // +0x13
    float          tableValue;          // +0x14 g_hudPromptTable[index]
};
struct CUiFadeEntry { float a, b; };
extern float g_hudPromptTable[];        // 0x0054FE20 (placeholder)
extern CUiFadeEntry g_uiFadeTable[];    // 0x0049FAC8 (placeholder; g_uiClock+0x30)
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view);      // 0x5DFD0 (scale=EAX, view on the stack)
void PromptDrawA(CHudSprite *spr, void *ctx);                           // 0x5AC20

// CHudSprite::SetPromptText (0x5AA60, src/game/game_010.cpp) as the game inlines it here: lays a
// prompt string out in a font, `height` high, shrunk to maxWidth, placed at pos - pivot * size.
static __forceinline void FeInlinePromptText(CFeSpriteDef *spr, CPromptTextView *view, CFont *font, const wchar_t *text, const CVec2 *pos,
                                             const CVec2 *pivot, const CVec4 *colour, int a, int b, int c,
                                             float height, int d, float maxWidth)
{
    view->font = font;
    view->text = text;
    view->m_10 = (unsigned char)a;
    view->scale = 1.0f;
    view->m_0c = 0.0f;
    view->type = (char)c;
    view->m_12 = 0;
    view->m_13 = (unsigned char)d;
    view->tableValue = g_hudPromptTable[b];
    CVec2 size;
    CVec2 unit(1.0f, 1.0f);
    int n = MeasurePromptText(&unit, view);
    float f;
    if (n > 0) {
        f = g_uiFadeTable[n].a - (0.5f - g_uiFadeTable[n].b) * 0.4f;
        if (f <= 0.0f)
            f = 1.0f;
    } else
        f = 1.0f;
    size.x = f * height;
    size.y = height;
    if (maxWidth < size.x) {
        float ratio = maxWidth / size.x;
        view->tableValue *= ratio;
        f = ratio * f;
        size.x = maxWidth;
    }
    view->scale = 1.0f / f;
    PFN_FeSpriteDraw fn = 0;
    switch (c) {
    case 0:
    case 1: fn = (PFN_FeSpriteDraw)PromptDrawA; break;
    }
    CVec2 offset = *pivot * size;
    spr->pos = *pos - offset;
    spr->size = size;
    spr->colour = *colour;
    spr->draw = fn;
}

// FUNCTION: 0x000e44d0 ?Func_E44D0@CB3PostEventComponent@@QAEXHHH@Z (esc242: matches with decompdecomp's body; earlier note: body, convention (this=ECX, index=EAX, ret 8), frame, every call and the inlined SetPromptText float code match; left: callee-saved homes and the head schedule: game has this copied to EDI, layer=ESI (reused as the view pointer), item=EDI, spr=EBX and the text pointer spilled to [esp+0x10]; ours item=ESI, layer=EDI, text=EBX, spr=EDI, view in a scratch reg; tried: heap/item/layer order (item first fixes this/index regs), view pointer passed separately, layer inlined at the Alloc call, Measure stand-in clobbering XMM (needed))
// Gives item `index` a 30 high title text sprite (the text of id 0xBF4, formatted) right-aligned
// 20 left of the item's sprite `refSlot`, stored as sprite slot `slot`.
void CB3PostEventComponent::Func_E44D0(int index, int slot, int refSlot)
{
    int layer = 2 + m_layer;
    CFeRowItem *item = &m_items[index];
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x40;
    FormatTitleText((wchar_t *) text, (const wchar_t *) g_textBank->strings[0xBF4], 0x40, false);
    CFeSpriteDef *refSprite = item->m_10[refSlot];
    float refX = refSprite->pos.x;
    CFeSpriteDef *sprite = g_feFade.m_texDict.Alloc(item->m_08, layer);
    item->m_10[slot] = sprite;
    CVec2 pivot(1.0f, 0.5f);
    CVec2 anchor(refX - krLabelGap, 0.0f);
    FeInlinePromptText(sprite, (CPromptTextView *)((char *) sprite + 0x20), g_graphicsManager.m_font, (const wchar_t *) text, &anchor, &pivot, &g_feFade.m_white, 1, 1, 1, krPromptTextSize, 0, FLT_MAX);
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
float g_fe_571A54 = -30.0f;                              // 0x00571a54 (initialiser 0x2B0C90)   // q6x: until C_vt_003AB500.h read krResultValueShiftValue
float g_fe_57198C = 640.0f;                              // 0x0057198c (initialiser 0x2B0CD0)   // q6x: until C_vt_003AB500.h read krPulseRowOutAnchorX
float g_fe_5719D4 = -640.0f;                             // 0x005719d4 (initialiser 0x2B0CF0)   // q6x: until C_vt_003AB500.h read krLeftRowsLeftX
// ==== end datadefs ====


// FUNCTION: 0x000e46d0 ?Func_E46D0@CB3PostEventComponent@@QAEXHMHH@Z
// esc280: matched (8 -> 0) by giving the FormatTitleText 0x5A920 stand-in the game's body (FE_TITLETEXT_GAMEBODY
// in the stubs: the real one is not a leaf, it calls WStrNCpy); the last difference was `lea eax,[eax+eax*8]`
// scheduled after the layer movsx. esc196: 107 -> 8 (SetPromptText stand-in reads pos/pivot/colour, layer read
// before the item address, g_textBank read at its use, the driver call out of AlignedHelper).
// Gives item `index` a 36 high prompt text sprite (slot `a`, text `b`, pivot x `v`) right of its first sprite.
void CB3PostEventComponent::Func_E46D0(int index, float v, int a, int b)
{
    int layer = 2 + m_layer;
    CFeRowItem *item = m_items + index;
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x40;
    FormatTitleText((wchar_t *) text, (const wchar_t *) g_textBank->strings[b], 0x40, false);
    CFeSpriteDef *ref = item->m_00;
    float width = ref->size.x;
    float refX = ref->pos.x;
    CHudSprite *spr = (CHudSprite *) g_feFade.m_texDict.Alloc(item->m_08, layer);
    item->m_10[a] = (CFeSpriteDef *) spr;
    CVec2 pivot(v, 0.5f);
    CVec2 pos((width - krPromptInset) * v + refX + 30.0f, 0.0f);
    spr->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_feFade.m_white, 1, 1, 0, krLabelTextSize, (const wchar_t *) text, 0, FLT_MAX);
}

// FUNCTION: 0x000e47b0 (uv on the stack unless E6F60 calls it through the FeRowBadge wrapper and the driver's
// ProviderE47B0 runs outside the AlignedHelper chain; the m_layer read first, as in FeRowSetText/E4840, gives the
// game's this=EDX, index=ECX, uv=EAX: MATCH)
// Gives item `index` a 64x64 image sprite (uv rectangle `uv`) under its first sprite, as slot `slot`.
void CB3PostEventComponent::Func_E47B0(const CFeUVRect *uv, int index, int slot)
{
    int layer = m_layer + 2;
    CFeRowItem *item = &m_items[index];
    float x = item->m_00->pos.x;
    CFeSprite *spr = (CFeSprite *)g_feFade.m_texDict.Alloc(item->m_08, layer);
    item->m_10[slot] = (CFeSpriteDef *)spr;
    CVec2 size(krIconWidth, krIconHeight);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 pos(x, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &g_feFade.m_white, g_feTexture464634, &uv->uv0,
                  &uv->uv1, 0);
}

// FUNCTION: 0x000e4840
// Gives item `index` its 128x128 icon sprite (the first icon uv rectangle) and plays the intro cue.
void CB3PostEventComponent::Func_E4840(int index)
{
    int layer = m_layer;
    CFeRowItem *item = &m_items[index];
    CFeSprite *spr = (CFeSprite *)g_feFade.m_texDict.Alloc(item->m_08, layer);
    item->m_04 = (CFeSpriteDef *)spr;
    CVec2 size(g_k395BE0, g_k395BE0);
    CVec2 pivot(0.0f, 0.5f);
    CVec2 pos(g_k3A7964, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &g_feFade.m_white, g_feTexture464650,
                  &g_feIconUVs[0].uv0, &g_feIconUVs[0].uv1, 0);
    PostEventIntroCue();
}

#define g_feIconSlotTextures IN_OBJECT(g_carSlots, 0x6bc, CTexture *(*)[8])  // 0x004646D4 (= g_feIconTextures[0xAF]; own name so the symbol is unambiguous)
#define g_feIconFlags IN_OBJECT(g_carSlots, 0x6dc, int (*)[8])  // 0x004646F4

// FUNCTION: 0x000e48e0 ?Func_E48E0@CB3PostEventComponent@@QAEXHHHM@Z
// esc196: MATCH from three causes together: (1) the FeRowIcon wrapper at every call (E5570 is an aligned body, and
// the driver's call moved out of the AlignedHelper chain): icon left the stack; (2) the layer read before the item
// address (`layer = m_layer + 2` first): this=EDX, icon=EAX like the game (item first: this=ECX, icon=EDX);
// (3) g_fe_571A24 not in the driver's escape array (the game hoists its load above the item store).
// Gives item `index` a 40 high icon sprite (texture and flags of icon `icon`) at x, as slot `slot`.
void CB3PostEventComponent::Func_E48E0(int index, int icon, int slot, float x)
{
    int layer = m_layer + 2;
    CFeRowItem *item = &m_items[index];
    CFeSprite *spr = (CFeSprite *)g_feFade.m_texDict.Alloc(item->m_08, layer);
    item->m_10[slot] = (CFeSpriteDef *)spr;
    CVec2 size(krIconSymbolBreadth, krRowInset);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 pos(x, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &g_feFade.m_white, g_feIconSlotTextures[icon],
                  &g_feIconUVs[0].uv0, &g_feIconUVs[0].uv1, g_feIconFlags[icon]);
}

// esc196: the same wrapper for Func_E48E0 (icon=EAX in the game; E5570 is an aligned body).
static __forceinline void FeRowIcon(CB3PostEventComponent *w, int index, int icon, int slot, float x)
{
    w->Func_E48E0(index, icon, slot, x);
}

// esc195: the same wrapper for FeAddPromptSprite 0xE4410 (this=EBX in the game): E4990 22 -> 18, E5270 143 -> 141.
static __forceinline void FeRowPrompt(bool flag, int index, CB3PostEventComponent *w, int dst, int src)
{
    FeAddPromptSprite(flag, w, index, dst, src);
}

// FUNCTION: 0x000e4990 ?Func_E4990@CB3PostEventComponent@@QAEXHHHPAUCFeSpriteDef@@0_N1@Z
// (esc195 FeRowLabel/FeRowPrompt wrappers 46 -> 15; esc196: FeAddPromptSprite 0xE4410's own convention fixed
// (layer first) and declared (flag, w, index, ...) by R9: MATCH)
// Sets item `index` up with a type, a text and a sprite (plus a prompt text), and an optional
// second sprite with its own prompt text.
void CB3PostEventComponent::Func_E4990(int a, int index, int textIndex, CFeSpriteDef *spr1, CFeSpriteDef *spr2,
                               bool flag1, bool flag2)
{
    SetRowType(index, 0, a);
    FeRowSetText(this, index, 0, g_textBank->strings[textIndex], 0.0f, g_k3A7964);
    FeRowLabel(spr1, this, index, 1, 1.0f, krLabelPlace);
    FeRowPrompt(flag1, index, this, 2, 1);
    if (spr2) {
        FeRowLabel(spr2, this, index, 3, 1.0f, -190.0f);
        FeRowPrompt(flag2, index, this, 4, 3);
    }
}

// 0x1C1530 CGt2dFrame::AddChild inlined into the widget (as in C_vt_003AB4A0.cpp).
static __forceinline CFeBlock *FeBlockTake(CFeBlockList *kids)
{
    CFeBlock *block = kids->heap->freeList;
    if (!block)
        return 0;
    kids->heap->freeList = block->next;
    if (block->next)
        block->next->prev = 0;
    CFeBlock *u = kids->used;
    if (!u)
        block->next = u;
    else {
        block->next = u;
        u->prev = block;
    }
    kids->used = block;
    return block;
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


// FUNCTION: 0x000e4a30 ?Func_E4A30@CB3PostEventComponent@@QAEXXZ (esc242: matches with decompdecomp's body; earlier note: esc235: 85 -> 71: the block take as its own inline helper with `if (!block) return 0;` (FeBlockTake) gives the game's `xor eax,eax; jmp` null arm; left: the game keeps parent in EDI and &kids in EDX (lea edx,[eax+0x40]) where ours folds kids into [ecx+0x44], and the final 8-dword fill goes through `lea eax,[esi+0x1d8]` + ECX value; tried (esc235): pointer-walk fill loop (79), short pair fill (74), tail pointer before the clear loop (71); earlier: body, stores and loop match; the inlined AddChild differs: game keeps the parent in EDI (mov edi,eax) and works through lea edx,[parent+0x40] with [edx+4] for kids.used, materialises the null block with `xor eax,eax; jmp`, ours folds to [ecx+0x44] and je-skips; shifts everything after; tried: forwarding helper, local kids/heap pointers, open-coded, if/else null arm, do-while loop, int/short tail store loops)
// Builds the row widget: a root node under the front end's, empty item/sprite tables and a text buffer.
void CB3PostEventComponent::Func_E4A30()
{
    m_active = true;
    m_0B = false;
    CFeBlockList *blockList = &((CGt2dFrame *)g_feFade.m_texDict.m_textureId)->kids;
    CGt2dFrame *feRoot = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    CFeBlock *block = FeBlockTake(blockList);
    CGt2dFrame *node = (CGt2dFrame *)(block + 1);
    node->parent = feRoot;
    node->pos.x = 0.0f;
    node->pos.y = 0.0f;
    node->size.x = 1.0f;
    node->size.y = 1.0f;
    node->colour.x = 1.0f;
    node->colour.y = 1.0f;
    node->colour.z = 1.0f;
    node->colour.w = 1.0f;
    m_12c = (CFeSpriteDef *)node;
    FeResetRect(m_12c);
    m_1c8[0x30] = -1;
    m_1c8[0x31] = -1;
    m_1c8[0x32] = -1;
    m_1c8[0x36] = -1;
    m_134 = 7;
    m_138 = 0;
    *(float *)&m_13c = 0.0f;
    m_1c8[0x3c] = 0;
    m_1c8[0x34] = 0;
    m_1c8[0x33] = 0;
    m_1c8[0x35] = 0;
    unsigned short *textBuf = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    m_130 = (int)textBuf;
    FormatTitleText((wchar_t *)textBuf, (const wchar_t *)g_textBank->strings[0x9af], 0x20, false);
    int i = 0;
    do {
        m_140[i] = 0;
        m_140[8 + i] = 0;
        m_1c8[i - 8] = 0;
        m_140[16 + i] = 0;
        m_140[24 + i] = 0;
        i++;
    } while (i < 8);
    unsigned int *packedTail = (unsigned int *)&m_1c8[0x10];
    int j = 0;
    do {
        packedTail[j] = 0x4000400;
        j++;
    } while (j < 8);
}

// FUNCTION: 0x000e4ba0
// The text id of a row type.
int FeTextIdForType(int type)
{
    switch (type) {
    case 6:
        return 0x9ca;
    case 5:
        return 0x9c9;
    case 4:
        return 0x9cb;
    }
    return 0x9cc;
}

// FUNCTION: 0x000e4bd0 ?Func_E4BD0@CB3PostEventComponent@@QAEXHHMMM@Z
// Stacks the root sprites of the items [first, last) at x `column`, `spacing` apart and centred on `center`.
void CB3PostEventComponent::Func_E4BD0(int first, int last, float center, float spacing, float column)
{
    if (first == last)
        return;
    float y = center - (float)(last - first - 1) * spacing * 0.5f;
    for (int i = first; i < last; i++) {
        CFeSpriteDef *root = (CFeSpriteDef *)m_items[i].m_08;
        root->pos = CVec2(column, y);
        y += spacing;
    }
}

// FUNCTION: 0x000e4cf0 ?Func_E4CF0@CB3PostEventComponent@@QAEXHHMMM@Z
// Lays out the items [beginIndex, endIndex) with Func_E4BD0, then pushes the first item's sprites out by the
// row end padding and the last item's out the other way (padding halved for a row of two).
void CB3PostEventComponent::Func_E4CF0(int beginIndex, int endIndex, float x, float spacing, float z)
{
    CFeRowItem *lastItem;
    CFeRowItem *firstItem;
    if (beginIndex != endIndex) {
        Func_E4BD0(beginIndex, endIndex, x, spacing, z);
        if ((endIndex - beginIndex) == 1)
            return;
        firstItem = &m_items[beginIndex];
        {
            lastItem = (endIndex - 1) + m_items;
            CVec2 pad;
            pad = kRowEndPadding;
            if ((endIndex - beginIndex) == 2) {
                pad.x *= 0.5f;
                pad.y *= 0.5f;
            }
            firstItem->m_00->pos = firstItem->m_00->pos - pad;
            firstItem->m_10[0]->pos = firstItem->m_10[0]->pos - pad;
            lastItem->m_00->pos = lastItem->m_00->pos + pad;
            CFeSpriteDef *lastSprite = lastItem->m_10[0];
            lastSprite->pos = lastItem->m_10[0]->pos + pad;
        }
    }
}


// esc600: IntToWStr written in an inline candidate at every call in this TU. The direct calls (Func_E7A70,
// Func_E68F0 (aligned), FeFindRowSource, FeFindRowSprite) took IntToWStr's dst out of EAX for the whole program
// (sublink string_001 + this TU: only all of them together restore it; the game keeps EAX). Same rule as
// worldtime's RaceMsgDigits (esc598); harness scores unchanged.
static __forceinline void PostDigits(UTF16 *p, unsigned n, UTF16 sep)
{
    IntToWStr(p, n, 1, sep);
}

#define g_fe_5A3759 IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759

#define g_fe_5A3759 IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759

// ---- mvp_loop52: the results rows' value strings (p559: harness-visible; 0xE4E10 and its helpers) ----
struct SResultTable;
bool HasResultFor(const SResultTable *table, int player);          // 0x1EB00 (profile_002; table=ECX, player=EDX)
int FindTrackIndex(CgsID id);                                       // 0x158640 (cdecl)
int FindVehicleIndex(CgsID id);                                     // 0x157720 (cdecl)
bool NetAllPlayersFinished();                                       // 0xFEEE0
void FormatDistance(UTF16 *out, float metres);                      // 0x640B0
extern UTF16 g_minusSign;               // 0x003F7B0C
extern const UTF16 g_3EBDA0[];          // 0x003EBDA0 L"-" (no time)
extern CgsID g_45B9B0;                  // 0x0045B9B0 the track of the race (FindTrackIndex)
extern CgsID g_44D678;                  // 0x0044D678 the car of the race (FindVehicleIndex)
#define g_73E118 IN_OBJECT(g_world, 0x12f718, int *)  // 0x0073E118 money of the race (single player)
#define g_5A3400 IN_OBJECT(g_netSession, 0x30a80, int *)  // 0x005A3400 net result records
#define g_5A3180 IN_OBJECT(g_netSession, 0x30800, char (*)[])  // 0x005A3180 net result records (0x50 bytes, +0 id)

static __forceinline char *NetRecordOf(int id)
{
    for (int i = 0; i < g_5A3400; i++)
        if (id == *(int *)(g_5A3180 + i * 0x50))
            return g_5A3180 + i * 0x50;
    return 0;
}
// Whether `player` holds one of the table's five places.
static __forceinline bool RecordHeldBy(const SRecordTable *table, int player)
{
    for (int i = 0; i < 5; i++)
        if (table->rows[i].player == player)
            return true;
    return false;
}

// FUNCTION: 0x000e4e10 FeFindRowSource (f43i MATCH 4 -> 0: `CONV_EXPOSE(flag)` as the first statement (mode / found equally; the dead `lea` of a stack parameter is what the f18a / f38e lists were missing: the track pointer then takes EBX); history: NONMATCHING w30b 30 -> 4: the final `switch (flag)` has its `default: return 0;`
// arm FIRST (before `case 0x20`): VC then keeps the shared `return 0` block after case 0x20's `mode` test (the game's
// `cmp eax,0x20; jne ret0; test mode; je body; ret0: ...; body:`) instead of right after the dispatch (30 -> 4, 0 lost);
// left: the track pointer (`track`) sits in EBP, the game's EBX (it shares EBX with recB, which is dead there; ours
// avoids it: car/EBP in both); tried: recB assigned 0 in each branch instead of one initialiser (246), `track` and
// `car` declared at function scope (4, same code). f13d 194 -> 30: BEHAVIOUR FIX the 0x20 row's early exits (no net record, money == -1) return result without writing *found (ours stored false); result is address-exposed (CONV_EXPOSE: the game keeps it in [esp+0x14] on every path and reloads it at 0xE51BE instead of folding 0; 191 -> 44); the text-heap slice through a local before `result =` in rows 2 and 8 (row 4 matches with the direct form), `*p = minus; v = -v; p++`. Left: the track record pointer sits in EBX in the game (ours EBP, like `car`), and the shared `return 0` block sits after row 0x20's mode test (ours at the switch default); `if (flag != 0x10) { if (flag == 0x20) {..} return 0; }` scores 209, `if (flag != 0x20 || mode) return 0` and a fall-through default 80. MVP draft from the disassembly, mvp_loop52)
// f18a (4, nothing moved; 23 more forms): all 4: a named track index, recB declared first / before result / after net,
// track and car at function scope, an else arm for the car rows, a `tables` pointer, char* track, the first switch's
// default first, case 0x10 before 0x20, CONV_EXPOSE(result) placed late; worse: recB uninitialised (94) or zeroed per
// arm (37-169), a named table pointer (18), no CONV_STACK pins (26), result volatile (39), no CONV_EXPOSE / an
// address-only pin (137). The dead `__asm lea` is the only form found that keeps result in its slot: whatever the
// original used for that (a by-reference helper?) is probably also what frees EBX for `track`.
// f38e (4, same rows, but all four dead-asm pins are gone): the track rows fall out of their `if`, the car rows sit
// in the else and break, and ONE `return result` ends the function: result then has several reaching values at the
// 0x20 row's breaks, so VC cannot fold the null and reads the slot as the game does (CONV_EXPOSE and the three
// CONV_STACK pins removed; row 4's slice through a `buf` local like row 8). Left: `track` in EBP, game EBX. EBX also
// holds the entry zero (result's null, the mode == 1 arm's `cmp r,ebx`): with a non-zero initial result track takes
// EBX (diagnostic f2), and with the track rows' RecordHeldBy loop replaced by one compare too (n4); more uses of
// track (+1..+3), no car pointer, a constant instead of mode in either loop, do-while / flag / row-pointer /
// by-reference / (tables, kind) helper forms, held locals, declaration orders of result / recB / net and direct
// returns in any arm all leave it in EBP (about 100 variants, build/agent_f38e/e4e10*.py).
// The value text of results row `flag` for player `mode` (0/1): 1 best lap time, 2 a signed count (+0x68),
// 4/8 distances (+0x64 longest drift?, +0x5C longest oncoming?), 0x10 the money total, 0x20 money of the race;
// *found = whether the player holds the record (the track's / car's five-entry tables in g_progress). Online the
// values come from the net result records. Null when the row has no value.
CFeSpriteDef * __stdcall FeFindRowSource(int flag, int mode, bool *found)
{
    CONV_EXPOSE(flag);                  // f43i: 4 -> MATCH (flag / mode / found each give it): the stack parameters are read from their slots
    unsigned short *result = 0;
    bool net = g_fe_5A3759;
    char *res;
    char *recA;
    char *recB = 0;
    if (net) {
        CB3GameMode *gm = g_game.current->mode;
        if (gm->V37() == 4 && (!NetAllPlayersFinished() || !((char *)g_game.current->mode)[0x73])) {
            recA = 0;
            res = 0;
        } else if (mode == 1) {
            int id = -1;
            for (int i = 0; i < g_netSession.m_numPlayers; i++)
                if (g_netSession.m_players[i])
                    id = *(int *)((char *)g_netSession.m_players[i] + 8);
            res = 0;
            recA = NetRecordOf(id);
        } else {
            res = (char *)&g_raceState.racerPool[mode] + 0x16D0;
            recA = 0;
            int id = -1;
            if (g_netSession.m_numPlayers == 2) {
                for (int i = 0; i < g_netSession.m_numPlayers; i++)
                    if (g_netSession.m_players[i])
                        id = *(int *)((char *)g_netSession.m_players[i] + 8);
                recB = NetRecordOf(id);
            }
        }
    } else {
        res = (char *)&g_raceState.racerPool[mode] + 0x16D0;
        recA = 0;
    }
    CFeFrontEnd *fe = (CFeFrontEnd *)&g_feFade;
    if (flag & 0xF) {
        STrackRecords *track = (STrackRecords *)&g_progress + FindTrackIndex(g_45B9B0);
        int kind;
        switch (flag) {
        case 1:
            if (res) {
                if (*(float *)(res + 0x3C) < FLT_MAX)
                    result = fe->AddTime(*(float *)(res + 0x3C));
                else
                    result = (unsigned short *)g_3EBDA0;
            } else if (recA) {
                if (*(float *)(recA + 0x20) < FLT_MAX)
                    result = fe->AddTime(*(float *)(recA + 0x20));
                else
                    result = (unsigned short *)g_3EBDA0;
            }
            kind = 0;
            break;
        case 2: {
            UTF16 *p = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x10;
            result = p;
            int v;
            if (res)
                v = *(int *)(res + 0x68);
            else if (recA)
                v = *(int *)(recA + 0x24);
            else {
                kind = 1;
                break;
            }
            if (v < 0) {
                *p = g_minusSign;
                v = -v;
                p++;
            }
            PostDigits(p, v, 0);
            kind = 1;
            break;
        }
        case 4:
            if (res) {
                UTF16 *buf = g_feFade.m_strings.m_next;
                g_feFade.m_strings.m_next += 0x10;
                result = buf;
                FormatDistance(buf, *(float *)(res + 0x64));
            }
            kind = 2;
            break;
        case 8:
            if (res) {
                UTF16 *buf = g_feFade.m_strings.m_next;
                g_feFade.m_strings.m_next += 0x10;
                result = buf;
                FormatDistance(buf, *(float *)(res + 0x5C));
            }
            kind = 3;
            break;
        default:
            return 0;
        }
        *found = RecordHeldBy(&track->tables[kind], mode);
    } else {
        SEventRecords *car = ((SRecords *)&g_progress)->events + FindVehicleIndex(g_44D678);
        switch (flag) {
        default:
            return 0;
        case 0x20: {
            if (mode)
                return 0;
            int extra;
            if (net) {
                if (!recB)
                    break;
                extra = *(int *)(recB + 0x40);
            } else
                extra = g_73E118;
            int money = *(int *)(res + 0x98) + extra;
            if (money == -1)
                break;
            result = fe->AddMoney(money);
            *found = HasResultFor(&car->results, 0);
            break;
        }
        case 0x10:
            if (res)
                result = fe->AddMoney(*(int *)(res + 0x98));
            else if (recA)
                result = fe->AddMoney(*(int *)(recA + 0x40));
            *found = RecordHeldBy(&car->times, mode);
            break;
        }
    }
    // One return for the track rows and the car rows: the 0x20 row's early exits leave *found alone and
    // reach it with result still null (0xE51BE reads the slot, f13d / f38e).
    return (CFeSpriteDef *)result;
}

// FUNCTION: 0x000e51f0
int FeTextIdForFlag(int flag)
{
    switch (flag) {
    case 2:
        return 0x35d;
    case 4:
        return 0x28e;
    case 8:
        return 0x28d;
    case 0x10:
        return 0x9c5;
    case 0x20:
        return 0x9c6;
    case 1:
        return 0x360;
    }
    return 0x360;
}

// FUNCTION: 0x000e5270 ?Func_E5270@CB3PostEventComponent@@QAEXXZ
// Adds a row for every flag bit (1..0x20) set in the front end request: type, text, sprite label and
// prompt sprite(s).
// (esc235: MATCH with plain bools + CONV_ALIGN_OBJ() and the `spr2 = 0; if (D4D) spr2 = ..; if (!spr2) {..}
// else E4990` arm order. The game's EBP frame with no `and esp` and a/b at the top of the frame is a deleted
// CVec2 (W class); the 8-aligned {b,a} pair struct gave the frame but put the pair below the spills (16), a
// double (CONV_ALIGN_NEED) or no aligned object gave an ESP frame (93).)
void CB3PostEventComponent::Func_E5270()
{
    CONV_ALIGN_OBJ();
    for (unsigned flag = 1; flag < 0x40; flag <<= 1) {
        if (!(g_frontEndRequest.m_recordRows & flag))
            continue;
        bool primaryFlag = false;
        bool secondaryFlag = false;
        CFeSpriteDef *primarySrc = FeFindRowSource(flag, 0, &primaryFlag);
        if (!primarySrc)
            continue;
        int textId = FeTextIdForFlag(flag);
        CFeSpriteDef *secondarySrc = 0;
        if (g_frontEndRequest.m_twoPlayers)
            secondarySrc = FeFindRowSource(flag, 1, &secondaryFlag);
        if (!secondarySrc) {
            int rowType;
            if (flag & 0x10)
                rowType = 1;
            else if (flag & 0x20)
                rowType = 2;
            else
                rowType = 3;
            int row = m_138;
            SetRowType(row, 0, rowType);
            FeRowSetText(this, row, 0, g_textBank->strings[textId], 0.0f, g_k3A7964);
            FeRowLabel(primarySrc, this, row, 1, 1.0f, krLabelPlace);
            FeRowPrompt(primaryFlag, row, this, 2, 1);
        } else {
            Func_E4990(4, m_138, textId, secondarySrc, primarySrc, secondaryFlag, primaryFlag);
        }
        m_138++;
    }
}

// FUNCTION: 0x000e5390
bool CB3PostEventComponent::Func_E5390()
{
    Func_E4A30();
    m_134 = 0;
    Func_E5270();
    Func_E4BD0(0, m_138, krScoreColumnX,krPlaceInset, krPulseRowOutAnchorX);
    return true;
}
void FeRowRefreshItem(int index, CB3PostEventComponent *widget);

// FUNCTION: 0x000e53e0 ?Func_E53E0@CB3PostEventComponent@@QAEXHHH@Z
// Fills the row item `row` for the racer `racer` shown in the slot `slot`: place in the series, caption, name
// and the three sprites; the local player's item is selected.
void CB3PostEventComponent::Func_E53E0(int row, int racer, int slot)
{
    SetRowType(row, 6, 3);
    const char *series = (const char *)&g_game.series;
    int numRacers = g_raceState.numRacers;
    int place;
    for (place = 0; place < numRacers; place++) {
        if (series[0x44 + place] == racer)
            goto found;
    }
    place = 0;
found:
    Raw<signed char>(0x1c0 + slot) = (signed char)place;
    Raw<int>(0x180 + slot * 4) = ((const int *)(series + 0x2c))[racer];
    Raw<int>(0x1a0 + slot * 4) = ((const int *)(series + 0x14))[racer];
    Func_E7A70(0.0f, slot);
    FeRowSetCaption(this, row, 0, slot);
    FeRowSetText(this, row, 1, (const unsigned short *)((char *)g_raceState.racers[racer] + 0x1984), 0.0f, krRacerNameX);
    FeRowLabel(m_140[slot], this, row, 3, 1.0f, -g_k3A7964);
    FeRowLabel(m_140[slot], this, row, 4, 1.0f, g_k3A7964);
    FeRowIcon(this, row, racer, 2, krRaceIconX);
    if (racer == 0) {
        Raw<signed char>(0x1fa) = (signed char)row;
        FeRowRefreshItem((signed char)row, this);
    }
}

// FUNCTION: 0x000e54f0
// Fills the row with one item per racer.
bool CB3PostEventComponent::Func_E54F0()
{
    Func_E4A30();
    int count = g_raceState.numRacers;
    m_134 = 1;
    m_1c8[0x35] = 1;
    for (int i = 0; i < count; i++) {
        Func_E53E0(m_138, *((signed char *)&g_game + 0x2e0ba + i), i);
        m_138++;
    }
    Func_E4BD0(0, m_138, g_k398CC0, g_k39697C,0.0f);
    return true;
}
// Link-only escape (p572, esc229 linkctx.py kind 2): the widget harnesses escape these. /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeFeWidgets[] = { &g_graphicsManager.m_font, (void *)&krLabelPlace, &g_fe_5A3759 };
bool Func_E6780(CB3PostEventComponent *w);      // 0xE6780 (this=EAX; include/frontend/screens_026.h)
bool Func_E59A0(CB3PostEventComponent *w);      // 0xE59A0 (this=EAX; include/frontend/screens_026.h)

// Per-item arrays inside the 0x140 sprite block (place +0x1c0 bytes, score +0x180 and +0x1a0 ints).
static inline unsigned char *RowByte(CB3PostEventComponent *w, int off) { return (unsigned char *)w + off; }
static inline int *RowInt(CB3PostEventComponent *w, int off) { return (int *)((char *)w + off); }

// esc607: 0xE5570 calls CNetSession::FindSlot 0xFE590 out of line (this=ESI, id=EDI) while 0xE59A0 expands it:
// a forwarding wrapper under inline_depth(0) keeps the call (esc548's form).
#pragma inline_depth(0)
static __forceinline SNetSlot *LobbyFindSlot(int id) { return g_netSession.FindSlot(id); }
#pragma inline_depth()

// esc679: the expanded form for 0xE59A0 (the whole-program link called the member there; the game
// expands it).
static __forceinline SNetSlot *LobbyFindSlotInline(int id)
{
    for (int j = 0; j < g_netSession.m_numSlots; j++) {
        if (id == g_netSession.m_slots[j].id)
            return &g_netSession.m_slots[j];
    }
    return 0;
}

// h10w: SetRowType 0xE3F20 expanded for the default bar (b = 4): the row's node, its bar and, for the types from 6
// up, the dimmed second bar.
static __forceinline void SetRowTypeSplit(CB3PostEventComponent *w, int index, int a, int b)
{
    int layer = w->m_layer + 1;
    CFeRowItem *item = &w->m_items[index];
    float scale = 1.0f;
    CGt2dFrame *parent = (CGt2dFrame *)w->m_12c;
    CGt2dFrame *n = FeAddChildRow(parent);
    // Equal arms (m15w): one more use of `parent`, no instruction; it then takes EDI and the row EDX (30 -> 0).
    if ((int)parent > 0)
        item->m_08 = (int)n;
    else
        item->m_08 = (int)n;
    FeResetRectRow((CFeSpriteDef *)item->m_08);
    w->m_1c8[index] = (signed char)a;
    w->m_1c8[8 + index] = (signed char)b;
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(item->m_08, layer);
    item->m_00 = spr;
    CVec2 sz(krRowFullWidth, krRowBarHeight);
    float k = 1.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f);
    float ky = k * 19.0f;
    float kx = k * 38.0f;
    float inv = 1.0f / sz.x;
    CVec2 *invSize = &spr->invSize;     // esc610 slot form (0xE3F20)
    invSize->x = kx * inv * sz.y;
    invSize->y = ky * inv * sz.y;
    spr->pos = CVec2(krBarEndX, 0.0f) - CVec2(scale, 0.5f) * sz;
    spr->size = sz;
    spr->colour = g_feFade.m_white;
    spr->draw = (PFN_FeSpriteDraw)DrawSplitBar;
    if (a >= 6) {
        CFeSpriteDef *second = g_feFade.m_texDict.Alloc(item->m_08, w->m_layer);
        item->m_04 = second;
        FeCopySprite(item->m_00, second);
        item->m_04->colour = kRowShadowColour;
        item->m_00->colour = kRowColour;
    }
}

// The racer's index in the race's finishing order (0 when he isn't in it).
static __forceinline int RacerPlace(int racer)
{
    int count = *((unsigned char *)&g_game + 0x2e183);
    for (int i = 0; i < count; i++)
        if (*((signed char *)&g_game + 0x2e170 + i) == racer)
            return i;
    return 0;
}

// j1x (115, no change): as a member function (this on the stack) 113; ~100 forms of the head (node, layer, anchor, invSize).
// h10w 202 -> 115: the head is SetRowType inlined (SetRowTypeSplit); the place search is an inlined function with
// its own returns; the mode pointer is read before the player test.
// l3x 115 -> 16: FeCopySprite 0xD3CB0 is `extern inline` (its COMDAT copy makes the callers treat it as clobber-all, so
// the anchor's 0.0 is not carried over it); member function (index addressing [slot+this]); the mode pointer read before
// the player pointer; the score stores written in both arms. Left: in the score arms the game copies score to EAX and
// keeps &g_playerScore[racer] in ECX (a store after the if gives that, but swaps the homes of row / parent: 30).
// FUNCTION: 0x000e5570 ?Func_E5570@CB3PostEventComponent@@QAGXHHH@Z (m15w 16 -> MATCH, 15 builds: one score store behind the if (30), then an equal-arm store on `(int)parent > 0` in the head. Older: m8w 16 unchanged, 21 forms: chained or copied score stores in the arm 16, the score cell by reference 53 / 57; on the 30 form (`shown = score` in the arm, one cell store after the if) 12 forms of the inlined head (parent local, item / type store order, equal arms) 30-115. w57d 209 (no change, only read): the 53 regalloc rows are one choice: the game loads row into EDX first (`mov edx,[ebp+0xc]`, lea ecx,[edx+edx*8]) and homes parent in EDI, ours homes row in EDI and parent in EDX, so every later `[ebx+edx]` / reload row differs; the head float registers (denominator xmm5 / sz.x xmm3 vs ours xmm3 / xmm5) follow; w49ad 214 -> 209: isRacer declared before `online` (the game stores [esp+0x16]=1 before [esp+0x17]=al), `lobbySlot` NOT initialised (the game never writes its slot on the p == NULL path: no `mov [esp+0x18],0`; it is only read when `online` and the player exists), textIdx as `int textIdx = racer; if (g_frontEndRequest.m_teams) textIdx += 0x242; else textIdx += 0x2f4;` (the game branches: add eax,0x242 / jmp / add eax,0x2f4; the ternary `racer + (f ? 0x242 : 0x2f4)` is the branch-free neg/sbb/and form); tried and worse: the anchor as an inline `CVec2(g_fe_571A14, 0.0f) - pivot * sz` (223) or declared after the invSize stores (230) (the game loads anchor.x only after the pivot*sz temp stores, but those forms move the other loads), item / layer / parent declaration orders (215 / 209, no gain), `CVec2 corner = pivot * sz` temp (209, no change); left: the game's callee-saved homes (parent EDI, row reloaded into EDX; ours row in EDI, parent in EDX), the head float schedule (denominator / sz.x / 30.0 registers xmm5/xmm3/xmm4 vs ours xmm3/xmm5/xmm4 plus an early anchor.x load) and the zero-register reuse (the game re-zeroes xmm0 / xmm2 before the two calls; ours keeps one xmm2). Before: esc613 235 -> 214: the
// invSize pointer stores after the pivot/anchor locals (the game stores invSize right before pos); esc607 370 -> 235: FindSlot 0xFE590 called out of line through LobbyFindSlot (inline_depth(0) wrapper) with the harness copy emitted by `extern inline` instead of a member-pointer pin: this=ESI/id=EDI as the game (the pin made it thiscall ECX + stack); esc567 378 -> 370: the driver no longer escapes &g_hudGridRight/&g_hudGridLeft (tools/escprune.py); esc367 404 -> 378: `one` = the literal 1.0f, not g_k3B168C[0]; esc260: 422 -> 404 with `const float one` for the six 1.0 stores (the game loads 1.0 once); esc202: 410 -> 380 with SetRowType's bar set-up form; convention (4 stack args, ret 0x10), frame 0x24 and call sequence match in shape; callee-saved homes differ: game w=EBX, item=ESI, parent=EDI with row reloaded from [ebp+0xc] (ours w=ESI, item=EDI, row=EBX), so the sprite float schedule shifts; tried: CONV_STACK on all four params (needed: else w arrives in ESI, ret 0xc), item declared after AddChild (worse), volatile row (worse); permuter candidate)
// Sets up the result row item `row` for racer `racer` (result slot `slot`): a centre node, a bar sprite of the
// default row width and a second (copied) sprite, the racer's place and score from the lobby (online) or the
// race (offline), then the caption, the name text, the label and the place/score figures.
void __stdcall CB3PostEventComponent::Func_E5570(int row, int slot, int racer)
{
    SetRowTypeSplit(this, row, 6, 4);
    bool isRacer = true;
    bool online = g_fe_5A3759;
    SNetSlot *lobbySlot;            // only read when `online` and the player exists
    if (online) {
        CB3GameMode *mode = g_game.current->mode;
        CNetPlayer *p = g_netSession.m_players[racer];
        int score;
        if (p) {
            int id = p->id;
            lobbySlot = LobbyFindSlot(id);
            if (lobbySlot) {
                score = lobbySlot->m_44;
                if (score < 0)
                    score = g_playerScore[racer];
            } else {
                score = g_playerScore[racer];
            }
            isRacer = false;
            RowByte(this, 0x1c0)[slot] = (unsigned char)Func_2B3B0(score, id);
        } else {
            score = mode->V58();
            RowByte(this, 0x1c0)[slot] = (unsigned char)Func_2B3B0(score, g_netSession.m_localPlayerId);
        }
        int shown = g_playerScore[racer];
        RowInt(this, 0x180)[slot] = shown;
        if (score == 0) {
            RowInt(this, 0x1a0)[slot] = shown;
        } else {
            shown = score;
            RowInt(this, 0x1a0)[slot] = score;
        }
        g_playerScore[racer] = shown;
    } else {
        RowByte(this, 0x1c0)[slot] = (unsigned char)RacerPlace(racer);
        int total = *(int *)((char *)&g_game + 0x2e148 + racer * 4);
        RowInt(this, 0x1a0)[slot] = total;
        RowInt(this, 0x180)[slot] = total - *(int *)((char *)&g_game + 0x2e128 + racer * 4);
    }
    Func_E7A70(0.0f, slot);
    FeRowSetCaption(this, row, 0, slot);
    int textIdx = racer;
    if (g_frontEndRequest.m_teams)
        textIdx += 0x242;
    else
        textIdx += 0x2f4;
    const UTF16 *text;
    if (online) {
        if (isRacer) {
            text = (const UTF16 *)((char *)&g_raceState.racerPool[0] + 0x1984);
        } else if (lobbySlot) {
            UTF16 *buf = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x10;
            text = buf;
            Utf8ToUnicode((const char *)lobbySlot + 4, buf, 0x10);
        } else {
            text = g_textBank->strings[0x256];
        }
    } else {
        text = g_textBank->strings[textIdx];
    }
    FeRowSetText(this, row, 1, text, 0.0f, krScoreInset);
    FeRowLabel(m_140[slot], this, row, 3, 1.0f, -g_k3A7964);
    int icon = racer;
    if (g_frontEndRequest.m_teams) {
        icon = racer * 2;
        FeRowIcon(this, row, icon, 4, krMedalIconX);
        icon++;
    }
    FeRowIcon(this, row, icon, 2, krRoadRageIconX);
}

// FUNCTION: 0x000e59a0 ?Func_E59A0@@YA_NPAVCB3PostEventComponent@@@Z
// Fills the row with one item per racer in the result order (the lobby's players for an online race,
// halved for a split view) and sets each one's place from the lobby's scores.
bool Func_E59A0(CB3PostEventComponent *component)
{
    component->Func_E4A30();
    bool isOnline = g_fe_5A3759;
    int playerCount = g_netSession.m_numPlayers;
    if (!isOnline)
        playerCount = *((unsigned char *)&g_game + 0x2e183);
    component->m_134 = 2;
    component->m_1c8[0x35] = 1;
    if (g_frontEndRequest.m_teams)
        playerCount /= 2;
    int i;
    if (isOnline) {
        for (i = 0; i < playerCount; i++) {
            component->Func_E5570(component->m_138, i, (signed char)g_playerOrder[i]);
            component->m_138++;
        }
    } else {
        for (i = 0; i < playerCount; i++) {
            component->Func_E5570(component->m_138, i, *((signed char *)&g_game + 0x2e178 + i));
            component->m_138++;
        }
    }
    if (isOnline) {
        CB3GameMode *mode = g_game.current->mode;
        for (i = 0; i < playerCount; i++) {
            CNetPlayer *player = g_netSession.m_players[i];
            int playerId;
            int sortKey;
            if (player) {
                playerId = player->id;
                SNetSlot *slot = LobbyFindSlotInline(playerId);
                if (slot) {
                    sortKey = slot->m_44;
                    if (sortKey < 0)
                        sortKey = g_playerScore[i];
                } else {
                    sortKey = g_playerScore[i];
                }
            } else {
                playerId = g_netSession.m_localPlayerId;
                sortKey = mode->V58();
            }
            g_playerOrder[Func_2B3B0(sortKey, playerId)] = (unsigned char)i;
        }
    }
    component->Func_E4BD0(0, component->m_138, g_k395BF0, g_k399654,0.0f);
    return true;
}

// FUNCTION: 0x000e5b10 ?Func_E5B10@CB3PostEventComponent@@QAEXHHHPAUCFeSpriteDef@@0@Z
// esc195: matched once FeRowSetLabel took spr in EBX (FeRowLabel wrapper, spr third) and the SetupFontText
// stand-in clobbers XMM3 like the game's (the 1.0 then lives in XMM4 across the two label calls).
void CB3PostEventComponent::Func_E5B10(int a, int index, int textIndex, CFeSpriteDef *spr, CFeSpriteDef *spr2)
{
    SetRowType(index, 1, a);
    FeRowSetText(this, index, 0, g_textBank->strings[textIndex], 0.0f, g_k3A7964);
    FeRowLabel(spr, this, index, 1, 1.0f, krLabelPlace);
    if (spr2)
        FeRowLabel(spr2, this, index, 2, 1.0f, -190.0f);
}
#define g_seriesTotalA IN_OBJECT(g_game, 0x2e0c0, int *)  // 0x004D5260 g_game+0x2E0C0 (Func_61FC0 adds the result's +0x4C)
#define g_seriesTotalB IN_OBJECT(g_game, 0x2e0c4, int *)  // 0x004D5264 g_game+0x2E0C4 (Func_61FC0 adds the result's +0x68)
#define g_739C60 IN_OBJECT(g_world, 0x12b260, char (*)[])  // 0x00739C60 the breaker state BreakerKind reads (EDX)

static inline CFeSpriteDef *RowText(int id) { return (CFeSpriteDef *)g_textBank->strings[id]; }

// esc44 form: BreakerKind called through a wrapper that holds no aligned object, so it keeps its third
// register parameter (state=EDX, as the game).
static __forceinline int RowBreakerKind(unsigned char a, unsigned char b)
{
    return BreakerKind(&g_breakerState, a, b);
}

// A signed count into a 0x10-character slice of the screen text heap.
static CFeSpriteDef *RowCount(int v, UTF16 sep)
{
    UTF16 *buf = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x10;
    UTF16 *p = buf;
    if (v < 0) {
        *p++ = g_minusSign;
        v = -v;
    }
    PostDigits(p, v, sep);
    return (CFeSpriteDef *)buf;
}

// FUNCTION: 0x000e5b90 ?FeFindRowSprite@@YGPAUCFeSpriteDef@@HPAVCB3PostEventComponent@@IH@Z (m13w 60 -> MATCH, 25 builds: case 0x40's
// `(mode == 0) * 0x27E0` in equal arms on itself takes one step out of the EAX / ECX / EDX rotation; case 0x100's !recB arm then has other
// registers than the arm below, so it can index the tag word like it without being merged. Older: k4x 68 -> 64: no `goto notext` / `goto fmt` any
// more: every no-value arm returns RowText(0x9CC) itself and case 8 has its own copy of case 0x200's tail (VC merges the
// copies, but only after they have advanced the EAX / ECX / EDX rotation: cases 0x10, 0x20 and 0x80 now have the game's
// registers). Left: the same rotation is one step off from case 0x40's !res arm on, and case 0x100's !recB arm; k2x 84 -> 68: recB cleared again in the
// offline arm gives recB EBP / id EBX as in the game; k1x 113 -> 84: the blocks and
// every branch are the game's now (fail block behind the success return, three return copies). Left: recB EBX / id EBP (game the
// other way round), the register rotation of the return copies, one mov in case 0x100's !recB arm; ~190 forms. h16w 165 -> 113: the net players through g_netSession, and in case 0x40 the `b == 0xFF` test and the !res arm each with a return of their own (`if (res) a = ..; else {..}`), only !recB / !recA share fail40; 560 builds. Left: case 0x100's !recB return is merged with the shared block (the game keeps a full copy), the homes of id and recB swapped, the slots of result and t; f43b 165 unchanged, 16 variants: two causes. (1) recB's zero / pointer lives in EBP and the two-player id in EBX in the game, the other way round in ours (regwebs: same webs, homes swapped; declaration order of recB / result / net, one function-scope id: no change). (2) The game keeps THREE full `return RowText(0x9CC)` copies (case 0x40's !res arm at 0xE5FA0, its fail block at 0xE5FFA laid out AFTER the kind return, case 0x100's !recB arm) and jumps to the shared notext block from cases 4 / 0x80 / 0x100's second test; ours puts the fail block at its last goto (in front of `a = res[0x94]`) and merges case 0x100's two tag stores. `if (!recA) goto fail40;` keeps the block there with the branch inverted (178); `goto notext` in the fail block and the !res arm scores 140 but removes the game's return copies (457 instructions for 473: further from the game's shape, not kept); goto notext everywhere 221. Before: draft from the disassembly, mvp_loop55; esc607 169 -> 165: BreakerKind called through the (unused until now) esc44 RowBreakerKind wrapper takes state=EDX as the game (was a, b in EAX/ECX and state on the stack); esc202: 1064 -> 1047, index now arrives in EAX (the `int t = index*2 + 0xEC` short index; the pointer form `(short *)w + 0xEC + index*2` put index in EDX) which fixed 0xE6200's call set-up; the body itself is not iterated)
// The value text of RACE RESULTS row `bit` for player `mode`: 1 points (+0x4C; series total in a series),
// 2 the place name, 4 a time (+0x0C), 8 takedowns (+0x68; series total), 0x10/0x20/0x80 money (+0x84/+0x90/
// +0x98), 0x40 the breaker kind's name, 0x100 the race money plus the extra, 0x200 a count (+0x88). The row's
// tag word (w's shorts at 0xEC + index*2 + mode) starts at 0x400 and becomes `bit` when the row has no value;
// the text is then 0x9CC. Online the values come from the net result records.
CFeSpriteDef * __stdcall FeFindRowSprite(int index, CB3PostEventComponent *w, unsigned bit, int mode)
{
    CONV_STACK(w);
    CONV_STACK(bit);
    CONV_STACK(mode);
    CFeSpriteDef *result = 0;
    char *recB = 0;
    bool net = g_fe_5A3759;
    int t = index * 2 + 0xEC;
    unsigned short *tag = (unsigned short *)w + (t + mode);
    *tag = 0x400;
    char *res;
    char *recA;
    UTF16 *buf;
    int v;
    if (net) {
        CB3GameMode *gm = g_game.current->mode;
        if (gm->V37() == 4 && (!NetAllPlayersFinished() || !((char *)g_game.current->mode)[0x73])) {
            recA = 0;
            res = 0;
        } else if (mode == 1) {
            int id = -1;
            for (int i = 0; i < g_netSession.m_numPlayers; i++)
                if (g_netSession.m_players[i])
                    id = *(int *)((char *)g_netSession.m_players[i] + 8);
            res = 0;
            recA = NetRecordOf(id);
        } else {
            res = (char *)&g_raceState.racerPool[mode] + 0x16D0;
            recA = 0;
            int id = -1;
            if (g_netSession.m_numPlayers == 2) {
                for (int i = 0; i < g_netSession.m_numPlayers; i++)
                    if (g_netSession.m_players[i])
                        id = *(int *)((char *)g_netSession.m_players[i] + 8);
                recB = NetRecordOf(id);
            }
        }
    } else {
        res = (char *)&g_raceState.racerPool[mode] + 0x16D0;
        recA = 0;
        recB = 0;                       // k2x: cleared again here (homes of recB and id: 84 -> 68)
    }
    CFeFrontEnd *fe = (CFeFrontEnd *)&g_feFade;
    switch (bit) {
    case 0x01: {
        v = 0;
        buf = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        result = (CFeSpriteDef *)buf;
        if (g_frontEndRequest.m_grandPrix)
            v = g_seriesTotalA;
        else if (res)
            v = *(int *)(res + 0x4C);
        else if (recA)
            v = *(int *)(recA + 0x40);
        UTF16 *p = buf;
        if (v < 0) {
            *p = g_minusSign;
            v = -v;
            p++;
        }
        PostDigits(p, v, g_thousandSep);
        break;
    }
    case 0x02:
        return RowText(0x24A + *(short *)res);
    case 0x04:
        if (res)
            result = (CFeSpriteDef *)fe->AddTime(*(float *)(res + 0xC));
        else if (recA)
            result = (CFeSpriteDef *)fe->AddTime(*(float *)(recA + 0x1C));
        else {
            *tag = (unsigned short)bit;
            return RowText(0x9CC);
        }
        break;
    case 0x08:
        v = 0;
        buf = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        result = (CFeSpriteDef *)buf;
        if (g_frontEndRequest.m_grandPrix)
            v = g_seriesTotalB;
        else if (res)
            v = *(int *)(res + 0x68);
        else if (recA)
            v = *(int *)(recA + 0x24);
        {                               // k4x: a copy of case 0x200's tail; VC merges the two
            UTF16 *p = buf;
            if (v < 0) {
                *p = g_minusSign;
                v = -v;
                p++;
            }
            PostDigits(p, v, 0);
        }
        break;
    case 0x10:
        if (res)
            result = (CFeSpriteDef *)fe->AddMoney(*(int *)(res + 0x84));
        else if (recA)
            result = (CFeSpriteDef *)fe->AddMoney(*(int *)(recA + 0x2C));
        else {
            *tag = (unsigned short)bit;
            return RowText(0x9CC);
        }
        break;
    case 0x20:
        if (res)
            result = (CFeSpriteDef *)fe->AddMoney(*(int *)(res + 0x90));
        else if (recA)
            result = (CFeSpriteDef *)fe->AddMoney(*(int *)(recA + 0x38));
        else {
            *tag = (unsigned short)bit;
            return RowText(0x9CC);
        }
        break;
    case 0x40: {
        unsigned char b = 0;
        if (g_frontEndRequest.m_teams) {
            if (net) {
                if (mode == 0) {
                    if (recB)
                        b = (unsigned char)recB[0x3C];
                    else
                        goto fail40;
                } else
                    b = *(unsigned char *)(g_739C60 + 0x1CD4);
            } else
            {
                // matching (m13w): both arms are the same offset; written so, the value does not advance the compiler's
                // EAX / ECX / EDX rotation, and every register from the !res arm below on is the game's
                int offset = (mode == 0) * 0x27E0;
                b = *((unsigned char *)g_739C60 + 0x1CD4 + (offset ? offset : offset));
            }
        }
        // k1x: the whole success path inside the test puts the shared fail block behind its return, as in the game
        if (b != 0xFF) {
            unsigned char a;
            if (net) {
                if (mode == 0) {
                    if (res)
                        a = (unsigned char)res[0x94];
                    else {
                        ((unsigned short *)w)[t + mode] = (unsigned short)bit;      // indexed in the game, not through tag
                        return RowText(0x9CC);
                    }
                } else if (recA)
                    a = (unsigned char)recA[0x3C];
                else
                    goto fail40;
            } else
                a = (unsigned char)res[0x94];
            return RowText(FeTextIdForType(RowBreakerKind(a, b)));
        }
    fail40:
        *tag = (unsigned short)bit;
        return RowText(0x9CC);
    }
    case 0x80:
        if (res)
            result = (CFeSpriteDef *)fe->AddMoney(*(int *)(res + 0x98));
        else if (recA)
            result = (CFeSpriteDef *)fe->AddMoney(*(int *)(recA + 0x40));
        else {
            *tag = (unsigned short)bit;
            return RowText(0x9CC);
        }
        break;
    case 0x100: {
        if (mode != 0)
            return 0;
        int extra;
        if (net) {
            if (!recB) {
                ((unsigned short *)w)[t + mode] = (unsigned short)bit;
                return RowText(0x9CC);
            }
            if (!((char *)g_game.current->mode)[0x72]) {
                ((unsigned short *)w)[t + mode] = (unsigned short)bit;
                return RowText(0x9CC);
            }
            extra = *(int *)(recB + 0x40);
        } else
            extra = g_73E118;
        int money = *(int *)(res + 0x98) + extra;
        result = (CFeSpriteDef *)fe->AddMoney(money);
        break;
    }
    case 0x200: {
        buf = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        result = (CFeSpriteDef *)buf;
        if (res)
            v = *(int *)(res + 0x88);
        else if (recA)
            v = *(int *)(recA + 0x30);
        else {
            ((unsigned short *)w)[t + mode] = (unsigned short)bit;
            return RowText(0x9CC);
        }
        UTF16 *p = buf;
        if (v < 0) {
            *p = g_minusSign;
            v = -v;
            p++;
        }
        PostDigits(p, v, 0);
        break;
    }
    }
    return result;
}

// esc196: the same wrapper for E7640 (an aligned body) -> Func_E6CB0 (index=EDX in the game).
static __forceinline void FeRowCarItem(CB3PostEventComponent *w, int a, int b, int index, int type, int textIndex)
{
    w->Func_E6CB0(a, b, index, type, textIndex);
}

// FUNCTION: 0x000e6160 ?FeTextIdForBit@@YAHI@Z
// The text id of a one-bit flag.
int FeTextIdForBit(unsigned bit)
{
    switch (bit) {
    default:
        return 0x35e;
    case 2:
        return 0x9c2;
    case 4:
        return 0x362;
    case 8:
        return 0x35d;
    case 0x10:
        return 0x9c3;
    case 0x20:
        return 0x9c4;
    case 0x40:
        return 0x363;
    case 0x80:
        return 0x9c5;
    case 0x100:
        return 0x9c6;
    case 0x200:
        return 0x366;
    case 1:             // its own arm (same body as default): table entry 0 -> range 1..16 (esc22)
        return 0x35e;
    }
}


// FUNCTION: 0x000e6200 ?Func_E6200@CB3PostEventComponent@@QAEXXZ (i4x 14 -> MATCH: the row type set by an if / else into a local. History: esc202: 88 -> 14: FeFindRowSprite now takes index in EAX (its body keeps `index*2 + 0xEC` as an int), FeRowSetNames declared (w, a, index) (R9: both sites set EBX, EAX, ECX), and `spr2 = 0; if (D4D) spr2 = ..; if (!spr2) {..} else E5B10` gives the game's arm order (the `||`/`&&` short-circuit, nested-if, goto and do-while forms all keep the E5B10 arm inline, 80); left: after SetRowType/FeRowSetText the game takes EAX first for the bank chain and g_fe_571A54 (ours ECX, EDX, EAX); esc195: 124 -> 88 with the FeRowNames/FeRowLabel wrappers (FeRowSetNames index now EBX, the label set-up is the game's); left: the FeFindRowSprite 0xE5B90 stand-in index ECX vs EAX and the spr2 branch layout (game `jne` to the E5B10 tail placed last); earlier: body/flow written from the disassembly; callees differ: 0xE79A0 index must be EBX (ours pushed, NONMATCHING FeRowSetNames), 0xE4340 spr=EBX (NONMATCHING FeRowSetLabel), and the 0xE5B90 stand-in takes index in ECX not EAX (tried __stdcall free fn, return from a global, index*2+0xec first use); 4 attempts)
// f38e (14, nothing moved; 24 variants, build/agent_f38e/e6200*.py): ours is exactly one scratch turn ahead from the
// bank chain on (game EAX, ECX, EDX then EAX for g_fe_571A54; ours ECX, EDX, EAX then ECX), every row before it
// equal: the game's IL has one short-lived value fewer (or two more) in front. Not it: a named type / text / offset
// / strings / flag local, the type computed before `index`, `(c ? 3 : 0) + 1`, `c != 0 ? 4 : 1`, `!c ? 1 : 4`,
// (bool) cast (all 14); spr2 through a RowSecondSprite inline, a ternary or if / else initialiser (14); `||` / `&&`
// / positive-test arm orders 80; `(c != 0) * 3 + 1` 32; an if-assigned type 28; SetRowType(m_138, ..) before the
// index local 23.
// The row-adding pass for the second front-end request word: a names row first when the session
// has two players, then a row per set bit (type, text, sprite label, or the two-sprite variant).
void CB3PostEventComponent::Func_E6200()
{
    if (g_frontEndRequest.m_twoPlayers || g_frontEndRequest.m_crashParty) {
        FeRowNames(4, this, m_138);
        m_138++;
    }
    for (unsigned bit = 1; bit < 0x400; bit <<= 1) {
        if (!(g_frontEndRequest.m_statRows & bit))
            continue;
        CFeSpriteDef *spr = FeFindRowSprite(m_138, this, bit, 0);
        if (!spr)
            continue;
        int textId = FeTextIdForBit(bit);
        CFeSpriteDef *spr2 = 0;
        if (g_frontEndRequest.m_twoPlayers)
            spr2 = FeFindRowSprite(m_138, this, bit, 1);
        if (!spr2) {
            int index = m_138;
            int type;                   // i4x: an if / else, not `? :` in the call: the scratch rotation below follows it
            if (g_frontEndRequest.m_crashParty)
                type = 4;
            else
                type = 1;
            SetRowType(index, 1, type);
            FeRowSetText(this, index, 0, g_textBank->strings[textId], 0.0f, 30.0f);
            FeRowLabel(spr, this, index, 1, 1.0f, krLabelPlace);
        } else
            Func_E5B10(4, m_138, textId, spr2, spr);
        m_138++;
    }
}

// esc682 (esc568 wrapper; tools/hubscan.py depth-2 culprit of WStrFormat 0x1B2FF0's EBX): the aligned Func_E6320
// called FormatInt 0x589E0 directly.
static __forceinline void TallyCountText(const int *count, UTF16 *buf, const UTF16 *fmt)
{
    FormatInt(count, buf, fmt);
}

// h1j: the split bar's set-up as one helper. 0xE6320's second block ends with the bar's own colour copied onto
// itself (`movaps xmm0,[eax+0x10]; movaps [eax+0x10],xmm0`), so the colour is a reference parameter.
static __forceinline void SetSplitBar(CFeSpriteDef *spr, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size,
                                      const CVec4 &colour)
{
    float k = 1.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f);
    float ky = k * 19.0f;
    float kx = k * 38.0f;
    float inv = 1.0f / size.x;
    CVec2 *invSize = &spr->invSize;
    invSize->x = (kx * inv) * size.y;   // the parentheses give the game's multiply order
    invSize->y = (ky * inv) * size.y;
    spr->pos = anchor - pivot * size;
    spr->size = size;
    spr->colour = colour;
    spr->draw = (PFN_FeSpriteDraw)DrawSplitBar;
}

// FUNCTION: 0x000e6320 ?Func_E6320@CB3PostEventComponent@@QAEXHHHH@Z (h8w MATCH: 52 -> 8 with the real SetPromptText in the driver, 8 -> 0 with the last block's accesses through the item; h6w 81 -> 52 with 0xE68F0's driver change. Before: h1j 160 -> 81: both bar blocks are one inlined SetSplitBar(spr, anchor, pivot, size, colour); the second block matches but for one load; left: the first block's 1.0 is XMM1 in the game (ours XMM0, FeAddChildRowK / literal / `one` forms the same), it loads the centre g_fe_571A14 late and stores invSize.y before the position temporaries. Before: w50e 160 (no change, insns 218 game / 220 ours): the first block is SetRowType's body with type 3, kind 4 (m_1c8 = 3 / 4, width g_fe_5719C8) but is NOT an inlined SetRowType: a forceinline SetRowType body expanded here (SetRowType itself stayed MATCH) hoists the centre `g_fe_571A14` to entry (`movss xmm4,[..]` before the pushes) where the game loads it after the sprite maths, 178; `float scale = one` as in SetRowType and `one` declared before item/layer: no change; left: `one` is XMM0 here and XMM1 in the game (zero XMM2, width XMM3, 30.0 XMM4, the grid divisor XMM5; ours width XMM4 / 30.0 XMM3), the game computes inv = one/width AFTER k and loads 0.5 between (ours inv first, 169 -> 160 w49al), the wrap block's sums (xmm numbering and the sz2/anchor2 stack slots); esc567 182 -> 169: the driver no longer escapes &g_hudGridRight/&g_hudGridLeft (tools/escprune.py); esc367 221 -> 182: `one` is the literal 1.0f again, not the opaque g_k3B168C[0] that esc240/esc242's ddc body brought in (scorebisect: 182 -> 262 at e92ec5c5); the 38.0f literal is neutral; was 262 after esc240's g_k3B168C[] change: esc255 `one` local for the first bar block; esc202: 251 -> 182 with SetRowType's bar set-up form in both bar blocks (the wrap block: sz2/anchor2 CVec2s first, label->pos.x - 30.0f literal); left: the 1.0 hoist lands in XMM0 (game XMM1) from the AddChild stores on, which renumbers the rest; prologue, AddChild inline, Alloc, SetPromptText call and convention match; XMM numbering and the sprite maths schedule differ like SetRowType 0xE3F20 (game hoists 1.0 into XMM1, 0 into XMM2, width XMM3, 30.0 XMM4 at entry; ours XMM0/XMM1) and our frame is 0x10 bigger (sub esp,0x34 vs 0x24); tried: item before layer (fixed prologue order), whole-vector copies of the bar pos/size before the wrap maths, plain per-field reads)
// Adds a tally row (this=EAX, index=EDX): a centre node and a bar sprite of the default row width,
// then the text (a plain string for a count of 1, else textB with the count formatted in) centred
// at x=320 in a text sprite, and the bar resized to wrap that text (60 wider, 30 left of it).
void CB3PostEventComponent::Func_E6320(int index, int textA, int textB, int count)
{
    CFeRowItem *item = &m_items[index];
    int layer = m_layer + 1;
    item->m_08 = (int)FeAddChildRow((CGt2dFrame *)m_12c);
    FeResetRectRow((CFeSpriteDef *)item->m_08);
    m_1c8[index] = 3;
    m_1c8[8 + index] = 4;
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(item->m_08, layer);
    item->m_00 = spr;
    SetSplitBar(spr, CVec2(krBarEndX, 0.0f), CVec2(1.0f, 0.5f), CVec2(krRowFullWidth, krRowBarHeight), g_feFade.m_white);
    const UTF16 *text;
    if (count == 1) {
        text = g_textBank->strings[textA];
    } else {
        UTF16 *buf = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x40;
        TallyCountText(&count, buf, g_textBank->strings[textB]);
        text = buf;
    }
    CFeSpriteDef *label = g_feFade.m_texDict.Alloc(item->m_08, m_layer + 2);
    item->m_10[0] = label;
    CVec2 labelPivot(0.5f, 0.5f);
    CVec2 labelPos(320.0f, 0.0f);
    ((CHudSprite *)label)->SetPromptText(g_graphicsManager.m_font, &labelPos, &labelPivot, &g_feFade.m_white, 1, 1, 0, krEndTextSize, text, 0, FLT_MAX);
    // The bar grows to the label's width plus 30 on each side; row y and height stay. (h8w 8 -> MATCH: every access
    // through the item, no sprite / label locals.)
    CVec2 pos = item->m_00->pos;
    CVec2 size = item->m_00->size;
    pos.x = item->m_10[0]->pos.x - krRowBarHeight;
    size.x = item->m_10[0]->size.x + krPromptInset;
    SetSplitBar(item->m_00, pos, CVec2(0.0f, 0.0f), size, item->m_00->colour);
}

// The tally counts (bytes, g_frontEndRequest+0x35C..0x363 = 0x463FD4..) and the counts already shown
// (ints, +0x368..0x384 = 0x463FE0..).
static inline int TallyCount(int i) { return g_frontEndRequest.m_count[i]; }
static inline int TallyUsed(int i) { return g_frontEndRequest.m_used[i]; }
// FUNCTION: 0x000e66b0 ?Func_E66B0@CB3PostEventComponent@@QAEXXZ
// (esc257 MATCH: the third sum as one `n += count - used` statement per list, skipping 3; esc290: written
// 0 up to 5 so the code reads 5 down to 0 like the game; 5-first source reads the lists in reverse order, which
// the address-masking harness still called a MATCH)
// Adds a row for each non-zero tally count (this=ESI).
void CB3PostEventComponent::Func_E66B0()
{
    int n = TallyCount(7) - TallyUsed(7);
    if (n > 0) {
        Func_E6320(m_138, 0x9BC, 0x9BD, n);
        m_138++;
    }
    n = g_frontEndRequest.m_numNewEvents;
    if (n > 0) {
        Func_E6320(m_138, 0x9BE, 0x9BF, n);
        m_138++;
    }
    n = TallyCount(0) - TallyUsed(0);
    n += TallyCount(1) - TallyUsed(1);
    n += TallyCount(2) - TallyUsed(2);
    n += TallyCount(4) - TallyUsed(4);
    n += TallyCount(5) - TallyUsed(5);
    if (n > 0) {
        Func_E6320(m_138, 0x9C0, 0x9C1, n);
        m_138++;
    }
}

// FUNCTION: 0x000e6780 ?Func_E6780@@YA_NPAVCB3PostEventComponent@@@Z
// Starts the results row: the tally rows (or the request's rows), laid out in columns, with the
// last row's sprite moved under its predecessor.
bool Func_E6780(CB3PostEventComponent *comp)
{
    comp->Func_E4A30();
    float colX = krPulseRowOutAnchorX;
    int firstRow = comp->m_138;
    comp->m_134 = 3;
    bool stackLastRow;
    if (g_frontEndRequest.m_twoPlayers) {
        comp->Func_E6200();
        comp->Func_E4BD0(firstRow, comp->m_138, krFirstRowsY, krFirstRowsPitch, colX);
        firstRow = comp->m_138;
        comp->Func_E5270();
        comp->Func_E4BD0(firstRow, comp->m_138, g_k38875C,krTotalRowY, colX);
        stackLastRow = g_frontEndRequest.m_crashEvent;
    } else {
        comp->Func_E66B0();
        comp->Func_E4CF0(firstRow, comp->m_138, krScoreRowsY, krScoreRowsPitch, colX);
        firstRow = comp->m_138;
        if (g_frontEndRequest.m_recordRows & 0x10)
            comp->Func_E5270();
        comp->Func_E6200();
        comp->Func_E4BD0(firstRow, comp->m_138, krRowEndIndent, g_k39697C, colX);
        stackLastRow = g_frontEndRequest.m_crashParty;
    }
    if (stackLastRow && comp->m_138 > 1) {
        comp->Func_E4BD0(0, comp->m_138 - 1, krFirstRowsY, krFirstRowsPitch, colX);
        int rowCount = comp->m_138;
        CFeSpriteDef *prevSprite = (CFeSpriteDef *)comp->m_items[rowCount - 2].m_08;
        CFeSpriteDef *lastSprite = (CFeSpriteDef *)comp->m_items[rowCount - 1].m_08;
        lastSprite->pos = CVec2(colX, prevSprite->pos.y + krTotalRowGap);
    }
    return true;
}

// esc196: the same wrapper for the aligned E6CB0/E68F0 bodies -> Func_E46D0 (this copied to EBX in the game).
static __forceinline void FeRowPromptText(CB3PostEventComponent *w, int index, float v, int a, int b)
{
    w->Func_E46D0(index, v, a, b);
}

// FUNCTION: 0x000e68f0 ?Func_E68F0@CB3PostEventComponent@@QAEXHMM@Z (h8w MATCH: the driver links the real SetPromptText and MeasurePromptText; h6w 45 -> 6, 0 in the whole-program link (h4 snapshot): the driver escaped g_fe_571A14 / g_fe_5719C8, which the game reads once. Left in the harness only: one load of g_fe_571A14 two instructions early; ~50 driver forms tried. Before: h1j 75 -> 45: the bar position is one CVec2 expression after the invSize stores, and the text cursor is set after the count is read; left: the width / 30.0 loads, the item->m_00 store and the invSize stores come later in the game; tried: statement-order grids 45-96, the SetSplitBar helper 48-49. esc613 82 -> 75: the invSize
// pointer stores after the pivot/anchor locals; kx before ky, plain invSize stores 82; a pos temp before invSize 98;
// item->m_00 later 82 (slot 75); esc567 90 -> 82: the driver no longer escapes &g_hudGridRight/&g_hudGridLeft (tools/escprune.py); esc507 120 -> 103: g_fe_571A14 read at the
// anchor, not into a `centre` local at the top (ours hoisted it into XMM3 across the calls; the game loads it at 0xE6A33);
// left: item->m_00 store and the invSize stores scheduled later in the game (moving them in source: 112, 136); esc367 145 -> 120: FeAddChildRow's six stores are literal 1.0f, not the opaque g_k3B168C[0]; esc202: 166 -> 130 with SetRowType's new bar set-up form (sz first, literal 30, ky/kx, CVec2 operators); structure/stores/branches right (SetRowType(n,4,4) inlined + two signed-figure labels); the float constants are scheduled differently (game hoists 30.0/0.5/1.0 into XMM4/XMM1/XMM3 early, same unsolved SetRowType 0xE3F20 issue); IntToWStr stand-in dst goes to the stack here (aligned caller) not EAX, and FeRowSetLabel 0xE4340 (NONMATCHING callee) takes its string on the stack; tried: one attempt only, SetRowType body open-coded; esc347: esc242's imported body dropped the 38/19 factors of invSize (behaviour bug, fixed); 130 was measured with the old pushed-dst IntToWStr stand-in, the faithful dst=EAX one (esc242) gives 145 with this form (ddc's head + factors 152))
// Adds the two-figure row at `n`: SetRowType(n, 4, 4) inlined (a centre node and a bar of the kind-4
// width), then the two signed figures TeamCrashTally().m_numbers[1] and [0] as labels at offsets `b` and `a`.
void CB3PostEventComponent::Func_E68F0(int n, float b, float a)
{
    int layer = m_layer + 1;
    CFeRowItem *item = &m_items[n];
    float scale = 1.0f;
    CGt2dFrame *node = FeAddChildRow((CGt2dFrame *)m_12c);
    item->m_08 = (int)node;
    FeResetRectRow((CFeSpriteDef *)item->m_08);
    m_1c8[n] = 4;
    m_1c8[8 + n] = 4;
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(item->m_08, layer);
    item->m_00 = spr;
    CVec2 sz(krRowFullWidth, krPromptIndent);      // esc202: SetRowType's bar set-up form (0xE3F20)
    float k = 1.0f / ((g_hudGridRight - g_hudGridLeft) * 32.0f);
    // esc347: the game multiplies by 38 (0x399654) and 19 (0x3A5594) here (0xE6A09/0xE6A11); esc242's
    // imported body had dropped both factors (behaviour bug)
    float ky = k * 19.0f;
    float kx = k * 38.0f;
    float inv = 1.0f / sz.x;
    CVec2 *invSize = &spr->invSize;     // esc610 slot form (0xE3F20)
    invSize->x = kx * inv * sz.y;
    invSize->y = ky * inv * sz.y;
    spr->pos = CVec2(krBarEndX, 0.0f) - CVec2(scale, 0.5f) * sz;     // h1j: as temporaries (75 -> 71)
    spr->size = sz;
    spr->colour = g_feFade.m_white;
    spr->draw = (PFN_FeSpriteDraw)DrawSplitBar;
    FeRowPromptText(this, n, 0.0f, 0, 0x9cd);
    {
        UTF16 *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        int v = TeamCrashTally().m_numbers[1];
        UTF16 *dst = text;              // h1j: after the count is read, and v negated first (71 -> 45)
        if (v < 0) {
            v = -v;
            *dst++ = g_minusSign;
        }
        PostDigits(dst, v, 0);
        FeRowLabel((CFeSpriteDef *)text, this, n, 1, 0.5f, b);
    }
    {
        UTF16 *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        int v = TeamCrashTally().m_numbers[0];
        UTF16 *dst = text;
        if (v < 0) {
            v = -v;
            *dst++ = g_minusSign;
        }
        PostDigits(dst, v, 0);
        FeRowLabel((CFeSpriteDef *) text, this, n, 2, 0.5f, a);
    }
}

static inline float FeRightEdge(const CFeSpriteDef *s) { return s->size.x + s->pos.x; }

// FUNCTION: 0x000e6b70 ?Func_E6B70@@YA_NPAVCB3PostEventComponent@@@Z
// Starts the results row view: sets up the next entry (state 4), then lays the entry out between its
// first two sprites and the fixed column at 180.
bool Func_E6B70(CB3PostEventComponent *w)
{
    w->Func_E4A30();
    int row = w->m_138;
    w->m_134 = 4;
    FeRowNames(4, w, row);
    int n = ++w->m_138;
    // matching: the second sprite is read through a pointer local (w->m_items[row].m_10[1] written
    // out at each use: 33, the scheduler orders the float set-up differently)
    CFeSpriteDef *s1 = w->m_items[row].m_10[1];
    w->Func_E68F0(n, s1->size.x * 0.5f + s1->pos.x - (w->m_items[row].m_00->size.x + w->m_items[row].m_00->pos.x),
                  w->m_items[row].m_10[0]->size.x * 0.5f + w->m_items[row].m_10[0]->pos.x - FeRightEdge(w->m_items[row].m_00));
    int end = ++w->m_138;
    w->Func_E4BD0(0, end, krSummaryRowsY, krSummaryRowsPitch, krPulseRowOutAnchorX);
    return true;
}

// FUNCTION: 0x000e6c40 ?Func_E6C40@CB3PostEventComponent@@QAEXHHPAUCFeSpriteDef@@H@Z
// esc195: spr (EBX, forwarded) arrives direct once E6CB0 calls this through FeRowSetup and the driver no longer
// calls it from its aligned CallerA/AlignedHelper frames (the game's only caller is E6CB0).
void CB3PostEventComponent::Func_E6C40(int type, int index, CFeSpriteDef *spr, int textIndex)
{
    int a;
    switch (type) {
    case 9:
        a = 0;
        break;
    case 10:
    case 11:
        a = 4;
        break;
    default:
        a = 2;
        break;
    }
    SetRowType(index, type, a);
    FeRowSetText(this, index, 0, g_textBank->strings[textIndex], 0.0f, g_k3A7964);
    FeRowLabel(spr, this, index, 1, 1.0f, krLabelPlace);
}

extern CVec4 g_fe_4A3490;               // 0x004A3490

// esc195 (esc44 form): Func_E6CB0's body holds CVec4 copies (`and esp,-16`), and a direct call from it into
// Func_E6C40 re-homes the EBX string param of E6C40 and FeRowSetLabel 0xE4340 on the stack (the pre-inlining
// direct caller decides). Calling through this wrapper, which holds no aligned object, keeps spr=EBX.
static __forceinline void FeRowSetup(CB3PostEventComponent *w, int type, int index, CFeSpriteDef *spr, int textIndex)
{
    w->Func_E6C40(type, index, spr, textIndex);
}

// FUNCTION: 0x000e6cb0
// (esc195 FeRowSetup wrapper: 31 -> 12; esc196: driver call moved from the AlignedHelper chain to HarnessEntry
// (index EDX, ret 8: 12 -> 5; the FeRowCarItem wrapper in E7640 alone did not do it), then the SetPromptText
// stand-in reads pos/pivot/colour so Func_E46D0 keeps v in XMM2 (the `xorps xmm2`): MATCH)
// Sets item `index` of the row up: a/b stored per item, then type and text; a type-0xB item gets
// two extra sprites and its two sprites 3 and 4 coloured.
void CB3PostEventComponent::Func_E6CB0(int a, int b, int index, int type, int textIndex)
{
    m_140[index + 0x10] = (CFeSpriteDef *)a;       // +0x180
    m_140[index + 0x18] = (CFeSpriteDef *)b;       // +0x1A0
    Func_E7A70(0.0f, index);
    FeRowSetup(this, type, index, m_140[index], textIndex);
    if (type == 0xb) {
        Func_E44D0(index, 3, 1);
        FeRowPromptText(this, index, 0.0f, 4, 0xbf5);
        CFeRowItem *item = &m_items[index];
        item->m_10[3]->colour = g_fe_4A3490;
        item->m_10[4]->colour = g_fe_4A3490;
    }
}
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = FeBlockTake(&parent->kids);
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

// CGt2dFrame::AddChild (0x1C1530) inlined with its own store order (pos, parent, size, colour).
static __forceinline CGt2dFrame *FeAddChildInlineOwn(CGt2dFrame *parent)
{
    CFeBlockList *kids = &parent->kids;
    CFeBlock *block = kids->heap->freeList;
    if (block) {
        kids->heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = kids->used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        kids->used = block;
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

// Moves a sprite under the item's centre node: its position becomes relative to it.
static __forceinline void FeRowReparent(CFeRowItem *item, CFeSpriteDef *s)
{
    CFeSpriteDef *n = item->m_0C;
    if (s) {
        s->pos = s->pos - n->pos;
        *(CFeSpriteDef **)s->m_38 = n;
    }
}

// FUNCTION: 0x000e6d40 ?FeRowRefreshItem@@YAXHPAVCB3PostEventComponent@@@Z
// Gives item `index` a centre node (at the middle of its first sprite) under its parent and makes
// the item's seven sprites its children.
void FeRowRefreshItem(int index, CB3PostEventComponent *widget)
{
    CFeRowItem *item = &widget->m_items[index];
    CFeSpriteDef *sprite = item->m_00;
    CVec2 anchor(sprite->size.x * 0.5f + sprite->pos.x, 0.0f);
    {
        CGt2dFrame *added = FeAddChildInlineOwn((CGt2dFrame *)item->m_08);
        CGt2dFrame *centre = added;     // the copy is needed: without it the parent store moves after the pos stores
        item->m_0C = (CFeSpriteDef *)centre;
        centre->pos = anchor;
    }
    FeRowReparent(item, item->m_04);
    FeRowReparent(item, item->m_00);
    FeRowReparent(item, item->m_10[0]);
    FeRowReparent(item, item->m_10[1]);
    FeRowReparent(item, item->m_10[2]);
    FeRowReparent(item, item->m_10[3]);
    sprite = item->m_0C;   // `sprite` reused for the centre node: a second local changes the store order above
    CFeSpriteDef *child4 = item->m_10[4];
    if (child4) {
        child4->pos = child4->pos - sprite->pos;
        *(CFeSpriteDef **)child4->m_38 = sprite;
    }
}

// Values the summary rows use (g2: from the game's initialisers 0x2B0DB0-0x2B0E10, 0x2B0ED0, 0x2B0F30).
float g_feRowFadeA[2];                  // 0x004688A4 fade descriptor a row sprite points at (+0x2C) while it fades
float g_feRowFadeB[2];                  // 0x004688AC

// One value row of the summary: value, start 0, the value text (E7A70 formats it into m_140[idx]),
// type 7 (or `type`), the caption, the value label.
static __forceinline void FeSummaryRow(CB3PostEventComponent *w, int value, int textId, int type, int typeArg)
{
    int idx = w->m_138;
    w->Raw<int>(0x180 + idx * 4) = 0;
    w->Raw<int>(0x1a0 + idx * 4) = value;
    w->Func_E7A70(0.0f, idx);
    CFeSpriteDef *spr = w->m_140[idx];
    w->SetRowType(idx, type, typeArg);
    FeRowSetText(w, idx, 0, g_textBank->strings[textId], 0.0f, g_k3A7964);
    FeRowLabel(spr, w, idx, 1, 1.0f, krLabelPlace);
}

// esc235 (esc44 form): E6F60 is an `and esp,-16` body; called directly from it, Func_E47B0 loses its third
// register param (uv on the stack, ret 8). The game passes uv=EAX/index=ECX/this=EDX (ret 4). Both halves are
// needed: this wrapper and the driver's ProviderE47B0 outside the AlignedHelper chain (42 -> 38 without it, 15 with).
static __forceinline void FeRowBadge(CB3PostEventComponent *w, const CFeUVRect *uv, int index, int slot)
{
    w->Func_E47B0(uv, index, slot);
}

// FUNCTION: 0x000e6f60 ?Func_E6F60@CB3PostEventComponent@@
// Mode 2 if/else but modes 1/0 with an early `break` puts the shared FeRowSetLabel tail in mode 2's block like the
// game; the mode 0 sum indexed off g_frontEndRequest itself keeps it unreduced.
// The score rows of the race summary for `mode` (0 = BURNOUT POINTS, 1 = TAKEDOWN BREAKDOWN, 2 = the third
// summary): the rows of the race, then a type-9 total row. In a two-player/online session only the total.
void CB3PostEventComponent::Func_E6F60(int mode)
{
    CONV_ALIGN16_OBJ();
    // matching: every request field is read off the global itself; through a pointer local it scores 1 (mode 2's
    // `lea eax,[edx+ecx]` comes out `[ecx+edx]`)
    const CFeUVRect *badge = 0;
    int total = 0;
    char *prof = (char *)g_profile;
    int row;
    switch (mode) {
    case 2:
        if (g_frontEndRequest.m_totalsOnly || g_frontEndRequest.m_online) {
            total = *(int *)(prof + 0x44) - g_frontEndRequest.m_prevCrashTotal;
        } else {
            if (g_frontEndRequest.m_count[5] - g_frontEndRequest.m_used[5] > 0)
                badge = &kUpperUV;
            total = g_frontEndRequest.m_60 + g_frontEndRequest.m_64;
            switch (g_frontEndRequest.m_crashFactor) {
            case 4: total /= 2; break;
            case 5: total *= 2; break;
            case 6: total *= 4; break;
            }
            FeSummaryRow(this, g_frontEndRequest.m_60, 0x9C3, 7, 2);
            m_138++;
            FeSummaryRow(this, g_frontEndRequest.m_64, 0x9C4, 7, 2);
            m_138++;
            int idx = m_138;
            CFeSpriteDef *label = (CFeSpriteDef *)g_textBank->strings[FeTextIdForType(g_frontEndRequest.m_crashFactor)];
            SetRowType(idx, 8, 2);
            FeRowSetText(this, idx, 0, g_textBank->strings[0x2DC], 0.0f, g_k3A7964);
            FeRowLabel(label, this, idx, 1, 1.0f, krLabelPlace);
            m_138++;
        }
        break;
    case 1: {
        const CFeUVRect *badge1 = 0;
        if (g_frontEndRequest.m_totalsOnly || g_frontEndRequest.m_online) {
            total = *(int *)(prof + 0x200) - g_frontEndRequest.m_prevTakedowns + g_calculatedData.m_offlineTakedowns;
            break;
        }
        if (g_frontEndRequest.m_count[2] - g_frontEndRequest.m_used[2] > 0)
            badge1 = &kPulseSmallIconTextureInPixels;
        int i = 0;
        do {
            total += g_frontEndRequest.m_totals[4 + i];
            i++;
        } while (i < 3);
        FeSummaryRow(this, g_frontEndRequest.m_totals[4], 0x9E3, 7, 2);
        m_138++;
        row = m_138;
        FeSummaryRow(this, g_frontEndRequest.m_totals[5], 0x9E4, 7, 2);
        if (badge1)
            FeRowBadge(this, badge1, row, 2);
        m_138++;
        FeSummaryRow(this, g_frontEndRequest.m_totals[6], 0x9E5, 7, 2);
        m_138++;
        break;
    }
    default:
        goto zero;
    case 0:
    zero: {
        if (g_frontEndRequest.m_totalsOnly || g_frontEndRequest.m_online) {
            total = *(int *)(prof + 0x40) - g_frontEndRequest.m_prevPoints;
            break;
        }
        int j = 0;
        do {
            if (g_frontEndRequest.m_pointRows[j])
                total += g_frontEndRequest.m_totals[j];
        } while (++j < 4);
        if (g_frontEndRequest.m_pointRows[0]) {
            FeSummaryRow(this, g_frontEndRequest.m_totals[0], 0x9DC, 7, 2);
            m_138++;
        }
        if (g_frontEndRequest.m_pointRows[1]) {
            FeSummaryRow(this, g_frontEndRequest.m_totals[1], 0x9DD, 7, 2);
            m_138++;
        }
        if (g_frontEndRequest.m_pointRows[2]) {
            FeSummaryRow(this, g_frontEndRequest.m_totals[2], 0x9DF, 7, 2);
            m_138++;
        }
        if (g_frontEndRequest.m_pointRows[3]) {
            FeSummaryRow(this, g_frontEndRequest.m_totals[3], 0x9DE, 7, 2);
            m_138++;
        }
        break;
    }
    }
    row = m_138;
    FeSummaryRow(this, total, 0x9DA, 9, 0);
    if (badge)
        FeRowBadge(this, badge, row, 2);
    FeRowRefreshItem(m_138, this);
    m_138++;
}

// esc542 (esc500): Func_E7640 holds an aligned frame; a call written directly in it re-homes
// FindNextCar's EBX cls onto the stack, a call written in an inline function does not (the game
// passes cls in EBX).
inline int FindNextCarInl(int cur, int lim, int cls)
{
    return FindNextCar(cur, lim, cls);
}

// One goal row of the summary: value, start, the value text (E7A70 formats it into m_140[idx]), type 10, the
// caption and the value label. FeSummaryRow below is the same with start 0 and a free type.
static __forceinline void FeGoalRow(CB3PostEventComponent *w, int value, int start, int textId)
{
    int idx = w->m_138;
    (&w->Raw<int>(0x180))[idx] = start;
    (&w->Raw<int>(0x1a0))[idx] = value;
    w->Func_E7A70(0.0f, idx);
    CFeSpriteDef *spr = w->m_140[idx];
    w->SetRowType(idx, 10, 4);
    FeRowSetText(w, idx, 0, g_textBank->strings[textId], 0.0f, g_k3A7964);
    FeRowLabel(spr, w, idx, 1, 1.0f, krLabelPlace);
}

// FUNCTION: 0x000e7640 ?Func_E7640@CB3PostEventComponent@@QAEXH@Z
// h7w 75 -> MATCH: each row through the inlined FeGoalRow (start stored first, the two arrays indexed instead of
// `Raw<int>(0x1a0 + idx * 4)`), one call per arm. Earlier notes: h1j 75: an EAX/ECX/EDX rotation, ours has one more temporary between `r` and `spr` in each arm; tried: array views, spr through Raw or a cast, r first 75, short index 106, no r local 150, no index local 191. esc623 104 -> 75: FindNextCarInl called in
// each arm (the game's shared `push lim; call 0x158B10` is VC's tail merge of three calls: case 0/2 share `mov ecx,[esp+0x14];
// push ecx`, case 1's push uses EDX so it stays in its arm); g_44D14C now in EDI as in the game; left: case 2/0 hold spr in
// EDX and spill it between `push 4` and `push 0xa` (ours EAX, spill after), case 1's r in EDX and its own lim push; esc542 145 -> 104: switch with `default: mode = 0;` falling into `case 0:` gives the game's explicit 0 test (`sub ecx,0; je; dec; je; dec; jne`) 112; FindNextCar called through the `inline` FindNextCarInl (esc500: cls in EBX, conv SAME) 104; left: cases 0/1 push lim inside the arm and jump past case 2's push at the join (cross-jumping), case 1 keeps g_44D14C in EDI (ours EBX), idx/spr slots; tried: spr/idx declared first or at function scope (112-122); esc235: 205 -> 161: CONV_ALIGN16_OBJ() gives the game's `and esp,-16` frame (sub 0x18; 184) and an if (mode == 2) / else if (mode == 1) / else chain (161); left: the game's mode test is a switch-style chain with case 0 explicit (`sub ecx,0; je C0; dec ecx; je C1; dec ecx; jne C0`, case 2 block first, case 0 = default last) and each block's stores scheduled lim/m_138/req first with lim spilled to [esp+0x14]; tried: switch with `default: case 0:` / `case 0: default:` / 0,1,2 source order (all 184, MSVC reorders), separate identical default block (181), mode==0-first if chain (188), CONV_ALIGN16_OBJ in a static inline helper (deleted, 205); esc195: 263 -> 213 with spr=EBX for FeRowSetLabel (FeRowLabel wrapper, spr third); the frame/EBX-index notes below still stand; best score 213; earlier: the game has an `and esp,-16` EBP frame (entry-unaligned provider: its callees SetRowType/FeRowSetText/FeRowSetLabel/Func_E6CB0/FeRowRefreshItem all hold aligned frames) and keeps the index in EBX with the profile limit in [esp+0x14]; ours has no frame and uses EBP for the index; the control flow (mode 2 first, shared FindNextCar tail, two-row epilogue) and the callee argument sets are written from the disassembly, but five of the callees are this TU's own NONMATCHING bodies with other conventions (FeRowSetLabel spr on the stack); sv16_04: g_profile read once into `prof` at the top = the game's entry `mov eax,[g_profile]`, which moves mode to ECX (caller 0xE78B0 now MATCH); best score 263)
// Adds the three "cars to unlock" rows of the summary for `mode` (0, 1 or 2): each one a slot with
// its limit and request value, a text-and-label row of type 10, then the next car of that class
// (and, when there is one, a second row for it).
void CB3PostEventComponent::Func_E7640(int mode)
{
    CONV_ALIGN16_OBJ();
    int *req = (int *)&g_frontEndRequest;
    char *prof = (char *)g_profile;
    int lim;
    int cls;
    // esc542: a switch whose default stores `mode = 0` and falls into case 0: the game tests 0
    // explicitly (`sub ecx,0; je C0; dec; je C1; dec; jne C0`, case 2 laid out first); with
    // `case 0: default:` as one label VC drops the 0 test.
    switch (mode) {
    case 2: {
        lim = *(int *)(prof + 0x44);
        int r = req[0x80 / 4];
        FeGoalRow(this, lim, r, 0x9d8);
        cls = FindNextCarInl(req[0x80 / 4], lim, 10);
        break;
    }
    case 1: {
        lim = *(int *)(prof + 0x200) + g_calculatedData.m_offlineTakedowns;
        int r = req[0x7c / 4];
        FeGoalRow(this, lim, r, 0x9e2);
        cls = FindNextCarInl(req[0x7c / 4], lim, 5);
        break;
    }
    default:
        mode = 0;
    case 0: {
        lim = *(int *)(prof + 0x40);
        int r = req[0x78 / 4];
        FeGoalRow(this, lim, r, 0x9d9);
        cls = FindNextCarInl(req[0x78 / 4], lim, 4);
        break;
    }
    }
    FeRowRefreshItem(m_138, this);
    m_138++;
    if (cls > 0) {
        FeRowCarItem(this, cls, cls, m_138, 0xb, 0x9e0);
        FeRowRefreshItem(m_138, this);
        if (cls <= lim)
            m_1c8[0x36] = (signed char)m_138;
        m_138++;
    }
}

// FUNCTION: 0x000e78b0 ?Func_E78B0@CB3PostEventComponent@@QAE_NH@Z
bool CB3PostEventComponent::Func_E78B0(int mode)
{
    Func_E4A30();
    int n = m_138;
    Raw<int>(0x200) = mode;
    m_134 = (mode == 2) + 5;
    Func_E6F60(mode);
    Func_E4BD0(n, m_138, krUpperRowsY, krResultRowsPitch, krPulseRowOutAnchorX);
    n = m_138;
    Func_E7640(mode);
    Func_E4BD0(n, m_138, krLowerRowsY, krResultRowsPitch, krLeftRowsLeftX);
    n = m_138;
    SetRowType(n, 5, 2);
    m_items[n].m_00->colour = g_fe_4A3490;
    Func_E4840(n);
    m_138++;
    Func_E4BD0(n, m_138, krRowEndIndent, 0.0f, krPulseRowOutAnchorX);
    return true;
}
#define g_fe_74C144 IN_OBJECT(g_world, 0x13d744, unsigned short (*)[])  // 0x0074C144 (a racer-name-sized string slot after the race state)

// esc202: the colour copy written in FeRowSetNames' own body (`colour.v = g_fe_4A3490.v`, an __m128 temporary;
// CVec4::operator= gives `and esp,-16`, esc30) made the body aligned-class: a `push ecx` entry pad the game does
// not have. The same copy in a call-free forceinline helper keeps the plain entry (R11: an aligned object inside
// an inline helper that calls nothing does not count).
static __forceinline void FeCopyColour(CVec4 *d, const CVec4 *s) { *d = *s; }

// FUNCTION: 0x000e79a0 ?FeRowSetNames@@YAXPAVCB3PostEventComponent@@HH@Z
// esc202: MATCH (75 -> 16 -> 0): the second text-bank string is read whenever g_frontEndRequest.m_twoPlayers is set (the game tests
// `first` only for the first FeRowSetText call), and the colour copy moved into FeCopyColour (no entry pad).
// Sets item `index` up as a two-line entry: line 0 (slot 0, only when there are two) and line 1
// (slot 1) take the racers' names, or the front-end's two strings.
void FeRowSetNames(CB3PostEventComponent *w, int a, int index)
{
    w->SetRowType(index, 2, a);
    FeCopyColour(&w->m_items[index].m_00->colour, &g_fe_4A3490);
    const unsigned short *first = 0;
    const unsigned short *second;
    if (g_fe_5A3759) {
        second = (const unsigned short *)((char *)&g_raceState.racerPool[0] + 0x1984);
        if (g_frontEndRequest.m_twoPlayers) {
            first = second;
            second = g_fe_74C144;
        }
    } else if (g_frontEndRequest.m_crashParty) {
        int id = g_frontEndRequest.m_player;
        second = g_textBank->strings[id + 0x2f4];
        if (g_frontEndRequest.m_twoPlayers) {
            first = second;
            second = g_textBank->strings[id + 0x2f5];
        }
    } else {
        second = (const unsigned short *)((char *)&g_raceState.racerPool[0] + 0x1984);
        if (g_frontEndRequest.m_twoPlayers) {
            first = second;
            second = (const unsigned short *)((char *)&g_raceState.racerPool[1] + 0x1984);
        }
    }
    if (first)
        FeRowSetText(w, index, 0, first, 1.0f, -190.0f);
    FeRowSetText(w, index, 1, second, 1.0f, krLabelPlace);
}

// FUNCTION: 0x000e7a70 ?Func_E7A70@CB3PostEventComponent@@QAEXMH@Z (matched m35x 20 -> 0, 32 builds: the dead compare in the minus arm, see
// there. Older: m31w 20 unchanged, 7 builds: sign and digits as a struct, a helper, an index, a typed slot 20; slot by reference 34. m20w 20 unchanged, 13 builds: index kept in the later arms 20-105, the character load in equal arms 119. m15w 20 unchanged, 30 builds: `if ((int)plus > index) plus++; else plus++;` 37, others 20-162. m13w 20 unchanged, 51 builds; new: `index` still read after the '+' store (`plus = index ? plus + 1 : plus + 1`) puts the '+' pointer in EAX as in the game, but then `gained` takes EDX and both heap copies and the character ECX, the game the reverse: 37. m10w 20 unchanged, 10 forms: volatile reads / stores and equal arms on the '+' pointer 20. m8w 20 unchanged, 12 forms: one variable for both characters with the border 13, others 20-128. m6x, not applied: a BLOCK_BORDER before
// PostDigits 13, with `(short)index` too 11; left then: the '+' pointer in EBX, game EAX. i5x 20, not applied: the separator read through a `const UTF16 &` helper scores 13, but FormatMoney 0x63F50, FormatDistance 0x640B0 and 0x7C210 then stop matching in the whole-program link (g_thousandSep's address escapes); 173 more plus / separator forms none below 13; h1j 41 -> 20: the digits go to a separate `digits` pointer set to text + 1 inside the minus arm, which also makes the old short index copy unnecessary; left: the '+' block keeps its pointer in EAX in the game (`mov eax,[row]; mov dx,[plus]; mov [eax],dx; add eax,2`), ours in EBX + lea; tried: plus forms, sign or separator read into a local, a PutGained helper, a row-buffer helper, a slot pointer: all 20; `(short)index` at that one read 11, not kept (it adds a movsx the game does not have). Before: esc367 43 -> 41: `one` = the literal 1.0f, not g_k3B168C[0]; esc341 60 -> 43: frame and slots now match; the 1.0 is one `one` local read after the fabs and before the branch (the game's movss xmm1,[1.0] between comiss and jb, reused by the tick test; 60 -> 51 -> 43); left: our `short index_0` copy gives `movsx ebx` where the game has `mov ebx` (1 byte, shifts every jump), and the "+n" prefix store's registers; dropping the short copy or an int copy costs the frame (119-133: index stays in its param slot); unsigned short same 43; earlier: if/else with Clamp(), default+if with `>`, Min(Max()) nested, value reuse of the top int)
// Row count-up: the displayed amount of item `index` is (m_1a0 - m_180) scaled by (1 - t) (all of it when t
// is ~0); formats the gained part as "+n" into the item's second buffer (mode 1) and the remaining value
// (money for modes 2 and 6) into the first, plays the tick cue while 0 < t < 1 and more than 1 was gained.
// f42i (41, no change; 17 variants): the copy-free form (118) has the game's entry (`mov ebx,[esp+0x1c]`) but
// another three-way home choice: game value EBP, text ESI (spilled around the cue call, whose `this` is ESI),
// gained ECX + spill slot; copy-free: value ESI, gained EBP, text on the stack. The short copy is what tips ours
// to the game's choice. Every int-width copy folds to the same 118 (unsigned / long / const int, `*(int *)&index`,
// copy + `index = 0`, the body as a forceinline helper in either parameter order); copy-free with text or gained
// declared first, a `raw` local, the clamp in one statement 118, `value -= gained` after the text load 127, a
// `rest` local 112.
void CB3PostEventComponent::Func_E7A70(float t, int index)
{
    int value = Raw<int>(0x1a0 + index * 4);
    int diff = value - Raw<int>(0x180 + index * 4);
    int gained;
    float at = Abs(t);
    const float one = 1.0f;         // one load after fabs, before the branch (the game's xmm1); the tick test reuses it
    if (at <= g_k384208) {
        gained = diff;
    } else {
        gained = (int)((one - t) * diff);
        gained = Clamp(gained, 0, diff);
    }
    value -= gained;
    if (!m_140[index]) {
        UTF16 *heap = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        m_140[index] = (CFeSpriteDef *)heap;
    }
    UTF16 *text = (UTF16 *)m_140[index];
    if (t > 0.0f && one > t) {
        if (gained > 1) {
            PostEventCue1421A0();
        }
    }
    if (m_134 == 1) {
        if (gained <= 0) {
            m_140[index + 8] = 0;
        } else {
            if (!m_140[index + 8]) {
                UTF16 *heap = g_feFade.m_strings.m_next;
                g_feFade.m_strings.m_next += 0x20;
                m_140[index + 8] = (CFeSpriteDef *)heap;
            }
            UTF16 *plus = (UTF16 *)m_140[index + 8];
            *plus++ = g_plusSign;
            PostDigits(plus, gained, g_thousandSep);
        }
    }
    switch (m_134) {
    case 2:
    case 6:
        FormatMoney(text, value);
        break;
    default:
        UTF16 *digits = text;           // h1j: a second pointer for the digits, set in the sign arm (41 -> 20)
        if (value < 0) {
            *text = g_minusSign;
            value = -value;
            // m35x, needed for the match: equal arms, no code. The dead compare keeps `index` in EBX beyond the '+' block (so the '+'
            // pointer takes EAX) and is one more use of `value` (so it takes EBP before `gained`): tools/regorder.py
            digits = value > index ? text + 1 : text + 1;
        }
        PostDigits(digits, value, g_thousandSep);
        break;
    }
}

// FUNCTION: 0x000e7c40
// Row slide-in: derives the row's two fade values from how far `*slidePos` is behind the row's
// target (m_13c), plays the first-arrival cue once, and advances `*slidePos`.
void CB3PostEventComponent::Func_E7C40(float *slidePos, float *outFade, float *outOffset)
{
    float remaining = *(float *)&m_13c - *slidePos;
    float fadeIn = ClampF(remaining, 0.0f, krRowFadeTime);
    float fadeInDelayed = ClampF(remaining - 0.02f, 0.0f, krRowFadeTime);
    fadeIn = 1.0f - krInvRowInSeconds * fadeIn;
    if (fadeIn == 0.0f && 1.0f - krInvRowInSeconds * fadeInDelayed > 0.0f && !g_sfx.m_busy) {
        SfxPlayInline(0, 0xB701A7E2A9E00000ui64, 1.0f, 1.5f, false, g_k3A69B4);
        g_sfx.m_busy = 5;
    }
    *outFade = krResultTurnRate * fadeIn;
    float offset = ClampF(remaining, 0.0f, g_k3A69B4);
    float offsetScale = krInvFlashLength;
    *outOffset = offset * offsetScale;
    *slidePos += krRowStartInPixels;
}

// FUNCTION: 0x000e7db0
// Colours (camera target colour, alpha `alpha`) and scales the two end sprites of every type-0 item.
void CB3PostEventComponent::Func_E7DB0(float alpha, float scale)
{
    CVec4 c = g_feFade.m_white;
    c.w = alpha;
    for (int i = 0; i < m_138; i++) {
        if (m_1c8[i] == 0) {
            CFeSpriteDef *s = m_items[i].m_10[2];
            if (s) {
                s->m_2C = scale;
                s->colour = c;
            }
            s = m_items[i].m_10[4];
            if (s) {
                s->m_2C = scale;
                s->colour = c;
            }
        }
    }
}

// FUNCTION: 0x000e7e40
void CB3PostEventComponent::SetCameraTarget()
{
    CVec4 c = g_feFade.m_white;
    c.w = g_feFade.m_progress;
    m_12c->colour = c;
}


// FUNCTION: 0x000e7ea0 ?Func_E7EA0@CB3PostEventComponent@@QAEXM@Z
// Per-frame slide-in of the rows. Phases 2 and 5 advance the clock m_13c by dt and move each row's first
// sprite from g_fe_57198C towards 0; phases 3 and 4 only re-colour the camera target sprite.
void CB3PostEventComponent::Func_E7EA0(float dt)
{
    float prevTime;
    switch (g_feFade.m_phase) {
    case 2 :
    case 5 :
        if (m_1c8[0x3c] == 0) {
            float slideScale = krInvRowSpan;
            prevTime = *(float *)& m_13c;
            float rowStart = 0.0f;
            {
                unsigned char anyRowPending = false;
                *(float *)& m_13c += dt;
                {
                    int i = 0;
                    while (i < m_138) {
                        int *spritePtr = &m_items[i].m_08;
                        CVec2 pos = ((CFeSpriteDef *)* spritePtr)->pos;
                        if ((prevTime - rowStart) <= 0.0f) {
                            if (*(float *)& m_13c - rowStart >= 0.0f) {
                                PostEventCue141F90();
                            }
                        }
                        if ((prevTime - rowStart) <= krRowSlideTime) {
                            if ((*(float *)& m_13c - rowStart) >= krRowSlideTime) {
                                PostEventMoveCue();
                            }
                        }
                        pos.x = krPulseRowOutAnchorX + (slideScale * ClampF(*(float *)& m_13c - rowStart, 0.0f, krRowSlideTime)) * (0.0f - krPulseRowOutAnchorX);
                        ((CFeSpriteDef *)* spritePtr)->pos = pos;
                        rowStart += krRowSlideTime;
                        if (m_1c8[i] == 0)
                            anyRowPending = true;
                        i++;
                    }
                }
                if (anyRowPending) {
                    float a, b;
                    Func_E7C40(&rowStart, &a, &b);
                    Func_E7DB0(b, a);
                }
            }
            m_1c8[0x3c] = *(float *)& m_13c > rowStart ? 1 : 0;
        }
        break;
    case 3 :
    case 4 :
        SetCameraTarget();
        break;
    }
}

// FUNCTION: 0x000e80d0 ?FeRowUpdateText@@YGXHPBGMPAVCB3PostEventComponent@@H@Z
// Frees slot `slot` of item `index` when text is null, else lays the text out again in the same sprite.
void __stdcall FeRowUpdateText(int index, const unsigned short *text, float scale, CB3PostEventComponent *w, int slot)
{
    CONV_STACK(w);
    CONV_STACK(slot);
    CFeRowItem *item = &w->m_items[index];
    CFeSpriteDef *spr = item->m_10[slot];
    if (!spr)
        return;
    if (!text) {
        g_feFade.m_texDict.Free(w->m_layer + 2, spr);
        item->m_10[slot] = 0;
        return;
    }
    CVec2 size = spr->size;
    CVec2 pivot(scale, 0.5f);
    CVec2 anchor(size.x * scale + spr->pos.x, 0.0f);
    spr->SetupFontText(size.y, g_graphicsManager.m_font, &anchor, &pivot, &spr->colour, text, DrawFeRowText);
    CFeTextScale ts = { kRowTextScale.x / spr->size.x, kRowTextScale.y / spr->size.y };
    spr->textScale = ts;
    *(int *)&spr->m_2C = 0;
}

// FUNCTION: 0x000e81c0
// Advances the pending selection scan (+0x1F8 = the position being tested, +0x1F9 = the result,
// negative while none): finds the next position whose entry (+0x1C0) differs from its own index.
void CB3PostEventComponent::Func_E81C0(int count)
{
    if (Raw<signed char>(0x1f9) >= 0)
        return;
    while (Raw<signed char>(0x1f8) < count) {
        signed char pos = Raw<signed char>(0x1f8);
        int j = pos;
        while (j < count) {
            if (Raw<signed char>(0x1c0 + j) == pos) {
                if (j != pos) {
                    if (g_sfx.m_cooldown == 0) {
                        SfxPlayInline(g_sfx.m_channelA, 0xB9A33E7654300000ui64, 0.4f, 2.0f, true, 0.0f);
                        g_sfx.m_cooldown = 5;
                    }
                    Raw<signed char>(0x1f9) = (signed char)j;
                    return;
                }
                break;
            }
            j++;
        }
        Raw<signed char>(0x1f8) = pos + 1;
    }
    Raw<signed char>(0x1f9) = -1;
}

// The same copy inlined (the game inlines it in the loop of 0xE8260 and calls 0xD3CB0 for the first one).
static __forceinline void FeCopySpriteInline(const CFeSpriteDef *src, CFeSpriteDef *dst)
{
    const int *sp = (const int *)src;
    int *d = (int *)dst;
    d[0] = sp[0];
    d[1] = sp[1];
    d[2] = sp[2];
    d[3] = sp[3];
    dst->colour = src->colour;
    d[8] = sp[8];
    d[9] = sp[9];
    d[10] = sp[10];
    d[11] = sp[11];
    d[12] = sp[12];
    d[13] = sp[13];
    d[14] = sp[14];
    d[15] = sp[15];
}

// FUNCTION: 0x000e8260 ?Func_E8260@CB3PostEventComponent@@QAEXH_N@Z
// Moves the sprites of item `index` two layers up (`up`) or down: each is re-allocated on its new layer
// as a copy and the old one is freed.
// h7w: a COMDAT in the game (`inline`): its caller 0xE84E0 reloads every float after the call.
inline __declspec(noinline) void CB3PostEventComponent::Func_E8260(int index, bool up)
{
    CFeRowItem *item = &m_items[index];
    int baseLayer = m_layer;
    int fromRestLayer = baseLayer + 2;
    int fromFirstLayer = baseLayer + 1;
    int toFirstLayer = fromFirstLayer;
    int toRestLayer = fromRestLayer;
    if (up) {
        toFirstLayer = fromFirstLayer + 2;
        toRestLayer += 2;
    } else {
        fromFirstLayer += 2;
        fromRestLayer += 2;
    }
    CFeSpriteDef **slot = &item->m_00;
    if (*slot) {
        CFeSpriteDef *newSprite = g_feFade.m_texDict.Alloc(*(int *)(*slot)->m_38, toFirstLayer);
        FeCopySprite(*slot, newSprite);
        g_feFade.m_texDict.Free(fromFirstLayer, *slot);
        *slot = newSprite;
    }
    slot = item->m_10;
    for (int remaining = 5; remaining != 0; remaining--, slot++) {
        if (*slot) {
            int parent = *(int *)(*slot)->m_38;
            CFeSpriteDef *newSprite = g_feFade.m_texDict.Alloc(parent, toRestLayer);
            FeCopySpriteInline(*slot, newSprite);
            g_feFade.m_texDict.FreeInline(*slot, fromRestLayer);
            *slot = newSprite;
        }
    }
}

// FUNCTION: 0x000e83c0
// Centres the sprites of an item vertically on y.
void CB3PostEventComponent::CentreItemY(int index, float y)
{
    CFeRowItem *item = &m_items[index];
    CFeSpriteDef *spr = item->m_00;
    CFeSpriteDef **next = &item->m_0C;
    for (int i = 6; i != 0; i--) {
        if (spr) {
            CVec2 p = spr->pos;
            p.y = y - spr->size.y * 0.5f;
            spr->pos = p;
        }
        spr = *++next;
    }
}

// FUNCTION: 0x000e8420 ?SwapRows@CB3PostEventComponent@@QAEXHH@Z
// Swaps rows `a` and `b`: their type bytes, the 8 bytes their target positions (m_08) point at, the whole
// items, and the selection byte (+0x1FA) when it names one of them. esc30: the game's type-byte operands are
// [a + this + 0x1c0] (index register as SIB base); only integer address arithmetic `a + (int)this` in a member
// gives that order (a free FeRowSwap(w, a, b) with the same form, and `(char *)this + 0x1c0 + a`, give [this + a]).
// m_08 is re-read for the second store (the first store may alias it).
void CB3PostEventComponent::SwapRows(int a, int b)
{
    CFeRowItem *pa = &m_items[a];
    CFeRowItem *pb = &m_items[b];
    signed char *ta = (signed char *)(a + (int)this + 0x1c0);
    signed char *tb = (signed char *)(b + (int)this + 0x1c0);
    int t = *ta;
    *ta = *tb;
    *tb = (signed char)t;
    CVec2 tv = *(CVec2 *)pa->m_08;
    *(CVec2 *)pa->m_08 = *(CVec2 *)pb->m_08;
    *(CVec2 *)pb->m_08 = tv;
    CFeRowItem tmp = *pa;
    *pa = *pb;
    *pb = tmp;
    signed char *sel = (signed char *)this + 0x1fa;
    if (a == *sel)
        *sel = (signed char)b;
    else if (b == *sel)
        *sel = (signed char)a;
}


// h7w 91 -> 49: Func_E8260 as a COMDAT (`inline __declspec(noinline)`: 77 -> 61), the clock read through the member at
// each use (a `clock` pointer local: 58), prog pinned with CONV_STACK_ASM (CONV_EXPOSE: 61), the last clock store
// after the +0x1F9 reset. Left: the game re-reads dt from its parameter slot at the first add and at the join
// after the m_134 block, ours keeps it in XMM2/XMM0; dt exposed or pinned, a separate `t`, a `past` local: no change.
// m38x: named, not literals: each name is one symbol more, and with 8 or more of them (8 to 22 tried) dt's register is loaded again BEHIND the
// 0.25 constant after Func_E8260, as in the game (rule 200); with fewer in front of it.
static const float kPulseDegrees = 360.0f;
static const float kPulseTop = 1.0f;
static const float kPulseHalf = 0.5f;
static const float kStartTime = 0.0f;
static const float kIntroStart = 0.0f;
static const float kIntroEndPhase = 0.0f;
static const float kIntroDegrees = 360.0f;
static const float kIntroTop = 1.0f;
static const float kIntroHalf = 0.5f;
static const float kFadeTime = 1.0f;
static const float kSwapTime = 0.25f;
// FUNCTION: 0x000e84e0 ?Func_E84E0@CB3PostEventComponent@@QAEXM@Z (m38x 45 -> 0, 70 builds: m18w's split reload after the first E8A70 call; the
// two registers it exchanged came from the constant 1 (tools/regorder.py: its saving fell from 1 to 0, two arms each making it again), which the
// doubled `m_134 != 1` test in the row loop repairs; then the names above. HISTORY: m31w 45 unchanged, 18 builds: 1 to 14 named constants on m18w's 7 form, with and without the link's literal pool: all 7. m22w 45 unchanged, 31 builds: never-run copies of the helpers in front change neither m18w's 7 form nor the 59 form. m20w 45 unchanged, 47 builds: arms that keep dt's reload below the xorps give the row pointers EBX. m18w 45 unchanged, 50 builds; not applied, 7: m13w's row-loop form with the clock sum left plain, and
// `dt = *(MATCH_VOLATILE float *)&dt;` right after the first E8A70 call and in an else arm of the m_134 test. Left then: only dt's reload above the `xorps` after that call. Split on `(int)this > 0`
// in two equal arms the reload stands below the xorps as in the game, but EBX and EBP change places in the three row loops (59; every condition on `this` the same, k / pointer forms 59-148). m13w 45 unchanged, 40 builds; not applied, 13: m10w's 16 form with the clock sum stored through a
// volatile as well (`*(volatile float *)&m_13c = m_13c + *(volatile float *)&dt`); left there: that sum loads dt first, and dt's
// reload after the first E8A70 call stands above the xorps. m10w 49 -> 45, 25 builds: dt itself takes `m_13c - horizon`
// after a copy (`elapsed`) for the two tests on the old value: gives the game's `movaps xmm2,xmm0`. Not applied, 16: on top of that the
// first sum with a volatile read of dt (`m_13c + dt`), and in the row loop, right after the E8260 call, a volatile read of dt into a local,
// a BLOCK_BORDER, then i1 / i0, the local in the last ClampF. Left then: that first sum loads dt before m_13c (a volatile m_13c gives the
// order but drops the two reloads of dt in the arms, 40), and dt's reload stands above the `xorps` after the first E8A70 call.
// m9w, not applied, 28 (42 builds): m_13c and dt read volatile in one sum; `past` = a volatile read of dt in both arms of the m_134 test, set before `horizon` in the first with a BLOCK_BORDER between the two, and used for the `<= 1.0f` test and the clamp. Every store and reload is then in place; left: `past` in XMM2 from the start (the game loads XMM0 and copies it), the 1.0f loaded after the subtraction, 0.25f after dt. h8w 49, no change: 118 forms of the clock add, horizon and the prog block; ours keeps dt in XMM2 from the first add, the game adds it from the param slot and reloads it on both ways into the join; h1j 134 -> 91: prog is memory-homed in the game (CONV_EXPOSE) and has no initial 0; left: horizon re-read from its slot and dt from the param slot in the row loop, and at the join after the m_134 block; tried: horizon exposed 160-194, dt exposed 147, prog assigned straight from the clamp 164, a separate t / past / c per block: no change. f43b: read only (134): the game's frame is 0x1C for our 0x14 (two more float slots: the fcos results of the two blocks at +0x14 / +0x18 and the horizon at +0x10, ours shares them) and its first cosine block is laid out after the m_134 block; not a statement-order case; tried earlier: dt as t / separate t, nested
// tail-call placement, volatile first clock store (kept), split 360 and pi/180 multiplies, function-scope c,
// prog=0 init, volatile horizon (228), volatile dt param (242), no volatile clock store (235), dropping the unused
// ClampF ct (223; the game keeps that clamp: 334 insns vs ours 319); suspect: the game keeps horizon in a stack
// slot ([esp+0x10], stored 0 then g_fe_571A7C) and reuses the dt slot for ph, which we don't reproduce; best score 206)
// NONMATCHING (esc413 177 -> 134): BEHAVIOUR FIX: dt becomes the state clock only inside the m_134 == 1 block (the
// game's m_134 != 1 path reloads the ORIGINAL dt param slot at 0xE868E; ours assigned dt = clock on both paths); the
// 0x571A7C test is `g > dt` with the frac arm first; `!(0.0f > dt)` / `dt <= 1.0f` give the game's comiss operand
// order; the loop's d0 is dt again (the game spills it to the dt slot [esp+0x2c]). Left: frame 0x14 vs 0x1c (the
// game has an unused [esp+0xc] slot and keeps cu/prog at [esp+0x14] instead of the dt slot; ours holds dt in XMM2
// from the first addss, the game re-reads [esp+0x2c] at the merge) and horizon cached in XMM6 inside the loop.
// Per-frame update of the rows in the "swap" state (m_134 1 or 2): pulses the selected row, then fades the
// rows in and slides the tail rows past each other (m_1c8[0x30..0x35] = the flag bytes at +0x1F8..+0x1FD).
void CB3PostEventComponent::Func_E84E0(float dt)
{
    if (g_feFade.m_phase < 2)
        return;
    if (g_feFade.m_phase > 4) {
        if (g_feFade.m_phase != 5)
            return;
    } else {
        SetCameraTarget();
        return;
    }
    float c;
    if (m_1c8[0x3c] != 0) {
        if (m_1c8[0x32] < 0)
            return;
        float t = *(float *)&m_13c + dt;
        *(MATCH_VOLATILE float *)&m_13c = t;
        *(float *)&m_13c = t - (float)(int)t;
        float ph = *(float *)&m_13c * krBeatSpeed;
        ph = ph * kPulseDegrees;
        ph = ph * g_k3A1248;
        c = Cos(ph);
        m_items[m_1c8[0x32]].Func_E8A70((kPulseTop - c) * kPulseHalf, 3);
        return;
    }
    float horizon = kStartTime;
    *(float *)&m_13c = *(float *)&m_13c + dt;
    if (m_134 == 1) {
        dt = *(float *)&m_13c;
        if (!(kIntroStart > dt) && m_1c8[0x34] == 0) {
            float ph;
            if (krIntroSpan > dt) {
                ph = (dt - (float)(int)dt) * krBeatSpeed;
            } else {
                m_1c8[0x34] = 1;
                ph = kIntroEndPhase;
            }
            ph = ph * kIntroDegrees;
            ph = ph * g_k3A1248;
            c = Cos(ph);
            m_items[m_1c8[0x32]].Func_E8A70((kIntroTop - c) * kIntroHalf, 3);
            // matching (m18w): dt read back from its slot in two equal arms, so that the zero is made again in front of it (0xE8675 / 0xE8678)
            dt = (int)this > 0 ? *(MATCH_VOLATILE float *)&dt : *(MATCH_VOLATILE float *)&dt;
        }
        horizon = krIntroSpan;
    } else {
        dt = *(MATCH_VOLATILE float *)&dt;      // matching: the reload at 0xE868E
    }
    if (m_1c8[0x35] != 0) {
        if (m_1c8[0x30] < 0) {
            float elapsed = dt;             // m10w: dt itself takes the difference, as in the loop below
            dt = *(float *)&m_13c - horizon;
            float prog;
            CONV_STACK_ASM(prog);           // h1j: the game keeps prog in its own stack slot
            if (dt > kFadeTime) {
                m_1c8[0x30] = 0;
                if (elapsed <= 1.0f) {
                    for (int k = 0; k < 8; k++)
                        if (m_140[16 + k] != m_140[24 + k])
                            PostEventCue141FF0();
                }
                prog = 1.0f;
            } else {
                float cu = ClampF(dt, 0.0f, 1.0f);
                float ct = ClampF(elapsed, 0.0f, 1.0f);
                (void)ct;
                if (cu > 0.0f && 1.0f > cu) {
                    for (int k = 0; k < 8; k++)
                        if (m_140[16 + k] != m_140[24 + k])
                            PostEventCue141FF0();
                }
                prog = cu * krIconInvIntroTime;
            }
            for (int i = 0; i < m_138; i++) {
                Func_E7A70(prog, i);
                FeRowUpdateText(i, (const unsigned short *)m_140[i], 1.0f, this, 3);
                // matching (m38x): the same test in two arms, no instruction: one more use of the constant 1, which gives k and the walked
                // pointers EBX / EBP as in the game
                if ((int)this > 0) {
                    if (m_134 != 1)
                        continue;
                } else {
                    if (m_134 != 1)
                        continue;
                }
                FeRowUpdateText(i, (const unsigned short *)m_140[i + 8], 1.0f, this, 4);
            }
            if (m_1c8[0x30] < 0)
                return;
        }
        horizon = horizon + 1.0f;
    }
    horizon = horizon + kSwapTime;
    while (*(float *)&m_13c > horizon) {
        Func_E81C0(m_138);
        if (m_1c8[0x31] < 0) {
            m_1c8[0x3c] = 1;
            if (m_1c8[0x32] >= 0)
                *(float *)&m_13c = 0.0f;
            return;
        }
        dt = *(float *)&m_13c - horizon;
        bool big = dt > kSwapTime;
        if (Raw<bool>(0x1fb) == big) {
            Raw<bool>(0x1fb) = !Raw<bool>(0x1fb);
            Func_E8260(m_1c8[0x31], Raw<bool>(0x1fb));
        }
        int i1 = m_1c8[0x31];
        int i0 = i1 - 1;
        if (big) {
            FeRowUpdateText(i1, g_textBank->strings[i0 + 0x24b], 0.0f, this, 0);
            FeRowUpdateText(i0, g_textBank->strings[i1 + 0x24b], 0.0f, this, 0);
            SwapRows(i1, i0);
            CentreItemY(i1, 0.0f);
            CentreItemY(i0, 0.0f);
            float left = *(float *)&m_13c - kSwapTime;
            m_1c8[0x31] = -1;
            *(float *)&m_13c = left;
        } else {
            float y1 = ((CFeSpriteDef *)m_items[i1].m_08)->pos.y;
            float y0 = ((CFeSpriteDef *)m_items[i0].m_08)->pos.y;
            float cr = ClampF(dt, 0.0f, kSwapTime);
            float s = cr * krIconInversePulseRampDuration;
            float d = (y1 - y0) * s;
            if (s >= 0.5f) {
                FeRowUpdateText(i1, g_textBank->strings[i0 + 0x24b], 0.0f, this, 0);
                FeRowUpdateText(i0, g_textBank->strings[i1 + 0x24b], 0.0f, this, 0);
            }
            CentreItemY(i1, 0.0f - d);
            CentreItemY(i0, d);
            return;
        }
    }
}

// The asm Lerp with only `a` through a pointer local and `b` named directly in the asm (esc380): the
// game's second Lerp in 0xE8A70 spills a constant `a` (`mov [esp+0x18],a; mov esi,[esp+0x18]`) but
// loads `b` as an immediate (`mov edi,b`); vec4.h's Lerp spills both, LerpDirect folds both.
static __forceinline CVec4 LerpSpillA(const CVec4 &a, const CVec4 &b, float t)
{
#if defined(_M_IX86)
    const CVec4 *pa = &a;
    CVec4 r;
    __asm
    {
        mov     esi, pa
        mov     edi, b
        movaps  xmm0, [edi]
        subps   xmm0, [esi]
        movss   xmm1, t
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
        addps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    return Lerp(a, b, t);
#endif
}

// FUNCTION: 0x000e8a70 ?Func_E8A70@CFeRowItem@@QAEXMH@Z
// esc380/esc383: matches with (1) the out-of-line Lerp for the first one (0x340E0: vec4.h's LerpCall, the
// noinline direct form with stack a/b and the result slot in EAX; esc380 had pinned vec4.h's Lerp instead)
// and (2) LerpSpillA for the inlined second Lerp. Earlier: (esc337) `m_04->pos = CVec2(x + d, y + d)` for the adjacent temp and int copies;
// (esc30) `this` in EBX directly: SetItemsOfType reached only from a provider, CONV_ALIGN_NEED makes this
// function W. sv23_05 had changed the header itself to `mov edi, b`, which inlined the first Lerp too.
// Highlights one row item for `value` (0..1): grows the backdrop, moves the marker and blends the colours.
void CFeRowItem::Func_E8A70(float value, int flag)
{
    CONV_ALIGN_NEED();
    if (m_0C) {
        float s = value * krFlashGrowth + 1.0f;
        m_0C->size = CVec2(s, s);
    }
    if (m_04 && m_00) {
        float d = value * krFlashFade;
        m_04->pos = CVec2(m_00->pos.x + d, m_00->pos.y + d);
        m_00->colour = LerpCall(kRowColour, g_feFade.m_white, value);
    }
    if (flag >= 0)
        m_10[flag]->colour = LerpSpillA(g_feFade.m_caption, kSelectedRowColour, value);
}

// FUNCTION: 0x000e8b70 ?SetItemsOfType@CB3PostEventComponent@@QAEXHMH@Z
// esc30: matches with the item in EBX once 0xE8A70 is W (CONV_ALIGN_NEED there) and its only driver caller is a provider (the game's 0xE8BC0).
// Applies a value to every item of a type.
void CB3PostEventComponent::SetItemsOfType(int type, float value, int flag)
{
    // esc696: the game's `push ecx` pad in the whole-program link: an 8-aligned object of its own (deleted).
    // Func_E8A70's CONV_ALIGN_NEED alone leaves this function NEED-only and its realign16 caller 0xE8BC0 did
    // not align for it there (the harness driver's provider hid that).
    CONV_ALIGN_NEED();
    for (int i = 0; i < m_138; i++) {
        if (m_1c8[i] == type)
            m_items[i].Func_E8A70(value, flag);
    }
}

static __forceinline float FeClamp04(float t) { return ClampF(t, 0.0f, 0.4f); }

// p570: harness-visible this costs SetItemsOfType 0xE8B70 its match (its diff starts at the entry: the game has an `and esp,-16`
// frame and type in ECX, `sub ecx,0` switch; ours, with the draft's constant-type calls (0xB/9/10), is frameless with type in EAX);
// tried: CONV_ALIGN16_OBJ in the draft, the driver's provider calling the draft instead of SetItemsOfType, neither.
// esc75: promoted. With the harness stand-in in CB3PostEventComponent.stubs.cpp removed (the p570 test linked the draft
// next to that stand-in, /FORCE kept the first), SetItemsOfType and the other 25 matches hold (26/58 both ways).
// esc75 (RULES esc44/esc43_traffic): E8BC0's 16-aligned body would re-home the EBX item parameter of 0xE8A70 two
// levels below (via SetItemsOfType) on the stack; the call into that subtree goes through a wrapper with no
// aligned object, so the pre-inlining direct caller of SetItemsOfType holds none.
static __forceinline void CallSetItemsOfType(CB3PostEventComponent *w, int type, float value, int flag)
{
    w->SetItemsOfType(type, value, flag);
}

// m28w (m20r's lead, rule 200): named constants, not literals: each name moves the pool constants' symbols and with them
// the order of the reloads behind the calls. The number counts, 11 of them: in the whole-program link 11 to 14 names give 0,
// 9 give 40 and 0 to 8 give 18; in the harness (with g_k3A69BC defined as in the link) 10 and 11 give 0, 9 give 40, 12 give 12.
static const float kSummaryFirstRow = 0.4f;         // when the second row starts
static const float kSummaryIdleHalf = 0.5f;         // the idle pulse of the type 11 rows
static const float kSummaryDegrees = 360.0f;
static const float kSummaryHalf = 0.5f;
static const float kSummaryRowStep = 0.4f;          // from one row to the next
static const float kSummaryPulseEnd = 2.0f;
// p8x: 8 names and three plain numbers (cue volume, cue end, cue pitch): with 11 names 12 since the colours, the phase and the
// timer are parts of g_feFade; 8 or 9 names give 0 in the harness.
static const float kSummarySwapTime = 0.25f;        // the old car shrinks, the new one grows
static const float kSummaryNoFade = -1.0f;

// FUNCTION: 0x000e8bc0 ?Func_E8BC0@CB3PostEventComponent@@QAEXH@Z (MATCH m28w 18 -> 0: the named constants above. Older: m22w 18 unchanged, 46 builds: one or four never-run ClampF in front put 0.4's load before the reload, but 0.0's comes along (28). m18w 18 unchanged, 7 builds: volatile re-reads of the three floats after the calls 18-130. m15w 18 unchanged, 11 builds: 0.4 from the pool object g_k3B16E8 at any of the six sites 24-157. m13w 18 unchanged, 8 builds: clamp helpers with the zero as a local inside 20-53, MinF / MaxF 83. l3x 53 -> 18, also in the link (the links that looked worse exported four globals by mistake): loop 3's fade arm sets `fade` again, as the other two fade arms do (715 insns as the game); a helper that returns the test gives 25. Left: three reload ties after calls (the game restores the spilled fb / h / s1 between the 0.4 / 1.0 constants and the 0.0, ours fb before 0.4 and h / s1 after 0.0). No effect on them: one variable for any set of fb / b2 / h / s1 / f, a zero variable at eleven places, copies, references, declarations apart from the assignment; older: l2x 53 unchanged: loop 3's fade arms and the `f2 > 0` test behind them in one helper that returns the test (`if (f > 0 && f < 1) { fade[0] = f; return true; } fade[0] = -1; return f > 0;`) keep all the branches (715 insns as the game) and give 25 here, but 138 -> 162 in the whole-program link (0.4 in XMM3, not XMM2, through the function), not kept; older: i7x 53 unchanged: f28a's second `fade = g_feRowFadeA` (18 here) is also worse in the whole-program link, 138 -> 156; h18w 53 unchanged: loop 3's fade test named as a bool and tested negated gives 24 here (both stores kept, the -1 arm first) but 138 -> 160 in the whole-program link, not kept; h11w 53 unchanged: inner switch case 8 before 7/9/10/11, as the game's jump-table arms; older: h8w 53, no change: 137 forms of the fade arm (`f2 <= 0 || f2 >= 1`, nested ifs, fade[0], a bool, int copies, a switch), of h's scale and of the last cue block; only one row is missing (the second `jbe` of the fade arm), the other rows are its displacements; MVP draft from the disassembly and the Ghidra pseudo-C, round 65; this=EAX, dt on
// the stack, ret 4, `and esp,-16` frame; f33a 53 unchanged, 27 more forms of loop 3's fade arm, none moves it: the else
// value read back (`A[0] = A[1]` / through fade: 56), `(float)-1` / double literal, the loop-2 idiom (`if (in) { lit = A;
// A[0] = f2; } if (!lit) A[0] = -1;` with a second pointer 53, with fade itself and no early assignment 63, [1] stored in
// the arms 83), the early [1] store only + fade assigned in both arms (63), `A[1] = -1` again in the in-range arm (52: the
// branches are the game's but VC keeps the second [1] store, 8 bytes more), inverted / do-while-break forms, a predicate
// helper (expression, if/return, nested), value / store helpers, bool locals, a ternary store: all 53. What the arm needs
// is a SECOND statement that VC removes later; only the fade re-assignment does that so far. The three reload ties: the
// game restores the spilled local (fb / h / s1) after the non-zero constants and before the zero in all three, ours
// before the 0.4 constant at +0x30B and after the zero at the other two; no source lever found. f28a found 53 -> 18 (715 insns as the game) with a redundant second `fade =
// g_feRowFadeA` inside loop 3's in-range arm (as loop 2's arm); not kept (a redundant assignment that only places a
// store: implausible source), so 53 stands. With it VC keeps `jbe; jbe; store f2; jmp; store -1`; without it the f2 store is hoisted above the second test in every
// form of the test: 3-way chain, nested ifs, helpers, `*fade`: all 53; the assignment in the else arm 50, in both 61).
// Left 18: three restore-order ties after calls (the game restores the stack value fb / h / s1 into XMM0 just before the
// `xorps xmm1,xmm1` zero and after the 0.4 constant; ours restores fb first at +0x30B and the zero before h / s1 at +0x8xx).
// No change (18): fb / h declared at function level, s1 reusing h, the busy test nested, renaming fb / h / s1 / cursor
// (the order does not follow identifiers); worse: fb before f (28), `cursor += 0.4f` first (56), the busy store before
// the cue (23), `!(h > 0.03f)` (45), `s2 == 0 && s1 > 0` (39). tools/xmmclobber.py: no callee pair differs.
// f27a: 118 -> 53: loop 2 walks the rows by a position-slot pointer declared first in
// the body with prev stepped back from it (the game's walker at +0x14 and `add edx,-8`; any form that names the row itself,
// `&m_items[i]` or an item local, anchors the walker on the row: 94), loop 3 with an item local first in the body (the two
// walkers' slots and lea order), `fade = g_feRowFadeA; fade[1] = -1.0f;` there, `colour.w = outB` above the next-car row
// look-up, the end flag written to the field and tested from it (the game's `test al,al`). Left 53: loop 3's fade arm (the game
// `jbe; jbe; store f2; jmp; store -1`, ours stores f2 before the second test; tried f27a: through fade in either or both arms,
// negated forms, a ternary local, a bool for `f2 > 0`, the product recomputed, f for f2: 53..66) and three reload-order ties
// after calls (a stack reload against the 0.0 / constant loads at +0x30B, +0x8xx; tried: s1 sharing h, a pulse local for
// `h *= k`, the cursor add first, `a > 0 && b == 0`: no change / 76).
// f26a: 387 -> 118 (714 insns, game 715): loop 1 reads m_1c8[i] at each use (no `type`
// local: VC then walks a pointer and rebuilds i like the game), one function-level `float f` for every clamp * k product (the
// game's single slot [esp+0x18]; four locals took four spill slots and shifted the rest), the first product reads g_fe_5719CC
// itself, the next-car row looked up after Func_E7C40 off the field with `fade` declared above the call, the node alpha through
// a declare-then-assign CVec4 copy of the re-read node, f before `cursor += 0.4f`, prev before prevType, loop 3's fade first,
// the last `cursor += 0.25f` above the node writes. Left: loop 2's item walker sits on the m_08 field in the game (prev =
// walker - 8) and on the item base here (`&m_items[i].m_08 - 8` compiles the same), loop 3's fade arm (`jbe; jbe; store;
// jmp; store -1`, ours stores f2 before the second test; a ternary and a `lead` local are no better), `done` is a bool in AL
// in the game (bool costs 3 here), three scheduling ties. w11d: 1243 -> 405 (700 insns, game 715), frame 0x84 = game. Levers: Cos() asm helper
// (not (float)cos), PostEventCue1421D0 was infinitely recursive (behaviour fix), one shared `Pair p` for every item-position
// copy (two Pair locals took a second slot: frame 0x94 and score 647 -> 422 with one), the arms in the game's physical order
// (phase > 4 first, m_134 == 6 first, cursor >= clock first, `if (body) .. else prev = 0` with the skip around the work as
// `if (body || prev)`), f0 = clamp * k before the lerps, fb = b * k hoisted, MaxF(g_k3A69BC, s) for the 0.05 floor; left: the
// game walks m_1c8 / the items with pointers and rebuilds i (loop 1 keeps an index here), its loop-carried slots sit in another
// order (f 0x18, k 0x1c, prev 0x20 vs ours k 0x18, prev 0x1c), prev is `item ptr - 8`, the node colour copy is a movaps
// round trip through the frame slot (`colour.v = node->colour.v; colour.w = scale; ..` gave it but grew the frame to 0x94: 644))
// Per-frame update of the summary rows (states 5/6): phases 2..4 re-colour the camera target; phase 5 runs the
// reveal clock m_13c: each row slides in 0.4 s after the previous one (swoosh cue), its value counts up, the
// coloured rows (types 5/10/11) pulse; the "next car" row (+0x1FE) grows in last. When the clock passes the
// end, +0x204 is set (the screen's A then leaves) and the clock restarts for the idle pulse of type-11 rows.
void CB3PostEventComponent::Func_E8BC0(int arg)
{
    struct Pair { float x, y; };    // an item's sprite position, copied whole (the game's stack round trip)
    Pair p;
    float dt = *(float *)&arg;
    float &clock = *(float *)&m_13c;
    if (g_feFade.m_phase < 2)
        return;
    if (g_feFade.m_phase > 4) {
        if (g_feFade.m_phase != 5)
            return;
    } else {
        SetCameraTarget();
        return;
    }

    if (Raw<char>(0x204)) {
        if (Raw<signed char>(0x1fe) >= 0) {
            float t = clock + dt;
            *(MATCH_VOLATILE float *)&clock = t;
            clock = t - (float)(int)t;
            float arg2 = clock * krIconZoom;
            arg2 = arg2 * kSummaryDegrees;
            arg2 = arg2 * g_k3A1248;
            float c = Cos(arg2);
            CallSetItemsOfType(this, 0xB, (1.0f - c) * kSummaryIdleHalf, 1);
        }
        return;
    }

    float k = krInvRowSpan;
    char *prev = 0;
    int prevType;
    clock += dt;
    // One reveal fraction for the whole function: the game keeps every `clamp * k` (here, per row in both row
    // loops, the totals) in ONE frame slot [esp+0x18], so they are one variable (f26a: 227 -> 176)
    // (the first product reads the global again: the game loads it once into XMM4 and copies it to k's XMM7)
    float f;
    f = FeClamp04(clock) * krInvRowSpan;
    float xB = (0.0f - krLeftRowsLeftX) * f + krLeftRowsLeftX;
    float xA = (0.0f - krPulseRowOutAnchorX) * f + krPulseRowOutAnchorX;
    float cursor = kSummaryFirstRow;
    for (int i = 0; i < m_138; i++) {
        if (m_1c8[i] == 5 || m_1c8[i] == 10 || m_1c8[i] == 11) {
            Pair *pos = *(Pair **)&m_items[i].m_08;
            p = *pos;
            p.x = m_1c8[i] == 5 ? xA : xB;
            *pos = p;
        }
    }

    for (int i = 0; i < m_138; i++) {
        // The game walks the rows by their position slot (+0x14 + i * 0x24) and steps back to the row for
        // `prev` (`add edx,-8` at +0x58A); an item pointer here anchors the walker on the row itself (f27a)
        int *slot = &m_items[i].m_08;
        bool body = !(m_1c8[i] == 5 || m_1c8[i] == 10 || m_1c8[i] == 11);
        if (body || prev) {
            float a = FeClamp04(clock - cursor);
            float b = FeClamp04(clock - cursor - dt);
            f = a * k;
            float fb = b * k;
            cursor += kSummaryRowStep;
            if (body) {
                if (b == 0.0f && a > 0.0f)
                    PostEventSwooshCue();
                Pair *pos = *(Pair **)slot;
                p = *pos;
                p.x = (0.0f - krPulseRowOutAnchorX) * f + krPulseRowOutAnchorX;
                *pos = p;
            }
            if (prev) {
                float *fade = 0;
                if (f > 0.0f) {
                    if (fb == 0.0f) {
                        if (m_134 == 6) {
                            switch (prevType) {
                            case 8: PostEventCue1423C0(); break;
                            case 7: case 9: case 10: case 11: PostEventCashCue(); break;
                            default: PostEventCue1421D0(); break;
                            }
                        } else if (Raw<int>(0x200) == 1) {
                            PostEventCountdownCue(i);
                        } else {
                            PostEventCue1421D0();
                        }
                    }
                    if (f < 1.0f) {
                        fade = g_feRowFadeA;
                        g_feRowFadeA[0] = f;
                        g_feRowFadeA[1] = kSummaryNoFade;
                    }
                }
                if (!body) {
                    float pulse = ClampF(clock - (cursor - kSummaryRowStep), 0.0f, krLargeFactorValue) * krIconRate;
                    if (pulse > 0.0f && pulse < kSummaryPulseEnd) {
                        if (!fade) {
                            fade = g_feRowFadeA;
                            g_feRowFadeA[0] = kSummaryNoFade;
                        }
                        // f6c: the degrees-to-radians multiply as its own statement (RULES f5): 405 -> 395,
                        // and 395 -> 387 with the same form at the g_feRowFadeB site below
                        float angle = pulse * kSummaryDegrees;
                        angle *= g_k3A1248;
                        fade[1] = (1.0f - Cos(angle)) * kSummaryHalf;
                    }
                    cursor += krLargeFactorValue - kSummaryRowStep;
                }
                *(float **)(*(char **)(prev + 0x14) + 0x2C) = fade;
            }
        }
        if (body) {
            if (m_1c8[i] != 8) {
                float c = FeClamp04(clock - cursor);
                Func_E7A70(c * k, i);
                FeRowUpdateText(i, (const unsigned short *)m_140[i], 1.0f, this, 1);
                cursor += kSummaryRowStep;
            }
            prev = (char *)slot - offsetof(CFeRowItem, m_08);
            prevType = m_1c8[i];
        } else {
            prev = 0;
        }
    }

    float e = FeClamp04(clock - cursor);
    f = e * k;
    cursor += kSummaryRowStep;
    CallSetItemsOfType(this, 9, 1.0f - f, 1);
    CallSetItemsOfType(this, 10, f, 1);
    for (int i = 0; i < m_138; i++) {
        if (m_1c8[i] != 10)
            continue;
        float *fade = 0;
        CFeRowItem *item = &m_items[i];
        float a = FeClamp04(clock - cursor);
        f = a * k;
        cursor += kSummaryRowStep;
        Func_E7A70(f, i);
        FeRowUpdateText(i, (const unsigned short *)m_140[i], 1.0f, this, 1);
        if (f > 0.0f) {
            fade = g_feRowFadeA;
            fade[1] = kSummaryNoFade;
            float a2 = FeClamp04(clock - cursor);
            float b2 = FeClamp04(clock - cursor - dt);
            float f2 = a2 * k;
            cursor += kSummaryRowStep;
            if (f2 > 0.0f && f2 < 1.0f) {
                fade = g_feRowFadeA;        // as in the other fade arms; no code, but the arm keeps both its branches
                g_feRowFadeA[0] = f2;
            } else {
                g_feRowFadeA[0] = kSummaryNoFade;
            }
            if (f2 > 0.0f && b2 == 0.0f) {
                if (m_134 == 6)
                    SfxPlayInline(*(int *)((char *)&g_sfx + 0x7C), 0xA8B667C926300000ui64, 1.0f, 1.0f, false, g_k3A69B4);
                else
                    SfxPlayInline(*(int *)((char *)&g_sfx + 0x7C), 0xA8C6907927500000ui64, 0.6f, 1.0f, true, 0.0f);
            }
        }
        *(float **)(*(char **)((char *)item + 0x14) + 0x2C) = fade;
    }

    if (Raw<signed char>(0x1fe) > 0) {
        CVec4 colour = g_feFade.m_white;
        float outA, outB;
        float *fade = 0;
        cursor -= g_k3A69B4;
        Func_E7C40(&cursor, &outA, &outB);
        // the row is looked up after the call, off the field again (the game re-reads +0x1FE here; f26a)
        colour.w = outB;
        char *item = (char *)&m_items[Raw<signed char>(0x1fe)];
        *(float *)(*(char **)(item + 0x1C) + 0x2C) = outA;
        *(CVec4 *)(*(char **)(item + 0x1C) + 0x10) = colour;
        float g = FeClamp04(clock - cursor) * k;
        cursor += kSummaryRowStep;
        if (g > 0.0f && g < 1.0f) {
            fade = g_feRowFadeB;
            g_feRowFadeB[0] = g;
            g_feRowFadeB[1] = kSummaryNoFade;
        }
        float h = ClampF(clock - (cursor - kSummaryRowStep), 0.0f, krLargeFactorValue);
        if (h > 0.0f && h <= 0.03f &&!g_sfx.m_busy) {
            SfxPlayInline(0, 0xB701A7E2A9E00000ui64, 1.0f, 1.5f, false, g_k3A69B4);
            g_sfx.m_busy = 5;
        }
        h *= krIconRate;
        cursor += krLargeFactorValue;
        if (h > 0.0f && h < kSummaryPulseEnd) {
            fade = g_feRowFadeB;
            g_feRowFadeB[0] = kSummaryNoFade;
            float angle = h * kSummaryDegrees;
            angle *= g_k3A1248;
            g_feRowFadeB[1] = (1.0f - Cos(angle)) * kSummaryHalf;
        }
        *(float **)(*(char **)(item + 0x14) + 0x2C) = fade;
        float s1 = ClampF(clock - cursor, 0.0f, kSummarySwapTime);
        float s2 = ClampF(clock - cursor - dt, 0.0f, kSummarySwapTime);
        if (s1 > 0.0f && s2 == 0.0f)
            SfxPlayInline(*(int *)((char *)&g_sfx + 0x7C), 0x99F1D4EB504F0000ui64, 1.0f, 1.0f, false, 0.0f);
        cursor += kSummarySwapTime;
        float scale;
        if (cursor >= clock) {
            float s = 1.0f - s1 * krSwapFactor;
            scale = MaxF(g_k3A69BC, s);
        } else {
            float s = ClampF(clock - cursor, 0.0f, kSummarySwapTime) * krSwapFactor;
            scale = MaxF(g_k3A69BC, s);
            *(CVec4 *)(*(char **)(item + 0x10) + 0x10) = g_fe_4A3490;
            *(CVec4 *)(*(char **)(item + 0x1C) + 0x10) = g_fe_4A3490;
            *(CVec4 *)(*(char **)(item + 0x20) + 0x10) = g_feFade.m_white;
        }
        cursor += kSummarySwapTime;
        CGt2dFrame *node = *(CGt2dFrame **)(item + 0xC);
        Pair sz = { scale, scale };
        *(Pair *)&node->size = sz;
        // the alpha goes in through a whole-colour copy of the node re-read from the item (the game's movaps
        // round trip through the frame slot); declare-then-assign keeps the copy a movaps (f26a)
        node = *(CGt2dFrame **)(item + 0xC);
        CVec4 tint;
        tint = node->colour;
        tint.w = scale;
        node->colour = tint;
    }
    Raw<bool>(0x204) = cursor < clock;
    if (Raw<bool>(0x204))
        clock = 0.0f;
}

// FUNCTION: 0x000e9900 ?Slot0@CB3PostEventComponent@@UAEXH@Z
// p605_like: phase test written `phase > 4 ? (phase == 5 ...) : SetCameraTarget()`, which puts SetCameraTarget's block last as the game has it.
// Widget slot 0 (per-frame update): dispatches on the row's state to the per-state update.
void CB3PostEventComponent::Slot0(int arg)
{
    CONV_ALIGN_NEED();
    switch (m_134) {
    case 0:
    case 3:
    case 4:
        Func_E7EA0(*(float *)&arg);
        return;
    case 1:
    case 2:
        Func_E84E0(*(float *)&arg);
        return;
    case 5:
    case 6:
        Func_E8BC0(arg);
        return;
    }
    if (g_feFade.m_phase >= 2) {
        if (g_feFade.m_phase > 4) {
            if (g_feFade.m_phase == 5)
                Raw<char>(0x204) = 1;
        } else
            SetCameraTarget();
    }
}

// Frees a root sprite node: its children, then the node itself from its parent's list.
static __forceinline void FeRowFreeRoot(void *p)
{
    CGt2dFrame *node = (CGt2dFrame *)p;
    node->FreeChildren();
    CFeBlockList *list = &node->parent->kids;
    CFeBlock *block = (CFeBlock *)node - 1;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FeRowFreeRoot with the block taken before the parent's list (CB3PostEventComponent::Release's root).
static __forceinline void FeFreeRootNode(void *p)
{
    CGt2dFrame *node = (CGt2dFrame *)p;
    node->FreeChildren();
    CFeBlock *block = (CFeBlock *)node - 1;
    CFeBlockList *list = &node->parent->kids;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next ? block->next : 0;     // i4w: the null test sets the ECX / EDX order of the push
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x000e99a0
// MATCH i5x: i4w's null test in FeFreeRootNode. Older notes (h18w 11 -> 4: the raised-icon test named as a bool and tested negated lays the arms out as the game; left: the root free's push tie only. w50e 11 (no change; rows: the root free's tail has EDX/ECX for the heap temporaries swapped, the same 4 rows as CB3SatNavComponent::Release 0xD9860 after its fixes; the (type == 0 && (j == 2 || j == 4)) arms lie the other way round: game `add ecx,2` block first, `add ecx,3` second; the byte-offset form (FreeSpriteAtOffset) does not apply here: no two frees of one layer follow each other in a loop body) older w21d (twin 0xB69E0 FreeRows has no free-list tail or +2/+3 select: nothing to port): the arm layout is not source-controlled in the forms tried: negated condition `type != 0 || (j != 2 && j != 4)` with +2 then (11), ternary (11), `l = l1 + 1; if (..) l = l1 + 2` (31), nested negated (32); the root-free ECX/EDX tail tie (esc563) is still there, so no MATCH possible without that; w2b 50 -> 11:`int l1 = layer + 1;` before the loop, used by the first free and as l1 + 1 / l1 + 2 for the inner layers (the game keeps (layer+1)<<4 unfolded because the sum is shared); left: the inner `if (type == 0 && (j == 2 || j == 4))` arms are laid out +3 first, the game +2 first (every condition form tried gives the same layout or worse: prein 31, chain 38, while(j != 5) 14), and the root free's edx/ecx names; was: body/frame/spill slots match; differs only in the first sprite free: game computes (layer+1)<<4 then +4 (lea ecx,[edi+1]; shl) where ours folds +0x14 into the displacement, and the order of the two loop-init spills/reloads (i, p); tried: pointer-walk p[-3..5] (the inner pointer walk with do/while gave 350 -> 98 differing lines), short layer, layer1 local, (short)(m_layer+1), per-item struct fields, decl order of i/p)
// Widget slot 1: hands every item's sprite blocks (and the root node) back to their heaps.
void CB3PostEventComponent::Release()
{
    int layer = m_layer;
    m_active = false;
    if (Raw<char>(0x204) == 0 && Raw<char>(0x1fb) != 0) {
        Func_E8260(Raw<signed char>(0x1f9), false);
        Raw<char>(0x1fb) = 0;
    }
    int i = 0;
    void **p = (void **)((char *)this + 0x18);
    int l1 = layer + 1;                 // w2b: shared by the first free and the +2/+3 layers (game keeps (layer+1)<<4 unfolded)
    for (; i < 8; i++, p += 9) {
        int type = m_1c8[i];
        if (p[-3]) {
            FreeSpriteLayer(p[-3], l1);
            p[-3] = 0;
        }
        if (p[-2]) {
            FreeSpriteLayer(p[-2], layer);
            p[-2] = 0;
        }
        if (p[0]) {
            FeRowFreeRoot(p[0]);
            p[0] = 0;
        }
        if (p[-1]) {
            FeRowFreeRoot(p[-1]);
            p[-1] = 0;
        }
        int j = 0;
        void **q = p + 1;
        do {
            if (*q) {
                int l;
                bool raised = type == 0 && (j == 2 || j == 4);  // h18w: named and tested negated (11 -> 4)
                if (!raised)
                    l = l1 + 1;
                else
                    l = l1 + 2;
                FreeSpriteLayer(*q, l);
                *q = 0;
            }
            j++;
            q++;
        } while (j < 5);
    }
    FeFreeRootNode(m_12c);
    m_12c = 0;
    m_130 = 0;
}

struct SFeRowCell { int row, col; };    // a value cell of the results table

// FUNCTION: 0x000e9c50 ?Func_E9C50@@YGXPAVCB3PostEventComponent@@@Z (k1x 8 -> MATCH: the column counter is a member of a {row, column} pair; VC does not strength-reduce an index built from a struct member, so row / tag index / column stay three values and no volatile is needed. History: esc581 18 -> 8: the inner bound written `j - 1 < 1` (permuter --gen mix) gives the game's row tail (i, k, m_138 loaded, then inc/add/cmp, i stored before k); left: that compare's own `lea ecx,[edi-1]; cmp ecx,1` (game `cmp edi,2`); every canonical bound (`<= 1` 22, `!= 2` 21, `2 > j`, do-while, pre-increment 18, unsigned 21, short/char 94-98) and tail forms (`k += 2`, `++i < n`, comma, `ni` local 17-18) tried, second permuter 500 s: 8. Earlier: loop homes: the game keeps the row IV `i` and a separate tag-index IV (0xEC, += 2) in stack slots with w in EBP and recomputes the tag pointer as lea [w+(k+j)*2] per column; ours strength-reduces the tag pointer (lea edi,[w+0x1d8], add 2) and keeps i in EBP, w reloaded into ECX; bit8 in BL, the call set-up and slot select match; tried: separate k IV, int-cast address form, &array[k+j] form. esc311 33 -> 18: `bit` as unsigned char (the game's `and bl,1` / `test bl,bl`; int gave ESI) and a plain `i++; k = k + 2; } while (i < w->m_138)` tail; left: the tail order (game loads i, k, m_138, then inc/add, cmp, stores i then k; ours does k first: an artefact of the volatile k); tried: i volatile too (56/66), a `more` flag (20), nk before i++ (20); non-volatile k is 113)
// f38e (8, source unchanged; 41 variants, build/agent_f38e/e9c50*.py): the game's k behaves as an ADDRESS-EXPOSED
// local, not a volatile one. With a plain `int k` plus CONV_EXPOSE(k), `j < 2` and `i++; k += 2;` the frame, the
// spilled i in the parameter slot, the per-column reload of k and the row tail's load / store order are all the
// game's without the `j - 1 < 1` trick (19); left there: ours folds the first tag read (`lea ecx,[edi+eax];
// mov ax,[ebp+ecx*2]; lea esi,[ebp+ecx*2]`) where the game makes the pointer first (`add eax,edi; lea esi,
// [ebp+eax*2]; mov ax,[esi]`); (k + j) / k + j / &tags[k + j] / t local / tag += j / tag at function scope / a
// RowTag inline: all 19; a `short v = *tag` local 54. Without exposure k is strength-reduced into one tag pointer
// that runs across both loops (113: `int t = i * 2 + 0xEC`, tags[i][j] views, row pointer 81); k as the SECOND
// member of a two-int struct or `int k[2]` gives the game's frame and tail but one load of k per row (35, inline
// members / by-pointer helpers the same); as the first or only member it is a plain scalar again (113). The
// volatile form stayed because it scored lower.
// Re-lays out the value text of every RACE RESULTS row that has none yet (tag word without 0x400):
// FeFindRowSprite fills the tag (back to 0x400 once the row has a text), then FeRowUpdateText draws it.
void __stdcall Func_E9C50(CB3PostEventComponent *w)
{
    if (w->m_active && w->m_134 == 3) {
        SFeRowCell cell;                // matching: the column as a struct member (113 as a plain int)
        for (int i = 0; i < w->m_138; i++) {
            for (cell.col = 0; cell.col < 2; cell.col++) {
                short *tag = &((short (*)[2])((char *)w + 0x1D8))[i][cell.col];
                if (!(*tag & 0x400)) {
                    unsigned char bit = (unsigned char)((unsigned)(int)*tag >> 8) & 1;
                    CFeSpriteDef *spr = FeFindRowSprite(i, w, *tag, cell.col);
                    if (*tag & 0x400) {
                        int slot = bit ? 1 : (cell.col == 0) + 1;
                        FeRowUpdateText(i, (const unsigned short *)spr, 1.0f, w, slot);
                    }
                }
            }
        }
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
#include "core/vec4init.h"
extern const float g_k38875C = 330.0f;                   // 0x0038875C
extern const float g_k395BF0 = 232.0f;                   // 0x00395BF0
extern const float g_k39697C = 44.0f;                    // 0x0039697C
extern const float g_k398378 = 340.0f;                   // 0x00398378   // q6x: until rdataconst.h read krRowEndIndent
extern const float g_k3983BC = 294.0f;                   // 0x003983BC   // q6x: until rdataconst.h read krScoreColumnX
extern const float g_k399654 = 38.0f;                    // 0x00399654
extern const float g_k3A7964 = 30.0f;                    // 0x003A7964
UTF16 g_plusSign = '+';                                  // 0x003F7B08
CVec4 g_fe_4A3490;                                       // 0x004A3490
// ==== end of data ====
