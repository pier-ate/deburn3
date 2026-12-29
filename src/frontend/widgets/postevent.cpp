// CB3PostEventComponent: the results table after an event. Up to eight rows that slide in one after the other, each with a
// bar and up to five texts or icons: standings, points, takedowns, crash money, what was unlocked, the next car to win.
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
#include "game/b3game.h"
#include "track/racetasks.h"            // g_turnBasedChallenge
#include "frontend/feicons.h"
#include "frontend/fesprite.h"           // Draw2DTextA / Draw2DTextOutlineA
#include "frontend/raceresults.h"
#include "hud/timerwidget.h"            // FormatTitleText
#include "gamemodes/gamemode.h"
#include "gamemodes/onlinemodeglobals.h"
#include "net/netsession.h"
#include "cg1/fenode.h"
#include "camera/cartables.h"
#include <float.h>
#include "score/crashmessage.h"
#include "profile/calculateddata.h"
#include "render/graphicsmgr.h"
#include "cg1/twod.h"                   // g_2dCorners

// The file's own constants, in the game's order. The names of the calculated ones must stay: they set the order in memory.
// krResultNameX is the x of a name in the match standings, krTeamIconX and krResultIconX the x of the icons there (first and second of a
// team), krSeriesIconX in the series; krFlashShadowShift is how far a shadow moves, krValuePulseTime the time of one of the krValuePulseCount
// pulses, krLargeFactorValue of all. Some calculated ones have names that do not fit: krPulseRowOutAnchorX is the x at which the rows wait
// right of the screen, krLeftRowsLeftX the same on the left; krIconInvIntroTime and krIconInversePulseRampDuration are 1 / krCountTime and
// 1 / krRowSwapTime; kUpperUV is the picture of a new headline, kPulseSmallIconTextureInPixels that of a new signature takedown (as uv, not pixels).
#include "core/vec4init.h"
const float krRowInset         = 40.0f;
const float krWideRowWidth     = 480.0f;
const float krMediumRowWidth   = 380.0f;
extern const float g_k398378   = 340.0f;                 // 0x00398378 (the copy that all code reads)
#define krRowEndIndent g_k398378        // how much narrower a row's text is than the row
#define krLowerRowsCentreY g_k398378    // the height about which a shorter list is centred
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
const float krSeriesIconX        = 410.0f;
const float krResultIconX    = 370.0f;
const float krTeamIconX       = 270.0f;
extern const float g_k3983BC   = 294.0f;                 // 0x003983BC (the copy that all code reads)
#define krRaceStatsCentreY g_k3983BC
const float krResultNameX       = 60.0f;
const float krUnusedColumn     = 0.0f;
const float krRowSlideTime     = 0.4f;
const float krRowFadeTime      = 0.25f;
const float krRowFlashTime     = 0.2f;
const float krValuePulseTime   = 0.8f;
const float krValuePulseCount       = 2.0f;
const float krIconSwapTime     = 0.25f;
const float krNextCarPulseRate      = 1.0f;
const float krPulseRate        = 1.0f;
const float krPulseIntroTime   = 2.0f;
const float krRowTileWidth     = 38.0f;
const float krRowsLeft         = 232.0f;
const float krRacerNameX       = 90.0f;
const float krRowsCentreY      = 240.0f;
const float krRowsPitch        = 44.0f;
const float krRaceStatsRowsPitch       = 60.0f;
const float krPromptInset      = 60.0f;
const float krCountTime    = 1.0f;
const float krRowSwapTime    = 0.25f;
const float krIntroFallTime    = 0.25f;
const float krFirstRowsY       = 150.0f;
const float krFirstRowsPitch   = 34.0f;
const float krRecordRowsPitch        = 50.0f;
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
const float krFlashShadowShift        = 6.0f;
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
const float krRowStartTime = krIconSwapTime;                        // 0x00571A0C 0.25
const float krResultTurnRate = krTwoPi * 0.6f;                          // 0x00571AA4 3.76991
const float krValuePulseRate = 1.0f / krValuePulseTime;                       // 0x005719DC 1.25
const float krLargeFactorValue = krValuePulseTime * krValuePulseCount;       // 0x00571A80 1.6
const float krSwapFactor = 1.0f / krIconSwapTime;                       // 0x005719F0 4
const float krNextCarPulsesPerSecond = krNextCarPulseRate;                                 // 0x00571998 1
const float krPulsesPerSecond = krPulseRate;                                  // 0x00571990 1
const CVec2 kRowEndPadding(40.0f, 0.0f);                                // 0x004083D8
const CVec4F kRowColour(0.8f, 0.8f, 0.8f, 1.0f);                        // 0x004083E0
const CVec4F kRowShadowColour(0.0f, 0.0f, 0.0f, 0.4f);                  // 0x004083F0
const float krIntroSpan = krPulseIntroTime;                             // 0x00571A7C 2
const float krIconInvIntroTime = krCountTime;                       // 0x00571A50 1
const float krIconInversePulseRampDuration = 1.0f / krRowSwapTime;    // 0x00571A38 4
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
static __forceinline void PostEventPointsCountCue() { g_sfx.PlayPointsCount(); }
static __forceinline void PostEventTallySwooshCue() { g_sfx.PlayTallySwoosh(0.75f, 1.25992f); }
static __forceinline void PostEventMoveCue() { g_sfx.PlayVertical(); }
static __forceinline void PostEventTallyCountCue() { g_sfx.PlayTallyCount(); }
static __forceinline void PostEventSwooshCue() { g_sfx.PlaySwoosh(); }
static __forceinline void PostEventCashCue() { g_sfx.PlayCash(); }
static __forceinline void PostEventPointsMultiCue() { g_sfx.PlayPointsMulti(); }
static __forceinline void PlayTallyPointsTotal() { g_sfx.PlayPointsTotal(); }
static __forceinline void PostEventTakedownRowCue(int step) { g_sfx.PlayTakedownRow(step); }
#define g_pointsGlobeTexture IN_OBJECT(g_carSlots, 0x638, struct CTexture **)  // 0x00464650

#include "core/vec2init.h"
#include "core/vec4init.h"

#include "game/twoplayerwins.h"         // the two numbers of the row "TOTAL WINS" (0x004D4960)

#include "profile/records.h"

#include "fx/fxtypes.h"                 // MultiplierKind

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
// fades out with cos(params[0] * 90 degrees) (0x1C2080). `ctx` is a CFeRowTextCtx.
struct CFeRowTextCtx : public CFeTextCtx { const float *params; };      // +0x0C 0 = plain text
// The place and colour of the text, the start of its sprite.
struct CFeRowTextRect { CVec2 pos; CVec2 size; CVec4 colour; };
void DrawFeRowText(CFeSpriteDef *spr, void *ctx);   // 0xE3B70 (row text draw callback)
// FUNCTION: 0x000e3b70
void DrawFeRowText(CFeSpriteDef *spr, void *ctx)
{
    const float *params = ((CFeRowTextCtx *)ctx)->params;
    {
        CFeRowTextRect r = *(CFeRowTextRect *) spr;
        if (params && (params[1]) >= 0.0f) {
            // ONLY-MATCHING: `+=`, and the cast to double
            r.size += (r.size * params[1]) * (double)kFifth;
            r.pos += (spr->size - r.size) * 0.5f;
        }
        Draw2DTextOutlineA((CFeSpriteDef *) & r, (CFeTextCtx *) ctx);
        if (params && params[0] >= 0.0f) {
            // must stay two statements: the game multiplies by 90 first (0xE3CF3)
            float angle = params[0] * 9e+01f;
            angle *= kDegToRad;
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
    m_page = PAGE_RACE_STATS;
    for (int i = 0; i < 8; i++) {
        CFeRowItem *item = &m_items[i];
        item->m_bar = 0;
        item->m_shadow = 0;
        item->m_node = 0;
        item->m_centre = 0;
        m_rowTypes[i] = ROW_UNUSED;
        m_barKinds[i] = BAR_NONE;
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

// Gives a sprite's memory back to its layer in g_frontEndShared.m_spritePool.m_layers (0x557A4C).
static __forceinline void FreeSpriteLayer(void *mem, int layer)
{
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &g_frontEndShared.m_spritePool.m_layers[layer].blocks;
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
// Makes item `index` a row of type `type`: the row's node under the table's root and a bar whose width goes by `barKind`. Types from
// ROW_STANDING up, which can be highlighted, have a greyer bar and a black copy behind it as its shadow.
void CB3PostEventComponent::SetRowType(int index, int type, int barKind)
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
    m_rowTypes[index] = (signed char)type;
    m_barKinds[index] = (signed char)barKind;
    CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(item->m_node, layer);
    item->m_bar = spr;
    switch (barKind) {
    case BAR_NARROW:
        width = krNarrowRowWidth;
        break;
    case BAR_340:
        width = krRowEndIndent;
        break;
    case BAR_MEDIUM:
        width = krMediumRowWidth;
        break;
    case BAR_WIDE_CENTRE:
        width = krWideRowWidth;
        scale = 0.5f;
        centre = 320.0f;
        break;
    case BAR_FULL:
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
    spr->colour = g_frontEndShared.m_white;
    spr->draw = (PFN_FeSpriteDraw)DrawSplitBar;
    if (type >= ROW_STANDING) {
        CFeSpriteDef *second = g_frontEndShared.m_spritePool.Alloc(item->m_node, m_layer);
        item->m_shadow = second;
        FeCopySprite(item->m_bar, second);
        item->m_shadow->colour = kRowShadowColour;
        item->m_bar->colour = kRowColour;
    }
}

// FUNCTION: 0x000e41a0
// Gives item `index` a 22 high text (slot `slot`) in the selected colour. `scale` is its place along the bar, 0 = from the left
// end, 1 = up to the right end; `offset` moves it to the right.
void __fastcall FeRowSetText(CB3PostEventComponent *w, int index, int slot, const unsigned short *text, float scale, float offset)
{
    int layer = w->m_layer + 2;
    CFeRowItem *item = &w->m_items[index];
    CFeSpriteDef *ref = item->m_bar;
    float x = ref->pos.x;
    float width = ref->size.x;
    CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(item->m_node, layer);
    item->m_sprites[slot] = spr;
    CVec2 pivot(scale, 0.5f);
    CVec2 anchor(width * scale + x + offset, 0.0f);
    spr->SetupFontText(kTwentyTwo, g_graphicsManager.m_font, &anchor, &pivot, &g_frontEndShared.m_selected, text, g_2dTextDraw[2]);
    CFeTextScale ts = { kRowTextScale.x / spr->size.x, kRowTextScale.y / spr->size.y };
    spr->textScale = ts;
}

// FUNCTION: 0x000e4270 ?FeRowSetCaption@@YIXPAVCB3PostEventComponent@@HHH@Z
// Gives item `index` its place, 28 high, 20 from the bar's left end: `textId` 0..7 = "1st" to "8th".
void __fastcall FeRowSetCaption(CB3PostEventComponent *w, int index, int slot, int textId)
{
    int layer = w->m_layer + 2;
    CFeRowItem *item = &w->m_items[index];
    CFeSpriteDef *ref = item->m_bar;
    float x = ref->pos.x;
    CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(item->m_node, layer);
    item->m_sprites[slot] = spr;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(x + krCaptionGap, 0.0f);
    PFN_FeSpriteDraw draw = g_2dTextDraw[2];
    const unsigned short *text = g_textBank->strings[textId + TEXT_1ST];
    spr->SetupFontText(krCaptionTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_frontEndShared.m_caption, text, draw);
    CFeTextScale ts = { kRowTextScale.x / spr->size.x, kRowTextScale.y / spr->size.y };
    spr->textScale = ts;
}

// FUNCTION: 0x000e4340 ?FeRowSetLabel@@YIXPAVCB3PostEventComponent@@HPBGHMM@Z
// Gives item `index` a 36 high text (slot `slot`), mostly its value, `offset` right of the bar's right end (the callers' offsets
// are mostly negative, so it stands on the bar). `scale` is the pivot. `text` must stay the third parameter.
void __fastcall FeRowSetLabel(CB3PostEventComponent *w, int index, const unsigned short *text, int slot, float scale, float offset)
{
    if (!text)
        return;
    int layer = w->m_layer + 2;
    CFeRowItem *item = &w->m_items[index];
    CFeSpriteDef *ref = item->m_bar;
    float x = ref->pos.x;
    float width = ref->size.x;
    CFeSpriteDef *s = g_frontEndShared.m_spritePool.Alloc(item->m_node, layer);
    item->m_sprites[slot] = s;
    CVec2 pivot(scale, 0.5f);
    CVec2 anchor(width + x + offset, 0.0f);
    s->SetupFontText(krLabelTextSize, g_graphicsManager.m_font, &anchor, &pivot, &g_frontEndShared.m_caption, text, DrawFeRowText);
    CFeTextScale ts = { kRowTextScale.x / s->size.x, kRowTextScale.y / s->size.y };
    s->textScale = ts;
    *(int *)&s->drawParam = 0;
}

// FUNCTION: 0x000e4410 ?FeAddPromptSprite@@YGX_NPAVCB3PostEventComponent@@HHH@Z
// If `flag` is set (the value is a record), adds the word "RECORD" as sprite `dst` beside the value, sprite `src` of item
// `index`; it ends 50 before the value's right end.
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
    CHudSprite *spr = (CHudSprite *)g_frontEndShared.m_spritePool.Alloc(item->m_node, layer);
    item->m_sprites[dst] = (CFeSpriteDef *)spr;
    CVec2 pivot(1.0f, 0.7f);
    CVec2 pos(sw + x - krEndSpriteGap, y);
    spr->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_frontEndShared.m_white, 1, 1, 1, krEndTextSize, (const wchar_t *)w->m_recordText, 0, FLT_MAX);
}

// Must stay wrappers: direct calls change the registers of FeRowSetNames (0xE79A0) and FeRowSetLabel (0xE4340).
static __forceinline void FeRowNames(int barKind, CB3PostEventComponent *w, int index)
{
    FeRowSetNames(w, barKind, index);
}
static __forceinline void FeRowLabel(const unsigned short *text, CB3PostEventComponent *w, int index, int slot, float scale, float offset)
{
    FeRowSetLabel(w, index, text, slot, scale, offset);
}

#include "hud/prompttext.h"             // CPromptTextView, MeasurePromptText, PromptDrawPlain

// CHudSprite::SetPromptText (0x5AA60, src/hud/stylisedtext2d.cpp) as the game inlines it here: lays a
// prompt string out in a font, `height` high, shrunk to maxWidth, placed at pos - pivot * size.
static __forceinline void FeInlinePromptText(CFeSpriteDef *spr, CPromptTextView *view, CFont *font, const wchar_t *text, const CVec2 *pos,
                                             const CVec2 *pivot, const CVec4 *colour, int colourStyle, int sizeIndex, int type,
                                             float height, int ignoreSizeCodes, float maxWidth)
{
    view->font = font;
    view->text = text;
    view->colourStyle = (unsigned char)colourStyle;
    view->scale = 1.0f;
    view->progress = 0.0f;
    view->type = (char)type;
    view->whiteness = 0;
    view->ignoreSizeCodes = (unsigned char)ignoreSizeCodes;
    view->letterWidth = krPromptSizeTable[sizeIndex];
    CVec2 size;
    CVec2 unit(1.0f, 1.0f);
    int corners = MeasurePromptText(&unit, view);
    float widthFactor;
    if (corners > 0) {
        widthFactor = g_2dCorners[corners - 1].x - (0.5f - g_2dCorners[corners - 1].y) * 0.4f;     // the text's last corner
        if (widthFactor <= 0.0f)
            widthFactor = 1.0f;
    } else
        widthFactor = 1.0f;
    size.x = widthFactor * height;
    size.y = height;
    if (maxWidth < size.x) {
        float ratio = maxWidth / size.x;
        view->letterWidth *= ratio;
        widthFactor = ratio * widthFactor;
        size.x = maxWidth;
    }
    view->scale = 1.0f / widthFactor;
    PFN_FeSpriteDraw fn = 0;
    switch (type) {
    case PROMPTTYPE_STILL:
    case PROMPTTYPE_TURNING: fn = (PFN_FeSpriteDraw)PromptDrawPlain; break;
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
    unsigned short *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x40;
    FormatTitleText((wchar_t *) text, (const wchar_t *) g_textBank->strings[TEXT_TARGET_ACHIEVED], 0x40, false);
    CFeSpriteDef *refSprite = item->m_sprites[refSlot];
    float refX = refSprite->pos.x;
    CFeSpriteDef *sprite = g_frontEndShared.m_spritePool.Alloc(item->m_node, layer);
    item->m_sprites[slot] = sprite;
    CVec2 pivot(1.0f, 0.5f);
    CVec2 anchor(refX - krLabelGap, 0.0f);
    FeInlinePromptText(sprite, (CPromptTextView *)&sprite->invSize, g_graphicsManager.m_font, (const wchar_t *) text, &anchor, &pivot, &g_frontEndShared.m_white, PROMPTSTYLE_GOLD, 1, PROMPTTYPE_TURNING, krPromptTextSize, 0, FLT_MAX);
}

// A header has other names for three of this file's constants.
#pragma comment(linker, "/alternatename:?g_labelPlace@@3MA=?krLabelPlace@@3MB")             // 0x00571A54
#pragma comment(linker, "/alternatename:?g_pulseRowOutAnchorX@@3MA=?krPulseRowOutAnchorX@@3MB")     // 0x0057198C
#pragma comment(linker, "/alternatename:?g_leftRowsLeftX@@3MA=?krLeftRowsLeftX@@3MB")          // 0x005719D4


// FUNCTION: 0x000e46d0 ?AddPromptText@CB3PostEventComponent@@QAEXHMHH@Z
// Gives item `index` a 36 high prompt text on its bar, as sprite `slot`; `scale` is its place along the bar, 0 = left,
// 1 = right, 30 from either end.
void CB3PostEventComponent::AddPromptText(int index, float scale, int slot, int textId)
{
    int layer = 2 + m_layer;
    CFeRowItem *item = m_items + index;
    unsigned short *text = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x40;
    FormatTitleText((wchar_t *) text, (const wchar_t *) g_textBank->strings[textId], 0x40, false);
    CFeSpriteDef *ref = item->m_bar;
    float width = ref->size.x;
    float refX = ref->pos.x;
    CHudSprite *spr = (CHudSprite *) g_frontEndShared.m_spritePool.Alloc(item->m_node, layer);
    item->m_sprites[slot] = (CFeSpriteDef *) spr;
    CVec2 pivot(scale, 0.5f);
    CVec2 pos((width - krPromptInset) * scale + refX + 30.0f, 0.0f);
    spr->SetPromptText(g_graphicsManager.m_font, &pos, &pivot, &g_frontEndShared.m_white, 1, 1, 0, krLabelTextSize, (const wchar_t *) text, 0, FLT_MAX);
}

// FUNCTION: 0x000e47b0
// Gives item `index` a 64x64 picture centred on the left end of its bar, as slot `slot`; `uv` is its part of the texture.
void CB3PostEventComponent::AddImage(const CFeUVRect *uv, int index, int slot)
{
    int layer = m_layer + 2;
    CFeRowItem *item = &m_items[index];
    float x = item->m_bar->pos.x;
    CFeSprite *spr = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(item->m_node, layer);
    item->m_sprites[slot] = (CFeSpriteDef *)spr;
    CVec2 size(krIconWidth, krIconHeight);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 pos(x, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &g_frontEndShared.m_white, g_driverIconsTexture, &uv->uv0,
                  &uv->uv1, 0);
}

// FUNCTION: 0x000e4840
// The 128x128 globe at the left of the summary (pages 5 and 6), as the shadow sprite of item `index`; plays the intro sound.
void CB3PostEventComponent::AddMainIcon(int index)
{
    int layer = m_layer;
    CFeRowItem *item = &m_items[index];
    CFeSprite *spr = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(item->m_node, layer);
    item->m_shadow = (CFeSpriteDef *)spr;
    CVec2 size(k128, k128);
    CVec2 pivot(0.0f, 0.5f);
    CVec2 pos(kThirty, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &g_frontEndShared.m_white, g_pointsGlobeTexture,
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
    CFeSprite *spr = (CFeSprite *)g_frontEndShared.m_spritePool.Alloc(item->m_node, layer);
    item->m_sprites[slot] = (CFeSpriteDef *)spr;
    CVec2 size(krIconSymbolBreadth, krRowInset);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 pos(x, 0.0f);
    spr->SetImage(&pos, &pivot, &size, &g_frontEndShared.m_white, g_feIconSlotTextures[icon],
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

// FUNCTION: 0x000e4990 ?SetupRecordRow@CB3PostEventComponent@@QAEXHHHPBG0_N1@Z
// Sets item `index` up with a caption and a value, and an optional second value left of it, each with "RECORD" beside it when
// its flag is set.
void CB3PostEventComponent::SetupRecordRow(int barKind, int index, int textIndex, const unsigned short *value,
                               const unsigned short *value2, bool flag1, bool flag2)
{
    SetRowType(index, ROW_RECORD, barKind);
    FeRowSetText(this, index, 0, g_textBank->strings[textIndex], 0.0f, kThirty);
    FeRowLabel(value, this, index, 1, 1.0f, krLabelPlace);
    FeRowPrompt(flag1, index, this, 2, 1);
    if (value2) {
        FeRowLabel(value2, this, index, 3, 1.0f, -190.0f);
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
    CFeBlockList *blockList = &((CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode)->kids;
    CGt2dFrame *feRoot = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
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
    m_scanPos = -1;
    m_movingRow = -1;
    m_playerRow = -1;
    m_nextCarRow = -1;
    m_page = PAGE_EMPTY;
    m_numItems = 0;
    m_clock = 0.0f;
    m_finished = false;
    m_introDone = 0;
    m_raised = false;
    m_countValues = 0;
    unsigned short *textBuf = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x20;
    m_recordText = textBuf;
    FormatTitleText((wchar_t *)textBuf, (const wchar_t *)g_textBank->strings[TEXT_RECORD], 0x20, false);
    int i = 0;
    do {
        m_valueTexts[i] = 0;
        m_gainTexts[i] = 0;
        m_places[i] = 0;
        m_oldValues[i] = 0;
        m_newValues[i] = 0;
        i++;
    } while (i < 8);
    unsigned int *packedTail = (unsigned int *)m_tags;
    int j = 0;
    do {
        packedTail[j] = 0x4000400;
        j++;
    } while (j < 8);
}

// FUNCTION: 0x000e4ba0
// The text id of a Crash multiplier (ECrashFactor): "x4", "x2", "1/2", others "-".
int FeTextIdForType(int type)
{
    switch (type) {
    case CRASHFACTOR_FOUR:
        return TEXT_TIMES_4;
    case CRASHFACTOR_DOUBLE:
        return TEXT_TIMES_2;
    case CRASHFACTOR_HALF:
        return TEXT_HALF;
    }
    return TEXT_ROW_NOTHING;
}

// FUNCTION: 0x000e4bd0 ?LayoutRows@CB3PostEventComponent@@QAEXHHMMM@Z
// Stacks the root sprites of the items [first, last) at x `column`, `spacing` apart and centred on the height `centerY`.
void CB3PostEventComponent::LayoutRows(int first, int last, float centerY, float spacing, float column)
{
    if (first == last)
        return;
    float y = centerY - (float)(last - first - 1) * spacing * 0.5f;
    for (int i = first; i < last; i++) {
        CFeSpriteDef *root = (CFeSpriteDef *)m_items[i].m_node;
        root->pos = CVec2(column, y);
        y += spacing;
    }
}

// FUNCTION: 0x000e4cf0 ?LayoutSpreadRows@CB3PostEventComponent@@QAEXHHMMM@Z
// Lays out the items [beginIndex, endIndex) with LayoutRows, then moves the first row 40 to the left and the last row 40 to
// the right (20 each when there are only two).
void CB3PostEventComponent::LayoutSpreadRows(int beginIndex, int endIndex, float centerY, float spacing, float column)
{
    CFeRowItem *lastItem;
    CFeRowItem *firstItem;
    if (beginIndex != endIndex) {
        LayoutRows(beginIndex, endIndex, centerY, spacing, column);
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
extern CgsID g_recordsTrackId;                  // 0x0045B9B0 the track of the race (FindTrackIndex)
extern CgsID g_recordsCrashEventId;                  // 0x0044D678 the crash event (FindCrashEventIndex)
#define g_secondCrashScore IN_OBJECT(g_world, 0x12f718, int *)  // 0x0073E118 the second player's crash money, on one console
#define g_numNetResults IN_OBJECT(g_netSession, 0x30a80, int *)  // 0x005A3400 net result records
#define g_netResults IN_OBJECT(g_netSession, 0x30800, SNetPlayerResult (*)[])  // 0x005A3180 the players' results (CNetSession::m_results)

static __forceinline SNetPlayerResult *NetRecordOf(int id)
{
    for (int i = 0; i < g_numNetResults; i++)
        if (id == g_netResults[i].id)
            return &g_netResults[i];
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

// FUNCTION: 0x000e4e10 FeRecordRowText
// The value text of results row `flag` (ERecordRow) for `player`, 0 or 1 (online 1 is the player of the other console);
// *found = whether the player holds the record (the five best of the track or crash junction, in g_progress). Online the
// values come from the net result records. Null when the row has no value.
const unsigned short * __stdcall FeRecordRowText(int flag, int player, bool *found)
{
    CONV_EXPOSE(flag);                  // ONLY-MATCHING: the parameters are read from the stack
    unsigned short *result = 0;
    bool net = g_onlineStage;
    CB3FinishedScore *res;
    SNetPlayerResult *recA;
    SNetPlayerResult *recB = 0;
    if (net) {
        CB3StageLogic *gm = g_game.current->mode;
        if (gm->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE && (!NetAllPlayersFinished() || !((COnlineJointCrashMode *)g_game.current->mode)->m_resultsSent)) {
            recA = 0;
            res = 0;
        } else if (player == 1) {
            int id = -1;
            for (int i = 0; i < g_netSession.m_numPlayers; i++)
                if (g_netSession.m_players[i])
                    id = g_netSession.m_players[i]->id;
            res = 0;
            recA = NetRecordOf(id);
        } else {
            res = &g_raceState.racerPool[player].progress.finalScore;
            recA = 0;
            int id = -1;
            if (g_netSession.m_numPlayers == 2) {
                for (int i = 0; i < g_netSession.m_numPlayers; i++)
                    if (g_netSession.m_players[i])
                        id = g_netSession.m_players[i]->id;
                recB = NetRecordOf(id);
            }
        }
    } else {
        res = &g_raceState.racerPool[player].progress.finalScore;
        recA = 0;
    }
    CFeFrontEnd *fe = (CFeFrontEnd *)&g_frontEndShared;
    if (flag & 0xF) {
        STrackRecords *track = (STrackRecords *)&g_progress + FindTrackIndex(g_recordsTrackId);
        int kind;
        switch (flag) {
        case RECORDROW_BEST_LAP:
            if (res) {
                if (res->bestLapTime < FLT_MAX)
                    result = fe->AddTime(res->bestLapTime);
                else
                    result = (unsigned short *)g_noTimeText;
            } else if (recA) {
                if (recA->bestLapTime < FLT_MAX)
                    result = fe->AddTime(recA->bestLapTime);
                else
                    result = (unsigned short *)g_noTimeText;
            }
            kind = RECORDTABLE_LAP_TIME;
            break;
        case RECORDROW_TAKEDOWNS: {
            UTF16 *p = g_frontEndShared.m_strings.m_next;
            g_frontEndShared.m_strings.m_next += 0x10;
            result = p;
            int v;
            if (res)
                v = res->takedowns;
            else if (recA)
                v = recA->takedowns;
            else {
                kind = RECORDTABLE_TAKEDOWNS;
                break;
            }
            if (v < 0) {
                *p = g_minusSign;
                v = -v;
                p++;
            }
            PostDigits(p, v, 0);
            kind = RECORDTABLE_TAKEDOWNS;
            break;
        }
        case RECORDROW_DRIFT:
            if (res) {
                UTF16 *buf = g_frontEndShared.m_strings.m_next;
                g_frontEndShared.m_strings.m_next += 0x10;
                result = buf;
                FormatDistance(buf, res->driftBest);
            }
            kind = RECORDTABLE_DRIFT;
            break;
        case RECORDROW_ONCOMING:
            if (res) {
                UTF16 *buf = g_frontEndShared.m_strings.m_next;
                g_frontEndShared.m_strings.m_next += 0x10;
                result = buf;
                FormatDistance(buf, res->oncomingBest);
            }
            kind = RECORDTABLE_ONCOMING;
            break;
        default:
            return 0;
        }
        *found = RecordHeldBy(&track->tables[kind], player);
    } else {
        SEventRecords *car = ((SRecords *)&g_progress)->events + FindCrashEventIndex(g_recordsCrashEventId);
        switch (flag) {
        default:                        // must be the first case
            return 0;
        case RECORDROW_COMBINED_CASH: {
            if (player)
                return 0;
            int extra;
            if (net) {
                if (!recB)
                    break;
                extra = recB->crashTotal;
            } else
                extra = g_secondCrashScore;
            int money = res->crashTotal + extra;
            if (money == -1)
                break;
            result = fe->AddMoney(money);
            *found = HasResultFor(&car->results, 0);
            break;
        }
        case RECORDROW_CRASH_CASH:
            if (res)
                result = fe->AddMoney(res->crashTotal);
            else if (recA)
                result = fe->AddMoney(recA->crashTotal);
            *found = RecordHeldBy(&car->crashTotals, player);
            break;
        }
    }
    // Must stay one return for all rows. The 0x20 row can come here with result null and *found not written.
    return result;
}

// FUNCTION: 0x000e51f0
// The text id of the caption of results row `flag`.
int FeTextIdForFlag(int flag)
{
    switch (flag) {
    case RECORDROW_TAKEDOWNS:
        return TEXT_ROW_TAKEDOWNS;
    case RECORDROW_DRIFT:
        return TEXT_RANKING_LONGEST_DRIFT;
    case RECORDROW_ONCOMING:
        return TEXT_RANKING_LONGEST_ONCOMING;
    case RECORDROW_CRASH_CASH:
        return TEXT_ROW_CRASH_CASH;
    case RECORDROW_COMBINED_CASH:
        return TEXT_ROW_COMBINED_CRASH_CASH;
    case RECORDROW_BEST_LAP:
        return TEXT_ROW_BEST_LAP;
    }
    return TEXT_ROW_BEST_LAP;
}

// FUNCTION: 0x000e5270 ?AddRecordRows@CB3PostEventComponent@@QAEXXZ
// Adds a row for every bit (1..0x20) set in the front end request's m_recordRows: caption, value, "RECORD" beside a record,
// and in a two-player game the second player's value.
void CB3PostEventComponent::AddRecordRows()
{
    CONV_ALIGN_OBJ();
    for (unsigned flag = 1; flag < 0x40; flag <<= 1) {
        if (!(g_frontEndRequest.m_recordRows & flag))
            continue;
        bool primaryFlag = false;
        bool secondaryFlag = false;
        const unsigned short *primarySrc = FeRecordRowText(flag, 0, &primaryFlag);
        if (!primarySrc)
            continue;
        int textId = FeTextIdForFlag(flag);
        const unsigned short *secondarySrc = 0;
        if (g_frontEndRequest.m_twoPlayers)
            secondarySrc = FeRecordRowText(flag, 1, &secondaryFlag);
        if (!secondarySrc) {
            int barKind;
            if (flag & RECORDROW_CRASH_CASH)
                barKind = BAR_340;
            else if (flag & RECORDROW_COMBINED_CASH)
                barKind = BAR_MEDIUM;
            else
                barKind = BAR_WIDE_CENTRE;
            int row = m_numItems;
            SetRowType(row, ROW_RECORD, barKind);
            FeRowSetText(this, row, 0, g_textBank->strings[textId], 0.0f, kThirty);
            FeRowLabel(primarySrc, this, row, 1, 1.0f, krLabelPlace);
            FeRowPrompt(primaryFlag, row, this, 2, 1);
        } else {
            SetupRecordRow(BAR_FULL, m_numItems, textId, secondarySrc, primarySrc, secondaryFlag, primaryFlag);
        }
        m_numItems++;
    }
}

// FUNCTION: 0x000e5390
// The page with the player's own figures of the race (lap time, distances, money, ...).
bool CB3PostEventComponent::PrepareRaceStats()
{
    Clear();
    m_page = PAGE_RACE_STATS;
    AddRecordRows();
    LayoutRows(0, m_numItems, krRaceStatsCentreY, krRaceStatsRowsPitch, krPulseRowOutAnchorX);  // centred on height 294, 60 apart, right of the screen: SlideRowsIn brings them in
    return true;
}
void FeRowRefreshItem(int index, CB3PostEventComponent *widget);

// FUNCTION: 0x000e53e0 ?PrepareStandingsEntry@CB3PostEventComponent@@QAEXHHH@Z
// Fills row `row` for `racer`, who was number `slot` before this race: that place, his name, his points of then (they count up
// later) and his icon. The local player's row (racer 0) is the one that pulses.
void CB3PostEventComponent::PrepareStandingsEntry(int row, int racer, int slot)
{
    SetRowType(row, ROW_STANDING, BAR_WIDE_CENTRE);
    const CSeriesView *series = &g_game.series;
    int numRacers = g_raceState.numRacers;
    int place;
    for (place = 0; place < numRacers; place++) {
        if (series->order[place] == racer)
            goto found;
    }
    place = 0;
found:
    m_places[slot] = (signed char)place;
    m_oldValues[slot] = series->lastPoints[racer];
    m_newValues[slot] = series->points[racer];
    UpdateCountingNumber(0.0f, slot);
    FeRowSetCaption(this, row, 0, slot);
    FeRowSetText(this, row, 1, g_raceState.racers[racer]->progress.name, 0.0f, krRacerNameX);
    FeRowLabel(m_valueTexts[slot], this, row, 3, 1.0f, -kThirty);
    FeRowLabel(m_valueTexts[slot], this, row, 4, 1.0f, kThirty);
    FeRowIcon(this, row, racer, 2, krSeriesIconX);
    if (racer == 0) {
        m_playerRow = (signed char)row;
        FeRowRefreshItem((signed char)row, this);
    }
}

// FUNCTION: 0x000e54f0
// The page with the standings of a series, one row per racer.
bool CB3PostEventComponent::PrepareSeriesStandings()
{
    Clear();
    int count = g_raceState.numRacers;
    m_page = PAGE_SERIES_STANDINGS;
    m_countValues = 1;
    for (int i = 0; i < count; i++) {
        PrepareStandingsEntry(m_numItems, g_game.series.lastOrder[i], i);
        m_numItems++;
    }
    LayoutRows(0, m_numItems, k240, 44.0f, 0.0f);            // 44: must stay a plain number
    return true;
}
// ONLY-MATCHING: takes the address of these globals; the linker removes the array.
__declspec(selectany) void *volatile g_linkEscapeFeWidgets[] = { &g_graphicsManager.m_font, (void *)&krLabelPlace, &g_onlineStage };
bool ShowRaceResults(CB3PostEventComponent *w);      // 0xE6780
bool ShowResultStandings(CB3PostEventComponent *w);      // 0xE59A0

// SetupResultRow calls CNetSession::FindResult (0xFE590) and ShowResultStandings has a copy of it. inline_depth(0) must stay: it keeps the call.
#pragma inline_depth(0)
static __forceinline SNetPlayerResult *LobbyFindSlot(int id) { return g_netSession.FindResult(id); }
#pragma inline_depth()

// The copy, for ShowResultStandings.
static __forceinline SNetPlayerResult *LobbyFindSlotInline(int id)
{
    for (int j = 0; j < g_netSession.m_numResults; j++) {
        if (id == g_netSession.m_results[j].id)
            return &g_netSession.m_results[j];
    }
    return 0;
}

// SetRowType (0xE3F20) again, for the full-width bar (BAR_FULL): the row's node, its bar and, for the types from ROW_STANDING up,
// the bar's shadow.
static __forceinline void SetRowTypeSplit(CB3PostEventComponent *w, int index, int type, int barKind)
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
    w->m_rowTypes[index] = (signed char)type;
    w->m_barKinds[index] = (signed char)barKind;
    CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(item->m_node, layer);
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
    spr->colour = g_frontEndShared.m_white;
    spr->draw = (PFN_FeSpriteDraw)DrawSplitBar;
    if (type >= CB3PostEventComponent::ROW_STANDING) {
        CFeSpriteDef *second = g_frontEndShared.m_spritePool.Alloc(item->m_node, w->m_layer);
        item->m_shadow = second;
        FeCopySprite(item->m_bar, second);
        item->m_shadow->colour = kRowShadowColour;
        item->m_bar->colour = kRowColour;
    }
}

// The player's place in the crash tournament's order (0 when he isn't in it).
static __forceinline int RacerPlace(int racer)
{
    int count = g_turnBasedChallenge.m_numPlayers;
    for (int i = 0; i < count; i++)
        if (g_turnBasedChallenge.m_order[i] == racer)
            return i;
    return 0;
}

// FUNCTION: 0x000e5570 ?SetupResultRow@CB3PostEventComponent@@QAGXHHH@Z
// Fills row `row` for player or team `racer`, who was number `slot` before this event: a full-width bar, that place, the name,
// the money, which counts from the old total to the new one, and his icon (a team has two). The money and the new place come
// from the session (online) or from the crash tournament on one console.
void __stdcall CB3PostEventComponent::SetupResultRow(int row, int slot, int racer)
{
    SetRowTypeSplit(this, row, ROW_STANDING, BAR_FULL);
    // The money before and after this event, and the new place.
    bool isLocal = true;
    bool online = g_onlineStage;
    SNetPlayerResult *lobbySlot;            // not set for the local player (`isLocal`)
    if (online) {
        CB3StageLogic *mode = g_game.current->mode;
        CNetPlayer *player = g_netSession.m_players[racer];
        int score;
        if (player) {
            int id = player->id;
            lobbySlot = LobbyFindSlot(id);
            if (lobbySlot) {
                score = lobbySlot->totalScore;
                if (score < 0)
                    score = g_playerScore[racer];
            } else {
                score = g_playerScore[racer];
            }
            isLocal = false;
            m_places[slot] = (signed char)PlaceByScore(score, id);
        } else {
            score = mode->GetTotalScore();
            m_places[slot] = (signed char)PlaceByScore(score, g_netSession.m_localPlayerId);
        }
        int shown = g_playerScore[racer];
        m_oldValues[slot] = shown;
        if (score == 0) {
            m_newValues[slot] = shown;
        } else {
            shown = score;
            m_newValues[slot] = score;
        }
        g_playerScore[racer] = shown;
    } else {
        m_places[slot] = (signed char)RacerPlace(racer);
        int total = g_turnBasedChallenge.m_total[racer];
        m_newValues[slot] = total;
        m_oldValues[slot] = total - g_turnBasedChallenge.m_score[racer];
    }
    UpdateCountingNumber(0.0f, slot);
    // The place, the name (of the team, the player's own, one from the session, or "PLAYER1"), the money and the icon.
    FeRowSetCaption(this, row, 0, slot);
    int textIdx = racer;
    if (g_frontEndRequest.m_teams)
        textIdx += TEXT_TEAM_1;
    else
        textIdx += TEXT_PLAYER1;
    const UTF16 *text;
    if (online) {
        if (isLocal) {
            text = g_raceState.racerPool[0].progress.name;
        } else if (lobbySlot) {
            UTF16 *buf = g_frontEndShared.m_strings.m_next;
            g_frontEndShared.m_strings.m_next += 0x10;
            text = buf;
            Utf8ToUnicode(lobbySlot->name, buf, 0x10);
        } else {
            text = g_textBank->strings[TEXT_PENDING];
        }
    } else {
        text = g_textBank->strings[textIdx];
    }
    FeRowSetText(this, row, 1, text, 0.0f, krResultNameX);
    FeRowLabel(m_valueTexts[slot], this, row, 3, 1.0f, -kThirty);
    int icon = racer;
    if (g_frontEndRequest.m_teams) {
        icon = racer * 2;
        FeRowIcon(this, row, icon, 4, krTeamIconX);
        icon++;
    }
    FeRowIcon(this, row, icon, 2, krResultIconX);
}

// FUNCTION: 0x000e59a0 ?ShowResultStandings@@YA_NPAVCB3PostEventComponent@@@Z
// The standings of a match (PAGE_MATCH_STANDINGS): one row per player (per team in a team game) in the order before this event; UpdateStandings then moves the rows into
// the new order. Afterwards puts the online players in the order of their total scores for the next time.
bool ShowResultStandings(CB3PostEventComponent *component)
{
    component->Clear();
    bool isOnline = g_onlineStage;
    int playerCount = g_netSession.m_numPlayers;
    if (!isOnline)
        playerCount = g_turnBasedChallenge.m_numPlayers;
    component->m_page = CB3PostEventComponent::PAGE_MATCH_STANDINGS;
    component->m_countValues = 1;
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
            component->SetupResultRow(component->m_numItems, i, g_turnBasedChallenge.m_lastOrder[i]);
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
                SNetPlayerResult *slot = LobbyFindSlotInline(playerId);
                if (slot) {
                    sortKey = slot->totalScore;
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

// FUNCTION: 0x000e5b10 ?SetupFigureRow@CB3PostEventComponent@@QAEXHHHPBG0@Z
// Sets item `index` up with a caption and one or two values, as SetupRecordRow but without "RECORD".
void CB3PostEventComponent::SetupFigureRow(int barKind, int index, int textIndex, const unsigned short *value,
                                           const unsigned short *value2)
{
    SetRowType(index, ROW_FIGURE, barKind);
    FeRowSetText(this, index, 0, g_textBank->strings[textIndex], 0.0f, kThirty);
    FeRowLabel(value, this, index, 1, 1.0f, krLabelPlace);
    if (value2)
        FeRowLabel(value2, this, index, 2, 1.0f, -190.0f);
}

static inline const unsigned short *RowText(int id) { return g_textBank->strings[id]; }

// Must stay a wrapper: a direct call changes the registers of MultiplierKind.
static __forceinline int RowMultiplierKind(unsigned char a, unsigned char b)
{
    return MultiplierKind(&g_crashScore, a, b);
}

// A signed count into a 0x10-character slice of the screen text heap.
static UTF16 *RowCount(int v, UTF16 sep)
{
    UTF16 *buf = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x10;
    UTF16 *p = buf;
    if (v < 0) {
        *p++ = g_minusSign;
        v = -v;
    }
    PostDigits(p, v, sep);
    return buf;
}

// FUNCTION: 0x000e5b90 ?FeResultRowText@@YGPBGHPAVCB3PostEventComponent@@IH@Z
// The value text of RACE RESULTS row `bit` (EStatRow) for `player`, 0 or 1; in a series the points and the takedowns are those of
// all its races. The row's tag word (w's shorts at 0xEC + index*2 + player) starts at 0x400 and becomes `bit` when the row has no value;
// the text is then TEXT_ROW_NOTHING. Online the values come from the net result records.
// The repeated returns, and the tag written sometimes as `tag`, sometimes through `w`, must stay.
const unsigned short * __stdcall FeResultRowText(int index, CB3PostEventComponent *w, unsigned bit, int player)
{
    CONV_STACK(w);
    CONV_STACK(bit);
    CONV_STACK(player);
    const unsigned short *result = 0;
    SNetPlayerResult *recB = 0;
    bool net = g_onlineStage;
    int t = index * 2 + 0xEC;
    unsigned short *tag = (unsigned short *)w + (t + player);
    *tag = 0x400;
    // Where the figures are: `res` in the race on this console, `recA` in the session for the other player online (recB is the
    // partner of player 0). Both stay 0 until the players' results are in.
    CB3FinishedScore *res;
    SNetPlayerResult *recA;
    UTF16 *buf;
    int v;
    if (net) {
        CB3StageLogic *gm = g_game.current->mode;
        if (gm->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE && (!NetAllPlayersFinished() || !((COnlineJointCrashMode *)g_game.current->mode)->m_resultsSent)) {
            recA = 0;
            res = 0;
        } else if (player == 1) {
            int id = -1;
            for (int i = 0; i < g_netSession.m_numPlayers; i++)
                if (g_netSession.m_players[i])
                    id = g_netSession.m_players[i]->id;
            res = 0;
            recA = NetRecordOf(id);
        } else {
            res = &g_raceState.racerPool[player].progress.finalScore;
            recA = 0;
            int id = -1;
            if (g_netSession.m_numPlayers == 2) {
                for (int i = 0; i < g_netSession.m_numPlayers; i++)
                    if (g_netSession.m_players[i])
                        id = g_netSession.m_players[i]->id;
                recB = NetRecordOf(id);
            }
        }
    } else {
        res = &g_raceState.racerPool[player].progress.finalScore;
        recA = 0;
        recB = 0;                       // ONLY-MATCHING: it is 0 already
    }
    CFeFrontEnd *fe = (CFeFrontEnd *)&g_frontEndShared;
    switch (bit) {
    case STATROW_POINTS: {
        v = 0;
        buf = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x10;
        result = buf;
        if (g_frontEndRequest.m_grandPrix)
            v = g_game.series.totalPoints;
        else if (res)
            v = res->points;
        else if (recA)
            v = recA->crashTotal;
        UTF16 *p = buf;
        if (v < 0) {
            *p = g_minusSign;
            v = -v;
            p++;
        }
        PostDigits(p, v, g_thousandSep);
        break;
    }
    case STATROW_POSITION:
        return RowText(TEXT_CRASHES + res->rank);
    case STATROW_TIME:
        if (res)
            result = fe->AddTime(res->time);
        else if (recA)
            result = fe->AddTime(recA->time);
        else {
            *tag = (unsigned short)bit;
            return RowText(TEXT_ROW_NOTHING);
        }
        break;
    case STATROW_TAKEDOWNS:
        v = 0;
        buf = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x10;
        result = buf;
        if (g_frontEndRequest.m_grandPrix)
            v = g_game.series.totalTakedowns;
        else if (res)
            v = res->takedowns;
        else if (recA)
            v = recA->takedowns;
        {                               // must stay a copy of the end of STATROW_CARS_CRASHED
            UTF16 *p = buf;
            if (v < 0) {
                *p = g_minusSign;
                v = -v;
                p++;
            }
            PostDigits(p, v, 0);
        }
        break;
    case STATROW_VEHICLE_DAMAGE:
        if (res)
            result = fe->AddMoney(res->crashDamage);
        else if (recA)
            result = fe->AddMoney(recA->crashDamage);
        else {
            *tag = (unsigned short)bit;
            return RowText(TEXT_ROW_NOTHING);
        }
        break;
    case STATROW_CASH_BONUSES:
        if (res)
            result = fe->AddMoney(res->cashBonus);
        else if (recA)
            result = fe->AddMoney(recA->cashBonus);
        else {
            *tag = (unsigned short)bit;
            return RowText(TEXT_ROW_NOTHING);
        }
        break;
    case STATROW_MULTIPLIER: {
        // What the player and, in a team, his partner have picked up.
        unsigned char partnerPickups = 0;
        if (g_frontEndRequest.m_teams) {
            if (net) {
                if (player == 0) {
                    if (recB)
                        partnerPickups = recB->crashPickups;
                    else
                        goto fail40;
                } else
                    partnerPickups = g_raceState.racerPool[0].progress.finalScore.crashPickups;
            } else
            {
                // ONLY-MATCHING: equal arms
                int offset = (player == 0) * sizeof(CRacer);      // to the other player
                partnerPickups = *(&g_raceState.racerPool[0].progress.finalScore.crashPickups + (offset ? offset : offset));
            }
        }
        // the success path must stay inside the test
        if (partnerPickups != 0xFF) {
            unsigned char pickups;
            if (net) {
                if (player == 0) {
                    if (res)
                        pickups = res->crashPickups;
                    else {
                        ((unsigned short *)w)[t + player] = (unsigned short)bit;
                        return RowText(TEXT_ROW_NOTHING);
                    }
                } else if (recA)
                    pickups = recA->crashPickups;
                else
                    goto fail40;
            } else
                pickups = res->crashPickups;
            return RowText(FeTextIdForType(RowMultiplierKind(pickups, partnerPickups)));
        }
    fail40:
        *tag = (unsigned short)bit;
        return RowText(TEXT_ROW_NOTHING);
    }
    case STATROW_CRASH_CASH:
        if (res)
            result = fe->AddMoney(res->crashTotal);
        else if (recA)
            result = fe->AddMoney(recA->crashTotal);
        else {
            *tag = (unsigned short)bit;
            return RowText(TEXT_ROW_NOTHING);
        }
        break;
    case STATROW_COMBINED_CASH: {
        if (player != 0)
            return 0;
        int extra;
        if (net) {
            if (!recB) {
                ((unsigned short *)w)[t + player] = (unsigned short)bit;
                return RowText(TEXT_ROW_NOTHING);
            }
            if (!((COnlineJointCrashMode *)g_game.current->mode)->m_crashResultsSent) {
                ((unsigned short *)w)[t + player] = (unsigned short)bit;
                return RowText(TEXT_ROW_NOTHING);
            }
            extra = recB->crashTotal;
        } else
            extra = g_secondCrashScore;
        int money = res->crashTotal + extra;
        result = fe->AddMoney(money);
        break;
    }
    case STATROW_CARS_CRASHED: {
        buf = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x10;
        result = buf;
        if (res)
            v = res->carsCrashed;
        else if (recA)
            v = recA->carsCrashed;
        else {
            ((unsigned short *)w)[t + player] = (unsigned short)bit;
            return RowText(TEXT_ROW_NOTHING);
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
        return TEXT_ROW_BURNOUT_POINTS;
    case STATROW_POSITION:
        return TEXT_ROW_RACE_POSITION;
    case STATROW_TIME:
        return TEXT_ROW_TOTAL_TIME;
    case STATROW_TAKEDOWNS:
        return TEXT_ROW_TAKEDOWNS;
    case STATROW_VEHICLE_DAMAGE:
        return TEXT_ROW_VEHICLE_DAMAGE;
    case STATROW_CASH_BONUSES:
        return TEXT_ROW_CASH_BONUSES;
    case STATROW_MULTIPLIER:
        return TEXT_ROW_MULTIPLIERS;
    case STATROW_CRASH_CASH:
        return TEXT_ROW_CRASH_CASH;
    case STATROW_COMBINED_CASH:
        return TEXT_ROW_COMBINED_CRASH_CASH;
    case STATROW_CARS_CRASHED:
        return TEXT_ROW_VEHICLES_TOTALED;
    case STATROW_POINTS:    // must stay a case of its own
        return TEXT_ROW_BURNOUT_POINTS;
    }
}


// FUNCTION: 0x000e6200 ?AddRaceResultRows@CB3PostEventComponent@@QAEXXZ
// Adds the event's figures: with two players or in Crash Party a row with the names first, then a row for every bit set in the
// front end request's m_statRows, with one value or both players' values.
void CB3PostEventComponent::AddRaceResultRows()
{
    if (g_frontEndRequest.m_twoPlayers || g_frontEndRequest.m_crashParty) {
        FeRowNames(BAR_FULL, this, m_numItems);
        m_numItems++;
    }
    for (unsigned bit = 1; bit < 0x400; bit <<= 1) {
        if (!(g_frontEndRequest.m_statRows & bit))
            continue;
        const unsigned short *value = FeResultRowText(m_numItems, this, bit, 0);
        if (!value)
            continue;
        int textId = FeTextIdForBit(bit);
        const unsigned short *value2 = 0;
        if (g_frontEndRequest.m_twoPlayers)
            value2 = FeResultRowText(m_numItems, this, bit, 1);
        if (!value2) {
            int index = m_numItems;
            int type;                   // must be an if / else, not `? :`
            if (g_frontEndRequest.m_crashParty)
                type = BAR_FULL;
            else
                type = BAR_340;
            SetRowType(index, ROW_FIGURE, type);
            FeRowSetText(this, index, 0, g_textBank->strings[textId], 0.0f, 30.0f);
            FeRowLabel(value, this, index, 1, 1.0f, krLabelPlace);
        } else
            SetupFigureRow(BAR_FULL, m_numItems, textId, value2, value);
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
// Adds a row that says what is new: text `textA` for one thing, `textB` with the number in it for several, centred on the
// screen, on a bar 30 longer than the text at each end.
void CB3PostEventComponent::AddUnlockRow(int index, int textA, int textB, int count)
{
    CFeRowItem *item = &m_items[index];
    int layer = m_layer + 1;
    item->m_node = (int)FeAddChildRow((CGt2dFrame *)m_root);
    FeResetRectRow((CFeSpriteDef *)item->m_node);
    m_rowTypes[index] = ROW_UNLOCK;
    m_barKinds[index] = BAR_FULL;
    CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(item->m_node, layer);
    item->m_bar = spr;
    SetSplitBar(spr, CVec2(krBarEndX, 0.0f), CVec2(1.0f, 0.5f), CVec2(krRowFullWidth, krRowBarHeight), g_frontEndShared.m_white);
    const UTF16 *text;
    if (count == 1) {
        text = g_textBank->strings[textA];
    } else {
        UTF16 *buf = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x40;
        TallyCountText(&count, buf, g_textBank->strings[textB]);
        text = buf;
    }
    CFeSpriteDef *label = g_frontEndShared.m_spritePool.Alloc(item->m_node, m_layer + 2);
    item->m_sprites[0] = label;
    CVec2 labelPivot(0.5f, 0.5f);
    CVec2 labelPos(320.0f, 0.0f);
    ((CHudSprite *)label)->SetPromptText(g_graphicsManager.m_font, &labelPos, &labelPivot, &g_frontEndShared.m_white, 1, 1, 0, krEndTextSize, text, 0, FLT_MAX);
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
// Adds a row for new cars, new events and new awards, for each that is not 0.
void CB3PostEventComponent::AddUnlockRows()
{
    int n = TallyCount(NEWLIST_CARS) - TallyUsed(NEWLIST_CARS);
    if (n > 0) {
        AddUnlockRow(m_numItems, TEXT_NEW_CAR_UNLOCKED, TEXT_NEW_CARS_UNLOCKED, n);
        m_numItems++;
    }
    n = g_frontEndRequest.m_numNewEvents;
    if (n > 0) {
        AddUnlockRow(m_numItems, TEXT_NEW_EVENT_UNLOCKED, TEXT_NEW_EVENTS_UNLOCKED, n);
        m_numItems++;
    }
    n = TallyCount(NEWLIST_TARGETS) - TallyUsed(NEWLIST_TARGETS);
    n += TallyCount(NEWLIST_TARGET_GROUPS) - TallyUsed(NEWLIST_TARGET_GROUPS);
    n += TallyCount(NEWLIST_SIGNATURES) - TallyUsed(NEWLIST_SIGNATURES);
    n += TallyCount(NEWLIST_SPECIAL_GOLDS) - TallyUsed(NEWLIST_SPECIAL_GOLDS);
    n += TallyCount(NEWLIST_HEADLINES) - TallyUsed(NEWLIST_HEADLINES);
    if (n > 0) {
        AddUnlockRow(m_numItems, TEXT_NEW_AWARD_UNLOCKED, TEXT_NEW_AWARDS_UNLOCKED, n);
        m_numItems++;
    }
}

// FUNCTION: 0x000e6780 ?ShowRaceResults@@YA_NPAVCB3PostEventComponent@@@Z
// The results of one event (PAGE_RACE_RESULTS), in two blocks one above the other: with one player what is new, then the event's figures
// (after a crash event the crash money, which can be a record, first); with two the figures, then those that can be records. In a crash event for two and in Crash Party the last row stands apart.
bool ShowRaceResults(CB3PostEventComponent *comp)
{
    comp->Clear();
    float colX = krPulseRowOutAnchorX;
    int firstRow = comp->m_numItems;
    comp->m_page = CB3PostEventComponent::PAGE_RACE_RESULTS;
    bool stackLastRow;
    if (g_frontEndRequest.m_twoPlayers) {
        comp->AddRaceResultRows();
        comp->LayoutRows(firstRow, comp->m_numItems, krFirstRowsY, krFirstRowsPitch, colX);
        firstRow = comp->m_numItems;
        comp->AddRecordRows();
        comp->LayoutRows(firstRow, comp->m_numItems, 330.0f, krRecordRowsPitch, colX);     // 330 (0x38875C): another file's constant; rows 50 apart
        stackLastRow = g_frontEndRequest.m_crashEvent;
    } else {
        comp->AddUnlockRows();
        comp->LayoutSpreadRows(firstRow, comp->m_numItems, krScoreRowsY, krScoreRowsPitch, colX);
        firstRow = comp->m_numItems;
        if (g_frontEndRequest.m_recordRows & RECORDROW_CRASH_CASH)
            comp->AddRecordRows();
        comp->AddRaceResultRows();
        comp->LayoutRows(firstRow, comp->m_numItems, krLowerRowsCentreY, 44.0f, colX);     // centred on height 340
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
static __forceinline void FeRowPromptText(CB3PostEventComponent *w, int index, float scale, int slot, int textId)
{
    w->AddPromptText(index, scale, slot, textId);
}

// FUNCTION: 0x000e68f0 ?AddTotalWinsRow@CB3PostEventComponent@@QAEXHMM@Z
// Adds the row "TOTAL WINS" at `n`, with a figure for each side: SetRowType written out (the row's node and a
// full-width bar), then the two signed figures g_twoPlayerWins[1] on the right and [0] left of it, at these offsets from the
// bar's right end.
void CB3PostEventComponent::AddTotalWinsRow(int n, float rightOffset, float leftOffset)
{
    int layer = m_layer + 1;
    CFeRowItem *item = &m_items[n];
    float scale = 1.0f;
    CGt2dFrame *node = FeAddChildRow((CGt2dFrame *)m_root);
    item->m_node = (int)node;
    FeResetRectRow((CFeSpriteDef *)item->m_node);
    m_rowTypes[n] = ROW_TOTAL_WINS;
    m_barKinds[n] = BAR_FULL;
    CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(item->m_node, layer);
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
    spr->colour = g_frontEndShared.m_white;
    spr->draw = (PFN_FeSpriteDraw)DrawSplitBar;
    FeRowPromptText(this, n, 0.0f, 0, TEXT_TOTAL_WINS);
    {
        UTF16 *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x10;
        int v = g_twoPlayerWins[1];
        UTF16 *dst = text;              // must be set after the count is read
        if (v < 0) {
            v = -v;
            *dst++ = g_minusSign;
        }
        PostDigits(dst, v, 0);
        FeRowLabel(text, this, n, 1, 0.5f, rightOffset);
    }
    {
        UTF16 *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x10;
        int v = g_twoPlayerWins[0];
        UTF16 *dst = text;
        if (v < 0) {
            v = -v;
            *dst++ = g_minusSign;
        }
        PostDigits(dst, v, 0);
        FeRowLabel(text, this, n, 2, 0.5f, leftOffset);
    }
}

static inline float FeRightEdge(const CFeSpriteDef *s) { return s->size.x + s->pos.x; }

// FUNCTION: 0x000e6b70 ?ShowTotalWins@@YA_NPAVCB3PostEventComponent@@@Z
// PAGE_TOTAL_WINS: a row with the two names and below it TOTAL WINS, each figure centred under its name.
bool ShowTotalWins(CB3PostEventComponent *w)
{
    w->Clear();
    int row = w->m_numItems;
    w->m_page = CB3PostEventComponent::PAGE_TOTAL_WINS;
    FeRowNames(CB3PostEventComponent::BAR_FULL, w, row);
    int n = ++w->m_numItems;
    // the second sprite must have a local, the first must not
    CFeSpriteDef *rightName = w->m_items[row].m_sprites[1];
    w->AddTotalWinsRow(n, rightName->size.x * 0.5f + rightName->pos.x - (w->m_items[row].m_bar->size.x + w->m_items[row].m_bar->pos.x),
                  w->m_items[row].m_sprites[0]->size.x * 0.5f + w->m_items[row].m_sprites[0]->pos.x - FeRightEdge(w->m_items[row].m_bar));
    int end = ++w->m_numItems;
    w->LayoutRows(0, end, krSummaryRowsY, krSummaryRowsPitch, krPulseRowOutAnchorX);
    return true;
}

// FUNCTION: 0x000e6c40 ?SetupValueRow@CB3PostEventComponent@@QAEXHHPBGH@Z
// Sets item `index` up as a row of type `type` with a caption and a value; the type gives the width of the bar.
void CB3PostEventComponent::SetupValueRow(int type, int index, const unsigned short *value, int textIndex)
{
    int barKind;
    switch (type) {
    case ROW_TOTAL:
        barKind = BAR_NARROW;
        break;
    case ROW_GOAL:
    case ROW_NEXT_CAR:
        barKind = BAR_FULL;
        break;
    default:
        barKind = BAR_MEDIUM;
        break;
    }
    SetRowType(index, type, barKind);
    FeRowSetText(this, index, 0, g_textBank->strings[textIndex], 0.0f, kThirty);
    FeRowLabel(value, this, index, 1, 1.0f, krLabelPlace);
}

extern CVec4F g_zeroRowColour;              // 0x004A3490

// Must stay a wrapper: a direct call from AddCountingRow changes the registers of SetupValueRow and FeRowSetLabel (0xE4340).
static __forceinline void FeRowSetup(CB3PostEventComponent *w, int type, int index, const unsigned short *value, int textIndex)
{
    w->SetupValueRow(type, index, value, textIndex);
}

// FUNCTION: 0x000e6cb0
// Sets item `index` up as a row whose number counts from `from` to `to`. A ROW_NEXT_CAR also has "TARGET ACHIEVED"
// and "YOU HAVE WON A CAR!" (sprites 3 and 4), invisible until the car is won.
void CB3PostEventComponent::AddCountingRow(int from, int to, int index, int type, int textIndex)
{
    m_oldValues[index] = from;
    m_newValues[index] = to;
    UpdateCountingNumber(0.0f, index);
    FeRowSetup(this, type, index, m_valueTexts[index], textIndex);
    if (type == ROW_NEXT_CAR) {
        AddTargetAchievedText(index, 3, 1);
        FeRowPromptText(this, index, 0.0f, 4, TEXT_YOU_HAVE_WON_A_CAR);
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
        s->node = (CGt2dFrame *)n;
    }
}

// FUNCTION: 0x000e6d40 ?FeRowRefreshItem@@YAXHPAVCB3PostEventComponent@@@Z
// Gives item `index` a node at the middle of its bar and hangs all its sprites under it, so that HighlightItem can make the row
// grow about its middle.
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
        child4->node = (CGt2dFrame *)sprite;
    }
}

float g_feRowFadeA[2];                  // 0x004688A4 DrawFeRowText's params, which a text's drawParam points at: the echo and the pulse
float g_feRowFadeB[2];                  // 0x004688AC

// One value row of the summary: value, start 0, the value text (E7A70 formats it into m_valueTexts[idx]),
// the type, the caption, the value label.
static __forceinline void FeSummaryRow(CB3PostEventComponent *w, int value, int textId, int type, int barKind)
{
    int idx = w->m_numItems;
    w->m_oldValues[idx] = 0;
    w->m_newValues[idx] = value;
    w->UpdateCountingNumber(0.0f, idx);
    const unsigned short *text = w->m_valueTexts[idx];
    w->SetRowType(idx, type, barKind);
    FeRowSetText(w, idx, 0, g_textBank->strings[textId], 0.0f, kThirty);
    FeRowLabel(text, w, idx, 1, 1.0f, krLabelPlace);
}

// Must stay a wrapper: a direct call from AddSummaryScoreRows changes the registers of AddImage.
static __forceinline void FeRowBadge(CB3PostEventComponent *w, const CFeUVRect *uv, int index, int slot)
{
    w->AddImage(uv, index, slot);
}

// FUNCTION: 0x000e6f60 ?AddSummaryScoreRows@CB3PostEventComponent@@
// The score rows of the race summary for `mode` (ESummary): the rows of the race, then the total. In a two-player/online session
// only the total.
// The if / else of SUMMARY_CRASH and the early `break` of the others must stay.
void CB3PostEventComponent::AddSummaryScoreRows(int mode)
{
    CONV_ALIGN16_OBJ();
    // the request must be read as the global itself, not through a pointer
    const CFeUVRect *badge = 0;
    int total = 0;
    SProfileRecord *prof = (SProfileRecord *)g_profile;
    int row;
    switch (mode) {
    // The money of the crash: damage and bonuses, times the multiplier; an icon when a headline is new.
    case SUMMARY_CRASH:
        if (g_frontEndRequest.m_totalsOnly || g_frontEndRequest.m_online) {
            total = prof->crashDamage - g_frontEndRequest.m_prevCrashTotal;
        } else {
            if (g_frontEndRequest.m_count[NEWLIST_HEADLINES] - g_frontEndRequest.m_used[NEWLIST_HEADLINES] > 0)
                badge = &kUpperUV;
            total = g_frontEndRequest.m_vehicleDamage + g_frontEndRequest.m_cashBonuses;
            switch (g_frontEndRequest.m_crashFactor) {
            case CRASHFACTOR_HALF: total /= 2; break;
            case CRASHFACTOR_DOUBLE: total *= 2; break;
            case CRASHFACTOR_FOUR: total *= 4; break;
            }
            FeSummaryRow(this, g_frontEndRequest.m_vehicleDamage, TEXT_ROW_VEHICLE_DAMAGE, ROW_SCORE, BAR_MEDIUM);
            m_numItems++;
            FeSummaryRow(this, g_frontEndRequest.m_cashBonuses, TEXT_ROW_CASH_BONUSES, ROW_SCORE, BAR_MEDIUM);
            m_numItems++;
            int idx = m_numItems;
            const unsigned short *label = g_textBank->strings[FeTextIdForType(g_frontEndRequest.m_crashFactor)];
            SetRowType(idx, ROW_MULTIPLIER, BAR_MEDIUM);
            FeRowSetText(this, idx, 0, g_textBank->strings[TEXT_MULTIPLIER], 0.0f, kThirty);
            FeRowLabel(label, this, idx, 1, 1.0f, krLabelPlace);
            m_numItems++;
        }
        break;
    // The takedowns by kind; an icon beside the signature ones when one of them is new.
    case SUMMARY_TAKEDOWNS: {
        const CFeUVRect *badge1 = 0;
        if (g_frontEndRequest.m_totalsOnly || g_frontEndRequest.m_online) {
            total = prof->onlineTakedowns - g_frontEndRequest.m_prevTakedowns + g_calculatedData.m_offlineTakedowns;
            break;
        }
        if (g_frontEndRequest.m_count[NEWLIST_SIGNATURES] - g_frontEndRequest.m_used[NEWLIST_SIGNATURES] > 0)
            badge1 = &kPulseSmallIconTextureInPixels;
        int i = 0;
        do {
            total += g_frontEndRequest.m_totals[4 + i];
            i++;
        } while (i < 3);
        FeSummaryRow(this, g_frontEndRequest.m_totals[4], TEXT_ROW_AFTERTOUCH, ROW_SCORE, BAR_MEDIUM);
        m_numItems++;
        row = m_numItems;
        FeSummaryRow(this, g_frontEndRequest.m_totals[5], TEXT_ROW_SIGNATURE, ROW_SCORE, BAR_MEDIUM);
        if (badge1)
            FeRowBadge(this, badge1, row, 2);
        m_numItems++;
        FeSummaryRow(this, g_frontEndRequest.m_totals[6], TEXT_ROW_STANDARD, ROW_SCORE, BAR_MEDIUM);
        m_numItems++;
        break;
    }
    default:
        goto zero;
    // The Burnout points by source, those that this kind of event gives.
    case SUMMARY_POINTS:
    zero: {
        if (g_frontEndRequest.m_totalsOnly || g_frontEndRequest.m_online) {
            total = prof->burnoutPoints - g_frontEndRequest.m_prevPoints;
            break;
        }
        int j = 0;
        do {
            if (g_frontEndRequest.m_pointRows[j])
                total += g_frontEndRequest.m_totals[j];
        } while (++j < 4);
        if (g_frontEndRequest.m_pointRows[0]) {
            FeSummaryRow(this, g_frontEndRequest.m_totals[0], TEXT_ROW_TAKEDOWN_BONUS, ROW_SCORE, BAR_MEDIUM);
            m_numItems++;
        }
        if (g_frontEndRequest.m_pointRows[1]) {
            FeSummaryRow(this, g_frontEndRequest.m_totals[1], TEXT_ROW_AGGRESSIVE_DRIVING, ROW_SCORE, BAR_MEDIUM);
            m_numItems++;
        }
        if (g_frontEndRequest.m_pointRows[2]) {
            FeSummaryRow(this, g_frontEndRequest.m_totals[2], TEXT_ROW_CRASH_BONUS, ROW_SCORE, BAR_MEDIUM);
            m_numItems++;
        }
        if (g_frontEndRequest.m_pointRows[3]) {
            FeSummaryRow(this, g_frontEndRequest.m_totals[3], TEXT_ROW_DRIVING_SKILLS, ROW_SCORE, BAR_MEDIUM);
            m_numItems++;
        }
        break;
    }
    }
    row = m_numItems;
    FeSummaryRow(this, total, TEXT_ROW_TOTAL, ROW_TOTAL, BAR_NARROW);
    if (badge)
        FeRowBadge(this, badge, row, 2);
    FeRowRefreshItem(m_numItems, this);
    m_numItems++;
}

// Must stay a wrapper: a direct call from AddNextCarRows changes the registers of FindNextCar.
inline int FindNextCarInl(int before, int now, int unlockKind)
{
    return FindNextCar(before, now, unlockKind);
}

// One goal row of the summary: value, start, the value text (E7A70 formats it into m_valueTexts[idx]), type ROW_GOAL, the
// caption and the value label. FeSummaryRow above is the same with start 0 and a free type.
static __forceinline void FeGoalRow(CB3PostEventComponent *w, int value, int start, int textId)
{
    int idx = w->m_numItems;
    w->m_oldValues[idx] = start;
    w->m_newValues[idx] = value;
    w->UpdateCountingNumber(0.0f, idx);
    const unsigned short *text = w->m_valueTexts[idx];
    w->SetRowType(idx, CB3PostEventComponent::ROW_GOAL, CB3PostEventComponent::BAR_FULL);
    FeRowSetText(w, idx, 0, g_textBank->strings[textId], 0.0f, kThirty);
    FeRowLabel(text, w, idx, 1, 1.0f, krLabelPlace);
}

// FUNCTION: 0x000e7640 ?AddNextCarRows@CB3PostEventComponent@@QAEXH@Z
// Adds the "next car" rows of the summary for `mode` (ESummary): the player's total, which
// counts up from the value before the race, and the total at which the next car of that kind is unlocked, if there is one.
void CB3PostEventComponent::AddNextCarRows(int mode)
{
    CONV_ALIGN16_OBJ();
    CFrontEndRequest *req = &g_frontEndRequest;
    SProfileRecord *prof = (SProfileRecord *)g_profile;
    int total;
    int carTarget;                      // the total that wins the next car
    // ONLY-MATCHING: `mode = SUMMARY_POINTS` in the default, which must fall into that case
    switch (mode) {
    case SUMMARY_CRASH: {
        total = prof->crashDamage;
        int before = req->m_prevCrashTotal;
        FeGoalRow(this, total, before, TEXT_GLOBAL_CRASH_CASH_TOTAL);
        carTarget = FindNextCarInl(req->m_prevCrashTotal, total, CARUNLOCK_CRASH_DAMAGE);
        break;
    }
    case SUMMARY_TAKEDOWNS: {
        total = prof->onlineTakedowns + g_calculatedData.m_offlineTakedowns;
        int before = req->m_prevTakedowns;
        FeGoalRow(this, total, before, TEXT_GLOBAL_TAKEDOWN_TOTAL);
        carTarget = FindNextCarInl(req->m_prevTakedowns, total, CARUNLOCK_TAKEDOWNS);
        break;
    }
    default:
        mode = SUMMARY_POINTS;
    case SUMMARY_POINTS: {
        total = prof->burnoutPoints;
        int before = req->m_prevPoints;
        FeGoalRow(this, total, before, TEXT_GLOBAL_BURNOUT_POINTS_TOTAL);
        carTarget = FindNextCarInl(req->m_prevPoints, total, CARUNLOCK_POINTS);
        break;
    }
    }
    FeRowRefreshItem(m_numItems, this);
    m_numItems++;
    if (carTarget > 0) {
        FeRowCarItem(this, carTarget, carTarget, m_numItems, ROW_NEXT_CAR, TEXT_WIN_CAR_AT);
        FeRowRefreshItem(m_numItems, this);
        if (carTarget <= total)
            m_nextCarRow = (signed char)m_numItems;
        m_numItems++;
    }
}

// FUNCTION: 0x000e78b0 ?PrepareSummary@CB3PostEventComponent@@QAE_NH@Z
// PAGE_SUMMARY or, for SUMMARY_CRASH, PAGE_CRASH_SUMMARY: the summary for `mode` (ESummary): the score rows above, the "next car" rows below, and the icon.
bool CB3PostEventComponent::PrepareSummary(int mode)
{
    Clear();
    int n = m_numItems;
    m_summaryMode = mode;
    m_page = (mode == SUMMARY_CRASH) + 5;   // PAGE_SUMMARY; must stay a plain number
    AddSummaryScoreRows(mode);
    LayoutRows(n, m_numItems, krUpperRowsY, krResultRowsPitch, krPulseRowOutAnchorX);
    n = m_numItems;
    AddNextCarRows(mode);
    LayoutRows(n, m_numItems, krLowerRowsY, krResultRowsPitch, krLeftRowsLeftX);
    n = m_numItems;
    SetRowType(n, ROW_MAIN_ICON, BAR_MEDIUM);
    m_items[n].m_bar->colour = g_zeroRowColour;
    AddMainIcon(n);
    m_numItems++;
    LayoutRows(n, m_numItems, krLowerRowsCentreY, 0.0f, krPulseRowOutAnchorX);
    return true;
}
#define g_netCarName IN_OBJECT(g_world, 0x13d744, unsigned short (*)[])  // 0x0074C144 (a racer-name-sized string slot after the race state)

// Must stay a helper: written out in FeRowSetNames the copy changes its stack frame.
static __forceinline void FeCopyColour(CVec4 *d, const CVec4 *s) { *d = *s; }

// FUNCTION: 0x000e79a0 ?FeRowSetNames@@YAXPAVCB3PostEventComponent@@HH@Z
// Sets item `index` up as the row with the names above the columns of figures: slot 1 the right column, slot 0 the left one, only
// with two players (the first player is then on the left). In Crash Party they are "PLAYER1".."PLAYER8". The bar is invisible.
void FeRowSetNames(CB3PostEventComponent *w, int barKind, int index)
{
    w->SetRowType(index, CB3PostEventComponent::ROW_NAMES, barKind);
    FeCopyColour(&w->m_items[index].m_bar->colour, &g_zeroRowColour);
    const unsigned short *first = 0;
    const unsigned short *second;
    if (g_onlineStage) {
        second = g_raceState.racerPool[0].progress.name;
        if (g_frontEndRequest.m_twoPlayers) {
            first = second;
            second = g_netCarName;
        }
    } else if (g_frontEndRequest.m_crashParty) {
        int id = g_frontEndRequest.m_player;
        second = g_textBank->strings[id + TEXT_PLAYER1];
        if (g_frontEndRequest.m_twoPlayers) {
            first = second;
            second = g_textBank->strings[id + TEXT_PLAYER2];
        }
    } else {
        second = g_raceState.racerPool[0].progress.name;
        if (g_frontEndRequest.m_twoPlayers) {
            first = second;
            second = g_raceState.racerPool[1].progress.name;
        }
    }
    if (first)
        FeRowSetText(w, index, 0, first, 1.0f, -190.0f);
    FeRowSetText(w, index, 1, second, 1.0f, krLabelPlace);
}

// FUNCTION: 0x000e7a70 ?UpdateCountingNumber@CB3PostEventComponent@@QAEXMH@Z
// The counting number of item `index`, t from 0 (the old value) to 1 (the new value). Writes what is still
// to come as "+n" into the item's second buffer (in a series) and the value itself into the first;
// ticks while it counts.
void CB3PostEventComponent::UpdateCountingNumber(float t, int index)
{
    int value = m_newValues[index];
    int diff = value - m_oldValues[index];
    int toCome;
    float at = Abs(t);
    const float one = 1.0f;         // must be named and stand here
    if (at <= kNearZero) {
        toCome = diff;
    } else {
        toCome = (int)((one - t) * diff);
        toCome = Clamp(toCome, 0, diff);
    }
    value -= toCome;
    if (!m_valueTexts[index]) {
        UTF16 *heap = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x20;
        m_valueTexts[index] = heap;
    }
    UTF16 *text = m_valueTexts[index];
    if (t > 0.0f && one > t) {
        if (toCome > 1) {
            PostEventPointsCountCue();
        }
    }
    if (m_page == PAGE_SERIES_STANDINGS) {
        if (toCome <= 0) {
            m_gainTexts[index] = 0;
        } else {
            if (!m_gainTexts[index]) {
                UTF16 *heap = g_frontEndShared.m_strings.m_next;
                g_frontEndShared.m_strings.m_next += 0x20;
                m_gainTexts[index] = heap;
            }
            UTF16 *plus = m_gainTexts[index];
            *plus++ = g_plusSign;
            PostDigits(plus, toCome, g_thousandSep);
        }
    }
    switch (m_page) {
    case PAGE_MATCH_STANDINGS:
    case PAGE_CRASH_SUMMARY:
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
// The word "RECORD" appears once the rows are in: from the time since `*slidePos` works out its angle in radians (*angle, it
// turns to 0 in 0.25 seconds) and its alpha (*alpha, 0..1 in 0.2 seconds), plays a sound when it stands still, and moves
// `*slidePos` 0.25 seconds on.
void CB3PostEventComponent::AnimateNewRecordPrompt(float *slidePos, float *angle, float *alpha)
{
    float remaining = m_clock - *slidePos;
    float fadeIn = ClampF(remaining, 0.0f, krRowFadeTime);
    float fadeInDelayed = ClampF(remaining - 0.02f, 0.0f, krRowFadeTime);
    fadeIn = 1.0f - krInvRowInSeconds * fadeIn;
    if (fadeIn == 0.0f && 1.0f - krInvRowInSeconds * fadeInDelayed > 0.0f && !g_sfx.m_busy) {
        SfxPlayInline(0, SOUND_SELECT, 1.0f, 1.5f, false, kFifth);
        g_sfx.m_busy = 5;
    }
    *angle = krResultTurnRate * fadeIn;
    float offset = ClampF(remaining, 0.0f, kFifth);
    float offsetScale = krInvFlashLength;
    *alpha = offset * offsetScale;
    *slidePos += krRowStartTime;
}

// FUNCTION: 0x000e7db0
// Sets the alpha and the angle (sprite +0x2C) of the words "RECORD" of every ROW_RECORD, in white.
void CB3PostEventComponent::SetNewRecordPrompts(float alpha, float angle)
{
    CVec4 c = g_frontEndShared.m_white;
    c.w = alpha;
    for (int i = 0; i < m_numItems; i++) {
        if (m_rowTypes[i] == ROW_RECORD) {
            CFeSpriteDef *s = m_items[i].m_sprites[2];
            if (s) {
                s->drawParam = angle;
                s->colour = c;
            }
            s = m_items[i].m_sprites[4];
            if (s) {
                s->drawParam = angle;
                s->colour = c;
            }
        }
    }
}

// FUNCTION: 0x000e7e40
// Fades the whole table with the front end: white, with the fade's progress as alpha.
void CB3PostEventComponent::FadeTable()
{
    CVec4 c = g_frontEndShared.m_white;
    c.w = g_frontEndShared.m_progress;
    m_root->colour = c;
}


// FUNCTION: 0x000e7ea0 ?SlideRowsIn@CB3PostEventComponent@@QAEXM@Z
// Per-frame slide-in of the rows. While the screen is shown it advances the clock m_clock by dt and moves each row in turn from
// krPulseRowOutAnchorX (0x0057198C) to 0, with a sound at the start and the end; while it fades out it only fades the table.
void CB3PostEventComponent::SlideRowsIn(float dt)
{
    float prevTime;
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_FADE_IN :
    case CFrontEndShared::PHASE_SHOWN :
        if (!m_finished) {
            float slideScale = krInvRowSpan;
            prevTime = m_clock;
            float rowStart = 0.0f;
            {
                unsigned char anyRowPending = false;
                m_clock += dt;
                {
                    int i = 0;
                    while (i < m_numItems) {
                        int *spritePtr = &m_items[i].m_node;
                        CVec2 pos = ((CFeSpriteDef *)* spritePtr)->pos;
                        if ((prevTime - rowStart) <= 0.0f) {
                            if (m_clock - rowStart >= 0.0f) {
                                PostEventTallySwooshCue();
                            }
                        }
                        if ((prevTime - rowStart) <= krRowSlideTime) {
                            if ((m_clock - rowStart) >= krRowSlideTime) {
                                PostEventMoveCue();
                            }
                        }
                        pos.x = krPulseRowOutAnchorX + (slideScale * ClampF(m_clock - rowStart, 0.0f, krRowSlideTime)) * (0.0f - krPulseRowOutAnchorX);
                        ((CFeSpriteDef *)* spritePtr)->pos = pos;
                        rowStart += krRowSlideTime;
                        if (m_rowTypes[i] == ROW_RECORD)
                            anyRowPending = true;
                        i++;
                    }
                }
                if (anyRowPending) {
                    float angle, alpha;
                    AnimateNewRecordPrompt(&rowStart, &angle, &alpha);
                    SetNewRecordPrompts(alpha, angle);
                }
            }
            m_finished = m_clock > rowStart ? 1 : 0;
        }
        break;
    case CFrontEndShared::PHASE_FORWARD :
    case CFrontEndShared::PHASE_BACK :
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
        g_frontEndShared.m_spritePool.Free(w->m_layer + 2, spr);
        item->m_sprites[slot] = 0;
        return;
    }
    CVec2 size = spr->size;
    CVec2 pivot(scale, 0.5f);
    CVec2 anchor(size.x * scale + spr->pos.x, 0.0f);
    spr->SetupFontText(size.y, g_graphicsManager.m_font, &anchor, &pivot, &spr->colour, text, DrawFeRowText);
    CFeTextScale ts = { kRowTextScale.x / spr->size.x, kRowTextScale.y / spr->size.y };
    spr->textScale = ts;
    *(int *)&spr->drawParam = 0;
}

// FUNCTION: 0x000e81c0
// Advances the scan m_scanPos: finds the next position whose row (m_movingRow, negative while none) still stands
// further down.
void CB3PostEventComponent::FindNextRowToMove(int count)
{
    if (m_movingRow >= 0)
        return;
    while (m_scanPos < count) {
        signed char pos = m_scanPos;
        int j = pos;
        while (j < count) {
            if (m_places[j] == pos) {
                if (j != pos) {
                    if (g_sfx.m_cooldown == 0) {
                        SfxPlayInline(g_sfx.m_gameBank, SOUND_SWOOSH, 0.4f, 2.0f, true, 0.0f);
                        g_sfx.m_cooldown = 5;
                    }
                    m_movingRow = (signed char)j;
                    return;
                }
                break;
            }
            j++;
        }
        m_scanPos = pos + 1;
    }
    m_movingRow = -1;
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
        CFeSpriteDef *newSprite = g_frontEndShared.m_spritePool.Alloc((int)(*slot)->node, toFirstLayer);
        FeCopySprite(*slot, newSprite);
        g_frontEndShared.m_spritePool.Free(fromFirstLayer, *slot);
        *slot = newSprite;
    }
    slot = item->m_sprites;
    for (int remaining = 5; remaining != 0; remaining--, slot++) {
        if (*slot) {
            int parent = (int)(*slot)->node;
            CFeSpriteDef *newSprite = g_frontEndShared.m_spritePool.Alloc(parent, toRestLayer);
            FeCopySpriteInline(*slot, newSprite);
            g_frontEndShared.m_spritePool.FreeInline(*slot, fromRestLayer);
            *slot = newSprite;
        }
    }
}

// FUNCTION: 0x000e83c0
// Centres the bar and the texts and icons of an item vertically on y. Its shadow stays where it is.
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
// Swaps rows `a` and `b`: their places, the positions of their nodes, the items themselves, and m_playerRow when it names one
// of them. The order `a + (int)this` must stay.
void CB3PostEventComponent::SwapRows(int a, int b)
{
    CFeRowItem *pa = &m_items[a];
    CFeRowItem *pb = &m_items[b];
    signed char *placeA = (signed char *)(a + (int)this + offsetof(CB3PostEventComponent, m_places));
    signed char *placeB = (signed char *)(b + (int)this + offsetof(CB3PostEventComponent, m_places));
    int place = *placeA;
    *placeA = *placeB;
    *placeB = (signed char)place;
    CVec2 pos = *(CVec2 *)pa->m_node;
    *(CVec2 *)pa->m_node = *(CVec2 *)pb->m_node;
    *(CVec2 *)pb->m_node = pos;
    CFeRowItem tmp = *pa;
    *pa = *pb;
    *pb = tmp;
    signed char *sel = &m_playerRow;
    if (a == *sel)
        *sel = (signed char)b;
    else if (b == *sel)
        *sel = (signed char)a;
}


// FUNCTION: 0x000e84e0 ?UpdateStandings@CB3PostEventComponent@@QAEXM@Z
// Per-frame update of the standings (pages 1 and 2): pulses the player's row, counts the points up, then lets the rows
// change places one pair after the other until all are in the new order, with a sound for each.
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
    if (g_frontEndShared.m_phase < CFrontEndShared::PHASE_FADE_IN)
        return;
    if (g_frontEndShared.m_phase > CFrontEndShared::PHASE_BACK) {
        if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
            return;
    } else {
        FadeTable();
        return;
    }
    float wave;
    // Everything has been shown: only the player's row pulses.
    if (m_finished) {
        if (m_playerRow < 0)
            return;
        float t = m_clock + dt;
        *(MATCH_VOLATILE float *)&m_clock = t;
        m_clock = t - (float)(int)t;
        float angle = m_clock * krPulsesPerSecond;
        angle = angle * kPulseDegrees;
        angle = angle * kDegToRad;
        wave = Cos(angle);
        m_items[m_playerRow].HighlightItem((kPulseTop - wave) * kPulseHalf, 3);
        return;
    }
    // `horizon` is the time at which the next step begins. In a series the player's row pulses twice first (2 seconds).
    float horizon = kStartTime;
    m_clock = m_clock + dt;
    if (m_page == PAGE_SERIES_STANDINGS) {
        dt = m_clock;
        if (!(kIntroStart > dt) && m_introDone == 0) {
            float angle;
            if (krIntroSpan > dt) {
                angle = (dt - (float)(int)dt) * krPulsesPerSecond;
            } else {
                m_introDone = 1;
                angle = kIntroEndPhase;
            }
            angle = angle * kIntroDegrees;
            angle = angle * kDegToRad;
            wave = Cos(angle);
            m_items[m_playerRow].HighlightItem((kIntroTop - wave) * kIntroHalf, 3);
            // ONLY-MATCHING: equal arms (0xE8675, 0xE8678)
            dt = (int)this > 0 ? *(MATCH_VOLATILE float *)&dt : *(MATCH_VOLATILE float *)&dt;
        }
        horizon = krIntroSpan;
    } else {
        dt = *(MATCH_VOLATILE float *)&dt;      // ONLY-MATCHING: read again (0xE868E)
    }
    // For one second the values count up, with a sound while one of them changes.
    if (m_countValues != 0) {
        if (m_scanPos < 0) {
            float elapsed = dt;             // `dt` itself must take the difference
            dt = m_clock - horizon;
            float prog;
            CONV_STACK_ASM(prog);           // ONLY-MATCHING: `prog` stays on the stack
            if (dt > kFadeTime) {
                m_scanPos = 0;
                if (elapsed <= 1.0f) {
                    for (int k = 0; k < 8; k++)
                        if (m_oldValues[k] != m_newValues[k])
                            PostEventTallyCountCue();
                }
                prog = 1.0f;
            } else {
                float counted = ClampF(dt, 0.0f, 1.0f);
                float unused = ClampF(elapsed, 0.0f, 1.0f);
                (void)unused;
                if (counted > 0.0f && 1.0f > counted) {
                    for (int k = 0; k < 8; k++)
                        if (m_oldValues[k] != m_newValues[k])
                            PostEventTallyCountCue();
                }
                prog = counted * krIconInvIntroTime;
            }
            for (int i = 0; i < m_numItems; i++) {
                UpdateCountingNumber(prog, i);
                FeRowUpdateText(i, m_valueTexts[i], 1.0f, this, 3);
                // ONLY-MATCHING: equal arms
                if ((int)this > 0) {
                    if (m_page != PAGE_SERIES_STANDINGS)
                        continue;
                } else {
                    if (m_page != PAGE_SERIES_STANDINGS)
                        continue;
                }
                FeRowUpdateText(i, m_gainTexts[i], 1.0f, this, 4);
            }
            if (m_scanPos < 0)
                return;
        }
        horizon = horizon + 1.0f;
    }
    // Then a row that must move up changes places with the one above it, in a quarter of a second: it is raised to the upper
    // layers, both slide, and in the middle their places ("1st", "2nd") change too. None left = finished.
    horizon = horizon + kSwapTime;
    while (m_clock > horizon) {
        FindNextRowToMove(m_numItems);
        if (m_movingRow < 0) {
            m_finished = true;
            if (m_playerRow >= 0)
                m_clock = 0.0f;
            return;
        }
        dt = m_clock - horizon;
        bool swapped = dt > kSwapTime;
        if (m_raised == swapped) {
            m_raised = !m_raised;
            MoveItemLayers(m_movingRow, m_raised);
        }
        int moving = m_movingRow;
        int above = moving - 1;
        if (swapped) {
            FeRowUpdateText(moving, g_textBank->strings[above + TEXT_1ST], 0.0f, this, 0);
            FeRowUpdateText(above, g_textBank->strings[moving + TEXT_1ST], 0.0f, this, 0);
            SwapRows(moving, above);
            CentreItemY(moving, 0.0f);
            CentreItemY(above, 0.0f);
            float left = m_clock - kSwapTime;
            m_movingRow = -1;
            m_clock = left;
        } else {
            float movingY = ((CFeSpriteDef *)m_items[moving].m_node)->pos.y;
            float aboveY = ((CFeSpriteDef *)m_items[above].m_node)->pos.y;
            float sliding = ClampF(dt, 0.0f, kSwapTime);
            float share = sliding * krIconInversePulseRampDuration;
            float shift = (movingY - aboveY) * share;
            if (share >= 0.5f) {
                FeRowUpdateText(moving, g_textBank->strings[above + TEXT_1ST], 0.0f, this, 0);
                FeRowUpdateText(above, g_textBank->strings[moving + TEXT_1ST], 0.0f, this, 0);
            }
            CentreItemY(moving, 0.0f - shift);
            CentreItemY(above, shift);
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
// text `slot` (negative = none). The first Lerp must be a call (0x340E0), the second must not.
void CFeRowItem::HighlightItem(float value, int slot)
{
    CONV_ALIGN_NEED();
    if (m_centre) {
        float s = value * krFlashGrowth + 1.0f;
        m_centre->size = CVec2(s, s);
    }
    if (m_shadow && m_bar) {
        float shift = value * krFlashShadowShift;      // up to 6 to the right and down
        m_shadow->pos = CVec2(m_bar->pos.x + shift, m_bar->pos.y + shift);
        m_bar->colour = LerpCall(kRowColour, g_frontEndShared.m_white, value);
    }
    if (slot >= 0)
        m_sprites[slot]->colour = LerpSpillA(g_frontEndShared.m_caption, kSelectedRowColour, value);
}

// FUNCTION: 0x000e8b70 ?SetItemsOfType@CB3PostEventComponent@@QAEXHMH@Z
// Highlights every item of a type.
void CB3PostEventComponent::SetItemsOfType(int type, float value, int slot)
{
    CONV_ALIGN_NEED();
    for (int i = 0; i < m_numItems; i++) {
        if (m_rowTypes[i] == type)
            m_items[i].HighlightItem(value, slot);
    }
}

static __forceinline float FeClamp04(float t) { return ClampF(t, 0.0f, 0.4f); }

// Must stay a wrapper: a direct call from UpdateSummary changes the registers of HighlightItem (0xE8A70), which SetItemsOfType (0xE8B70) calls.
static __forceinline void CallSetItemsOfType(CB3PostEventComponent *w, int type, float value, int slot)
{
    w->SetItemsOfType(type, value, slot);
}

// FUNCTION: 0x000e8bc0 ?UpdateSummary@CB3PostEventComponent@@QAEXH@Z
// Per-frame update of the summary rows (PAGE_SUMMARY, PAGE_CRASH_SUMMARY): a fade only fades the table; while the screen is shown
// the clock m_clock runs: the icon and the lower rows slide in together in 0.4 s; then each score row slides in (0.4 s, a
// swoosh) and counts up (0.4 s more); then the player's total counts up; and when a car is won its row (m_nextCarRow) says so.
// When the clock passes the end, m_finished is set (the screen's A then leaves) and the clock restarts for the idle pulse of the
// next car's row.
// `cursor` is the time at which the step in hand begins; each step moves it on.
// The names and the number of the eight constants must stay, and `f` must be one variable for the whole function.
void CB3PostEventComponent::UpdateSummary(int arg)
{
    static const float kSummaryFirstRow = 0.4f;     // when the first score row starts
    static const float kSummaryIdleHalf = 0.5f;     // the idle pulse of the next car's row
    static const float kSummaryDegrees = 360.0f;
    static const float kSummaryHalf = 0.5f;
    static const float kSummaryRowStep = 0.4f;      // the length of each step: a row slides in, a number counts up
    static const float kSummaryPulseEnd = 2.0f;     // the number of pulses
    static const float kSummarySwapTime = 0.25f;    // the won car's row shrinks, and grows again with the other text
    static const float kSummaryNoFade = -1.0f;      // no echo, no pulse (DrawFeRowText)
    struct Pair { float x, y; };    // an item's sprite position, copied whole (the game's stack round trip)
    Pair p;
    float dt = *(float *)&arg;
    float &clock = m_clock;
    if (g_frontEndShared.m_phase < CFrontEndShared::PHASE_FADE_IN)
        return;
    if (g_frontEndShared.m_phase > CFrontEndShared::PHASE_BACK) {
        if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
            return;
    } else {
        FadeTable();
        return;
    }

    if (m_finished) {
        if (m_nextCarRow >= 0) {
            float t = clock + dt;
            *(MATCH_VOLATILE float *)&clock = t;
            clock = t - (float)(int)t;
            float angle = clock * krNextCarPulsesPerSecond;
            angle = angle * kSummaryDegrees;
            angle = angle * kDegToRad;
            float wave = Cos(angle);
            CallSetItemsOfType(this, ROW_NEXT_CAR, (1.0f - wave) * kSummaryIdleHalf, 1);
        }
        return;
    }

    // The icon slides in from the right and the lower rows from the left, all at once.
    float k = krInvRowSpan;
    CFeRowItem *prev = 0;
    int prevType;
    clock += dt;
    float f;                        // how far the present row is in, 0..1; the first one must not use `k`
    f = FeClamp04(clock) * krInvRowSpan;
    float goalX = (0.0f - krLeftRowsLeftX) * f + krLeftRowsLeftX;
    float iconX = (0.0f - krPulseRowOutAnchorX) * f + krPulseRowOutAnchorX;
    float cursor = kSummaryFirstRow;
    for (int i = 0; i < m_numItems; i++) {
        if (m_rowTypes[i] == ROW_MAIN_ICON || m_rowTypes[i] == ROW_GOAL || m_rowTypes[i] == ROW_NEXT_CAR) {
            Pair *pos = *(Pair **)&m_items[i].m_node;
            p = *pos;
            p.x = m_rowTypes[i] == ROW_MAIN_ICON ? iconX : goalX;
            *pos = p;
        }
    }

    // The score rows (`body`), one after the other: each slides in from the right and counts up; then a copy of its value grows
    // out of it and fades, with a sound, while the next row comes. The total's value pulses twice at the end.
    for (int i = 0; i < m_numItems; i++) {
        // must be a pointer to this member, not to the row; `prev` below is counted back from it
        int *slot = &m_items[i].m_node;
        bool body = !(m_rowTypes[i] == ROW_MAIN_ICON || m_rowTypes[i] == ROW_GOAL || m_rowTypes[i] == ROW_NEXT_CAR);
        if (body || prev) {
            float elapsed = FeClamp04(clock - cursor);
            float elapsedBefore = FeClamp04(clock - cursor - dt);      // the frame before
            f = elapsed * k;
            float shareBefore = elapsedBefore * k;
            cursor += kSummaryRowStep;
            if (body) {
                if (elapsedBefore == 0.0f && elapsed > 0.0f)
                    PostEventSwooshCue();
                Pair *pos = *(Pair **)slot;
                p = *pos;
                p.x = (0.0f - krPulseRowOutAnchorX) * f + krPulseRowOutAnchorX;
                *pos = p;
            }
            if (prev) {
                float *fade = 0;
                if (f > 0.0f) {
                    if (shareBefore == 0.0f) {
                        if (m_page == PAGE_CRASH_SUMMARY) {
                            switch (prevType) {
                            case ROW_MULTIPLIER: PostEventPointsMultiCue(); break;
                            case ROW_SCORE: case ROW_TOTAL: case ROW_GOAL: case ROW_NEXT_CAR: PostEventCashCue(); break;
                            default: PlayTallyPointsTotal(); break;
                            }
                        } else if (m_summaryMode == SUMMARY_TAKEDOWNS) {
                            PostEventTakedownRowCue(i);
                        } else {
                            PlayTallyPointsTotal();
                        }
                    }
                    if (f < 1.0f) {
                        fade = g_feRowFadeA;
                        g_feRowFadeA[0] = f;
                        g_feRowFadeA[1] = kSummaryNoFade;
                    }
                }
                if (!body) {
                    float pulse = ClampF(clock - (cursor - kSummaryRowStep), 0.0f, krLargeFactorValue) * krValuePulseRate;
                    if (pulse > 0.0f && pulse < kSummaryPulseEnd) {
                        if (!fade) {
                            fade = g_feRowFadeA;
                            g_feRowFadeA[0] = kSummaryNoFade;
                        }
                        // must stay two statements, also below
                        float angle = pulse * kSummaryDegrees;
                        angle *= kDegToRad;
                        fade[1] = (1.0f - Cos(angle)) * kSummaryHalf;
                    }
                    cursor += krLargeFactorValue - kSummaryRowStep;
                }
                *(float **)&prev->m_sprites[1]->drawParam = fade;
            }
        }
        if (body) {
            if (m_rowTypes[i] != ROW_MULTIPLIER) {
                float counting = FeClamp04(clock - cursor);
                UpdateCountingNumber(counting * k, i);
                FeRowUpdateText(i, m_valueTexts[i], 1.0f, this, 1);
                cursor += kSummaryRowStep;
            }
            prev = (CFeRowItem *)((char *)slot - offsetof(CFeRowItem, m_node));
            prevType = m_rowTypes[i];
        } else {
            prev = 0;
        }
    }

    // The highlight goes from the total of the event to the player's total of all events, which then counts up.
    float moved = FeClamp04(clock - cursor);
    f = moved * k;
    cursor += kSummaryRowStep;
    CallSetItemsOfType(this, ROW_TOTAL, 1.0f - f, 1);
    CallSetItemsOfType(this, ROW_GOAL, f, 1);
    for (int i = 0; i < m_numItems; i++) {
        if (m_rowTypes[i] != ROW_GOAL)
            continue;
        float *fade = 0;
        CFeRowItem *item = &m_items[i];
        float counting = FeClamp04(clock - cursor);
        f = counting * k;
        cursor += kSummaryRowStep;
        UpdateCountingNumber(f, i);
        FeRowUpdateText(i, m_valueTexts[i], 1.0f, this, 1);
        if (f > 0.0f) {
            fade = g_feRowFadeA;
            fade[1] = kSummaryNoFade;
            float elapsed = FeClamp04(clock - cursor);
            float elapsedBefore = FeClamp04(clock - cursor - dt);
            float echo = elapsed * k;       // the copy that grows and fades
            cursor += kSummaryRowStep;
            if (echo > 0.0f && echo < 1.0f) {
                fade = g_feRowFadeA;        // ONLY-MATCHING: it is set already
                g_feRowFadeA[0] = echo;
            } else {
                g_feRowFadeA[0] = kSummaryNoFade;
            }
            if (echo > 0.0f && elapsedBefore == 0.0f) {
                if (m_page == PAGE_CRASH_SUMMARY)
                    SfxPlayInline(g_sfx.m_frontEndBank, SOUND_P_CASH, 1.0f, 1.0f, false, kFifth);
                else
                    SfxPlayInline(g_sfx.m_frontEndBank, SOUND_P_TOTAL, 0.6f, 1.0f, true, 0.0f);
            }
        }
        *(float **)&item->m_sprites[1]->drawParam = fade;
    }

    // A car is won: "TARGET ACHIEVED" turns in, a copy of the target's number grows and fades, then the number pulses twice.
    if (m_nextCarRow > 0) {
        CVec4 colour = g_frontEndShared.m_white;
        float textAngle, textAlpha;
        float *fade = 0;
        cursor -= kFifth;
        AnimateNewRecordPrompt(&cursor, &textAngle, &textAlpha);
        colour.w = textAlpha;
        // must be looked up after the call
        CFeRowItem *item = &m_items[m_nextCarRow];
        item->m_sprites[3]->drawParam = textAngle;
        item->m_sprites[3]->colour = colour;
        float echo = FeClamp04(clock - cursor) * k;
        cursor += kSummaryRowStep;
        if (echo > 0.0f && echo < 1.0f) {
            fade = g_feRowFadeB;
            g_feRowFadeB[0] = echo;
            g_feRowFadeB[1] = kSummaryNoFade;
        }
        float pulse = ClampF(clock - (cursor - kSummaryRowStep), 0.0f, krLargeFactorValue);
        if (pulse > 0.0f && pulse <= 0.03f && !g_sfx.m_busy) {
            SfxPlayInline(0, SOUND_SELECT, 1.0f, 1.5f, false, kFifth);
            g_sfx.m_busy = 5;
        }
        pulse *= krValuePulseRate;
        cursor += krLargeFactorValue;
        if (pulse > 0.0f && pulse < kSummaryPulseEnd) {
            fade = g_feRowFadeB;
            g_feRowFadeB[0] = kSummaryNoFade;
            float angle = pulse * kSummaryDegrees;
            angle *= kDegToRad;
            g_feRowFadeB[1] = (1.0f - Cos(angle)) * kSummaryHalf;
        }
        *(float **)&item->m_sprites[1]->drawParam = fade;
        // The row shrinks and grows again with "YOU HAVE WON A CAR!" on it.
        float shrinking = ClampF(clock - cursor, 0.0f, kSummarySwapTime);
        float shrinkingBefore = ClampF(clock - cursor - dt, 0.0f, kSummarySwapTime);
        if (shrinking > 0.0f && shrinkingBefore == 0.0f)
            SfxPlayInline(g_sfx.m_frontEndBank, SOUND_NEW_CAR, 1.0f, 1.0f, false, 0.0f);
        cursor += kSummarySwapTime;
        float scale;
        if (cursor >= clock) {
            float size = 1.0f - shrinking * krSwapFactor;
            scale = MaxF(kTwentieth, size);
        } else {
            float size = ClampF(clock - cursor, 0.0f, kSummarySwapTime) * krSwapFactor;
            scale = MaxF(kTwentieth, size);
            item->m_sprites[0]->colour = g_zeroRowColour;
            item->m_sprites[3]->colour = g_zeroRowColour;
            item->m_sprites[4]->colour = g_frontEndShared.m_white;
        }
        cursor += kSummarySwapTime;
        CGt2dFrame *node = (CGt2dFrame *)item->m_centre;
        Pair sz = { scale, scale };
        *(Pair *)&node->size = sz;
        // the node must be read again, and `tint` declared before it is set
        node = (CGt2dFrame *)item->m_centre;
        CVec4 tint;
        tint = node->colour;
        tint.w = scale;
        node->colour = tint;
    }
    m_finished = cursor < clock;
    if (m_finished)
        clock = 0.0f;
}

// FUNCTION: 0x000e9900 ?UpdateFrame@CB3PostEventComponent@@UAEXH@Z
// Widget slot 0 (per-frame update): calls the update of the open page (m_page).
void CB3PostEventComponent::UpdateFrame(int arg)
{
    CONV_ALIGN_NEED();
    switch (m_page) {
    case PAGE_RACE_STATS:
    case PAGE_RACE_RESULTS:
    case PAGE_TOTAL_WINS:
        SlideRowsIn(*(float *)&arg);
        return;
    case PAGE_SERIES_STANDINGS:
    case PAGE_MATCH_STANDINGS:
        UpdateStandings(*(float *)&arg);
        return;
    case PAGE_SUMMARY:
    case PAGE_CRASH_SUMMARY:
        UpdateSummary(arg);
        return;
    }
    if (g_frontEndShared.m_phase >= CFrontEndShared::PHASE_FADE_IN) {
        if (g_frontEndShared.m_phase > CFrontEndShared::PHASE_BACK) {
            if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN)
                m_finished = true;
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
    if (!m_finished && m_raised) {
        MoveItemLayers(m_movingRow, false);
        m_raised = false;
    }
    int i = 0;
    void **p = (void **)&m_items[0].m_centre;
    int l1 = layer + 1;                 // must be named; the layers below are counted from it
    for (; i < 8; i++, p += 9) {
        int type = m_rowTypes[i];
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
                bool raised = type == ROW_RECORD && (j == 2 || j == 4);     // "RECORD"; must be named and tested negated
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
// FeResultRowText fills the tag (back to 0x400 once the row has a text), then FeRowUpdateText draws it.
void __stdcall RefreshMissingResults(CB3PostEventComponent *w)
{
    if (w->m_active && w->m_page == CB3PostEventComponent::PAGE_RACE_RESULTS) {
        SFeRowCell cell;                // ONLY-MATCHING: the column is a struct member
        for (int i = 0; i < w->m_numItems; i++) {
            for (cell.col = 0; cell.col < 2; cell.col++) {
                short *tag = &w->m_tags[i][cell.col];
                if (!(*tag & 0x400)) {
                    unsigned char isCombined = (unsigned char)((unsigned)(int)*tag >> 8) & 1;  // STATROW_COMBINED_CASH, a row with one value
                    const unsigned short *text = FeResultRowText(i, w, *tag, cell.col);
                    if (*tag & 0x400) {
                        int slot = isCombined ? 1 : (cell.col == 0) + 1;
                        FeRowUpdateText(i, text, 1.0f, w, slot);
                    }
                }
            }
        }
    }
}

#include "core/startvalue.h"
#include "core/vec2init.h"
#include "core/vec4init.h"
CVec4F g_zeroRowColour(0.0f, 0.0f, 0.0f, 0.0f);              // 0x004A3490 invisible: the bar behind the names, and texts not shown now
