// CB3GlobeComponent (g_widgetMgr+0x5D60): the globe of the World Tour, which turns to the chosen region (US, Europe or
// the Far East), and the strip below it: how many of all events are won with gold, in the region and in the whole game.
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
#include "core/consts/layout.h"
#include "core/inobject.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fe3d.h"
#include "frontend/barsprites.h"         // FELISTBAR_

#include <stdio.h>
#include "cg1/cgsid.h"
#include "cg1/unicode.h"
#include "assets/events.h"
#include "assets/trackregion.h"          // EventTrackRegion (Prepare)
#include "assets/progressiondata.h"
#include "game/savegame.h"
#include "game/b3game.h"
#include "frontend/feicons.h"
#include "frontend/fesprite.h"
#include "frontend/screenmgr.h"          // g_frontEndShared
#include "frontend/scrollbar.h"          // CFeUVRect
#include "hud/hudwidget.h"               // HudDrawFn
#include "audio/sfxplayer.h"             // g_sfx
#include "core/maths.h"                  // Cos, ClampF
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"
#include "gamemodes/memorymanagerxbox.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
#include "core/vec4init.h"
static const float kGlobePitch[3] = { 25.0f, 30.0f, 12.0f };      // 0x3967B4
static const float kGlobeYaw[3]   = { 245.0f, 0.0f, 95.0f };      // 0x3967C0
const float krZoomStartTime    = 0.25f;
const float krZoomHalf         = 0.5f;
const float krFadeEndTime      = 0.25f;
const float krTurnEndTime      = 0.6f;
const float krTurnTime         = 0.6f;
const float krZoomValue03      = 0.3f;
const float krFlashTime        = 0.4f;
const float krZoomStart        = 0.0f;
const float krPictureFadeTime  = 0.25f;
const float krPictureStartTime = 0.15f;
const float krZoomInTime       = 0.25f;
const float krZoomOutStart     = 0.0f;
const float krZoomOutTime      = 0.25f;
const float krPictureOutTime   = 0.15f;
const float krPictureEndTime   = 0.25f;
const float krArriveTime       = 1.5f;
const float krSpinSpeed        = 20.0f;
const float krStripX           = 320.0f;
const float krStripY           = 345.0f;
const float krStripWidth       = 500.0f;
const float krTitleSize        = 40.0f;
const float krCountTextSize    = 36.0f;
const float krGoalTextSize     = 25.0f;

const float krGlobeFullWidth = krMenuTotalWidth;                        // 0x005706C0 640 no reader known
const float krOnePerFlashPeriodInPixels = 1.0f / krFlashTime;           // 0x005706A0 2.5 no reader known
const CVec2 kGlobeBorder(4.0f, 4.0f);                                   // 0x004070C0 no reader known, as the next
const CVec2 kGlobeBoxSize(480.0f, 120.0f);                              // 0x004070C8
const CVec4F kGlobePlace(75.0f, -10.0f, 500.0f, 0.0f);                   // 0x004070D0 where the globe stands (not a camera)
const CVec4F kGlobeNearPlace(0.0f, 0.0f, 101.0f, 0.0f);                      // 0x004070E0 and where it is when it has come very near
// Places on the strip. 5 and 6 are the picture and the gold tick of the totals, Label2 the middle of their numbers; 1, 2 and
// Label1 are the same for the region.
const CVec2 kIcon5Pos(410.0f, 343.0f);                                  // 0x004070F0
const CVec2 kIcon5Sz(48.0f, 48.0f);                                     // 0x004070F8
const CVec2 kIconUV0(0.5f, 0.5f);                                       // 0x00407100
const CVec2 kIconUV1(1.0f, 1.0f);                                       // 0x00407108
const CVec2 kLabel2Pos(480.0f, 343.0f);                                 // 0x00407110
const CVec2 kIcon6Pos(530.0f, 343.0f);                                  // 0x00407118
const CVec2 kIcon6Sz(32.0f, 32.0f);                                     // 0x00407120
const CVec2 kIcon1Pos(140.0f, 343.0f);                                  // 0x00407128
const CVec2 kIcon1Sz(72.0f, 72.0f);                                     // 0x00407130
const CVec2 kPictureUV0(0.5f, 0.5f);                                    // 0x00407138 no reader known, as the next
const CVec2 kPictureUV1(1.0f, 1.0f);                                    // 0x00407140
const CVec2 kLabel1Pos(213.0f, 343.0f);                                 // 0x00407148
const CVec2 kIcon2Pos(255.0f, 343.0f);                                  // 0x00407150
const CVec2 kIcon2Sz(32.0f, 32.0f);                                     // 0x00407158
const CVec2 kRegionUV0A(0.5f, 0.0f);                                    // 0x00407160 the region icon's three uv rectangles: two loose vectors each
const CVec2 kRegionUV0B(1.0f, 0.5f);                                    // 0x00407168
const CVec2 kRegionUV1A(0.0f, 0.0f);                                    // 0x004A32F0
const CVec2 kRegionUV1B(0.5f, 0.5f);                                    // 0x00407170
const CVec2 kRegionUV2A(0.0f, 0.5f);                                    // 0x00407178
const CVec2 kRegionUV2B(0.5f, 1.0f);                                    // 0x00407180
const CVec2 kPivotRight(1.0f, 0.6f);                                    // 0x00407188
const CVec2 kPivotLeft(0.0f, 0.4f);                                     // 0x00407190

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants296(float r) { return r * krZoomStartTime + r * krZoomHalf + r * krFadeEndTime + r * krTurnEndTime + r * krTurnTime + r * krZoomValue03 + r * krZoomStart + r * krPictureFadeTime + r * krPictureStartTime + r * krZoomInTime + r * krZoomOutStart + r * krZoomOutTime + r * krPictureOutTime + r * krPictureEndTime + r * krTitleSize; }

struct CTexture;
#define g_completionIconsTexture IN_OBJECT(g_carSlots, 0x5b0, struct CTexture **)  // 0x004645C8 (= g_carSlots+0x5B0)
struct CTexture;
#define g_goldTickTexture IN_OBJECT(g_carSlots, 0x4ec, struct CTexture **)  // 0x00464504 (= g_carSlots+0x4EC)
// ONLY-MATCHING: never read. It makes the two addresses known outside, as they are in the game, which keeps the order of
// the loads in 0xC5B20. The linker drops it.
__declspec(selectany) void *volatile g_linkEscapeGlobe[] = { &g_completionIconsTexture, &g_goldTickTexture };
extern HudDrawFn g_hudFontTextDraw;             // 0x003A7B88
void FeDrawListBar(CFeSpriteDef *spr, void *ctx);   // 0x000F9850

// Places an image sprite at anchor - pivot * size (an image of `texture`, uv rectangle uv, drawn by Draw2DImage).
static __forceinline void FeIconSprite(CFeSpriteDef *spr, struct CTexture *texture, const CVec2 &uv0,
                                       const CVec2 &uv1, const CVec2 &anchor, const CVec2 &size)
{
    CFeImageCtx *ctx = (CFeImageCtx *)&spr->invSize;   // an image sprite has a CFeImageCtx from +0x20
    ctx->texture = texture;
    ctx->palette = 0;
    ctx->uv0 = uv0;
    ctx->uv1 = uv1;
    CVec4 white;
    white.w = white.z = white.y = white.x = 1.0f;
    CVec2 off = size * 0.5f;
    spr->pos = anchor - off;
    spr->size = size;
    spr->colour = white;
    spr->draw = (PFN_FeSpriteDraw)Draw2DImage;
}

// Lays out the number text `n` ("%d/" or "%d") at `anchor`, 0.8 times as wide and `scaleY` times as high as the font.
// The sprite must be read from its slot after the text conversion (0xC6193).
static __forceinline void FeCountText(CFeSpriteDef *&slot, int n, const char *fmt, CB3GlobeComponent *self,
                                      unsigned short (CB3GlobeComponent::*buffer)[6],
                                      const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, float height,
                                      float scaleY)
{
    char text[8];
    sprintf(text, fmt, n);
    unsigned short *dst = self->*buffer;        // must come after sprintf
    Utf8ToUnicodeChecked(text, dst, 6);
    CFeSpriteDef *spr = slot;
    spr->SetupFontText(height, g_graphicsManager.m_font, anchor, pivot, colour, dst, (PFN_FeSpriteDraw)g_hudFontTextDraw);
    CVec2 scale;
    scale.x = 0.8f / spr->size.x;
    scale.y = scaleY / spr->size.y;
    spr->textScale = *(CFeTextScale *)&scale;
}

// The medal in a table of the profile (+0x386 race events, +0x3CF crash junctions); index -1 counts as gold.
// Must return int (0xC5CDD).
static __forceinline int ProfileLevelAt(const SProfileRecord *profile, int base, int idx)
{
    return idx == -1 ? PROFILEMEDAL_GOLD : ((const signed char *)profile)[idx + base];
}

// FUNCTION: 0x000c5b20 ?Prepare@CB3GlobeComponent@@QAE_NH@Z
// Opens the globe and its strip for region `sel`: counts, per region and in all, the race events and crash junctions
// that the profile has won with gold (level 3), then creates the strip's nine sprites (the plate, two icons with "n/" and
// "m" for the region, and the same for the totals). They start invisible.
bool CB3GlobeComponent::Prepare(int sel)
{
    m_active = true;
    m_0B = false;
    SProfileRecord *profile;
    int parent = g_frontEndShared.m_spritePool.m_rootNode;
    m_sprite = g_frontEndShared.m_spritePool.Alloc(parent, m_layer);
    if (!InitGlobeSprite(m_sprite)) {
        if (g_globeMesh) {
            g_memoryManager.m_globeData.busy = 2;
            g_globeMesh = 0;
        }
        g_frontEndShared.m_spritePool.Free(m_layer, m_sprite);
        m_sprite = 0;
    }
    m_region = sel;
    m_targetRegion = sel;
    m_state = STATE_ARRIVE;
    m_stateTime = 0.0f;
    profile = g_profile;
    g_frontEnd.m_movie.m_worldMapMoving = false;

    for (int i = 0; i < 3; i++) {
        m_regionGolds[i] = 0;
        m_regionTotal[i] = 0;
        m_golds = 0;
        m_total = 0;
        for (int j = 0; j < 73; j++) {
            m_total++;
            CgsID id = g_events[j];
            if (id < 7)                 // a series of events: its first event says the region
                id = *g_eventGroups[(unsigned)id];
            if (i == EventTrackRegion(id)) {
                m_regionTotal[i]++;
                if (ProfileLevelAt(profile, 0x386, j) == PROFILEMEDAL_GOLD) {
                    m_regionGolds[i]++;
                    m_golds++;
                }
            } else if (ProfileLevelAt(profile, 0x386, j) == PROFILEMEDAL_GOLD) {
                m_golds++;
            }
        }
        for (int j = 0; j < 100; j++) {
            m_total++;
            // The region letter in the junction's ID: U (US), E (EU) or A (AS). The gotos must stay.
            char name[13];
            CgsIDToString(g_crashEventIds[j], name);
            switch (i) {
            case REGION_US: if (name[6] == 'U') goto inRegion; break;
            case REGION_EU: if (name[6] == 'E') goto inRegion; break;
            case REGION_AS: if (name[6] == 'A') goto inRegion; break;
            }
            if (ProfileLevelAt(profile, 0x3cf, j) == PROFILEMEDAL_GOLD)
                m_golds++;
            continue;
        inRegion:
            m_regionTotal[i]++;
            if (ProfileLevelAt(profile, 0x3cf, j) == PROFILEMEDAL_GOLD) {
                m_regionGolds[i]++;
                m_golds++;
            }
        }
    }

    // m_strip must not go through a local pointer
    if (!m_strip[0]) {
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(parent, m_layer + 1);
        CVec2 size(krStripWidth, 64.0f);
        CVec2 pivot(0.5f, 0.5f);
        CVec2 anchor(krStripX, krStripY);
        m_strip[0] = spr;
        int *flags = (int *)&spr->invSize;
        *flags = FELISTBAR_END | FELISTBAR_BRIGHT | FELISTBAR_LARGE;
        spr->pos = anchor - pivot * size;
        spr->size = size;
        spr->colour = g_frontEndShared.m_white;
        spr->draw = (PFN_FeSpriteDraw)FeDrawListBar;
    }
    if (!m_strip[1]) {
        CVec2 uv0, uv1;
        switch (sel) {
        case REGION_US: uv0 = kRegionUV0A; uv1 = kRegionUV0B; break;
        case REGION_EU: uv0 = kRegionUV1A; uv1 = kRegionUV1B; break;
        case REGION_AS: uv0 = kRegionUV2A; uv1 = kRegionUV2B; break;
        }
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(parent, m_layer + 2);
        m_strip[1] = spr;
        FeIconSprite(spr, g_completionIconsTexture, uv0, uv1, kIcon1Pos, kIcon1Sz);
    }
    if (!m_strip[2]) {
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(parent, m_layer + 2);
        m_strip[2] = spr;
        FeIconSprite(spr, g_goldTickTexture, CVec2(0.0f, 0.0f), CVec2(1.0f, 1.0f), kIcon2Pos, kIcon2Sz);
    }
    if (!m_strip[3]) {
        m_strip[3] = g_frontEndShared.m_spritePool.Alloc(parent, m_layer + 2);
        FeCountText(m_strip[3], m_regionGolds[sel], "%d/", this, &CB3GlobeComponent::m_regionGoldsText, &kLabel1Pos, &kPivotRight,
                    &g_frontEndShared.m_white, krCountTextSize, 0.8f);
    }
    if (!m_strip[4]) {
        m_strip[4] = g_frontEndShared.m_spritePool.Alloc(parent, m_layer + 2);
        FeCountText(m_strip[4], m_regionTotal[sel], "%d", this, &CB3GlobeComponent::m_regionTotalText, &kLabel1Pos, &kPivotLeft,
                    &g_frontEndShared.colour, krGoalTextSize, 0.5f);
    }
    if (!m_strip[5]) {
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(parent, m_layer + 2);
        m_strip[5] = spr;
        FeIconSprite(spr, g_completionIconsTexture, kIconUV0, kIconUV1, kIcon5Pos, kIcon5Sz);
    }
    if (!m_strip[6]) {
        CFeSpriteDef *spr = g_frontEndShared.m_spritePool.Alloc(parent, m_layer + 2);
        m_strip[6] = spr;
        FeIconSprite(spr, g_goldTickTexture, CVec2(0.0f, 0.0f), CVec2(1.0f, 1.0f), kIcon6Pos, kIcon6Sz);
    }
    if (!m_strip[7]) {
        m_strip[7] = g_frontEndShared.m_spritePool.Alloc(parent, m_layer + 2);
        FeCountText(m_strip[7], m_golds, "%d/", this, &CB3GlobeComponent::m_goldsText, &kLabel2Pos, &kPivotRight,
                    &g_frontEndShared.m_white, krCountTextSize, 0.8f);
    }
    if (!m_strip[8]) {
        m_strip[8] = g_frontEndShared.m_spritePool.Alloc(parent, m_layer + 2);
        FeCountText(m_strip[8], m_total, "%d", this, &CB3GlobeComponent::m_totalText, &kLabel2Pos, &kPivotLeft,
                    &g_frontEndShared.colour, krGoalTextSize, 0.5f);
        // only a newly built strip starts invisible (0xC656D)
        CVec4 faded;
        faded.x = 1.0f;
        faded.y = 1.0f;
        faded.z = 1.0f;
        faded.w = 0.0f;
        for (int k = 0; k < 9; k++)
            m_strip[k]->colour = faded;
    }
    return true;
}

// FUNCTION: 0x000c6690
// Opens the globe without the strip, turning slowly. When the globe mesh can't be built, the sprite is freed
// again.
bool CB3GlobeComponent::Show()
{
    int layer = m_layer;
    m_active = true;
    m_0B = false;
    m_sprite = g_frontEndShared.m_spritePool.Alloc(g_frontEndShared.m_spritePool.m_rootNode, layer);
    if (!InitGlobeSprite(m_sprite)) {
        if (g_globeMesh) {
            g_memoryManager.m_globeData.busy = 2;
            g_globeMesh = 0;
        }
        g_frontEndShared.m_spritePool.Free(m_layer, m_sprite);
        m_sprite = 0;
    }
    m_region = REGION_NONE;
    m_targetRegion = REGION_NONE;
    m_state = STATE_SPIN;
    m_stateTime = 0.0f;
    m_spinAngle = 0.0f;
    return true;
}

// The globe sprite record as the update below sets it (a CSprite from +0x2C, see frontend/fe3d.h): the position at
// +0x20 and the four bytes at +0x34 (the globe's alpha, how much of it is revealed, the highlight and its region).
struct SGlobeVec3 { float x, y, z; };
struct SGlobeData                       // the record at sprite + 0x20, which the update passes on as a pointer
{
    SGlobeVec3 pos;                     // +0x00 (sprite +0x20)
    char       pad0C[0x16 - 0x0C];
    unsigned char highlight;                  // +0x16 (sprite +0x36)
    char highlightRegion;                           // +0x17
};
// The whole sprite of the globe, for the two bytes that fade it.
struct SGlobeSprite
{
    char       pad00[0x34];             // position, angles and scale words (CSprite::SetAngles / SetScale)
    unsigned char globeAlpha, reveal;             // +0x34
    CSprite *Sp() { return (CSprite *)this; }
};
typedef char CheckSize_SGlobeData[sizeof(SGlobeData) == 0x18 ? 1 : -1];

float FloorF(float x);                      // 0x0001AF40 (out-of-line Floor)

// Sets the colour of strip blocks 1..4: 1..3 `white`, 4 `tint`.
static __forceinline void SetStripColours4(CFeSpriteDef *const *blk, const CVec4 &white, const CVec4 &tint)
{
    ((CFeSpriteDef *)blk[1])->colour = white;
    ((CFeSpriteDef *)blk[2])->colour = white;
    ((CFeSpriteDef *)blk[3])->colour = white;
    ((CFeSpriteDef *)blk[4])->colour = tint;
}

// Sets the colour of all nine strip blocks: 4 and 8 `tint` (the dim count labels), the rest `white`.
static __forceinline void SetStripColours9(CFeSpriteDef *const *blk, const CVec4 &white, const CVec4 &tint)
{
    ((CFeSpriteDef *)blk[0])->colour = white;
    ((CFeSpriteDef *)blk[1])->colour = white;
    ((CFeSpriteDef *)blk[2])->colour = white;
    ((CFeSpriteDef *)blk[3])->colour = white;
    ((CFeSpriteDef *)blk[4])->colour = tint;
    ((CFeSpriteDef *)blk[5])->colour = white;
    ((CFeSpriteDef *)blk[6])->colour = white;
    ((CFeSpriteDef *)blk[7])->colour = white;
    ((CFeSpriteDef *)blk[8])->colour = tint;
}

// The sound when the globe has arrived and at the end of each turn. Must stay a wrapper: a direct call from
// UpdateFrame changes the registers of FindSound (0x1C9E50).
static __forceinline void GlobeMoveCue()
{
    g_sfx.PlayGlobeHigh();
}

// The parts of states 3 and 4, turning in one direction or the other; the game has all of it twice.
#define TG(g) ((SGlobeSprite *)(g)->m_sprite)
#define TGD(g) ((SGlobeData *)&(g)->m_sprite->invSize)
#define TGPOS(g) ((g)->m_globePos)
// The pragma must stay: it keeps CVec4::operator= (0x116A0) a call here.
#pragma inline_depth(0)
static inline void SetCamPos(CB3GlobeComponent *g, const CVec4 &v) { TGPOS(g) = v; }
#pragma inline_depth()
// The turn is done: snap to the new region (m_stateTime is cleared right after this in state 3, after the strip in state 4).
static __forceinline void TurnDoneSnap(CB3GlobeComponent *g, float &pitch, float &yaw)
{
    g->m_region = g->m_targetRegion;
    SetCamPos(g, kGlobePlace);
    pitch = kGlobePitch[g->m_region];
    yaw = kGlobeYaw[g->m_region];
    { SGlobeData *d_ = TGD(g); const CVec4 &p_ = TGPOS(g); d_->pos.x = p_.x; d_->pos.y = p_.y; d_->pos.z = p_.z; }
    TG(g)->Sp()->SetAngles(pitch, yaw);
    TG(g)->globeAlpha = 0xff;
    TG(g)->reveal = 0xff;
    { SGlobeData *d_ = TGD(g); d_->highlightRegion = 0xff; d_->highlight = 0; }
    TG(g)->Sp()->SetScale(1.0f, 0.0f);
}

// Re-lays the strip's icons and counts for the new region and makes them invisible; STATE_CHOOSE fades them in again.
static __forceinline void TurnDoneStrip(CB3GlobeComponent *g)
{
    {
        if (g->m_strip[1]) {
            CVec4 white;
            CVec2 uv1, uv0;
            switch (g->m_region) {
            case REGION_US: uv0 = kRegionUV0A; uv1 = kRegionUV0B; break;
            case REGION_EU: uv0 = kRegionUV1A; uv1 = kRegionUV1B; break;
            case REGION_AS: uv0 = kRegionUV2A; uv1 = kRegionUV2B; break;
            }
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = 0.0f;
            CVec2 pivot(0.5f, 0.5f);
            ((CFeSprite *)g->m_strip[1])->SetImage(&kIcon1Pos, &pivot, &kIcon1Sz, &white, g_completionIconsTexture, &uv0, &uv1, 0);
        }
        if (g->m_strip[2]) {
            CVec4 white;
            CVec2 uv1(1.0f, 1.0f), uv0(0.0f, 0.0f);
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = 0.0f;
            CVec2 pivot(0.5f, 0.5f);
            ((CFeSprite *)g->m_strip[2])->SetImage(&kIcon2Pos, &pivot, &kIcon2Sz, &white, g_goldTickTexture, &uv0, &uv1, 0);
        }
        if (g->m_strip[3]) {
            char text[6];               // enough: the count is at most 173
            sprintf(text, "%d/", g->m_regionGolds[g->m_region]);
            unsigned short *dst = g->m_regionGoldsText;
            Utf8ToUnicodeChecked(text, dst, 6);
            CVec2 scale(0.8f, 0.8f);
            g->m_strip[3]->SetupStyledTextB(0.0f, 0.0f, krCountTextSize, &kLabel1Pos, &kPivotRight, dst, &scale, 2, &g_frontEndShared.m_white, g_graphicsManager.m_font);
        }
        if (g->m_strip[4]) {
            char text[6];
            sprintf(text, "%d", g->m_regionTotal[g->m_region]);
            unsigned short *dst = g->m_regionTotalText;
            Utf8ToUnicodeChecked(text, dst, 6);
            CVec2 scale(0.8f, 0.5f);
            g->m_strip[4]->SetupStyledTextB(0.0f, 0.0f, 25.0f, &kLabel1Pos, &kPivotLeft, dst, &scale, 2, &g_frontEndShared.colour, g_graphicsManager.m_font);
        }
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 0.0f;
        SetStripColours4(g->m_strip, white, white);
    }
}

static __forceinline void TurnDoneEnd(CB3GlobeComponent *g)
{
    g->m_stripTime = 0.0f;
    g->m_state = CB3GlobeComponent::STATE_CHOOSE;
    GlobeMoveCue();
}

// Turning: blend the pitch and yaw between the old and the new region, the shorter way round (`back`: STATE_TURN_BACK).
static __forceinline void TurnBlend(CB3GlobeComponent *g, bool back, float &pitch, float &yaw)
{
    float angle = g->m_stateTime * 720.0f;
    angle *= kDegToRad;                 // must be a statement of its own
    float b = (Cos(angle) + 1.0f) * 0.5f;       // the share of the old region, then its part of the yaw
    float inv = 1.0f - b;                       // the same for the new one
    float one = 1.0f;                   // ONLY-MATCHING: `* one` changes nothing
    if (!back) {
        int to = g->m_targetRegion;
        const float &newPitch = kGlobePitch[g->m_targetRegion];   // must be a reference, and first
        float oldShare = kGlobePitch[g->m_region];
        float newShare = (int)g > 0 ? newPitch : newPitch;  // ONLY-MATCHING: equal arms
        pitch = newShare * inv + oldShare * b;
        b = (b * one) * kGlobeYaw[g->m_region];
        if (kGlobeYaw[to] > kGlobeYaw[g->m_region]) {
            if ((int)g > to * 4)        // ONLY-MATCHING: equal arms
                inv = kGlobeYaw[to] * (inv * one);
            else
                inv = kGlobeYaw[to] * (inv * one);
            b = (b * one) + inv;
            yaw = b;
        } else {
            yaw = (kGlobeYaw[to] + 360.0f) * inv + b;
        }
    } else {
        pitch = kGlobePitch[g->m_targetRegion] * inv + kGlobePitch[g->m_region] * b;
        inv = (inv * one) * kGlobeYaw[g->m_targetRegion];     // must stand before the test
        if (kGlobeYaw[g->m_region] > kGlobeYaw[g->m_targetRegion])
            yaw = kGlobeYaw[g->m_region] * b + inv;
        else
            yaw = (kGlobeYaw[g->m_region] + 360.0f) * b + inv;
    }
    SetCamPos(g, kGlobePlace);
    { SGlobeData *d_ = TGD(g); const CVec4 &p_ = TGPOS(g); d_->pos.x = p_.x; d_->pos.y = p_.y; d_->pos.z = p_.z; }
    TG(g)->Sp()->SetAngles(pitch, yaw);
    TG(g)->globeAlpha = 0xff;
    TG(g)->reveal = 0xff;
    { SGlobeData *d_ = TGD(g); d_->highlightRegion = 0xff; d_->highlight = 0; }
    TG(g)->Sp()->SetScale(1.0f, 0.0f);
    // the region's half of the strip fades out
    float gone = ClampF(g->m_stateTime * 4.0f, 0.0f, 1.0f);
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f - gone;
    CVec4 tint = g_frontEndShared.colour;
    tint.w = white.w;
    SetStripColours4(g->m_strip, white, tint);
}
#undef TG
#undef TGD
#undef TGPOS

static __forceinline void SetGlobePos(CVec4 &p, float x, float y, float z)
{
    p.x = x;
    p.y = y;
    p.z = z;
}

// FUNCTION: 0x000c6720
// Slot 0, the per-frame update: places, turns and fades the globe and its strip as m_state (STATE_) asks for.
// The split sums and products, and the ways the position and the colours are copied in each state, must stay.
void CB3GlobeComponent::UpdateFrame(int arg)
{
    float dt = *(float *)&arg;
    int parent = g_frontEndShared.m_spritePool.m_rootNode;
    if (!m_sprite) {
        m_sprite = g_frontEndShared.m_spritePool.Alloc(parent, m_layer);
        if (!InitGlobeSprite(m_sprite)) {
            if (g_globeMesh) {
                g_memoryManager.m_globeData.busy = 2;
                g_globeMesh = 0;
            }
            g_frontEndShared.m_spritePool.Free(m_layer, m_sprite);
            m_sprite = 0;
            return;
        }
    }
#define GS ((SGlobeSprite *)m_sprite)
#define GD ((SGlobeData *)&m_sprite->invSize)
#define COPY_POS() { SGlobeData *d_ = GD; d_->pos = *(SGlobeVec3 *)&m_globePos; }
#define SET_HIGHLIGHT(a, b) { SGlobeData *d_ = GD; d_->highlightRegion = (a); d_->highlight = (b); }
#define SPRITE_FLAGS() { GS->globeAlpha = 0xff; GS->reveal = 0xff; SET_HIGHLIGHT(0xff, 0); }
    float pitch, yaw;                   // the globe's angles, one pair for every state
    switch (m_state) {
    case STATE_SPIN:
        // far away and to one side of the middle (x = -100), once round in 360 / krSpinSpeed seconds
        m_stateTime = 0.0f;
        SetGlobePos(m_globePos, -100.0f, 0.0f, 1000.0f);
        m_spinAngle = dt * krSpinSpeed + m_spinAngle;
        if (m_spinAngle > 360.0f)
            m_spinAngle = m_spinAngle - 360.0f;
        COPY_POS();
        GS->Sp()->SetAngles(10.0f, m_spinAngle);
        GS->globeAlpha = 0xff;
        GS->reveal = 0xff;
        SET_HIGHLIGHT(0xff, 0xff);
        GS->Sp()->SetScale(1.0f, 0.0f);
        return;
    case STATE_ARRIVE: {
        // the globe and the strip appear, with the chosen region in front
        m_stateTime = m_stateTime + dt;
        m_globePos = kGlobePlace;
        pitch = kGlobePitch[m_region];
        yaw = kGlobeYaw[m_region];
        if (m_stateTime > krArriveTime) {
            GlobeMoveCue();
            CFeSpriteDef *sprite = m_sprite;
            // ONLY-MATCHING: the two borders make no code; they keep the stores where they are
            BLOCK_BORDER(globe_c6720_load)
            m_stateTime = 0.0f;
            m_state = STATE_ARRIVED;
            BLOCK_BORDER(globe_c6720_copy)
            ((SGlobeData *)&sprite->invSize)->pos = *(SGlobeVec3 *)&m_globePos;
            GS->Sp()->SetAngles(pitch, yaw);
            SPRITE_FLAGS();
            GS->Sp()->SetScale(1.0f, 0.0f);
            return;
        }
        float deg = m_stateTime * kTwoThirds * 180.0f;
        float rad = (deg + 180.0f) * kDegToRad;
        float stripAlpha = (Cos(rad) + 1.0f) * 0.5f;
        COPY_POS();
        GS->Sp()->SetAngles(pitch, yaw);
        GS->globeAlpha = 0xff;
        GS->reveal = (unsigned char)(stripAlpha * 255.0f);
        SET_HIGHLIGHT(0xff, 0);
        GS->Sp()->SetScale(1.0f, 0.0f);
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = stripAlpha;
        CVec4 tint = g_frontEndShared.colour;
        tint.w = stripAlpha;
        SetStripColours9(m_strip, white, tint);
        return;
    }
    case STATE_ARRIVED: {
        CVec4 tint = g_frontEndShared.colour;
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = 1.0f;
        SetStripColours9(m_strip, white, tint);
        m_stripTime = 1.25f;
        m_state = STATE_CHOOSE;
        return;
    }
    case STATE_CHOOSE: {
        // the chosen region flashes up and dims to a quarter in 0.6 s, then pulses between a quarter and a half
        float glow;
        if (m_stateTime > 0.6f) {
            float beat = (m_stateTime - 0.6f) * 1.6666666f;
            beat -= (float)(int)FloorF(beat);
            float deg = beat * 360.0f;      // must be a local
            glow = Cos(deg * kDegToRad);
            glow *= 0.5f;
            glow += 0.5f;
            glow *= -0.25f;                 // must be a statement of its own (0xC6B29)
            glow += 0.5f;
        } else {
            float x = m_stateTime * 1.6666666f;
            if (x > 0.0f) {
                x *= 180.0f;
                x += 180.0f;
                glow = Cos(x * kDegToRad);
                glow += 1.0f;
                glow *= 0.5f;
                glow *= -0.75f;
                glow += 1.0f;
            } else {
                glow = 0.0f;
            }
        }
        // the region's half of the strip comes back after a turn
        if (m_stripTime < 0.25f) {
            CVec4 tint = g_frontEndShared.colour;
            float fade = m_stripTime * 4.0f;
            CVec4 white;
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = fade;
            tint.w = fade;
            SetStripColours4(m_strip, white, tint);
        } else {
            CVec4 tint = g_frontEndShared.colour;
            CVec4 white;
            white.x = 1.0f;
            white.y = 1.0f;
            white.z = 1.0f;
            white.w = 1.0f;
            SetStripColours4(m_strip, white, tint);
        }
        m_stripTime = m_stripTime + dt;
        m_stateTime = m_stateTime + dt;
        m_globePos = kGlobePlace;
        pitch = kGlobePitch[m_region];
        yaw = kGlobeYaw[m_region];
        { SGlobeData *d_ = GD; d_->pos.x = m_globePos.x; d_->pos.y = m_globePos.y; d_->pos.z = m_globePos.z; }
        GS->Sp()->SetAngles(pitch, yaw);
        GS->globeAlpha = 0xff;
        GS->reveal = 0xff;
        SET_HIGHLIGHT((unsigned char)m_region, (unsigned char)(glow * 255.0f));
        GS->Sp()->SetScale(1.0f, 0.0f);
        return;
    }
    // a quarter of a second to the next region, the shorter way round
    case STATE_TURN_FORWARD:
        m_stateTime = m_stateTime + dt;
        if (m_stateTime > 0.25f) {
            TurnDoneSnap(this, pitch, yaw);
            m_stateTime = 0.0f;
            TurnDoneStrip(this);
            TurnDoneEnd(this);
            return;
        }
        TurnBlend(this, false, pitch, yaw);
        return;
    case STATE_TURN_BACK:
        m_stateTime = m_stateTime + dt;
        if (m_stateTime > 0.25f) {
            TurnDoneSnap(this, pitch, yaw);
            TurnDoneStrip(this);
            m_stateTime = 0.0f;
            TurnDoneEnd(this);
            return;
        }
        TurnBlend(this, true, pitch, yaw);
        return;
    // the globe comes very near and vanishes, to make room for the map of the region
    case STATE_ZOOM_IN:
    case STATE_ZOOM_NEAR: {
        m_stateTime = m_stateTime + dt;
        GS->Sp()->SetAngles(kGlobePitch[m_region], kGlobeYaw[m_region]);
        GS->reveal = 0xff;
        SET_HIGHLIGHT(0xff, 0);
        if (m_stateTime > 0.15f && m_state == STATE_ZOOM_IN)
            m_state = STATE_ZOOM_NEAR;
        if (m_stateTime > 0.25f) {
            m_stateTime = 0.0f;
            m_state = STATE_ZOOMED;
            m_globePos = kGlobeNearPlace;
            { SGlobeData *d_ = GD; const CVec4 &p_ = m_globePos; d_->pos.x = p_.x; d_->pos.y = p_.y; d_->pos.z = p_.z; }
            GS->globeAlpha = 0;
            // (0, 1) here and in STATE_ZOOMED, (1, 0) everywhere else (0xC7828)
            GS->Sp()->SetScale(0.0f, 1.0f);
            return;
        }
        float left = 1.0f;              // of the quarter second
        if (m_stateTime > 0.25f)
            left = 0.0f;
        else if (m_stateTime > 0.0f)
            left = 1.0f - m_stateTime * 4.0f;
        float alpha = 1.0f;             // the globe's, over the last tenth of a second
        if (m_stateTime > 0.25f)
            alpha = 0.0f;
        else if (m_stateTime > 0.15f)
            alpha = 1.0f - (m_stateTime - 0.15f) * 10.000001f;
        float done = 0.0f;
        if (m_stateTime > 0.25f)
            done = 1.0f;
        else if (m_stateTime > 0.0f)
            done = m_stateTime * 4.0f;
        float deg = left * 180.0f;
        float wave = Cos((deg + 180.0f) * kDegToRad);
        m_globePos = LerpCall(kGlobePlace, kGlobeNearPlace, done * done);    // the result must not get a name
        COPY_POS();
        GS->globeAlpha = (unsigned char)(alpha * 255.0f);
        GS->Sp()->SetScale((wave + 1.0f) * 0.5f, 0.0f);
        float stripAlpha = 1.0f - m_stateTime * 3.3333333f;
        CVec4 tint = g_frontEndShared.colour;
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        white.w = stripAlpha;
        tint.w = stripAlpha;
        SetStripColours9(m_strip, white, tint);
        return;
    }
    case STATE_ZOOMED:
        m_globePos = kGlobeNearPlace;
        pitch = kGlobePitch[m_region];
        yaw = kGlobeYaw[m_region];
        {
            float *timer = &m_stateTime;           // must go through a pointer
            CFeSpriteDef *sprite = m_sprite;    // must be read before the store
            *timer = 0.0f;
            SGlobeData *data = (SGlobeData *)&sprite->invSize;
            data->pos = *(SGlobeVec3 *)&m_globePos;
        }
        GS->Sp()->SetAngles(pitch, yaw);
        GS->globeAlpha = 0;
        GS->reveal = 0xff;
        SET_HIGHLIGHT(0xff, 0);
        GS->Sp()->SetScale(0.0f, 1.0f);   // 0xC7AA2
        return;
    default:
        m_stateTime = 0.0f;
        return;
    }
#undef GS
#undef COPY_POS
#undef SPRITE_FLAGS
#undef SET_HIGHLIGHT
#undef GD
}

// FUNCTION: 0x000c7af0
// Slot 1: lets go of the globe mesh and frees every sprite.
void CB3GlobeComponent::Release()
{
    CGlobeMesh *mesh = g_globeMesh;
    m_active = false;
    if (mesh) {
        g_memoryManager.m_globeData.busy = 2;
        g_globeMesh = 0;
    }
    g_frontEndShared.m_spritePool.Free(m_layer, m_sprite);
    m_sprite = 0;
    if (m_strip[0]) {
        g_frontEndShared.m_spritePool.Free(m_layer + 1, m_strip[0]);
        m_strip[0] = 0;
    }
    if (m_strip[1]) {
        g_frontEndShared.m_spritePool.Free(m_layer + 2, m_strip[1]);
        m_strip[1] = 0;
    }
    if (m_strip[2]) {
        g_frontEndShared.m_spritePool.Free(m_layer + 2, m_strip[2]);
        m_strip[2] = 0;
    }
    if (m_strip[3]) {
        g_frontEndShared.m_spritePool.Free(m_layer + 2, m_strip[3]);
        m_strip[3] = 0;
    }
    if (m_strip[4]) {
        g_frontEndShared.m_spritePool.Free(m_layer + 2, m_strip[4]);
        m_strip[4] = 0;
    }
    if (m_strip[5]) {
        g_frontEndShared.m_spritePool.Free(m_layer + 2, m_strip[5]);
        m_strip[5] = 0;
    }
    if (m_strip[6]) {
        g_frontEndShared.m_spritePool.Free(m_layer + 2, m_strip[6]);
        m_strip[6] = 0;
    }
    if (m_strip[7]) {
        g_frontEndShared.m_spritePool.Free(m_layer + 2, m_strip[7]);
        m_strip[7] = 0;
    }
    if (m_strip[8]) {
        g_frontEndShared.m_spritePool.Free(m_layer + 2, m_strip[8]);
        m_strip[8] = 0;
    }
}

// FUNCTION: 0x000c7c20
// Starts the turn from region m_region to `target`, in the direction that is shorter with three regions.
void __fastcall CB3GlobeComponent::TurnTo(int target)
{
    int cur = m_region;
    m_stateTime = 0.0f;
    if (target > cur)
        m_state = (target - cur == 1) ? STATE_TURN_FORWARD : STATE_TURN_BACK;
    else
        m_state = (cur - target == 1) ? STATE_TURN_BACK : STATE_TURN_FORWARD;
    m_targetRegion = target;
}
