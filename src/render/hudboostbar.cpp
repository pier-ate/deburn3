// The boost bar of the race display (CB3HUDBoostBar, include/render/boostwidget.h): the segmented bar, the flame drawn over it
// while boosting, and the messages that pop up above it. Also small helpers (random floats, sine / cosine pairs) used elsewhere.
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
#include <string.h>
#include "render/boostwidget.h"
#include "core/random.h"
#include "core/conv.h"
#include "game/b3game.h"
#include "cg1/twod.h"
#include "core/textbank.h"
#include "game/racers.h"
#include "audio/sfxplayer.h"
#include "hud/signstyle.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename or move them alone.
#include "core/vec4init.h"
#include "render/boostparticles.h"
const float krFlameWidth      = 360.0f;                                 // the strip, pixels
const float krFlameHeight     = 28.0f;
const float krHaloFadeInRate  = 3.0f;                                   // the halo over the bar, per second
const float krHaloFadeOutRate = 0.75f;
const float krGainLead        = 0.4f;
const float krGainShakeStart  = 0.3f;                                   // a segment gained: seconds of the shake and the flash
const float krGainFlashTime   = 0.33f;
const float krGainShakeTime   = 0.4f;
const float krGainShakeRate   = 10.0f;                                  // turns per second
const float krGainShakeWidth  = 50.0f;
const float krFullBarPixels   = 480.0f;
const float krBurnInRate      = 5.0f;                                   // the flame over the bar while boosting or filling, per second
const float krTrackLeftU      = 0.0f;                                   // the bar's segment track in the texture: 6 tiles
const float krTrackTiles      = 6.0f;
const float krTrackTopV       = 0.13085938f;
const float krTrackBottomV    = 0.24414062f;
const float krNotchLeftU      = 0.0f;                                   // the last segment's notch, one row further down
const float krNotchRightU     = 1.0f;
const float krNotchTopV       = 0.25585938f;
const float krNotchBottomV    = 0.36914062f;
const float krLossTime        = 2.0f;                                   // a segment lost: it blinks, then burns away
const float krLossBlinkRate   = 16.0f;
const float krLossEdgeTime    = 0.2f;
const float krLossEdgeTiles   = 1.5f;
const float krBodyLeftU       = 0.75f;                                  // the flame's body over the bar
const float krBodyRightU      = 0.9921875f;
const float krBodyTopV        = 0.001953125f;
const float krBodyBottomV     = 0.123046875f;
const float krBodyRowShare    = 0.4f;
const float krBodyWaveRate    = 1.8f;
const float krBodyWaveShare   = 0.4f;
const float krHaloFullWidth   = 0.22f;
const float krTileFrameRate   = 30.0f;                                  // the animated tiles: textures per second, each tile a little slower
const float krTileRateStep    = 0.95f;
const float krTongueTopV      = 0.015625f;                              // the two strips of flame tongues
const float krTongueMiddleV   = 0.65f;
const float krTongueBottomV   = 0.984375f;
const float krTongueFrameRate = 24.0f;
const float krTongueRateStep  = 0.95f;
const float krGlowFrameRate   = 25.0f;
const float krSparkRate       = 16.0f;                                  // particles per second while the bar fills or the car boosts
const float krSparkLeftU      = 0.0078125f;
const float krSparkRightU     = 0.4921875f;
const float krSparkTopV       = 0.001953125f;
const float krSparkBottomV    = 0.123046875f;
const float krSparkMaxTurns   = -2.5f;                                  // turns per second
const float krBurstDelay      = 0.5f;                                   // 20 particles when a segment is lost, one after the other
const float krBurstTime       = 0.99f;
const float krPipCellPixels   = 21.0f;
const float krMessageFadeTime = 0.25f;                                  // the pop-up messages
const float krMessageHoldTime = 0.6f;
const float krMessageGrowTime = 0.15f;
const float krMessageWidth    = 210.0f;
const float krMessageHeight   = 26.0f;
const float krMessageSpeed    = 300.0f;                                 // pixels per second
const float krMessageShrink   = -0.05f;
const float krMessageGrowth   = 0.05f;
const float krMessageLowLevel = 1.0f;                                   // TAILGATING, GRINDING and RUBBING show from 1 second on,
const float krStarHeightShare = 0.6f;
const float krMessageTopLevel = 100.0f;                                 // ONCOMING from 100 metres on
const float krStarFadeTime    = 0.2f;
const float krPipPopScale     = 2.0f;
const float krPipPopTime      = 0.2f;
const float krPipGapX         = 12.0f;                                  // from the text's right edge
const float krStarStartAngle  = 0.0f;
const float krPipOverlap      = -6.0f;
const float krPipLeftU        = 0.0078125f;                             // the pip and the star, 64 x 32
const float krPipTopV         = 0.015625f;
const float krPipRightU       = 0.4921875f;
const float krPipBottomV      = 0.984375f;
const float krPipRestScale    = 1.0f;
const float krSlideInDistance = 150.0f;                                 // pixels, from below

// Sizes and places of the flame's parts are written in pixels of the 360 x 28 strip.
inline CVec2 OverSize(const CVec2 &size) { CVec2 r; r.x = 1.0f / size.x; r.y = 1.0f / size.y; return r; }
const CVec2 kFlameStripSize(krFlameWidth, krFlameHeight);               // 0x003FCAA0
const float krBarFillSpeed = 225.0f / krFlameWidth;                     // 0x0054F4A0 0.625 of the bar per second
const float krSegmentNotchSpanX = 60.0f / krFlameWidth;                 // 0x0054F47C 0.166667
const float krCutLeft = 0.0f / krFlameWidth;                            // 0x0054F3C4 0
const float krBoostNotchTop = 0.0f / krFlameHeight;                     // 0x0054F404 0
const CVec4F kTrackColour(1.0f, 1.0f, 1.0f, 1.0f);                      // 0x003FCAB0
const float krBoostRagRoom = 80.0f / krFlameWidth;                      // 0x0054F464 0.222222
const float krEdgePieceExtentY = 28.0f / krFlameHeight;                 // 0x0054F448 1
const float krEdgeSag = 180.0f / krFlameHeight;                         // 0x0054F408 6.42857
const float krEdgeJitterMinX = 0.0f / krFlameWidth;                     // 0x0054F414 0
const float krEdgePieceShiftRightX = 128.0f / krFlameWidth;             // 0x0054F4B0 0.355556
const float krEdgeShiftMinY = -128.0f / krFlameHeight;                  // 0x0054F494 -4.57143
const float krBarRagSpreadBottomY = 5.0f / krFlameHeight;               // 0x0054F41C 0.178571
const float krTriangleSpinMax = krTwoPi * 6.0f;                         // 0x0054F410 37.6991
const float krBodyLead = 2.0f / krFlameWidth;                           // 0x0054F424 0.00555556
const float krRowLevel = 28.0f / krFlameHeight;                         // 0x0054F460 1
const float krCoreTop = 0.0f / krFlameHeight;                           // 0x0054F3B0 0
const CVec4F kBodyColourA(1.0f, 0.8f, 0.1f, 0.8f);                      // 0x003FCAC0
const CVec4F kBodyColourB(1.0f, 0.9f, 0.8f, 0.0f);                      // 0x003FCAD0
const float krShineX = -4.0f / krFlameWidth;                            // 0x0054F444 -0.0111111
const float krHaloY = -12.0f / krFlameHeight;                           // 0x0054F45C -0.428571
const float krHaloEndY = 40.0f / krFlameHeight;                         // 0x0054F3D8 1.42857
const CVec4F kHaloColour(1.0f, 1.0f, 1.0f, 0.5f);                       // 0x003FCAE0
const float krTileSpan = 64.0f / krFlameWidth;                          // 0x0054F44C 0.177778
const float krTileHeight = 36.0f / krFlameHeight;                       // 0x0054F418 1.28571
const float krFlickerOriginY = -1.0f / krFlameHeight;                   // 0x0054F3F0 -0.0357143
const float krTileLap = 32.0f / krFlameWidth;                           // 0x0054F450 0.0888889
const float krBarTilesOffset = 4.0f / krFlameWidth;                     // 0x0054F4B4 0.0111111
const float krFlameOffset = 4.0f / krFlameWidth;                        // 0x0054F43C 0.0111111 the tiles and the tongues start this much further left
const float krFlickerLimit = 8.0f / krFlameWidth;                       // 0x0054F3E4 0.0222222
const CVec4F kTileColour(1.0f, 1.0f, 0.0f, 0.67f);                      // 0x003FCAF0
const float krStripWidth = 100.0f / krFlameWidth;                       // 0x0054F4CC 0.277778
const float krTongueTipTop = 28.0f / krFlameHeight;                     // 0x0054F4C0 1
const float krBoostTonguesShortCurve = 60.0f / krFlameHeight;           // 0x0054F468 2.14286
const float krTongueBigArc = 96.0f / krFlameHeight;                     // 0x0054F3DC 3.42857
const float krTonguesBaseY = 6.0f / krFlameHeight;                      // 0x0054F478 0.214286
const float krTongueOffset = 16.0f / krFlameWidth;                      // 0x0054F3E0 0.0444444
const float krTongueX = 0.0f / krFlameWidth;                            // 0x0054F488 0
const float krTongueLead = 0.5f / krFlameWidth;                         // 0x0054F40C 0.00138889
const float krGlowRise = 24.0f / krFlameHeight;                         // 0x0054F4B8 0.857143
const float krGlowPosY = 0.0f / krFlameHeight;                          // 0x0054F430 0
const float krGlowLightExcess = 3.0f / krFlameWidth;                    // 0x0054F458 0.00833333
const float krGlowEndShift = 6.0f / krFlameWidth;                       // 0x0054F470 0.0166667
const float krGlowFade = 12.0f / krFlameWidth;                          // 0x0054F4AC 0.0333333
const CVec4F kGlowColour(1.0f, 1.0f, 0.0f, 0.8f);                       // 0x003FCB00
const float krSparkMinRateX = 32.5f / krFlameWidth;                     // 0x0054F480 0.0902778
const float krSparkMaxRateX = 75.0f / krFlameWidth;                     // 0x0054F3F4 0.208333
const float krSparkFirstRise = 0.0f / krFlameHeight;                    // 0x0054F420 0
const float krSparksLowerRise = -18.0f / krFlameHeight;                 // 0x0054F440 -0.642857
const float krLossEarlyDriftX = 150.0f / krFlameWidth;                  // 0x0054F3EC 0.416667
const float krBurstMinRateX = 64.0f / krFlameWidth;                     // 0x0054F438 0.177778
const CBoostParticleLook kFlameSparks(1.0f, 0.8f, 0.4f, 0.0f, 1.0f, 0.15f, 0.05f, 0.4f, 1.0f, 0.1f, 0.0f, 0.0f, 0.6f, 0.4f, 12.0f, 32.0f, 12.0f, -7.0f); // 0x003FCB10 in front of the bar
const CBoostParticleLook kBurstSmoke(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.2f, 0.2f, 0.2f, 0.0f, 0.6f, 0.3f, 12.0f, 32.0f, 64.0f, -1.0f); // 0x003FCB60 a segment lost
const CVec2 kPipTextureSize(64.0f, 32.0f);                              // 0x003FCBB0
const CVec2 kStarTextureSize(64.0f, 32.0f);                             // 0x003FCBB8
const float krPipCellEndX = krPipCellPixels + 40.0f;                    // 0x0054F484 61
const CVec2 kPipTextureEnd(7.0f, 29.0f);                                // 0x003FCBC0
const float krPipCellEndY = kPipTextureEnd.y + 3.0f;                    // 0x0054F3E8 32
const CVec2 kMessageMargin(4.0f, 4.0f);                                 // 0x003FCBC8
const CVec2 kPipFirstTexel(1.0f, 21.0f);                                // 0x003FCBD0
const float krMessageX = kMessageMargin.x;                              // 0x0054F3D0 4
const float krMessageDrop = krMessageHeight;                            // 0x0054F49C 26
const CVec2 kPipLastTexel(6.0f, 21.0f);                                 // 0x003FCBD8
const CVec2 kMessageSize(krMessageWidth, krMessageHeight);              // 0x003FCBE0
const CVec2 kInvTextArea(OverSize(kMessageSize));                       // 0x0054F3F8 ? ?
const float krPipRise = krMessageHeight * krStarHeightShare;            // 0x0054F3B8 15.6
const float krStarRollRate = krTwoPi * 1.25f;                           // 0x0054F428 7.85398 radians per second
const float krLastStarSpinRate = krTwoPi * 2.5f;                        // 0x0054F400 15.708 .. of message 2, slowing down
const float krPipBoxHeight = krMessageHeight * 0.9f;                    // 0x0054F3BC 23.4
const float krPipsExtentX = krPipBoxHeight;                             // 0x0054F454 23.4

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// Those with a comment above are written as numbers where they are used: the name would change the order of the instructions there.
inline float UnplacedConstants97(float r) { return r * krGainLead + r * krGainFlashTime + r * krGainShakeTime + r * krGainShakeRate + r * krFullBarPixels + r * krTrackLeftU + r * krNotchLeftU + r * krNotchRightU + r * krNotchTopV + r * krNotchBottomV + r * krLossTime + r * krLossBlinkRate + r * krLossEdgeTime + r * krLossEdgeTiles + r * krBodyRightU + r * krBodyRowShare + r * krSparkLeftU + r * krSparkRightU + r * krSparkTopV + r * krSparkBottomV + r * krSparkMaxTurns + r * krBurstDelay + r * krBurstTime + r * krMessageHoldTime + r * krMessageLowLevel + r * krStarFadeTime + r * krPipPopTime + r * krStarStartAngle + r * krPipOverlap + r * krPipLeftU + r * krPipTopV + r * krPipRestScale; }

// Every inlined CRandom::Float reads this file's krRandomIntToUnit (0x54F46C, see 0x4878E).

#include "core/rdataconst.h"
#include "core/vec4init.h"

// FUNCTION: 0x00048680
// sin and cos of an angle in x and y (z and w are left unset). Called from 0x4CCCC and the HUD (0x5AD53).
// Must stay `extern inline`: its callers then assume that it changes every XMM register, as in the game.
extern inline __declspec(noinline) CVec4 SinCosVec(float angle)
{
    CVec4 r;
    r.x = Sin(angle);
    r.y = Cos(angle);
    return r;
}

// FUNCTION: 0x000486e0
// sin/cos of two angles: (sin a, cos a, sin b, cos b). Callers 0x5644E, 0x10302F, 0x189D06.
// Must stay `extern inline`, for the same reason as SinCosVec (callers that reload: 0x189CDE / 0x189D38, 0x563C1 / 0x56497).
extern inline __declspec(noinline) CVec4 SinCosVec2(float a, float b)
{
    CVec4 r;
    r.x = Sin(a);
    r.y = Cos(a);
    r.z = Sin(b);
    r.w = Cos(b);
    return r;
}

// FUNCTION: 0x00048760
// CRandom (include/core/random.h): next value in [0,1). 37 call sites across the game.
// Must stay `extern inline`, for the same reason as SinCosVec (0x10CFA8 / 0x10CFC3), and noinline: the small body would expand.
extern inline __declspec(noinline) float CRandom::Float()
{
    return (float)Int() * krRandomIntToUnit;
}

// The intrusive list links in front of each pooled sprite (CHudView::AllocSprite returns node+8).
struct CSpriteLink
{
    CSpriteLink *next;
    CSpriteLink *prev;
};

// The part of a pool record (CHudPoolRec) the lists use.
struct CSpritePoolList
{
    int          _pad0;
    CSpriteLink *head;                  // record +0x08
};

// FUNCTION: 0x000487a0
// Unlinks a sprite from one pool's list and pushes it onto the front of another's.
void CHudView::MoveSprite(CHudSprite *spr, int fromPool, int toPool)
{
    CSpriteLink *link = (CSpriteLink *)((char *)spr - 8);
    CSpritePoolList *from = (CSpritePoolList *)&pools[fromPool].pad04[0];
    CSpritePoolList *to = (CSpritePoolList *)&pools[toPool].pad04[0];
    if (link->next != NULL)
        link->next->prev = link->prev;
    if (link->prev != NULL)
        link->prev->next = link->next;
    else
        from->head = link->next;
    CSpriteLink *head = to->head;
    if (head == NULL) {
        link->next = NULL;
        link->prev = NULL;
        to->head = link;
    } else {
        link->next = head;
        head->prev = link;
        link->prev = NULL;
        to->head = link;
    }
}

// CRandom::Float's body for the places where the game has it inline.
static __forceinline float RandFloatInl(CRandom &r)
{
    return (float)r.Int() * krRandomIntToUnit;
}

// FUNCTION: 0x00048800
// The flame strip: `pivot` (0..1) of the strip's size is placed at `at`.
void CBoostSprite::InitFlame(const CVec2 &at, const CVec2 &pivot, const CVec4 &tint, CBoostFlames *flames)
{
    const CVec2 off = pivot * kFlameStripSize;
    pos = at - off;
    size = kFlameStripSize;
    colour = tint;
    draw = DrawBoostFlames;
    // Must go through a named pointer: storing to `*(CBoostFlames **)&u` directly moves the store of pos.x.
    CBoostFlames **slot = (CBoostFlames **)&u;
    *slot = flames;
}

// point - centre. ONLY-MATCHING: the compare with two equal arms (see DrawBoostBarTrack).
static __forceinline CVec2 SubFromCentre(const CVec2 &point, const CVec2 &centre)
{
#if defined(_M_IX86) && _MSC_VER < 1400
    CVec2 r;
    r.x = point.y > centre.x ? point.x - centre.x : point.x - centre.x;
    r.y = point.y - centre.y;
    return r;
#else
    return point - centre;
#endif
}

// FUNCTION: 0x000488a0 DrawBoostBarTrack
// The bar's segment track: one textured rectangle `x` bar-widths long (uv row 0.1309..0.2441, 6 tiles per
// width). `frame` is the number of segments: from 2 on the last 60 pixels are drawn from that number's own uv row, and with
// glow > 0 (a segment just gained) they are drawn again from the next row, growing to five times their size about their 60%
// point while they fade.
void DrawBoostBarShatter(CHudSprite *spr, float level, bool small, float x);                 // 0x48C00 (x=XMM2)
void DrawBoostBarTrack(float glow, unsigned frame, CHudSprite *spr, float x);              // 0x488A0


static __forceinline float MixF(float a, float b, float t)
{
    return (b - a) * t + a;
}

// Writes one strip point (or uv) in place.
static __forceinline void SetPoint(CVec2 &p, float x, float y)
{
    p.x = x;
    p.y = y;
}
void DrawBoostBarTrack(float glow, unsigned frame, CHudSprite *spr, float x)
{
    CVec2 corners[6], uvs[6];
    float w = spr->size.x;
    w *= x;
    int n = 1;
    if ((int)frame > 1) {
        corners[3].y = spr->size.y;
        corners[3].x = w;
        w -= spr->size.x * krSegmentNotchSpanX;
        float v = (float)(int)frame * 0.25f - krTrackBottomV;
        uvs[2].y = v;
        corners[2].x = w;
        corners[2].y = 0.0f;
        uvs[2].x = 0.0f;
        uvs[3].x = 1.0f;
        uvs[3].y = v + 0.11328125f;
        n = 2;
        x -= krSegmentNotchSpanX;
    }
    corners[1].y = spr->size.y;
    corners[1].x = w;
    uvs[0].y = krTrackTopV;
    corners[0].x = 0.0f;
    corners[0].y = 0.0f;
    uvs[0].x = 0.0f;
    uvs[1].x = x * krTrackTiles;
    uvs[1].y = krTrackBottomV;
    CVec4 col = kTrackColour * spr->colour;
    Draw2DRects((const C2DColour *)&col, (const CVec2 *)spr, corners, n, uvs);
    if (glow > 0.0f) {
        // ONLY-MATCHING: the compares with equal arms (here and in SubFromCentre) do nothing. They give corners[3].y, corners[2].y
        // and ctr.x one more use, which makes the compiler give out registers in the game's order.
#if defined(_M_IX86) && _MSC_VER < 1400
#define GLOW_SCALE (5.0f - glow * 4.0f)
        float k = corners[3].y > glow ? (glow > corners[3].y ? GLOW_SCALE : GLOW_SCALE) : (glow > corners[3].y ? GLOW_SCALE : GLOW_SCALE);
#undef GLOW_SCALE
#else
        float k = 5.0f - glow * 4.0f;
#endif
        CVec2 ctr = (corners[3] - corners[2]) * 0.6f + corners[2];
        corners[0] = SubFromCentre(corners[2], ctr) * k + ctr;
        corners[1] = (corners[3] - ctr) * k + ctr;
        uvs[2].y += 0.125f;
        uvs[3].y += 0.125f;
        uvs[0] = uvs[2];
        uvs[1] = uvs[3];
        col.w *= glow;
        Draw2DRects((const C2DColour *)&col, (const CVec2 *)spr, corners, 2, uvs);
    }
}

// SinCosVec (0x48680) inline, as in DrawBoostMessage's star. The whole vector is returned, z and w unset.
static __forceinline CVec4 SinCosVecInl(float a)
{
    CVec4 r;
    r.x = Sin(a);
    r.y = Cos(a);
    return r;
}

// SinCosVec2 (0x486E0) inline, for 0x48C00.
static __forceinline CVec4 SinCosVec2Inl(float a, float b)
{
    CVec4 r;
    r.x = Sin(a);
    r.y = Cos(a);
    r.z = Sin(b);
    r.w = Cos(b);
    return r;
}

// The generator's next value in [0, 1) (CGtRandom::RandomReal in the PS2 prototype's symbols).
static __forceinline float RandReal(CRandom *r)
{
    return (float)r->Int() * krRandomIntToUnit;
}

// One row of DrawBoostBarShatter: two triangles, each turned and shifted at random. Must stay a function of its own: written out in
// the loop, the values are read back in another order at the loop's end (0x4967B).
static __forceinline void BoostFlameEdgeRow(CRandom &rng, CVec2 *corners, CVec2 *uvs, const CVec2 &centre, const CVec2 &size, float level,
                                            float spinRange, float width, float height, float grownWidth, float grownHeight, float uRight,
                                            float uLeft, float &rowV)
{
    // one variable for every draw: the first turn is then finished in front of the second draw
    float draw = RandReal(&rng);
    float turn1 = (draw - 0.5f) * spinRange;
    draw = RandReal(&rng);
    float turn2 = (draw - 0.5f) * spinRange * level;
    turn1 *= level;
    CVec4 sinCos = SinCosVec2Inl(turn1, turn2);
    // Each shift draws two values but uses the second for both coordinates. The first ones are never read; as locals of their own
    // (not plain calls, not one shared local) they give the sums below the game's operand order.
    float shiftX = RandReal(&rng);
    draw = RandReal(&rng);
    CVec2 shift = size * CVec2(MixF(krEdgeJitterMinX, krEdgePieceShiftRightX, draw), MixF(krEdgeShiftMinY, krBarRagSpreadBottomY, draw));
    CVec2 at = shift + centre;
    CVec2 across(sinCos.y * width, sinCos.x * height);
    CVec2 down(-(sinCos.x * width), sinCos.y * height);
    corners[0] = at - (across + down) * 0.5f;
    corners[1] = corners[0] + across;
    corners[2] = corners[1] + down;
    // The second triangle grows as well.
    float shiftX2 = RandReal(&rng);
    draw = RandReal(&rng);
    CVec2 shift2 = size * CVec2(MixF(krEdgeJitterMinX, krEdgePieceShiftRightX, draw), MixF(krEdgeShiftMinY, krBarRagSpreadBottomY, draw));
    at = shift2 + centre;
    CVec2 across2(sinCos.w * grownWidth, sinCos.z * grownHeight);
    CVec2 down2(-(sinCos.z * grownWidth), sinCos.w * grownHeight);
    corners[3] = at + (across2 + down2) * 0.5f;
    corners[4] = corners[3] - across2;
    corners[5] = corners[4] - down2;
    SetPoint(uvs[0], uLeft, rowV);
    SetPoint(uvs[1], uRight, rowV);
    rowV += 0.037760418f;
    SetPoint(uvs[2], uRight, rowV);
    uvs[3] = uvs[2];
    SetPoint(uvs[4], uLeft, rowV);
    uvs[5] = uvs[0];
}

// FUNCTION: 0x00048c00
// The piece of the bar that shatters away when a segment is lost: `count` (10, small bar 5) fading columns of three rows of two
// triangles each, drawn by Draw2DTriangles. The jitter comes from a local CRandom with a fixed seed, so the pattern is the same
// every time; only `level` (0..2, rising with time) scales it. x: where the bar ends, in bar widths.
// PS2 prototype: C2dObjectBoostBar::_RenderShatter.
void DrawBoostBarShatter(CHudSprite *spr, float level, bool small, float x)
{
    float one = 1.0f;                   // ONLY-MATCHING: for `x * one` below; must be declared first
    CRandom rng;
    rng.b = 0x2B9D6F8;
    rng.a = -0x2B9D6F9;
    CVec4 clear;
    float columnX = 0.0f;
    CVec4 tint = kTrackColour * spr->colour;
    clear.v = _mm_setzero_ps();
    float pieceWidth = spr->size.x * 0.25f;
    float columnWidth = pieceWidth * kTenth;
    float delay = 0.02f;                // from one column to the next
    float rowHeight = spr->size.y * 0.33333334f;
    int count = 10;
    float columnU = kPoint15;           // a column's width in the texture
    if (small) {
        pieceWidth *= 0.5f;
        count = 5;
        columnU = 0.3f;
        delay = 0.04f;
    }
    CVec2 origin;                       // the right end of the piece
    float uRight = (float)count * columnU + x * krTrackTiles;
    origin.x = (x * one) * spr->size.x + spr->pos.x + pieceWidth;
    origin.y = spr->pos.y;
    float slideY = (krEdgeSag * 0.5f) * spr->size.y;
    CVec2 pts[18];
    CVec2 uvs[18];
    // From the right end to the left: each column starts to break a little later than the one before.
    for (int n = 0; n < count; n++) {
        float uLeft = uRight - columnU;
        if (level <= 2.0f) {
            if (level < 0.0f)
                level = 0.0f;
            // centre and rowV must be set up in front of the size: the registers of all that follows depend on it
            CVec2 centre(columnX - columnWidth * 0.5f, slideY * level * level);
            centre.y += rowHeight * 0.5f;
            float rowV = krTrackTopV;
            CVec2 scaledSize;           // must be assigned after its declaration
            scaledSize = spr->size * level;
            float growth = level * 0.5f + 1.0f;
            float grownWidth = growth * columnWidth;
            float grownHeight = growth * rowHeight;
            float spinRange = krTriangleSpinMax * 2.0f;
            const CVec2 &sizeRef = scaledSize;  // ONLY-MATCHING: the row reads the size through a reference
            CVec2 *rowPts = pts;
            CVec2 *rowUvs = uvs;
            // three rows of two triangles, each triangle turned and shifted at random
            for (int i = 0; i < 3; i++, rowPts += 6, rowUvs += 6, centre.y += rowHeight) {     // the step in y must stay in the header
                BoostFlameEdgeRow(rng, rowPts, rowUvs, centre, sizeRef, level, spinRange, columnWidth, rowHeight, grownWidth, grownHeight,
                                  uRight, uLeft, rowV);
            }
            float alpha = 1.0f - level * level * 0.25f;
            float fade = level * 2.0f;
            CVec4 col;
            if (1.0f > fade)
                col = Lerp(tint, clear, fade);
            else
                col = clear;
            col.w = tint.w * alpha;
            Draw2DTriangles(&col, 6, &origin, pts, uvs);
        }
        level = level - delay;
        columnX = columnX - columnWidth;
        uRight = uLeft;
    }
}

extern C2DTexture *g_boostFlameTex;     // 0x00460938
void DrawBoostFlameBody(CHudSprite *spr, float y, float v);                                // 0x496E0

// Triangle wave of period 1: 0 at whole numbers, 1 at halves.
static inline float BoostTriWave(float a)
{
    float f = (a - (float)(int)a) * 2.0f;
    if (f > 1.0f)
        f = 2.0f - f;
    return f;
}

// FUNCTION: 0x000496e0 DrawBoostFlameBody
// The flame's body over the bar (drawn after it, additive): two coloured strips (top to middle and middle to bottom of kRows)
// along x, one row of the table per ninth of the bar, until the fill's end `y` is reached. The colour is mixed from kBodyColourA to kBodyColourB by the
// row's mix plus a triangle wave of height 0.4 that moves with the time `v`. The order of the set-up statements matters.
void DrawBoostFlameBody(CHudSprite *spr, float y, float v)
{
    // 0x003AB038 rows: y top/mid/bottom, colour mix top/mid/bottom. Must be the function's own table: the game has it among the strings.
    static const float kRows[10][6] = {
        { 0.3f, 0.63f, 0.95f, 0.2f, 0.3f, 0.2f }, { 0.25f, 0.62f, 1.0f, 0.2f, 1.0f, 0.0f },
        { 0.32f, 0.7f, 0.97f, 0.0f, 0.2f, 0.9f }, { 0.28f, 0.6f, 0.99f, 0.3f, 0.0f, 0.4f },
        { 0.15f, 0.5f, 0.95f, 1.0f, 0.0f, 0.1f }, { 0.08f, 0.6f, 0.94f, 0.2f, 0.8f, 0.0f },
        { 0.02f, 0.48f, 1.0f, 0.0f, 0.4f, 0.2f }, { 0.05f, 0.57f, 0.97f, 0.7f, 0.0f, 0.0f },
        { 0.04f, 0.45f, 0.98f, 1.0f, 0.0f, 0.8f }, { 0.0f, 0.5f, 1.0f, 0.1f, 0.3f, 1.0f },
    };
    CVec2 pts1[20], pts2[20], uvs1[20], uvs2[20];
    CVec4 cols1[20], cols2[20];
    const float ninth = 0.11111111f;
    float shareStep = ninth / y;
    float overhang = krBodyLead;
    float x = -(overhang * spr->size.x);
    float span = (overhang * 2.0f + 1.0f) * ninth;
    float step = span * spr->size.x;
    float top = krCoreTop * spr->size.y;
    float height = spr->size.y * krRowLevel;
    CVec4 colourA = kBodyColourA * spr->colour;
    int rowIndex = 0;
    CVec4 colourB = kBodyColourB * spr->colour;
    int n = 0;
    float phase = v * krBodyWaveRate;
    float share;                        // of the way to the fill's end
    do {
        float rowNumber = (float)rowIndex;
        share = rowNumber * shareStep;
        float u = share * 0.2421875f + krBodyLeftU;
        const float *row = kRows[rowIndex];
        float yTop = row[0] * height + top;
        float yMiddle = row[1] * height + top;
        float yBottom = row[2] * height + top;
        float wave = BoostTriWave(rowNumber * 0.25f + phase) * krBodyWaveShare;
        CVec4 topColour = Lerp(colourA, colourB, row[3] * 0.6f + wave);
        CVec4 middleColour = Lerp(colourA, colourB, row[4] * 0.6f + wave);
        CVec4 bottomColour = Lerp(colourA, colourB, row[5] * 0.6f + wave);
        SetPoint(pts1[n], x, yTop);     SetPoint(uvs1[n], u, krBodyTopV);     cols1[n] = topColour;
        SetPoint(pts2[n], x, yMiddle);  SetPoint(uvs2[n], u, 0.0625f);        cols2[n] = middleColour;
        n++;
        SetPoint(pts1[n], x, yMiddle);  SetPoint(uvs1[n], u, 0.0625f);        cols1[n] = middleColour;
        SetPoint(pts2[n], x, yBottom);  SetPoint(uvs2[n], u, krBodyBottomV);  cols2[n] = bottomColour;
        n++;
        x = x + step;
        rowIndex++;
    } while (0.999f > share);
    Set2DTexture(g_boostFlameTex);
    Draw2DColouredVerts(&spr->pos, pts1, n, uvs1, cols1);
    Draw2DColouredVerts(&spr->pos, pts2, n, uvs2, cols2);
}
void DrawBoostFlameTiles(float y, float v, CHudSprite *spr);                                // 0x49AD0 (spr=EDI)

extern C2DTexture *g_boostTileTex[30];  // 0x004607C8 animated flame tiles

// FUNCTION: 0x00049ad0 DrawBoostFlameTiles
// Animated flame tiles from the fill's end (y) back to the left limit: one textured rectangle per tile
// (texture g_boostTileTex[(int)(30 v 0.95^i) % 30], flipped vertically every other tile); the tile cut by the
// left limit also gets a strip fading to black over the part beyond it.
// The parentheses and the order of the set-up statements must stay as they are.
void DrawBoostFlameTiles(float y, float v, CHudSprite *spr)
{
    float x = (krFlameOffset + krBarTilesOffset + y) * spr->size.x;
    float xmin = (spr->size.x * krFlickerLimit);
    float tile = (spr->size.x * krTileSpan);
    float inv = 1.0f / tile;
    float stride = (spr->size.x * (krTileSpan - krTileLap));
    float yTop = (krFlickerOriginY * spr->size.y);
    float rate = krTileFrameRate;
    float yBot = (krTileHeight + krFlickerOriginY) * spr->size.y;
    CVec2 origin(spr->pos.x - (krFlameOffset * spr->size.x), spr->pos.y);
    CVec4 cols[4];
    cols[0] = kTileColour * spr->colour;
    cols[1] = cols[0];
    CVec4 black;
    black.x = 0.0f;  black.y = 0.0f;  black.z = 0.0f;  black.w = 1.0f;
    cols[2] = cols[0] * black;
    cols[3] = cols[2];
    while (x > xmin) {
        float u0;
        float xa = x - tile;
        if (xmin > xa) {
            u0 = (xmin - xa) * inv;
            xa = xmin;
        } else {
            u0 = 0.0f;
        }
        CVec2 rect[4], uvs[4];
        rect[0].x = xa;  rect[0].y = yTop;
        uvs[0].x = u0;   uvs[0].y = 0.0f;
        rect[1].x = x;   rect[1].y = yBot;
        uvs[1].x = 1.0f; uvs[1].y = 1.0f;
        Set2DTexture(g_boostTileTex[(int)(rate * v) % 30]);
        Draw2DRects((const C2DColour *)&cols[0], &origin, rect, 1, uvs);
        if (u0 > 0.015625f) {
            rect[1].x = xa;  rect[1].y = yBot;
            uvs[1].x = u0;   uvs[1].y = 1.0f;
            float x1 = x - tile;
            float u1 = 0.0f;
            if (0.0f > x1) {
                u1 = 0.0f - x1 * inv;
                x1 = 0.0f;
            }
            rect[2].x = x1;  rect[2].y = yTop;
            uvs[2].x = u1;   uvs[2].y = 0.0f;
            rect[3].x = x1;  rect[3].y = yBot;
            uvs[3].x = u1;   uvs[3].y = 1.0f;
            Draw2DColouredVerts(&origin, rect, 4, uvs, cols);
        }
        yTop = spr->size.y - yTop;
        yBot = spr->size.y - yBot;
        x = x - stride;
        rate = rate * krTileRateStep;
    }
}

extern C2DTexture *g_boostSpriteTex;    // 0x004607C4

// FUNCTION: 0x00049e40
// The flickering halo over the bar: one textured rectangle at the sprite's position. `shade` is a new random byte every frame; it
// moves the right edge a little and, with its nibbles swapped, the brightness. `alpha` (0..1) fades and widens the halo.
// The two-statement sums must stay (in one expression the compiler factors out the 0.5), and `corners` must be declared where it is.
void DrawBoostSprite(const CHudSprite *spr, unsigned char shade, float alpha)
{
    CONV_STACK(alpha);
    CVec2 uvs[2];
    CVec4 c = kHaloColour * spr->colour;
    float a = c.w;
    float t = (float)((shade >> 4) | (shade << 4)) * 0.003921569f;
    t = t * kPoint06;
    t = t + 0.94f;
    c *= (t * alpha);
    c.w = a;
    float k = alpha * 0.5f;
    k = k + 0.5f;
    float g = (float)shade * 0.003921569f;
    g = g * kPoint06;
    g = g + 0.94f;
    float grow = g * k;
    grow = grow * (krHaloFullWidth - krShineX) + krShineX;
    CVec2 corners[2];
    corners[0].x = spr->size.x * krShineX;
    corners[0].y = spr->size.y * krHaloY;
    corners[1].x = spr->size.x * grow;
    corners[1].y = spr->size.y * krHaloEndY;
    uvs[0].x = 0.0f;
    uvs[0].y = 0.0f;
    uvs[1].x = 1.0f;
    uvs[1].y = 1.0f;
    Set2DTexture(g_boostSpriteTex);
    Draw2DRects((const C2DColour *)&c, &spr->pos, corners, 1, uvs);
}
void DrawBoostFlameTongues(CHudSprite *spr, float burnt, float time, float y);            // 0x49FD0 (y=XMM5)

extern C2DTexture *g_boostFlameTexTable[41];   // 0x00460848 animated textures of the flame tongues

// The 2D library's batch flush, inlined here (the game's separate copy is 0x1C69C0).
struct C2DVertex;
extern unsigned      g_2dVSConst[8];            // 0x004A1AE0
extern const int     g_2dPrimTable[][3];        // 0x003A7C28
extern int           g_2dPrim;                  // 0x004A1AD0
extern C2DVertex     g_2dVerts[];               // 0x00752F78
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)

// The count is read once: the game keeps it in a register over the constant upload (0x4BB59, 0x4A190).
static __forceinline void FlushBatchInline(unsigned count)
{
    D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);
    RwXbDrawWithState(g_2dPrimTable[g_2dPrim][0], count, (int)g_2dVerts, 0x18);
    g_2dBatchCount = 0;
}

// Set2DTexture with the batch flush inline. Used where the game has it so; the other places call Flush2D.
static __forceinline void Set2DTextureFlushed(C2DTexture *tex)
{
    if (tex != g_2dTexture) {
        unsigned count = g_2dBatchCount;
        if (count > 0)
            FlushBatchInline(count);
        if (tex->palette)
            D3DDevice_SetPalette(0, tex->palette);
        g_2dBoundTexture = tex;
        g_2dTexture = tex;
    }
}


// FUNCTION: 0x00049fd0
// The tongues of flame along the bar: two triangle strips of up to four segments from the fill's end `y` back to the left,
// repeated with a shorter length, each time a little slower through the textures of g_boostFlameTexTable, until the length is used up.
// burnt: how far the flame has burnt in (0..1).
void DrawBoostFlameTongues(CHudSprite *spr, float burnt, float time, float y)
{
    CONV_STACK(burnt);
    CONV_STACK(time);
    float x = spr->size.x * (krTongueLead + krTongueX + y);
    float invLength = 1.0f / x;
    float segment = spr->size.x * krStripWidth;
    segment *= 0.25f;
    float nextTongue = krStripWidth - krTongueOffset;
    nextTongue *= spr->size.x;
    float topY = (krTonguesBaseY - krTongueTipTop) * spr->size.y;
    float baseY = spr->size.y * krTonguesBaseY;
    float middleY = (baseY + topY) * 0.5f;
    float frameRate = krTongueFrameRate;
    float curve0 = krBoostTonguesShortCurve - krTongueTipTop;
    float curve1 = krTongueBigArc - krTongueTipTop;
    float curve = MixF(curve0, curve1, burnt);
    curve *= y;
    curve *= spr->size.y;
    float topStretch = burnt * 0.15f + 1.15f;   // exactly 0.15f and 0.05f (0x384A80, 0x3A69BC), not differences of constants
    float middleStretch = burnt * 0.05f + 1.1f;
    CVec2 at(spr->pos.x - spr->size.x * krFlameOffset, spr->pos.y);
    float invNext = 1.0f / nextTongue;
    CVec2 corners[10];
    CVec2 uvs[10];
    do {
        // The tongue's upper strip: from its tips, which stand above the bar, down to its middle.
        Set2DTextureFlushed(g_boostFlameTexTable[(int)(frameRate * time) % 41]);
        float v = 1.0f;
        float px = x;
        int n = 0;
        for (int k = 0; k < 5; k++) {
            float s = px * invLength;
            float top = topY - s * s * curve;
            float bot = middleY;
            if (0.125f > s) {
                top = (top - baseY) * s * 8.0f + baseY;
                bot = (bot - baseY) * s * 8.0f + baseY;
            }
            SetPoint(corners[n], px * topStretch, top);
            SetPoint(uvs[n], v, krTongueTopV);
            n++;
            SetPoint(corners[n], px * middleStretch, bot);
            SetPoint(uvs[n], v, krTongueMiddleV);
            n++;
            if (segment > px) {
                if (0.0f >= px)
                    break;
                v -= px / segment * 0.25f;
                px = 0.0f;
            } else {
                v -= 0.25f;
                px -= segment;
            }
        }
        Draw2DTexturedStrip(&spr->colour, &at, corners, n, uvs);
        // The strip below it, from the middle down: every second corner is kept from the one above.
        px = x;
        v = 1.0f;
        n = 0;
        for (int k = 0; k < 5; k++) {
            float s = px * invLength;
            float yq = baseY;
            if (s > 0.125f) {
                s -= 0.125f;
                s *= 1.14285719f;       // 8/7 (0x3B1A88 = 0x3F924925)
                float t = s;
                t *= t;
                yq = t * t;
                yq *= yq;
                yq *= spr->size.y - baseY;
                yq += baseY;
            }
            SetPoint(corners[n], px, yq);
            SetPoint(uvs[n], v, krTongueBottomV);
            n += 2;
            if (segment > px) {
                if (0.0f >= px)
                    break;
                v -= px / segment * 0.25f;
                px = 0.0f;
            } else {
                v -= 0.25f;
                px -= segment;
            }
        }
        Draw2DTexturedStrip(&spr->colour, &at, corners, n, uvs);
        // The next tongue starts further left, with its pictures at another speed.
        x = (float)(int)((x - 0.001f) * invNext) * nextTongue;
        frameRate = frameRate * krTongueRateStep;
    } while (x > 0.001f);
}
void DrawBoostFlameGlow(CHudSprite *spr, float y, float v);                                // 0x4A470

extern C2DTexture *g_boostGlowTex[20];  // 0x00460770 animated glow textures

static __forceinline void PutPair(CVec2 &d, float x, float y) { d.x = x; d.y = y; }
// FUNCTION: 0x0004a470 DrawBoostFlameGlow
// One coloured strip over the bar, from a little left of it to a little past the fill's end `y`, fading in and out over
// krGlowFade at both ends (6 points when the strip is shorter than two fades, else 8), with the animated glow texture for the
// time `v`.
void DrawBoostFlameGlow(CHudSprite *spr, float y, float v)
{
    // The order of the set-up statements must stay, and so must u in both arms (the compiler joins the two).
    CVec2 uvs[8], pts[8];
    CVec4 cols[8];
    CVec4 c;
    c.v = _mm_mul_ps(kGlowColour.v, spr->colour.v);
    const CVec4 clear(_mm_setzero_ps());
    float xs = (0.0f - krGlowLightExcess) * spr->size.x;
    float xEnd = (y + krGlowEndShift) * spr->size.x;
    float yT = krGlowPosY * spr->size.y;
    float fade = krGlowFade * spr->size.x;
    float yB = (krGlowPosY + krGlowRise) * spr->size.y;
    float uScale = (krGlowLightExcess + krGlowEndShift + 1.0f) / spr->size.x;
    PutPair(pts[0], xs, yT);
    PutPair(pts[1], xs, yB);
    PutPair(uvs[0], 0.0f, 0.0f);
    PutPair(uvs[1], 0.0f, 1.0f);
    cols[0] = clear;
    cols[1] = clear;
    float len = xEnd - xs;
    int n;
    float x, u;
    if (2.0f * fade >= len) {       // too short for two full fades: one point in the middle
        x = (xEnd + xs) * 0.5f;
        n = 6;
        u = (x - xs) * uScale;
    } else {
        float x0 = xs + fade;
        float u0 = (x0 - xs) * uScale;
        PutPair(pts[2], x0, yT);
        PutPair(pts[3], x0, yB);
        PutPair(uvs[2], u0, 0.0f);
        PutPair(uvs[3], u0, 1.0f);
        cols[2] = c;
        cols[3] = c;
        x = xEnd - fade;
        n = 8;
        u = (x - xs) * uScale;
    }
    PutPair(pts[n - 4], x, yT);
    PutPair(pts[n - 3], x, yB);
    PutPair(uvs[n - 4], u, 0.0f);
    PutPair(uvs[n - 3], u, 1.0f);
    cols[n - 4] = c;
    cols[n - 3] = c;
    float uEnd = len * uScale;
    PutPair(pts[n - 2], xEnd, yT);
    PutPair(pts[n - 1], xEnd, yB);
    PutPair(uvs[n - 2], uEnd, 0.0f);
    PutPair(uvs[n - 1], uEnd, 1.0f);
    cols[n - 2] = clear;
    cols[n - 1] = clear;
    Set2DTexture(g_boostGlowTex[(int)(v * krGlowFrameRate) % 20]);
    Draw2DColouredVerts(&spr->pos, pts, n, uvs, cols);
}
void DrawBoostFlameParticles(const float *params, CHudSprite *spr, const CBoostFlameParticle *p, int count, float now, bool small);   // 0x4A740

// The font's layout, a copy of CFont / CFontGlyph in include/render/eatrax.h: hud/hudwidget.h, included here, has a second,
// partial CFont.
struct SMvpGlyph
{
    CVec2          uv;                  // 0x00 (uv.x < 0: nothing to draw)
    CVec2          uvSize;              // 0x08
    CVec2          offset;              // 0x10
    float          advance;             // 0x18
    unsigned short code;                // 0x1C
};
// The font itself: its glyphs are sorted into 128 groups by the low seven bits of the character.
struct SMvpFont
{
    int          m_pad00;
    C2DTexture  *texture;               // 0x04
    CVec2        texSize;               // 0x08
    char         pad10[0x1C - 0x10];
    SMvpGlyph   *last;                  // 0x1C
    SMvpGlyph   *buckets[128];          // 0x20
    const SMvpGlyph *Find(unsigned short c) const
    {
        const SMvpGlyph *g = buckets[c & 0x7F];
        while (g->code != c && g != last)
            g++;
        return g;
    }
};
#define MVP_FONT ((SMvpFont *)g_graphicsManager.m_font)

// (b - a) * t + a per component (the game's subps/mulps/addps lerp).
static inline CVec4 MvpLerp4(const CVec4 &a, const CVec4 &b, float t)
{
    CVec4 r;
    r.x = (b.x - a.x) * t + a.x;
    r.y = (b.y - a.y) * t + a.y;
    r.z = (b.z - a.z) * t + a.z;
    r.w = (b.w - a.w) * t + a.w;
    return r;
}

// Lerp in assembly with its operands named directly, for DrawBoostFlameParticles: the game reads the first one straight from the
// parameter.
static __forceinline CVec4 LerpDirect(const CVec4 &a, const CVec4 &b, float t)
{
#if defined(_M_IX86)
    CVec4 r;
    __asm
    {
        mov     esi, a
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

// A vector scaled in place, component by component.
static __forceinline void ScaleBy(CVec2 &v, const CVec2 &s)
{
    v.x *= s.x;
    v.y *= s.y;
}

// The sine and cosine that SinCosVecInl returns in x and y. Must be read through functions: read directly, the products in
// DrawBoostFlameParticles get their operands in another order (0x4AC44).
static __forceinline float SinOf(const CVec4 &sc)
{
    return sc.x;
}
static __forceinline float CosOf(const CVec4 &sc)
{
    return sc.y;
}
static __forceinline void ScaleBy(CVec2 &v, float s)
{
    v.x *= s;
    v.y *= s;
}

// FUNCTION: 0x0004a740 DrawBoostFlameParticles
// The flame particles: each live particle (now - life < time < now) is a rotated textured quad at its
// ballistic position (pos + vel * age, plus params[17]/2 * age^2 in y), in bar widths of the sprite (x halved for
// the small bar). Its size (pixels, normalised by the 360x28 flame sprite) and colour go a -> b over the first
// params[13] of the life and b -> c over the rest. params: colours a/b/c at +0/+0x10/+0x20, life +0x30,
// the peak fraction +0x34, sizes a/b/c +0x38/+0x3C/+0x40, gravity +0x44. Particle: spin +0x14, scale +0x18,
// alpha +0x1C.
void DrawBoostFlameParticles(const float *params, CHudSprite *spr, const CBoostFlameParticle *p, int count, float now, bool small)
{
    float life = params[12];
    float peak = params[13] * life;
    float inv1 = 1.0f / peak;
    float inv2 = 1.0f / (life - peak);
    float grav = params[17] * 0.5f;
    float oldest = now - life;
    // All four sizes first (pixels / 360 and / 28), then each scaled in place by the sprite's size: the order must stay.
    CVec2 baseA(params[14] * 0.0027777778f, params[14] * 0.035714287f);
    CVec2 deltaA((params[15] - params[14]) * 0.0027777778f, (params[15] - params[14]) * 0.035714287f);
    CVec2 baseC(params[16] * 0.0027777778f, params[16] * 0.035714287f);
    CVec2 deltaC((params[15] - params[16]) * 0.0027777778f, (params[15] - params[16]) * 0.035714287f);
    ScaleBy(baseA, spr->size);
    ScaleBy(deltaA, spr->size);
    ScaleBy(baseC, spr->size);
    ScaleBy(deltaC, spr->size);
    CVec2 size = spr->size;
    if (small)
        size.x *= 0.5f;
    int i = 0;
    do {
        // Must be p[i] at each use: a reference to the particle changes the operand order of the sizes above.
        if (p[i].time > oldest && now > p[i].time) {
            float age = now - p[i].time;
            CVec2 pos = *(const CVec2 *)&p[i].posVel[0] + *(const CVec2 *)&p[i].posVel[2] * age;
            pos.y = pos.y + age * age * grav;
            CVec2 centre(pos.x * size.x, pos.y * size.y);
            float ang = p[i].spinScaleAlpha[0] * age;
            CVec4 col;
            CVec2 half;
            if (age < peak) {
                age *= inv1;                    // 0..1 from here on (scaled in place, 0x4A9DC)
                half = baseA + deltaA * age;
                col = LerpDirect(*(const CVec4 *)&params[0], *(const CVec4 *)&params[4], age);
            } else {
                float v = (life - age) * inv2;
                half = baseC + deltaC * v;
                col = LerpDirect(*(const CVec4 *)&params[8], *(const CVec4 *)&params[4], v);
            }
            col.w *= p[i].spinScaleAlpha[2];
            // a and b: the two half diagonals of the turned quad. Each corner's texture point must stand right behind the corner.
            CVec2 pts[4];
            CVec2 uvs[4];
            CVec4 r = SinCosVecInl(ang) * p[i].spinScaleAlpha[1];
            CVec2 a(CosOf(r), SinOf(r));
            CVec2 b(0.0f - SinOf(r), CosOf(r));
            ScaleBy(a, half);
            ScaleBy(b, half);
            pts[0] = a + centre;
            SetPoint(uvs[0], 0.0078125f, 0.001953125f);
            pts[1] = b + centre;
            SetPoint(uvs[1], 0.4921875f, 0.001953125f);
            pts[2] = centre - b;
            SetPoint(uvs[2], 0.0078125f, krSparkBottomV);
            pts[3] = centre - a;
            SetPoint(uvs[3], 0.4921875f, krSparkBottomV);
            Draw2DTexturedStrip(&col, (const CVec2 *)spr, pts, 4, uvs);
        }
        i++;
        count--;
    } while (count != 0);
}

// FUNCTION: 0x0004ae40
// Draw callback of the bar's sprite (ctx = &spr->u, which holds the CBoostFlames pointer): the segment track, then with boost in
// the bar the flame over it. While a segment is being gained (mode 2) it slides in from the right and flashes; one that is being
// lost (mode 1) blinks, then shatters and burns away. In a crash event an empty bar is not drawn.
void DrawBoostFlames(CHudSprite *spr, void *ctx)
{
    CBoostFlames *f = *(CBoostFlames * *) ctx;
    float glow = 0.0f;
    float unit = 0.25f;
    const unsigned char *flags = f->m_barState;
    bool small = f->m_small;
    if (g_game.IsCrashMode()) {
        if (f->m_fill == 0.0f) {
            return;
        }
    }
    float x = f->m_barLength;
    float y = f->m_fill;
    unsigned frame = flags[0];
    if (small) {
        x *= 0.5f;
        y *= 0.5f;
        unit = 0.125f;
    }
    Set2DTexture(g_boostFlameTex);
    Set2DTextureAddress(1);
    switch (flags[2]) {
    case BOOSTCUE_GAINED :
        {
            CVec2 corners[2];
            CVec2 uvs[2];
            float t = f->m_cueTime;
            if (t < krGainShakeStart) {
                x -= unit;
                frame--;
                corners[0].x = ((krGainShakeStart - t) * 4.444444f + x) * spr->size.x;
                corners[0].y = 0.0f;
                corners[1].x = spr->size.x * unit + corners[0].x;
                corners[1].y = spr->size.y;
                uvs[0].x = 0.0f;
                uvs[0].y = krTrackTopV;
                uvs[1].x = unit * krTrackTiles;
                uvs[1].y = krTrackBottomV;
                Draw2DRects((const C2DColour *) &spr->colour, (const CVec2 *) spr, corners, 1, uvs);
            } else if (t < 0.63f) {
                glow = (0.63f - t) * 3.030303f;
            }
            break;
        }
    case BOOSTCUE_LOST :
        {
            float level = f->m_cueTime;
            if (level < 2.2f) {
                if (0.0f >= level) {
                    x += unit;
                    frame++;
                    if (((int)(level * -16.0f) & 1) != 0) {
                        frame = 0;
                    }
                } else {
                    DrawBoostBarShatter(spr, level, small, x);
                    DrawBoostFlameParticles(&kBurstSmoke.first.x, spr, f->back, 20, f->m_cueTime, small);
                }
            }
            break;
        }
    }
    DrawBoostBarTrack(glow, frame, spr, x);
    Set2DTextureAddress(0);
    Set2DMode(1);
    DrawBoostFlameParticles(&kFlameSparks.first.x, spr, f->front, 20, f->m_clock, small);
    if (0.0f < f->m_halo) {
        DrawBoostSprite(spr, flags[1], f->m_halo);
    }
    if (0.0f < y) {
        if (y < unit) {
            y = y * 0.875f + unit * 0.125f;
        }
        DrawBoostFlameBody(spr, y, f->m_clock);
        DrawBoostFlameTiles(y, f->m_clock, spr);
        DrawBoostFlameTongues(spr, f->m_burnIn, f->m_clock, y);
        DrawBoostFlameGlow(spr, y, f->m_clock);
    }
    Set2DMode(0);
}

// FUNCTION: 0x0004b1c0
// The sprite of a pop-up message, untinted. `flames` is really the message (SBoostMsg) that DrawBoostMessage gets as its context.
void CBoostSprite::InitMessage(const CVec2 &at, const CVec2 &pivot, CBoostFlames *flames)
{
    *(CBoostFlames **)&u = flames;
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    pos = at - pivot * kMessageSize;
    size = kMessageSize;
    colour = white;
    draw = DrawBoostMessage;
}

extern C2DTexture *g_boostPipTex;       // 0x00460940 the pips (left half) and the star (right half)

// FUNCTION: 0x0004b280 BoostMessageLayout
// Lays out the text of a pop-up message as glyph rectangles (two corners and two UVs each) in g_2dCorners / g_2dUVs, starting at
// `pos`, the font scaled by 26 * scale; returns the number of rectangles.
int BoostMessageLayout(SBoostMsg *const *msg, const CVec2 *pos, const CVec2 *scale)
{
    const unsigned short *text = (const unsigned short *)(*msg)->text;
    unsigned short ch = *text;
    SMvpFont *font = MVP_FONT;
    CVec2 *corners = g_2dCorners;
    CVec2 *uvs = g_2dUVs;
    int quadCount = 0;
    const SMvpGlyph *glyph = font->Find(ch);
    CVec2 texSize = font->texSize;
    CVec2 fontScale = *scale * texSize * 26.0f;
    CVec2 cursor = *pos - CVec2(glyph->offset.x * fontScale.x, 0.0f);
    for (;;) {
        if (glyph->uv.x >= 0.0f) {
            CVec2 topLeft = cursor + fontScale * glyph->offset;
            *corners++ = topLeft;
            *uvs++ = glyph->uv;
            *corners++ = topLeft + glyph->uvSize * fontScale;
            *uvs++ = glyph->uv + glyph->uvSize;
            quadCount++;
        }
        text++;
        if (!*text)
            return quadCount;
        cursor.x = glyph->advance * fontScale.x + cursor.x;
        glyph = font->Find(*text);
    }
}

static __forceinline CVec2 Negate(const CVec2 &a)
{
    return CVec2(0.0f - a.x, 0.0f - a.y);
}

// Small changes of a vector. They must go through functions: written out, the operands of the sums and products in DrawBoostMessage
// come in another order.
static __forceinline void FlipX(CVec2 &v)
{
    v.x = 0.0f - v.x;
}
static __forceinline void AddX(CVec2 &v, float dx)
{
    v.x += dx;
}

// FUNCTION: 0x0004b4d0 DrawBoostMessage
// Draw callback of a boost pop-up message (ctx = the SBoostMsg). The text in the font texture: four copies in
// the sign shadow colour at the shadow offset +- its spread, four black copies at +- the spread, then each glyph
// as a 4-point strip shaded left to right from the HUD text colour (pale yellow) to colourLo (yellow). Then, with a level > 0,
// one pip per level after the text (the last one scaled by pipScale) and, while starFade > 0, a star spinning at angle
// starAngle after the pips (alpha * starFade).
void DrawBoostMessage(CHudSprite *spr, void *ctx)
{
    SBoostMsg *msg = *(SBoostMsg **)ctx;
    CVec2 scale = CVec2(kInvTextArea.x, kInvTextArea.y) * spr->size;
    int n;
    {
        CVec2 zero(0.0f, 0.0f);
        // Entry 0 of hud/signstyle.h's table: colour, offset, spread. Must be read as eight floats, not through the members.
        const float *style = &g_signStyle[0].colour.x;
        CVec2 offset = scale * *(const CVec2 *)&style[4];
        CVec2 spread = *(const CVec2 *)&style[6] * scale;
        {
            CVec4 shadow = *(const CVec4 *)style;
            CVec4 black;
            black.x = 0.0f;
            black.y = 0.0f;
            black.z = 0.0f;
            black.w = spr->colour.w * spr->colour.w;
            shadow.w = shadow.w * black.w;
            Set2DTexture((C2DTexture *)MVP_FONT->texture);
            n = BoostMessageLayout((SBoostMsg *const *)ctx, &spr->pos, &scale);
            // four shadow copies at offset +- spread, then four black ones at +- spread (spread.x flipped after each pass)
            int passes = 2;
            do {
                CVec2 plus = offset + spread;
                Draw2DRects((const C2DColour *)&shadow, &plus, g_2dCorners, n, g_2dUVs);
                CVec2 minus = offset - spread;
                Draw2DRects((const C2DColour *)&shadow, &minus, g_2dCorners, n, g_2dUVs);
                FlipX(spread);
            } while (--passes);
            passes = 2;
            do {
                Draw2DRects((const C2DColour *)&black, &spread, g_2dCorners, n, g_2dUVs);
                CVec2 opposite;
                opposite = Negate(spread);
                Draw2DRects((const C2DColour *)&black, &opposite, g_2dCorners, n, g_2dUVs);
                FlipX(spread);
            } while (--passes);
        }
        // The text itself, a strip of four corners for each glyph. cHi is the colour of its left end, cLo that of the right end;
        // these two names must stay, others exchange their places on the stack.
        {
            CVec4 cHi = spr->colour * g_hudManager.textColour;
            CVec4 cLo = spr->colour * g_hudManager.colourLo;
            float left = g_2dCorners[0].x;
            float span = g_2dCorners[2 * n - 1].x - left;
            float shadeStart = left - span * 0.001f;
            float invSpan = 1.0f / (span + 0.002f);
            const CVec2 *corner = g_2dCorners;
            const CVec2 *uv = g_2dUVs;
            CVec2 pts[4];
            CVec4 cols[4];
            CVec2 uvs[4];
            for (int i = 0; i < n; i++) {
                pts[0] = *corner++;
                pts[3] = *corner++;
                SetPoint(pts[1], pts[3].x, pts[0].y);
                uvs[0] = *uv++;
                SetPoint(pts[2], pts[0].x, pts[3].y);
                uvs[3] = *uv++;
                SetPoint(uvs[1], uvs[3].x, uvs[0].y);
                SetPoint(uvs[2], uvs[0].x, uvs[3].y);
                float leftShare = (pts[0].x - shadeStart) * invSpan;
                cols[0] = Lerp(cHi, cLo, leftShare);
                cols[2] = cols[0];
                float rightShare = (pts[3].x - shadeStart) * invSpan;
                cols[1] = Lerp(cHi, cLo, rightShare);
                cols[3] = cols[1];
                Draw2DColouredVerts(&zero, pts, 4, uvs, cols);
            }
        }
    }
    const CVec2 *last = &g_2dCorners[2 * n - 1];    // the text's last corner: its right edge
    if (msg->level > 0 || msg->starFade > 0.0f) {
        // The halves must be formed twice and each pair scaled in place; step must be begun first.
        float step = krPipsExtentX - 6.0f;
        CVec2 pip(krPipsExtentX * 0.5f + krPipGapX, krPipBoxHeight * 0.5f);
        ScaleBy(pip, scale);
        AddX(pip, last->x - spr->pos.x);
        CVec2 halfSize(krPipsExtentX * 0.5f, krPipBoxHeight * 0.5f);
        halfSize.x *= scale.x;
        halfSize.y *= scale.y;
        step *= scale.x;
        CVec4 col;
        col.v = spr->colour.v;
        Set2DTextureFlushed(g_boostPipTex);
        // The pips' corners go behind the four of the star; `pip` is then the place after the last one.
        char pipsLeft = msg->level;
        if (pipsLeft > 0) {
            CVec2 *corner = &g_2dCorners[4];
            CVec2 *uv = &g_2dUVs[4];
            CVec2 half = halfSize;          // must stand behind both pointers
            do {
                pipsLeft--;
                if (pipsLeft == 0)
                    ScaleBy(half, msg->pipScale);
                SetPoint(*uv, 0.0078125f, 0.015625f);
                *corner = pip - half;
                uv++;
                corner++;
                SetPoint(*uv, krPipRightU, krPipBottomV);
                *corner = half + pip;
                uv++;
                AddX(pip, step);
                corner++;
            } while (pipsLeft != 0);
        }
        if (msg->starFade > 0.0f) {
            CVec4 sinCos = SinCosVecInl(msg->starAngle);
            // Both pairs first, then the scaling: the order must stay.
            CVec2 corner0(sinCos.x, sinCos.y);
            CVec2 corner1(sinCos.y, 0.0f - sinCos.x);
            ScaleBy(corner0, halfSize);
            ScaleBy(corner1, halfSize);
            g_2dCorners[0] = corner0;
            g_2dCorners[1] = corner1;
            g_2dCorners[2] = Negate(corner1);
            g_2dCorners[3] = Negate(corner0);
            SetPoint(g_2dUVs[0], 0.5078125f, 0.015625f);
            SetPoint(g_2dUVs[1], 0.9921875f, 0.015625f);
            SetPoint(g_2dUVs[2], 0.5078125f, krPipBottomV);
            SetPoint(g_2dUVs[3], 0.9921875f, krPipBottomV);
            col.w = spr->colour.w;
            col.w *= msg->starFade;             // must be two statements, before `at`
            CVec2 at;
            at = pip + spr->pos;
            Draw2DTexturedStrip(&col, &at, g_2dCorners, 4, g_2dUVs);
        }
        if (msg->level > 0) {
            col.w = spr->colour.w;
            Draw2DRects((const C2DColour *)&col, &spr->pos, &g_2dCorners[4], msg->level, &g_2dUVs[4]);
        }
    }
}

// FUNCTION: 0x0004bf10
void CBoostFlames::Reset()
{
    for (int i = 0; i < 20; i++) {
        front[i].time = -9999.0f;
        back[i].time = -9999.0f;
    }
    m_clock = 0.0f;
    m_barLength = 0.0f;
    m_fill = 0.0f;
    m_halo = 0.0f;
    m_burnIn = 0.0f;
    m_cueTime = 0.0f;
    m_barState[0] = false;
    m_barState[1] = false;
    m_barState[2] = false;
    m_small = false;
    m_lastEarned = 0.0f;
    m_dueParticles = 0.0f;
    m_level = 0.0f;
    m_frontIndex = 0;
    m_52c = 0;
}

// One pop-up message slot at construction: its text string, no sprite, not linked, no level yet.
static __forceinline void InitBoostMsg(SBoostMsg *m, int textIndex)
{
    int text = (int)g_textBank->strings[textIndex];
    m->level = -1;
    m->spr = 0;
    m->next = 0;
    m->text = text;
    m->pipScale = 1.0f;
    m->starAngle = 0.0f;
    m->starFade = 0.0f;
}

// The same for messages 0 and 1, whose stores come in another order in the game.
static __forceinline void InitBoostMsg0(SBoostMsg *m, int textIndex)
{
    int text = (int)g_textBank->strings[textIndex];
    m->text = text;
    m->spr = 0;
    m->next = 0;
    m->pipScale = 1.0f;
    m->starAngle = 0.0f;
    m->starFade = 0.0f;
    m->level = -1;
}
static __forceinline void InitBoostMsg1(SBoostMsg *m, int textIndex)
{
    int text = (int)g_textBank->strings[textIndex];
    m->spr = 0;
    m->text = text;
    m->next = 0;
    m->level = -1;
    m->pipScale = 1.0f;
    m->starAngle = 0.0f;
    m->starFade = 0.0f;
}

// FUNCTION: 0x0004bfc0 ?Init@CB3HUDBoostBar@@QAE_NHHH_N0PAVCB3HUDComponent@@@Z
// Sets up the widget's pools, the flame strip sprite, the seven pop-up message slots (ONCOMING, DRIFT, NEAR MISS, AIR,
// TAILGATING, GRINDING, RUBBING) and the slide root. Returns true.
// The seed must be stored through a pointer and `layer` read in a statement of its own: the order of the stores depends on both.
bool CB3HUDBoostBar::Init(int anchor, int flags, int player, bool showMessages, bool small, CB3HUDComponent *partner)
{
    CB3HUDComponent::Init(2, player, 9, 1, anchor, flags);
    if (m_owner->layoutMode == 2) {     // two players share the screen
        CVec2 scale(0.75f, 0.75f);
        m_root->size = scale;
    }
    AdjustScalingForSplitScreen();
    CHudView *view = &m_owner->players[m_player].view;
    m_showMessages = showMessages;
    m_ref = &g_raceState.racerPool[player].progress;
    m_flamePool = m_poolId + 1;
    m_flame = view->AllocSprite(m_flamePool, m_root);
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CVec2 pivot(0.0f, 1.0f);
    CVec2 pos(0.0f, 0.0f);
    ((CBoostSprite *)m_flame)->InitFlame(pos, pivot, white, &m_flames);
    m_flames.Reset();
    m_flames.m_barLength = ((float)m_ref->boostBar.m_level + 1.0f) * 0.25f;
    m_flames.m_small = small;
    CRandom *r = &m_rng;
    r->b = 0x02B9D6F8;
    r->a = 0xFD462907;
    m_flamePos = m_flame->pos;
    m_564 = false;
    m_565 = false;
    m_566 = false;
    m_567 = false;
    m_568 = false;
    m_569 = false;
    m_lastLevel = false;
    m_baseY = m_flame->size.y * 0.5f + m_flame->pos.y;
    InitBoostMsg0(&m_msgs[0], 0x83C);   // ONCOMING
    InitBoostMsg1(&m_msgs[1], 0x83D);   // DRIFT
    InitBoostMsg(&m_msgs[2], 0x83E);    // NEAR MISS
    InitBoostMsg(&m_msgs[3], 0x83B);    // AIR
    InitBoostMsg(&m_msgs[4], 0x83F);    // TAILGATING
    InitBoostMsg(&m_msgs[5], 0x840);    // GRINDING
    InitBoostMsg(&m_msgs[6], 0x841);    // RUBBING
    m_msgList = 0;
    m_partner = partner;
    m_slidePos = m_root->pos;
    CVec4 white2;
    white2.x = 1.0f;
    white2.y = 1.0f;
    white2.z = 1.0f;
    white2.w = 1.0f;
    CGt2dFrame *layer = (CGt2dFrame *)m_owner->players[m_player].view.layer;
    m_partnerRoot = (CHudSprite *)layer->AddChildAt(&m_slidePos, &m_root->size, &white2);
    m_slideTime = -1.0f;
    m_full = true;
    return true;
}

// Not a function of the game: its static initialisers call MakeUVRect 0x4D990 directly.
CUVRect::CUVRect(const CVec2 &texSize, const CVec2 &topLeft, const CVec2 &size)
{
    *this = MakeUVRect(topLeft, size, texSize);
}

static __forceinline void SetPair(float *p, float x, float y)
{
    p[0] = x;
    p[1] = y;
}

static __forceinline void SetByte(unsigned char &d, unsigned char v)
{
    d = v;
}

// CRandom::Int with the step written as one sum. In Animate the particles in front of the bar must use this form, the burst
// behind it CRandom::Int's own.
static __forceinline unsigned RandStep(CRandom &r)
{
    r.a = (r.a << 16) + (r.a >> 16) + r.b;
    r.b = r.a + r.b;
    return r.a;
}

static __forceinline float RandUnit(CRandom &r)
{
    unsigned bits = RandStep(r);
    float f = (float)bits;
    return f * krRandomIntToUnit;
}

static __forceinline float RandUnitInt(CRandom &r)
{
    unsigned bits = r.Int();
    float f = (float)bits;
    return f * krRandomIntToUnit;
}

static __forceinline float LerpRange(float a, float b, float t)
{
    return t * (b - a) + a;
}

// FUNCTION: 0x0004c390 ?Animate@CB3HUDBoostBar@@QAEXM@Z
// One frame of the bar: its length (segments = boost level + 1, in quarters), the level-change mode +0x53A (1: a segment
// lost, a burst of 20 back particles; 2: a segment gained) with its sounds and the gain shake, the fill, the strength of the
// halo (m_halo) and of the flame (m_burnIn), the front particles while the bar fills or the car boosts (16 per second), and
// the flame sprite's slide.
// The statement order matters in many places, and `m_cueTime = -0.5f` must stand in both branches.
void CB3HUDBoostBar::Animate(float dt)
{
    unsigned char *flags = m_flames.m_barState;
    float invMax = 1.0f / m_ref->boostBar.m_size;
    CVec2 shake(0.0f, 0.0f);
    bool rising = false;
    float &clock = m_flames.m_clock;
    clock = dt + clock;
    SetByte(m_flames.m_barState[1], (unsigned char)m_rng.Int());
    int level = m_ref->boostBar.m_level + 1;
    if (m_lastLevel == 0)
        m_lastLevel = (unsigned char)level;
    if (m_slideTime >= 0.0f) {
        float t = dt;
        t += m_slideTime;
        m_slideTime = t;
        CVec2 pos = m_slidePos;
        if (t < 1.0f)
            pos.y = (pos.y + krSlideInDistance) - t * krSlideInDistance;
        m_partnerRoot->pos = pos;
    }
    // A segment more or less than last time: start the animation for it.
    int prev = m_lastLevel;
    float len = (float)level * 0.25f;
    m_flames.m_barLength = len;
    if (level != prev) {
        if (level < prev) {
            m_flames.m_cueTime = -0.5f;
            flags[2] = BOOSTCUE_LOST;
            float t = 0.5f;
            float vx = krLossEarlyDriftX;
            float vxStep = (krBurstMinRateX - krLossEarlyDriftX) * 0.05f;
            float vy = (krSparksLowerRise - krSparkFirstRise) * 0.5f + krSparkFirstRise;
            for (int k = 0; k < 20; k++) {
                CBoostFlameParticle *p = &m_flames.back[k];
                p->time = t;
                SetPair(p->posVel, len, 0.5f);
                SetPair(p->posVel + 2, vx, vy);
                float spin = RandUnitInt(m_rng);
                spin *= -15.707964f;
                p->spinScaleAlpha[1] = 1.0f - (float)k * 0.025f;
                p->spinScaleAlpha[2] = 1.0f;
                p->spinScaleAlpha[0] = spin;
                t += 0.0495f;
                vx += vxStep;
            }
        } else {
            m_flames.m_cueTime = -0.5f;
            flags[2] = BOOSTCUE_GAINED;
        }
    }
    bool full = m_full;
    m_lastLevel = (unsigned char)level;
    if (full || 1.0f < m_slideTime) {
        int mode = flags[2];
        float prev = m_flames.m_cueTime;
        m_flames.m_cueTime = dt + m_flames.m_cueTime;
        float t = m_flames.m_cueTime;
        switch (mode) {                 // must be a switch with this case first (0x4CC43)
        case BOOSTCUE_GAINED:
            if (t > krGainShakeStart) {
                if (prev <= krGainShakeStart)
                    g_sfx.PlayBoostGain();
                if (m_flames.m_cueTime < 0.70000005f) {
                    float u = m_flames.m_cueTime - krGainShakeStart;
                    CVec4 sc;
                    sc = SinCosVec(u * 62.831856f);
                    shake.x = (krGainShakeWidth - u * 125.0f) * sc.x;
                }
            }
            break;
        case BOOSTCUE_LOST:
            if (prev <= 0.0f && m_flames.m_cueTime > 0.0f)
                g_sfx.PlayBoostLoss();
            break;
        }
    }
    flags[0] = g_game.IsCrashMode() ? 0 : level;
    // The fill runs up to its new place and drops at once; `rising` while it still runs.
    const CRaceProgress *prog = m_ref;
    if (prog->boostBar.m_fill >= prog->boostBar.m_minFill || prog->boostBar.m_boosting) {
        float target = m_flames.m_barLength * (prog->boostBar.m_fill * invMax);
        if (target > m_flames.m_fill) {
            if (flags[2] != BOOSTCUE_GAINED || 1.2f < m_flames.m_cueTime) {
                if (target - m_flames.m_fill > 0.025f)
                    rising = true;
                m_flames.m_fill = krBarFillSpeed * dt + m_flames.m_fill;
                if (m_flames.m_fill > target)
                    m_flames.m_fill = target;
            }
        } else {
            m_flames.m_fill = target;
        }
    } else {
        m_flames.m_fill = 0.0f;
    }
    if (prog->boostBar.m_boosting || rising) {
        m_flames.m_burnIn = dt * krBurnInRate + m_flames.m_burnIn;
        if (1.0f < m_flames.m_burnIn)
            m_flames.m_burnIn = 1.0f;
        m_flames.m_dueParticles = dt * krSparkRate + m_flames.m_dueParticles;
        if (1.0f <= m_flames.m_dueParticles) {
            do {
                CBoostFlameParticle *p = &m_flames.front[m_flames.m_frontIndex];
                p->time = m_flames.m_clock;
                unsigned yBits = RandStep(m_rng);
                p->posVel[0] = MaxF(m_flames.m_fill - 0.05f, 0.0f);
                p->posVel[1] = (float)yBits * krRandomIntToUnit * 0.5f;
                float y = p->posVel[1];
                unsigned xBits = RandStep(m_rng);
                float r = (float)xBits * krRandomIntToUnit;
                p->posVel[2] = LerpRange(krSparkMinRateX, krSparkMaxRateX, r);
                p->posVel[3] = LerpF(krSparkFirstRise, krSparksLowerRise, y);
                float spin = RandUnit(m_rng);
                p->spinScaleAlpha[1] = 1.0f;
                p->spinScaleAlpha[2] = 1.0f;
                p->spinScaleAlpha[0] = spin * -31.415928f;
                if (++m_flames.m_frontIndex == 20)
                    m_flames.m_frontIndex = 0;
                m_flames.m_dueParticles -= 1.0f;
            } while (1.0f <= m_flames.m_dueParticles);
        }
    } else {
        m_flame->pos = m_flamePos;
        m_flames.m_burnIn = m_flames.m_burnIn - dt * 2.0f;
        if (m_flames.m_burnIn < 0.0f)
            m_flames.m_burnIn = 0.0f;
    }
    if (rising || m_ref->boostBar.m_earned > m_flames.m_lastEarned) {
        m_flames.m_halo = dt * krHaloFadeInRate + m_flames.m_halo;
        if (1.0f < m_flames.m_halo)
            m_flames.m_halo = 1.0f;
    } else {
        m_flames.m_halo = m_flames.m_halo - dt * krHaloFadeOutRate;
        if (m_flames.m_halo < 0.0f)
            m_flames.m_halo = 0.0f;
    }
    m_flames.m_lastEarned = m_ref->boostBar.m_earned;
    m_flame->pos = m_flamePos + CVec2(shake.x, 0.0f);
}

extern float g_nearMissChainTime;           // 0x003F73D0 (5.0)

// InitMessage must be called through this wrapper: called directly from a function with vector locals it gets fewer of its
// parameters in registers.
static __forceinline void BoostMsgInitGlowW(CBoostSprite *spr, const CVec2 &at, const CVec2 &pivot, CBoostFlames *flames)
{
    spr->InitMessage(at, pivot, flames);
}

// FUNCTION: 0x0004d130 ?UpdateBoostMessage@CB3HUDBoostBar@@QAE_NHPBUSBoostMsgSrc@@MM@Z
// Advances one pop-up message from its source record (a CThresholdTracker, score/scorestate.h). `least`: the value
// (metres, seconds) from which on the message shows. While the driver keeps at it the message has the level reached so
// far, afterwards the last one. A new level makes its pip pop up at twice the size (pipScale goes back to 1); the star turns
// while a next level can still be reached (for NEAR MISS slower and slower, until the chain's time is over). The sprite is
// allocated and linked into the live list the first time. Returns true when it was just created.
bool CB3HUDBoostBar::UpdateBoostMessage(int idx, const SBoostMsgSrc *src, float least, float dt)
{
    SBoostMsg *m = &m_msgs[idx];
    CBoostSprite *old = m->spr;
    bool active = false;
    bool created = false;
    signed char level = -1;
    bool had = old != 0;
    if (src->active) {
        if (src->value >= least) {
            level = src->levelA;
            active = true;
            if (m->level > level)
                m->level = -1;
            goto update;
        }
    } else if (src->lastValue >= least) {
        level = src->levelB;
    }
    if (!had)
        return false;
update:
    if (level > -1 && level > m->level) {
        m->level = level;
        m->pipScale = krPipPopScale;
        m->starAngle = 0.0f;
    }
    m->pipScale = m->pipScale - dt * 5.0f;
    if (m->pipScale < 1.0f)
        m->pipScale = 1.0f;
    if (level == src->count - 1) {
        m->starFade = 0.0f;
    } else if (active) {
        if (idx == 2) {
            m->starAngle = (1.0f - (m_ref->time - src->time) / g_nearMissChainTime) * krLastStarSpinRate * dt + m->starAngle;
            m->starFade = 1.0f;
        } else {
            m->starAngle = krStarRollRate * dt + m->starAngle;
            m->starFade = 1.0f;
        }
    } else {
        m->starFade = m->starFade - dt * 5.0f;
    }
    if (!m->spr) {
        CHudView *view = &m_owner->players[m_player].view;
        m->spr = (CBoostSprite *)view->AllocSprite(m_poolId, m_root);
        m->y = m_baseY - krMessageDrop;
        m->next = m_msgList;
        m_msgList = m;
        CVec2 pivot(0.0f, 0.0f);
        CVec2 at(krMessageX, m->y);
        BoostMsgInitGlowW(m->spr, at, pivot, (CBoostFlames *)m);
        created = true;
    }
    if (active)
        m->timeLeft = 0.85f;
    m->lastTimeLeft = m->timeLeft;
    return created;
}

// The sound of a new message. Must stay a wrapper: a direct call to Play in MessagesUpdate changes how FindSound 0x1C9E50 gets
// its parameters in the whole program.
static __forceinline void BoostMessageCue(float volume)
{
    g_sfx.Play(g_sfx.m_gameBank, SOUND_HUD_POPUP, volume, 1.0f, false, 0.0f);
}
// FUNCTION: 0x0004d310 ?MessagesUpdate@CB3HUDBoostBar@@QAEXM@Z
// Updates six of the seven pop-up messages from the source records (3, AIR, is never shown here; a sound plays when one has
// just got a sprite), then walks the live list: a message whose time has run out frees its sprite and resets, the others
// scale, fade and slide towards their slot (each slot is 26 pixels above the one before).
// ONLY-MATCHING: the constants must be named ones, not literals: how many there are decides the order of the instructions behind
// the sound. krPipPopScale (for the 2 of the size), krUnitScale and krStarStartAngle are used only for that.
void CB3HUDBoostBar::MessagesUpdate(float dt)
{
    CVec4 colour;
    bool created = false;
    if (UpdateBoostMessage(0, (const SBoostMsgSrc *)&m_ref->oncoming, krMessageTopLevel, dt))
        created = true;
    if (UpdateBoostMessage(1, (const SBoostMsgSrc *)&m_ref->drift, 0.0f, dt))
        created = true;
    if (UpdateBoostMessage(2, (const SBoostMsgSrc *)&m_ref->nearMiss, 0.0f, dt))
        created = true;
    if (UpdateBoostMessage(4, (const SBoostMsgSrc *)&m_ref->tailgating, krMessageLowLevel, dt))
        created = true;
    if (UpdateBoostMessage(5, (const SBoostMsgSrc *)&m_ref->grinding, krMessageLowLevel, dt))
        created = true;
    if (UpdateBoostMessage(6, (const SBoostMsgSrc *)&m_ref->rubbing, krMessageLowLevel, dt))
        created = true;
    float rate = dt * krMessageSpeed;
    float base = m_baseY - krMessageDrop;
    float low = base - krMessageHeight;
    colour.x = 1.0f;
    colour.y = 1.0f;
    colour.z = 1.0f;
    colour.w = 1.0f;
    if (created) {
        float volume = g_sfx.m_popup;
        BoostMessageCue(volume);
    }
    SBoostMsg *prev = 0;
    for (SBoostMsg *m = m_msgList; m; m = m->next) {
        m->timeLeft = m->timeLeft - dt;
        float alpha = krUnitScale;
        CVec2 grow(0.0f, 0.0f);
        if (m->timeLeft < 0.0f) {
            CHudView *view = &m_owner->players[m_player].view;
            ((CFeTexDict *)view)->FreeInline(m->spr, m_poolId);
            m->spr = 0;
            if (!prev)
                m_msgList = m->next;
            else
                prev->next = m->next;
            m->next = 0;
            m->level = -1;
            m->pipScale = krPipRestScale;
            m->starAngle = krStarStartAngle;
            m->starFade = 0.0f;
            continue;
        }
        if (m->timeLeft < krMessageFadeTime) {
            float fade = m->timeLeft * (1.0f / krMessageFadeTime);
            grow = kMessageSize * ((krUnitScale - fade) * krMessageShrink);
            alpha = fade;
        } else if (!(m->lastTimeLeft > m->timeLeft)) {  // never while time runs: lastTimeLeft is this frame's, before dt came off
            float d = (m->timeLeft - m->lastTimeLeft) * (1.0f / krMessageGrowTime);
            grow = kMessageSize * d * krMessageGrowth;
        }
        colour.w = alpha;
        m->spr->colour.v = colour.v;
        m->spr->size = grow * krPipPopScale + kMessageSize;
        float y = MinF(m->y, base);
        if (low > y)
            y = MinF(y + rate, low);
        else if (y > low)
            y = MaxF(y - rate, low);
        m->spr->pos = CVec2(krMessageX, y) - grow;
        m->y = y;
        low = low - krMessageHeight;
        base = base - krMessageHeight;
        prev = m;
    }
}

// FUNCTION: 0x0004d800
// CONV_ALIGN_NEED must stay: the game aligns the stack here although no local needs it.
void CB3HUDBoostBar::Update(float dt)
{
    CONV_ALIGN_NEED();
    Animate(dt);
    if (m_showMessages)
        MessagesUpdate(dt);
}

// FUNCTION: 0x0004d830
// The HUD changes from state b to state a. In state 3 (the camera shows a takedown) the bar moves to the partner widget once
// the change is complete; else it comes back to this one.
void CB3HUDBoostBar::UpdateTransition(float t, bool fadeIn, int a, int b)
{
    m_full = fadeIn && t == 1.0f;
    if (a == 3) {
        if (t == 1.0f)
            AttachToPartner();
    } else if (m_full || !fadeIn) {
        AttachToSelf();
    }
    CB3HUDComponent::UpdateTransition(t, fadeIn, a, b);
}

// The slide-in start: `from` moved 150 pixels down. Must stay an inline helper: a vector local in the caller itself would leave
// MoveSprite fewer parameters in registers than in the game.
static inline void SetSlideStart(CHudSprite *root, const CVec2 &from)
{
    CVec2 pos = from;
    pos.y += krSlideInDistance;
    root->pos = pos;
}

// FUNCTION: 0x0004d8b0
// Moves the flame into the partner widget's pool, parents it to the partner's root and starts the
// slide-in from 150 units below.
void CB3HUDBoostBar::AttachToPartner()
{
    int pool = m_partner->m_poolId + 1;
    m_owner->players[m_player].view.MoveSprite(m_flame, m_flamePool, pool);
    m_flamePool = pool;
    m_flame->parent = m_partnerRoot;
    m_slideTime = 0.0f;
    SetSlideStart(m_partnerRoot, m_slidePos);
}

// FUNCTION: 0x0004d940
// The reverse: the flame back into this widget's own pool and under its own root.
void CB3HUDBoostBar::AttachToSelf()
{
    int pool = m_poolId + 1;
    m_owner->players[m_player].view.MoveSprite(m_flame, m_flamePool, pool);
    m_flamePool = pool;
    m_flame->parent = m_root;
    m_slideTime = -1.0f;
}

// The game has one object here: this is a second copy of this file's krRandomIntToUnit (2^-32), for the other files whose inlined
// random functions read it. It must stay apart: a constant that other files can see costs DrawBoostBarShatter and Animate their code.
float g_breakerRandScale = 2.32830644e-10f;              // 0x0054f46c

// FUNCTION: 0x0004d990
// UV rectangle from texel coordinates: uv0 = topLeft / texSize, uv1 = uv0 + size / texSize, uv2/uv3 the
// other two corners (the 2D library's corner order). Returned through the hidden slot.
CUVRect MakeUVRect(const CVec2 &topLeft, const CVec2 &size, const CVec2 &texSize)
{
    CVec2 inv(1.0f / texSize.x, 1.0f / texSize.y);
    CUVRect r;
    r.uv0 = topLeft * inv;
    CVec2 sz = size * inv;
    r.uv1 = sz + r.uv0;
    r.uv2.x = r.uv1.x;
    r.uv2.y = r.uv0.y;
    r.uv3.x = r.uv0.x;
    r.uv3.y = r.uv1.y;
    return r;
}

unsigned int g_2dBatchCount;                             // 0x004A1B9C
