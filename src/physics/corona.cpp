// The effects of driving and crashing (CB3EffectsManager): when a car, a prop or a loose part makes sparks, smoke, steam, fire,
// flying glass, skid and scrape marks, the sounds of those hits, and the glow of the cars' lamps. The particles themselves are
// kept and drawn elsewhere: render/streaks.cpp (smoke, fire, glass, debris), render/lensflare.cpp (flying sparks; it also draws
// all of a view's particles in one pass), render/skids.h and the glow pools. See include/physics/corona.h.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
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

const float krCoronaBehind        = 2.0f;
const float krSparkLengthLimit    = 2.0f;
const float krBodySparkMinSpeed   = 6.704167f;                          // 15 mph
const float krBodySparkMaxSpeed   = 44.694443f;                         // 100 mph
const float krBodySparkMinRate    = 90.0f;
const float krBodySparkMaxRate    = 420.0f;
const float krHitSparkMinSpeed    = 6.704167f;
const float krHitSparkMaxSpeed    = 44.694443f;
const float krHitSparkMinRate     = 90.0f;
const float krHitSparkMaxRate     = 360.0f;
const float krLowSparkMinSpeed    = 0.8938889f;                         // 2 mph
const float krLowSparkMaxSpeed    = 8.938889f;                          // 20 mph
const float krLowSparkMinRate     = 30.0f;
const float krLowSparkMaxRate     = 150.0f;
const float krImpactSparkRate     = 7.0f;
const float krWheelSparkShareLow  = 0.25f;
const float krFxHalf              = 0.5f;
const float krLargestSpark        = 50.0f;
const float krFxMinusOne          = -1.0f;
const float krGlassConeSpread     = 8.0f;
const float krGlassConeRise       = 8.0f;
const float krSteamNear           = 700.0f;
const float krSteamFar            = 20000.0f;
const float krFxValue95           = 9.5f;
extern const float g_k3A35C4      = 24.0f;               // 0x003A35C4 (the copy all code reads)
#define krFxValue24 g_k3A35C4
const float krWheelPointShare     = 0.8f;
const float krScrapeSparkScale    = 5.0f;
const float krFxHalfB             = 0.5f;
const float krWheelPointHigh      = 0.9f;
const float krFxValue8            = 8.0f;
const float krWheelPointFar       = 0.9f;
const float krSteamMiddle         = 1500.0f;
extern const float g_k3A35E4      = 20000.0f;            // 0x003A35E4 (the copy all code reads)
#define krFxValue20000 g_k3A35E4
const float krScrapeSpeedScale    = 10.0f;
const float krSteamRateFar        = 25.0f;
const float krSmokeLifetime       = 1.5f;
const float krFxValue133          = 13.3f;
const float krFxValue171          = 17.1f;
const float krWheelPush           = 0.2f;
const float krFxHalfC             = 0.5f;
const float krSparkSpreadLow      = 0.1f;
const float krWheelPointLow       = 0.1f;
const float krSparkUpright        = 0.866f;
const float krSparkMinSpeed       = 12.0f;
const float krSparkHotTime        = 3500.0f;
const float krWheelSparkShareHigh = 0.75f;
const float krSparkAlongLimit     = 0.707f;
const float krFxThreeQuarters     = 0.75f;
const float krFxValue08A          = 0.8f;
const float krFxValue08B          = 0.8f;
const float krWheelLift           = 0.125f;
const float krFxHalfD             = 0.5f;
const float krFxHalfE             = 0.5f;
const float krFxHalfF             = 0.5f;
const float krFxValue08C          = 0.8f;
const float krFxFull              = 1.0f;
const float krFxNone              = 0.0f;
#include "physics/corona.h"

// The file's own constants, in the game's order. Do not rename the computed ones: their names decide their order in memory.
SFxGlassKind g_fxGlassCone[4] = { { 0, krGlassConeSpread, krGlassConeRise }, { 1, 16.0f, 18.0f }, { 2, 3.0f, 20.0f }, { 3, 8.0f, 20.0f } };  // 0x0060DFE0
SFxSpeedRamp g_fxBodySpeeds = { krBodySparkMinSpeed, krBodySparkMaxSpeed, krBodySparkMinRate, krBodySparkMaxRate };  // 0x0060E010
SFxSpeedRamp g_fxHitSparkRange = { krHitSparkMinSpeed, krHitSparkMaxSpeed, krHitSparkMinRate, krHitSparkMaxRate };  // 0x0060DFC0
SFxSpeedRamp g_fxLowSparkSpeeds = { krLowSparkMinSpeed, krLowSparkMaxSpeed, krLowSparkMinRate, krLowSparkMaxRate };  // 0x0060DFD0

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants481(float r) { return r * krFxHalf + r * krFxMinusOne + r * krFxValue95 + r * krFxValue24 + r * krFxHalfB + r * krFxValue8 + r * krFxValue20000 + r * krFxValue133 + r * krFxValue171 + r * krFxHalfC + r * krFxThreeQuarters + r * krFxValue08A + r * krFxValue08B + r * krFxHalfD + r * krFxHalfE + r * krFxHalfF + r * krFxValue08C + r * krFxFull + r * krFxNone + r * krSparkAlongLimit; }
// The kinds of smoke, steam, dust, fire and flying bits (g_fxSteamKinds). The first number is the type of particle.
extern const SFxSteamKind kFxSteamKinds[26] = {                      // 0x003A3648
    { 8, 4.0f, 0.0f, 0.1f, 0.6f, 0.25f, 0.25f, 0.04f, 0.8f, 1.0f, 0.6f, 0.8f, 1.0f, 0.5f },
    { 7, 14.0f, 0.0f, 0.1f, 0.6f, 0.25f, 2.0f, 0.04f, 1.0f, 1.0f, 0.6f, 1.0f, 1.0f, 0.0f },
    { 8, 4.0f, 0.0f, 0.1f, 0.6f, 0.25f, 0.25f, 0.04f, 0.8f, 1.0f, 0.5f, 0.8f, 0.4f, 0.6f },
    { 10, 3.0f, 0.0f, 0.2f, 2.0f, 0.25f, 0.25f, 0.04f, 1.0f, 1.0f, 0.4f, 0.7f, 1.0f, 0.5f },
    { 11, 1.6f, 0.0f, 0.2f, 1.5f, 0.25f, 0.25f, 0.04f, 0.9f, 1.0f, 0.7f, 1.0f, 1.0f, 0.0f },
    { 12, 0.0f, 0.0f, 0.5f, 3.0f, 4.0f, 0.25f, 0.0f, 0.9f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f },
    { 3, 2.0f, 0.0f, 0.1f, 0.5f, 0.25f, 1.0f, 0.15f, 0.8f, 1.0f, 0.9f, 1.0f, 1.0f, 0.0f },
    { 2, 5.0f, 0.0f, 0.3f, 2.0f, 0.8f, 1.0f, 0.2f, 0.3f, 1.0f, 0.9f, 1.0f, 1.0f, 0.0f },
    { 10, 6.0f, 0.0f, 0.15f, 0.4f, 0.25f, 0.4f, 0.0f, 0.8f, 1.0f, 0.9f, 1.0f, 0.3f, 0.7f },
    { 9, 0.0f, 0.0f, 0.15f, 0.4f, 0.25f, 0.4f, 0.0f, 0.8f, 1.0f, 0.9f, 1.0f, 0.0f, 1.0f },
    { 13, 0.0f, 0.0f, 1.0f, 0.2f, 0.15f, 0.55f, 0.0f, 0.8f, 1.0f, 0.9f, 1.0f, 1.0f, 0.0f },
    { 6, 0.0f, 0.0f, 0.1f, 0.4f, 0.25f, 0.25f, 0.0f, 0.8f, 1.0f, 0.9f, 1.0f, 0.3f, 0.7f },
    { 4, 0.0f, 0.0f, 0.7f, 10.0f, 10.0f, 9.0f, 0.0f, 0.2f, 1.0f, 1.0f, 1.0f, 0.25f, 0.75f },
    { 5, 0.0f, 0.0f, 0.9f, 10.0f, 10.0f, 3.0f, 0.0f, 0.2f, 0.8f, 1.0f, 1.0f, 0.33f, 0.67f },
    { 0, 0.0f, 0.0f, 0.7f, 12.0f, 12.0f, 8.0f, 0.0f, 0.1f, 1.0f, 1.0f, 1.0f, 0.33f, 0.67f },
    { 1, 0.0f, 0.0f, 0.7f, 12.0f, 12.0f, 8.0f, 0.0f, 0.1f, 1.0f, 1.0f, 1.0f, 0.33f, 0.67f },
    { 0, 0.0f, 0.0f, 0.7f, 14.0f, 14.0f, 10.0f, 0.0f, 0.1f, 0.4f, 1.0f, 1.0f, 0.33f, 0.67f },
    { 1, 0.0f, 0.0f, 0.7f, 14.0f, 14.0f, 10.0f, 0.0f, 0.1f, 0.4f, 1.0f, 1.0f, 0.33f, 0.67f },
    { 8, 6.0f, 0.0f, 1.0f, 0.25f, 0.0f, 0.25f, 0.01f, 0.9f, 1.0f, 0.7f, 0.9f, 1.0f, 0.0f },
    { 11, 2.0f, 0.0f, 1.0f, 0.1f, 0.0f, 0.25f, 0.05f, 0.9f, 1.0f, 0.7f, 0.9f, 1.0f, 0.0f },
    { 14, 5.0f, 1.5f, 0.25f, 0.5f, 0.1f, 0.5f, 0.0f, 0.9f, 1.0f, 0.9f, 1.0f, 0.0f, 1.0f },
    { 19, 16.0f, 1.0f, 0.25f, 2.5f, 0.1f, 1.0f, 0.0f, 0.5f, 1.0f, 0.9f, 1.0f, 0.0f, 1.0f },
    { 20, 8.0f, 1.0f, 0.25f, 1.5f, 0.1f, 1.0f, 0.0f, 0.5f, 1.0f, 0.9f, 1.0f, 0.0f, 1.0f },
    { 14, 8.0f, 1.0f, 0.25f, 0.5f, 0.1f, 0.5f, 0.0f, 0.3f, 0.6f, 0.9f, 1.0f, 0.0f, 1.0f },
    { 19, 20.0f, 0.5f, 0.25f, 2.0f, 0.1f, 1.0f, 0.0f, 0.2f, 0.6f, 0.9f, 1.0f, 0.0f, 1.0f },
    { 20, 12.0f, 0.8f, 0.25f, 1.5f, 0.1f, 1.0f, 0.0f, 0.2f, 0.6f, 0.9f, 1.0f, 0.0f, 1.0f },
};   // 0x003A3648
#pragma comment(linker, "/alternatename:?g_fxSteamKinds@@3PAUSFxSteamKind@@A=?kFxSteamKinds@@3QBUSFxSteamKind@@B")
// What a wheel throws up on each kind of ground (g_fxSurfaceKinds); g_surfaceNames in vehicle/entitytable.cpp names the kinds.
extern const SFxSurfaceKind kFxSurfaceKinds[40] = {                  // 0x003A3BF8
    { 1.0f, 0.0f, 0.0f, 26, 0, 0, 0 }, { 1.0f, 0.0f, 0.0f, 26, 1, 1, 1 }, { 1.0f, 0.0f, 0.0f, 26, 1, 1, 2 },
    { 1.0f, 0.1f, 0.0f, 26, 1, 1, 3 }, { 0.5f, 0.1f, 1.0f, 7, 0, 0, 4 }, { 0.0f, 0.1f, 1.0f, 7, 0, 0, 5 },
    { 1.0f, 0.0f, 0.0f, 26, 1, 1, 6 }, { 0.5f, 0.0f, 0.0f, 6, 1, 1, 7 }, { 1.0f, 0.0f, 0.0f, 26, 1, 1, 8 },
    { 1.0f, 0.0f, 0.0f, 26, 1, 1, 9 }, { 1.0f, 0.0f, 0.0f, 26, 1, 1, 10 }, { 0.2f, 0.0f, 0.0f, 6, 1, 1, 11 },
    { 0.8f, 0.2f, 0.0f, 26, 1, 1, 12 }, { 0.8f, 0.3f, 0.0f, 26, 1, 1, 13 }, { 0.0f, 0.0f, 1.0f, 7, 0, 0, 14 },
    { 0.0f, 0.1f, 0.8f, 7, 0, 0, 15 }, { 0.0f, 0.3f, 1.0f, 7, 0, 0, 16 }, { 0.8f, 0.2f, 0.0f, 26, 1, 1, 17 },
    { 0.0f, 0.5f, 0.5f, 26, 1, 1, 18 }, { 0.2f, 0.0f, 0.0f, 6, 1, 1, 19 }, { 0.8f, 0.2f, 0.0f, 26, 1, 1, 20 },
    { 0.0f, 0.0f, 0.0f, 26, 0, 0, 21 }, { 0.0f, 0.0f, 0.0f, 26, 1, 1, 22 }, { 0.0f, 0.0f, 0.0f, 26, 1, 1, 23 },
    { 0.0f, 0.0f, 0.0f, 26, 1, 1, 24 }, { 0.0f, 0.0f, 0.0f, 26, 0, 0, 25 }, { 0.0f, 0.0f, 0.0f, 26, 0, 0, 26 },
    { 0.0f, 0.0f, 0.0f, 26, 1, 1, 27 }, { 0.0f, 0.0f, 0.0f, 26, 1, 1, 28 }, { 0.0f, 0.0f, 0.0f, 26, 1, 1, 29 },
    { 0.0f, 0.0f, 0.0f, 26, 1, 1, 30 }, { 0.0f, 0.0f, 0.0f, 26, 0, 0, 31 }, { 0.0f, 0.0f, 0.0f, 26, 0, 0, 32 },
    { 0.0f, 0.0f, 0.0f, 26, 0, 0, 33 }, { 0.0f, 0.0f, 0.0f, 26, 0, 0, 34 }, { 0.0f, 0.0f, 0.0f, 26, 0, 0, 35 },
    { 0.0f, 0.0f, 0.0f, 26, 0, 0, 36 }, { 0.0f, 0.0f, 0.0f, 26, 0, 0, 37 }, { 0.5f, 0.5f, 0.0f, 26, 1, 1, 38 },
    { 0.0f, 0.0f, 0.0f, 26, 0, 0, 39 },
};   // 0x003A3BF8
#pragma comment(linker, "/alternatename:?g_fxSurfaceKinds@@3PAUSFxSurfaceKind@@A=?kFxSurfaceKinds@@3QBUSFxSurfaceKind@@B")
inline const char *FxTilde() { return "~"; }

// The three glow lists: how many particles each may hold, and its texture.
struct SFxListInfo { int count; const char *texture; };
extern const SFxListInfo g_fxListInfo[3] = { { 126, "coronaglow" }, { 72, "coronaboost" }, { 72, "coronaboostred" } };   // 0x003A3E78

#include "core/consts/smallranges.h"
#include "core/inobject.h"
#include "physics/corona.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"
#include "core/conv.h"
#include "core/assign.h"                // AssignRef
#include "core/rdataconst.h"
#include "audio/trackaudio.h"
#include "vehicle/playercar.h"
#include "vehicle/looseobjects.h"       // CCollidingBody
#include "audio/soundmgr.h"
#include "audio/sound3d.h"              // g_slotCars
#include "game/racers.h"
#include "race/playerflow.h"
#include "core/matrix.h"
#include "game/raceobj.h"
#include "core/maths.h"
#include "debug/entitymgr.h"
#include "ai/airoad.h"
#include "render/water.h"
#include "render/trails.h"
#include <stddef.h>
#include "frontend/fefade.h"
inline void *operator new(size_t, void *p, int) throw() { return p; }
inline void operator delete(void *, void *, int) throw() {}
#include "render/sparks.h"

// Scrape and skid marks must be added through these two wrappers, not by calling AddPoint directly.
static __forceinline void FxScrapeAddPoint(CScrapeEmitter *e, CScrapeMgr *mgr, const CVec4 &pos, const CVec4 &normal,
                                           int type, const CMatrix *mat)
{
    mgr->AddPoint(e, pos, normal, type, mat);
}
static __forceinline void FxSkidAddPoint(CSkidTrail *e, CSkidMgr *mgr, int type, const CVec4 &pos,
                                         const CVec4 &normal, const CMatrix *mat)
{
    mgr->AddPoint(e, type, pos, normal, mat);
}

// The way a placement looks: the z axis of its rotation, worked out from the quaternion.
CVec4 PlacementDirection(const CQuatPos &q);

#include "track/texdict.h"
#include "render/sparkpool.h"
#include "world/environment.h"
#include "render/trailcamhist.h"        // g_trailCamHist: 0x005492F0 is its first entry's time
#include "score/boostbar.h"

// FUNCTION: 0x0017e490 PlacementDirection
// Must read the components through GetX() .. GetW(). The result's w is not set.
CVec4 PlacementDirection(const CQuatPos &qp)
{
    CVec4 s = qp.rot * krSqrtTwo;
    CVec4 r;
    r.x = s.GetX() * s.GetZ() + s.GetY() * s.GetW();
    r.y = s.GetY() * s.GetZ() - s.GetW() * s.GetX();
    r.z = 1.0f - s.GetX() * s.GetX() - s.GetY() * s.GetY();
    return r;
}

// The fields of a traffic car that a hit reads (SFxHitEnt::car when the kind is 3).
struct SFxHitTraffic
{
    char  pad00[0xA4];
    float m_posY;                       // +0xA4 the car's height
    char  padA8[0xC4 - 0xA8];
    float m_speed;                      // +0xC4 along its direction
};

// FUNCTION: 0x0017e550
// The velocity of an entity at the point p. Traffic that still drives (kind 3) goes along its direction at its speed; the
// entities that move by the physics are asked; a prop at rest gives zero (w is left as it was).
CVec4 __stdcall FxHitVelocity(SFxHitEnt *e, const CVec4 *p)
{
    CVec4 vel;
    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = 0.0f;
    unsigned char k = e->kind;
    if (k == 3) {
        float speed = ((SFxHitTraffic *)e->car)->m_speed;
        vel = e->dir->v20 * speed;
    } else if (k == 2 || k == 0 || k == 1 || k == 4 || k == 6 || k == 7) {
        vel = e->car->VelocityAt(p);
    }
    return vel;
}

// FUNCTION: 0x0017e600
// A random point in a box: three generator steps (z first) scaled to [0,1), then range->base +
// range->scale * v.
// Must stay `extern inline`.
extern inline CVec4 __stdcall RandPointInRange(CRandom *rng, const SFxRandRange *MATCH_VOLATILE range)  // MATCH_VOLATILE: see core/random.h
{
    CVec4 v;
    unsigned r1 = rng->Int();
    unsigned r2 = rng->Int();
    unsigned r3 = rng->Int();
    v.x = (float)r3;
    v.y = (float)r2;
    v.z = (float)r1;
    CVec4 s = v * krRandomIntToUnit;
    const SFxRandRange *rr = range;
    CVec4 r;
    r.v = _mm_add_ps(rr->base.v, _mm_mul_ps(rr->scale.v, s.v));
    return r;
}

// FUNCTION: 0x0017e6e0
// A random 4-vector in a box: four generator steps (w first) scaled to [0,1), then range->base +
// range->scale * v.
// Must stay `extern inline`, like RandPointInRange.
extern inline CVec4 __stdcall RandVec4InRange(CRandom *rng, const SFxRandRange *MATCH_VOLATILE range)  // MATCH_VOLATILE: see core/random.h
{
    CVec4 v;
    unsigned r1 = rng->Int();
    unsigned r2 = rng->Int();
    unsigned r3 = rng->Int();
    unsigned r4 = rng->Int();
    v.x = (float)r4;
    v.y = (float)r3;
    v.z = (float)r2;
    v.w = (float)r1;
    CVec4 s;
    s = v * krRandomIntToUnit;
    const SFxRandRange *rr = range;
    CVec4 r;
    r.v = _mm_add_ps(rr->base.v, _mm_mul_ps(rr->scale.v, s.v));
    return r;
}

// FUNCTION: 0x0017e7f0
// Where to place an effect of a player's car: pos itself, or one unit further back when pos lies in the front half of the car
// and the player looks from the camera at the front of the car (flag 0x20), so that it does not cover the view.
CVec4 FxPlacePos(SCarBody *car, const CVec4 *pos)
{
    if (g_playerFlows[car->playerRacer->progress.playerIndex].m_flags & 0x20) {
        CVec4 local;
        local = TransformPoint(car->invMatrix, *pos);
        if (local.z > 0.0f) {
            float s = -1.0f;
            CVec4 r;
            r.v = _mm_add_ps(pos->v, (car->matrix->row[2] * s).v);
            return r;
        }
    }
    return *pos;
}
// One of the 24 types of particle at fx+0x90 (stride 0x100), a CStreak seen from its set-up: two rings and a texture.
struct SFxLayerCfg { const char *name; };
struct SFxLayer
{
    // Two CStreakList-shaped windows (render/trails.h: segs, count, next, +0xC, interval, ...), 0x1C each.
    SFxParticle       *a_items;         // +0x00
    unsigned           a_count;         // +0x04
    int                a_last;          // +0x08
    int                a_0c;            // +0x0C
    float              a_one;           // +0x10
    int                a_src;           // +0x14
    float              a_neg;           // +0x18
    SFxParticle       *b_items;         // +0x1C
    unsigned           b_count;         // +0x20
    int                b_last;          // +0x24
    int                b_28;            // +0x28
    float              b_one;           // +0x2C
    int                b_src;           // +0x30
    float              b_neg;           // +0x34
    CTexture          *texture;         // +0x38
    const SFxLayerCfg *cfg;             // +0x3C
    char               pad40[0xBC - 0x40];
    float              m_time;            // +0xBC
    char               padC0[0xF4 - 0xC0];
    int                m_segmentInterval;            // +0xF4 how long a particle lives (a float, copied as an int)
    char               padF8[0x100 - 0xF8];
};
struct SFxSparkCfg { const char *name; };
struct SFxSparkSlot { CSparkPool pool; char pad[0xE150 - sizeof(CSparkPool)]; };
// A CTrail with the texture that lives in its tail padding (+0xEC).
struct __declspec(align(16)) SFxTrailSlot
{
    CVec4            colour[4];
    CTrailPool       pools[2];
    const CTrailDef *def;               // +0xE8
    CTexture        *texture;           // +0xEC
};
struct SFxTrailDefView { char pad00[0x68]; const char *name; };   // +0x68 texture name
struct SFxInitView
{
    char                pad00[0x0C];
    SFxList             lists[3];       // +0x0C
    CShapeParticlePool  pools[4];       // +0x30
    SFxLayer            layers[24];     // +0x90
    SFxSparkSlot        sparks[4];      // +0x1890 (stride 0xE150)
    SFxTrailSlot        trails[6];      // +0x39DD0
    char                pad3A370[0x64530 - 0x3A370];
    CVec4               m_ambient;      // +0x64530
    char                pad64540[0x64558 - 0x64540];
    CRandom             rng;            // +0x64558
    CTexture           *listTex[3];     // +0x64560
    char                pad6456C[0x64578 - 0x6456C];
    float               m_time;      // +0x64578
    char                pad6457C[8];
    unsigned            m_frameCount;        // +0x64584
};
extern int g_fxMemOff[10];              // 0x003F731C..0x003F7340 (-1 until first use)
#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0 (hud/hudwidget.h)

static __forceinline CVec4 FxEnvColour() { return g_environment.m_lightColour; }

struct SFxSparkSetup                    // a CSparkPool seen from its set-up code (stride 0xE150)
{
    char               pad0000[0xE10C];
    char               padE10C[4];
    const SFxSparkDef *def;             // +0xE110
    char               padE114[0xE11C - 0xE114];
    int                m_fadeHeight;          // +0xE11C
    float              size;            // +0xE120
    char               padE124[4];
    int                m_count;          // +0xE128
    int                m_blendMode;          // +0xE12C
    float              colA[4];         // +0xE130
    float              colB[4];         // +0xE140
};
struct SFxConstructView
{
    float              m_timerValue, m_timerLimit;      // +0x00 (SFxTimer)
    int                m_timerState;            // +0x08
    SFxList            lists[3];        // +0x0C
    CShapeParticlePool pools[4];        // +0x30
    char               layers[24][0x100];   // +0x90 (CStreak)
    SFxSparkSetup      sparks[4];       // +0x1890 (CSparkPool, stride 0xE150)
    SFxTrailSlot       trails[6];       // +0x39DD0
    char               pad3A370[0x5AD70 - 0x3A370];
    void              *m_freeSkids;          // +0x5AD70
    char               pad5AD74[4];
    int                m_maxFreeSkids;          // +0x5AD78
    char               m_skidPool[0x5B9A4 - 0x5AD7C];   // +0x5AD7C the memory of the free skid marks
    int                m_skidBuffer;          // +0x5B9A4
    int                m_b9a8;          // +0x5B9A8
    char               pad5B9AC[4];
    char               scrapeMgr[0x644D0 - 0x5B9B0];   // +0x5B9B0
    CVec4              dirs[6];         // +0x644D0
};

static __forceinline void FxAllocList(SFxList &l, int &n, int count)
{
    l.items = &g_fxListParticles[n];
    l.end = (unsigned short)count;
    l.start = (unsigned short)n;
    n += count;
}
static __forceinline void FxSetColour(float *d, float x, float y, float z, float w)
{
    d[0] = x;
    d[1] = y;
    d[2] = z;
    d[3] = w;
}
static __forceinline void FxSetDir(CVec4 &d, float x, float y, float z)
{
    d.x = x;
    d.y = y;
    d.z = z;
}

// FUNCTION: 0x0017e8a0 ?Construct@CB3EffectsManager@@QAEXXZ
// The one-time set-up: the memory of the flying sparks, the skid and scrape marks, the glow lists (each a part of one shared
// array), the shape particles, the settings of the 24 types of particle, 4 of debris and 6 of spark, and the six axis directions.
void CB3EffectsManager::Construct()
{
    SFxConstructView *f = (SFxConstructView *)this;
    g_trailMemoryUsed = 0;
    AllocTrailMemory();
    int *cap = &f->m_maxFreeSkids;              // must be written through a pointer
    *cap = 0x80;
    f->m_freeSkids = f->m_skidPool;
    g_trailRng.b = 0x02B9D6F8;
    g_trailRng.a = (int)0xFD462907;
    f->m_b9a8 = -1;
    f->m_skidBuffer = 0;
    ((CScrapeMgr *)f->scrapeMgr)->CScrapeMgr::CScrapeMgr();
    int n = g_fxListNext;
    f->m_timerState = 0;
    f->m_timerValue = 0.0f;
    f->m_timerLimit = 0.0f;
    for (int k = 0; k < 3; k++)
        FxAllocList(f->lists[k], n, g_fxListInfo[k].count);
    g_fxListNext = n;
    for (int i = 0; i < 4; i++) {
        f->pools[i].particles = &g_fxShapeParticles[g_fxPoolStarts[i]];
        f->pools[i].maxParticles = g_fxPoolSizes[i];
        f->pools[i].CreateShape(i);
    }
    for (int i = 0; i < 24; i++)
        ((CStreak *)f->layers[i])->Init(i);
    for (int i = 0; i < 4; i++) {
        SFxSparkSetup &s = f->sparks[i];
        s.def = &g_fxSparkDefs[i];
        const float *a = g_fxSparkDefs[i].colA;
        FxSetColour(s.colA, a[0] * 255.0f, a[1] * 255.0f, a[2] * 255.0f, a[3] * 255.0f);
        FxSetColour(s.colB, s.def->colB[0] * 255.0f, s.def->colB[1] * 255.0f, s.def->colB[2] * 255.0f, s.def->colB[3] * 255.0f);
        s.m_count = s.def->count;
        s.m_blendMode = s.def->blendMode;
        s.size = s.def->size * 1.75f;
        s.m_fadeHeight = *(const int *)&s.def->fadeHeight;      // the float's bits, copied through a register
    }
    for (int i = 0; i < 6; i++)
        ((CTrail *)&f->trails[i])->Init(i);
    FxSetDir(f->dirs[0], -1.0f, 0.0f, 0.0f);
    FxSetDir(f->dirs[1], 1.0f, 0.0f, 0.0f);
    FxSetDir(f->dirs[2], 0.0f, 1.0f, 0.0f);
    FxSetDir(f->dirs[3], 0.0f, -1.0f, 0.0f);
    FxSetDir(f->dirs[4], 0.0f, 0.0f, 1.0f);
    FxSetDir(f->dirs[5], 0.0f, 0.0f, -1.0f);
    g_trailMemoryUsed = -1;
}

// HAND-ASM: the largest of three (one asm block, `maxss` twice), as cg1/math/intersection.cpp's MaxF3.
static __forceinline float FxMaxF3(float a, float b, float c)
{
#if defined(_M_IX86)
    float r;
    __asm movss xmm0, a
    __asm maxss xmm0, b
    __asm maxss xmm0, c
    __asm movss r, xmm0
    return r;
#else
    float m = a > b ? a : b;
    return m > c ? m : c;
#endif
}

// FUNCTION: 0x0017ee00 PrepareEffectsManager
// CB3EffectsManager::Init, before a race: empties every pool and list, takes the tint of the particles from the colour of the
// environment's light (paler, its largest part 1), looks up the textures and seeds the random numbers.
// Must stay: which fields are written through a named pointer and which are not, and the order of the statements.
bool __stdcall PrepareEffectsManager(CB3EffectsManager *fx)
{
    CB3EffectsManager *mgr = fx;        // this copy must stay
    SFxInitView *f = (SFxInitView *)mgr;
    if (g_fxMemOff[0] == -1) g_fxMemOff[0] = 0;
    if (g_fxMemOff[4] == -1) g_fxMemOff[4] = 0;
    if (g_fxMemOff[5] == -1) g_fxMemOff[5] = 0;
    if (g_fxMemOff[6] == -1) g_fxMemOff[6] = 0;
    if (g_fxMemOff[7] == -1) g_fxMemOff[7] = 0;
    if (g_fxMemOff[9] == -1) g_fxMemOff[9] = 0;
    if (g_fxMemOff[8] == -1) g_fxMemOff[8] = 0;
    if (g_fxMemOff[1] == -1) g_fxMemOff[1] = 0;
    if (g_fxMemOff[2] == -1) g_fxMemOff[2] = 0;
    if (g_fxMemOff[3] == -1) g_fxMemOff[3] = 0;
    f->m_time = 0.0f;
    f->m_frameCount = 0;
    float ex = FxEnvColour().x;
    float ey = FxEnvColour().y;
    float ez = FxEnvColour().z;
    float sum = ez + ey + ex;
    if (sum <= 0.001f) {
        f->m_ambient.x = 0.0f;
        f->m_ambient.y = 0.0f;
        f->m_ambient.z = 0.0f;
        f->m_ambient.w = 1.0f;
    } else {
        float cx = (ex + sum) * krQuarter;
        float cy = (ey + sum) * 0.25f;
        float cz = (ez + sum) * 0.25f;
        float m = FxMaxF3(cx, cy, cz);
        CVec4 *amb = &f->m_ambient;
        amb->z = cz;
        float inv = 1.0f / m;
        amb->y = cy;
        amb->x = cx;
        amb->w = 1.0f;
        f->m_ambient *= inv;
        f->m_ambient.w = 1.0f;
    }
    for (int l = 0; l < 3; l++) {
        SFxList &list = f->lists[l];
        for (int i = 0; i < list.end; i++)
            list.items[i].m_time = 0.0f;
        list.start = 0;
        f->listTex[l] = g_hudTextures->Find(g_fxListInfo[l].texture);
    }
    for (int p = 0; p < 4; p++) {
        CShapeParticlePool &pool = f->pools[p];
        for (unsigned i = 0; i < (unsigned)pool.maxParticles; i++) {
            pool.particles[i].startTime = -9999.0f;
            pool.particles[i].endTime = -9999.0f;
        }
        pool.next = 0;
    }
    for (int n = 0; n < 24; n++) {
        SFxLayer &y = f->layers[n];
        y.texture = g_hudTextures->Find(y.cfg->name);
        for (unsigned i = 0; i < y.a_count; i++)
            y.a_items[i].m_time = -9999.0f;
        y.a_last = y.a_count - 1;
        y.a_one = 1.0f;
        int *as = &y.a_src;
        *as = y.m_segmentInterval;
        float *an = &y.a_neg;
        *an = -9999.0f;
        for (unsigned i = 0; i < y.b_count; i++)
            y.b_items[i].m_time = -9999.0f;
        y.b_last = y.b_count - 1;
        float *bo = &y.b_one;
        *bo = 1.0f;
        y.b_neg = -9999.0f;
        y.b_src = y.m_segmentInterval;
        y.m_time = 0.0f;
    }
    for (int s = 0; s < 4; s++) {
        CSparkPool &sp = f->sparks[s].pool;
        sp.texture = g_hudTextures->Find(((const SFxSparkCfg *)sp.config)->name);
        for (int b = 0; b < kMaxSparks / 4; b++) {
            sp.blocks[b].startTime[0] = -9999.0f;
            sp.blocks[b].startTime[1] = -9999.0f;
            sp.blocks[b].startTime[2] = -9999.0f;
            sp.blocks[b].startTime[3] = -9999.0f;
        }
        sp.next = 0;
    }
    float t = g_worldTime;
    for (int i = 0; i < 2; i++)
        for (int j = 0; j < 18; j++)
            g_trailCamHist[i][j].time = t;
    for (int n = 0; n < 6; n++) {
        SFxTrailSlot &tr = f->trails[n];
        tr.texture = g_hudTextures->Find(((const SFxTrailDefView *)tr.def)->name);
        tr.pools[0].Clear();
        tr.pools[1].Clear();
    }
    ((CSkidMgr *)mgr->skidMgr)->Init();
    ((CScrapeMgr *)mgr->scrapeMgr)->Init();
    f->rng.b = 0x02B9D6F8;              // b must be set first
    f->rng.a = (int)0xFD462907;
    AssignRef(g_fxRng.a, (int)0xFD462907);  // must stay AssignRef
    g_fxRng.b = 0x02B9D6F8;
    return true;
}

// The fields of the effects manager that EndUpdate sets.
struct SFxFrameView
{
    char     pad00[0x64570];
    float    m_wobbleA;                 // +0x64570 the wind along x and
    float    m_wobbleB;                 // +0x64574 along z, -1 to 1
    float    m_time;                    // +0x64578 (seconds; Update sets it)
    float    m_dt;                      // +0x6457C
    float    m_invDt;                   // +0x64580
    unsigned m_frame;                   // +0x64584
};

// FUNCTION: 0x0017f290
// CB3EffectsManager::EndUpdate: keeps the frame time and its inverse, counts the frame, lets the wind that moves the smoke swing
// (two sines, 27.07 and 21.05 degrees per second) and updates the skid and scrape marks.
void CB3EffectsManager::EndUpdate()
{
    SFxFrameView *v = (SFxFrameView *)this;
    v->m_dt = g_frameTime;
    v->m_invDt = 1.0f / v->m_dt;
    float a = v->m_time * 21.0526314f;
    v->m_frame++;
    a = a * kDegToRad;
    float wb = Sin(a);
    float c = v->m_time * 27.0676689f;
    c = c * kDegToRad;
    v->m_wobbleA = Sin(c);
    v->m_wobbleB = wb;
    ((CSkidMgr *)skidMgr)->Update();
    ((CScrapeMgr *)scrapeMgr)->Update();
}
extern float g_breakerRandScale;        // 0x0054F46C (fx/fxtypes.h)

// ---- 0x17F360: per-frame update of the car fires' sparks and of the wind on the 24 types of particle ----
void __stdcall UpdateSparks(SSparkParticle *sparks, float dt);          // 0x18AF90 (firesparks.cpp)
struct SFxWobbleDef { char pad00[0x48]; float scale; };                 // +0x48 (CStreakDef::f48)
struct SFxWobbleSlot                                                    // a CStreak from its +0x30 on; stride 0x100
{
    char          pad00[0x0C];
    SFxWobbleDef *def;                                                  // +0x0C
    char          pad10[0x60];
    CVec4         v;                                                    // +0x70 the acceleration of its particles
    char          pad80[0x0C];
    float         time;                                                 // +0x8C
    char          pad90[0x100 - 0x90];
};
struct SFxWobbleView
{
    char          pad00[0xC0];
    SFxWobbleSlot slots[3][8];                                          // +0xC0
    char          pad18C0[0x64570 - 0x18C0];
    float         m_wobbleA, m_wobbleB, m_time, m_dt;                   // +0x64570..+0x6457C
};

// A car body's box (SCarBody::boxMax and boxMin): max is the largest corner, min the smallest.
struct SFxBodyBox { CVec4 max, min; };

static __forceinline void FxSetRange(SFxRandRange &r, const CVec4 &lo, const CVec4 &hi)
{
    r.base = lo;
    r.scale = Vec4Sub(hi, lo);
}

static __forceinline CVec4 FxRandInRange(const SFxRandRange &r, CRandom &rnd)
{
    return Vec4Add(r.base, r.scale * ((float)rnd.Int() * g_breakerRandScale));
}

static __forceinline void FxSetXYZ(CVec4 *out, float x, float y, float z)
{
    out->x = x;
    out->y = y;
    out->z = z;
}

// FUNCTION: 0x0017f360
// CB3EffectsManager::Update: moves the car fires' sparks, passes the world time and the wind (scaled by the type) to the 24
// types of particle, and draws the frame's random number.
void CB3EffectsManager::Update()
{
    SFxWobbleView *w = (SFxWobbleView *)this;
    UpdateSparks(g_fxFireSys.m_sparks, w->m_dt);
    w->m_time = g_worldTime;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 8; j++) {
            SFxWobbleSlot &s = w->slots[i][j];  // s.def must be read at each use
            s.time = w->m_time;
            CVec4 old;
            old = s.v;
            float wobbleA = w->m_wobbleA;
            old.x = s.def->scale * wobbleA;
            float wobbleB = w->m_wobbleB;
            old.z = s.def->scale * wobbleB;
            FxSetXYZ(&s.v, old.x, old.y, old.z);
        }
    }
    // The CRandom::Int step in place: the game stores a, b and re-reads a for the copy
    CRandom *rng = &m_rng;
    rng->a = (rng->a << 16) + (rng->a >> 16) + rng->b;
    rng->b += rng->a;
    m_frameSeed = rng->a;
}

// FUNCTION: 0x0017f670
// Before the glows of a view are collected: sets the anchor 2 units behind the view's camera and empties the glow lists.
void CB3EffectsManager::ResetAnchor()
{
    CViewTarget *t = g_graphicsManager.m_currentView->m_target;
    CVec4 dir = PlacementDirection(t->m_placement);
    m_anchor.v = _mm_add_ps(t->m_placement.pos.v, (dir * -krCoronaBehind).v);
    for (int l = 0; l < 3; l++)
        lists[l].start = 0;
}

// FUNCTION: 0x0017f6e0 ClearLists
// After they are collected: zeroes the range (m_time) of every unused entry of the three lists.
void CB3EffectsManager::ClearLists()
{
    for (int l = 0; l < 3; l++) {
        SFxList &list = lists[l];
        unsigned short s = list.start;
        SFxParticle *p = list.items + s;
        unsigned short d = list.end - list.start;
        while (d--) {
            p->m_time = 0.0f;
            p++;
        }
    }
}

// FUNCTION: 0x0017f730
// The glow of a racer's car: its lamps, if any is lit, and its boost flames, unless it is crashing.
void CB3EffectsManager::UpdateRaceCarEffects(CRacer *racer)
{
    CONV_STACK(racer);
    if (racer->Definition().lights)
        DrawCarLightGlow(this, &racer->Definition(), racer->progress.sidedIndicators);
    if (!racer->progress.crashing)
        DrawBoostFlameGlow(racer);
}

void BeginShapeParticleDraw();                  // 0x3C2A0
void EndShapeParticleDraw();                    // 0x3C790
// DrawShapePool (0x3C390: pool in EDI, time on the stack, caller-pop) comes from render/shapeparticles.h.

// FUNCTION: 0x0017f770
// Draws the shape particles, the skid marks and, only while the view's player is crashing, the scrape marks.
void CB3EffectsManager::Render(int view)
{
    // g_graphicsManager+0x64: byte flag, set while the 3D scene is being drawn (its field name is not known yet).
    if (*((bool *)&g_graphicsManager + 0x64)) {
        BeginShapeParticleDraw();
        for (int i = 0; i < 4; i++)
            DrawShapePool(&pools[i], m_time);
        EndShapeParticleDraw();
        ((CSkidMgr *)skidMgr)->Render();
        if ((&g_hudHidden)[view * 0x27E0])
            ((CScrapeMgr *)scrapeMgr)->Render();
    }
}

// The effects manager as FxWreckedCarSmoke reads it.
struct SFxLineFx
{
    char     pad00[0x6457C];
    float    m_dt;                      // +0x6457C
    char     pad64580[0x64588 - 0x64580];
    char     flags[1];                  // +0x64588 the part of a puff carried over to the next frame, one byte per point
};

// FUNCTION: 0x0017fb10 FxWreckedCarSmoke
// Smoke, not sparks: what a racer's car that is almost wrecked trails while it still drives. A local player's car smokes from
// both sides of the front and the middle of the rear of its box, any other from its model's steam points.
void __stdcall FxWreckedCarSmoke(CB3EffectsManager *fxArg, SFxCrashCarEx *carArg)
{
    // Must have no CONV_STACK on the parameters.
    SFxLineFx *fx = (SFxLineFx *)fxArg;
    const SCarBody *car = carArg;       // ONLY-MATCHING: with the parameter itself two loads of the third point change places
    const CRacer *racer = car->racer;
    if (racer->progress.crashing)
        return;
    unsigned char state = car->driverKind;
    int kind = (state != 1) + 0x12;
    CVec2 uv(0.0f, krHalfFrame);
    const SCarDefinition *def = car->def;
    CMatrix m;
    m = def->m;
    CVec4 pos, dir, pt, old, step;      // must be shared by both arms
    if (state == 1) {
        const SCarPartModel *block = def->model;    // `racer` and `block` must stay named
        const float *e = &block->anchorA.x;         // the body's box: e[0..2] one corner, e[4..6] the other (anchorB)
        dir = car->vel;
        if (dir.Length() < 0.01f)
            dir = m.row[2];
        step = dir * fx->m_dt;
        float length = step.Length();
        {
            float az = e[2], ly = e[1], hy = e[5], ax = e[0];
            pt.x = ax * 0.0f + e[4];
            pt.y = hy * krWheelPointHigh + ly * krWheelPointLow;
            pt.z = az * krWheelPointShare;
        }
        pos = TransformPoint(m, pt);
        old = Vec4Sub(pos, step);
        SpawnSparksAlongLine(kind, fxArg, &pos, &old, &dir, length, 1.0f, &uv, 1.0f, fx->flags, 0, 0);
        {
            float az = e[2], hy = e[5], ly = e[1], ax = e[4];
            pt.x = ax * 0.0f + e[0];
            pt.y = hy * krWheelPointHigh + ly * krWheelPointLow;
            pt.z = az * krWheelPointShare;
        }
        pos = TransformPoint(m, pt);
        old = Vec4Sub(pos, step);
        SpawnSparksAlongLine(kind, fxArg, &pos, &old, &dir, length, 1.0f, &uv, 1.0f, fx->flags, 0, 0);
        {
            float az = e[6], hy = e[5], ly = e[1], ax = e[4];
            pt.x = (ax + e[0]) * 0.5f;
            pt.y = hy * 0.8f;           // must stay two statements
            pt.y += ly * 0.2f;
            pt.z = az * krWheelPointFar;
        }
        pos = TransformPoint(m, pt);
        old = Vec4Sub(pos, step);
        SpawnSparksAlongLine(kind, fxArg, &pos, &old, &dir, length, 1.0f, &uv, 1.0f, fx->flags, 0, 0);
    } else {
        // car->def must be read again here, not taken from `def`.
        const SCarPartModel *b = (*(const SCarDefinition *const MATCH_VOLATILE *)&car->def)->model;
        const SCarFxPoint *p = b->pointLists[CAR_POINTS_STEAM];
        unsigned char count = b->pointCounts[CAR_POINTS_STEAM];
        while (count--) {               // the loop must keep this form
            pos = TransformPoint(m, CVec4(p->pos.v));
            dir = car->vel;
            step = dir;
            step *= fx->m_dt;
            old = Vec4Sub(pos, step);
            SpawnSparksAlongLine(kind, fxArg, &pos, &old, &dir, step.Length(), 1.0f, &uv, 0.75f, &fx->flags[count], 0, 0);
            p++;
        }
    }
}

// The effects manager as SpawnWreckedSparkTrail and others read it.
struct SFxTrailFx
{
    char     pad00[0x64558];
    CRandom  rng;                                                    // +0x64558
    char     pad64560[0x64578 - 0x64560];
    float    m_time;                                                 // +0x64578
    float    m_dt;                                                   // +0x6457C
};

// FUNCTION: 0x0017fff0 SpawnWreckedSparkTrail
// Sparks, not smoke: what the rear of a local player's almost wrecked car strikes from the road above 20 mph, more of them the
// faster it drives. They start in a row across the lower rear edge of the car and take most of its velocity along.
void __stdcall SpawnWreckedSparkTrail(CB3EffectsManager *fxArg, SFxCrashCarEx *car)
{
    SFxTrailFx *fx = (SFxTrailFx *)fxArg;
    if (1 == car->driverKind) {
        if (car->racer->progress.crashing)
            return;
        // Must be constants of the function (as in five more functions of this file: 0x3B03E4-0x3B0408).
        static const float kSparkMinSpeed = 8.938889f;      // 0x003B0408 krLowSparkMaxSpeed's value, 20 mph
        static const float kSparkMaxSpeed = 62.572224f;     // 0x003B0404 140 mph
        static const float kSparkMaxRate = 210.0f;          // 0x003B0400
        float speed = car->vel.w;
        if (kSparkMinSpeed > speed)
            return;
        float k;
        if (kSparkMaxSpeed > speed)
            k = (speed - kSparkMinSpeed) * 1.6780609f + 120.0f;
        else
            k = kSparkMaxRate;
        CMatrix m;
        float n = fx->m_dt * k;
        CVec4 p;
        m = car->def->m;
        const CVec4 *q = &car->def->model->anchorA;
        k = q[1].z * kPoint95;
        float py = q[1].y;
        p.x = q[1].x;
        p.y = py;
        p.z = k;
        p = TransformPoint(m, p);
        CVec4 d = m.row[0] * (q[0].x - q[1].x);
        p.v = _mm_add_ps(p.v, (d * kJustBelowTenth).v);
        d *= kPoint8;
        p.y -= car->def->model->wheelScale * 0.5f;
        float h = car->damage->groundDist + m.row[3].y - p.y;
        CVec4 vel;
        vel = car->vel;
        int count = (int)n;
        if (count <= 0)
            return;
        d *= kUnity / n;
        p += d * fx->rng.Float();
        do {
            CVec4 v;
            unsigned r1 = fx->rng.Int();
            unsigned r2 = fx->rng.Int();
            v.x = (float)fx->rng.Int() * g_breakerRandScale - 0.5f;
            v.y = speed * 0.025f + ((float)r2 * g_breakerRandScale + 1.5f);
            v.z = (float)r1 * g_breakerRandScale;
            v.z -= 0.5f;                        // must stay a statement of its own
            float sc = (float)fx->rng.Int() * g_breakerRandScale;
            float scaled = sc * 0.19f;          // likewise, with the product in a local
            sc = scaled + kPoint8;
            v.v = _mm_add_ps(v.v, (vel * sc).v);
            CTrail *trail = (CTrail *)((CB3EffectsManager *)fx)->trails;
            trail->AddPoint(p, v, h, fx->m_time, false);
            p.v = _mm_add_ps(p.v, d.v);
            h = d.y + h;
        } while (--count);
    }
}

// FUNCTION: 0x001803c0 ?UpdateEffects@SFxCrashCarEx@@
// The effects of a racer's car, once a frame: its wheels', then those of a crashed car (`wet`) or the exhaust of a driving one,
// and the smoke and sparks of a car that is almost wrecked. While the car is drawn at another place (atReplayPlace), the skid
// marks are moved there too.
void SFxCrashCarEx::UpdateEffects(CB3EffectsManager *fx)
{
    bool wet = crashed;
    SCarDamage *dmg = damage;
    const CMatrix *mp = 0;
    SFxPoints pts;
    ReadFxPoints(def->light, &pts);
    char sel;
    if (driverKind == 1)
        sel = (unsigned char)playerRacer->progress.playerIndex;
    else
        sel = -1;
    int flip = fx->m_frameCount & 1;
    CMatrix m;
    if (racer->progress.atReplayPlace) {
        m = invMatrix * racer->progress.ReplayMatrix();
        mp = &m;
    }
    for (int i = 0; i < numWheels; i++) {
        int wheel = i ^ flip;
        if (dmg->wheelState[wheel] != 3)
            FxWheelEffect(fx, this, wheel, mp, &pts, wet, sel);
    }
    if (wet)
        FxUpdatePoints(fx, this, &pts);
    else
        SpawnExhaustSmoke(racer, fx, &pts);
    // carHealth < 0.1f (0x3A69C4); must be the intrinsic compare, not a plain `<`.
    if (_mm_comigt_ss(_mm_set_ss(kTenth), _mm_set_ss(racer->progress.carHealth))) {
        FxWreckedCarSmoke(fx, this);
        SpawnWreckedSparkTrail(fx, this);
    }
}

// FUNCTION: 0x00180520 FxCrashUpdate
// The effects of a crashed traffic car, once a frame: those of each wheel it still has (state 3: gone), in turn from the left
// and from the right, those of the wreck, and the sound that goes on while it crashes.
void FxCrashUpdate(CB3EffectsManager *fx, SFxCrashCarEx *car)
{
    SCarDamage *dmg = car->damage;
    SFxPoints pts;
    ReadFxPoints(car->def->light, &pts);
    int flip = fx->m_frameCount & 1;
    int i = 0;
    while (i < car->numWheels) {
        int wheel = i ^ flip;
        if (dmg->wheelState[wheel] != 3)
            FxWheelEffect(fx, car, wheel, 0, &pts, 1, -1);
        i++;
    }
    FxUpdatePoints(fx, car, &pts);
    FxSoundSub(&g_soundMgr.m_pad47A0[256], car);
}

// FUNCTION: 0x001805b0
// Moves a colour byte towards target * 255 by at most step * 510 per call.
void FxFadeByte(unsigned char *p, float target, float step)
{
    float cur = (float)*p;
    float tgt = target * 255.0f;
    float v;
    if (tgt > cur)
        v = MinF(cur + step * 510.0f, tgt);
    else
        v = MaxF(cur - step * 510.0f, tgt);
    *p = (unsigned char)(unsigned int)(v + 0.5f);
}

// FUNCTION: 0x00180650 ?ReadFxPoints@@YAXPBMPAUSFxPoints@@@Z
// How bright particles near a car are, from the light at the car (src).
inline void ReadFxPoints(const float *src, SFxPoints *out)
{
    // Tuning values; must be statics of this function.
    static float g_fxPtsOffA = 0.0f;            // 0x007547DC
    static float g_fxPtsScaleA = 1.0f;          // 0x0041A558
    static float g_fxPtsOffB = 0.1f;            // 0x0041A554
    static float g_fxPtsScaleD = 1.0f;          // 0x0041A550
    static float g_fxPtsScaleC = 1.0f;          // 0x0041A54C
    static float g_fxPtsScaleB = 1.0f;          // 0x0041A548
    float a2 = src[0] * 2.0f;
    float b2 = src[1] * 2.0f;
    float lo = MinF(b2, a2);
    float ca = ClampF((a2 - g_fxPtsOffA) * g_fxPtsScaleA, 0.0f, 1.0f);
    float cb = ClampF((b2 - g_fxPtsOffB) * g_fxPtsScaleD, 0.0f, 1.0f);
    float s = (ca + cb) * (ca + cb);
    float m;
    if (cb > ca)
        m = ca + s;
    else
        m = cb + s;
    float v = ClampF(g_fxPtsScaleB * m, 0.0f, 1.0f);
    out->b = v;
    out->a = ClampF(g_fxPtsScaleC * lo, 0.0f, 1.0f - v);
}

// One wheel effect record of a car (0xC0 bytes each, from car+0x820).
struct SFxWheelRec
{
    CVec4         framePos;                 // +0x00 position this frame
    CVec4         pos;                  // +0x10
    CVec4         nrm;                  // +0x20 skid normal
    CVec4         prev;                 // +0x30 position last frame
    char          pad40[0x50 - 0x40];
    float         radius;                 // +0x50
    char          pad54[0x5C - 0x54];
    float         spinRate;                 // +0x5C
    char          pad60[0x78 - 0x60];
    int           mode;                 // +0x78
    char          pad7C[0x80 - 0x7C];
    CSkidTrail    trail;                // +0x80
    char          pad98[0xA0 - 0x98];
    unsigned char col[3];               // +0xA0 smoke / dust / dirt intensities
    char          padA3[0xA4 - 0xA3];
    char          flags[4];             // +0xA4 the part of a puff carried over to the next frame, one byte per kind of smoke
    char          padA8[0xB0 - 0xA8];
    unsigned short kind : 8;            // +0xB0 surface kind
    char          padB2[0xB3 - 0xB2];
    bool          active;               // +0xB3
    char          padB4[0xC0 - 0xB4];
};
typedef char CheckSize_SFxWheelRec[sizeof(SFxWheelRec) == 0xC0 ? 1 : -1];

// The effects object's per-frame fields the wheel code reads.
struct SFxWheelFx { char pad00[0x6457C]; float step; float vscale; };

// FUNCTION: 0x001807c0 ?FxWheelEffect@@YGXPAUCB3EffectsManager@@PAUSCarBody@@HPBUCMatrix@@PAUSFxPoints@@_NC@Z
// The effects of one wheel, of any car: a skid mark (in dirt and snow always, else when the wheel's mode asks for it; none for
// the front wheels of a player who looks from the front of the car), then how much tyre smoke, dust and dirt it throws up, which
// fades in and out with the kind of ground, and those particles along the way the wheel went this frame.
// Must stay as they are: `active` read twice, `t0` in two statements, spin and radius in locals before their product.
void __stdcall FxWheelEffect(CB3EffectsManager *fxArg, SCarBody *car, int wheelIdx, const CMatrix *mat, SFxPoints *pts, bool flag, signed char sel)
{
    SFxWheelFx *fx = (SFxWheelFx *)fxArg;
    SFxWheelRec *w = (SFxWheelRec *)car->wheels + wheelIdx;
    CVec4 off;
    off.x = 0.0f;
    off.y = krWheelLift;
    off.z = 0.0f;
    float scale = 0.0f;
    bool wet = car->driverKind == 1;
    bool doAdd = w->active;
    bool active = w->active;
    int kind = w->kind;
    const SFxSurfaceKind *sk = &g_fxSurfaceKinds[kind];
    if (doAdd) {
        if (!wet || (g_playerFlows[sel].m_flags & 0x20) == 0 || (wheelIdx != 0 && wheelIdx != 1)) {
            if (kind == 4 || kind == 0xE) {
                FxSkidAddPoint(&w->trail, (CSkidMgr *)fxArg->skidMgr, 2, w->pos, w->nrm, mat);
                doAdd = false;
            } else if (kind == 0xB) {
                FxSkidAddPoint(&w->trail, (CSkidMgr *)fxArg->skidMgr, 3, w->pos, w->nrm, mat);
                doAdd = false;
            }
        } else {
            doAdd = false;
        }
    }
    if (w->active) {
        switch (w->mode) {
        case 1:
            doAdd = false;
        case 2: case 3: case 5: case 6:
            scale = 1.0f;
        case 4:
            if (doAdd)
                FxSkidAddPoint(&w->trail, (CSkidMgr *)fxArg->skidMgr, 1, w->pos, w->nrm, mat);
        }
    }
    int kindIdx = 0x1A;
    float t0, t1, t2;
    if (active) {
        if ((unsigned)wheelIdx > 1)
            kindIdx = sk->sel;
        t0 = sk->t0;
        t0 *= scale;
        t1 = sk->t1;
        t2 = sk->t2;
    } else {
        t0 = 0.0f;
        t1 = 0.0f;
        t2 = 0.0f;
    }
    FxFadeByte(&w->col[0], t0, fx->step);
    FxFadeByte(&w->col[1], t1, fx->step);
    FxFadeByte(&w->col[2], t2, fx->step);
    if (kindIdx == 0x1A && !(w->col[0] | w->col[1] | w->col[2]))
        return;
    CVec4 e;
    e = Vec4Sub(w->framePos, w->prev);
    CVec4 vel = e * fx->vscale;
    float len = e.Length();
    if (len > 100.0f) {
        e.x = 0.0f; e.y = 0.0f; e.z = 0.0f;
        vel.x = 0.0f; vel.y = 0.0f; vel.z = 0.0f;
        len = 0.0f;
    }
    float fade = 1.0f;
    if ((unsigned)wheelIdx >= 2) {
        float spin = w->spinRate, radius = w->radius;
        float f = spin * radius;            // speed of the tread
        const CVec4 *up = &car->def->m.row[2];
        CVec4 push;
        push = (*up * f) * krWheelPush;
        vel = Vec4Sub(vel, push);
        if (w->mode == 1) {
            e = (vel * (0.0f - fx->step)) * 0.2f;
            len = fx->step * f * 0.2f;
        }
        float vl = vel.Length();
        vl *= fx->step;
        if (len < vl) {
            if (vl > len * krSparkLengthLimit)
                fade = 2.0f;
            else
                fade = vl / len;
        }
    }
    if (0.001f > len)
        return;
    CVec4 newPos, oldPos;
    oldPos = Vec4Add(w->pos, off);
    newPos = Vec4Sub(oldPos, e);
    if (mat) {
        newPos = TransformPoint(*mat, newPos);
        oldPos = TransformPoint(*mat, oldPos);
    }
    const CVec2 *uv = (const CVec2 *)pts;
    if (w->col[0]) {
        float c = (float)w->col[0] * 0.003921569f;
        SpawnSparksAlongLine(0, fxArg, &newPos, &oldPos, &vel, len, (c * krWheelSparkShareLow + krWheelSparkShareHigh) * fade, uv, MinF(c * 2.0f, 1.0f), &w->flags[0], flag && wet, flag);
        if (wet)
            SpawnSparksAlongLine(1, fxArg, &newPos, &oldPos, &vel, len, 1.0f, uv, MinF(c * 2.0f, 1.0f), &w->flags[0], 1, 0);
    }
    if (w->col[1]) {
        float c = (float)w->col[1] * 0.003921569f;
        SpawnSparksAlongLine(3, fxArg, &newPos, &oldPos, &vel, len, (c * krWheelSparkShareLow + krWheelSparkShareHigh) * fade, uv, MinF(c * 2.0f, 1.0f), &w->flags[1], 0, flag);
    }
    if (w->col[2]) {
        float c = (float)w->col[2] * 0.003921569f;
        SpawnSparksAlongLine(4, fxArg, &newPos, &oldPos, &vel, len, (c * krWheelSparkShareLow + krWheelSparkShareHigh) * fade, uv, MinF(c * 2.0f, 1.0f), &w->flags[2], 0, flag);
    }
    if (kindIdx != 0x1A)
        SpawnSparksAlongLine(kindIdx, fxArg, &newPos, &oldPos, &vel, len, fade, uv, 1.0f, &w->flags[3], 0, flag);
}

// TransformPoint and TransformDirection (core/matrix.h), always expanded: SpawnExhaustSmoke 0x180EE0 and DoVehicleFire
// 0x181780 must use these two.
static __forceinline CVec4 FxTransformPointExpand(const CMatrix &m, const CVec4 &p)
{
#if defined(_M_IX86)
    CVec4 r;
    __asm {
        mov     esi, m
        mov     edi, p
        movss   xmm0, [edi]
        shufps  xmm0, xmm0, 0
        mulps   xmm0, [esi]
        addps   xmm0, [esi + 0x30]
        movss   xmm1, [edi + 4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, [esi + 0x10]
        addps   xmm0, xmm1
        movss   xmm1, [edi + 8]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, [esi + 0x20]
        addps   xmm0, xmm1
        movaps  r, xmm0
    }
    return r;
#else
    return TransformPoint(m, p);
#endif
}

static __forceinline CVec4 FxTransformDirectionExpand(const CMatrix &m, const CVec4 &p)
{
#if defined(_M_IX86)
    CVec4 r;
    __asm {
        mov     esi, m
        mov     edi, p
        movss   xmm0, [edi]
        shufps  xmm0, xmm0, 0
        mulps   xmm0, [esi]
        movss   xmm1, [edi + 4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, [esi + 0x10]
        addps   xmm0, xmm1
        movss   xmm1, [edi + 8]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, [esi + 0x20]
        addps   xmm0, xmm1
        movaps  r, xmm0
    }
    return r;
#else
    return TransformDirection(m, p);
#endif
}

// FUNCTION: 0x00180EE0
// The exhaust smoke of a racer's car under 9 m/s with an engine below 9999 rpm, from every exhaust of the model. The faster the
// engine turns, the more puffs and the faster they leave, but the thinner they are; they also thin out with the car's speed.
void __stdcall SpawnExhaustSmoke(CRacer *racer, CB3EffectsManager *fx, SFxPoints *pts)
{
    CONV_STACK_ASM(fx); CONV_STACK_ASM(pts);    // must stay
    static const float kBurnTime = 9.0f;                // 0x003B03FC (must be the function's own, like the next one)
    static const float kBurnRate = 14.1f;               // 0x003B03F8
    if (racer->Definition().speed >= kBurnTime || racer->Damage().engineRpm >= 9999)
        return;
    CMatrix m;
    m = racer->Definition().m;
    float dt = fx->m_frameTime;
    float d = (float)racer->Damage().engineRpm * 0.00010001f;
    float scale = d * 1.1f + 0.15f;
    float h = 1.0f - d;
    float u = 1.0f - (1.0f - racer->Definition().speed * 0.11111111f) * h;
    float intensity = 1.0f - u * u;
    const SCarPartModel *b = racer->Definition().model;
    const SCarFxPoint *pt = b->pointLists[CAR_POINTS_EXHAUST];
    float k = (d * 11.0f + kBurnRate) * dt;
    unsigned char count = b->pointCounts[CAR_POINTS_EXHAUST];
    static unsigned char s_phase;               // 0x007547D9: the part of a puff carried over to the next call
    for (; count; count--, pt++) {
        CVec4 pos = FxTransformPointExpand(m, CVec4(pt->pos.v));
        CVec4 vel = FxTransformDirectionExpand(m, CVec4(pt->dir.v)) * scale;
        FxSpawnSteam(10, fx, &pos, &vel, &vel, k, pts, intensity, &s_phase, 0, 0);
    }
}

// FxDoVehicleGlass must call FxSpawnGlass through this wrapper.
static __forceinline void FxSpawnGlassCall(int kind, unsigned char *tbl, CB3EffectsManager *fx, const CVec4 *pos,
                                           const CVec4 *axis, const CVec4 *vel, float k, const SFxPoints *lighting,
                                           float intensity, bool zero, bool one)
{
    FxSpawnGlass(kind, tbl, fx, pos, axis, vel, k, lighting, intensity, zero, one);
}

// FUNCTION: 0x00181130 ?FxDoVehicleGlass@@YGXPAUCB3EffectsManager@@PAUSCarBody@@PBUSFxPoints@@@Z
// All glass of a crashed car breaks at once: flat pieces and small bright bits from the model's glass points (the windows), then
// orange pieces from the indicator lamps of its two sides. The number of points shares out a fixed amount.
void __stdcall FxDoVehicleGlass(CB3EffectsManager *fx, SCarBody *car, const SFxPoints *pts)
{
    SFxPoints none;
    none.a = 0.0f;
    none.b = 1.0f;
    CVec4 light;
    light = car->vel;
    const SCarDefinition *def = car->def;
    CMatrix m;
    m.row[0].v = def->m.row[0].v;
    m.row[1].v = def->m.row[1].v;
    m.row[2].v = def->m.row[2].v;
    m.row[3].v = car->def->m.row[3].v;      // must read car->def again
    unsigned char count = car->def->model->pointCounts[CAR_POINTS_GLASS];
    if (count) {
        float inv = 1.0f / (float)count;
        float size = MinF(inv * 180.0f, krLargestSpark);
        static const float kMistShare = 125.0f;         // 0x003B03F4 (must be the function's own)
        float mist = MinF(inv * kMistShare, 40.0f);
        const SCarFxPoint *pt = car->def->model->pointLists[CAR_POINTS_GLASS];
        do {
            CVec4 pos = TransformPoint(m, CVec4(pt->pos.v));
            CVec4 axis = TransformDirection(m, CVec4(pt->dir.v));
            float height = car->damage->groundDist;
            float base = car->def->m.row[3].y;
            FxSpawnGlassCall(12, 0, fx, &pos, &axis, &light, size, &none, 1.0f, 1, 1);
            SpawnParticlesAlongLine(&axis, 2, fx, &pos, light * 1.75f, 0, light * 1.75f, mist, (pos.y + height) - base);
            pt++;
        } while (--count);
    }
    unsigned char c0 = car->def->model->pointCounts[CAR_POINTS_LAMPS_SIDE_A];
    unsigned char c1 = car->def->model->pointCounts[CAR_POINTS_LAMPS_SIDE_B];
    unsigned char total = c1 + c0;
    if (total) {
        float inv = 1.0f / (float)total;    // must be named: the game divides, then multiplies
        float size = MinF(inv * 100.0f, 25.0f);
        const SCarFxPoint *pt = car->def->model->pointLists[CAR_POINTS_LAMPS_SIDE_A];
        bool second = false;
        for (;;) {
            for (; c0; c0--, pt++) {
                CVec4 pos;
                pos = TransformPoint(m, CVec4(pt->pos.v));
                CVec4 axis = TransformDirection(m, CVec4(pt->dir.v));
                FxSpawnGlassCall(13, 0, fx, &pos, &axis, &light, size, pts, 1.0f, 1, 1);
            }
            if (second)
                break;
            second = true;
            pt = car->def->model->pointLists[CAR_POINTS_LAMPS_SIDE_B];
            c0 = c1;
        }
    }
}

// FUNCTION: 0x00181610 ?DoVehicleSteam@SFxCrashCarEx@@
// Steam from every steam point of the wreck that the crash has opened (the lower four bits of pointMask).
void SFxCrashCarEx::DoVehicleSteam(CB3EffectsManager *fx, float intensity, const SFxPoints *lighting)
{
    const SCarDefinition *sd = def;
    CMatrix m;                          // must be copied row by row from `def`, not from `sd`
    m.row[0].v = def->m.row[0].v;
    m.row[1].v = def->m.row[1].v;
    m.row[2].v = def->m.row[2].v;
    m.row[3].v = def->m.row[3].v;
    static const float kSteamRate = 9.87f;              // 0x003B03F0 (must be the function's own)
    float k = fx->m_frameTime * kSteamRate;
    const SCarPartModel *s = sd->model;
    const SCarFxPoint *pt = s->pointLists[CAR_POINTS_STEAM];
    unsigned char count = s->pointCounts[CAR_POINTS_STEAM];
    unsigned char mask = damage->pointMask;
    unsigned char bit = 1;
    static unsigned char s_phase;               // 0x007547D8, as in 0x180EE0
    for (; count; count--, pt++, bit <<= 1) {
        if (mask & bit) {
            CVec4 p;
            p = pt->pos;
            CVec4 pos = TransformPoint(m, p);
            FxSpawnSteam(11, fx, &pos, &g_carVecZero, &g_carVecZero, k, lighting, intensity, &s_phase, 0, 1);
        }
    }
}

// FUNCTION: 0x00181780 ?DoVehicleFire@SFxCrashCarEx@@
// Flames under every fire point of the wreck that burns (the upper four bits of pointMask). They stand on the ground, so there
// are none while the car is 1.8 m or more above it (kBurntOut is that height).
void SFxCrashCarEx::DoVehicleFire(CB3EffectsManager *fx, float intensity)
{
    static const float kBurntOut = 1.8f;                // 0x003B03EC (must be the function's own)
    const SCarDamage *dmg = damage;
    float height = dmg->groundDist;
    if (height >= kBurntOut)
        return;
    CMatrix m;
    m = def->m;
    const SCarPartModel *f = def->model;
    float y = m.row[3].y - height;
    const SCarFxPoint *pt = f->pointLists[CAR_POINTS_FIRE];
    unsigned char mask = dmg->pointMask;
    unsigned char count = f->pointCounts[CAR_POINTS_FIRE];
    unsigned char bit = 0x10;
    for (; count; count--, bit += bit, pt++) {      // must be `bit += bit`, not a shift
        if (mask & bit) {
            CVec4 p;
            p = pt->pos;
            CVec4 pos = FxTransformPointExpand(m, p);
            pos.y = y;
            g_fxFireSys.Spawn(&pos, intensity, fx->m_frameTime);
        }
    }
}

// FUNCTION: 0x00181900 FxUpdatePoints
// The effects of one wreck: steam, thicker the slower it moves (below 14 m/s), and fire (below 8 m/s) from its open points, then
// what its damage still has pending: 1 the glass breaks, 2 and 4 smoke and a burst of fire after a ram or kick, 8 the fire of an
// explosion, 0x10 a trail of fire and smoke.
void __stdcall FxUpdatePoints(CB3EffectsManager *fx, SFxCrashCarEx *car, SFxPoints *pts)
{
    unsigned char bits = car->damage->pointMask;
    if (bits) {
        if (bits & 0x0F) {
            float t = 14.0f - car->def->speed;
            if (t > 0.01f) {
                t = t * (1.0f / 14.0f);
                float u = 1.0f - t;
                car->DoVehicleSteam(fx, 1.0f - u * u, pts);
            }
        }
        if (bits & 0xF0) {
            if (8.0f > car->def->speed)
                car->DoVehicleFire(fx, 1.0f);
        }
    }
    unsigned char flags = car->damage->pending;
    if (flags) {
        if (flags & 6)
            car->DoBurningSparks(fx, *pts);
        if (flags & 8) {
            SFxCarRows rows;
            rows.a = car->boxMax;
            rows.b = car->boxMin;
            CVec4 v;
            v = car->vel;
            v.y = 0.0f;
            rows.StartExplosionFire(&g_fxFireSys, car->matrix, &v);
            car->damage->pending &= 0xF7;
        }
        if (flags & 0x10)
            FxCrashSparks(car, fx, (const CVec2 *)pts);
        if (flags & 1) {
            car->damage->pending &= 0xFE;
            FxDoVehicleGlass(fx, car, pts);
            g_trackAudio.PlayGlassSideOrWindscreen((CCarEntity *)car);
        }
    }
}


// ---- 0x181A80 SpawnSparksAlongLine ----
// SFxSteamKind (corona.h) under another name; the comments are there.
struct SFxSparkKind
{
    int   stream;                       // +0x00 the type of particle (CB3EffectsManager::streaks)
    float density;                      // +0x04 particles per metre
    float m08;                          // +0x08
    float m0c, m10, m14, m18, m1c;      // +0x0C
    float m20, m24, opacityMin, opacityMax, m30, m34; // +0x20
};
// FUNCTION: 0x00181a80 SpawnSparksAlongLine
// Lays smoke, dust or fire (not sparks) along the way that something went this frame: 8 particles at most, their number from the
// length of the way, `fade` and the kind's density, a little random; *flag carries the rest over to the next frame. `width`
// scales their opacity. With `b` a share of them also goes to the second ring, which only a crashing player sees; `a` puts them
// in even when the oldest particle still lives.
// Must stay: one block per range, vectors declared first and assigned later, products in named locals.
void __stdcall SpawnSparksAlongLine(int kind, CB3EffectsManager *fxArg, const CVec4 *newPos, const CVec4 *oldPos,
                                    const CVec4 *vel, float length, float fade, const CVec2 *uv,
                                    float width, char *flag, bool a, bool b)
{
    // Must have no CONV_STACK on the parameters.
    const SFxSparkKind *def = &((const SFxSparkKind *)g_fxSteamKinds)[kind];
    SFxTrailFx *fx = (SFxTrailFx *)fxArg;
    CStreak *streak = (CStreak *)fxArg->streaks[def->stream];
    float scaled = length * def->density * fade;
    float base = (float)*(unsigned char *)flag * 0.00390625f;
    float k = scaled * ((float)fx->rng.Int() * g_breakerRandScale * 0.25f + 0.875f);
    int n0, n1;
    float frac;
    if ((char)b != 0) {
        float s0 = def->m30 * k * 0.75f + base;
        n0 = (int)s0;
        frac = (s0 - (float)n0) + def->m34 * k;
        n1 = (int)frac;
        frac -= (float)n1;              // both arms keep only the fraction
    } else {
        float sum = k * 0.75f + base;
        n0 = (int)sum;
        n1 = 0;
        frac = sum - (float)n0;
    }
    *(unsigned char *)flag = (unsigned char)(frac * 255.99f);
    // The ranges to draw from: rsize = opacity, spin, size; rpos = velocity; rjit = place; rcol = brightness.
    if (n0 + n1 == 0)
        return;
    n0 = Min(n0, 8);
    n1 = Min(n1, 8);
    SFxRandRange rsize, rcol, rpos, rjit;
    float drag = def->m0c, half2 = 0.5f;
    CVec4 up;
    up.v = _mm_setzero_ps();
    up.y = fxArg->m_sparkLift * def->m1c * length;
    CVec4 vh;                           // a quarter of the dragged velocity
    {
        CVec4 hi, lo;
        hi.x = def->opacityMax * width;
        hi.y = def->m18;
        hi.z = def->m24;
        lo.x = def->opacityMin * width;
        lo.y = 0.0f - def->m18;
        lo.z = def->m20;
        rsize.base = lo;
        rsize.scale = Vec4Sub(hi, lo);
    }
    {
        CVec4 c, d;
        c.x = 0.0f - def->m10;
        c.y = 0.0f;
        c.z = 0.0f - def->m10;
        d.x = def->m10;
        d.y = def->m14;
        d.z = def->m10;
        float half = 0.5f;
        vh.v = _mm_mul_ps(_mm_mul_ps(_mm_mul_ps(vel->v, _mm_load1_ps(&drag)), _mm_load1_ps(&half)), _mm_load1_ps(&half2));
        rpos.base = Vec4Add(c, vh);
        rpos.scale = Vec4Sub(Vec4Add(d, vh), rpos.base);
    }
    {
        CVec4 e, f;
        e.x = def->m08;
        e.y = def->m08;
        e.z = def->m08;
        f = -e;
        rjit.base = f;
        rjit.scale = Vec4Sub(e, f);
    }
    {
        static float g_fxSparkRange[4] = { 0.5f, 0.75f, 0.1f, 0.9f };   // 0x0041A538 (.data)
        CVec4 g0, g1;
        float u = uv->x * g_fxSparkRange[3];
        g1.x = u + g_fxSparkRange[2];
        g1.y = (g_fxSparkRange[1] + g_fxSparkRange[0]) * uv->y;
        g1.z = 1.0f;
        g1.w = 1.0f;
        g0.x = u;
        g0.y = uv->y * g_fxSparkRange[1];
        g0.z = 0.0f;
        g0.w = 0.0f;
        rcol.base = g0;
        rcol.scale = Vec4Sub(g1, g0);
    }
    do {
        int count = (char)b ? n1 : n0;
        if (count > 0) {
            float inv = 1.0f / (float)count;
            CVec4 step;
            step = Vec4Sub(*oldPos, *newPos) * inv;
            CVec4 p;
            CVec4 jit;                      // the product must be named
            jit = step * ((float)fx->rng.Int() * g_breakerRandScale);
            p = Vec4Add(*newPos, jit);
            float dtStep = fx->m_dt * inv;
            float time = fx->m_time - fx->m_dt;
            do {
                CVec4 v1;
                v1 = RandPointInRange(&fx->rng, &rsize);
                if (v1.x > 0.01f) {
                    CVec4 r2, j;
                    r2 = RandVec4InRange(&fx->rng, &rcol);
                    j = RandPointInRange(&fx->rng, &rjit);
                    CVec4 o;
                    o = RandPointInRange(&fx->rng, &rpos);
                    float velWeight = r2.z, upWeight = r2.w, jitWeight = 0.5f;
                    CVec4 q, at;
                    q.v = _mm_sub_ps(_mm_add_ps(_mm_add_ps(o.v, _mm_mul_ps(vh.v, _mm_load1_ps(&velWeight))),
                                                _mm_mul_ps(up.v, _mm_load1_ps(&upWeight))),
                                     _mm_mul_ps(j.v, _mm_load1_ps(&jitWeight)));
                    float wd = r2.GetY();       // must be GetY(), and GetX() below
                    float inner;
                    if (wd >= 1.0f) {
                        wd = 1.0f;
                        inner = 0.0f;
                    } else {
                        float x = r2.GetX();
                        inner = x;
                        if (wd + x > 1.0f)
                            inner = 1.0f - wd;
                    }
                    at = Vec4Add(p, j);
                    // `at` is the place, `q` the velocity. Refused (the ring is full of living particles): this pass ends.
                    if (!streak->AddSegment(at, q, time, inner, wd, v1.z, v1.x, v1.y, a, b))
                        break;
                }
                p = Vec4Add(p, step);
                time += dtStep;
            } while (--count);
        }
        if ((char)b == 0)
            return;
        b = false;
    } while (true);
}

// FUNCTION: 0x001820d0 FxSpawnSteam
// About k particles of a kind at one place, a little random; *tbl carries the rest over to the next call. Each takes a share of
// a velocity between minVelocity and maxVelocity, plus the kind's random one. `intensity` scales their opacity, `zero` puts them in even
// when the ring is full, `one` also gives the second ring its share.
void __stdcall FxSpawnSteam(int kind, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *minVelocity, const CVec4 *maxVelocity, float k,
                            const SFxPoints *lighting, float intensity, unsigned char *tbl, bool zero, bool one)
{
    const SFxSteamKind *def = &g_fxSteamKinds[kind];
    CStreak *streak = (CStreak *)fx->streaks[def->stream];
    float base = tbl ? (float)*tbl * 0.00390625f : 0.5f;
    SFxTrailFx *tf = (SFxTrailFx *)fx;
    CRandom *rng = &tf->rng;
    k = k * ((float)(unsigned)rng->Int() * g_breakerRandScale * 0.25f + 0.875f);
    int n0, n1;
    float sum, frac;
    if (one) {
        float s0 = def->m30 * k * 0.75f + base;
        n0 = (int)s0;
        sum = (s0 - (float)n0) + def->m34 * k;
        n1 = (int)sum;
        frac = sum - (float)n1;
    } else {
        sum = k * 0.75f + base;
        n0 = (int)sum;
        n1 = 0;
        frac = sum - (float)n0;
    }
    if (tbl)
        *tbl = (unsigned char)(frac * 255.99f);
    CVec4 hi, lo;
    hi.x = def->opacityMax * intensity;
    hi.y = def->m18;
    hi.z = def->m24;
    lo.x = def->opacityMin * intensity;
    lo.y = 0.0f - def->m18;
    lo.z = def->m20;
    SFxRandRange rsize;
    rsize.base = lo;
    rsize.scale.v = _mm_sub_ps(hi.v, lo.v);
    CVec4 c, d;
    c.x = 0.0f - def->m10;
    c.y = 0.0f;
    c.z = 0.0f - def->m10;
    d.x = def->m10;
    d.y = def->m14;
    d.z = def->m10;
    SFxRandRange rjit;
    rjit.base = c;
    rjit.scale.v = _mm_sub_ps(d.v, c.v);
    CVec4 za;
    za = *minVelocity;
    SFxRandRange rvel;
    rvel.base = za;
    rvel.scale.v = _mm_sub_ps(maxVelocity->v, za.v);
    CVec4 e, f;
    e.x = lighting->b;
    e.y = 1.0f;
    e.z = def->m0c * 1.1f;
    f.x = lighting->b * 0.5f;
    f.y = 0.0f;
    f.z = def->m0c * 0.75f;
    SFxRandRange rlife;
    rlife.base = f;
    rlife.scale.v = _mm_sub_ps(e.v, f.v);
    CVec4 p;
    CONV_EXPOSE(p);     // must stay
    int n = n1 + n0;
    while (n > 0) {
        n--;
        CVec4 v1;
        v1 = RandPointInRange(rng, &rsize);
        if (v1.x > 0.01f) {
            CVec4 r2;
            r2 = RandPointInRange(rng, &rlife);
            float rf = (float)(unsigned)rng->Int() * g_breakerRandScale;
            p = Vec4Add(rvel.base, rvel.scale * rf);
            float scale = r2.z;                         // must be read before the call and used after it
            CVec4 jitter;
            jitter = RandPointInRange(rng, &rjit);
            p.v = _mm_mul_ps(p.v, _mm_load1_ps(&scale));
            p += jitter;
            streak->AddSegment(*pos, p, tf->m_time, (lighting->b - r2.x) * r2.y + lighting->a, r2.x, v1.z, v1.x, v1.y,
                               zero, n > n0);
        }
    }
}

// A range of one number: base + scale * (a random number in [0,1)).
struct SFxFloatRange { float base, scale; };

// FUNCTION: 0x001824c0 ?FxSpawnGlass@@
// As FxSpawnSteam, for pieces of glass: they fly out on the side that `axis` points to and take a share of the car's velocity
// `vel` along.
// Must stay: the ranges as {base, scale} pairs, the first box in a block of its own, the velocity summed in steps.
void __stdcall FxSpawnGlass(int kind, unsigned char *tbl, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *axis, const CVec4 *vel,
                            float k, const SFxPoints *lighting, float intensity, bool zero, bool one)
{
    const SFxSteamKind *def = &g_fxSteamKinds[kind];
    CStreak *streak = (CStreak *)fx->streaks[def->stream];
    float base = tbl ? (float)*tbl * 0.00390625f : 0.5f;
    SFxTrailFx *tf = (SFxTrailFx *)fx;
    CRandom *rng = &tf->rng;
    k = k * ((float)(unsigned)rng->Int() * g_breakerRandScale * 0.25f + 0.875f);
    int n0, n1;
    float sum, frac;
    if (one) {
        float s0 = def->m30 * k * 0.75f + base;
        n0 = (int)s0;
        sum = (s0 - (float)n0) + def->m34 * k;
        n1 = (int)sum;
        frac = sum - (float)n1;
    } else {
        sum = k * 0.75f + base;
        n0 = (int)sum;
        n1 = 0;
        frac = sum - (float)n0;
    }
    if (tbl)
        *tbl = (unsigned char)(frac * 255.99f);
    SFxRandRange rdir, rvel;
    {
        CVec4 a;
        a.x = def->m10;
        a.y = def->m14;
        a.z = def->m10;
        CVec4 w = *vel * def->m0c;
        CVec4 na = -a;
        rdir.base = na;
        rdir.scale.v = _mm_sub_ps(a.v, na.v);
        CVec4 hv = w * 0.5f;
        rvel.base = hv;
        rvel.scale.v = _mm_sub_ps(w.v, hv.v);
    }
    float lo = def->opacityMin * intensity;
    SFxFloatRange rsize;
    rsize.base = lo;
    rsize.scale = def->opacityMax * intensity - lo;
    CVec4 e, f;
    e.x = def->m18;
    e.y = def->m24;
    e.z = lighting->b;
    e.w = 1.0f;
    f.x = 0.0f - def->m18;
    f.y = def->m20;
    f.z = lighting->b * 0.5f;
    f.w = 0.0f;
    SFxRandRange rlife;
    rlife.base = f;
    rlife.scale.v = _mm_sub_ps(e.v, f.v);
    CVec4 v;        // must be declared here, not in the loop
    int n = n1 + n0;
    if (n) {
        do {
            n--;
            float rf = ((float)(unsigned)rng->Int() * g_breakerRandScale) * rsize.scale + rsize.base;
            if (rf > 0.01f) {
                v = RandPointInRange(rng, &rdir);
                if (v.Dot(*axis) < 0.0f)
                    v = -v;
                float rf2 = (float)(unsigned)rng->Int() * g_breakerRandScale;
                CVec4 dv;
                dv = rvel.base;
                dv += rvel.scale * rf2;
                v += dv;
                CVec4 r;
                r = RandVec4InRange(rng, &rlife);
                streak->AddSegment(*pos, v, tf->m_time, (lighting->b - r.z) * r.w + lighting->a, r.z, r.y, rf, r.x,
                                   zero, n >= n0);
            }
        } while (n);
    }
}

void __stdcall FxSpawnImpact(bool flag, void *fx, const CVec4 *p, const CVec4 *vel1, const CVec4 *vel2,
                             const CVec4 *up, float scale, float h);

// FUNCTION: 0x00182920 ?FxSpawnImpact@@YGX_NPAXPBUCVec4@@222MM@Z
// The sparks of one hit at p: `scale` of them, and seven times as many more if `flag`, which only a crashing player sees. Each
// keeps a quarter to a half of a velocity between vel1 and vel2, is thrown up, and does not fly into the surface with the normal
// `up`. Then 0.6 * scale of the small sparks of pool 0, which only a crashing player sees too.
void __stdcall FxSpawnImpact(bool flag, void *fxArg, const CVec4 *p, const CVec4 *vel1, const CVec4 *vel2,
                             const CVec4 *up, float scale, float h)
{
    // Must have no CONV_STACK on the parameters.
    SFxTrailFx *fx = (SFxTrailFx *)fxArg;
    static float g_fxImpactAcc = 0.9999f;   // 0x0041A534 (.data): fractional spark count carried between calls
    float total = g_fxImpactAcc + scale;
    int n = (int)total;
    g_fxImpactAcc = total - (float)n;
    int count = 0;
    if (flag) {
        float big = scale * krImpactSparkRate + g_fxImpactAcc;
        count = (int)big;
        g_fxImpactAcc = big - (float)count;
    }
    float lenSq = LengthSq(*vel1);
    float k;
    if (lenSq > 2500.0f)
        k = 1.0f;
    else
        k = Sqrt(lenSq) * 0.02f;
    count += n;
    CVec4 u = *up * 1.2f;
    CVec4 lo, hi, quarter;
    lo.x = -3.0f; lo.y = 0.5f; lo.z = -3.0f;
    hi.x = 3.0f; hi.y = 13.0f; hi.z = 3.0f;
    quarter.x = 0.25f; quarter.y = 0.25f; quarter.z = 0.25f;
    CVec4 lo1 = lo * k;
    CVec4 hi1 = hi * k;
    SFxRandRange rangeA, rangeB;            // the position and the velocity jitter
    CVec4 pmax = Vec4Add(*p, quarter);
    CVec4 pmin = Vec4Sub(*p, quarter);
    rangeA.base = pmin;
    rangeA.scale.v = _mm_sub_ps(pmax.v, pmin.v);
    rangeB.base = lo1;
    rangeB.scale.v = _mm_sub_ps(hi1.v, lo1.v);
    SFxRandRange rangeV;                    // between the two contact velocities
    rangeV.base = *vel1;
    rangeV.scale.v = _mm_sub_ps(vel2->v, vel1->v);
    if (count != 0) {
        do {
            count--;
            float r = (float)fx->rng.Int() * g_breakerRandScale;
            CVec4 vel = Vec4Add(rangeV.base, rangeV.scale * r);
            // Must stay two statements.
            float s = (float)fx->rng.Int() * g_breakerRandScale * 0.25f;
            s = s + 0.25f;
            CVec4 jitter;
            jitter = RandPointInRange(&fx->rng, &rangeB);
            vel.v = _mm_mul_ps(vel.v, _mm_load1_ps(&s));
            vel += jitter;
            float dot = u.Dot(vel);
            if (dot < 0.0f) {
                CVec4 push;
                push = u;
                push *= dot;
                vel -= push;
            }
            CVec4 pos;
            pos = RandPointInRange(&fx->rng, &rangeA);
            ((CTrail *)((CB3EffectsManager *)fx)->trails)->AddPoint(pos, vel, h, fx->m_time, count > n);
        } while (count != 0);
    }
    SpawnParticlesAlongLine(vel1, 0, (CB3EffectsManager *)fx, p, *vel2, 0, *up, scale * 0.6f, h);
}

// SpawnSparkBurst and SpawnParticlesAlongLine must call CSparkPool::Add (0x43FC0) through this wrapper.
static __forceinline void FxAddSpark(CSparkPool *pool, const RwV3d &pos, const RwV3d &vel, float height, float time)
{
    pool->Add(pos, vel, height, time);
}

// FUNCTION: 0x00182cb0 SpawnSparkBurst
// Sparks from a line: `rate` of them spread from pos to pos + vel (`vel` is no velocity here), and with half of them one small
// spark of pool 0. They keep a quarter to a half of the velocity `dir`; the random part grows with its length. If `big`, seven
// times as many come first, which only a crashing player sees.
void __stdcall SpawnSparkBurst(const CVec4 *dir, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *vel, float rate, float h, bool big)
{
    static float g_fxSparkAcc = 0.999f;     // 0x0041A530 (.data): fractional spark count carried between calls
    SFxInitView *f = (SFxInitView *)fx;
    float lenSq = LengthSq(*dir);
    float k;
    if (lenSq > 2500.0f)
        k = 1.0f;
    else
        k = Sqrt(lenSq) * 0.02f;
    SFxRandRange rangeA, rangeB, rangeC;
    {
        CVec4 a;
        a.x = -3.0f; a.y = 0.5f; a.z = -3.0f;
        CVec4 b;
        b.x = 3.0f; b.y = 13.0f; b.z = 3.0f;
        CVec4 c;
        c.x = -8.0f; c.y = 0.25f; c.z = -8.0f;
        CVec4 d;
        d.x = 8.0f; d.y = 8.25f; d.z = 8.0f;
        CVec4 quarter;
        quarter.x = 0.25f; quarter.y = 0.25f; quarter.z = 0.25f;
        CVec4 lo1 = a * k;
        CVec4 hi1 = b * k;
        CVec4 lo2 = c;                  // must be copied, then scaled
        lo2 *= k;
        CVec4 hi2 = d * k;
        CVec4 nq = -quarter;
        rangeB.base.v = nq.v;
        rangeB.scale.v = _mm_sub_ps(quarter.v, nq.v);
        rangeA.base = lo1;
        rangeA.scale.v = _mm_sub_ps(hi1.v, lo1.v);
        rangeC.base = lo2;
        rangeC.scale.v = _mm_sub_ps(hi2.v, lo2.v);
    }
    CVec4 half = *dir * 0.5f;
    CVec4 q = *dir * 0.25f;
    SFxRandRange rangeD;                    // the drift: a quarter to half of dir
    rangeD.base = q;
    rangeD.scale.v = _mm_sub_ps(half.v, q.v);
    for (;;) {
        float total;
        if (big)
            total = rate * krImpactSparkRate + g_fxSparkAcc;
        else
            total = g_fxSparkAcc + rate;
        int n = (int)total;
        g_fxSparkAcc = total - (float)n;
        if (n > 0) {
            float height = h;
            CVec4 p;
            p.v = pos->v;
            float inv = 1.0f / (float)n;
            CVec4 step = *vel * inv;
            CVec4 v;
            do {
                float r = (float)(unsigned)f->rng.Int() * g_breakerRandScale;
                CVec4 vec = Vec4Add(rangeD.base, rangeD.scale * r);
                v = RandPointInRange(&f->rng, &rangeA);
                v += vec;
                CVec4 p1;
                p1.v = _mm_add_ps(p.v, RandPointInRange(&f->rng, &rangeB).v);
                ((CTrail *)&f->trails[0])->AddPoint(p1, v, height, f->m_time, big);
                f->rng.Int();
                if (f->rng.a & 1) {
                    float r2 = (float)(unsigned)f->rng.Int() * g_breakerRandScale;
                    CVec4 vec2 = Vec4Add(rangeD.base, rangeD.scale * r2);
                    v = RandPointInRange(&f->rng, &rangeC);
                    v += vec2;
                    FxAddSpark(&f->sparks[0].pool, *(const RwV3d *)&p1, *(const RwV3d *)&v, height, f->m_time);
                }
                height += step.y;
                p.v = _mm_add_ps(p.v, step.v);
            } while (--n);
        }
        if (!big)
            break;
        big = false;
    }
}

// FUNCTION: 0x00183140 ?SpawnParticlesAlongLine@@YGXPBUCVec4@@HPAUCB3EffectsManager@@0ABU1@02MM@Z
// A spray of `size` small bits from around pos (not along a line): kind 0 sparks, 1 debris, 2 bits of glass, 3 dark grit. Each
// takes a velocity between the two velocities `tbl` and `axis`, plus a random one, and does not fly into the surface with the
// normal `vel`. The random part grows with the length of `spd` for kind 3, with that of tbl for the others.
void __stdcall SpawnParticlesAlongLine(const CVec4 *tbl, int kind, CB3EffectsManager *fxArg, const CVec4 *pos, const CVec4 &axis, const CVec4 *spd,
                                  const CVec4 &vel, float size, float h)
{
    SFxTrailFx *fx = (SFxTrailFx *)fxArg;
    const SFxGlassKind *gk = &g_fxGlassCone[kind];
    static float g_fxGlassAcc = 0.9999f;    // 0x0041A52C (.data): fractional spark count carried between calls
    float total = g_fxGlassAcc + size;
    CSparkPool *pool = (CSparkPool *)(gk->pool * 0xE150 + (int)fx + 0x1890);
    int n = (int)total;
    g_fxGlassAcc = total - (float)n;
    SFxFloatRange rangeS;                   // how much of the velocity a spark keeps
    float lo, hi;
    if (kind == 2) {
        lo = 0.95f;
        hi = 1.0f;
    } else {
        lo = 0.25f;
        hi = 0.5f;
    }
    CVec4 u = vel * 1.2f;
    float len;
    if (kind == 3)
        len = spd->Length();
    else
        len = tbl->Length();
    CVec4 a, b, quarter;
    a.x = -gk->spread; a.y = 0.25f; a.z = -gk->spread;
    b.x = gk->spread; b.y = gk->rise + 0.25f; b.z = gk->spread;
    quarter.x = 0.25f; quarter.y = 0.25f; quarter.z = 0.25f;
    float k = len * 0.05f;
    CVec4 lo1 = a * k;
    CVec4 hi1 = b * k;
    SFxRandRange rangeA, rangeB;            // the position and the velocity jitter
    CVec4 pmax = Vec4Add(*pos, quarter);
    CVec4 pmin = Vec4Sub(*pos, quarter);
    rangeA.base = pmin;
    rangeA.scale.v = _mm_sub_ps(pmax.v, pmin.v);
    rangeB.base = lo1;
    rangeB.scale.v = _mm_sub_ps(hi1.v, lo1.v);
    SFxRandRange rangeV;                    // between the two velocities
    rangeV.base = *tbl;
    rangeV.scale.v = _mm_sub_ps(axis.v, tbl->v);
    rangeS.base = lo;
    rangeS.scale = hi - lo;
    for (; n > 0; n--) {
        float r = (float)fx->rng.Int() * g_breakerRandScale;
        CVec4 vel = Vec4Add(rangeV.base, rangeV.scale * r);
        CONV_EXPOSE(vel);       // must stay
        float s = (float)fx->rng.Int() * g_breakerRandScale;
        s = s * rangeS.scale + rangeS.base;
        CVec4 jitter;
        jitter = RandPointInRange(&fx->rng, &rangeB);
        vel.v = _mm_mul_ps(vel.v, _mm_load1_ps(&s));
        vel += jitter;
        float dot = u.Dot(vel);
        if (dot < 0.0f) {
            CVec4 push;
            push = u;
            push *= dot;
            vel -= push;
        }
        CVec4 p;
        p = RandPointInRange(&fx->rng, &rangeA);
        FxAddSpark(pool, *(const RwV3d *)&p, *(const RwV3d *)&vel, h, fx->m_time);
    }
}

// FxBodyPartBurst must call AddParticle (0x3C0D0) through this wrapper.
static __forceinline void FxAddShapeParticle(CShapeParticlePool *pool, const CVec4 &colour, float size,
                                             float time, float height, const RwV3d &spin,
                                             const RwV3d &vel, const RwV3d &pos)
{
    pool->AddParticle(colour, size, time, height, vel, spin, pos);
}

// FUNCTION: 0x001834e0 ?FxBodyPartBurst@@YGXPAUCB3EffectsManager@@PBUCVec4@@11MMPBUSFxPoints@@_N1@Z
// The debris that a hard hit throws from pos: four kinds of flat debris, small bits, then `count` solid pieces from the four
// shape pools in turn. `start` and `end` are two velocities, between which every piece gets its own; `dir` is the normal of the
// surface that was hit, into which nothing flies.
void __stdcall FxBodyPartBurst(CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *MATCH_VOLATILE start,
                             const CVec4 *dir, float count, float h, const SFxPoints *pts, bool flag, const CVec4 *end)
{
    // `start` must stay MATCH_VOLATILE: the game reads it from the stack at every use.
    SFxTrailFx *tf = (SFxTrailFx *)fx;
    FxSpawnSteam(14, fx, pos, start, end, count * 4.0f, pts, 1.0f, 0, false, flag);
    FxSpawnSteam(15, fx, pos, start, end, count * 4.0f, pts, 1.0f, 0, false, flag);
    FxSpawnSteam(16, fx, pos, start, end, count * 6.0f, pts, 1.0f, 0, false, flag);
    FxSpawnSteam(17, fx, pos, start, end, count * 6.0f, pts, 1.0f, 0, false, flag);
    SpawnParticlesAlongLine(start, 1, fx, pos, *end, 0, *dir, count * 16.0f, h);
    tf->rng.Int();
    unsigned idx = (unsigned)tf->rng.a;
    idx -= idx / 4 * 4;
    CVec4 dir12 = *dir * 1.2f;
    CVec4 lo, hi;
    SFxRandRange rE, rA, rC;
    hi.x = 4.0f; hi.y = 2.9f; hi.z = 4.0f;
    lo.x = -4.0f; lo.y = 2.0f; lo.z = -4.0f;
    rE.scale.v = _mm_sub_ps(hi.v, lo.v);
    rE.base = lo;
    CVec4 s;
    s = *start;
    SFxRandRange rP;
    rP.scale.v = _mm_sub_ps(end->v, s.v);
    rP.base = s;
    hi.x = 1.0f; hi.y = 1.0f; hi.z = 1.0f;
    lo.x = 0.001f; lo.y = 0.001f; lo.z = 0.001f;
    rA.base = lo;
    rA.scale.v = _mm_sub_ps(hi.v, lo.v);
    static const float kBurstDragHigh = 0.66874f;       // 0x003B03E8 (must be the function's own, like the next one)
    static const float kBurstDragLow = 0.905006f;       // 0x003B03E4
    lo.x = 5.0f; lo.y = kBurstDragLow; lo.z = pts->a; lo.w = 1.0f;
    hi.x = 0.8f; hi.y = kBurstDragHigh; hi.z = 0.0f; hi.w = 0.75f;
    rC.base = hi;
    rC.scale.v = _mm_sub_ps(lo.v, hi.v);
    int n = (int)count;
    for (; n > 0; n--) {
        CVec4 r, p;
        r = RandVec4InRange(&tf->rng, &rC);
        p = RandPointInRange(&tf->rng, &rE);
        unsigned u1 = tf->rng.Int();
        unsigned u2 = tf->rng.Int();
        float t = (float)u2 * g_breakerRandScale;
        float sc = (float)u1 * g_breakerRandScale * 0.399999976f + 0.5f;   // game 0x3B1844 = 0x3ECCCCCC
        CVec4 q = Vec4Add(s, rP.scale * t);
        p.v = _mm_add_ps(p.v, (q * sc).v);
        float dot = dir12.Dot(p);
        if (dot < 0.0f) {
            CVec4 push;
            push = dir12;
            push *= dot;
            p -= push;
        }
        CVec4 v;
        v = RandPointInRange(&tf->rng, &rA);
        v.Normalise();
        // ONLY-MATCHING: the game computes r.y^4 here and stores it (0x183954..0x183970), but nothing reads it. The
        // compiler removes the computation unless the store is volatile.
        float fade = r.y * r.y;
        *(MATCH_VOLATILE float *)&fade = fade * fade;
        // The colour must be built in `hi` itself (w stays 0.75).
        hi.x = r.z;
        hi.y = r.z;
        hi.z = r.w * r.z;
        FxAddShapeParticle(&fx->pools[idx], hi, r.x, tf->m_time, h, *(const RwV3d *)&v, *(const RwV3d *)&p, *(const RwV3d *)pos);
        idx++;
        if (idx == 4)
            idx = 0;
    }
}

// What a prop is made of, for its sound and its sparks (EPropSound: 3 a metal box, 5 a metal barrier, 6 a signpost).
static __forceinline int PropKind(const CCollidingBody *car)
{
    return g_propKinds[car->Prop()->PropType()];
}

// ---- 0x1839E0: the effects' per-frame hit update ----
// The slots of the entity table (CEntitySlot, vehicle/entitytable.h, 0x30 each) as this pass reads them: kind of entity, dead
// flag, the entity at +0xC: a car, but also a prop (6) or a loose part (7).
struct SFxHitSlot { signed char type; char dead; char pad02[0x0A]; CCollidingBody *car; char pad10[0x20]; };
// The contacts between two entities in this frame (0x30 each = CCollidingPair): the two slots at +0x24/+0x28, live flag +0x2C.
struct SFxCollidingPair { char pad00[0x24]; SFxHitSlot *a; SFxHitSlot *b; bool live; char pad2D[3]; };
#define g_fxCollidingPairs IN_OBJECT(g_world, 0x1235a0, SFxCollidingPair (*)[])  // 0x00731FA0
#define g_fxContactCount IN_OBJECT(g_world, 0x1265a0, int *)  // 0x00734FA0
#define g_fxHitSlots IN_OBJECT(g_world, 0x3c980, SFxHitSlot (*)[])  // 0x0064B380
#define g_numEntities IN_OBJECT(g_world, 0x59480, int *)  // 0x00667E80
#define g_fxBurstReqs IN_OBJECT(g_world, 0x1265c0, SFxBurstReq (*)[20])  // 0x00734FC0
void __stdcall FxRacerEffects(CCollidingBody *car, CB3EffectsManager *fx, bool player);   // 0x185360
void FxTrailSparks(CB3EffectsManager *fx, SCarBody *car);
void __stdcall FxScrapeSparks(CB3EffectsManager *fxArg, SCarBody *car);
void __stdcall FxHitContact(CB3EffectsManager *fx, CCollidingPair *pair);
void __stdcall FxSlidingCar(CB3EffectsManager *fxArg, CCollidingBody *carArg);
void __stdcall FxBurstRequest(CB3EffectsManager *fx, SFxBurstReq *req);

// FUNCTION: 0x001839e0 ?FxUpdateContacts@@YGXPAUCB3EffectsManager@@@Z
// The effects and sounds of everything that touched this frame. First the contacts between two entities (FxHitContact), then
// each entity that touches the world (contactKind): the cars of the racers, wrecks of traffic (4), props that were knocked over
// (6) and loose car parts (7); loose parts trail fire and smoke even in the air (FxTrailSparks). Last the bursts of the crash
// pickups that were taken.
void __stdcall FxUpdateContacts(CB3EffectsManager *fx)
{
    CONV_STACK(fx);
    SFxCollidingPair *c = g_fxCollidingPairs;
    for (int contacts = g_fxContactCount; contacts; contacts--) {
        if (c->live && !c->a->dead && !c->b->dead)
            FxHitContact(fx, (CCollidingPair *)c);
        c++;
    }
    SFxHitSlot *s = g_fxHitSlots;
    for (int n = g_numEntities; n; n--) {
        // s->type must be read at every use, not kept in a local.
        if ((s->type == 2 || s->type == 0 || s->type == 1 || s->type == 4 || s->type == 6 || s->type == 7) && !s->dead) {
            CCollidingBody *car = s->car;
            if (((SCarBody *)car)->contactKind) {
                switch (s->type) {
                case 2:
                    FxRacerEffects(car, fx, true);
                    break;
                case 0:
                case 1:
                    FxRacerEffects(car, fx, false);
                    break;
                case 4:
                    FxSlidingCar(fx, car);
                    break;
                case 6:
                    ((SFxHitCar *)car)->HitSound(fx, PropKind(car));
                    break;
                case 7: {
                    unsigned char kind = car->Part()->m_partKind;
                    if (kind == LOOSEPART_WHEEL) {  // the sound only (0x183B08)
                        g_trackAudio.PlayWheelHit(true, &car->m_matrix->row[3], car->m_hitStrength);
                        break;
                    }
                    if (kind == LOOSEPART_PAYLOAD)
                        g_trackAudio.PlayPayloadHit((CCarEntity *)car, car->m_hitStrength);
                    else
                        g_trackAudio.PlayBodyPartHit(1, car->Part()->m_partIndex, &car->m_matrix->row[3], car->m_hitStrength);
                    FxScrapeSparks(fx, (SCarBody *)car);
                    break;
                }
                }
            }
            if (s->type == 7)
                FxTrailSparks(fx, (SCarBody *)s->car);
        }
        s++;
    }
    SFxBurstReq *req = g_fxBurstReqs;
    int left = 20;
    do {
        if (req->pending) {
            FxBurstRequest(fx, req);
            req->pending = false;
        }
        req++;
    } while (--left);
}

// FxImpact's sparks, only for metal (EPropSound 3, 5, 6) and loose parts (8). vel2 must come in by value.
static __forceinline void FxImpactSpray(int kind, SCarBody *car, void *arg, const CVec4 &p, const CVec4 &vel1,
                                        __m128 vel2, bool isPlayer, bool flag)
{
    float h = p.y - car->def->m.row[3].y + car->damage->groundDist;
    switch (kind) {
    case 3:
    case 5:
    case 6:
    case 8: {
        float f;
        if (isPlayer)
            f = 1.5f;
        else
            f = 1.0f;
        SpawnImpactSparks(arg, &p, &vel1, (CVec4 *)&vel2, (const char *)&g_fxLowSparkSpeeds, h, f, flag);
        break;
    }
    }
}

// The sound of a loose car part (`car`) that something hit: a wheel, a piece of a truck's load or a body part.
static __forceinline void HitCarSound(CCollidingBody *car, const float &t)
{
    unsigned char kind = car->Part()->m_partKind;
    if (kind == LOOSEPART_WHEEL)
        g_trackAudio.PlayWheelHit(false, &car->m_matrix->row[3], t);
    else if (kind == LOOSEPART_PAYLOAD)
        g_trackAudio.PlayPayloadHit((CCarEntity *)car, t);
    else
        g_trackAudio.PlayBodyPartHit(0, car->Part()->m_partIndex, &car->m_matrix->row[3], t);
}

// FxHitContact must call the hit effects through these two wrappers.
static __forceinline void CallFxHitCars(const SFxHitSrcB *src, SCarBody *carA, CB3EffectsManager *fx, SCarBody *carB)
{
    FxHitCars(src, carA, fx, carB);
}
static __forceinline void CallFxHitEffects(const SFxHitSrc *src, SCarBody *car, CB3EffectsManager *fx, SFxHitEnt *e)
{
    FxHitEffects(car, src, fx, e);
}

// FxImpact's body (0x184AD0) as an expansion, in FxImpact's (kind-last) parameter order: FxHitContact uses it with kind 8 for a
// car that hits a loose part.
static __forceinline void FxImpactBody(SCarBody *car, void *arg, const CPlayerCar *car2, const CVec4 *pos, int kind)
{
    bool isPlayer = car->racer->progress.kind == RACERKIND_PLAYER;
    bool flag;
    if (car->crashed || kind == 8)
        flag = true;
    else
        flag = false;
    CVec4 p;
    p = *pos;
    CVec4 vel1;
    vel1 = ((const CPlayerCar *)car)->VelocityAt(&p);
    __m128 vel2 = car2->VelocityAt(&p).v;
    FxImpactSpray(kind, car, arg, p, vel1, vel2, isPlayer, flag);
}
void __stdcall FxImpact(SCarBody *car, void *arg, const CPlayerCar *car2, const CVec4 *pos, int kind);

// CCarEntity (vehicle/carentity.h), the car of an emitter of kind 0: whether it is simulated in full.
struct SFxPhysicsFlag
{
    char          pad0000[0x1550];
    unsigned char m_fullPhysics;        // +0x1550
};

// FUNCTION: 0x00183bd0 ?FxHitContact@@YGXPAUCB3EffectsManager@@PAUCCollidingPair@@@Z
// The effect of one contact between two entities, by their kinds (p has the lower one). A racer's car (0 to 2) against another
// one: FxHitCars; against traffic (3, 4): FxHitEffects; against a loose prop (6) or part (7): FxImpact, and the part's sound. A
// loose prop against a loose part: only the part's sound. Then the sound of the contact itself. Cars that are not simulated in
// full here, and racers whose crash is over, do nothing at all.
void __stdcall FxHitContact(CB3EffectsManager *fx, CCollidingPair *pair)
{
    CCollidingSlot *b = pair->m_b;
    signed char tb = b->m_type;
    CCollidingSlot *a = pair->m_a;
    CCollidingSlot *p, *s;
    if (a->m_type < tb) {
        p = a;
        s = b;
    } else {
        p = b;
        s = a;
    }
    switch (p->m_type) {
    case 0:
        if (((SFxPhysicsFlag *)p->m_car)->m_fullPhysics == 0)
            return;
    case 1:
        if (p->m_type == 1) {
            if (*(unsigned char *)&((CPlayerCar *)p->m_car)->m_input->m_localPhysics == 0)
                return;
        }
    case 2: {
        SCarBody *pc = (SCarBody *)p->m_car;
        if (pc->racer->progress.stoppedCrashing != 0)
            return;
        switch (s->m_type) {
        case 0:
            if (((SFxPhysicsFlag *)s->m_car)->m_fullPhysics == 0)
                return;
        case 1:
            if (s->m_type == 1) {
                if (*(unsigned char *)&((CPlayerCar *)s->m_car)->m_input->m_localPhysics == 0)
                    return;
            }
        case 2:
            if (((SCarBody *)s->m_car)->racer->progress.stoppedCrashing != 0)
                return;
            CallFxHitCars((const SFxHitSrcB *)pair, pc, fx, (SCarBody *)s->m_car);
            break;
        case 3:
        case 4:
            CallFxHitEffects((const SFxHitSrc *)pair, pc, fx, (SFxHitEnt *)s);
            break;
        case 5:
            break;
        case 6:
            FxImpact(pc, fx, (const CPlayerCar *)s->m_car, &pair->m_pos, PropKind(s->m_car));
            break;
        case 7:
            FxImpactBody(pc, fx, (const CPlayerCar *)s->m_car, &pair->m_pos, 8);
            HitCarSound(s->m_car, s->m_car->m_hitStrength);
            break;
        default:
            break;
        }
        break;
    }
    case 3:
    case 4:
    case 5:
        break;
    case 6:
        switch (s->m_type) {
        case 6: {
            float t = pair->m_t;
            break;
        }
        case 7:
            HitCarSound(s->m_car, pair->m_t);
            break;
        default:
            break;
        }
        break;
    case 7: {
        float t = pair->m_t;
        break;
    }
    default:
        break;
    }
    g_trackAudio.DealWithObjectObjectCollision(pair);
}

// CInput::JoltSmall / JoltLarge as the game expands them (header inlines; src/input/menuinput.cpp).
// `in` must be a parameter, and the level must be indexed at every use.
static __forceinline void FxJoltSmall(CInput *in, char player, float time, unsigned mask = 1)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, mask) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
// The amount must be stored before the time and the fade.
static __forceinline void FxJoltLarge(CInput *in, char player, float amount, float time, float fade,
                                      unsigned mask = 1)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, mask) && amount > in->largeAmount[player]) {
        in->largeAmount[player] = amount;
        in->largeTime[player] = time;
        in->largeFade[player] = fade;
        if (in->largeAmount[player] > 0.999999f)
            in->largeAmount[player] = 0.999999f;
    }
}
// CInput::Jolt (0x17EC0) as the game expands it. player must be an int here.
static __forceinline void FxJolt(int type, int player, float amount, float time, float delay, float fade,
                                 unsigned mask)
{
    switch (type) {
    case 0: FxJoltSmall(&g_game.input, player, time, mask); break;
    case 1: FxJoltLarge(&g_game.input, player, amount, time, fade, mask); break;
    }
}

// The jolt of one racer's controller for FxHitCars.
static __forceinline void FxHitRumble0(float amount, int playerId)
{
    FxJolt(g_fxJoltMode0, playerId, amount * g_fxJoltScale0, g_fxJoltTime0, 0.0f, g_fxJoltFade0, 1);
}

// FUNCTION: 0x00183ef0 ?FxHitCars@@YGXPBUSFxHitSrcB@@PAUSCarBody@@PAUCB3EffectsManager@@1@Z
// Two racers' cars hit each other: debris by the strength of the hit (src->dist), smoke if one of them is crashed, sparks, and a
// jolt for the controllers of the local players, the stronger the faster the cars met. A contact of type 1 makes smoke instead
// of debris; type 2 more debris, half a unit higher.
void __stdcall FxHitCars(const SFxHitSrcB *src, SCarBody *carA, CB3EffectsManager *fx, SCarBody *carB)
{
    CVec4 p;
    p = src->pos;
    CVec4 d;                            // the relative velocity
    {
        CVec4 vel1;
        vel1 = ((const CPlayerCar *)carA)->VelocityAt(&p);
        CVec4 vel2;
        vel2 = ((const CPlayerCar *)carB)->VelocityAt(&p);
        int type = src->type;
        bool alt;                       // a local player's car is one of them
        if (*src->kindA == 2 || *src->kindB == 2)
            alt = true;
        else
            alt = false;
        bool hit;
        float k;
        if (carA->crashed || carB->crashed) {
            hit = true;
            float dist = src->dist;
            if (!(dist <= krSteamMiddle)) {   // the test must stay in this form
                if (dist >= krSteamFar)
                    k = krSteamRateFar;
                else
                    k = (dist - krSteamMiddle) * 0.000810810830f;   // 0x3A548C98 at 0x3B1710 (0.000810811f is 0x3A548C9B)
            } else
                k = 0.0f;
        } else {
            hit = false;
            k = 0.0f;
        }
        int n;
        float dist = src->dist;
        if (dist <= krSteamNear)
            n = 0;
        else if (dist >= krSteamFar)
            n = 24;
        else
            n = (int)((dist - krSteamNear) * 0.00075129536f);  // 0x3A44F294 at 0x3B1714 (0.000751295f is 0x3A44F28E)
        float h;
        {
            SFxPoints pts;
            ReadFxPoints(carA->def->light, &pts);
            if (type == 1) {
                FxSpawnSteam(5, fx, &p, &vel1, &vel2, 12.0f, &pts, 1.0f, 0, false, false);
                n = 0;
            } else if (type == 2) {
                n += 10;
                p.v = _mm_add_ps(p.v, g_fxHitShift.v);
            }
            float hA = (carA->damage->groundDist + p.y) - carA->def->m.row[3].y;
            float hB = (carB->damage->groundDist + p.y) - carB->def->m.row[3].y;
            if (hA > 1000.0f)
                h = hB;
            else if (hB > 1000.0f)
                h = hA;
            else
                h = (hB + hA) * 0.5f;
            if (n != 0)
                FxBodyPartBurst(fx, &p, &vel1, &g_vecUp, (float)n, h, &pts, hit, &vel2);
            if (k > 0.0f)
                FxSpawnSteam(2, fx, &p, &vel1, &vel2, k, &pts, 1.0f, 0, false, true);
        }
        if (alt) {
            SCarBody *pc = carB;
            if (carA->driverKind == 1)
                pc = carA;
            p = FxPlacePos(pc, &p);
        }
        SpawnImpactSparks(fx, &p, &vel1, &vel2, (const char *)&g_fxHitSparkRange, h, 1.0f, hit);
        d.v = _mm_sub_ps(vel1.v, vel2.v);
    }
    if (!(LengthSq(d) < 2.3283064e-10f)) {
        float sp = d.Length() * 0.05f;
        float amount = ClampF(sp * sp, 0.0f, 1.0f);
        d.Normalise();
        CRacer *racerA = carA->racer;
        if (racerA->progress.kind == RACERKIND_PLAYER) {
            float dot = carA->matrix->row[0].Dot(d);
            float side = ClampF(-dot, -1.0f, 1.0f);
            (void)side;
            FxHitRumble0(amount, racerA->progress.playerIndex);
        }
        CRacer *racerB = carB->racer;
        if (racerB->progress.kind == RACERKIND_PLAYER) {
            const CVec4 *axisB = &carB->matrix->row[0];
            float dot = axisB->Dot(-d);
            float side = ClampF(-dot, -1.0f, 1.0f);
            (void)side;
            FxHitRumble0(amount, racerB->progress.playerIndex);
        }
    }
}
// The two tuning sets of 0x184590 (B while the racer is crashing); each must be a helper of its own.
static __forceinline void FxHitRumbleB(float amount, int player)
{
    FxJolt(g_fxJoltModeB, player, amount * g_fxJoltScaleB, g_fxJoltTimeB, 0.0f, g_fxJoltFadeB, 1);
}
static __forceinline void FxHitRumbleA(float amount, int player)
{
    FxJolt(g_fxJoltModeA, player, amount * g_fxJoltScaleA, g_fxJoltTimeA, 0.0f, g_fxJoltFadeA, 1);
}
// FUNCTION: 0x00184590 ?FxHitEffects@@YGXPAUSCarBody@@PBUSFxHitSrc@@PAUCB3EffectsManager@@PAUSFxHitEnt@@@Z
// A racer's car hits traffic: debris by the strength of the hit (src->dist; none if the traffic car still drives), smoke if the
// racer is crashed, sparks, and a jolt for the controller of a local player.
void __stdcall FxHitEffects(SCarBody *car, const SFxHitSrc *src, CB3EffectsManager *fx, SFxHitEnt *e)
{
    CVec4 p;
    p = src->pos;
    CVec4 vel1;
    {
        vel1 = ((const CPlayerCar *)car)->VelocityAt(&p);   // must stay in a block of its own
    }
    {
    CVec4 vel2;
    vel2 = FxHitVelocity(e, &p);
    bool isPlayer = car->racer->progress.kind == RACERKIND_PLAYER;
    bool hit = car->crashed;
    float k;
    if (hit) {
        float dist = src->dist;
        if (!(dist <= krSteamMiddle)) {   // the test must stay in this form, as in 0x183EF0
            if (dist >= krSteamFar)
                k = krSteamRateFar;
            else
                k = (dist - krSteamMiddle) * 0.000810810830f;   // 0x3A548C98 at 0x3B1710 (0.000810811f is 0x3A548C9B)
        } else
            k = 0.0f;
    } else
        k = 0.0f;
    int n;
    if (e->kind == 3)
        n = 0;
    else {
        float dist = src->dist;
        if (dist <= krSteamNear)
            n = 0;
        else if (dist >= krSteamFar)
            n = 24;
        else
            n = (int)((dist - krSteamNear) * 0.00075129536f);  // 0x3A44F294 at 0x3B1714 (0.000751295f is 0x3A44F28E)
    }
    float h;
    if (e->kind == 3)
        h = p.y - ((SFxHitTraffic *)e->car)->m_posY;
    else
        h = (car->damage->groundDist + p.y) - car->def->m.row[3].y;
    if (n != 0 || k >= 1.0f) {
        SFxPoints pts;
        ReadFxPoints(car->def->light, &pts);
        if (n != 0)
            FxBodyPartBurst(fx, &p, &vel1, &g_vecUp, (float)n, h, &pts, hit, &vel2);
        if (k > 0.0f)
            FxSpawnSteam(2, fx, &p, &vel1, &vel2, k, &pts, 1.0f, 0, false, true);
    }
    if (isPlayer)
        p = FxPlacePos(car, &p);
    SpawnImpactSparks(fx, &p, &vel1, &vel2, (const char *)&g_fxHitSparkRange, h, 1.0f, hit);
    if (isPlayer) {
        CVec4 d;
        d.v = _mm_sub_ps(vel1.v, vel2.v);
        CRacer *racer = car->racer;
        if (!(LengthSq(d) < 2.3283064e-10f)) {
            float dot = car->matrix->row[0].Dot(d);
            float sp = d.Length() * 0.05f;
            float amount = ClampF(sp * sp, 0.0f, 1.0f);
            float side = ClampF(-dot, -1.0f, 1.0f);
            (void)side;
            if (racer->progress.crashing != 0)
                FxHitRumbleB(amount, racer->progress.playerIndex);
            else
                FxHitRumbleA(amount, racer->progress.playerIndex);
        }
    }
    }
}

// FUNCTION: 0x00184ad0
// The sparks when a racer's car hits something made of metal: a loose prop (kind 3, 5 or 6 of EPropSound) or a loose car part
// (8). Other kinds make none.
void __stdcall FxImpact(SCarBody *car, void *arg, const CPlayerCar *car2, const CVec4 *pos, int kind)
{
    bool isPlayer = car->racer->progress.kind == RACERKIND_PLAYER;
    bool flag;
    if (car->crashed || kind == 8)
        flag = true;
    else
        flag = false;
    CVec4 p;
    CVec4 vel1;
    p = *pos;
    vel1 = ((const CPlayerCar *)car)->VelocityAt(&p);
    __m128 vel2 = car2->VelocityAt(&p).v;
    FxImpactSpray(kind, car, arg, p, vel1, vel2, isPlayer, flag);
}

// The effects manager as 0x184BE0 reads it.
struct SFxBurnFx { char pad00[0x990]; char streak[0xC0]; char padA50[0x64558 - 0xA50]; CRandom rng; char pad64560[0x64578 - 0x64560]; float time; float step; };   // +0x990 = streaks[9]
typedef char CheckSize_SFxBurnFx[(offsetof(SFxBurnFx, rng) == 0x64558 && offsetof(SFxBurnFx, time) == 0x64578) ? 1 : -1];

// The generator step on the effect objects' own generators; the sum must be one expression.
static __forceinline unsigned SparkRngStep(CRandom *r)
{
    int a = r->a;
    int b = r->b;
    a = (a << 16) + (a >> 16) + b;
    b += a;
    r->a = a;
    r->b = b;
    return (unsigned)r->a;
}

// CStreak::AddSegment (0x35C00, src/render/streaks.cpp) as 0x184BE0 and 0x18AB50 expand it: same body, inlined.
static __forceinline bool StreakAddSegment(CStreak *streak, const CVec4 &pos, const CVec4 &colour, float segTime, float inner,
                                           float width, float u, float v, float alpha, bool force, bool second)
{
    CStreakList *list = second ? &streak->lists[1] : &streak->lists[0];
    CStreakSegment *seg = &list->segs[list->next];
    float *c0 = seg->colour;
    if (!force) {
        if (streak->time - seg->time < list->interval)
            return false;
    }
    CVec4 c;
    c.v = colour.v;
    seg->pos[0] = pos.x;
    seg->pos[1] = pos.y;
    seg->pos[2] = pos.z;
    seg->time = segTime;
    c0[0] = c.x;
    c0[1] = c.y;
    c0[2] = c.z;
    seg->alpha = alpha;
    seg->inner = width * 0.5f;
    seg->outer = inner + seg->inner;
    seg->u = u;
    seg->v = v;
    list->lastTime = segTime;
    if (!list->next)
        list->next = list->count;
    list->next--;
    return true;
}

// FUNCTION: 0x00184be0 ?DoBurningSparks@SFxCrashCarEx@@QAEXPAUCB3EffectsManager@@USFxPoints@@@Z
// What a wreck does after a ram, a kick or an explosion threw it (damage->ramKick holds the place and the time): 0.025 s later
// one burst of fire under that place (pending 4), then for 2 s, or 0.75 s if it is not a local player's, smoke from the whole
// floor of its box while it moves, less and less (pending 2; all in the second ring, which only a crashing player sees).
void SFxCrashCarEx::DoBurningSparks(CB3EffectsManager *fxArg, SFxPoints pts)
{
    SFxCrashCarEx *car = this;
    SFxBurnFx *fx = (SFxBurnFx *)fxArg;
    CVec4 vel;
    vel = car->vel;
    float age = fx->time - car->damage->ramKick[3];
    const CMatrix *m = car->matrix;
    if ((car->damage->pending & 4) && age > 0.025f) {
        float height = MinF(car->damage->groundDist, 1.0f);
        CVec4 p;
        p = *(const CVec4 *)car->damage->ramKick;
        float z = MaxF(0.0f, p.z + 0.25f);
        p.y = 0.0f;
        p.x = p.x * 0.5f;
        p.z = z;
        p = TransformPoint(*m, p);
        CVec4 up;
        up.v = m->row[1].v;
        float top = m->row[3].y - height;
        p.y = MinF(p.y, top);
        g_fxFireSys.SpawnFireBurst(&p, &up, &vel);
        car->damage->pending &= 0xFB;
    }
    if (car->driverKind == 1)
        age *= 0.5f;
    else
        age *= 1.3333334f;
    float life = 1.0f - age * age;
    if (life <= 0.0f) {
        car->damage->pending &= 0xFD;
        return;
    }
    float speed = vel.Length();
    float one = 1.0f;                           // must stay in both products below
    float n = fx->step * speed * life * (10.0f * one);
    ReadFxPoints(car->def->light, &pts);
    static float g_fxEmitFracA;                // 0x007547D0: fractional emit counts carried between frames
    static float g_fxEmitFracB;                 // 0x007547D4
    float nb = n * 0.0f + g_fxEmitFracB;
    float na = (n * one) + g_fxEmitFracA;
    int ib = (int)nb;
    int ia = (int)na;
    g_fxEmitFracB = nb - (float)ib;
    g_fxEmitFracA = na - (float)ia;
    int count = ia + ib;
    CStreak *streak = (CStreak *)fx->streak;
    if (count <= 0)
        return;
    SFxBodyBox box;                     // must be one struct
    box.max = car->boxMax;
    box.min = car->boxMin;
    // The z offset must come first, and the x offset must be built from a float of its own.
    CVec4 offsetZ = m->row[2] * box.min.z;
    float hx = box.min.x;
    CVec4 offsetX;
    offsetX.v = _mm_mul_ps(m->row[0].v, _mm_load1_ps(&hx));
    CVec4 center = Vec4Add(Vec4Add(m->row[3], offsetX), offsetZ);
    CVec4 r0, r2;
    r0 = m->row[0] * (box.max.x - box.min.x);
    r2 = m->row[2] * (box.max.z - box.min.z);
    center += Vec4Add(r0, r2) * 0.5f;
    r0 = r0 * life;
    r2 = r2 * life;
    SFxRandRange rangeX, rangeZ, rangeV;        // across the body box (x, z) and along the car's velocity
    FxSetRange(rangeX, r0 * -0.5f, r0 * 0.5f);
    FxSetRange(rangeZ, r2 * -0.5f, r2 * 0.5f);
    FxSetRange(rangeV, vel * krSparkSpreadLow, vel * 0.3f);
    SFxRandRange range;                         // (outward speed, spin, brightness range, brightness of the dark side)
    CVec4 hi, lo;
    hi.x = -1.2f;
    hi.y = 0.8f;
    hi.z = pts.b * 3.5f;
    hi.w = pts.a * 0.6f;
    lo.x = -0.8f;
    lo.y = -0.8f;
    lo.z = pts.b * 0.5f;
    lo.w = pts.a * 0.1f;
    FxSetRange(range, lo, hi);
    while (count != 0) {
        CVec4 r;
        r = RandVec4InRange(&fx->rng, &range);
        CVec4 dz;
        dz = rangeZ.scale * ((float)fx->rng.Int() * g_breakerRandScale);
        CVec4 offZ = Vec4Add(rangeZ.base, dz);
        CVec4 off = Vec4Add(FxRandInRange(rangeX, fx->rng), offZ);
        CVec4 pos = Vec4Add(center, off);
        float spread = r.x;
        CVec4 v2;
        v2.v = _mm_add_ps(_mm_mul_ps(off.v, _mm_load1_ps(&spread)), FxRandInRange(rangeV, fx->rng).v);
        float inner;
        if (r.z >= 1.0f) {              // the width must be clamped in r.z itself
            r.z = 1.0f;
            inner = 0.0f;
        } else {
            inner = r.w;
            if (r.z + inner > 1.0f)
                inner = 1.0f - r.z;
        }
        StreakAddSegment(streak, pos, v2, fx->time, inner, r.z, 1.0f, life, r.y, false, count > ib);
        count--;
    }
}

// ---- 0x185360 and 0x186030: the body of a racer's car, and of a crashed traffic car, touches the ground or a wall ----
// g_fxSurfaceKinds as a car body that touches the ground or a wall reads it.
struct SFxSurface
{
    char        pad00[4];
    float       smoke;                  // +0x04 how much light dust (steam kind 3) flies up
    float       dust;                   // +0x08 how much dirt (steam kind 4); where it is 0, rivals make the light dust too
    signed char kind;                   // +0x0C a third steam kind (0x1A = none)
    char        bodySparks;             // +0x0D the body strikes sparks (SpawnBodyScrapeSparks)
    bool        sparks;                // +0x0E a hard hit throws debris (FxBodyPartBurst)
    char        pad0F;
};
static inline const SFxSurface *FxSurface(int idx) { return (const SFxSurface *)&g_fxSurfaceKinds[idx]; }
// The surface byte of the car record (+0x190, SCarBody::contactSurface); must be read as an 8-bit bitfield here.
struct SFxCarSurfaceByte
{
    char           pad000[0x190];
    unsigned short kind : 8;            // +0x190
};
// One random number in [0, 1) from an object's own generator. Must be a macro, not an inline function.
#define FX_RAND(fx) ((float)(fx)->rng.Int() * g_breakerRandScale)

// Pad rumble state inside g_game.input (indexed by the racer's pad, gated by the pad table).
#define g_fxPadIndex IN_OBJECT(g_game, 0x7ba5, signed char (*)[])  // 0x004AED45
#define g_fxPadEnabled IN_OBJECT(g_game, 0x7ba9, bool (*)[])  // 0x004AED49
#define g_fxPadSmall IN_OBJECT(g_game, 0x7bc8, float (*)[])  // 0x004AED68
#define g_fxPadLargeTime IN_OBJECT(g_game, 0x7bd0, float (*)[])  // 0x004AED70
#define g_fxPadLargeLevel IN_OBJECT(g_game, 0x7bd8, float (*)[])  // 0x004AED78
#define g_fxPadLargeFade IN_OBJECT(g_game, 0x7be0, float (*)[])  // 0x004AED80
#define g_fxPadBlocked IN_OBJECT(g_game, 0x7be8, bool *)  // 0x004AED88
extern float g_rumbleCarVWorldCarVWorldJoltAmount00To10;            // 0x003C8484
extern float g_rumbleCarVWorldCarVWorldJoltTimeS;                   // 0x003C8488
extern int   g_rumbleCarVWorldCrashingCarVWorldJoltType0Samll1Large; // 0x003C848C
extern float g_rumbleCarVWorldCrashingCarVWorldJoltAmount00To10;    // 0x003C8490
extern float g_rumbleCarVWorldCrashingCarVWorldJoltTimeS;           // 0x003C8494
extern int   g_rumbleCarVWorldCarVWorldJoltType0Samll1Large;         // 0x004A1CC8
extern float g_rumbleCarVWorldCarVWorldFadeTimeS;                    // 0x004A1CCC
extern float g_rumbleCarVWorldCrashingCarVWorldFadeTimeS;            // 0x004A1CD0
// The racer of the car (car+0x13F4) as FxRacerEffects reads it.
struct SFxCarEffRacer { char pad00[0x18FA]; char m_crashing; char pad18fb[0x27D0 - 0x18FB]; int m_playerIndex; };
// The car-against-world jolt, one helper per tuning set (see FxHitRumbleB / FxHitRumbleA).
static __forceinline void FxCarWorldRumbleCrashing(float amount, int player)
{
    FxJolt(g_rumbleCarVWorldCrashingCarVWorldJoltType0Samll1Large, player,
           amount * g_rumbleCarVWorldCrashingCarVWorldJoltAmount00To10, g_rumbleCarVWorldCrashingCarVWorldJoltTimeS,
           0.0f, g_rumbleCarVWorldCrashingCarVWorldFadeTimeS, 1);
}
static __forceinline void FxCarWorldRumble(float amount, int player)
{
    FxJolt(g_rumbleCarVWorldCarVWorldJoltType0Samll1Large, player,
           amount * g_rumbleCarVWorldCarVWorldJoltAmount00To10, g_rumbleCarVWorldCarVWorldJoltTimeS,
           0.0f, g_rumbleCarVWorldCarVWorldFadeTimeS, 1);
}

// FUNCTION: 0x00185360 FxRacerEffects
// The body of a racer's car touches the ground or a wall in this frame (not the wheels: FxWheelEffect). player: a local player's
// car. The steps: a scrape mark, smoke and dust, grit, sparks, debris, the sound, the controller's jolt.
void __stdcall FxRacerEffects(CCollidingBody *carArg, CB3EffectsManager *fx, bool player)
{
    static float g_fxSkidStep = 1.0f;           // 0x0041A528 (.data): max distance between scrape marks
    static float g_fxRumbleRoll = 20.0f;        // 0x0041A524 m/s into the surface for the full jolt
    // ONLY-MATCHING: a copy of fx, for the frame time and the scrape manager below. With fx itself a load moves in the whole-program
    // link; the function compiled on its own matches either way.
    CB3EffectsManager *effects = fx;
    SCarBody *car = (SCarBody *)carArg;
    SFxTrailFx *tf = (SFxTrailFx *)fx;
    // The contact: A = place, U = normal, t = strength, h = height above the ground, vel = the car's velocity there; count = how
    // much debris the hit throws.
    CVec4 A;
    CVec4 U;
    A = car->contactPoint;
    U = car->contactNormal;
    float t = car->hitStrength;
    float h = A.y - car->def->m.row[3].y + car->damage->groundDist;
    const SFxSurface *surf = FxSurface(((SFxCarSurfaceByte *)car)->kind);
    CVec4 vel;
    vel = ((const CPlayerCar *)car)->VelocityAt(&A);
    float speed = vel.Length();
    bool flag = car->crashed;
    int count = 0;
    if (surf->sparks && ((SFxCarEffRacer *)car->racer)->m_crashing) {
        if (t <= krSteamNear)
            count = 0;
        else if (t >= 20000.0f)
            count = 24;
        else
            count = (int)((t - krSteamNear) * 0.00075129536f);
    }
    float sv = effects->m_frameTime * car->vel.w;
    SFxPoints pts;
    ReadFxPoints(car->def->light, &pts);
    // A scrape mark on the ground, if the last one is less than g_fxSkidStep away.
    {
        float r = FX_RAND(tf) * 0.25f + 0.125f;
        // The offset's and the up vector's w are never written (the game leaves the slot's old contents).
        CVec4 off;
        off.x = r;
        off.y = 0.0f;
        off.z = r;
        CVec4 P = Vec4Add(A, off);
        CVec4 upY;
        upY.x = 0.0f;
        upY.y = 1.0f;
        upY.z = 0.0f;
        float up = upY.Dot(U);
        if (speed > krSparkMinSpeed && up > krSparkUpright) {
            CVec4 *skid = (CVec4 *)car->scrapeEmitter;
            CVec4 d = Vec4Sub(P, *skid);
            if (g_fxSkidStep * g_fxSkidStep > d.Dot(d))
                FxScrapeAddPoint((CScrapeEmitter *)skid, (CScrapeMgr *)effects->scrapeMgr, P, U, 0, 0);
            *skid = P;
        }
    }
    // A crashed car that moves: smoke (local players), light dust, dirt, and the ground's own kind of particle.
#ifndef ESC546_X3
    if (sv > 0.005f && flag) {
        CVec4 V0;
        V0.x = 0.0f;
        V0.y = 0.1f;
        V0.z = 0.0f;
        CVec4 Q1;
        CVec4 Q2;
        Q1 = A;
        Q2 = A;
        float s;
        if (player) {
            // This arm and the dust arm must call rng.Float(); the smoke arm between them must use FX_RAND.
            Q2.x += (tf->rng.Float() - 0.5f) * 4.0f;
            Q2.z += (tf->rng.Float() - 0.5f) * 4.0f;
            V0.x = (tf->rng.Float() - 0.5f) * 20.0f;
            V0.z = (tf->rng.Float() - 0.5f) * 20.0f;
            s = MinF(1.0f, sv * krScrapeSpeedScale);
            float a = (tf->rng.Float() + 1.0f) * (s * 0.5f) * 0.5f;
            float w = MinF(a + a, 1.0f);
            float size = a * 0.25f;
            size += 0.75f;
            SpawnSparksAlongLine(2, fx, &Q2, &Q1, &V0, 0.3f, size * krScrapeSparkScale, (const CVec2 *)&pts,
                                 w, &car->damage->sparkCarry[0], 0, flag);
        } else {
            s = MinF(0.35f, sv * krScrapeSpeedScale);
        }
        if (player || surf->dust == 0.0f) {
            Q2.x += (FX_RAND(tf) - 0.5f) * 4.0f;
            Q2.z += (FX_RAND(tf) - 0.5f) * 4.0f;
            V0.x = (FX_RAND(tf) - 0.5f) * 20.0f;
            V0.z = (FX_RAND(tf) - 0.5f) * 20.0f;
            float m = MinF(1.0f, s * 7.0f + surf->smoke);
            float a = (FX_RAND(tf) + 1.0f) * m * 0.5f;
            float w = MinF(a + a, 1.0f);
            float size = a * 0.25f;
            size += 0.75f;
            SpawnSparksAlongLine(3, fx, &Q2, &Q1, &V0, 0.3f, size * krScrapeSparkScale, (const CVec2 *)&pts,
                                 w, &car->damage->sparkCarry[1], 0, flag);
        }
        if (surf->dust > 0.0f) {
            Q2.x += (tf->rng.Float() - 0.5f) * 4.0f;
            Q2.z += (tf->rng.Float() - 0.5f) * 4.0f;
            V0.x = (tf->rng.Float() - 0.5f) * 20.0f;
            V0.z = (tf->rng.Float() - 0.5f) * 20.0f;
            float m = MinF(1.0f, surf->dust * s);
            if (m > 0.05f) {
                float a = (tf->rng.Float() + 1.0f) * m * 0.5f;
                SpawnSparksAlongLine(4, fx, &Q2, &Q1, &V0, 0.3f, (a * 0.25f + 0.75f) * 5.0f, (const CVec2 *)&pts,
                                     a, &car->damage->sparkCarry[2], 0, flag);
            }
        }
        if (surf->kind != 0x1A)
            SpawnSparksAlongLine(surf->kind, fx, &Q2, &Q1, &V0, 0.3f, 5.0f, (const CVec2 *)&pts, 1.0f,
                                 &car->damage->sparkCarry[3], 0, flag);
    }
#endif
    // A hard hit in a crash: dark grit; then the sparks and the debris, and the sound.
    if (((SFxCarEffRacer *)car->racer)->m_crashing) {
        CVec4 V1;
        V1 = car->vel;
        CVec4 N = -U;
        if (0.707f > vel.Dot(N) && t > krSparkHotTime) {      // must be a literal, here and twice below
            CVec4 W = V1 * 0.75f;
            SpawnParticlesAlongLine(&W, 3, fx, &A, W, &V1, U, 200.0f, h);
        }
    }
    ((SFxHitCar *)car)->SpawnBodyScrapeSparks((int)fx, &g_fxBodySpeeds);   // 0x60E010
    if (count)
        FxBodyPartBurst(fx, &A, &vel, &U, (float)count, h, &pts, flag, &vel);
#ifndef ESC546_X1
    ((CCarEntity *)car)->PlayWorldContact(&g_trackAudio, t);
#endif
    if (!player)
        return;
    // The controller's jolt, above 20 mph, by how fast the car goes into the surface.
    if (car->vel.w * 2.2369363f > 20.0f) {
        SFxCarEffRacer *racer = (SFxCarEffRacer *)car->racer;
        // The side dot (up . the matrix's right row) and its clamp are computed and never used (0x185CF5..0x185DF3).
        float side = car->contactNormal.Dot(*(const CVec4 *)car->matrix);
        float k = MinF(fabsf(car->vel.Dot(car->contactNormal)) / g_fxRumbleRoll, 1.0f);
        k = ClampF(k * k, 0.0f, 1.0f);
        side = ClampF(-side, -1.0f, 1.0f);
        // CInput::Jolt once per tuning set (0x185E13 and 0x185F1A in the game).
        if (racer->m_crashing)
            FxCarWorldRumbleCrashing(k, racer->m_playerIndex);
        else
            FxCarWorldRumble(k, racer->m_playerIndex);
    }
}
static inline float FxDot3(const CVec4 &a, const CVec4 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
// One generator step as the effects inline it: a float in [0, 1).
static __forceinline float FxRand(CRandom *r) { return (float)(unsigned)r->Int() * g_breakerRandScale; }
// The same step with the rotate and the add in one expression; the later steps of 0x186030 must use this form.
static __forceinline float FxRandAt(CRandom &rng)
{
    rng.a = (rng.a << 16) + (rng.a >> 16) + rng.b;
    rng.b += rng.a;
    return (float)(unsigned)rng.a * g_breakerRandScale;
}

// FUNCTION: 0x00186030 ?FxSlidingCar@@YGXPAUCB3EffectsManager@@PAUCCollidingBody@@@Z
// FxRacerEffects for a crashed traffic car: smoke, then dirt or light dust by the ground, dark grit after a hard hit, sparks and
// the sound. The scrape mark is practically never laid: k is the distance of one frame, yet it is compared with 12 m/s (and V
// below is the way of one frame too), probably a mistake of the original.
void __stdcall FxSlidingCar(CB3EffectsManager *fxArg, CCollidingBody *carArg)
{
    SCarBody *car = (SCarBody *)carArg;
    SFxTrailFx *fx = (SFxTrailFx *)fxArg;
    // V, V0 and Q2 must be declared once and reused.
    CVec4 A;
    CVec4 V;
    SFxPoints pts;
    float h;
    CVec4 V0;
    float t;
    CVec4 Q2;
    CVec4 U;
    A = car->contactPoint;
    U = car->contactNormal;
    t = car->hitStrength;
    h = A.y - car->def->m.row[3].y + car->damage->groundDist;
    const SFxSurface *surf = FxSurface(((SFxCarSurfaceByte *)car)->kind);
    V = car->vel * fx->m_dt;
    float k = car->vel.w * fx->m_dt;
    ReadFxPoints(car->def->light, &pts);
    float r = FX_RAND(fx) * 0.25f;
    r += 0.125f;
    Q2.x = r;                           // Q2 must be set before V0, and its y last
    Q2.z = r;
    Q2.y = 0.0f;
    V0.x = 0.0f;
    V0.y = 1.0f;
    V0.z = 0.0f;
    float up = V0.Dot(U);
    if (k > krSparkMinSpeed && up > krSparkUpright) {
        CVec4 p;
        p.v = _mm_add_ps(A.v, Q2.v);
        FxScrapeAddPoint((CScrapeEmitter *)car->scrapeEmitter, (CScrapeMgr *)fxArg->scrapeMgr, p, U, 0, 0);
    }
    if (k > 0.005f) {
        CVec4 Q1;
        V0.y = 0.1f;
        V.y = 0.0f;
        Q1 = A;
        Q2 = A;
        Q2.x += (FX_RAND(fx) - 0.5f) * 4.0f;
        Q2.z += (FX_RAND(fx) - 0.5f) * 4.0f;
        V0.x = (FX_RAND(fx) - 0.5f) * 8.0f;
        V0.z = (FX_RAND(fx) - 0.5f) * 8.0f;
        float m = MinF(1.0f, k * 10.0f);
        float q = (FX_RAND(fx) + 1.0f) * (m * 0.5f) * 0.5f;
        float w = MinF(q + q, 1.0f);
        float size = q * 0.25f;
        size += 0.75f;
        SpawnSparksAlongLine(0, fxArg, &Q2, &Q1, &V0, 0.3f, size * 4.0f, (const CVec2 *)&pts,
                             w, &car->damage->sparkCarry[0], 0, 1);
        Q2.x += (FX_RAND(fx) - 0.5f) * 4.0f;
        Q2.z += (FxRandAt(fx->rng) - 0.5f) * 4.0f;
        float randX = FxRandAt(fx->rng);
        V0.x = (randX - 0.5f) * 8.0f;
        float randZ = FxRandAt(fx->rng);
        V0.z = (randZ - 0.5f) * 8.0f;
        float m2 = MinF(1.0f, surf->dust * m);
        if (m2 > 0.05f) {
            float r2 = FxRandAt(fx->rng);
            float q2 = (r2 + 1.0f) * m2 * 0.5f;
            SpawnSparksAlongLine(4, fxArg, &Q2, &Q1, &V0, 0.3f, (q2 * 0.25f + 0.75f) * 4.0f, (const CVec2 *)&pts,
                                 q2, &car->damage->sparkCarry[2], 0, 1);
        } else {
            float m3 = MinF(1.0f, m * 2.0f + surf->smoke);
            float r3 = FxRandAt(fx->rng);
            float q3 = (r3 + 1.0f) * m3 * 0.5f;
            float w3 = MinF(q3 + q3, 1.0f);
            float size3 = q3 * 0.25f;
            size3 += 0.75f;
            SpawnSparksAlongLine(3, fxArg, &Q2, &Q1, &V0, 0.3f, size3 * 4.0f, (const CVec2 *)&pts,
                                 w3, &car->damage->sparkCarry[1], 0, 1);
        }
    }
    V0 = car->vel;
    if (0.707f > V.Dot(-U) && t > krSparkHotTime) {
        CVec4 scaled = V0 * 0.75f;
        SpawnParticlesAlongLine(&scaled, 3, fxArg, &A, scaled, &V0, U, 150.0f, h);
    }
    ((SFxHitCar *)car)->SpawnBodyScrapeSparks((int)fxArg, &g_fxLowSparkSpeeds);
    g_trackAudio.PlayTrafficWorldHit((CCarEntity *)car);
}

struct SFxHitPose { CVec4 pos; CVec4 up; char pad20[0x40]; };   // the 0x60 bytes at car+0x160 (contactPoint/contactNormal are its first two rows)
typedef char CheckSize_SFxHitPose[sizeof(SFxHitPose) == 0x60 ? 1 : -1];


// FUNCTION: 0x001868a0 ?FxScrapeSparks@@YGXPAUCB3EffectsManager@@PAUSCarBody@@@Z
// A loose car part (`car`; not a wheel) touches the world: a scrape mark under it when the surface is within 30 degrees of level,
// and sparks. A piece of a truck's load (partKind 2) does nothing more unless it hits hard; then grit, debris, smoke and sparks.
void __stdcall FxScrapeSparks(CB3EffectsManager *fxArg, SCarBody *car)
{
    SFxTrailFx *fx = (SFxTrailFx *)fxArg;
    {
    CVec4 p;
    p = car->matrix->row[3];
    SFxHitPose pose = *(const SFxHitPose *)&car->contactPoint;
    p.y = pose.pos.y;
    CVec4 vertical;
    vertical.x = 0.0f; vertical.y = 1.0f; vertical.z = 0.0f;
    if (vertical.Dot(pose.up) > krSparkUpright) {
        float r = (float)fx->rng.Int() * g_breakerRandScale;
        static float g_fxScrapeSparkScale = 0.15f;      // 0x0041A520 (.data)
        float v = r * g_fxScrapeSparkScale;
        float halfScale = g_fxScrapeSparkScale * 0.5f;      // must be named
        v += halfScale;
        CVec4 off;
        off.x = v; off.y = 0.0f; off.z = v;
        CVec4 at = Vec4Add(p, off);
        FxScrapeAddPoint((CScrapeEmitter *)car->trailScrape, (CScrapeMgr *)fxArg->scrapeMgr, at, pose.up, 0, 0);
    }
    }   // this block must stay
    CVec4 pos;
    pos = car->contactPoint;
    CVec4 up;
    up = car->contactNormal;
    float heat = car->hitStrength;
    float speed = ((CPlayerCar *)car)->VelocityAt(&pos).Length();
    (void)speed;
    if (car->partKind == 2) {
        CVec4 vel2;
        vel2 = ((CPlayerCar *)car)->VelocityAt(&pos);
        CVec4 negUp = -up;
        if (0.707f > vel2.Dot(negUp) && heat > 1750.0f) {
            SFxPoints pts;
            float k = 0.75f;
            CVec4 scaled = vel2 * k;
            ReadFxPoints(car->trailOwner->def->light, &pts);
            SpawnParticlesAlongLine(&scaled, 3, fxArg, &pos, scaled, &vel2, up, 75.0f, 0.0f);
            SpawnParticlesAlongLine(&scaled, 1, fxArg, &pos, scaled, 0, up, 75.0f, 0.0f);
            FxSpawnSteam(2, fxArg, &pos, &scaled, &scaled, 8.0f, &pts, 1.0f, 0, false, false);
            ((SFxHitCar *)car)->SpawnBodyScrapeSparks((int)fxArg, &g_fxLowSparkSpeeds);
        }
        return;
    }
    ((SFxHitCar *)car)->SpawnBodyScrapeSparks((int)fxArg, &g_fxLowSparkSpeeds);
}

// HitSound must call PlayPropHit through this wrapper.
static __forceinline void HitSoundPlay(int type, const CVec4 *pos, float f)
{
    g_trackAudio.PlayPropHit(type, pos, 1, f);
}

// FUNCTION: 0x00186bb0
// A loose prop (this) hits the world: its sound (type: EPropSound), and sparks if it is made of metal.
void SFxHitCar::HitSound(CB3EffectsManager *fx, int type)
{
    CVec4 pos = matrix->row[3];
    HitSoundPlay(type, &pos, hitStrength);
    if (type == 3 || (type > 4 && type <= 6))
        SpawnBodyScrapeSparks((int)fx, &g_fxLowSparkSpeeds);
}

#ifdef B3_MVP
// CVec4::Length as a function, for src/camera/blendcamera.cpp; not in the game.
float Vec4LengthPlain(const CVec4 &v) { return v.Length(); }
#endif

// FUNCTION: 0x00186c20 FxTrailSparks
// The smoke that a part leaves behind for 1.5 s after it came off a car, thinner with the time and lit as that car is.
void FxTrailSparks(CB3EffectsManager *fx, SCarBody *car)
{
    if (car->trailTime <= 0.0f || car->trailTime >= krSmokeLifetime)
        return;
    {
        float k = 1.0f - car->trailTime * 0.6666667f;
        CVec4 vel;
        vel.v = car->vel.v;
        CVec4 scaled = vel * fx->m_frameTime;
        CVec4 oldPos = car->matrix->row[3];
        CVec4 newPos = oldPos;
        newPos.v = _mm_sub_ps(oldPos.v, scaled.v);
        SFxPoints uv;
        ReadFxPoints(car->trailOwner->def->light, &uv);
        SpawnSparksAlongLine(8, fx, &newPos, &oldPos, &vel, scaled.Length(), k * 0.25f + 0.75f, (const CVec2 *)&uv,
                             k * 0.5f, &car->trailCarry, 0, 1);
    }
}

// FUNCTION: 0x00186d50
// The trail of fire and smoke (steam kinds 20 to 22) that a wreck leaves for 5 s after damage->partTargetTime, less of it from
// 2.5 s on.
void __stdcall FxCrashSparks(SCarBody *car, CB3EffectsManager *fx, const CVec2 *uv)
{
    float t = fx->m_time - car->damage->partTargetTime;
    if (t >= 5.0f)
        return;
    float fade;
    if (2.5f > t)
        fade = 1.0f;
    else
    {
        float k = (t - 2.5f) * 0.4f;
        k = k * 0.9f;
        fade = 1.0f - k;
    }
    float dt = fx->m_frameTime;
    CVec4 oldPos;
    oldPos = car->def->m.row[3];
    CVec4 vel;
    vel = car->vel;
    CVec4 scaled = vel * dt;
    CVec4 newPos = Vec4Sub(oldPos, scaled);
    float length = car->vel.w * fx->m_frameTime;
    static int g_fxSparkKinds[3] = { 20, 21, 22 };      // 0x0041A514 (.data)
    static char g_fxSparkFlags[3];                      // 0x007547CC: the fraction each kind carries to the next frame
    for (int i = 0; i < 3; i++)
        SpawnSparksAlongLine(g_fxSparkKinds[i], fx, &newPos, &oldPos, &vel, length, fade, uv, fade,
                             &g_fxSparkFlags[i], 1, 1);
}

// FUNCTION: 0x00186e70 ?FxBurstRequest@@YGXPAUCB3EffectsManager@@PAUSFxBurstReq@@@Z
// The burst when a player takes a pickup of a crash event: 100 sparks at its place, in a colour by its kind (EPickupKind,
// world/eventdata.h), that fly along with the player's car.
void __stdcall FxBurstRequest(CB3EffectsManager *fx, SFxBurstReq *req)
{
    CVec4 pos = req->rec->pos;
    int k;
    CVec4 vel;
    vel.v = ((const SCarBody *)g_slotCars[req->slot].car)->vel.v;
    switch (req->rec->type) {
    case 0: case 3: case 5:
        k = 3;
        break;
    case 1: case 7:
        k = 2;
        break;
    case 2:
        k = 5;
        break;
    case 4:
        k = 1;
        break;
    case 6:
        k = 4;
        break;
    case 8:
        return;
    }
    // The speed clamp of SpawnSparkBurst; the game computes it and does not use it.
    float lenSq = LengthSq(vel);
    float speed;
    if (lenSq > 2500.0f)
        speed = 1.0f;
    else
        speed = Sqrt(lenSq) * 0.02f;
    CVec4 posHi, posLo;
    posHi.x = 0.5f; posHi.y = 0.5f; posHi.z = 0.5f;
    posLo.x = -0.5f; posLo.y = -0.5f; posLo.z = -0.5f;
    SFxRandRange rangeA;                    // the position jitter
    rangeA.base = posLo;
    rangeA.scale.v = _mm_sub_ps(posHi.v, posLo.v);
    CVec4 velHi, velLo;
    velHi.x = 10.0f; velHi.y = 15.0f; velHi.z = 10.0f;
    velLo.x = -10.0f; velLo.y = 0.0f; velLo.z = -10.0f;
    SFxRandRange rangeB;                    // the velocity jitter
    rangeB.base = velLo;
    rangeB.scale.v = _mm_sub_ps(velHi.v, velLo.v);
    CVec4 full = vel * 1.15f;
    CVec4 base = vel * 0.55f;
    SFxRandRange rangeV;                    // 0.55 to 1.15 of the car's velocity
    rangeV.base = base;
    rangeV.scale.v = _mm_sub_ps(full.v, base.v);
    CRandom *rng = &fx->m_rng;
    CTrailPool *set = &((CTrail *)fx->trails)[k].pools[0];
    int n = 100;
    do {
        CVec4 q;
        q.v = RandPointInRange(rng, &rangeA).v;
        CVec4 p;
        p.v = _mm_add_ps(pos.v, q.v);
        float r = FxRand(rng);
        CVec4 vb = Vec4Add(rangeV.base, rangeV.scale * r);
        CVec4 u;
        u.v = RandPointInRange(rng, &rangeB).v;
        CVec4 v;
        v.v = _mm_add_ps(u.v, vb.v);
        CTrailRing *list = &set->ring[set->current];
        float now = fx->m_time;
        int next = list->next;
        CTrailGroup *block = list->groups + next / 4;
        int index = next & 3;
        CTrailPoint *point = &block->points[index];
        list->next = next + 1;
        if (list->next == list->count)
            list->next = 0;
        set->current = (set->current + 1) & 3;
        point->pos.x = p.x; point->pos.y = p.y; point->pos.z = p.z; point->pos.w = p.y;
        point->vel.x = v.x; point->vel.y = v.y; point->vel.z = v.z; point->vel.w = v.y;
        block->time[index] = now;
        list->lastTime = now;
    } while (--n);
}

// FUNCTION: 0x001871e0 DrawBoostFlameGlow
// The glow of a car's boost flames; below an intensity of 0.01 nothing. The point and direction of each exhaust are
// moved with the two parts of the car they hang on (the rest of the weight on the identity) and placed with the car's
// matrix. Three glow sprites go into the glow pool of the flame's type, at 0.08/0.14/0.18 along the exhaust
// direction, with colours flame*0.5..1, 0.28..0.56, 0.14..0.28 picked by a local generator seeded from fx+0x64550.
// Do not rename the locals passed to TransformPoint / TransformDirection.
void CB3EffectsManager::DrawBoostFlameGlow(CRacer *racer)
{
    CBoostFlame fl;
    racer->progress.boostBar.GetFlame(&fl, racer->progress.strongFlame);
    if (0.01f >= fl.intensity)
        return;
    CVec4 C = fl.colour;
    CGlowPool *pool = (CGlowPool *)&lists[fl.type];
    CRandom rnd;
    int seed = m_frameSeed;
    rnd.b = seed;
    rnd.a = ~seed;
    const SCarFxPoint *list = racer->Definition().model->pointLists[CAR_POINTS_EXHAUST];
    unsigned char n = racer->Definition().model->pointCounts[CAR_POINTS_EXHAUST];
    CMatrix M;                          // must be copied row by row
    M.row[0].v = racer->Definition().m.row[0].v;
    M.row[1].v = racer->Definition().m.row[1].v;
    M.row[2].v = racer->Definition().m.row[2].v;
    M.row[3].v = racer->Definition().m.row[3].v;
    CMatrix Id;                         // the identity
    Id.row[0].v = g_vecX.v;
    Id.row[1].v = g_vecY.v;
    Id.row[2].v = g_vecZ.v;
    Id.row[3].v = g_vecOrigin.v;
    SFxRandRange range1;
    FxSetRange(range1, C * 0.5f, C);
    SFxRandRange range2;
    FxSetRange(range2, C * 0.28f, C * 0.56f);
    SFxRandRange range3;
    FxSetRange(range3, C * 0.14f, C * 0.28f);
    for (int i = 0; n; i++, n--) {
        float w1 = list[i].w1;
        float w2 = list[i].w2;
        float w0 = 1.0f - (w2 + w1);
        unsigned char b1 = list[i].b1;
        unsigned char b2 = list[i].b2;
        CMatrix R;
#define parts racer->Damage().partResult
        R.row[0] = Vec4Add(Vec4Add(parts[b1].row[0] * w1, parts[b2].row[0] * w2), Id.row[0] * w0);
        R.row[1] = Vec4Add(Vec4Add(parts[b1].row[1] * w1, parts[b2].row[1] * w2), Id.row[1] * w0);
        R.row[2] = Vec4Add(Vec4Add(parts[b1].row[2] * w1, parts[b2].row[2] * w2), Id.row[2] * w0);
        R.row[3] = Vec4Add(Vec4Add(parts[b1].row[3] * w1, parts[b2].row[3] * w2), Id.row[3] * w0);
#undef parts
        CVec4 Pl = TransformPoint(R, CVec4(list[i].pos.v));
        CVec4 Dl = TransformDirection(R, CVec4(list[i].dir.v));
        CVec4 Pw;                                   // must be declared, then assigned
        Pw = TransformPoint(M, Pl);
        CVec4 Dw;
        Dw = TransformDirection(M, Dl);
        CVec4 col1 = FxRandInRange(range1, rnd);
        CVec4 pos1 = Vec4Add(Pw, Dw * 0.08f);
        pool->Add(*(const RwV3d *)&pos1, col1, 800.0f, fl.intensity, fl.intensity * 0.5f);
        CVec4 col2 = FxRandInRange(range2, rnd);
        CVec4 pos2 = Vec4Add(Pw, Dw * 0.14f);
        pool->Add(*(const RwV3d *)&pos2, col2, 400.0f, fl.intensity * 0.5f, fl.intensity * 0.25f);
        CVec4 col3 = FxRandInRange(range3, rnd);
        CVec4 pos3 = Vec4Add(Pw, Dw * 0.18f);
        pool->Add(*(const RwV3d *)&pos3, col3, 200.0f, fl.intensity * 0.25f, fl.intensity * 0.125f);
    }
}
void __stdcall FxGlowStreak(const CVec4 *a, const CVec4 *b, SFxGlowOwner *owner, const RwV3d *pos, const CVec4 *vel, float size);

// FUNCTION: 0x001879e0
// A glow (FxGlowStreak) for every lamp in one of the model's lists (index: ECarPoints). `vel` is the colour, `a` the direction to
// the camera in the car's frame.
void __fastcall FxGlowStreaks(int, int index, SFxGlowOwner *owner, SCarDefinition *car, const CVec4 *vel, const CVec4 *a, float size)
{
    CVec4 dir;
    SCarDefinition *tmp2 = car;
    int count = tmp2->model->pointCounts[index];
    CVec4 local;
    SCarFxPoint *tmp1;
    SCarFxPoint *pt;
    {
        pt = tmp2->model->pointLists[index];
        if (count <= 0)
            return;
        while (count > 0) {
            tmp1 = pt;
            local = tmp1->pos;
            {
                CVec4 tmp3 = TransformPoint(car->m, local);
                {
                    CVec4 world = tmp3;
                    dir = pt->dir;
                    FxGlowStreak(a, &dir, owner, (const RwV3d *)& world, vel, size);
                }
            }
            count--, pt++;
        }
    }
}
void __stdcall FxGlowStreak(const CVec4 *a, const CVec4 *b, SFxGlowOwner *owner, const RwV3d *pos, const CVec4 *vel, float size);

// FUNCTION: 0x00187ac0
// Like FxGlowStreaks, but with one colour for the lamps at the rear of the car (z < 0: velBack) and one for the front.
void __fastcall FxGlowStreaksSided(int, int index, SFxGlowOwner *owner, SCarDefinition *car, const CVec4 *velFront, const CVec4 *velBack, const CVec4 *a, float size)
{
    SCarPartModel *model = car->model;
    int count = model->pointCounts[index];
    SCarFxPoint *pt = model->pointLists[index];
    if (count <= 0)
        return;
    for (; count > 0; count--, pt++) {
        CVec4 local;
        local = pt->pos;
        CVec4 world = TransformPoint(car->m, local);
        CVec4 p;
        p = pt->pos;
        if (p.z < 0.0f) {
            CVec4 dir;
            dir = pt->dir;
            FxGlowStreak(a, &dir, owner, (const RwV3d *)&world, velBack, size);
        } else {
            CVec4 dir;
            dir = pt->dir;
            FxGlowStreak(a, &dir, owner, (const RwV3d *)&world, velFront, size);
        }
    }
}

// FUNCTION: 0x00187be0
// The glow of one lamp at pos: brightest when the lamp's direction b points at the camera (a), none when it points away. `vel` is
// its colour.
void __stdcall FxGlowStreak(const CVec4 *a, const CVec4 *b, SFxGlowOwner *owner, const RwV3d *pos, const CVec4 *vel, float size)
{
    float d = b->Dot(*a);
    if (d > 0.0f) {
        CVec4 dir = *vel * d;
        owner->pool.Add(*pos, dir, 400.0f, size, 0.5f);
    }
}

// The colours of the lamps' glow (not velocities): A and B the front lamps, bright and less so, C brake, D rear, E indicator, F reversing.
// Must be vectors with a constructor, in the order of the addresses. Nothing reads the three g_unread vectors.
#include "core/vec4init.h"
extern CVec4F g_unread416160, g_unread416170, g_fxAxisY;
CVec4F g_unread416160(491.15646f, 721.33453f, 551.7273f, 301.12344f); // 0x00416160 (this and the next are in world/eventdata.cpp too)
CVec4F g_unread416170(8388608.0f, 8388608.0f, 8388608.0f, 8388608.0f); // 0x00416170
CVec4F g_fxAxisY(0.0f, 1.0f, 0.0f, 0.0f);           // 0x00416180
CVec4F g_fxHitShift(0.0f, 0.5f, 0.0f, 0.0f);             // 0x00416190
static CVec4F s_glowVelA(1.5f, 1.5f, 1.5f, 0.0f);        // 0x004161A0
static CVec4F s_glowVelB(1.0f, 1.0f, 1.0f, 0.0f);        // 0x004161B0
static CVec4F s_glowVelC(1.4f, 0.0f, 0.0f, 0.0f);        // 0x004161C0
static CVec4F s_glowVelD(1.1f, 0.0f, 0.0f, 0.0f);        // 0x004161D0
static CVec4F s_glowVelE(1.0f, 0.9f, 0.0f, 0.0f);        // 0x004161E0
static CVec4F s_glowVelF(0.9f, 0.9f, 0.9f, 0.0f);        // 0x004161F0

// FUNCTION: 0x00187c70 DrawCarLightGlow
// The glow of a car's lamps. It grows with the distance from the camera (m_anchor, taken into the car's frame); each bit of the
// car's lights selects a list of lamps, a colour and a size. With sidedIndicators the rear indicators glow red, not amber.
#pragma inline_depth(0)             // the game calls TransformPoint (0x13CA0) out of line
void DrawCarLightGlow(CB3EffectsManager *fx, SCarDefinition *car, unsigned char sidedIndicators)
{
    CMatrix m;
    for (int i = 0; i < 4; i++)
        m.row[i].v = car->m.row[i].v;
    NormaliseLook(&m);
    CVec4 a;
    a.v = TransformPoint(m, fx->m_anchor).v;
    float len = a.NormaliseLength();
    float size = len * 0.02f + 1.0f;
    SFxGlowOwner *owner = (SFxGlowOwner *)fx;
    if (car->lights & 2)
        FxGlowStreaks(0, CAR_POINTS_LAMPS_FRONT, owner, car, (const CVec4 *)&s_glowVelA, &a, size * 1.25f);
    else if (car->lights & 4)
        FxGlowStreaks(0, CAR_POINTS_LAMPS_FRONT, owner, car, (const CVec4 *)&s_glowVelB, &a, size);
    if (car->lights & 0x10)
        FxGlowStreaks(0, CAR_POINTS_LAMPS_BRAKE, owner, car, (const CVec4 *)&s_glowVelC, &a, size * 0.75f);
    else if (car->lights & 8)
        FxGlowStreaks(0, CAR_POINTS_LAMPS_REAR, owner, car, (const CVec4 *)&s_glowVelD, &a, size * 0.5f);
    if (car->lights & 0x20) {
        if (sidedIndicators)
            FxGlowStreaksSided(0, CAR_POINTS_LAMPS_SIDE_A, owner, car, (const CVec4 *)&s_glowVelE, (const CVec4 *)&s_glowVelD, &a, size * 0.5f);
        else
            FxGlowStreaks(0, CAR_POINTS_LAMPS_SIDE_A, owner, car, (const CVec4 *)&s_glowVelE, &a, size * 0.5f);
    }
    if (car->lights & 0x40) {
        if (sidedIndicators)
            FxGlowStreaksSided(0, CAR_POINTS_LAMPS_SIDE_B, owner, car, (const CVec4 *)&s_glowVelE, (const CVec4 *)&s_glowVelD, &a, size * 0.5f);
        else
            FxGlowStreaks(0, CAR_POINTS_LAMPS_SIDE_B, owner, car, (const CVec4 *)&s_glowVelE, &a, size * 0.5f);
    }
    if (car->lights & 0x80)
        FxGlowStreaks(0, CAR_POINTS_LAMPS_REVERSE, owner, car, (const CVec4 *)&s_glowVelF, &a, size * 0.5f);
}
#pragma inline_depth()

// A negation that is always expanded; one place in 0x187E40 must use it instead of a plain `-dir`.
static __forceinline CVec4 FxNegate(const CVec4 &v)
{
    return -v;
}
// How far a point lies along each of the six axis directions (fx+0x644D0). Must stay a function of
// its own, with plane 1 before plane 0 and without a loop.
static __forceinline void FxPlaneDots(float *d, const CVec4 &p, const CVec4 *planes)
{
    d[1] = p.Dot(planes[1]);
    d[0] = p.Dot(planes[0]);
    d[2] = p.Dot(planes[2]);
    d[3] = p.Dot(planes[3]);
    d[4] = p.Dot(planes[4]);
    d[5] = p.Dot(planes[5]);
}

// FUNCTION: 0x00187e40
// The sparks of a body (a car, a loose part or a metal prop) that scrapes along the world, if the ground is one that strikes
// sparks: more of them the faster it moves (tbl is an SFxSpeedRamp). The place of the contact picks the nearest face of its box;
// the sparks start along a line across that face through the contact, pulled 20% towards the middle and much shorter when the
// face does not lie flat on the surface.
void SFxHitCar::SpawnBodyScrapeSparks(int fxArg, const void *tblArg)
{
    SCarBody *car = this;
    CVec4 A, U, Pm;                    // must be copied through `.v`
    const SFxSurface *surf = FxSurface(((SFxCarSurfaceByte *)car)->kind);
    A.v = car->contactPoint.v;
    U.v = car->contactNormal.v;
#define FX_CARMAT (*(const CMatrix **)&car->matrix)   // must be read again at each use
    Pm.v = FX_CARMAT->row[3].v;
    CVec4 vel;
    vel.v = ((const CPlayerCar *)car)->VelocityAt(&A).v;
    float speed = vel.Length();
    bool flag = car->crashed;
    if (!surf->bodySparks)
        return;
    // tbl must be declared here, not at the top, and rate must be read before the test of tbl[0].
    char *f = (char *)fxArg;
    float rate = ((CB3EffectsManager *)f)->m_frameTime;
    const float *tbl = (const float *)tblArg;
    if (tbl[0] >= speed)
        return;
    float amt;
    if (speed >= tbl[1])                // rate must be multiplied in each arm
        amt = rate * tbl[3];
    else
        amt = rate * ((speed - tbl[0]) / (tbl[1] - tbl[0]) * (tbl[3] - tbl[2]) + tbl[2]);
    if (0.0f >= amt)
        return;
    int ct = (signed char)car->driverKind;
    float hh;
    if (ct > 0 && ct <= 3)
        hh = A.y - car->def->m.row[3].y + car->damage->groundDist;
    else
        hh = 0.0f;
    float best = 1000.0f;
    SFxBodyBox box;                     // must be one struct, with `face` set between its corners
    box.max.v = car->boxMax.v;
    int face = 0;
    box.min.v = car->boxMin.v;
    const CMatrix &inv = car->invMatrix;
    CVec4 L;
    L = TransformPoint(inv, A);         // must be assigned, not constructed
#define FX_PLANE(k) (*(const CVec4 *)&((SFxConstructView *)f)->dirs[k])   // must go through f at each use
    float D[6], E[6];
    FxPlaneDots(D, L, &FX_PLANE(0));
    E[1] = Abs(box.max.x);               // must be Abs, not fabsf
    E[0] = Abs(box.min.x);
    E[2] = Abs(box.max.y);
    E[3] = Abs(box.min.y);
    E[4] = Abs(box.max.z);
    E[5] = Abs(box.min.z);
    for (int i = 0; i < 6; i++) {
        if (D[i] > 0.0f) {
            float dd = Abs(D[i] - E[i]);
            if (best > dd) {
                face = i;
                best = dd;
            }
        }
    }
    CVec4 Ul;
    Ul = TransformDirection(inv, U);
    CVec4 np = -FX_PLANE(face);
#undef FX_PLANE
    float dn = Ul.Dot(np);
    CVec4 S1, S2;                       // the two ends of that line
    switch (face) {
    // Must stay six separate arms, each with its fixed coordinate in a local.
    case 0: {
        float x = box.min.x;
        S1.x = x; S1.y = L.y; S1.z = box.min.z;
        S2.x = x; S2.y = L.y; S2.z = box.max.z;
        break;
    }
    case 1: {
        float x = box.max.x;
        S1.x = x; S1.y = L.y; S1.z = box.min.z;
        S2.x = x; S2.y = L.y; S2.z = box.max.z;
        break;
    }
    case 2: {
        float y = box.max.y;
        S1.x = L.x; S1.y = y; S1.z = box.min.z;
        S2.x = L.x; S2.y = y; S2.z = box.max.z;
        break;
    }
    case 3: {
        float y = box.min.y;
        S1.x = L.x; S1.y = y; S1.z = box.min.z;
        S2.x = L.x; S2.y = y; S2.z = box.max.z;
        break;
    }
    case 4: {
        float z = box.max.z;
        S1.x = box.min.x; S1.y = L.y; S1.z = z;
        S2.x = box.max.x; S2.y = L.y; S2.z = z;
        break;
    }
    case 5: {
        float z = box.min.z;
        S1.x = box.min.x; S1.y = L.y; S1.z = z;
        S2.x = box.max.x; S2.y = L.y; S2.z = z;
        break;
    }
    }
    // The two ends must be changed in place.
    S1 = TransformPoint(*FX_CARMAT, S1);
    S2 = TransformPoint(*FX_CARMAT, S2);
#undef FX_CARMAT
    CVec4 dir;
    S1 += Vec4Sub(Pm, S1) * 0.2f;
    S2 += Vec4Sub(Pm, S2) * 0.2f;
    float k = dn * dn;
    k = k * k;
    dir.v = _mm_sub_ps(S2.v, S1.v);
    dir *= k;
    CVec4 start;
    if (dir.Dot(U) > 0.0f) {            // must be CVec4::Dot, not FxDot3
        start = S1;
    } else {
        start = S2;
        dir = FxNegate(dir);
    }
    if (car->driverKind == 1)
        start = FxPlacePos(car, &start);
    SpawnSparkBurst(&vel, (CB3EffectsManager *)f, &start, &dir, amt, hh, flag);
}

// FUNCTION: 0x00188600 SpawnImpactSparks
// The sparks of a hit between two things: their number from the faster of the two (tbl is an SFxSpeedRamp), times f.
void __stdcall SpawnImpactSparks(void *arg, const CVec4 *p, const CVec4 *vel1, CVec4 *vel2, const char *tbl, float h, float f, bool flag)
{
    const float *t = (const float *)tbl;
    float speed = Sqrt(MaxF(LengthSq(*vel1), LengthSq(*vel2)));
    float dt = ((CB3EffectsManager *)arg)->m_frameTime;
    float k;
    if (t[0] >= speed)
        k = 0.0f;
    else if (speed >= t[1])
        k = t[3] * dt;
    else
        k = ((speed - t[0]) / (t[1] - t[0]) * (t[3] - t[2]) + t[2]) * dt;
    FxSpawnImpact(flag, arg, p, vel1, vel2, &g_vecUp, k * f, h);
}

// FUNCTION: 0x00188720
// Starts the bluish white flash (0.8 s) at the head of the effects manager, a CScreenFade (world/environment.h), if none runs.
void ArmTimer(SFxTimer *t)
{
    if (t->state == 0) {
        t->value = 0.0f;
        t->state = 2;
        t->limit = 0.8f;
    }
}

extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00

// FUNCTION: 0x0018ab50?SpawnFireBurst@SFxFireSys@@QAEXPBUCVec4@@00@Z
// The burst of smoke under a wreck that was thrown up (DoBurningSparks): 16 particles of type 22 start in a flat ring around p
// and are drawn in towards it, some with a part of the wreck's velocity `vel`, within 0.06 s.
void SFxFireSys::SpawnFireBurst(const CVec4 *p, const CVec4 *up, const CVec4 *vel)
{
    float epoch = g_fxEpoch;            // 0x0060DF78; must be read first
    static SFxFlameTune s_tune =        // 0x0041A570 (.data)
        { 22, 16, 0.5f, 2.5f, 0.1f, 0.2f, 0.0f, 0.0f, 0.0f, 0.4f, -1.5f, 0.0f, 0.0f, 0.4f, 0.06f, 0.0f, 1.0f, true };
    const SFxFlameTune &t = s_tune;
    CVec4 hiA, loA;                     // w left unset: the game never writes it
    hiA.x = 0.5f; hiA.y = 0.5f; hiA.z = 0.5f;
    loA.x = -0.5f; loA.y = 0.005f; loA.z = -0.5f;
    SFxRandRange rangeA;                // box for the outward direction
    rangeA.base = loA;
    rangeA.scale.v = _mm_sub_ps(hiA.v, loA.v);
    CVec4 hiC, loC;
    hiC.x = t.dirHiXZ; hiC.y = t.dirY * t.dirHiXZ; hiC.z = t.dirHiXZ;
    loC.x = t.dirLoXZ; loC.y = t.dirLoXZ * t.dirY; loC.z = t.dirLoXZ;
    SFxRandRange rangeC;                // per-axis size of the direction
    rangeC.base = loC;
    rangeC.scale.v = _mm_sub_ps(hiC.v, loC.v);
    CVec4 hiD, loD;
    loD.w = epoch;                      // must be set before hiB/loB
    CVec4 hiB, loB;
    hiB.x = t.sideHalf; hiB.y = t.sideYHi; hiB.z = t.sideHalf;
    loB.x = -t.sideHalf; loB.y = t.sideYLo; loB.z = -t.sideHalf;
    SFxRandRange rangeB;                // small random push on the velocity
    rangeB.base = loB;
    rangeB.scale.v = _mm_sub_ps(hiB.v, loB.v);
    CRandom *rng = &m_rng;
    CStreak *streak = (CStreak *)g_effectsManager.streaks[t.streak];
    hiD.x = t.lifeXHi; hiD.y = t.lifeYHi; hiD.z = t.lifeZ; hiD.w = t.lifeSpan + epoch;
    loD.x = t.lifeXLo; loD.y = t.lifeYLo; loD.z = -t.lifeZ;
    SFxRandRange rangeD;                // (up weight, vel weight, spin, time)
    rangeD.base = loD;
    rangeD.scale.v = _mm_sub_ps(hiD.v, loD.v);
    int n = t.count;
    do {
        CVec4 w, q;
        w = RandVec4InRange(rng, &rangeD);
        q = RandPointInRange(rng, &rangeA);
        q.Normalise();
        float r = FxRand(rng);
        CVec4 s;
        s.v = _mm_add_ps(rangeC.base.v, (rangeC.scale * r).v);
        CVec4 d;
        d.v = _mm_mul_ps(q.v, s.v);
        CONV_EXPOSE(d);
        CVec4 u;
        u = RandPointInRange(rng, &rangeB);
        // The three factors must be copied out first.
        float outWeight = t.outScale, upWeight = w.x, velWeight = w.y;
        CVec4 v;
        v.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(u.v, _mm_mul_ps(d.v, _mm_load1_ps(&outWeight))),
                                    _mm_mul_ps(up->v, _mm_load1_ps(&upWeight))),
                         _mm_mul_ps(vel->v, _mm_load1_ps(&velWeight)));
        d.v = _mm_add_ps(d.v, p->v);
        StreakAddSegment(streak, d, v, w.w, t.segInner, t.segWidth, 1.0f, 1.0f, w.z, true, t.second);
    } while (--n);
}

#ifdef B3_WHOLE_PROGRAM
// Not in the game: takes the addresses of 0x181780, 0x184BE0 and 0x1871E0, so that the compiler keeps the normal
// calling convention for them, as the game has it.
void LinkOnly_FxMemberPins(void (SFxCrashCarEx::**fire)(CB3EffectsManager *, float),
                           void (SFxCrashCarEx::**sub)(CB3EffectsManager *, SFxPoints),
                           void (CB3EffectsManager::**exhaust)(CRacer *))
{
    *fire = &SFxCrashCarEx::DoVehicleFire;
    *sub = &SFxCrashCarEx::DoBurningSparks;
    *exhaust = &CB3EffectsManager::DrawBoostFlameGlow;
}
#endif

// ==== data this file owns ====
int g_trailMemorySize = 0x1AC00;                         // 0x003F7314 (nothing reads it)
int g_trailMemoryUsed = -1;                              // 0x003F7318
int g_fxMemOff[10] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }; // 0x003F731C
CRandom g_trailRng;                                      // 0x0045D1A0
SFxParticle g_fxListParticles[270];                      // 0x0045D4C0
CB3EffectsManager g_effectsManager;                      // 0x005A9A00
// ==== end of data ====
