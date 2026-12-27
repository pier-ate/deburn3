// CB3PostEventComponent: the results table after an event. Up to eight rows that slide in one after the other, each with a
// bar and up to five texts or icons: standings, points, takedowns, bonuses, medals, what was unlocked.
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
#include "frontend/scrollbar.h"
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
#include "cg1/twod.h"                   // g_2dCorners

// The file's own constants, in the game's order. The names of the calculated ones must stay: they set the order in memory.
#include "core/vec4init.h"
const float krRowInset         = 40.0f;
const float krWideRowWidth     = 480.0f;
const float krMediumRowWidth   = 380.0f;
extern const float g_k398378   = 340.0f;                 // 0x00398378 (the copy that all code reads)
#define krRowEndIndent g_k398378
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
extern const float g_k3983BC   = 294.0f;                 // 0x003983BC (the copy that all code reads)
#define krScoreColumnX g_k3983BC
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
const CFeUVRect kUpperUV(0.5f, 0.0f, 0.75f, 0.5f);  // 0x005719F8
const CFeUVRect kPulseSmallIconTextureInPixels(0.25f, 0.0f, 0.5f, 0.5f); // 0x00571A88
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

// Must stay a wrapper: a direct call from AddTime changes the registers of FormatArgs (0x641C0), which FormatTime calls.
static __forceinline void FeAddFormatTime(unsigned short *out, float seconds)
{
    FormatTime(out, seconds);
}

// The table's sounds. Must stay wrappers: direct calls change the registers of FindSound (0x1C9E50) in the whole program.
static __forceinline void PostEventIntroCue() { g_sfx.PlayIntro(); }
static __forceinline void PostEventCue1421A0() { g_sfx.PlayPointsCount(); }
static __forceinline void PostEventCue141F90() { g_sfx.PlayTallySwoosh(0.75f, 1.25992f); }
static __forceinline void PostEventMoveCue() { g_sfx.PlayVertical(); }
static __forceinline void PostEventCue141FF0() { g_sfx.PlayCountLoop(); }
static __forceinline void PostEventSwooshCue() { g_sfx.PlaySwoosh(); }
static __forceinline void PostEventCashCue() { g_sfx.PlayCash(); }
static __forceinline void PostEventCue1423C0() { g_sfx.PlayPointsMulti(); }
static __forceinline void PostEventCue1421D0() { g_sfx.PlayPointsTotal(); }
static __forceinline void PostEventCountdownCue(int step) { g_sfx.PlayCountdown(step); }
#define g_pointsGlobeTexture IN_OBJECT(g_carSlots, 0x638, struct CTexture **)  // 0x00464650

#include "core/vec2init.h"
#include "core/vec4init.h"

#include "game/teamcrashtally.h"        // the two numbers shown by the crash-breaker screen (0x004D4960)

#include "profile/records.h"

#include "fx/fxtypes.h"                 // BreakerKind

#include <math.h>

// FUNCTION: 0x000e3af0
// Writes a time into the front end's string pool and returns the text, as CFeStringPool::AddTime (0x64180); the pool is
// reached from the front-end object at 0x557880.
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


// Draws a row's text twice: with an outline, grown by params[1] * 0.2 (0x1C2210), then a copy that grows by params[0] and
// fades out with cos(params[0] * 90 degrees) (0x1C2080). `ctx` is the CFeTextCtx; +0xC of it points to params.
struct CFeRowTextRect { CVec2 pos; CVec2 size; CVec4 colour; };
void DrawFeRowText(CFeSpriteDef *spr, void *ctx);   // 0xE3B70 (row text draw callback)
// FUNCTION: 0x000e3b70
void DrawFeRowText(CFeSpriteDef *spr, void *ctx)
{
    const float *params = *(const float * *)((char *) ctx + 0xC);
    {
        CFeRowTextRect r = *(CFeRowTextRect *) spr;
        if (params && (params[1]) >= 0.0f) {
            // ONLY-MATCHING: `+=`, and the cast to double
            r.size += (r.size * params[1]) * (double)g_k3A69B4;
            r.pos += (spr->size - r.size) * 0.5f;
        }
        Draw2DTextOutlineA((CFeSpriteDef *) & r, (CFeTextCtx *) ctx);
        if (params && params[0] >= 0.0f) {
            // must stay two statements: the game multiplies by 90 first (0xE3CF3)
            float angle = params[0] * 9e+01f;
            angle *= g_k3A1248;
            float c = Cos(angle);
            r.pos = spr->pos;
            r.size = spr->size;
            r.colour = spr->colour;
            r.size += (r.size * params[0]) * 1.0f;      // ONLY-MATCHING: * 1.0f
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
    m_root = 0;
    m_recordText = 0;
    m_page = 0;
    for (int i = 0; i < 8; i++) {
        CFeRowItem *item = &m_items[i];
        item->m_bar = 0;
        item->m_shadow = 0;
        item->m_node = 0;
        item->m_centre = 0;
        m_1c8[i] = 0xc;
        m_1c8[8 + i] = 5;
        for (int j = 0; j < 5; j++)
            item->m_sprites[j] = 0;
    }
}

struct CTexture;
#define g_driverIconsTexture IN_OBJECT(g_carSlots, 0x61c, struct CTexture **)  // 0x00464634
struct CTexture;

extern float g_hudGridBottom;            // 0x0054F374
extern float g_hudGridTop;             // 0x0054F394
struct CHudSprite;
void DrawSplitBar(CHudSprite *spr, void *ctx);        // 0x48430
void FeCopySprite(const CFeSpriteDef *src, CFeSpriteDef *dst);     // 0xD3CB0

// CGt2dFrame::AddChild (0x1C1530) inlined, with the 1.0f (0x3B168C) passed in: SetRowType uses one value for all its stores.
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

// The same with the 1.0f written out.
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

// Gives a sprite's memory back to its layer in g_feFade.m_texDict.m_layers (0x557A4C).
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

void FeCopySprite(const CFeSpriteDef *src, CFeSpriteDef *dst);  // 0xD3CB0 (bottompanel.cpp)

// FUNCTION: 0x000e3f20 ?SetRowType@CB3PostEventComponent@@QAEXHHH@Z
// Makes item `index` a row of kind `b` (a is its type): a centre node under the row's root and a
// background bar sprite (width by kind), plus a dimmed copy for types from 6 up.
void CB3PostEventComponent::SetRowType(int index, int a, int b)
{
    int layer = m_layer + 1;
    CFeRowItem *item = &m_items[index];
    float width;
    const float one = 1.0f;         // must be one named value, with `scale` a copy of it
    float scale = one;
    float centre = krBarEndX;
    CGt2dFrame *n = FeAddChildRowK((CGt2dFrame *)m_root, one);
    item->m_node = (int)n;
    CFeSpriteDef *rs = (CFeSpriteDef *)item->m_node;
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
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(item->m_node, layer);
    item->m_bar = spr;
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
    float k = one / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
    float ky = k * 19.0f;
    float kx = k * 38.0f;
    float inv = one / sz.x;
    CVec2 *invSize = &spr->invSize;     // must go through a pointer
    invSize->x = kx * inv * sz.y;
    invSize->y = ky * inv * sz.y;
    CVec2 pivot(scale, 0.5f);
    CVec2 anchor(centre, 0.0f);
    spr->pos = anchor - pivot * sz;
    spr->size = sz;
    spr->colour = g_feFade.m_white;
    spr->draw = (PFN_FeSpriteDraw)DrawSplitBar;
    if (a >= 6) {
        CFeSpriteDef *second = g_feFade.m_texDict.Alloc(item->m_node, m_layer);
        item->m_shadow = second;
        FeCopySprite(item->m_bar, second);
        item->m_shadow->colour = kRowShadowColour;
        item->m_bar->colour = kRowColour;
    }
}

// FUNCTION: 0x000e41a0
// Gives item `index` a 22 high text sprite (slot `slot`) in the selected colour, `scale` as the pivot x.
void __fastcall FeRowSetText(CB3PostEventComponent *w, int index, int slot, const unsigned short *text, float scale, float y)
{
    int layer = w->m_layer + 2;
    CFeRowItem *item = &w->m_items[index];
    CFeSpriteDef *ref = item->m_bar;
    float x = ref->pos.x;
    float width = ref->size.x;
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(item->m_node, layer);
    item->m_sprites[slot] = spr;
    CVec2 pivot(scale, 0.5f);
    CVec2 anchor(width * scale + x + y, 0.0f);
    spr->SetupFontText(g_k388F08, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_selected, text, g_2dTextDraw[2]);
    CFeTextScale ts = { kRowTextScale.x / spr->size.x, kRowTextScale.y / spr->size.y };
    spr->textScale = ts;
}

// FUNCTION: 0x000e4270 ?FeRowSetCaption@@YIXPAVCB3PostEventComponent@@HHH@Z
// Gives item `index` a 28 high caption sprite (text id `textId`) at its left edge + 20.
void __fastcall FeRowSetCaption(CB3PostEventComponent *w, int index, int slot, int textId)
{
    int layer = w->m_layer + 2;
    CFeRowItem *item = &w->m_items[index];
    CFeSpriteDef *ref = item->m_bar;
    float x = ref->pos.x;
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(item->m_node, layer);
    item->m_sprites[slot] = spr;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(x + krCaptionGap, 0.0f);
    PFN_FeSpriteDraw draw = g_2dTextDraw[2];
    const unsigned short *text = g_textBank->strings[textId + 0x24b];
    spr->SetupFontText(krCaptionTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_caption, text, draw);
    CFeTextScale ts = { kRowTextScale.x / spr->size.x, kRowTextScale.y / spr->size.y };
    spr->textScale = ts;
}

// FUNCTION: 0x000e4340 ?FeRowSetLabel@@YIXPAVCB3PostEventComponent@@HPAUCFeSpriteDef@@HMM@Z
// Gives item `index` a 36 high text sprite (slot `slot`) right of its first sprite. `spr` is really the string.
// It must stay the third parameter.
void __fastcall FeRowSetLabel(CB3PostEventComponent *w, int index, CFeSpriteDef *spr, int slot, float scale, float offset)
{
    if (!spr)
        return;
    int layer = w->m_layer + 2;
    CFeRowItem *item = &w->m_items[index];
    CFeSpriteDef *ref = item->m_bar;
    float x = ref->pos.x;
    float width = ref->size.x;
    CFeSpriteDef *s = g_feFade.m_texDict.Alloc(item->m_node, layer);
    item->m_sprites[slot] = s;
    CVec2 pivot(scale, 0.5f);
    CVec2 anchor(width + x + offset, 0.0f);
    s->SetupFontText(krLabelTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_feFade.m_caption, (const unsigned short *)spr, DrawFeRowText);
    CFeTextScale ts = { kRowTextScale.x / s->size.x, kRowTextScale.y / s->size.y };
    s->textScale = ts;
    *(int *)&s->m_2C = 0;
}

// FUNCTION: 0x000e4410 ?FeAddPromptSprite@@YGX_NPAVCB3PostEventComponent@@HHH@Z
// If flag is set, adds a prompt text sprite (slot `dst`) at the right end of sprite `src` of item `index`.
void __stdcall FeAddPromptSprite(bool flag, CB3PostEventComponent *w, int index, int dst, int src)
{
    if (!flag)
        return;
    int layer = w->m_layer + 3;
    CFeRowItem *item = &w->m_items[index];
    CFeSpriteDef *ref = item->m_sprites[src];
    float x = ref->pos.x;
    float sw = ref->size.x;
    float y = ref->pos.y;
    CHudSprite *spr = (CHudSprite *)g_feFade.m_texDict.Alloc(item->m_node, layer);
    item->m_sprites[dst] = (CFeSpriteDef *)spr;
    CVec2 pivot(1.0f, 0.7f);
    CVec2 pos(sw + x - krEndSpriteGap, y);
    spr->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_feFade.m_white, 1, 1, 1, krEndTextSize, (const wchar_t *)w->m_recordText, 0, FLT_MAX);
}

// Must stay wrappers: direct calls change the registers of FeRowSetNames (0xE79A0) and FeRowSetLabel (0xE4340).
static __forceinline void FeRowNames(int a, CB3PostEventComponent *w, int index)
{
    FeRowSetNames(w, a, index);
}
static __forceinline void FeRowLabel(CFeSpriteDef *spr, CB3PostEventComponent *w, int index, int slot, float scale, float offset)
{
    FeRowSetLabel(w, index, spr, slot, scale, offset);
}

// The text part of a HUD sprite (CHudSprite +0x20), as CPromptTextView in src/hud/stylisedtext2d.cpp.
struct CPromptTextView
{
    struct CFont  *font;                // +0x00
    const wchar_t *text;                // +0x04
    float          scale;               // +0x08 1 / the text's width factor
    float          progress;                // +0x0C
    unsigned char  colourStyle;                // +0x10
    char           type;                // +0x11 selects the draw callback (0-3)
    unsigned char  whiteness;                // +0x12
    unsigned char  ignoreSizeCodes;                // +0x13
    float          tableValue;          // +0x14 krPromptSizeTable[index]
};
extern const float krPromptSizeTable[3];  // 0x0054FE20
int MeasurePromptText(const CVec2 *scale, CPromptTextView *view);      // 0x5DFD0
void PromptDrawA(CHudSprite *spr, void *ctx);                           // 0x5AC20

// CHudSprite::SetPromptText (0x5AA60, src/hud/stylisedtext2d.cpp) as the game inlines it here: lays a
// prompt string out in a font, `height` high, shrunk to maxWidth, placed at pos - pivot * size.
static __forceinline void FeInlinePromptText(CFeSpriteDef *spr, CPromptTextView *view, CFont *font, const wchar_t *text, const CVec2 *pos,
                                             const CVec2 *pivot, const CVec4 *colour, int a, int b, int c,
                                             float height, int d, float maxWidth)
{
    view->font = font;
    view->text = text;
    view->colourStyle = (unsigned char)a;
    view->scale = 1.0f;
    view->progress = 0.0f;
    view->type = (char)c;
    view->whiteness = 0;
    view->ignoreSizeCodes = (unsigned char)d;
    view->tableValue = krPromptSizeTable[b];
    CVec2 size;
    CVec2 unit(1.0f, 1.0f);
    int n = MeasurePromptText(&unit, view);
    float f;
    if (n > 0) {
        f = g_2dCorners[n - 1].x - (0.5f - g_2dCorners[n - 1].y) * 0.4f;     // the text's last corner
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

// FUNCTION: 0x000e44d0 ?AddTargetAchievedText@CB3PostEventComponent@@QAEXHHH@Z
// Gives item `index` a 30 high text sprite "TARGET ACHIEVED" (id 0xBF4), right-aligned
// 20 left of the item's sprite `refSlot`, stored as sprite slot `slot`.
void CB3PostEventComponent::AddTargetAchievedText(int index, int slot, int refSlot)
{
    int layer = 2 + m_layer;
    CFeRowItem *item = &m_items[index];
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x40;
    FormatTitleText((wchar_t *) text, (const wchar_t *) g_textBank->strings[0xBF4], 0x40, false);
    CFeSpriteDef *refSprite = item->m_sprites[refSlot];
    float refX = refSprite->pos.x;
    CFeSpriteDef *sprite = g_feFade.m_texDict.Alloc(item->m_node, layer);
    item->m_sprites[slot] = sprite;
    CVec2 pivot(1.0f, 0.5f);
    CVec2 anchor(refX - krLabelGap, 0.0f);
    FeInlinePromptText(sprite, (CPromptTextView *)((char *) sprite + 0x20), g_graphicsManager.m_font, (const wchar_t *) text, &anchor, &pivot, &g_feFade.m_white, 1, 1, 1, krPromptTextSize, 0, FLT_MAX);
}

// A header has other names for three of this file's constants.
#pragma comment(linker, "/alternatename:?g_fe_571A54@@3MA=?krLabelPlace@@3MB")             // 0x00571A54
#pragma comment(linker, "/alternatename:?g_fe_57198C@@3MA=?krPulseRowOutAnchorX@@3MB")     // 0x0057198C
#pragma comment(linker, "/alternatename:?g_fe_5719D4@@3MA=?krLeftRowsLeftX@@3MB")          // 0x005719D4


// FUNCTION: 0x000e46d0 ?AddPromptText@CB3PostEventComponent@@QAEXHMHH@Z
// Gives item `index` a 36 high prompt text sprite (slot `a`, text `b`, pivot x `v`) right of its first sprite.
void CB3PostEventComponent::AddPromptText(int index, float v, int a, int b)
{
    int layer = 2 + m_layer;
    CFeRowItem *item = m_items + index;
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x40;
    FormatTitleText((wchar_t *) text, (const wchar_t *) g_textBank->strings[b], 0x40, false);
    CFeSpriteDef *ref = item->m_bar;
    float width = ref->size.x;
    float refX = ref->pos.x;
    CHudSprite *spr = (CHudSprite *) g_feFade.m_texDict.Alloc(item->m_node, layer);
    item->m_sprites[a] = (CFeSpriteDef *) spr;
    CVec2 pivot(v, 0.5f);
    CVec2 pos((width - krPromptInset) * v + refX + 30.0f, 0.0f);
    spr->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_feFade.m_white, 1, 1, 0, krLabelTextSize, (const wchar_t *) text, 0, FLT_MAX);
}

// FUNCTION: 0x000e47b0
// Gives item `index` a 64x64 image sprite (uv rectangle `uv`) under its first sprite, as slot `slot`.
void CB3PostEventComponent::AddImage(const CFeUVRect *uv, int index, int slot)
{
    int layer = m_layer + 2;
    CFeRowItem *item = &m_items[index];
    float x = item->m_bar->pos.x;
    CFeSprite *spr = (CFeSprite *)g_feFade.m_texDict.Alloc(item->m_node, layer);
    item->m_sprites[slot] = (CFeSpriteDef *)spr;
    CVec2 size(krIconWidth, krIconHeight);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 pos(x, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &g_feFade.m_white, g_driverIconsTexture, &uv->uv0,
                  &uv->uv1, 0);
}

// FUNCTION: 0x000e4840
// Gives item `index` its 128x128 icon sprite (the first icon uv rectangle) and plays the intro cue.
void CB3PostEventComponent::AddMainIcon(int index)
{
    int layer = m_layer;
    CFeRowItem *item = &m_items[index];
    CFeSprite *spr = (CFeSprite *)g_feFade.m_texDict.Alloc(item->m_node, layer);
    item->m_shadow = (CFeSpriteDef *)spr;
    CVec2 size(g_k395BE0, g_k395BE0);
    CVec2 pivot(0.0f, 0.5f);
    CVec2 pos(g_k3A7964, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &g_feFade.m_white, g_pointsGlobeTexture,
                  &g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);
    PostEventIntroCue();
}

#define g_feIconSlotTextures IN_OBJECT(g_carSlots, 0x6bc, CTexture *(*)[8])  // 0x004646D4 (= g_feIconTextures[0xAF])
#define g_feIconFlags IN_OBJECT(g_carSlots, 0x6dc, int (*)[8])  // 0x004646F4

// FUNCTION: 0x000e48e0 ?AddTextureIcon@CB3PostEventComponent@@QAEXHHHM@Z
// Gives item `index` a 40 high icon sprite (texture and flags of icon `icon`) at x, as slot `slot`.
void CB3PostEventComponent::AddTextureIcon(int index, int icon, int slot, float x)
{
    int layer = m_layer + 2;
    CFeRowItem *item = &m_items[index];
    CFeSprite *spr = (CFeSprite *)g_feFade.m_texDict.Alloc(item->m_node, layer);
    item->m_sprites[slot] = (CFeSpriteDef *)spr;
    CVec2 size(krIconSymbolBreadth, krRowInset);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 pos(x, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &g_feFade.m_white, g_feIconSlotTextures[icon],
                  &g_iconRects[0].uv0, &g_iconRects[0].uv1, g_feIconFlags[icon]);
}

// Must stay a wrapper: a direct call from SetupResultRow changes the registers of AddTextureIcon.
static __forceinline void FeRowIcon(CB3PostEventComponent *w, int index, int icon, int slot, float x)
{
    w->AddTextureIcon(index, icon, slot, x);
}

// Must stay a wrapper too, for FeAddPromptSprite (0xE4410).
static __forceinline void FeRowPrompt(bool flag, int index, CB3PostEventComponent *w, int dst, int src)
{
    FeAddPromptSprite(flag, w, index, dst, src);
}

// FUNCTION: 0x000e4990 ?SetupRecordRow@CB3PostEventComponent@@QAEXHHHPAUCFeSpriteDef@@0_N1@Z
// Sets item `index` up with a type, a text and a sprite (plus a prompt text), and an optional
// second sprite with its own prompt text.
void CB3PostEventComponent::SetupRecordRow(int a, int index, int textIndex, CFeSpriteDef *spr1, CFeSpriteDef *spr2,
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

// The first half of CGt2dFrame::AddChild (0x1C1530), inlined: takes a free block, null when there is none.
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


// FUNCTION: 0x000e4a30 ?Clear@CB3PostEventComponent@@QAEXXZ
// Opens an empty table: a root node under the front end's, empty item/sprite tables and a text buffer.
void CB3PostEventComponent::Clear()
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
    m_root = (CFeSpriteDef *)node;
    FeResetRect(m_root);
    m_1c8[0x30] = -1;
    m_1c8[0x31] = -1;
    m_1c8[0x32] = -1;
    m_1c8[0x36] = -1;
    m_page = 7;
    m_numItems = 0;
    *(float *)&m_clock = 0.0f;
    m_1c8[0x3c] = 0;
    m_1c8[0x34] = 0;
    m_1c8[0x33] = 0;
    m_1c8[0x35] = 0;
    unsigned short *textBuf = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    m_recordText = (int)textBuf;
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
// The text id of a Crash multiplier: 6 is x4, 5 is x2, 4 is 1/2, others "-".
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

// FUNCTION: 0x000e4bd0 ?LayoutRows@CB3PostEventComponent@@QAEXHHMMM@Z
// Stacks the root sprites of the items [first, last) at x `column`, `spacing` apart and centred on `center`.
void CB3PostEventComponent::LayoutRows(int first, int last, float center, float spacing, float column)
{
    if (first == last)
        return;
    float y = center - (float)(last - first - 1) * spacing * 0.5f;
    for (int i = first; i < last; i++) {
        CFeSpriteDef *root = (CFeSpriteDef *)m_items[i].m_node;
        root->pos = CVec2(column, y);
        y += spacing;
    }
}

// FUNCTION: 0x000e4cf0 ?LayoutSpreadRows@CB3PostEventComponent@@QAEXHHMMM@Z
// Lays out the items [beginIndex, endIndex) with LayoutRows, then pushes the first item's sprites out by the
// row end padding and the last item's out the other way (padding halved for a row of two).
void CB3PostEventComponent::LayoutSpreadRows(int beginIndex, int endIndex, float x, float spacing, float z)
{
    CFeRowItem *lastItem;
    CFeRowItem *firstItem;
    if (beginIndex != endIndex) {
        LayoutRows(beginIndex, endIndex, x, spacing, z);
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
            firstItem->m_bar->pos = firstItem->m_bar->pos - pad;
            firstItem->m_sprites[0]->pos = firstItem->m_sprites[0]->pos - pad;
            lastItem->m_bar->pos = lastItem->m_bar->pos + pad;
            CFeSpriteDef *lastSprite = lastItem->m_sprites[0];
            lastSprite->pos = lastItem->m_sprites[0]->pos + pad;
        }
    }
}


// Must stay a wrapper, used by every call in this file: a direct call changes the registers of IntToWStr in the whole program.
static __forceinline void PostDigits(UTF16 *p, unsigned n, UTF16 sep)
{
    IntToWStr(p, n, 1, sep);
}

#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759

#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759

struct SResultTable;
bool HasResultFor(const SResultTable *table, int player);          // 0x1EB00
int FindTrackIndex(CgsID id);                                       // 0x158640
int FindCrashEventIndex(CgsID id);                                     // 0x157720
bool NetAllPlayersFinished();                                       // 0xFEEE0
void FormatDistance(UTF16 *out, float metres);                      // 0x640B0
extern UTF16 g_minusSign;               // 0x003F7B0C
extern UTF16 g_noTimeText[];                // 0x003EBDA0 L"-" (no time)
extern CgsID g_45B9B0;                  // 0x0045B9B0 the track of the race (FindTrackIndex)
extern CgsID g_44D678;                  // 0x0044D678 the car of the race (FindCrashEventIndex)
#define g_73E118 IN_OBJECT(g_world, 0x12f718, int *)  // 0x0073E118 money of the race (single player)
#define g_numNetResults IN_OBJECT(g_netSession, 0x30a80, int *)  // 0x005A3400 net result records
#define g_netResults IN_OBJECT(g_netSession, 0x30800, char (*)[])  // 0x005A3180 net result records (0x50 bytes, +0 id)

static __forceinline char *NetRecordOf(int id)
{
    for (int i = 0; i < g_numNetResults; i++)
        if (id == *(int *)(g_netResults + i * 0x50))
            return g_netResults + i * 0x50;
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

// FUNCTION: 0x000e4e10 FeFindRowSource
// The value text of results row `flag` for player `mode` (0/1): 1 best lap time, 2 takedowns (+0x68), 4 longest drift
// (+0x64), 8 longest oncoming (+0x5C), 0x10 crash money, 0x20 both players' crash money;
// *found = whether the player holds the record (the track's / car's five-entry tables in g_progress). Online the
// values come from the net result records. Null when the row has no value.
CFeSpriteDef * __stdcall FeFindRowSource(int flag, int mode, bool *found)
{
    CONV_EXPOSE(flag);                  // ONLY-MATCHING: the parameters are read from the stack
    unsigned short *result = 0;
    bool net = g_onlineStage;
    char *res;
    char *recA;
    char *recB = 0;
    if (net) {
        CB3StageLogic *gm = g_game.current->mode;
        if (gm->GetOnlineGameModeType() == 4 && (!NetAllPlayersFinished() || !((char *)g_game.current->mode)[0x73])) {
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
                    result = (unsigned short *)g_noTimeText;
            } else if (recA) {
                if (*(float *)(recA + 0x20) < FLT_MAX)
                    result = fe->AddTime(*(float *)(recA + 0x20));
                else
                    result = (unsigned short *)g_noTimeText;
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
        SEventRecords *car = ((SRecords *)&g_progress)->events + FindCrashEventIndex(g_44D678);
        switch (flag) {
        default:                        // must be the first case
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
    // Must stay one return for all rows. The 0x20 row can come here with result null and *found not written.
    return (CFeSpriteDef *)result;
}

// FUNCTION: 0x000e51f0
// The text id of the caption of results row `flag`.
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

// FUNCTION: 0x000e5270 ?AddRecordRows@CB3PostEventComponent@@QAEXXZ
// Adds a row for every flag bit (1..0x20) set in the front end request: type, text, sprite label and
// prompt sprite(s), and the second player's value beside it in a two-player game.
void CB3PostEventComponent::AddRecordRows()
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
            int row = m_numItems;
            SetRowType(row, 0, rowType);
            FeRowSetText(this, row, 0, g_textBank->strings[textId], 0.0f, g_k3A7964);
            FeRowLabel(primarySrc, this, row, 1, 1.0f, krLabelPlace);
            FeRowPrompt(primaryFlag, row, this, 2, 1);
        } else {
            SetupRecordRow(4, m_numItems, textId, secondarySrc, primarySrc, secondaryFlag, primaryFlag);
        }
        m_numItems++;
    }
}

// FUNCTION: 0x000e5390
// Page 0: the player's own figures of the race (lap time, distances, money, ...).
bool CB3PostEventComponent::PrepareRaceStats()
{
    Clear();
    m_page = 0;
    AddRecordRows();
    LayoutRows(0, m_numItems, krScoreColumnX,krPlaceInset, krPulseRowOutAnchorX);
    return true;
}
void FeRowRefreshItem(int index, CB3PostEventComponent *widget);

// FUNCTION: 0x000e53e0 ?PrepareStandingsEntry@CB3PostEventComponent@@QAEXHHH@Z
// Fills the row item `row` for the racer `racer` shown in the slot `slot`: place in the series, caption, name
// and the three sprites; the local player's item is selected.
void CB3PostEventComponent::PrepareStandingsEntry(int row, int racer, int slot)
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
    UpdateCountingNumber(0.0f, slot);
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
// Page 1: the standings of a series, one row per racer.
bool CB3PostEventComponent::PrepareSeriesStandings()
{
    Clear();
    int count = g_raceState.numRacers;
    m_page = 1;
    m_1c8[0x35] = 1;
    for (int i = 0; i < count; i++) {
        PrepareStandingsEntry(m_numItems, *((signed char *)&g_game + 0x2e0ba + i), i);
        m_numItems++;
    }
    LayoutRows(0, m_numItems, g_k398CC0, 44.0f, 0.0f);       // 44: must stay a plain number
    return true;
}
// ONLY-MATCHING: takes the address of these globals; the linker removes the array.
__declspec(selectany) void *volatile g_linkEscapeFeWidgets[] = { &g_graphicsManager.m_font, (void *)&krLabelPlace, &g_onlineStage };
bool ShowRaceResults(CB3PostEventComponent *w);      // 0xE6780
bool ShowResultStandings(CB3PostEventComponent *w);      // 0xE59A0

// Per-item arrays inside the 0x140 sprite block (place +0x1c0 bytes, score +0x180 and +0x1a0 ints).
static inline unsigned char *RowByte(CB3PostEventComponent *w, int off) { return (unsigned char *)w + off; }
static inline int *RowInt(CB3PostEventComponent *w, int off) { return (int *)((char *)w + off); }

// SetupResultRow calls CNetSession::FindSlot (0xFE590) and ShowResultStandings has a copy of it. inline_depth(0) must stay: it keeps the call.
#pragma inline_depth(0)
static __forceinline SNetSlot *LobbyFindSlot(int id) { return g_netSession.FindSlot(id); }
#pragma inline_depth()

// The copy, for ShowResultStandings.
static __forceinline SNetSlot *LobbyFindSlotInline(int id)
{
    for (int j = 0; j < g_netSession.m_numSlots; j++) {
        if (id == g_netSession.m_slots[j].id)
            return &g_netSession.m_slots[j];
    }
    return 0;
}

// SetRowType (0xE3F20) again, for the full-width bar (b = 4): the row's node, its bar and, for the types from 6 up, the
// dimmed second bar.
static __forceinline void SetRowTypeSplit(CB3PostEventComponent *w, int index, int a, int b)
{
    int layer = w->m_layer + 1;
    CFeRowItem *item = &w->m_items[index];
    float scale = 1.0f;
    CGt2dFrame *parent = (CGt2dFrame *)w->m_root;
    CGt2dFrame *n = FeAddChildRow(parent);
    // ONLY-MATCHING: equal arms
    if ((int)parent > 0)
        item->m_node = (int)n;
    else
        item->m_node = (int)n;
    FeResetRectRow((CFeSpriteDef *)item->m_node);
    w->m_1c8[index] = (signed char)a;
    w->m_1c8[8 + index] = (signed char)b;
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(item->m_node, layer);
    item->m_bar = spr;
    CVec2 sz(krRowFullWidth, krRowBarHeight);
    float k = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
    float ky = k * 19.0f;
    float kx = k * 38.0f;
    float inv = 1.0f / sz.x;
    CVec2 *invSize = &spr->invSize;     // must go through a pointer
    invSize->x = kx * inv * sz.y;
    invSize->y = ky * inv * sz.y;
    spr->pos = CVec2(krBarEndX, 0.0f) - CVec2(scale, 0.5f) * sz;
    spr->size = sz;
    spr->colour = g_feFade.m_white;
    spr->draw = (PFN_FeSpriteDraw)DrawSplitBar;
    if (a >= 6) {
        CFeSpriteDef *second = g_feFade.m_texDict.Alloc(item->m_node, w->m_layer);
        item->m_shadow = second;
        FeCopySprite(item->m_bar, second);
        item->m_shadow->colour = kRowShadowColour;
        item->m_bar->colour = kRowColour;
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

// FUNCTION: 0x000e5570 ?SetupResultRow@CB3PostEventComponent@@QAGXHHH@Z
// Sets up the result row item `row` for racer `racer` (result slot `slot`): a centre node, a bar sprite of the
// default row width and a second (copied) sprite, the racer's place and score from the lobby (online) or the
// race (offline), then the caption, the name text, the label and the place/score figures.
void __stdcall CB3PostEventComponent::SetupResultRow(int row, int slot, int racer)
{
    SetRowTypeSplit(this, row, 6, 4);
    bool isRacer = true;
    bool online = g_onlineStage;
    SNetSlot *lobbySlot;            // not set for the local player (`isRacer`)
    if (online) {
        CB3StageLogic *mode = g_game.current->mode;
        CNetPlayer *p = g_netSession.m_players[racer];
        int score;
        if (p) {
            int id = p->id;
            lobbySlot = LobbyFindSlot(id);
            if (lobbySlot) {
                score = lobbySlot->scoreChange;
                if (score < 0)
                    score = g_playerScore[racer];
            } else {
                score = g_playerScore[racer];
            }
            isRacer = false;
            RowByte(this, 0x1c0)[slot] = (unsigned char)PlaceByScore(score, id);
        } else {
            score = mode->GetTotalScore();
            RowByte(this, 0x1c0)[slot] = (unsigned char)PlaceByScore(score, g_netSession.m_localPlayerId);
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
    UpdateCountingNumber(0.0f, slot);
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

// FUNCTION: 0x000e59a0 ?ShowResultStandings@@YA_NPAVCB3PostEventComponent@@@Z
// Page 2: one row per racer in the order of the result (the lobby's players for an online race; one row per team in a
// team game), then puts the online players in the order of their total scores for the next time.
bool ShowResultStandings(CB3PostEventComponent *component)
{
    component->Clear();
    bool isOnline = g_onlineStage;
    int playerCount = g_netSession.m_numPlayers;
    if (!isOnline)
        playerCount = *((unsigned char *)&g_game + 0x2e183);
    component->m_page = 2;
    component->m_1c8[0x35] = 1;
    if (g_frontEndRequest.m_teams)
        playerCount /= 2;
    int i;
    if (isOnline) {
        for (i = 0; i < playerCount; i++) {
            component->SetupResultRow(component->m_numItems, i, (signed char)g_playerOrder[i]);
            component->m_numItems++;
        }
    } else {
        for (i = 0; i < playerCount; i++) {
            component->SetupResultRow(component->m_numItems, i, *((signed char *)&g_game + 0x2e178 + i));
            component->m_numItems++;
        }
    }
    if (isOnline) {
        CB3StageLogic *mode = g_game.current->mode;
        for (i = 0; i < playerCount; i++) {
            CNetPlayer *player = g_netSession.m_players[i];
            int playerId;
            int sortKey;
            if (player) {
                playerId = player->id;
                SNetSlot *slot = LobbyFindSlotInline(playerId);
                if (slot) {
                    sortKey = slot->scoreChange;
                    if (sortKey < 0)
                        sortKey = g_playerScore[i];
                } else {
                    sortKey = g_playerScore[i];
                }
            } else {
                playerId = g_netSession.m_localPlayerId;
                sortKey = mode->GetTotalScore();
            }
            g_playerOrder[PlaceByScore(sortKey, playerId)] = (unsigned char)i;
        }
    }
    component->LayoutRows(0, component->m_numItems, 232.0f, 38.0f, 0.0f);    // 232 (0x395BF0) and 38 (0x399654): other files' constants, must stay plain numbers
    return true;
}

// FUNCTION: 0x000e5b10 ?SetupFigureRow@CB3PostEventComponent@@QAEXHHHPAUCFeSpriteDef@@0@Z
// Sets item `index` up with a caption and one or two values, as SetupRecordRow without the prompts.
void CB3PostEventComponent::SetupFigureRow(int a, int index, int textIndex, CFeSpriteDef *spr, CFeSpriteDef *spr2)
{
    SetRowType(index, 1, a);
    FeRowSetText(this, index, 0, g_textBank->strings[textIndex], 0.0f, g_k3A7964);
    FeRowLabel(spr, this, index, 1, 1.0f, krLabelPlace);
    if (spr2)
        FeRowLabel(spr2, this, index, 2, 1.0f, -190.0f);
}
#define g_seriesTotalA IN_OBJECT(g_game, 0x2e0c0, int *)  // 0x004D5260 g_game+0x2E0C0 (OnRaceFinished adds the result's +0x4C)
#define g_seriesTotalB IN_OBJECT(g_game, 0x2e0c4, int *)  // 0x004D5264 g_game+0x2E0C4 (OnRaceFinished adds the result's +0x68)
#define g_739C60 IN_OBJECT(g_world, 0x12b260, char (*)[])  // 0x00739C60 the breaker state BreakerKind reads

static inline CFeSpriteDef *RowText(int id) { return (CFeSpriteDef *)g_textBank->strings[id]; }

// Must stay a wrapper: a direct call changes the registers of BreakerKind.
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

// FUNCTION: 0x000e5b90 ?FeFindRowSprite@@YGPAUCFeSpriteDef@@HPAVCB3PostEventComponent@@IH@Z
// The value text of RACE RESULTS row `bit` for player `mode`: 1 points (+0x4C; series total in a series),
// 2 the place name, 4 the time (+0x0C), 8 takedowns (+0x68; series total), 0x10 vehicle damage, 0x20 cash bonuses,
// 0x80 crash money (+0x84/+0x90/+0x98), 0x40 the multiplier, 0x100 both players' crash money, 0x200 vehicles totalled
// (+0x88). The row's
// tag word (w's shorts at 0xEC + index*2 + mode) starts at 0x400 and becomes `bit` when the row has no value;
// the text is then 0x9CC. Online the values come from the net result records.
// The repeated returns, and the tag written sometimes as `tag`, sometimes through `w`, must stay.
CFeSpriteDef * __stdcall FeFindRowSprite(int index, CB3PostEventComponent *w, unsigned bit, int mode)
{
    CONV_STACK(w);
    CONV_STACK(bit);
    CONV_STACK(mode);
    CFeSpriteDef *result = 0;
    char *recB = 0;
    bool net = g_onlineStage;
    int t = index * 2 + 0xEC;
    unsigned short *tag = (unsigned short *)w + (t + mode);
    *tag = 0x400;
    char *res;
    char *recA;
    UTF16 *buf;
    int v;
    if (net) {
        CB3StageLogic *gm = g_game.current->mode;
        if (gm->GetOnlineGameModeType() == 4 && (!NetAllPlayersFinished() || !((char *)g_game.current->mode)[0x73])) {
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
        recB = 0;                       // ONLY-MATCHING: it is 0 already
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
        {                               // must stay a copy of the end of case 0x200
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
                // ONLY-MATCHING: equal arms
                int offset = (mode == 0) * 0x27E0;
                b = *((unsigned char *)g_739C60 + 0x1CD4 + (offset ? offset : offset));
            }
        }
        // the success path must stay inside the test
        if (b != 0xFF) {
            unsigned char a;
            if (net) {
                if (mode == 0) {
                    if (res)
                        a = (unsigned char)res[0x94];
                    else {
                        ((unsigned short *)w)[t + mode] = (unsigned short)bit;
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

// Must stay a wrapper: a direct call from AddNextCarRows changes the registers of AddCountingRow.
static __forceinline void FeRowCarItem(CB3PostEventComponent *w, int a, int b, int index, int type, int textIndex)
{
    w->AddCountingRow(a, b, index, type, textIndex);
}

// FUNCTION: 0x000e6160 ?FeTextIdForBit@@YAHI@Z
// The text id of the caption of race results row `bit`.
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
    case 1:             // must stay a case of its own
        return 0x35e;
    }
}


// FUNCTION: 0x000e6200 ?AddRaceResultRows@CB3PostEventComponent@@QAEXXZ
// The row-adding pass for the second front-end request word: a names row first when the session
// has two players, then a row per set bit (type, text, sprite label, or the two-sprite variant).
void CB3PostEventComponent::AddRaceResultRows()
{
    if (g_frontEndRequest.m_twoPlayers || g_frontEndRequest.m_crashParty) {
        FeRowNames(4, this, m_numItems);
        m_numItems++;
    }
    for (unsigned bit = 1; bit < 0x400; bit <<= 1) {
        if (!(g_frontEndRequest.m_statRows & bit))
            continue;
        CFeSpriteDef *spr = FeFindRowSprite(m_numItems, this, bit, 0);
        if (!spr)
            continue;
        int textId = FeTextIdForBit(bit);
        CFeSpriteDef *spr2 = 0;
        if (g_frontEndRequest.m_twoPlayers)
            spr2 = FeFindRowSprite(m_numItems, this, bit, 1);
        if (!spr2) {
            int index = m_numItems;
            int type;                   // must be an if / else, not `? :`
            if (g_frontEndRequest.m_crashParty)
                type = 4;
            else
                type = 1;
            SetRowType(index, 1, type);
            FeRowSetText(this, index, 0, g_textBank->strings[textId], 0.0f, 30.0f);
            FeRowLabel(spr, this, index, 1, 1.0f, krLabelPlace);
        } else
            SetupFigureRow(4, m_numItems, textId, spr2, spr);
        m_numItems++;
    }
}

// Must stay a wrapper: a direct call from AddUnlockRow changes the registers of WStrFormat (0x1B2FF0), which FormatInt (0x589E0) calls.
static __forceinline void TallyCountText(const int *count, UTF16 *buf, const UTF16 *fmt)
{
    FormatInt(count, buf, fmt);
}

// Sets up a row's bar. The colour must be passed by reference: AddUnlockRow passes the bar's own colour.
static __forceinline void SetSplitBar(CFeSpriteDef *spr, const CVec2 &anchor, const CVec2 &pivot, const CVec2 &size,
                                      const CVec4 &colour)
{
    float k = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
    float ky = k * 19.0f;
    float kx = k * 38.0f;
    float inv = 1.0f / size.x;
    CVec2 *invSize = &spr->invSize;
    invSize->x = (kx * inv) * size.y;   // the parentheses must stay
    invSize->y = (ky * inv) * size.y;
    spr->pos = anchor - pivot * size;
    spr->size = size;
    spr->colour = colour;
    spr->draw = (PFN_FeSpriteDraw)DrawSplitBar;
}

// FUNCTION: 0x000e6320 ?AddUnlockRow@CB3PostEventComponent@@QAEXHHHH@Z
// Adds a tally row ("NEW CAR UNLOCKED", "%1 NEW .."): a centre node and a bar sprite of the default row width,
// then the text (a plain string for a count of 1, else textB with the count formatted in) centred
// at x=320 in a text sprite, and the bar resized to wrap that text (60 wider, 30 left of it).
void CB3PostEventComponent::AddUnlockRow(int index, int textA, int textB, int count)
{
    CFeRowItem *item = &m_items[index];
    int layer = m_layer + 1;
    item->m_node = (int)FeAddChildRow((CGt2dFrame *)m_root);
    FeResetRectRow((CFeSpriteDef *)item->m_node);
    m_1c8[index] = 3;
    m_1c8[8 + index] = 4;
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(item->m_node, layer);
    item->m_bar = spr;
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
    CFeSpriteDef *label = g_feFade.m_texDict.Alloc(item->m_node, m_layer + 2);
    item->m_sprites[0] = label;
    CVec2 labelPivot(0.5f, 0.5f);
    CVec2 labelPos(320.0f, 0.0f);
    ((CHudSprite *)label)->SetPromptText(g_graphicsManager.m_font, &labelPos, &labelPivot, &g_feFade.m_white, 1, 1, 0, krEndTextSize, text, 0, FLT_MAX);
    // The bar grows to the label's width plus 30 on each side; row y and height stay.
    // Must go through the item, without locals for the bar and the label.
    CVec2 pos = item->m_bar->pos;
    CVec2 size = item->m_bar->size;
    pos.x = item->m_sprites[0]->pos.x - krRowBarHeight;
    size.x = item->m_sprites[0]->size.x + krPromptInset;
    SetSplitBar(item->m_bar, pos, CVec2(0.0f, 0.0f), size, item->m_bar->colour);
}

// The tally counts (bytes, g_frontEndRequest+0x35C..0x363 = 0x463FD4..) and the counts already shown
// (ints, +0x368..0x384 = 0x463FE0..).
static inline int TallyCount(int i) { return g_frontEndRequest.m_count[i]; }
static inline int TallyUsed(int i) { return g_frontEndRequest.m_used[i]; }
// FUNCTION: 0x000e66b0 ?AddUnlockRows@CB3PostEventComponent@@QAEXXZ
// Adds a row for new cars, new events and new awards, for each that is not 0. The third one adds up the lists 0 to 5, without 3.
void CB3PostEventComponent::AddUnlockRows()
{
    int n = TallyCount(7) - TallyUsed(7);
    if (n > 0) {
        AddUnlockRow(m_numItems, 0x9BC, 0x9BD, n);
        m_numItems++;
    }
    n = g_frontEndRequest.m_numNewEvents;
    if (n > 0) {
        AddUnlockRow(m_numItems, 0x9BE, 0x9BF, n);
        m_numItems++;
    }
    n = TallyCount(0) - TallyUsed(0);
    n += TallyCount(1) - TallyUsed(1);
    n += TallyCount(2) - TallyUsed(2);
    n += TallyCount(4) - TallyUsed(4);
    n += TallyCount(5) - TallyUsed(5);
    if (n > 0) {
        AddUnlockRow(m_numItems, 0x9C0, 0x9C1, n);
        m_numItems++;
    }
}

// FUNCTION: 0x000e6780 ?ShowRaceResults@@YA_NPAVCB3PostEventComponent@@@Z
// Page 3, RACE RESULTS: the rows for what is new and the rows of the race's figures, in two blocks one above the other.
// In the crash modes the last row (the total) stands apart below the others.
bool ShowRaceResults(CB3PostEventComponent *comp)
{
    comp->Clear();
    float colX = krPulseRowOutAnchorX;
    int firstRow = comp->m_numItems;
    comp->m_page = 3;
    bool stackLastRow;
    if (g_frontEndRequest.m_twoPlayers) {
        comp->AddRaceResultRows();
        comp->LayoutRows(firstRow, comp->m_numItems, krFirstRowsY, krFirstRowsPitch, colX);
        firstRow = comp->m_numItems;
        comp->AddRecordRows();
        comp->LayoutRows(firstRow, comp->m_numItems, 330.0f, krTotalRowY, colX);     // 330 (0x38875C): another file's constant
        stackLastRow = g_frontEndRequest.m_crashEvent;
    } else {
        comp->AddUnlockRows();
        comp->LayoutSpreadRows(firstRow, comp->m_numItems, krScoreRowsY, krScoreRowsPitch, colX);
        firstRow = comp->m_numItems;
        if (g_frontEndRequest.m_recordRows & 0x10)
            comp->AddRecordRows();
        comp->AddRaceResultRows();
        comp->LayoutRows(firstRow, comp->m_numItems, krRowEndIndent, 44.0f, colX);
        stackLastRow = g_frontEndRequest.m_crashParty;
    }
    if (stackLastRow && comp->m_numItems > 1) {
        comp->LayoutRows(0, comp->m_numItems - 1, krFirstRowsY, krFirstRowsPitch, colX);
        int rowCount = comp->m_numItems;
        CFeSpriteDef *prevSprite = (CFeSpriteDef *)comp->m_items[rowCount - 2].m_node;
        CFeSpriteDef *lastSprite = (CFeSpriteDef *)comp->m_items[rowCount - 1].m_node;
        lastSprite->pos = CVec2(colX, prevSprite->pos.y + krTotalRowGap);
    }
    return true;
}

// Must stay a wrapper: direct calls from AddCountingRow and AddTotalWinsRow change the registers of AddPromptText.
static __forceinline void FeRowPromptText(CB3PostEventComponent *w, int index, float v, int a, int b)
{
    w->AddPromptText(index, v, a, b);
}

// FUNCTION: 0x000e68f0 ?AddTotalWinsRow@CB3PostEventComponent@@QAEXHMM@Z
// Adds the row "TOTAL WINS" at `n`, with a figure for each side: SetRowType(n, 4, 4) written out (a centre node and a
// full-width bar), then the two signed figures TeamCrashTally().m_numbers[1] and [0] as labels at offsets `b` and `a`.
void CB3PostEventComponent::AddTotalWinsRow(int n, float b, float a)
{
    int layer = m_layer + 1;
    CFeRowItem *item = &m_items[n];
    float scale = 1.0f;
    CGt2dFrame *node = FeAddChildRow((CGt2dFrame *)m_root);
    item->m_node = (int)node;
    FeResetRectRow((CFeSpriteDef *)item->m_node);
    m_1c8[n] = 4;
    m_1c8[8 + n] = 4;
    CFeSpriteDef *spr = g_feFade.m_texDict.Alloc(item->m_node, layer);
    item->m_bar = spr;
    CVec2 sz(krRowFullWidth, krPromptIndent);      // as in SetRowType (0xE3F20)
    float k = 1.0f / ((g_hudGridBottom - g_hudGridTop) * 32.0f);
    float ky = k * 19.0f;
    float kx = k * 38.0f;
    float inv = 1.0f / sz.x;
    CVec2 *invSize = &spr->invSize;     // must go through a pointer
    invSize->x = kx * inv * sz.y;
    invSize->y = ky * inv * sz.y;
    spr->pos = CVec2(krBarEndX, 0.0f) - CVec2(scale, 0.5f) * sz;     // must be one expression
    spr->size = sz;
    spr->colour = g_feFade.m_white;
    spr->draw = (PFN_FeSpriteDraw)DrawSplitBar;
    FeRowPromptText(this, n, 0.0f, 0, 0x9cd);
    {
        UTF16 *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        int v = TeamCrashTally().m_numbers[1];
        UTF16 *dst = text;              // must be set after the count is read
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

// FUNCTION: 0x000e6b70 ?ShowTotalWins@@YA_NPAVCB3PostEventComponent@@@Z
// Page 4: a row with the two names and below it TOTAL WINS, each figure centred under its name.
bool ShowTotalWins(CB3PostEventComponent *w)
{
    w->Clear();
    int row = w->m_numItems;
    w->m_page = 4;
    FeRowNames(4, w, row);
    int n = ++w->m_numItems;
    // the second sprite must have a local, the first must not
    CFeSpriteDef *s1 = w->m_items[row].m_sprites[1];
    w->AddTotalWinsRow(n, s1->size.x * 0.5f + s1->pos.x - (w->m_items[row].m_bar->size.x + w->m_items[row].m_bar->pos.x),
                  w->m_items[row].m_sprites[0]->size.x * 0.5f + w->m_items[row].m_sprites[0]->pos.x - FeRightEdge(w->m_items[row].m_bar));
    int end = ++w->m_numItems;
    w->LayoutRows(0, end, krSummaryRowsY, krSummaryRowsPitch, krPulseRowOutAnchorX);
    return true;
}

// FUNCTION: 0x000e6c40 ?SetupValueRow@CB3PostEventComponent@@QAEXHHPAUCFeSpriteDef@@H@Z
// Sets item `index` up as a row of type `type` with a caption and a value (`spr` is really the string); the type gives the
// width of the bar.
void CB3PostEventComponent::SetupValueRow(int type, int index, CFeSpriteDef *spr, int textIndex)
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

extern CVec4F g_zeroRowColour;              // 0x004A3490

// Must stay a wrapper: a direct call from AddCountingRow changes the registers of SetupValueRow and FeRowSetLabel (0xE4340).
static __forceinline void FeRowSetup(CB3PostEventComponent *w, int type, int index, CFeSpriteDef *spr, int textIndex)
{
    w->SetupValueRow(type, index, spr, textIndex);
}

// FUNCTION: 0x000e6cb0
// Sets item `index` up as a row whose number counts from a to b, then type and text; a type-0xB item gets
// two more coloured texts, "TARGET ACHIEVED" and "YOU HAVE WON A CAR!" (sprites 3 and 4).
void CB3PostEventComponent::AddCountingRow(int a, int b, int index, int type, int textIndex)
{
    m_140[index + 0x10] = (CFeSpriteDef *)a;       // +0x180
    m_140[index + 0x18] = (CFeSpriteDef *)b;       // +0x1A0
    UpdateCountingNumber(0.0f, index);
    FeRowSetup(this, type, index, m_140[index], textIndex);
    if (type == 0xb) {
        AddTargetAchievedText(index, 3, 1);
        FeRowPromptText(this, index, 0.0f, 4, 0xbf5);
        CFeRowItem *item = &m_items[index];
        item->m_sprites[3]->colour = g_zeroRowColour;
        item->m_sprites[4]->colour = g_zeroRowColour;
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

// CGt2dFrame::AddChild (0x1C1530) again, for FeRowRefreshItem.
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
    CFeSpriteDef *n = item->m_centre;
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
    CFeSpriteDef *sprite = item->m_bar;
    CVec2 anchor(sprite->size.x * 0.5f + sprite->pos.x, 0.0f);
    {
        CGt2dFrame *added = FeAddChildInlineOwn((CGt2dFrame *)item->m_node);
        CGt2dFrame *centre = added;     // ONLY-MATCHING: a copy
        item->m_centre = (CFeSpriteDef *)centre;
        centre->pos = anchor;
    }
    FeRowReparent(item, item->m_shadow);
    FeRowReparent(item, item->m_bar);
    FeRowReparent(item, item->m_sprites[0]);
    FeRowReparent(item, item->m_sprites[1]);
    FeRowReparent(item, item->m_sprites[2]);
    FeRowReparent(item, item->m_sprites[3]);
    sprite = item->m_centre;   // the centre node; must reuse `sprite`
    CFeSpriteDef *child4 = item->m_sprites[4];
    if (child4) {
        child4->pos = child4->pos - sprite->pos;
        *(CFeSpriteDef **)child4->m_38 = sprite;
    }
}

float g_feRowFadeA[2];                  // 0x004688A4 fade descriptor a row sprite points at (+0x2C) while it fades
float g_feRowFadeB[2];                  // 0x004688AC

// One value row of the summary: value, start 0, the value text (E7A70 formats it into m_140[idx]),
// type 7 (or `type`), the caption, the value label.
static __forceinline void FeSummaryRow(CB3PostEventComponent *w, int value, int textId, int type, int typeArg)
{
    int idx = w->m_numItems;
    w->Raw<int>(0x180 + idx * 4) = 0;
    w->Raw<int>(0x1a0 + idx * 4) = value;
    w->UpdateCountingNumber(0.0f, idx);
    CFeSpriteDef *spr = w->m_140[idx];
    w->SetRowType(idx, type, typeArg);
    FeRowSetText(w, idx, 0, g_textBank->strings[textId], 0.0f, g_k3A7964);
    FeRowLabel(spr, w, idx, 1, 1.0f, krLabelPlace);
}

// Must stay a wrapper: a direct call from AddSummaryScoreRows changes the registers of AddImage.
static __forceinline void FeRowBadge(CB3PostEventComponent *w, const CFeUVRect *uv, int index, int slot)
{
    w->AddImage(uv, index, slot);
}

// FUNCTION: 0x000e6f60 ?AddSummaryScoreRows@CB3PostEventComponent@@
// The score rows of the race summary for `mode` (0 = BURNOUT POINTS, 1 = TAKEDOWN BREAKDOWN, 2 = the money of a Crash
// event): the rows of the race, then a type-9 total row. In a two-player/online session only the total.
// The if / else of mode 2 and the early `break` of the others must stay.
void CB3PostEventComponent::AddSummaryScoreRows(int mode)
{
    CONV_ALIGN16_OBJ();
    // the request must be read as the global itself, not through a pointer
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
            total = g_frontEndRequest.m_vehicleDamage + g_frontEndRequest.m_cashBonuses;
            switch (g_frontEndRequest.m_crashFactor) {
            case 4: total /= 2; break;
            case 5: total *= 2; break;
            case 6: total *= 4; break;
            }
            FeSummaryRow(this, g_frontEndRequest.m_vehicleDamage, 0x9C3, 7, 2);
            m_numItems++;
            FeSummaryRow(this, g_frontEndRequest.m_cashBonuses, 0x9C4, 7, 2);
            m_numItems++;
            int idx = m_numItems;
            CFeSpriteDef *label = (CFeSpriteDef *)g_textBank->strings[FeTextIdForType(g_frontEndRequest.m_crashFactor)];
            SetRowType(idx, 8, 2);
            FeRowSetText(this, idx, 0, g_textBank->strings[0x2DC], 0.0f, g_k3A7964);
            FeRowLabel(label, this, idx, 1, 1.0f, krLabelPlace);
            m_numItems++;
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
        m_numItems++;
        row = m_numItems;
        FeSummaryRow(this, g_frontEndRequest.m_totals[5], 0x9E4, 7, 2);
        if (badge1)
            FeRowBadge(this, badge1, row, 2);
        m_numItems++;
        FeSummaryRow(this, g_frontEndRequest.m_totals[6], 0x9E5, 7, 2);
        m_numItems++;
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
            m_numItems++;
        }
        if (g_frontEndRequest.m_pointRows[1]) {
            FeSummaryRow(this, g_frontEndRequest.m_totals[1], 0x9DD, 7, 2);
            m_numItems++;
        }
        if (g_frontEndRequest.m_pointRows[2]) {
            FeSummaryRow(this, g_frontEndRequest.m_totals[2], 0x9DF, 7, 2);
            m_numItems++;
        }
        if (g_frontEndRequest.m_pointRows[3]) {
            FeSummaryRow(this, g_frontEndRequest.m_totals[3], 0x9DE, 7, 2);
            m_numItems++;
        }
        break;
    }
    }
    row = m_numItems;
    FeSummaryRow(this, total, 0x9DA, 9, 0);
    if (badge)
        FeRowBadge(this, badge, row, 2);
    FeRowRefreshItem(m_numItems, this);
    m_numItems++;
}

// Must stay a wrapper: a direct call from AddNextCarRows changes the registers of FindNextCar.
inline int FindNextCarInl(int cur, int lim, int cls)
{
    return FindNextCar(cur, lim, cls);
}

// One goal row of the summary: value, start, the value text (E7A70 formats it into m_140[idx]), type 10, the
// caption and the value label. FeSummaryRow above is the same with start 0 and a free type.
static __forceinline void FeGoalRow(CB3PostEventComponent *w, int value, int start, int textId)
{
    int idx = w->m_numItems;
    (&w->Raw<int>(0x180))[idx] = start;
    (&w->Raw<int>(0x1a0))[idx] = value;
    w->UpdateCountingNumber(0.0f, idx);
    CFeSpriteDef *spr = w->m_140[idx];
    w->SetRowType(idx, 10, 4);
    FeRowSetText(w, idx, 0, g_textBank->strings[textId], 0.0f, g_k3A7964);
    FeRowLabel(spr, w, idx, 1, 1.0f, krLabelPlace);
}

// FUNCTION: 0x000e7640 ?AddNextCarRows@CB3PostEventComponent@@QAEXH@Z
// Adds the "next car" rows of the summary for `mode` (0 points, 1 takedowns, 2 crash money): the player's total, which
// counts up from the value before the race, and the total at which the next car of that kind is unlocked, if there is one.
void CB3PostEventComponent::AddNextCarRows(int mode)
{
    CONV_ALIGN16_OBJ();
    int *req = (int *)&g_frontEndRequest;
    char *prof = (char *)g_profile;
    int lim;
    int cls;
    // ONLY-MATCHING: `mode = 0` in the default, which must fall into case 0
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
    FeRowRefreshItem(m_numItems, this);
    m_numItems++;
    if (cls > 0) {
        FeRowCarItem(this, cls, cls, m_numItems, 0xb, 0x9e0);
        FeRowRefreshItem(m_numItems, this);
        if (cls <= lim)
            m_1c8[0x36] = (signed char)m_numItems;
        m_numItems++;
    }
}

// FUNCTION: 0x000e78b0 ?PrepareSummary@CB3PostEventComponent@@QAE_NH@Z
// Pages 5 and 6: the summary for `mode` (page 6 is mode 2): the score rows above, the "next car" rows below, and the icon.
bool CB3PostEventComponent::PrepareSummary(int mode)
{
    Clear();
    int n = m_numItems;
    Raw<int>(0x200) = mode;
    m_page = (mode == 2) + 5;
    AddSummaryScoreRows(mode);
    LayoutRows(n, m_numItems, krUpperRowsY, krResultRowsPitch, krPulseRowOutAnchorX);
    n = m_numItems;
    AddNextCarRows(mode);
    LayoutRows(n, m_numItems, krLowerRowsY, krResultRowsPitch, krLeftRowsLeftX);
    n = m_numItems;
    SetRowType(n, 5, 2);
    m_items[n].m_bar->colour = g_zeroRowColour;
    AddMainIcon(n);
    m_numItems++;
    LayoutRows(n, m_numItems, krRowEndIndent, 0.0f, krPulseRowOutAnchorX);
    return true;
}
#define g_fe_74C144 IN_OBJECT(g_world, 0x13d744, unsigned short (*)[])  // 0x0074C144 (a racer-name-sized string slot after the race state)

// Must stay a helper: written out in FeRowSetNames the copy changes its stack frame.
static __forceinline void FeCopyColour(CVec4 *d, const CVec4 *s) { *d = *s; }

// FUNCTION: 0x000e79a0 ?FeRowSetNames@@YAXPAVCB3PostEventComponent@@HH@Z
// Sets item `index` up as a two-line entry: line 0 (slot 0, only when there are two) and line 1
// (slot 1) take the racers' names, or the front-end's two strings.
void FeRowSetNames(CB3PostEventComponent *w, int a, int index)
{
    w->SetRowType(index, 2, a);
    FeCopyColour(&w->m_items[index].m_bar->colour, &g_zeroRowColour);
    const unsigned short *first = 0;
    const unsigned short *second;
    if (g_onlineStage) {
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

// FUNCTION: 0x000e7a70 ?UpdateCountingNumber@CB3PostEventComponent@@QAEXMH@Z
// The counting number of item `index`, t from 0 (the old value, m_180) to 1 (the new value, m_1a0). Writes what is still
// to come as "+n" into the item's second buffer (page 1) and the value itself (money on pages 2 and 6) into the first;
// ticks while it counts.
void CB3PostEventComponent::UpdateCountingNumber(float t, int index)
{
    int value = Raw<int>(0x1a0 + index * 4);
    int diff = value - Raw<int>(0x180 + index * 4);
    int gained;
    float at = Abs(t);
    const float one = 1.0f;         // must be named and stand here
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
    if (m_page == 1) {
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
    switch (m_page) {
    case 2:
    case 6:
        FormatMoney(text, value);
        break;
    default:
        UTF16 *digits = text;           // must be a second pointer
        if (value < 0) {
            *text = g_minusSign;
            value = -value;
            // ONLY-MATCHING: equal arms
            digits = value > index ? text + 1 : text + 1;
        }
        PostDigits(digits, value, g_thousandSep);
        break;
    }
}

// FUNCTION: 0x000e7c40
// Row slide-in: derives the row's two fade values from how far `*slidePos` is behind the row's
// target (m_clock), plays the first-arrival cue once, and advances `*slidePos`.
void CB3PostEventComponent::AnimateNewRecordPrompt(float *slidePos, float *outFade, float *outOffset)
{
    float remaining = *(float *)&m_clock - *slidePos;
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
// Sets the alpha and the angle (+0x2C) of the two "new record" prompts of every type-0 row, in white.
void CB3PostEventComponent::SetNewRecordPrompts(float alpha, float scale)
{
    CVec4 c = g_feFade.m_white;
    c.w = alpha;
    for (int i = 0; i < m_numItems; i++) {
        if (m_1c8[i] == 0) {
            CFeSpriteDef *s = m_items[i].m_sprites[2];
            if (s) {
                s->m_2C = scale;
                s->colour = c;
            }
            s = m_items[i].m_sprites[4];
            if (s) {
                s->m_2C = scale;
                s->colour = c;
            }
        }
    }
}

// FUNCTION: 0x000e7e40
// Fades the whole table with the front end: white, with the fade's progress as alpha.
void CB3PostEventComponent::FadeTable()
{
    CVec4 c = g_feFade.m_white;
    c.w = g_feFade.m_progress;
    m_root->colour = c;
}


// FUNCTION: 0x000e7ea0 ?SlideRowsIn@CB3PostEventComponent@@QAEXM@Z
// Per-frame slide-in of the rows. Phases 2 and 5 advance the clock m_clock by dt and move each row in turn from
// krPulseRowOutAnchorX (0x0057198C) to 0, with a sound at the start and the end; phases 3 and 4 only fade the table.
void CB3PostEventComponent::SlideRowsIn(float dt)
{
    float prevTime;
    switch (g_feFade.m_phase) {
    case 2 :
    case 5 :
        if (m_1c8[0x3c] == 0) {
            float slideScale = krInvRowSpan;
            prevTime = *(float *)& m_clock;
            float rowStart = 0.0f;
            {
                unsigned char anyRowPending = false;
                *(float *)& m_clock += dt;
                {
                    int i = 0;
                    while (i < m_numItems) {
                        int *spritePtr = &m_items[i].m_node;
                        CVec2 pos = ((CFeSpriteDef *)* spritePtr)->pos;
                        if ((prevTime - rowStart) <= 0.0f) {
                            if (*(float *)& m_clock - rowStart >= 0.0f) {
                                PostEventCue141F90();
                            }
                        }
                        if ((prevTime - rowStart) <= krRowSlideTime) {
                            if ((*(float *)& m_clock - rowStart) >= krRowSlideTime) {
                                PostEventMoveCue();
                            }
                        }
                        pos.x = krPulseRowOutAnchorX + (slideScale * ClampF(*(float *)& m_clock - rowStart, 0.0f, krRowSlideTime)) * (0.0f - krPulseRowOutAnchorX);
                        ((CFeSpriteDef *)* spritePtr)->pos = pos;
                        rowStart += krRowSlideTime;
                        if (m_1c8[i] == 0)
                            anyRowPending = true;
                        i++;
                    }
                }
                if (anyRowPending) {
                    float a, b;
                    AnimateNewRecordPrompt(&rowStart, &a, &b);
                    SetNewRecordPrompts(b, a);
                }
            }
            m_1c8[0x3c] = *(float *)& m_clock > rowStart ? 1 : 0;
        }
        break;
    case 3 :
    case 4 :
        FadeTable();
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
    CFeSpriteDef *spr = item->m_sprites[slot];
    if (!spr)
        return;
    if (!text) {
        g_feFade.m_texDict.Free(w->m_layer + 2, spr);
        item->m_sprites[slot] = 0;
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
void CB3PostEventComponent::FindNextRowToMove(int count)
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

// FeCopySprite (0xD3CB0) again, for the loop of MoveItemLayers; its first copy is a call in the game.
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

// FUNCTION: 0x000e8260 ?MoveItemLayers@CB3PostEventComponent@@QAEXH_N@Z
// Moves the sprites of item `index` two layers up (`up`) or down: each is re-allocated on its new layer
// as a copy and the old one is freed. `inline` and noinline must both stay: they change the code of its caller UpdateStandings.
inline __declspec(noinline) void CB3PostEventComponent::MoveItemLayers(int index, bool up)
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
    CFeSpriteDef **slot = &item->m_bar;
    if (*slot) {
        CFeSpriteDef *newSprite = g_feFade.m_texDict.Alloc(*(int *)(*slot)->m_38, toFirstLayer);
        FeCopySprite(*slot, newSprite);
        g_feFade.m_texDict.Free(fromFirstLayer, *slot);
        *slot = newSprite;
    }
    slot = item->m_sprites;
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
    CFeSpriteDef *spr = item->m_bar;
    CFeSpriteDef **next = &item->m_centre;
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
// Swaps rows `a` and `b`: their type bytes, the 8 bytes their target positions (m_node) point at, the whole
// items, and the selection byte (+0x1FA) when it names one of them. The order `a + (int)this` must stay.
void CB3PostEventComponent::SwapRows(int a, int b)
{
    CFeRowItem *pa = &m_items[a];
    CFeRowItem *pb = &m_items[b];
    signed char *ta = (signed char *)(a + (int)this + 0x1c0);
    signed char *tb = (signed char *)(b + (int)this + 0x1c0);
    int t = *ta;
    *ta = *tb;
    *tb = (signed char)t;
    CVec2 tv = *(CVec2 *)pa->m_node;
    *(CVec2 *)pa->m_node = *(CVec2 *)pb->m_node;
    *(CVec2 *)pb->m_node = tv;
    CFeRowItem tmp = *pa;
    *pa = *pb;
    *pb = tmp;
    signed char *sel = (signed char *)this + 0x1fa;
    if (a == *sel)
        *sel = (signed char)b;
    else if (b == *sel)
        *sel = (signed char)a;
}


// FUNCTION: 0x000e84e0 ?UpdateStandings@CB3PostEventComponent@@QAEXM@Z
// Per-frame update of the standings (pages 1 and 2): pulses the player's row, counts the points up, then lets the rows
// change places one pair after the other until all are in the new order (m_1c8[0x30..0x35] = the flag bytes at
// +0x1F8..+0x1FD), with a sound for each.
// ONLY-MATCHING: the named constants, the volatile reads and the tests with equal arms.
void CB3PostEventComponent::UpdateStandings(float dt)
{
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
    if (g_feFade.m_phase < 2)
        return;
    if (g_feFade.m_phase > 4) {
        if (g_feFade.m_phase != 5)
            return;
    } else {
        FadeTable();
        return;
    }
    float c;
    if (m_1c8[0x3c] != 0) {
        if (m_1c8[0x32] < 0)
            return;
        float t = *(float *)&m_clock + dt;
        *(MATCH_VOLATILE float *)&m_clock = t;
        *(float *)&m_clock = t - (float)(int)t;
        float ph = *(float *)&m_clock * krBeatSpeed;
        ph = ph * kPulseDegrees;
        ph = ph * g_k3A1248;
        c = Cos(ph);
        m_items[m_1c8[0x32]].HighlightItem((kPulseTop - c) * kPulseHalf, 3);
        return;
    }
    float horizon = kStartTime;
    *(float *)&m_clock = *(float *)&m_clock + dt;
    if (m_page == 1) {
        dt = *(float *)&m_clock;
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
            m_items[m_1c8[0x32]].HighlightItem((kIntroTop - c) * kIntroHalf, 3);
            // ONLY-MATCHING: equal arms (0xE8675, 0xE8678)
            dt = (int)this > 0 ? *(MATCH_VOLATILE float *)&dt : *(MATCH_VOLATILE float *)&dt;
        }
        horizon = krIntroSpan;
    } else {
        dt = *(MATCH_VOLATILE float *)&dt;      // ONLY-MATCHING: read again (0xE868E)
    }
    if (m_1c8[0x35] != 0) {
        if (m_1c8[0x30] < 0) {
            float elapsed = dt;             // `dt` itself must take the difference
            dt = *(float *)&m_clock - horizon;
            float prog;
            CONV_STACK_ASM(prog);           // ONLY-MATCHING: `prog` stays on the stack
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
            for (int i = 0; i < m_numItems; i++) {
                UpdateCountingNumber(prog, i);
                FeRowUpdateText(i, (const unsigned short *)m_140[i], 1.0f, this, 3);
                // ONLY-MATCHING: equal arms
                if ((int)this > 0) {
                    if (m_page != 1)
                        continue;
                } else {
                    if (m_page != 1)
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
    while (*(float *)&m_clock > horizon) {
        FindNextRowToMove(m_numItems);
        if (m_1c8[0x31] < 0) {
            m_1c8[0x3c] = 1;
            if (m_1c8[0x32] >= 0)
                *(float *)&m_clock = 0.0f;
            return;
        }
        dt = *(float *)&m_clock - horizon;
        bool big = dt > kSwapTime;
        if (Raw<bool>(0x1fb) == big) {
            Raw<bool>(0x1fb) = !Raw<bool>(0x1fb);
            MoveItemLayers(m_1c8[0x31], Raw<bool>(0x1fb));
        }
        int i1 = m_1c8[0x31];
        int i0 = i1 - 1;
        if (big) {
            FeRowUpdateText(i1, g_textBank->strings[i0 + 0x24b], 0.0f, this, 0);
            FeRowUpdateText(i0, g_textBank->strings[i1 + 0x24b], 0.0f, this, 0);
            SwapRows(i1, i0);
            CentreItemY(i1, 0.0f);
            CentreItemY(i0, 0.0f);
            float left = *(float *)&m_clock - kSwapTime;
            m_1c8[0x31] = -1;
            *(float *)&m_clock = left;
        } else {
            float y1 = ((CFeSpriteDef *)m_items[i1].m_node)->pos.y;
            float y0 = ((CFeSpriteDef *)m_items[i0].m_node)->pos.y;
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

// Lerp for HighlightItem (0xE8A70). Only `a` must go through a pointer local; the Lerp of vec4.h does it for both.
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

// FUNCTION: 0x000e8a70 ?HighlightItem@CFeRowItem@@QAEXMH@Z
// Highlights one row item for `value` (0..1): grows it, moves its shadow away and blends the colours of the bar and of
// text `flag`. The first Lerp must be a call (0x340E0), the second must not.
void CFeRowItem::HighlightItem(float value, int flag)
{
    CONV_ALIGN_NEED();
    if (m_centre) {
        float s = value * krFlashGrowth + 1.0f;
        m_centre->size = CVec2(s, s);
    }
    if (m_shadow && m_bar) {
        float d = value * krFlashFade;
        m_shadow->pos = CVec2(m_bar->pos.x + d, m_bar->pos.y + d);
        m_bar->colour = LerpCall(kRowColour, g_feFade.m_white, value);
    }
    if (flag >= 0)
        m_sprites[flag]->colour = LerpSpillA(g_feFade.m_caption, kSelectedRowColour, value);
}

// FUNCTION: 0x000e8b70 ?SetItemsOfType@CB3PostEventComponent@@QAEXHMH@Z
// Highlights every item of a type.
void CB3PostEventComponent::SetItemsOfType(int type, float value, int flag)
{
    CONV_ALIGN_NEED();
    for (int i = 0; i < m_numItems; i++) {
        if (m_1c8[i] == type)
            m_items[i].HighlightItem(value, flag);
    }
}

static __forceinline float FeClamp04(float t) { return ClampF(t, 0.0f, 0.4f); }

// Must stay a wrapper: a direct call from UpdateSummary changes the registers of HighlightItem (0xE8A70), which SetItemsOfType (0xE8B70) calls.
static __forceinline void CallSetItemsOfType(CB3PostEventComponent *w, int type, float value, int flag)
{
    w->SetItemsOfType(type, value, flag);
}

// FUNCTION: 0x000e8bc0 ?UpdateSummary@CB3PostEventComponent@@QAEXH@Z
// Per-frame update of the summary rows (pages 5 and 6): phases 2..4 only fade the table; phase 5 runs the
// reveal clock m_clock: each row slides in 0.4 s after the previous one (swoosh cue), its value counts up, the
// coloured rows (types 5/10/11) pulse; the "next car" row (+0x1FE) grows in last. When the clock passes the
// end, +0x204 is set (the screen's A then leaves) and the clock restarts for the idle pulse of type-11 rows.
// The names and the number of the eight constants must stay, and `f` must be one variable for the whole function.
void CB3PostEventComponent::UpdateSummary(int arg)
{
    static const float kSummaryFirstRow = 0.4f;     // when the second row starts
    static const float kSummaryIdleHalf = 0.5f;     // the idle pulse of the type 11 rows
    static const float kSummaryDegrees = 360.0f;
    static const float kSummaryHalf = 0.5f;
    static const float kSummaryRowStep = 0.4f;      // from one row to the next
    static const float kSummaryPulseEnd = 2.0f;
    static const float kSummarySwapTime = 0.25f;    // the old car shrinks, the new one grows
    static const float kSummaryNoFade = -1.0f;
    struct Pair { float x, y; };    // an item's sprite position, copied whole (the game's stack round trip)
    Pair p;
    float dt = *(float *)&arg;
    float &clock = *(float *)&m_clock;
    if (g_feFade.m_phase < 2)
        return;
    if (g_feFade.m_phase > 4) {
        if (g_feFade.m_phase != 5)
            return;
    } else {
        FadeTable();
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
    float f;                        // how far the present row is in, 0..1; the first one must not use `k`
    f = FeClamp04(clock) * krInvRowSpan;
    float xB = (0.0f - krLeftRowsLeftX) * f + krLeftRowsLeftX;
    float xA = (0.0f - krPulseRowOutAnchorX) * f + krPulseRowOutAnchorX;
    float cursor = kSummaryFirstRow;
    for (int i = 0; i < m_numItems; i++) {
        if (m_1c8[i] == 5 || m_1c8[i] == 10 || m_1c8[i] == 11) {
            Pair *pos = *(Pair **)&m_items[i].m_node;
            p = *pos;
            p.x = m_1c8[i] == 5 ? xA : xB;
            *pos = p;
        }
    }

    for (int i = 0; i < m_numItems; i++) {
        // must be a pointer to this member, not to the row; `prev` below is counted back from it
        int *slot = &m_items[i].m_node;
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
                        if (m_page == 6) {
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
                        // must stay two statements, also below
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
                UpdateCountingNumber(c * k, i);
                FeRowUpdateText(i, (const unsigned short *)m_140[i], 1.0f, this, 1);
                cursor += kSummaryRowStep;
            }
            prev = (char *)slot - offsetof(CFeRowItem, m_node);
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
    for (int i = 0; i < m_numItems; i++) {
        if (m_1c8[i] != 10)
            continue;
        float *fade = 0;
        CFeRowItem *item = &m_items[i];
        float a = FeClamp04(clock - cursor);
        f = a * k;
        cursor += kSummaryRowStep;
        UpdateCountingNumber(f, i);
        FeRowUpdateText(i, (const unsigned short *)m_140[i], 1.0f, this, 1);
        if (f > 0.0f) {
            fade = g_feRowFadeA;
            fade[1] = kSummaryNoFade;
            float a2 = FeClamp04(clock - cursor);
            float b2 = FeClamp04(clock - cursor - dt);
            float f2 = a2 * k;
            cursor += kSummaryRowStep;
            if (f2 > 0.0f && f2 < 1.0f) {
                fade = g_feRowFadeA;        // ONLY-MATCHING: it is set already
                g_feRowFadeA[0] = f2;
            } else {
                g_feRowFadeA[0] = kSummaryNoFade;
            }
            if (f2 > 0.0f && b2 == 0.0f) {
                if (m_page == 6)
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
        AnimateNewRecordPrompt(&cursor, &outA, &outB);
        colour.w = outB;
        // must be looked up after the call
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
            *(CVec4 *)(*(char **)(item + 0x10) + 0x10) = g_zeroRowColour;
            *(CVec4 *)(*(char **)(item + 0x1C) + 0x10) = g_zeroRowColour;
            *(CVec4 *)(*(char **)(item + 0x20) + 0x10) = g_feFade.m_white;
        }
        cursor += kSummarySwapTime;
        CGt2dFrame *node = *(CGt2dFrame **)(item + 0xC);
        Pair sz = { scale, scale };
        *(Pair *)&node->size = sz;
        // the node must be read again, and `tint` declared before it is set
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

// FUNCTION: 0x000e9900 ?UpdateFrame@CB3PostEventComponent@@UAEXH@Z
// Widget slot 0 (per-frame update): calls the update of the open page (m_page).
void CB3PostEventComponent::UpdateFrame(int arg)
{
    CONV_ALIGN_NEED();
    switch (m_page) {
    case 0:
    case 3:
    case 4:
        SlideRowsIn(*(float *)&arg);
        return;
    case 1:
    case 2:
        UpdateStandings(*(float *)&arg);
        return;
    case 5:
    case 6:
        UpdateSummary(arg);
        return;
    }
    if (g_feFade.m_phase >= 2) {
        if (g_feFade.m_phase > 4) {
            if (g_feFade.m_phase == 5)
                Raw<char>(0x204) = 1;
        } else
            FadeTable();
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
        list->used = block->next ? block->next : 0;     // ONLY-MATCHING: the test changes nothing
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x000e99a0
// Widget slot 1: hands every item's sprite blocks (and the root node) back to their heaps.
void CB3PostEventComponent::Release()
{
    int layer = m_layer;
    m_active = false;
    if (Raw<char>(0x204) == 0 && Raw<char>(0x1fb) != 0) {
        MoveItemLayers(Raw<signed char>(0x1f9), false);
        Raw<char>(0x1fb) = 0;
    }
    int i = 0;
    void **p = (void **)((char *)this + 0x18);
    int l1 = layer + 1;                 // must be named; the layers below are counted from it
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
                bool raised = type == 0 && (j == 2 || j == 4);  // must be named and tested negated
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
    FeFreeRootNode(m_root);
    m_root = 0;
    m_recordText = 0;
}

struct SFeRowCell { int row, col; };    // a value cell of the results table

// FUNCTION: 0x000e9c50 ?RefreshMissingResults@@YGXPAVCB3PostEventComponent@@@Z
// Re-lays out the value text of every RACE RESULTS row that has none yet (tag word without 0x400):
// FeFindRowSprite fills the tag (back to 0x400 once the row has a text), then FeRowUpdateText draws it.
void __stdcall RefreshMissingResults(CB3PostEventComponent *w)
{
    if (w->m_active && w->m_page == 3) {
        SFeRowCell cell;                // ONLY-MATCHING: the column is a struct member
        for (int i = 0; i < w->m_numItems; i++) {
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

#include "core/startvalue.h"
#include "core/vec2init.h"
#include "core/vec4init.h"
CVec4F g_zeroRowColour(0.0f, 0.0f, 0.0f, 0.0f);              // 0x004A3490 the colour of the name rows and of a target that is reached
