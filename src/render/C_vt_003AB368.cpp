// C_vt_003AB368 (config/tu_split.csv tu 90, 0x48680-0x4DA90, .CRT$XCU segment 84).
// A HUD widget (include/render/boostwidget.h) and the 2D library's sprite-pool helpers it uses.
// The range is probably several files (the HUD bar draw callbacks and the tuning tables of segment
// 84; docs/research/file-split.md). CRandom::Float (0x48760) reads this TU's own copy of H1's 1/2^32
// (0x54F46C, XCU segment 84), so it was compiled here (consolidation4 moved it from core/random.cpp).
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
#include "game/raceobj.h"
#include "cg1/twod.h"
#include "core/textbank.h"
#include "game/racers.h"
#include "audio/sfxplayer.h"
#include "hud/signstyle.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 97 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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
const float krBurnInRate      = 5.0f;                                   // the flame behind the bar while boosting, per second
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
const float krBodyLeftU       = 0.75f;                                  // the flame's body behind the bar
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
const float krSparkRate       = 16.0f;                                  // particles per second while the bar fills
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
const float krMessageLowLevel = 1.0f;
const float krStarHeightShare = 0.6f;
const float krMessageTopLevel = 100.0f;                                 // the levels messages 0 and 4 to 6 start at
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
// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions.
inline float UnplacedConstants97(float r) { return r * krGainLead + r * krGainFlashTime + r * krGainShakeTime + r * krGainShakeRate + r * krFullBarPixels + r * krTrackLeftU + r * krNotchLeftU + r * krNotchRightU + r * krNotchTopV + r * krNotchBottomV + r * krLossTime + r * krLossBlinkRate + r * krLossEdgeTime + r * krLossEdgeTiles + r * krBodyRightU + r * krBodyRowShare + r * krSparkLeftU + r * krSparkRightU + r * krSparkTopV + r * krSparkBottomV + r * krSparkMaxTurns + r * krBurstDelay + r * krBurstTime + r * krMessageHoldTime + r * krMessageLowLevel + r * krStarFadeTime + r * krPipPopTime + r * krStarStartAngle + r * krPipOverlap + r * krPipLeftU + r * krPipTopV + r * krPipRestScale; }

// b3x: one object, 0x54F46C: H1's krRandomIntToUnit of this file is what every inlined CRandom::Float reads (0x4878E).

extern const float g_k387C04;  // 0x00387C04
#include "core/vec4init.h"

// FUNCTION: 0x00048680
// sin and cos of an angle in x and y (z and w are left unset). Called from 0x4CCCC and the HUD
// (0x5AD53). esc519: `extern inline` like SinCosVec2 (0x4C390 spills an XMM value across it).
extern inline __declspec(noinline) CVec4 SinCosVec(float angle)
{
    CVec4 r;
    r.x = Sin(angle);
    r.y = Cos(angle);
    return r;
}

// FUNCTION: 0x000486e0
// sin/cos of two angles: (sin a, cos a, sin b, cos b). Callers 0x5644E, 0x10302F, 0x189D06.
// esc516: `extern inline` (esc514's COMDAT form): its callers reload XMM values after the call although the body
// writes only XMM0 (0x189CDE store / 0x189D38 reload, 0x563C1 / 0x56497), the clobber-all signature.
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
// CRandom (include/core/random.h): next value in [0,1). this in EAX, result on x87; 37 call sites
// across the game.
// esc516: `extern inline` (esc514's COMDAT form): callers spill XMM values across it although it writes no XMM
// register (0x10CFA8 store / 0x10CFC3 reload; 7 of 36 sites, none kept). noinline: the small body would expand.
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

// esc447: CRandom::Float's body for the sites the game expands (CB3HUDBoostBar::Animate 0x4C390 makes no call).
static __forceinline float RandFloatInl(CRandom &r)
{
    return (float)r.Int() * krRandomIntToUnit;
}

// FUNCTION: 0x00048800
// (esc569: MATCH, 8 -> 0: the flames store through a named `CBoostFlames **slot = (CBoostFlames **)&u` local
// (found by permuter --gen mix in 36 s; the local works anywhere in the body). Was NONMATCHING: the store of pos.x is scheduled one instruction later, all else same; tried: named off/p locals, size first, scalar CVec2 ctor, size via pointer, u first, CHudSprite::Place header inline, dropping the driver's direct call; esc274 (all 8): one expression, CVec2 &pos / CBoostSprite & reference locals, size reference/pointer locals, &g_boostFlameSize escaped; suspect: store scheduling, matched look-alike SetupRect 0x1C18A0 has the same body shape; esc324: CONV_STACK_THIS() (the matched 0x4E3B0 SetPopupBar has it) = same 8; note the matched InitGlow 0x4B1C0 (mul by a global like this one) has the late pos.x store in the game too, SetupRect/0xC7C60/0x4E3B0 (mul by params) the early one; class: scheduler tie; best score 8)
// The flame strip: `pivot` (0..1) of the strip's size is placed at `pos`.
void CBoostSprite::InitFlame(const CVec2 &at, const CVec2 &pivot, const CVec4 &tint, CBoostFlames *flames)
{
    const CVec2 off = pivot * kFlameStripSize;
    pos = at - off;
    size = kFlameStripSize;
    colour = tint;
    draw = DrawBoostFlames;
    // matching: the store goes through a named pointer local; `*(CBoostFlames **)&u = flames` directly keeps the
    // pos.x store one instruction late (esc569).
    CBoostFlames **slot = (CBoostFlames **)&u;
    *slot = flames;
}

// MVP drafts (mvploop35): the boost bar's per-frame state and its segment track


// m40x: point - centre; the compare with equal arms is for the match only (see BoostFlameFrame).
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

// Tuning of the boost flame's trailing edge (.data/.bss, set by the start-up initialisers; placeholder names).

// FUNCTION: 0x000488a0 BoostFlameFrame (m40x 62 -> MATCH in 19 builds, computed with regorder.py; before: m12r unchanged, 17 forms: equal-arm statements 62, a block border 68-145;m9r unchanged, 39 forms: everything follows from ONE row, corners[2].x loaded before k is formed. Equal arms on addresses, on components, on k, `* one`: 62; volatile reads of one to four corner components with scalar operators 63-87; k behind the difference 90-119; m4b unchanged, 26 forms: 62-184, ctr through a reference 85-124;m2b unchanged, 12 forms: ternaries on ctr / k 62, volatile corner reads 201-212, ctr by component 224; m1b unchanged, 11 forms: the corner components read into locals before k 233-264, k after ctr 119, k written out in both lines 88. l1b:y subtracted first through a helper 56 with registers masked no better, not kept; add / subtract order and by-value reads 62, `+=` 206. h9b: 62 holds, 170 climber builds with lerp / scale-about-a-point helpers, the corners through references, copies or pointers, k in four places. h2f: 62 holds, two climbs over statement order and operand forms (125 builds in the second) found nothing lower. Older: score 76 (esc348; the old note's convention/frame differences are gone): 47 regalloc in the glow block only: the game loads corners[3].x, corners[2].x, corners[3].y before computing k = 5 - glow*4, ours loads corners[2].x after k, so XMM2/3/4/5 roles shift; tried (esc348): ctr before k (133); esc534, no gain: `CVec2 d = corners[3] - corners[2]` after k (76, same code), d before k,
// c2/c3 copies before k, c2 copy only, k inlined into both corner lines (all worse); untried: explicit component statements)
// The bar's segment track: one textured rectangle `x` bar-widths long (uv row 0.1309..0.2441, 6 tiles per
// width); for frame > 1 the last notch is cut off and drawn from the frame's uv row, and with glow > 0 the
// notch is drawn again from the next row, plus a copy scaled by 5 - 4 * glow about its 60% point.
void BoostFlameEdge(CHudSprite *spr, float level, bool small, float x);                 // 0x48C00 (x=XMM2)
void BoostFlameFrame(float glow, unsigned frame, CHudSprite *spr, float x);              // 0x488A0 (frame=ECX, spr=ESI, x=XMM2)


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
void BoostFlameFrame(float glow, unsigned frame, CHudSprite *spr, float x)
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
        // m40x: the compares with equal arms (here and in SubFromCentre) are there for the match only, 62 -> 0: they give corners[3].y,
        // corners[2].y and ctr.x one use more, so the register allocator takes them in the game's order (y before x, ctr.x before
        // corners[3]; tools/regorder.py). One level here scores 8, none 30.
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

// SinCosVec (0x48680) expanded in DrawBoostGlow's star (w37b): the game copies the whole CVec4 result (z, w unset).
static __forceinline CVec4 SinCosVecInl(float a)
{
    CVec4 r;
    r.x = Sin(a);
    r.y = Cos(a);
    return r;
}

// SinCosVec2 (0x486E0) expanded: 0x48C00 inlines its own copy rather than calling it.
static __forceinline CVec4 SinCosVec2Inl(float a, float b)
{
    CVec4 r;
    r.x = Sin(a);
    r.y = Cos(a);
    r.z = Sin(b);
    r.w = Cos(b);
    return r;
}

extern const float g_k3A69C4;  // 0x003A69C4
extern const float g_k384A80;  // 0x00384A80

// The generator's next value in [0, 1) (m57x: CGtRandom::RandomReal in the PS2 map).
static __forceinline float RandReal(CRandom *r)
{
    return (float)r->Int() * krRandomIntToUnit;
}

// m57x: one row of 0x48C00's edge, two triangles, each turned and shifted at random. A function of its own: its locals are then
// numbered behind the first inlined call of BoostFlameEdge, which orders the reloads at the end of the outer loop (0x4967B).
static __forceinline void BoostFlameEdgeRow(CRandom &rng, CVec2 *q, CVec2 *t, const CVec2 &org, const CVec2 &size, float level, float range,
                                            float w40, float h3, float c, float b, float v, float vPrev, float &uv)
{
    // one variable for every draw: the first turn is then finished in front of the second draw
    float f = RandReal(&rng);
    float ra = (f - 0.5f) * range;
    f = RandReal(&rng);
    float rb = (f - 0.5f) * range * level;
    ra *= level;
    CVec4 sc = SinCosVec2Inl(ra, rb);
    // Each shift draws two values but uses the second for both coordinates. The first ones are never read; as locals of their own
    // they give the operand order of the sums below its symbol numbers (as plain calls 191, one shared local 191).
    float shiftX = RandReal(&rng);
    f = RandReal(&rng);
    CVec2 jit = size * CVec2(MixF(krEdgeJitterMinX, krEdgePieceShiftRightX, f), MixF(krEdgeShiftMinY, krBarRagSpreadBottomY, f));
    CVec2 at = jit + org;
    CVec2 du(sc.y * w40, sc.x * h3);
    CVec2 dv(-(sc.x * w40), sc.y * h3);
    q[0] = at - (du + dv) * 0.5f;
    q[1] = q[0] + du;
    q[2] = q[1] + dv;
    float shiftX2 = RandReal(&rng);
    f = RandReal(&rng);
    CVec2 jit2 = size * CVec2(MixF(krEdgeJitterMinX, krEdgePieceShiftRightX, f), MixF(krEdgeShiftMinY, krBarRagSpreadBottomY, f));
    at = jit2 + org;
    CVec2 du2(sc.w * c, sc.z * b);
    CVec2 dv2(-(sc.z * c), sc.w * b);
    q[3] = at + (du2 + dv2) * 0.5f;
    q[4] = q[3] - du2;
    q[5] = q[4] - dv2;
    SetPoint(t[0], vPrev, uv);
    SetPoint(t[1], v, uv);
    uv += 0.037760418f;
    SetPoint(t[2], v, uv);
    t[3] = t[2];
    SetPoint(t[4], vPrev, uv);
    t[5] = t[0];
}

// FUNCTION: 0x00048c00 (MATCH; m57x 85 -> 0, 55 builds: the row of two triangles is an inlined function (BoostFlameEdgeRow), one variable for all draws, the two unread draws in locals of their own, plain t[5] = t[0]; PS2 map: C2dObjectBoostBar::_RenderShatter. m52x 256 -> 85: org and uv set up before the size, org.y's step in the for header, the seed's words together. Older notes: m29r 257 -> 256, 20 forms: sizeL assigned after its declaration; slide in an accumulator 496, level * level first 479, range / a / c / b in other orders 258-283, org by components 256-263 (org.y first costs 0x4AE40 its MATCH); m15r unchanged, 23 forms: m14r's LEAD holds at 268 on top of the 257 form; level or v read through volatile, vPrev in two steps, the loop's end in another order 268-601, some cost 0x4AE40 its MATCH; m14r 326 -> 257, 60 forms: v before origin.x with `(x * one) * size.x` (302), the alpha factor formed before the fade test (272), level / run / v at the loop's end (268), sc.x * h3 before `at` (257). LEAD (268, but the game's XMM3 zero, XMM5 w40, XMM6 x * 6 / 2.0 and all 509 instructions): the row set up as sizeL, slide = slideY * level * level, a, c, b, range, org(run - w40 * 0.5f, slide), org.y += h3 * 0.5f, uv; left there: v in XMM0 and level in XMM1 (game the other way), slots of v / range / the jitter widths. Equal arms on the zero 382-465; m4b 456 -> 326, 49 forms: sizeL through a const reference in both jitters, x * size.x in its own statement, v in one expression (the three together: the reference alone is 354 and costs 0x4AE40 its MATCH). More references, whichever, only move it between 327 and 568. Left: the zero register (game XMM3); m2b: 463 holds, 9 forms: pts and uvs in one struct / array 732-738, one du / dv or one jit for both triangles 632-790, v before origin 471. l1b: 463 holds; v in one expression or org in one constructor 444 but the rows with registers masked go 227 -> 322; b / c / range in five other orders 450-477 cost 0x4AE40 its MATCH. i7b 437 -> 463, but the rows with registers masked go 328 -> 227 and x now arrives in XMM2 as in the game, which gives its caller 0x4AE40 a MATCH: the row's set-up in the game's order (org, its half row added in its own statement, a, b, range, uv, c), slideY after v; ~600 climber builds. i7t 566 -> 437: Draw2DTriangles without the pin on origin. Left: the zero register (game XMM3) and the XMM roles after it, x * size.x (game: multiplies x's own register). h18b: 566 holds, 40 forms: the game stores every point through one byte index ([esp+edi+0x1d0]) and reads only the .y parts through pointers; one index for both arrays (n += 6, i * 6) with SetPoint, CVec2 or member stores 690-764, add / sub helpers taking references, pointers or a separate y pointer 690-764. h10b 893 -> 566: named du / dv / jit / org vectors with CVec2 operators instead of scalar temporaries, the uvs through SetPoint, CVec2 pts[18] / uvs[18], the random floats through inlined helpers (RandUnitA / RandUnitInt), a counted loop. Left: the game walks several pointers (&pts[0].y, &pts[1].y, &pts[4].y, &uvs[0].y, &uvs[2].x) plus a byte index, ours one index: i * 6 + k, 2-D arrays, n += 6, n += 3, float arrays and a walked q++ do not give them; x arrives in XMM5, game XMM2 (the first of the two rows left in 0x4AE40). Older: w48c 901 -> 893 (`float run = 0.0f;` declared first, before tint: the push ebx/esi/edi now sit mid-prologue as the game's); conv line: DIFF(xmm) x is XMM2 in the game, XMM5 here (the harness verdict is `conventions differ`): the game's x web is XMM2 because nothing else uses XMM2 between entry and its first read at +0x7f (`movaps xmm6,xmm2` after the small-bar block; w4 lives in XMM0 AFTER the clear vector is stored, h3 in XMM4 first, run = xorps XMM3 stored to [esp+0x20], w40 [esp+0x24], h3 [esp+0x30], cell [esp+0x34]); ours puts w4 = size.x*0.25 in XMM2 at +0x23 so x lands in XMM5; tried w48c (reverted): x6 after the small block (x then goes to the stack, 890, DIFF(xmm+stack): a register parameter needs a use before the first branch), h3 before tint/clear (909); next: get w4 out of XMM2 (declare it after `clear`'s store: the game's order is row copy, tint mulps, h3, clear store, w4), the zero `run` as xorps not a [.rdata] load; older: w38 914 -> 901 (509 game insns vs 461 ours, mnemonic skeleton diff 269 -> 264): the uv rectangle follows the game's store pattern: `t` is a CVec2 walk (t += 6), t[0].x/.y, t[1].y, then uv += step, t[1].x, t[2].x/.y, `t[3] = t[2]` and `t[5] = t[0]` as CVec2 struct copies (the game's two int-copy pairs; scalar float stores everywhere else: a CVec2(x, y) constructor for every vertex gave 898 but 473 insns and skeleton 316: the game's t[0..2] are movss stores); tried w38 (all worse, reverted): `CVec2 *q = pts + i * 6` / `uvs + i * 12` inside the body (953), extra read pointers r1/r3/r9 for the game's *local_2d4 / *local_2d8 / *local_27c re-reads (973), h3 before tint (909); left: the game keeps five spilled pointer IVs (pts+1, pts+3, pts+9, uvs+1, uvs+4 stepping by 12 floats) plus the byte index edi, frame 0x2e4 vs 0x2a4 (48 insns), nothing in plain source produced them; earlier: w18c 957 -> 914: the quad loop walks `q`/`t` pointers (`q += 6, t += 12` in the for-increment; the game's loop is pointer-stepped with a down-counted trip count: 953 -> 914; indexed `pts + i * 12`: 953) and the second corner is `(half2 + jit2) + CVec2(ox, oy)` (the game adds the jitter to the half-extent first, then the origin: 957 -> 953); tried: separate read pointers for the q[k].y re-reads (the game's `*local_2d4 = &pts[1]` pointers: 985, worse), x * 6.0f at its use (897 but x then arrives on the stack, which costs 0x4AE40 its call shape: kept x6 first; x6 as first/after clear/after w40 all give XMM4-5, the game's XMM2); left: the game spills five pointer IVs and keeps the frame at 0x2e4 (ours 0x2a4), the SSE schedule of the jitter maths; esc386: x is used in the first statement (x6) so LTCG passes it in XMM2 as the game's convention says (0x4AE40's call site 106 -> 71; this body 956 -> 971). Older note: structure, loop nest, random steps (6 per quad pair, steps 3 and 5 discarded), x87 sin/cos, CVec2 temporaries and the Draw2DTriangles call follow the game, but the frame is 0x294 vs 0x2e4 and the body 0x9b3 vs 0xad3 bytes: the game spills more CVec2 temporaries and hoists the 0.5/0 constants into XMM7/XMM3 at entry; tried: scalar stores, CVec2 temporaries for every point, SinCosVec2 call vs forceinline copy)
// The flame strip's ragged trailing edge: `count` (10, small bar 5) fading rows of three jittered
// quads (6 triangles) each, drawn by Draw2DTriangles. The jitter comes from a local CRandom with a
// fixed seed, so the pattern is the same every frame; only `level` (0..2) scales it. level, small and
// spr are on the stack, x (the strip's scroll) arrives in XMM2.
void BoostFlameEdge(CHudSprite *spr, float level, bool small, float x)
{
    float one = 1.0f;                   // matching (m14r): `x * one` below; declared later it costs 0x4AE40 its MATCH
    CRandom rng;
    rng.b = 0x2B9D6F8;
    rng.a = -0x2B9D6F9;                 // m52x: the seed's two words together, the count behind h3 (the game's constant order)
    CVec4 clear;
    float run = 0.0f;
    CVec4 tint = kTrackColour * spr->colour;
    clear.v = _mm_setzero_ps();
    float w4 = spr->size.x * 0.25f;
    float w40 = w4 * g_k3A69C4;
    float step = 0.02f;
    float h3 = spr->size.y * 0.33333334f;
    int count = 10;
    float cell = g_k384A80;
    if (small) {
        w4 *= 0.5f;
        count = 5;
        cell = 0.3f;
        step = 0.04f;
    }
    CVec2 origin;
    float v = (float)count * cell + x * krTrackTiles;
    origin.x = (x * one) * spr->size.x + spr->pos.x + w4;
    origin.y = spr->pos.y;
    float slideY = (krEdgeSag * 0.5f) * spr->size.y;
    CVec2 pts[18];
    CVec2 uvs[18];
    for (int n = 0; n < count; n++) {
        float vPrev = v - cell;
        if (level <= 2.0f) {
            if (level < 0.0f)
                level = 0.0f;
            // m52x (256 -> 165): the centre of the row's first quad and uv come in front of the size: uv then holds XMM1 while
            // size * level and c are formed, so they take XMM3, w40 XMM5 and the zero XMM3, as in the game
            CVec2 org(run - w40 * 0.5f, slideY * level * level);
            org.y += h3 * 0.5f;
            float uv = krTrackTopV;       // the .rdata object, as in 0x4AE40 (m3b 463 -> 462)
            CVec2 sizeL;                // m29r: assigned after its declaration
            sizeL = spr->size * level;
            float a = level * 0.5f + 1.0f;
            float c = a * w40;
            float b = a * h3;
            float range = krTriangleSpinMax * 2.0f;
            const CVec2 &sl = sizeL;    // matching (m4b): both jitters read the size through the reference
            CVec2 *q = pts;
            CVec2 *t = uvs;
            // three rows of two triangles, each triangle turned and shifted at random
            for (int i = 0; i < 3; i++, q += 6, t += 6, org.y += h3) {     // m52x: the step in y belongs to the header
                BoostFlameEdgeRow(rng, q, t, org, sl, level, range, w40, h3, c, b, v, vPrev, uv);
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
        level = level - step;
        run = run - w40;
        v = vPrev;
    }
}

// The flame strip's draw callback (spr->draw, ctx = &spr->u = the CBoostFlames pointer). Its sub-draws
// (0x48C00 .. 0x4A740) are not decompiled yet; placeholder names.
extern C2DTexture *g_boostFlameTex;     // 0x00460938
void BoostFlameSide0(CHudSprite *spr, float y, float v);                                // 0x496E0

// (BoostFlameSide0 0x496E0 below is harness-visible, p555)

// Triangle wave of period 1: 0 at whole numbers, 1 at halves.
static inline float BoostTriWave(float a)
{
    float f = (a - (float)(int)a) * 2.0f;
    if (f > 1.0f)
        f = 2.0f - f;
    return f;
}

// FUNCTION: 0x000496e0 BoostFlameSide0 (h2f 80 -> MATCH: `overhang` read once, `span` named before the product with size.x, tStep first, base before ly, `t` declared outside the loop and tested as `0.999f > t`; found by a hill climb over statement order and expression forms, no single change showed it. esc536: `const float *row = g_boostSideRows[k]` gives the game's loop pointer &rows[k][2])
// The flame's body behind the bar: two coloured strips (rows top-mid and mid-bottom of kRows) along x
// from -g424 widths in steps of (2 g424 + 1) / 9 widths, one row per step until k / (9 y) reaches 1, the colour
// mixed from ColA to ColB by the row's mix plus a 0.4 triangle wave moving with v * 1.8. cdecl.
void BoostFlameSide0(CHudSprite *spr, float y, float v)
{
    // 0x003AB038 rows: y top/mid/bottom, colour mix top/mid/bottom. (q37x) The function's own table: the game has it among the strings.
    static const float kRows[10][6] = {
        { 0.3f, 0.63f, 0.95f, 0.2f, 0.3f, 0.2f }, { 0.25f, 0.62f, 1.0f, 0.2f, 1.0f, 0.0f },
        { 0.32f, 0.7f, 0.97f, 0.0f, 0.2f, 0.9f }, { 0.28f, 0.6f, 0.99f, 0.3f, 0.0f, 0.4f },
        { 0.15f, 0.5f, 0.95f, 1.0f, 0.0f, 0.1f }, { 0.08f, 0.6f, 0.94f, 0.2f, 0.8f, 0.0f },
        { 0.02f, 0.48f, 1.0f, 0.0f, 0.4f, 0.2f }, { 0.05f, 0.57f, 0.97f, 0.7f, 0.0f, 0.0f },
        { 0.04f, 0.45f, 0.98f, 1.0f, 0.0f, 0.8f }, { 0.0f, 0.5f, 1.0f, 0.1f, 0.3f, 1.0f },
    };
    CVec2 pts1[20], pts2[20], uvs1[20], uvs2[20];
    CVec4 cols1[20], cols2[20];
    const float inv9 = 0.11111111f;
    float tStep = inv9 / y;
    float overhang = krBodyLead;
    float x = -(overhang * spr->size.x);
    float span = (overhang * 2.0f + 1.0f) * inv9;
    float step = span * spr->size.x;
    float base = krCoreTop * spr->size.y;
    float ly = spr->size.y * krRowLevel;
    CVec4 cA = kBodyColourA * spr->colour;
    int k = 0;
    CVec4 cB = kBodyColourB * spr->colour;
    int n = 0;
    float phase = v * krBodyWaveRate;
    float t;
    do {
        float fk = (float)k;
        t = fk * tStep;
        float u = t * 0.2421875f + krBodyLeftU;
        const float *row = kRows[k];
        float yA = row[0] * ly + base;
        float yB = row[1] * ly + base;
        float yC = row[2] * ly + base;
        float w = BoostTriWave(fk * 0.25f + phase) * krBodyWaveShare;
        CVec4 c1 = Lerp(cA, cB, row[3] * 0.6f + w);
        CVec4 c2 = Lerp(cA, cB, row[4] * 0.6f + w);
        CVec4 c3 = Lerp(cA, cB, row[5] * 0.6f + w);
        SetPoint(pts1[n], x, yA);  SetPoint(uvs1[n], u, krBodyTopV);  cols1[n] = c1;
        SetPoint(pts2[n], x, yB);  SetPoint(uvs2[n], u, 0.0625f);       cols2[n] = c2;
        n++;
        SetPoint(pts1[n], x, yB);  SetPoint(uvs1[n], u, 0.0625f);       cols1[n] = c2;
        SetPoint(pts2[n], x, yC);  SetPoint(uvs2[n], u, krBodyBottomV);  cols2[n] = c3;
        n++;
        x = x + step;
        k++;
    } while (0.999f > t);
    Set2DTexture(g_boostFlameTex);
    Draw2DColouredVerts(&spr->pos, pts1, n, uvs1, cols1);
    Draw2DColouredVerts(&spr->pos, pts2, n, uvs2, cols2);
}
void BoostFlameSide1(float y, float v, CHudSprite *spr);                                // 0x49AD0 (spr=EDI)

extern C2DTexture *g_boostTileTex[30];  // 0x004607C8 animated flame tiles

// FUNCTION: 0x00049ad0 BoostFlameSide1 (MATCH i1b, 39 -> 0: the parentheses in xmin, tile, stride and yTop, the operand
// order of origin's product and the order of the set-up statements all count)
// spr=EDI. Animated flame tiles from the fill's end (y) back to the left limit: one textured rectangle per tile
// (texture g_boostTileTex[(int)(30 v 0.95^i) % 30], flipped vertically every other tile); the tile cut by the
// left limit also gets a strip fading to black over the part beyond it.
void BoostFlameSide1(float y, float v, CHudSprite *spr)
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

// Globals this function reads (placeholder names; 0x4607C4 is a texture pointer in .data, 0x3FCAE0 a CVec4 in .data).
extern C2DTexture *g_boostSpriteTex;    // 0x004607C4

// FUNCTION: 0x00049e40 (h2f 51 -> MATCH: `corners` declared just before its first store instead of at the top (99
// there with the same statements), the corners in their natural order, and c.w restored right after the scale.
// esc384: `alpha * 0.5f + 0.5f` in one expression compiles to (alpha + 1.0) * 0.5; two statements keep the
// game's mul / add on one 0.5 register.)
// Draws one textured rectangle for a HUD sprite: the sprite's colour is scaled by a brightness derived from
// `shade` (nibbles swapped) and `alpha` (alpha itself is kept), the rectangle spans two scaled corners of
// the sprite's size, at the sprite's position. spr in ESI, shade in AL, alpha on the stack.
void DrawBoostSprite(const CHudSprite *spr, unsigned char shade, float alpha)
{
    CONV_STACK(alpha);
    CVec2 uvs[2];
    CVec4 c = kHaloColour * spr->colour;
    float a = c.w;
    float t = (float)((shade >> 4) | (shade << 4)) * 0.003921569f;
    t = t * g_k387C04;
    t = t + 0.94f;
    c *= (t * alpha);
    c.w = a;
    float k = alpha * 0.5f;
    k = k + 0.5f;
    float g = (float)shade * 0.003921569f;
    g = g * g_k387C04;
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
void BoostFlameSide2(CHudSprite *spr, float v4, float v0, float y);               // 0x49FD0 (y=XMM5)

// Tuning floats of the flame side strip (.data 0x54F3D0-0x54F4D0; placeholder names).
extern C2DTexture *g_boostFlameTexTable[41];   // 0x00460848 (textures of the side strip, picked by the fade level)

// The 2D library's batch flush, inlined here (0x1C69C0; render2d_006.cpp keeps the out-of-line copy).
struct C2DVertex;
extern unsigned      g_2dVSConst[8];            // 0x004A1AE0
extern const int     g_2dPrimTable[][3];        // 0x003A7C28
extern int           g_2dPrim;                  // 0x004A1AD0
extern C2DVertex     g_2dVerts[];               // 0x00752F78
extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)

// The count is read once: the game keeps it in a register over the constant upload (0x4BB59, 0x4A190).
static __forceinline void FlushBatchInline(unsigned count)
{
    D3DDevice_SetVertexShaderConstant(94, g_2dVSConst, 2);      // (b4x) d3d8ltcg's body expands here: shadow copy, then 0x34F9A0
    RwXbDrawWithState(g_2dPrimTable[g_2dPrim][0], count, (int)g_2dVerts, 0x18);
    g_2dBatchCount = 0;
}

// Set2DTexture with the batch flush expanded (w37b: DrawBoostGlow's pip texture; the first call of the function and
// BoostFlameSide0/1/3 keep the call to Flush2D).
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


// FUNCTION: 0x00049fd0 (MATCH; q14x: i9b's struct around one of the tunables is not needed since they are constants; history: h16b 199 -> 6: x computed directly instead of through p1, p6 scaled in two statements, exact 0.15f / 0.05f slopes (they were folded differences: a real constant fix), one v for both strips, the power chain in yq itself, and the batch count passed to FlushBatchInline. Left: three pairs of reloads, the game takes p6 before x (0x4A125, 0x4A1C5, 0x4A1F0); 40 forms of declaration order, names and loops all 6. h14b 219 -> 199: the head's locals in the game's order (p1, inv1, p6, p7, .., the curve, then l3c / l2c), v0 pinned to the stack. Older: h10b 305 -> 219: v4 pinned to the stack (CONV_STACK), so y takes the game's XMM5; MixF for the v4 blends; the points and uvs through SetPoint; inv1 and p6 computed late. f42k 305 unchanged: for the reference-count lead below, the p1 expression written out again for x and / or inv1 (310-318), a y local (329), a named y sum or `curve * y * size.y` in one statement (305, same code): y's count does not rise (CSE first). w51j 305 unchanged; CORRECTION to the older text below: the conv line shows the XMM param is v4, not y: ours takes v4 in XMM7 with v0 at [ebp+0xc] and y at [ebp+0x10] on the stack (first use `addss xmm0,[ebp+0x10]`); the game takes y in XMM5 with v4 [ebp+0xc] / v0 [ebp+0x10] on the stack and reuses v4's slot as the spill of `curve`. Probe: with v4 used twice instead of three times (l2c without v4, diagnostic only) y takes XMM7 and v4 goes to the stack, i.e. the one XMM param goes to the float param with the most references (3 v4 vs 2 y; a tie goes to y), so the game's IL has v4 referenced at most twice. No change with: `float stretch = v4` copy (folded), `curve = y * curve`, declaring y first (the stack offsets move: 304), a `const float &` helper for the v4 products (reference eliminated: 305). Fix the convention first: find the construct that makes v4 count <= 2 (the game loads it once into XMM0 and copies it to XMM2 for the 0.15 product), then re-tune the register homes. Older text:) (the older text, wrongly attributing the register to y: y arrives in XMM7 (game XMM5: our body hoists g4CC/g4C0/g3DC/sx into xmm2-6 before the first use of y, the game loads g488/1.0/g4C0/g3DC/sx), spr in ESI (game EDI) and the batch count/texture in EBX/EBX; constants 0.125/8.0 hoisted differently; tried: one build of the straightforward statement order)
// The flame's side strip, drawn as two triangle strips of five segment pairs from the flame's edge `y`
// outwards, repeated with the textures of g_boostFlameTexTable until the strip's length is used up.
// spr on the stack, v4/v0 on the stack, y in XMM5.
void BoostFlameSide2(CHudSprite *spr, float v4, float v0, float y)
{
    CONV_STACK(v4);
    CONV_STACK(v0);
    float x = spr->size.x * (krTongueLead + krTongueX + y);
    float inv1 = 1.0f / x;
    float p6 = spr->size.x * krStripWidth;
    p6 *= 0.25f;
    float p7 = krStripWidth - krTongueOffset;
    p7 *= spr->size.x;
    float p2 = (krTonguesBaseY - krTongueTipTop) * spr->size.y;
    float l1c = spr->size.y * krTonguesBaseY;
    float l18 = (l1c + p2) * 0.5f;
    float l10 = krTongueFrameRate;
    float curve0 = krBoostTonguesShortCurve - krTongueTipTop;
    float curve1 = krTongueBigArc - krTongueTipTop;
    float curve = MixF(curve0, curve1, v4);
    curve *= y;
    curve *= spr->size.y;
    float l2c = v4 * 0.15f + 1.15f;     // h16b: exact 0.15f / 0.05f (0x384A80, 0x3A69BC), not folded differences
    float l3c = v4 * 0.05f + 1.1f;
    CVec2 at(spr->pos.x - spr->size.x * krFlameOffset, spr->pos.y);
    float inv7 = 1.0f / p7;
    CVec2 corners[10];
    CVec2 uvs[10];
    do {
        Set2DTextureFlushed(g_boostFlameTexTable[(int)(l10 * v0) % 41]);
        float v = 1.0f;
        float px = x;
        int n = 0;
        for (int k = 0; k < 5; k++) {
            float s = px * inv1;
            float top = p2 - s * s * curve;
            float bot = l18;
            if (0.125f > s) {
                top = (top - l1c) * s * 8.0f + l1c;
                bot = (bot - l1c) * s * 8.0f + l1c;
            }
            SetPoint(corners[n], px * l2c, top);
            SetPoint(uvs[n], v, krTongueTopV);
            n++;
            SetPoint(corners[n], px * l3c, bot);
            SetPoint(uvs[n], v, krTongueMiddleV);
            n++;
            if (p6 > px) {
                if (0.0f >= px)
                    break;
                v -= px / p6 * 0.25f;
                px = 0.0f;
            } else {
                v -= 0.25f;
                px -= p6;
            }
        }
        Draw2DTexturedStrip(&spr->colour, &at, corners, n, uvs);
        px = x;
        v = 1.0f;
        n = 0;
        for (int k = 0; k < 5; k++) {
            float s = px * inv1;
            float yq = l1c;
            if (s > 0.125f) {
                s -= 0.125f;
                s *= 1.14285719f;       // 8/7: game 0x3B1A88 = 0x3F924925 (esc308)
                float t = s;
                t *= t;
                yq = t * t;
                yq *= yq;
                yq *= spr->size.y - l1c;
                yq += l1c;
            }
            SetPoint(corners[n], px, yq);
            SetPoint(uvs[n], v, krTongueBottomV);
            n += 2;
            if (p6 > px) {
                if (0.0f >= px)
                    break;
                v -= px / p6 * 0.25f;
                px = 0.0f;
            } else {
                v -= 0.25f;
                px -= p6;
            }
        }
        Draw2DTexturedStrip(&spr->colour, &at, corners, n, uvs);
        x = (float)(int)((x - 0.001f) * inv7) * p7;
        l10 = l10 * krTongueRateStep;
    } while (x > 0.001f);
}
void BoostFlameSide3(CHudSprite *spr, float y, float v);                                // 0x4A470

extern C2DTexture *g_boostGlowTex[20];  // 0x00460770 animated glow textures

static __forceinline void PutPair(CVec2 &d, float x, float y) { d.x = x; d.y = y; }
// FUNCTION: 0x0004a470 BoostFlameSide3 (n11x 106 -> 0, plain C++: u written in both arms, seen from the game's slot order: uScale in front of fade)
// One coloured strip over the bar from -g458 widths to the fill's end + g470, fading in and out over g4AC widths
// at both ends (transparent ends; 6 points when the strip is shorter than two fades, else 8), texture
// g_boostGlowTex[(int)(v * 25) % 20]. cdecl.
void BoostFlameSide3(CHudSprite *spr, float y, float v)
{
    // n11x: the statement order is the game's, read off its registers; u stands in both arms (the compiler joins the two)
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
void BoostFlameDrawA(const float *params, CHudSprite *spr, const CBoostFlameParticle *p, int count, float level, bool small);   // 0x4A740

// The font's layout as include/render/eatrax.h has it (CFont/CFontGlyph). hud/hudwidget.h, included here, defines
// a second, partial CFont (MERGE ITEM: one CFont), so this TU views g_graphicsManager.m_font through a local copy of the layout.
struct SMvpGlyph
{
    CVec2          uv;                  // 0x00 (uv.x < 0: nothing to draw)
    CVec2          uvSize;              // 0x08
    CVec2          offset;              // 0x10
    float          advance;             // 0x18
    unsigned short code;                // 0x1C
};
struct SMvpFont
{
    int          m_00;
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

// The asm Lerp with its operands named directly (math_001's / game_010's LerpDirect, esc379/esc380):
// BoostFlameDrawA's first colour Lerp reads `a` (params, offset 0) straight from the parameter slot
// (`mov esi,[ebp+8]`) and spills only b's address.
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

// n8x (ScaleBy moved up from DrawBoostGlow's helpers): a vector scaled in place, component by component.
static __forceinline void ScaleBy(CVec2 &v, const CVec2 &s)
{
    v.x *= s.x;
    v.y *= s.y;
}

// n8x: the sine / cosine pair SinCosVecInl returns (x sine, y cosine), read through functions: then VC numbers the cosine
// late, behind the half size, and takes it as the first factor (0x4AC44).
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

// mvploop47 drafts: the flame particles and the pop-up messages (p564: BoostFlameDrawA is harness-visible)
// FUNCTION: 0x0004a740 BoostFlameDrawA (MATCH; n8x 329 -> 0, 33 builds, the structure read back from the game's stack slots and operand orders instead of a search: the four sizes formed first, then scaled in place by ScaleBy(v, spr->size), the copy of the size behind them; the quad's half axes a and b as named vectors scaled by the same function; each corner's texture point right behind the corner, so the four uv constants live beside a, b and centre and b gets no register, as in the game; the sine and cosine only read through SinOf / CosOf; SinCosVecInl(ang) * scale in one statement and the particle written p[i], which puts the reference parameter of deltaA's ScaleBy on number 7 (mod 8): that decides the operand order of baseC.x and deltaC.x (0x4A812, 0x4A839). Older notes: n2x unchanged, 22 forms on m14r's lead: 382 stays the best there (time read from p[i], r in one statement, the points or uvs in another order: 382-389), a as a temporary too 474, centre as a vector product 525, the test on the age 423-540; m14r unchanged, 22 forms: LEAD m1b's set-up (394, 134 masked rows for 157) with b built as a temporary, `CVec2 b; b = CVec2(half.x * (0.0f - r.x), half.y * r.y);`, has the game's frame 0x1A4, 382: the game keeps b in memory ([esp+0xb8]); block scopes no change. m9r unchanged, 8 forms: m1b's set-up (394, frame 16 bytes too small) with both deltas scaled as vectors has the game's frame 0x1A4, 432; the four pairs in one struct 505; m4b unchanged, 9 forms: volatile q.time 329-339, now / oldest through references 329-432;m1b unchanged, 34 forms: grav, A, oldest, delta A, C, delta C raw, then `size`, then all four pairs scaled gives the game's set-up block and `oldest` in memory but a frame 16 bytes too small, 394; `size` first 397, one component per line 421-458, sin / cos forms on top 394-406. l1b:329 holds; the set-up in the game's evaluation order 458, vector scaling 505-690, a walked pointer 455, `oldest` exposed 385, a by-reference test 329. i2b 354 -> 329: ~1,350 climber builds over set-up order, pair forms (sizes A and C assigned per component, delta A as one vector product) and operand order. Left: the game reads the particle's time from memory at each use and keeps `now` and `oldest` in memory over the loop, ours holds all three in registers (reference, p[i], accessor, predicate helper, nested ifs: no move). h16b 396 -> 354: the size pairs scaled in place by the sprite's size (the game stores each raw pair and overwrites it), the age scaled in place, SinCosVecInl, uvs back in the loop's block (~600 climber builds; a helper that owns the whole quad: no better). h14b 413 -> 396: the set-up in another order (both inverses, then sizes A, C), sin / cos scaled in place. Older: h10b 447 -> 413: set-up order found by a climb, pts in the particle's block, the gravity term added to pos.y before the scaling. Left: the game sets up size, life, peak, inv1, inv2 first, and its frame is 0x1a4: an inlined quad helper that owns pts, uvs, sin / cos and the rotated vector gives that frame and the top slots but scored no better. Older: w59c 492 -> 447: the uvs are the local of the inlined helper DrawFlameStrip (a helper-local aggregate ranks above the caller's: the game's uvs sit above pts); a helper for pts or for both: 491 / 555, w49d 557 -> 492: `CVec2 uvs[4]` (and pts) declared at function scope, not in the loop block (-> 492: the game then keeps peak/life/baseC.y/deltaC.y/size.x in XMM5/6/7/4/3 across the loop and reloads five registers after Draw2DTexturedStrip, as ours now does; insns 312 -> 323 of 319); `oldest` after sA (-2); left: the game's frame is 0x1a4 (uvs above pts at +0x170, ours uvs low at +0x58: block/function scope and the declaration order of uvs/pts/col/sc do not move it), the prologue loads only K2 (1/28) and 1.0 early with K1 (1/360) loaded later into the freed XMM0 (ours hoists both K1 and K2: life/peak/p14 end in XMM5/4/3 instead of 6/5/7, two loads of params[14]); tried: the eight scalars in the game's computation order (sA.y first; 518, the register keeping is lost), uvs as `uvs[i] = CVec2(a, b)` (529), col at function scope (same); w18c 557: no change (checked the draft against Ghidra and the listing: structure, constants and the call agree; 312 vs 319 insns; the game keeps peak/oldest in XMM5/XMM6/XMM7 across the loop and reloads them after the Draw2DTexturedStrip call, ours spills peak to a slot and compares from memory; remaining rows are slot/regalloc/scheduling: 81 stack-slot, 78 operand, 45 moved); MVP draft (p564: harness-visible) from the disassembly (mvploop47); esc380: LerpDirect for both colour Lerps (the game's first reads `a` = params from [ebp+8]) 588 -> 583)
// The flame particles: each live particle (now - life < time < now) is a rotated textured quad at its
// ballistic position (pos + vel * age, plus params[17]/2 * age^2 in y), in bar widths of the sprite (x halved for
// the small bar). Its size (pixels, normalised by the 360x28 flame sprite) and colour go a -> b over the first
// params[13] of the life and b -> c over the rest. params: colours a/b/c at +0/+0x10/+0x20, life +0x30,
// the peak fraction +0x34, sizes a/b/c +0x38/+0x3C/+0x40, gravity +0x44. Particle: spin +0x14, scale +0x18,
// alpha +0x1C. cdecl.
void BoostFlameDrawA(const float *params, CHudSprite *spr, const CBoostFlameParticle *p, int count, float now, bool small)
{
    float life = params[12];
    float peak = params[13] * life;
    float inv1 = 1.0f / peak;
    float inv2 = 1.0f / (life - peak);
    float grav = params[17] * 0.5f;
    float oldest = now - life;
    // n8x: all four sizes first (pixels / 360 and / 28), then each scaled in place by the sprite's size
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
        // n8x: the particle as p[i] at each use: a reference to it is one symbol number more (see the note)
        if (p[i].time > oldest && now > p[i].time) {
            float age = now - p[i].time;
            CVec2 pos = *(const CVec2 *)&p[i].pos[0] + *(const CVec2 *)&p[i].pos[2] * age;
            pos.y = pos.y + age * age * grav;
            CVec2 centre(pos.x * size.x, pos.y * size.y);
            float ang = p[i]._pad14[0] * age;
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
            col.w *= p[i]._pad14[2];
            // n8x: the two half axes of the turned quad, each corner with its texture point right behind it
            CVec2 pts[4];
            CVec2 uvs[4];
            CVec4 r = SinCosVecInl(ang) * p[i]._pad14[1];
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

// FUNCTION: 0x0004ae40 (i7b 1 -> MATCH: BoostFlameEdge 0x48C00 takes x in XMM2 since its row set-up is in the game's order. History: h2f:122 climber builds over statement order and operand forms, none under 29. f42k 71 -> 29: `frame--` right after `x -= unit` in the t < 0.3 arm (tools/stmtsweep.py; it sat in front of the Draw2DRects call): the corner block's size.x load and the uv constant schedule are the game's now. Left: unit / y slots ([ebp-0xc] / [ebp-8]) and their XMM0 / XMM1 reload roles exchanged, the BoostFlameSide2 call (0x49FD0's own convention: y in XMM5). Tried f42k: y read ahead of the replay test and tested as `y == 0.0f` (77-96), `unit *= 0.5f`, `unit > y`, the blend operands swapped (29, same code), unit / y statement or declaration positions (33-68), a second sweep pass (nothing). esc386 106 -> 71: the call to BoostFlameEdge 0x48C00 now passes x in XMM2 with three pushes as the game, after BoostFlameEdge's body uses x in its first statement (`float x6 = x * 6.0f`; before, LTCG pushed x as a 4th stack arg; costs 0x48C00 956 -> 971); the two iterator calls now agree (push 0x1A9C40); uv v0/v1 read the .rdata objects g_k388380/4 as the game (neutral). Left: unit/y slots swapped ([ebp-0xc]/[ebp-8]: game unit at -0xc), the case-2 corner block loads spr->size.x into XMM3 before the corners[0].x store (ours unit*size.x after it) and the uv constant schedule; tried (esc386): unit declared after y (130) / before glow (113), `unit * spr->size.x` (106), a c0 local (106); older: switch for mode, `t < 0.3f` branch form, x/y/frame decl order, stand-in XMM2/XMM5/ECX homes)
void DrawBoostFlames(CHudSprite *spr, void *ctx)
{
    CBoostFlames *f = *(CBoostFlames * *) ctx;
    float glow = 0.0f;
    float unit = 0.25f;
    const unsigned char *flags = f->m_518;
    bool small = f->m_small;
    if (g_game.IsShowingReplay()) {
        if (f->m_500[2] == 0.0f) {
            return;
        }
    }
    float x = f->m_500[1];
    float y = f->m_500[2];
    unsigned frame = flags[0];
    if (small) {
        x *= 0.5f;
        y *= 0.5f;
        unit = 0.125f;
    }
    Set2DTexture(g_boostFlameTex);
    Set2DStateA(1);
    switch (flags[2]) {
    case 2 :
        {
            CVec2 corners[2];
            CVec2 uvs[2];
            float t = f->m_500[5];
            if (t < krGainShakeStart) {
                x -= unit;
                frame--;
                corners[0].x = ((krGainShakeStart - t) * 4.444444f + x) * spr->size.x;
                corners[0].y = 0.0f;
                corners[1].x = spr->size.x * unit + corners[0].x;
                corners[1].y = spr->size.y;
                uvs[0].x = 0.0f;
                uvs[0].y = krTrackTopV;           // .rdata objects, not the LTCG pool (esc386)
                uvs[1].x = unit * krTrackTiles;
                uvs[1].y = krTrackBottomV;
                Draw2DRects((const C2DColour *) &spr->colour, (const CVec2 *) spr, corners, 1, uvs);
            } else if (t < 0.63f) {
                glow = (0.63f - t) * 3.030303f;
            }
            break;
        }
    case 1 :
        {
            float level = f->m_500[5];
            if (level < 2.2f) {
                if (0.0f >= level) {
                    x += unit;
                    frame++;
                    if (((int)(level * -16.0f) & 1) != 0) {
                        frame = 0;
                    }
                } else {
                    BoostFlameEdge(spr, level, small, x);
                    BoostFlameDrawA(&kBurstSmoke.first.x, spr, f->back, 20, f->m_500[5], small);
                }
            }
            break;
        }
    }
    BoostFlameFrame(glow, frame, spr, x);
    Set2DStateA(0);
    Set2DMode(1);
    BoostFlameDrawA(&kFlameSparks.first.x, spr, f->front, 20, f->m_500[0], small);
    if (0.0f < f->m_500[3]) {
        DrawBoostSprite(spr, flags[1], f->m_500[3]);
    }
    if (0.0f < y) {
        if (y < unit) {
            y = y * 0.875f + unit * 0.125f;
        }
        BoostFlameSide0(spr, y, f->m_500[0]);
        BoostFlameSide1(y, f->m_500[0], spr);
        BoostFlameSide2(spr, f->m_500[4], f->m_500[0], y);
        BoostFlameSide3(spr, y, f->m_500[0]);
    }
    Set2DMode(0);
}

// FUNCTION: 0x0004b1c0
// The glow sprite, untinted.
void CBoostSprite::InitGlow(const CVec2 &at, const CVec2 &pivot, CBoostFlames *flames)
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
    draw = DrawBoostGlow;
}

// Pop-up message tuning (.bss, dynamic init; placeholder names) and the hudsigns.cpp style table.
extern C2DTexture *g_boostPipTex;       // 0x00460940 the pips (left half) and the star (right half)

// FUNCTION: 0x0004b280 BoostGlowLayout (matches with the ddc drivers; the older match_m22 pass differed in the pts/uvs homes)
// msg=EAX (the glow sprite's context), pos/scale on the stack, caller-pop. One rectangle per visible glyph of
// the message text into g_2dCorners/g_2dUVs (min/max pairs), the font scaled by 26 * scale; returns the glyph
// count. Every pair goes through CVec2 operator temporaries (the game copies each through [ebp-x]).
// Lays out the boost message text as glyph quads (two corners and two UVs each) in the 2D corner
// and UV buffers, starting at `pos`; returns the number of quads.
int BoostGlowLayout(SBoostMsg *const *msg, const CVec2 *pos, const CVec2 *scale)
{
    const unsigned short *text = (const unsigned short *)(*msg)->_pad04;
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

// n5x: small changes of a vector through functions, not written out. VC numbers the components a function names itself early
// and those only its inlined functions touch late (0x200 and up); the numbers order the operands of every sum and product.
static __forceinline void FlipX(CVec2 &v)
{
    v.x = 0.0f - v.x;
}
static __forceinline void AddX(CVec2 &v, float dx)
{
    v.x += dx;
}

// (ScaleBy by a vector stands above BoostFlameDrawA, n8x)

// FUNCTION: 0x0004b4d0 DrawBoostGlow (n5x 153 -> MATCH: pip and h form their halves separately and are scaled in place, step is begun before both, pip / sprd / p change only through FlipX, AddX and ScaleBy, the last corner is looked up again behind the glyph loop, col.w before `at`. Superseded: m9r 161 -> 159 (`at` before col.w), 30 forms: a volatile store of pip.x, then the edge, pip.y, step gives 137 (not kept); left there: the game forms halfH * scale.y twice (pip.y, h.y), VC folds them through `+ zero`, equal-arm addresses; `(halfH * one)` or a volatile scale.y keeps two but reads scale.y into a register (180-293); m4b unchanged, 12 forms: scale / pip / h through references 161-266; l3b: 161 holds, 26 forms. Lead, not kept because it stays above 0: pip.x stored first through a volatile, the right edge added next, then pip.y, then step 150; the same with `scale = spr->size * CVec2(..)` 139. Left there: the second halfH * scale.y, which VC still folds (a volatile scale.y keeps it but moves the frame, 278). l1b: 161 holds, 44 forms of the pip block, the pip loop's sums and the star: `pip` initialised from the two products gives the game's 549 instructions but a frame 16 bytes smaller (299); the right edge added before `step` 180; `at` before col.w 159. k1b 239 -> 161: the star's corners as two raw sin / cos pairs first, then both scaled component by component, its last two uvs from g_k38845C; 25 more pip forms: no gain. i7b 331 -> 239: o3 declared and then assigned (the game copies the temporary into its slot before the call), o1 = off + sprd, the star's c1 built from sin / cos and then scaled by h component by component, corners 2 and 3 through Negate, col.w before `at`. Left: the pip block (the game computes halfH * scale.y twice, stores pip.x and adds to it from memory). i2b 339 -> 331:the pip's half height before its half width, the uv pointer after the size copy (98 climber builds). h16b 374 -> 339: the pip as `CVec2(halfW + 12, halfH) * scale` with the text's right edge added afterwards (~450 climber builds), the flush takes the batch count. h14b 445 -> 374: the pip's position built in one constructor from scalar halves, the glyph's points and uvs interleaved, the blend factors named (~1,000 climber builds). Older: h10b 680 -> 445: the shadow / black pair and the cHi / cLo pair in two disjoint blocks (they share the slots +0x40 / +0x50), zero / off / sprd in the block around both, the glyph's points and the pip uvs through SetPoint, the pip position as a CVec2; the shadow, black and glyph parts agree but for a few slots. Left: the pip block's set-up (the game builds the position straight in its slot +0x20 and computes half height * scale.y twice; ours goes through a temporary) and the registers after it. Older: w49d 601 -> 586: `CVec2 zero` declared first, before scale (the game's `xorps xmm0` sits ahead of the scale products and its off/sprd constants load into XMM2/XMM3 first); black declared with it (639, worse), `CVec2(0,0) - sprd` for o3 (neutral); left: the frame (0x134 agrees) but the slots: slotrefs shows the game's per-glyph Lerp result temps at +0x70/+0x80 while ours share the shadow/black slots at +0x40/+0x50 (zero at +0x68 game, +0xb0 ours, msg +0x34 vs +0x64), i.e. in the game shadow/black stay live across the glyph loop; the first pip-block constants (g_bf454/g_bf3BC) load order and the star's int copies; w37b 767 -> 601 (landed by the coordinator; re-measured w38: 601, not touched); w18c 847 -> 767: the pip/star tail follows the game: `char lv = msg->level; if (lv > 0) do { lv--; if (lv == 0) scale half *= m_1C; ... } while (lv)` with walked corner/uv pointers (cp++/up++, not indexed by k), the pip's right uv read from the .rdata pool g_k388458/5C (0.4921875, 0.984375: the game hoists them, the left uv is a literal), ONE colour local `col` whose w is set to alpha*m_24 for the star and back to alpha for the pips (was a copy `sc`), the star's corners as CVec2 temps c0/c1 with `zero - c1` / `zero - c0` (int copies in the game) and `(0 - s) * hy`; tried: pip corners as CVec2 temps (pos - h / h + pos: 811, CVec2 pos/h locals 779, scalar x/px/py with CVec2 temps 820: the scalar stores win by frame layout, the game's 8 int-copy instructions stay missing), indexed pip stores (847); left: stack slot order (zero/black/colour block at the top of the game's frame, ours at the bottom: 90-100 slot rows), the pip loop's int-copy temps; older: esc567 973 -> 971: the driver no longer escapes &g_boostPipTex (tools/escprune.py); esc470 1333 -> 973: CVec2 operator form (scale = size * CVec2(g3F8, g3FC), off/sprd = style CVec2 * scale, o = sprd + off / off - sprd / zero - sprd), the shadow passes as two `do { } while (--k)` loops that flip sprd.x in place (`0.0f - sprd.x`; the black pass draws at &sprd itself), shadow = a CVec4 copy of the style, cHi/cLo = colour * hud colour (mulps), the glyph loop walking c/u pointers with pts[0]/pts[3] and uvs[0]/uvs[3] as CVec2 copies and vec4.h's asm Lerp (the game's `mov esi,[pa]; mov edi,[pb]` spills) copied to cols[0]/cols[2] (int copy + movaps); left: the pip/star tail is still the MVP draft (game: CVec2 pos/half temps, `corner = pos - h`, `h + pos`, the level == 1 test peeled before the pip loop), stack slots)
// Draw callback of a boost pop-up message (ctx = the SBoostMsg). The text in the font texture: four copies in
// the sign shadow colour at the shadow offset +- its spread, four black copies at +- the spread, then each glyph
// as a 4-point strip shaded left to right from the HUD text colour to the low colour. Then, with a level > 0,
// one pip per level after the text (the last one scaled by m_1C) and, while m_24 > 0, a star spinning at angle
// m_20 after the pips (alpha * m_24).
void DrawBoostGlow(CHudSprite *spr, void *ctx)
{
    SBoostMsg *msg = *(SBoostMsg **)ctx;
    CVec2 scale = CVec2(kInvTextArea.x, kInvTextArea.y) * spr->size;
    int n;
    {
        CVec2 zero(0.0f, 0.0f);
        // b4x: entry 0 of hud/signstyle.h's table (was g_bfSignStyle, a second object of the link), read as eight floats:
        // through the members 159 -> 210
        const float *style = &g_signStyle[0].colour.x;
        CVec2 off = scale * *(const CVec2 *)&style[4];
        CVec2 sprd = *(const CVec2 *)&style[6] * scale;
        {
            CVec4 shadow = *(const CVec4 *)style;
            CVec4 black;
            black.x = 0.0f;
            black.y = 0.0f;
            black.z = 0.0f;
            black.w = spr->colour.w * spr->colour.w;
            shadow.w = shadow.w * black.w;
            Set2DTexture((C2DTexture *)MVP_FONT->texture);
            n = BoostGlowLayout((SBoostMsg *const *)ctx, &spr->pos, &scale);
            // four shadow copies at off +- sprd, then four black ones at +- sprd (sprd.x flipped after each pass)
            int k = 2;
            do {
                CVec2 o1 = off + sprd;
                Draw2DRects((const C2DColour *)&shadow, &o1, g_2dCorners, n, g_2dUVs);
                CVec2 o2 = off - sprd;
                Draw2DRects((const C2DColour *)&shadow, &o2, g_2dCorners, n, g_2dUVs);
                FlipX(sprd);
            } while (--k);
            k = 2;
            do {
                Draw2DRects((const C2DColour *)&black, &sprd, g_2dCorners, n, g_2dUVs);
                CVec2 o3;
                o3 = Negate(sprd);
                Draw2DRects((const C2DColour *)&black, &o3, g_2dCorners, n, g_2dUVs);
                FlipX(sprd);
            } while (--k);
        }
        {
            CVec4 cHi = spr->colour * g_hudManager.textColour;
            CVec4 cLo = spr->colour * g_hudManager.colourLo;
            float x0 = g_2dCorners[0].x;
            float span = g_2dCorners[2 * n - 1].x - x0;
            float xs = x0 - span * 0.001f;
            float inv = 1.0f / (span + 0.002f);
            const CVec2 *c = g_2dCorners;
            const CVec2 *u = g_2dUVs;
            CVec2 pts[4];
            CVec4 cols[4];
            CVec2 uvs[4];
            for (int i = 0; i < n; i++) {
                pts[0] = *c++;
                pts[3] = *c++;
                SetPoint(pts[1], pts[3].x, pts[0].y);
                uvs[0] = *u++;
                SetPoint(pts[2], pts[0].x, pts[3].y);
                uvs[3] = *u++;
                SetPoint(uvs[1], uvs[3].x, uvs[0].y);
                SetPoint(uvs[2], uvs[0].x, uvs[3].y);
                float t0 = (pts[0].x - xs) * inv;
                cols[0] = Lerp(cHi, cLo, t0);
                cols[2] = cols[0];
                float t1 = (pts[3].x - xs) * inv;
                cols[1] = Lerp(cHi, cLo, t1);
                cols[3] = cols[1];
                Draw2DColouredVerts(&zero, pts, 4, uvs, cols);
            }
        }
    }
    const CVec2 *last = &g_2dCorners[2 * n - 1];    // the text's last corner: its right edge
    if (msg->level > 0 || msg->m_24 > 0.0f) {
        // n5x: the halves formed twice and each pair scaled in place (the game's two halfH * scale.y); step begun first
        float step = krPipsExtentX - 6.0f;
        CVec2 pip(krPipsExtentX * 0.5f + krPipGapX, krPipBoxHeight * 0.5f);
        ScaleBy(pip, scale);
        AddX(pip, last->x - spr->pos.x);
        CVec2 h(krPipsExtentX * 0.5f, krPipBoxHeight * 0.5f);
        h.x *= scale.x;
        h.y *= scale.y;
        step *= scale.x;
        CVec4 col;
        col.v = spr->colour.v;
        Set2DTextureFlushed(g_boostPipTex);
        char lv = msg->level;
        if (lv > 0) {
            CVec2 *cp = &g_2dCorners[4];
            CVec2 *up = &g_2dUVs[4];
            CVec2 p = h;                    // n5x: behind both pointers
            do {
                lv--;
                if (lv == 0)
                    ScaleBy(p, msg->m_1C);
                SetPoint(*up, 0.0078125f, 0.015625f);
                *cp = pip - p;
                up++;
                cp++;
                SetPoint(*up, krPipRightU, krPipBottomV);
                *cp = p + pip;
                up++;
                AddX(pip, step);
                cp++;
            } while (lv != 0);
        }
        if (msg->m_24 > 0.0f) {
            CVec4 sc = SinCosVecInl(msg->m_20);
            // k1b: both raw pairs first, then the scaling
            CVec2 c0(sc.x, sc.y);
            CVec2 c1(sc.y, 0.0f - sc.x);
            ScaleBy(c0, h);
            ScaleBy(c1, h);
            g_2dCorners[0] = c0;
            g_2dCorners[1] = c1;
            g_2dCorners[2] = Negate(c1);
            g_2dCorners[3] = Negate(c0);
            SetPoint(g_2dUVs[0], 0.5078125f, 0.015625f);
            SetPoint(g_2dUVs[1], 0.9921875f, 0.015625f);
            SetPoint(g_2dUVs[2], 0.5078125f, krPipBottomV);
            SetPoint(g_2dUVs[3], 0.9921875f, krPipBottomV);
            col.w = spr->colour.w;
            col.w *= msg->m_24;             // n5x: two statements (the sprite's alpha is loaded first), before `at`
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
    m_500[0] = 0.0f;
    m_500[1] = 0.0f;
    m_500[2] = 0.0f;
    m_500[3] = 0.0f;
    m_500[4] = 0.0f;
    m_500[5] = 0.0f;
    m_518[0] = false;
    m_518[1] = false;
    m_518[2] = false;
    m_small = false;
    m_51c = 0.0f;
    m_time = 0.0f;
    m_level = 0.0f;
    m_528 = 0;
    m_52c = 0;
}

// One pop-up message slot at construction: its text string, no glow sprite, not linked, no level yet.
static __forceinline void InitBoostMsg(SBoostMsg *m, int textIndex)
{
    int text = (int)g_textBank->strings[textIndex];
    m->level = -1;
    m->spr = 0;
    m->next = 0;
    m->_pad04 = text;
    m->m_1C = 1.0f;
    m->m_20 = 0.0f;
    m->m_24 = 0.0f;
}

// Messages 0 and 1 are scheduled differently by the game (text first / level after the links).
static __forceinline void InitBoostMsg0(SBoostMsg *m, int textIndex)
{
    int text = (int)g_textBank->strings[textIndex];
    m->_pad04 = text;
    m->spr = 0;
    m->next = 0;
    m->m_1C = 1.0f;
    m->m_20 = 0.0f;
    m->m_24 = 0.0f;
    m->level = -1;
}
static __forceinline void InitBoostMsg1(SBoostMsg *m, int textIndex)
{
    int text = (int)g_textBank->strings[textIndex];
    m->spr = 0;
    m->_pad04 = text;
    m->next = 0;
    m->level = -1;
    m->m_1C = 1.0f;
    m->m_20 = 0.0f;
    m->m_24 = 0.0f;
}

// FUNCTION: 0x0004bfc0 ?Init@CB3HUDBoostBar@@QAE_NHHH_N0PAVCB3HUDComponent@@@Z (f5c 25 -> MATCH: the layer pointer is read into a `CGt2dFrame *layer` local in its own statement before the AddChildAt call; as a sub-expression of the call its player-index movsx/imul came after the &m_slidePos lea, so both halves of the m_slidePos copy went through EDI; history: esc336: back to 25 by calling CGt2dFrame::AddChildAt directly: esc230 (2f3b56ba) made CSpriteLayer::CreateNode a __forceinline reference-to-pointer view of it, and the extra inline level moved the level byte store of messages 2-6 after spr/next (42; bisected); esc334 tried InitBoostMsg orders level-before-text (68) and spr/next/level (42), un-escaping g_textBank 111 (keep it escaped); earlier: only the m_slidePos copy: the game stores x through [ebx+0x6A0] then y through an EDI = &m_slidePos set up after the movsx/imul of the pool index, ours loads EDI first and stores both through it; tried: CVec2 assignment, x/y scalar copies; msgs 2-6, call set-up, all other stores match; esc136: the rng seed stores through a CRandom* local keep the m_flame load below them as in the game (48 -> 25); slidePos tried: y (or both) through a CVec2* local, y first, CVec2 ctor, m_root local, the copy before/after m_msgList/m_partner or the white2 stores: 25 or worse; best score 25)
// Sets up the widget's pools, the flame strip sprite, the seven pop-up message slots and the slide root.
// this=EBX, flags=EAX, anchor=ECX, player/glow/b2/partner on the stack (ret 0x10); returns true.
bool CB3HUDBoostBar::Init(int anchor, int flags, int player, bool glow, bool b2, CB3HUDComponent *partner)
{
    CB3HUDComponent::Init(2, player, 9, 1, anchor, flags);
    if (m_owner->layoutMode == 2) {
        CVec2 scale(0.75f, 0.75f);
        m_root->size = scale;
    }
    AdjustScalingForSplitScreen();
    CHudView *view = &m_owner->players[m_player].view;
    m_glow = glow;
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
    m_flames.m_500[1] = ((float)m_ref->boostBar.m_30 + 1.0f) * 0.25f;
    m_flames.m_small = b2;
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
    m_56B = false;
    m_baseY = m_flame->size.y * 0.5f + m_flame->pos.y;
    InitBoostMsg0(&m_msgs[0], 0x83C);
    InitBoostMsg1(&m_msgs[1], 0x83D);
    InitBoostMsg(&m_msgs[2], 0x83E);
    InitBoostMsg(&m_msgs[3], 0x83B);
    InitBoostMsg(&m_msgs[4], 0x83F);
    InitBoostMsg(&m_msgs[5], 0x840);
    InitBoostMsg(&m_msgs[6], 0x841);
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

// MVP draft (no VA: the game's static initialisers call MakeUVRect 0x4D990 directly). The three-argument
// constructor the source declares, forwarding to MakeUVRect with its (texSize, size, topLeft) order.
CUVRect::CUVRect(const CVec2 &texSize, const CVec2 &topLeft, const CVec2 &size)
{
    *this = MakeUVRect(topLeft, size, texSize);
}

// Tuning floats of the flame particles (.bss, dynamic init; placeholder names).

static __forceinline void SetPair(float *p, float x, float y)
{
    p[0] = x;
    p[1] = y;
}

static __forceinline void SetByte(unsigned char &d, unsigned char v)
{
    d = v;
}

// The generator step as one sum (hi + ((a << 16) + b), see core/random.h); the front-spawn loop needs this
// form, the burst loop CRandom::Int's.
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

// FUNCTION: 0x0004c390 ?Animate@CB3HUDBoostBar@@QAEXM@Z (h10b 652 -> MATCH: the particle position and velocity pairs through an inlined setter (SetPair), the random float in two locals with the spin store after the two pads, LerpF per particle instead of hoisted ranges, m_ref typed as CRaceProgress, the bar state through its own fields, `full` read before the +0x56B store, and `time = -0.5f` written in both cue branches (one store in front of the branch left the cue sum's operands exchanged, 2 rows). Older notes: w53c 652 unchanged, no edit kept: the burst loop is 4 particles per iteration in both (ecx = k + 2, `lea edx,[ecx-2]` .. `[ecx+1]`); the game's pointer is esi+0x2CC = &back[1].pos[3] (stores at -0x2C..+0x54), ours esi+0x2A4 = &back[0].pos[1], the first pos store after `time`; 597 of the 717 rows are `moved` with the same multiset, so the whole diff is this loop's schedule; w49d 652 unchanged: the game's burst-loop IV is back[0] + 0x2C (`lea eax,[esi+0x2cc]`, stores at eax-0x2c..+0x44, 4 particles per iteration, ecx = k + 2), ours back[0] + 4 (esi+0x2a4): a second difference besides the x87 `fmul -15.7` / `fstp` placement (game: after the next particle's pos0/pos1 stores and the t spill; ours right after pad1); a walked `p++` pointer instead of `&back[k]` is far worse (1672); w40a 672 -> 652 (stmtsweep.py --run 2 / --run 6, plain statement order): the burst loop stores pos[1] before pos[0] (672 -> 657) and the front-spawn loop pos[2] before pos[3] (657 -> 652); skeleton 634 -> 626. Re-tested with the other fixes in: pad0 LAST as one statement (`pad1; pad2; pad0 = Rand() * -15.7`): skeleton 634 -> 262 but score 939 (ours hoists the independent lea/cvtsi2ss of pad1 above the rng integer update, the game does rng + fild first); pad1 then pad0 then pad2 (same); `float spin = RandFloatInl(m_rng)` first, then pad1, pad2, `pad0 = spin * -15.7`: skeleton 275, score 995, 734 insns (the fild then reads a stack copy [esp+0x2c] instead of [esi+0x550]); no later sweep of the burst run or the front-spawn run gains; the game's order is rng/fild, pad1, pad2, the NEXT particle's pos0/pos1 stores, `fmul -15.7`, t update, `fstp pad0`: a scheduler decision the x87 temp's statement order does not reproduce; w32d 866 -> 672: the shade tail is the game's shape: no `shadeUp` variable, ONE test after the if/else on the filling flag (`if (rising || ref108 > m_51c) {up} else {down}`; the game's else arm jumps straight into the m_51c compare because `rising` is known false there, the then-arm tests the stored byte first), 866 -> 675; `ref108 > m_51c` instead of `!(ref108 <= m_51c)` (the game's comiss operand order, -3); skeleton diff 686 -> 634 of 1440. Burst loop experiment: pad0 as the LAST statement (`p->pad[1]=..; p->pad[2]=..; p->pad[0] = Rand() * -15.7`) drops the mnemonic skeleton diff to 264 (the game's order of the x87 chain: pad1/pad2 and the next particle's pos stores before the fmul -15.7 / fstp) but the score goes UP to 948 (the cvtsi2ss of pad1 is hoisted above the rng state update in ours, the game does the rng/fild first; operands/slots then differ in all 20 particles): `float spin = Rand(); pad1; pad2; pad0 = spin * -15.7` 995 (734 insns); reverted to the draft order. The front-spawn y/x chain: the game converts y to SSE (`fst [esp+0x10]; movss xmm0,[esp+0x10]`) and does `vyRange * y + vy0` in SSE with vyRange/vy0 in XMM3/XMM4 and vxRange on the stack; ours keeps the whole chain in x87 because vyRange/vy0 are spilled (the post-burst XMM numbering, dt=XMM2/zero=XMM5 all through in the game); w11c 973 -> 866: flags[0] = `replay ? 0 : level` (the int, not the byte lb: the game's neg al/sbb/not/and eax,ebx), the fill target compared as `target > s[2]` with the then-arm first (game comiss target,[s2]; jbe else), `if (cond) rising = true` (bool store inside the branch, not `rising = cond`), the front-spawn x as maths.h MaxF(s[2] - 0.05f, 0.0f) (game maxss through stack slots), the front-spawn y taken as `unsigned yBits = m_rng.Int()` BEFORE the x asm block and converted after it (game: rng state update, MaxF asm, then `mov [esp+0x10],ecx; fild`), the end store as `m_flame->pos = CVec2(m_flamePos.x + shake, m_flamePos.y)` (game's two stack temps + int copies); w11c left: the burst loop (651 of the rows are `moved`: the game's x87 `fmul -15.7` / `fstp pad0` sit after the next particle's pos0/pos1 stores and the t spill, ours right after the fade `mulss`; tried: pad0 last (1163), rng into a `spin` local with pad0 last (1290), `p->pad[0] = Rand(); p->pad[0] *= K` (851 but +3 insns, reverted), pad1/pad2 first (1163)), the post-loop XMM numbering (game dt=XMM2 zero=XMM5 all through, ours dt=XMM1 zero=XMM3 after the burst loop, which pushes vyRange/vy0 of the front-spawn loop to stack slots), shake at [esp+0x38] (ours 0x1c, frame 0x28 vs 0x38); esc485 1050 -> 987: PlayBoostGain/Loss stand-ins with this=EAX (harness/render/C_vt_003AB368.callees.cpp, were unresolved), the cue arms as a switch with case 2 first (0x4CC43 movzx; dec; je; dec; jne); esc477 1107 -> 1050: the burst loop IS 2x unrolled in ours too (mov ecx,2); its per-particle stores were in the wrong order: the game stores time first, then pos[0..3] (0x4C536..0x4C54A), and spills t to [esp+0x10] before vx to [esp+0x14] (t declared first); left there: the walked pointer's bias (game esi+0x2CC with -0x2C..+0x24 offsets, ours esi+0x2A4), the -15.7 fmul scheduled after the fade (game: before the next particle's stores), loop-head padding from the size difference; esc475 1223 -> 1107:`1/maxBoost` computed at the top (game divss at entry) and `rising` initialised there (mov byte [esp+0xf],0 before the first branch), m_ref re-read at each use (game reloads +0x68C 5 times), the slide position as a CVec2 copy (integer moves), the seen level loaded once into `prev` (one cmp feeds both the != and the signed < branch); left: the 20-particle burst loop is 2x unrolled and software-pipelined in the game (ecx counter from 2, t/vx spilled to [esp+0x10]/[esp+0x14]), ours keeps one iteration; MVP draft from the disassembly (mvploop35, completed
// mvploop47; hk5_11: SinCosVec result read as a CVec4 copy `.v` right after the call, retslot agrees, 2190 -> 2187;
// tried: hoisted `50 - u*125` before the call (2190, no change), CRandom pointer for the first Int (neutral);
// suspect: ours is 340 insns vs the game's 719: the 20-particle burst loop and the front-particle loop are unrolled
// differently, the game keeps EBX = &m_rng (lea ebx,[esi+0x550]) and pushes ebx/edi at entry; best score 2187): the bar length (segments = boost count + 1, in quarters), the level-change mode +0x53A (1: a segment
// lost, a burst of 20 back particles; 2: a segment gained) with its cues and the gain shake, the fill, the shade and
// glow levels, the front particle spawns while the bar fills (16 per second), and the flame sprite's slide)
void CB3HUDBoostBar::Animate(float dt)
{
    unsigned char *flags = m_flames.m_518;
    float invMax = 1.0f / m_ref->boostBar.m_size;
    CVec2 shake(0.0f, 0.0f);
    bool rising = false;
    float &clock = m_flames.m_500[0];
    clock = dt + clock;
    SetByte(m_flames.m_518[1], (unsigned char)m_rng.Int());
    int level = m_ref->boostBar.m_30 + 1;
    if (m_56B == 0)
        m_56B = (unsigned char)level;
    if (m_slideTime >= 0.0f) {
        float t = dt;
        t += m_slideTime;
        m_slideTime = t;
        CVec2 pos = m_slidePos;
        if (t < 1.0f)
            pos.y = (pos.y + krSlideInDistance) - t * krSlideInDistance;
        m_partnerRoot->pos = pos;
    }
    int prev = m_56B;
    float len = (float)level * 0.25f;
    m_flames.m_500[1] = len;
    if (level != prev) {
        if (level < prev) {
            m_flames.m_500[5] = -0.5f;
            flags[2] = 1;
            float t = 0.5f;
            float vx = krLossEarlyDriftX;
            float vxStep = (krBurstMinRateX - krLossEarlyDriftX) * 0.05f;
            float vy = (krSparksLowerRise - krSparkFirstRise) * 0.5f + krSparkFirstRise;
            for (int k = 0; k < 20; k++) {
                CBoostFlameParticle *p = &m_flames.back[k];
                p->time = t;
                SetPair(p->pos, len, 0.5f);
                SetPair(p->pos + 2, vx, vy);
                float spin = RandUnitInt(m_rng);
                spin *= -15.707964f;
                p->_pad14[1] = 1.0f - (float)k * 0.025f;
                p->_pad14[2] = 1.0f;
                p->_pad14[0] = spin;
                t += 0.0495f;
                vx += vxStep;
            }
        } else {
            m_flames.m_500[5] = -0.5f;
            flags[2] = 2;
        }
    }
    bool full = m_full;
    m_56B = (unsigned char)level;
    if (full || 1.0f < m_slideTime) {
        int mode = flags[2];
        float prev = m_flames.m_500[5];
        m_flames.m_500[5] = dt + m_flames.m_500[5];
        float t = m_flames.m_500[5];
        switch (mode) {                 // esc485: a switch (movzx; dec; je case 1; dec; jne, 0x4CC43), case 2 laid out first
        case 2:
            if (t > krGainShakeStart) {
                if (prev <= krGainShakeStart)
                    g_sfx.PlayBoostGain();
                if (m_flames.m_500[5] < 0.70000005f) {
                    float u = m_flames.m_500[5] - krGainShakeStart;
                    CVec4 sc;
                    sc = SinCosVec(u * 62.831856f);
                    shake.x = (krGainShakeWidth - u * 125.0f) * sc.x;
                }
            }
            break;
        case 1:
            if (prev <= 0.0f && m_flames.m_500[5] > 0.0f)
                g_sfx.PlayBoostLoss();
            break;
        }
    }
    flags[0] = g_game.IsShowingReplay() ? 0 : level;
    const CRaceProgress *prog = m_ref;
    if (prog->boostBar.m_fill >= prog->boostBar.m_minFill || prog->boostBar.m_boosting) {
        float target = m_flames.m_500[1] * (prog->boostBar.m_fill * invMax);
        if (target > m_flames.m_500[2]) {
            if (flags[2] != 2 || 1.2f < m_flames.m_500[5]) {
                if (target - m_flames.m_500[2] > 0.025f)
                    rising = true;
                m_flames.m_500[2] = krBarFillSpeed * dt + m_flames.m_500[2];
                if (m_flames.m_500[2] > target)
                    m_flames.m_500[2] = target;
            }
        } else {
            m_flames.m_500[2] = target;
        }
    } else {
        m_flames.m_500[2] = 0.0f;
    }
    if (prog->boostBar.m_boosting || rising) {
        m_flames.m_500[4] = dt * krBurnInRate + m_flames.m_500[4];
        if (1.0f < m_flames.m_500[4])
            m_flames.m_500[4] = 1.0f;
        m_flames.m_time = dt * krSparkRate + m_flames.m_time;
        if (1.0f <= m_flames.m_time) {
            do {
                CBoostFlameParticle *p = &m_flames.front[m_flames.m_528];
                p->time = m_flames.m_500[0];
                unsigned yBits = RandStep(m_rng);
                p->pos[0] = MaxF(m_flames.m_500[2] - 0.05f, 0.0f);
                p->pos[1] = (float)yBits * krRandomIntToUnit * 0.5f;
                float y = p->pos[1];
                unsigned xBits = RandStep(m_rng);
                float r = (float)xBits * krRandomIntToUnit;
                p->pos[2] = LerpRange(krSparkMinRateX, krSparkMaxRateX, r);
                p->pos[3] = LerpF(krSparkFirstRise, krSparksLowerRise, y);
                float spin = RandUnit(m_rng);
                p->_pad14[1] = 1.0f;
                p->_pad14[2] = 1.0f;
                p->_pad14[0] = spin * -31.415928f;
                if (++m_flames.m_528 == 20)
                    m_flames.m_528 = 0;
                m_flames.m_time -= 1.0f;
            } while (1.0f <= m_flames.m_time);
        }
    } else {
        m_flame->pos = m_flamePos;
        m_flames.m_500[4] = m_flames.m_500[4] - dt * 2.0f;
        if (m_flames.m_500[4] < 0.0f)
            m_flames.m_500[4] = 0.0f;
    }
    if (rising || m_ref->boostBar.m_earned > m_flames.m_51c) {
        m_flames.m_500[3] = dt * krHaloFadeInRate + m_flames.m_500[3];
        if (1.0f < m_flames.m_500[3])
            m_flames.m_500[3] = 1.0f;
    } else {
        m_flames.m_500[3] = m_flames.m_500[3] - dt * krHaloFadeOutRate;
        if (m_flames.m_500[3] < 0.0f)
            m_flames.m_500[3] = 0.0f;
    }
    m_flames.m_51c = m_ref->boostBar.m_earned;
    m_flame->pos = m_flamePos + CVec2(shake.x, 0.0f);
}

// Globals 0x4D130 reads (placeholder names; .data floats of the tuning block at 0x54F3xx).
extern float g_boostMsgRange;           // 0x003F73D0 (5.0)

// esc44 wrapper: UpdateBoostMessage's CVec2 locals would otherwise limit InitGlow to two register params (R11).
static __forceinline void BoostMsgInitGlowW(CBoostSprite *spr, const CVec2 &at, const CVec2 &pivot, CBoostFlames *flames)
{
    spr->InitGlow(at, pivot, flames);
}

// FUNCTION: 0x0004d130 ?UpdateBoostMessage@CB3HUDBoostBar@@QAE_NHPBUSBoostMsgSrc@@MM@Z
// Advances one pop-up message: `level` is the highest level of its source record still showing
// (levels never go down), its glow decays towards 1 and it slides/fades with the source; the glow
// sprite is allocated and linked into the live list the first time. Returns true when the sprite
// was just created. this in EDI, idx in EAX, src in EDX, `now` on the stack, dt in XMM3.
bool CB3HUDBoostBar::UpdateBoostMessage(int idx, const SBoostMsgSrc *src, float now, float dt)
{
    SBoostMsg *m = &m_msgs[idx];
    CBoostSprite *old = m->spr;
    bool active = false;
    bool created = false;
    signed char level = -1;
    bool had = old != 0;
    if (src->kind) {
        if (src->t0 >= now) {
            level = src->levelA;
            active = true;
            if (m->level > level)
                m->level = -1;
            goto update;
        }
    } else if (src->t1 >= now) {
        level = src->levelB;
    }
    if (!had)
        return false;
update:
    if (level > -1 && level > m->level) {
        m->level = level;
        m->m_1C = krPipPopScale;
        m->m_20 = 0.0f;
    }
    m->m_1C = m->m_1C - dt * 5.0f;
    if (m->m_1C < 1.0f)
        m->m_1C = 1.0f;
    if (level == src->count - 1) {
        m->m_24 = 0.0f;
    } else if (active) {
        if (idx == 2) {
            m->m_20 = (1.0f - (m_ref->time - src->y) / g_boostMsgRange) * krLastStarSpinRate * dt + m->m_20;
            m->m_24 = 1.0f;
        } else {
            m->m_20 = krStarRollRate * dt + m->m_20;
            m->m_24 = 1.0f;
        }
    } else {
        m->m_24 = m->m_24 - dt * 5.0f;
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
        m->m_08 = 0.85f;
    m->m_0C = m->m_08;
    return created;
}
// esc683: the message cue through an inline candidate. MessagesUpdate is an aligned frame; its direct Play call
// took FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2). esc568's rule.
static __forceinline void BoostMessageCue(float volume)
{
    g_sfx.Play(g_sfx.m_channelA, 0x79477E7C94566800ui64, volume, 1.0f, false, 0.0f);
}
// FUNCTION: 0x0004d310 ?MessagesUpdate@CB3HUDBoostBar@@QAEXM@Z (m20r 16 -> 0: the constants are named `static const float`s, see below. Before that: m18r unchanged, 44 forms: the game reloads 1.0, dt, base, low, ours exactly the reverse; a volatile read of low in the loop step gives the two slots (62) but not the order; m8r unchanged, 35 forms: equal arms on the message's stores 16, on low / base / rate or the volume 80-155, base before low 18, dead CVec2 / zero variable 16-59; m4b unchanged, 39 forms: 16-146;m2b unchanged, 12 aggregate-count forms (16-264); esc582: 16, the four reloads after Play come
// out in exactly the reverse order (game: 1.0, dt, base, low); prev declared before the Play block 25, Play args
// inline 16, colour declared late 16, int created 64, alpha before the m_08 update 22, base -= 26 before low 18
// (fixes the loop-end homes, breaks the entry ones), permuter 600 s; esc667: the Play block's shape does not move
// the reloads (a dead `created = false` after the call, a __forceinline cue helper, `if (!created) goto walk`, a
// do-while(0) around it, base/low declared apart from their assignments: all 16, same code); rate computed
// after the block 129, the colour stores after it 106; f4c: colour.w written directly instead of an alpha local
// 119, a while loop with a `next` local and alpha declared at the top 124, the removal arm as if/else instead of
// `continue` 16 (same code); older: score 165: every instruction is the game's; only the stack homes of base/low are swapped (game base=[esp+0x14], low=[esp+0x10]) and so is the order of the four reloads after Play; tried: declaration orders of rate/base/low/colour, while vs for loop, low via a copy local, 26.0f extern for 26, update order, y declared outside the loop)
// Updates the six pop-up messages from the source records (the sound cue plays when one has just got a sprite),
// then walks the live list: a message whose glow has run out frees its sprite and resets, the others scale
// and slide their glow sprite towards its slot (each slot is 26 pixels above the one before).
// m20r: named constants, not literals: each one takes a symbol in VC's constants chunk, which moves the pool constants'
// symbols and with them the order of the four reloads behind the cue (11 to 18 names 0, 10 names 11, literals 16). q14x: they are the
// file's own constants now, 12 different ones; for the match only: krPipPopScale for the 2 of the size, krUnitScale and krStarStartAngle.
void CB3HUDBoostBar::MessagesUpdate(float dt)
{
    CVec4 colour;
    bool created = false;
    if (UpdateBoostMessage(0, (const SBoostMsgSrc *)((const char *)m_ref + 0x374), krMessageTopLevel, dt))
        created = true;
    if (UpdateBoostMessage(1, (const SBoostMsgSrc *)((const char *)m_ref + 0x390), 0.0f, dt))
        created = true;
    if (UpdateBoostMessage(2, (const SBoostMsgSrc *)((const char *)m_ref + 0x418), 0.0f, dt))
        created = true;
    if (UpdateBoostMessage(4, (const SBoostMsgSrc *)((const char *)m_ref + 0x598), krMessageLowLevel, dt))
        created = true;
    if (UpdateBoostMessage(5, (const SBoostMsgSrc *)((const char *)m_ref + 0x5c4), krMessageLowLevel, dt))
        created = true;
    if (UpdateBoostMessage(6, (const SBoostMsgSrc *)((const char *)m_ref + 0x564), krMessageLowLevel, dt))
        created = true;
    float rate = dt * krMessageSpeed;
    float base = m_baseY - krMessageDrop;
    float low = base - krMessageHeight;
    colour.x = 1.0f;
    colour.y = 1.0f;
    colour.z = 1.0f;
    colour.w = 1.0f;
    if (created) {
        float volume = *(float *)((char *)&g_sfx + 0x20);
        BoostMessageCue(volume);
    }
    SBoostMsg *prev = 0;
    for (SBoostMsg *m = m_msgList; m; m = m->next) {
        m->m_08 = m->m_08 - dt;
        float alpha = krUnitScale;
        CVec2 grow(0.0f, 0.0f);
        if (m->m_08 < 0.0f) {
            CHudView *view = &m_owner->players[m_player].view;
            ((CFeTexDict *)view)->FreeInline(m->spr, m_poolId);
            m->spr = 0;
            if (!prev)
                m_msgList = m->next;
            else
                prev->next = m->next;
            m->next = 0;
            m->level = -1;
            m->m_1C = krPipRestScale;
            m->m_20 = krStarStartAngle;
            m->m_24 = 0.0f;
            continue;
        }
        if (m->m_08 < krMessageFadeTime) {
            float fade = m->m_08 * (1.0f / krMessageFadeTime);
            grow = kMessageSize * ((krUnitScale - fade) * krMessageShrink);
            alpha = fade;
        } else if (!(m->m_0C > m->m_08)) {
            float d = (m->m_08 - m->m_0C) * (1.0f / krMessageGrowTime);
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
// The `and esp,-8` frame with no local: a deleted 8-aligned temporary (CONV_ALIGN_NEED) in a virtual whose callees
// realign (esc34; a dead CVec2 instead also realigns but limits 0x4D310's callee 0x4B1C0, R11).
void CB3HUDBoostBar::Update(float dt)
{
    CONV_ALIGN_NEED();
    Animate(dt);
    if (m_glow)
        MessagesUpdate(dt);
}

// FUNCTION: 0x0004d830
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

// The slide-in start: `from` moved 150 units down. An inline helper, not open-coded in its caller: a
// CVec2 local written in the caller's own body would limit MoveSprite (and every other callee below
// it) to two scratch-register parameters (ltcg-conventions.md R11), while the game keeps three.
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
// (formerly not matching: formerly not matching: follows MoveSprite's convention)
void CB3HUDBoostBar::AttachToSelf()
{
    int pool = m_poolId + 1;
    m_owner->players[m_player].view.MoveSprite(m_flame, m_flamePool, pool);
    m_flamePool = pool;
    m_flame->parent = m_root;
    m_slideTime = -1.0f;
}
// (q35x) A second copy of this file's krRandomIntToUnit. As an alias to it (which has to be `extern` then) 0x48C00 and 0x4C390 are lost in the
// whole-program link: LTCG holds only a constant no other file can see over a store.
float g_breakerRandScale = 2.32830644e-10f;              // 0x0054f46c (XCU sets 2^-32 = 0x2F800000; mvploop62)   // q6x: until C_vt_003AD148.cpp, C_vt_003B1108.cpp, C_vt_003B1120.cpp, C_vt_003B122C.cpp, audio_014.cpp, audio_015.cpp, audio_020.cpp, corona.cpp, crashprops.cpp, fxtypes.h, game_010.cpp, physics_002.cpp, surfaces.cpp, traffic_001.cpp, trafficmodels.cpp, vehicle_001.cpp, vehicle_006.cpp, world_001.cpp, world_r516.cpp read their inlined copy of the code that reads this file's krRandomIntToUnit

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
