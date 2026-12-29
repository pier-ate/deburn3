// The effects of driving and crashing (CB3EffectsManager): when a car, a prop or a loose part makes sparks, smoke, steam, fire,
// flying glass, skid and scrape marks, the sounds of those hits, and the glow of the cars' lamps. The particles themselves are
// kept and drawn elsewhere: render/streaks.cpp (smoke, fire, glass, debris), render/lensflare.cpp (flying sparks; it also draws
// all of a view's particles in one pass), render/skids.h and the glow pools. See include/fx/effectsmanager.h.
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
const float krCrashSparkFactor     = 7.0f;
const float krWheelSparkShareLow  = 0.25f;
const float krFxHalf              = 0.5f;
const float krLargestSpark        = 50.0f;
const float krFxMinusOne          = -1.0f;
const float krGlassConeSpread     = 8.0f;
const float krGlassConeRise       = 8.0f;
const float krDebrisMinStrength           = 700.0f;
const float krFullEffectStrength            = 20000.0f;
const float krFxValue95           = 9.5f;
extern const float g_k3A35C4      = 24.0f;               // 0x003A35C4 (the copy all code reads)
#define krFxValue24 g_k3A35C4
const float krWheelPointShare     = 0.8f;
const float krScrapeSparkScale    = 5.0f;
const float krFxHalfB             = 0.5f;
const float krWheelPointBottomShare      = 0.9f;
const float krFxValue8            = 8.0f;
const float krWheelPointFar       = 0.9f;
const float krSmokeMinStrength         = 1500.0f;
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
const float krWheelPointTopShare       = 0.1f;
const float krSparkUpright        = 0.866f;
const float krSparkMinSpeed       = 12.0f;
const float krGritMinStrength        = 3500.0f;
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
#include "fx/effectsmanager.h"

// The file's own constants, in the game's order. Do not rename the computed ones: their names decide their order in memory.
SFxGlassKind g_fxGlassCone[4] = { { 0, krGlassConeSpread, krGlassConeRise }, { 1, 16.0f, 18.0f }, { 2, 3.0f, 20.0f }, { 3, 8.0f, 20.0f } };  // 0x0060DFE0
SFxSpeedRamp g_fxBodySpeeds = { krBodySparkMinSpeed, krBodySparkMaxSpeed, krBodySparkMinRate, krBodySparkMaxRate };  // 0x0060E010
SFxSpeedRamp g_fxHitSparkRange = { krHitSparkMinSpeed, krHitSparkMaxSpeed, krHitSparkMinRate, krHitSparkMaxRate };  // 0x0060DFC0
SFxSpeedRamp g_fxLowSparkSpeeds = { krLowSparkMinSpeed, krLowSparkMaxSpeed, krLowSparkMinRate, krLowSparkMaxRate };  // 0x0060DFD0

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants481(float r) { return r * krFxHalf + r * krFxMinusOne + r * krFxValue95 + r * krFxValue24 + r * krFxHalfB + r * krFxValue8 + r * krFxValue20000 + r * krFxValue133 + r * krFxValue171 + r * krFxHalfC + r * krFxThreeQuarters + r * krFxValue08A + r * krFxValue08B + r * krFxHalfD + r * krFxHalfE + r * krFxHalfF + r * krFxValue08C + r * krFxFull + r * krFxNone + r * krSparkAlongLimit; }
// The kinds of smoke, steam, dust, fire and flying bits (g_fxParticleKinds), in the order of EParticle. The first number is the type of
// particle.
extern const SFxParticleKind kFxParticleKinds[26] = {                      // 0x003A3648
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
#pragma comment(linker, "/alternatename:?g_fxParticleKinds@@3PAUSFxParticleKind@@A=?kFxParticleKinds@@3QBUSFxParticleKind@@B")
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
#include "fx/effectsmanager.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"
#include "core/conv.h"
#include "core/assign.h"                // AssignRef
#include "core/rdataconst.h"
#include "audio/trackaudio.h"
#include "vehicle/playercar.h"
#include "traffic/trafficcar.h"         // CB3TrafficVehicle
#include "vehicle/looseobjects.h"       // CCollidingBody
#include "vehicle/entitytable.h"        // SLOTTYPE_
#include "world/eventmarkers.h"         // PICKUP_
#include "audio/soundmgr.h"
#include "audio/sound3d.h"              // g_slotCars
#include "game/racers.h"
#include "race/playerflow.h"
#include "core/matrix.h"
#include "game/b3game.h"
#include "core/maths.h"
#include "world/entitymgr.h"
#include "ai/airoad.h"
#include "render/viewrender.h"
#include "render/trails.h"
#include <stddef.h>
#include "frontend/fefade.h"
inline void *operator new(size_t, void *p, int) throw() { return p; }
inline void operator delete(void *, void *, int) throw() {}
#include "render/scrapes.h"
#include "vehicle/surfacetypes.h"
#include "fx/fxtypes.h"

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
    if (k == SLOTTYPE_TRAFFIC) {
        float speed = ((CB3TrafficVehicle *)e->car)->m_speed;
        vel = e->dir->v20 * speed;
    } else if (k == SLOTTYPE_PLAYER_CAR || k == SLOTTYPE_AI_CAR || k == SLOTTYPE_NETWORK_CAR || k == SLOTTYPE_WRECK
               || k == SLOTTYPE_LOOSE_PROP || k == SLOTTYPE_PART) {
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
CVec4 FxPlacePos(CVehicle *car, const CVec4 *pos)
{
    if (g_playerFlows[car->m_playerRacer->progress.playerIndex].m_flags & 0x20) {
        CVec4 local;
        local = TransformPoint(car->m_invMatrix, *pos);
        if (local.z > 0.0f) {
            float s = -1.0f;
            CVec4 r;
            r.v = _mm_add_ps(pos->v, (car->m_matrix->row[2] * s).v);
            return r;
        }
    }
    return *pos;
}

extern int g_fxMemOff[10];              // 0x003F731C..0x003F7340 (-1 until first use)
#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0 (hud/hudwidget.h)

static __forceinline CVec4 FxEnvColour() { return g_environment.m_lightColour; }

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
    g_trailMemoryUsed = 0;
    AllocTrailMemory();
    int *cap = &skidMgr.free.max;               // must be written through a pointer
    *cap = SKID_MAX_SKIDS;
    skidMgr.free.items = skidMgr.freeItems;
    g_trailRng.b = 0x02B9D6F8;
    g_trailRng.a = (int)0xFD462907;
    skidMgr.m_prepareStage = -1;
    skidMgr.buffer = 0;
    ScrapeMgr()->CScrapeMgr::CScrapeMgr();
    int n = g_fxListNext;
    m_flash.m_mode = 0;
    m_flash.m_time = 0.0f;
    m_flash.m_duration = 0.0f;
    for (int k = 0; k < 3; k++)
        FxAllocList(lists[k], n, g_fxListInfo[k].count);
    g_fxListNext = n;
    for (int i = 0; i < 4; i++) {
        pools[i].particles = &g_fxShapeParticles[g_fxPoolStarts[i]];
        pools[i].maxParticles = g_fxPoolSizes[i];
        pools[i].CreateShape(i);
    }
    for (int i = 0; i < 24; i++)
        particleTypes[i].Init(i);
    for (int i = 0; i < 4; i++) {
        CSparkPool &s = sparks[i];
        s.config = &g_fxSparkDefs[i];
        const float *a = g_fxSparkDefs[i].colA;
        FxSetColour(&s.colourA.x, a[0] * 255.0f, a[1] * 255.0f, a[2] * 255.0f, a[3] * 255.0f);
        FxSetColour(&s.colourB.x, s.config->colB[0] * 255.0f, s.config->colB[1] * 255.0f, s.config->colB[2] * 255.0f,
                    s.config->colB[3] * 255.0f);
        s.count = s.config->count;
        s.blendMode = s.config->blendMode;
        *(float *)&s.pointSize = s.config->size * 1.75f;
        *(int *)&s.fadeDistance = *(const int *)&s.config->fadeDistance;    // the float's bits, copied through a register
    }
    for (int i = 0; i < 6; i++)
        sparkTypes[i].Init(i);
    FxSetDir(m_axes[0], -1.0f, 0.0f, 0.0f);
    FxSetDir(m_axes[1], 1.0f, 0.0f, 0.0f);
    FxSetDir(m_axes[2], 0.0f, 1.0f, 0.0f);
    FxSetDir(m_axes[3], 0.0f, -1.0f, 0.0f);
    FxSetDir(m_axes[4], 0.0f, 0.0f, 1.0f);
    FxSetDir(m_axes[5], 0.0f, 0.0f, -1.0f);
    g_trailMemoryUsed = -1;
}

// HAND-ASM: the largest of three (one asm block, `maxss` twice), as cg1/math/intersection.cpp's MaxF3.
static __forceinline float FxMaxF3(float first, float second, float third)
{
#if defined(_M_IX86)
    float largest;
    __asm movss xmm0, first
    __asm maxss xmm0, second
    __asm maxss xmm0, third
    __asm movss largest, xmm0
    return largest;
#else
    float larger = first > second ? first : second;
    return larger > third ? larger : third;
#endif
}

// FUNCTION: 0x0017ee00 PrepareEffectsManager
// CB3EffectsManager::Init, before a race: empties every pool and list, takes the tint of the particles from the colour of the
// environment's light (paler, its largest part 1), looks up the textures and seeds the random numbers.
// Must stay: which fields are written through a named pointer and which are not, and the order of the statements.
bool __stdcall PrepareEffectsManager(CB3EffectsManager *fx)
{
    CB3EffectsManager *mgr = fx;        // both copies must stay
    CB3EffectsManager *effects = mgr;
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
    effects->m_time = 0.0f;
    effects->m_frameCount = 0;
    // The tint: each part of the light's colour is mixed with the sum of all three, then all are scaled until the largest is 1.
    float red = FxEnvColour().x;
    float green = FxEnvColour().y;
    float blue = FxEnvColour().z;
    float sum = blue + green + red;
    if (sum <= 0.001f) {
        effects->m_ambient.x = 0.0f;
        effects->m_ambient.y = 0.0f;
        effects->m_ambient.z = 0.0f;
        effects->m_ambient.w = 1.0f;
    } else {
        float paleRed = (red + sum) * krQuarter;
        float paleGreen = (green + sum) * 0.25f;
        float paleBlue = (blue + sum) * 0.25f;
        float largest = FxMaxF3(paleRed, paleGreen, paleBlue);
        CVec4 *tint = &effects->m_ambient;
        tint->z = paleBlue;
        float inv = 1.0f / largest;
        tint->y = paleGreen;
        tint->x = paleRed;
        tint->w = 1.0f;
        effects->m_ambient *= inv;
        effects->m_ambient.w = 1.0f;
    }
    // The glow lists.
    for (int listIndex = 0; listIndex < 3; listIndex++) {
        SFxList &list = effects->lists[listIndex];
        for (int i = 0; i < list.end; i++)
            list.items[i].m_time = 0.0f;
        list.start = 0;
        effects->m_listTextures[listIndex] = g_hudTextures->Find(g_fxListInfo[listIndex].texture);
    }
    // The solid debris. A time of -9999 marks a particle that is long over, here and below.
    for (int poolIndex = 0; poolIndex < 4; poolIndex++) {
        CShapeParticlePool &pool = effects->pools[poolIndex];
        for (unsigned i = 0; i < (unsigned)pool.maxParticles; i++) {
            pool.particles[i].startTime = -9999.0f;
            pool.particles[i].endTime = -9999.0f;
        }
        pool.next = 0;
    }
    // The types of smoke, fire, dust and glass, each with two rings.
    for (int n = 0; n < 24; n++) {
        CParticleType &type = effects->particleTypes[n];
        type.texture = g_hudTextures->Find(type.def->name);
        for (unsigned i = 0; i < (unsigned)type.lists[0].count; i++)
            type.lists[0].segs[i].time = -9999.0f;
        type.lists[0].next = type.lists[0].count - 1;
        type.lists[0].m_10 = 1.0f;
        int *lifeBits = (int *)&type.lists[0].life;     // the life is copied as an int
        *lifeBits = *(int *)&type.fF4;
        float *lastTime = &type.lists[0].lastTime;
        *lastTime = -9999.0f;
        for (unsigned i = 0; i < (unsigned)type.lists[1].count; i++)
            type.lists[1].segs[i].time = -9999.0f;
        type.lists[1].next = type.lists[1].count - 1;
        float *unread = &type.lists[1].m_10;            // set to 1, but nothing reads it
        *unread = 1.0f;
        type.lists[1].lastTime = -9999.0f;
        *(int *)&type.lists[1].life = *(int *)&type.fF4;
        type.time = 0.0f;
    }
    // The small sparks, in blocks of four.
    for (int poolIndex = 0; poolIndex < 4; poolIndex++) {
        CSparkPool &pool = effects->sparks[poolIndex];
        pool.texture = g_hudTextures->Find(pool.config->name);
        for (int block = 0; block < kMaxSparks / 4; block++) {
            pool.blocks[block].startTime[0] = -9999.0f;
            pool.blocks[block].startTime[1] = -9999.0f;
            pool.blocks[block].startTime[2] = -9999.0f;
            pool.blocks[block].startTime[3] = -9999.0f;
        }
        pool.next = 0;
    }
    // The flying sparks, and the camera history of both views that they are drawn with.
    float now = g_worldTime;
    for (int i = 0; i < 2; i++)
        for (int j = 0; j < 18; j++)
            g_trailCamHist[i][j].time = now;
    for (int n = 0; n < 6; n++) {
        CTrailSparkType &type = effects->sparkTypes[n];
        type.texture = g_hudTextures->Find(type.def->texture);
        type.pools[0].Clear();
        type.pools[1].Clear();
    }
    mgr->skidMgr.Init();
    mgr->ScrapeMgr()->Init();
    effects->m_rng.b = 0x02B9D6F8;      // b must be set first
    effects->m_rng.a = (int)0xFD462907;
    AssignRef(g_fxRng.a, (int)0xFD462907);  // must stay AssignRef
    g_fxRng.b = 0x02B9D6F8;
    return true;
}

// FUNCTION: 0x0017f290
// CB3EffectsManager::EndUpdate: keeps the frame time and its inverse, counts the frame, lets the wind that moves the smoke swing
// (two sines, 27.07 and 21.05 degrees per second) and updates the skid and scrape marks.
void CB3EffectsManager::EndUpdate()
{
    m_frameTime = g_frameTime;
    m_invFrameTime = 1.0f / m_frameTime;
    float a = m_time * 21.0526314f;
    m_frameCount++;
    a = a * kDegToRad;
    float windZ = Sin(a);
    float c = m_time * 27.0676689f;
    c = c * kDegToRad;
    m_windX = Sin(c);
    m_windZ = windZ;
    skidMgr.Update();
    ScrapeMgr()->Update();
}
extern float g_breakerRandScale;        // 0x0054F46C (fx/fxtypes.h)

// ---- 0x17F360: per-frame update of the car fires' sparks and of the wind on the 24 types of particle ----
void __stdcall UpdateSparks(SSparkParticle *sparks, float dt);          // 0x18AF90 (firesparks.cpp)

// A car body's box (CVehicle::m_boxMax and m_boxMin): max is the largest corner, min the smallest.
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
    CB3EffectsManager *w = this;        // must stay
    UpdateSparks(g_fxFireSys.m_sparks, w->m_frameTime);
    w->m_time = g_worldTime;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 8; j++) {
            CParticleType &s = w->particleTypes[i * 8 + j]; // s.def must be read at each use
            s.time = w->m_time;
            CVec4 old;
            old = s.accel;
            float windX = w->m_windX;
            old.x = s.def->f48 * windX;
            float windZ = w->m_windZ;
            old.z = s.def->f48 * windZ;
            FxSetXYZ(&s.accel, old.x, old.y, old.z);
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
    // g_graphicsManager+0x64 is CGraphicsManager::m_coronaPassOn (render/graphicsmgr.h): the pass with the effects is wanted.
    if (*((bool *)&g_graphicsManager + 0x64)) {
        BeginShapeParticleDraw();
        for (int i = 0; i < 4; i++)
            DrawShapePool(&pools[i], m_time);
        EndShapeParticleDraw();
        skidMgr.Render();
        if ((&g_player1Crashing)[view * 0x27E0])
            ScrapeMgr()->Render();
    }
}

// FUNCTION: 0x0017fb10 FxWreckedCarSmoke
// Smoke, not sparks: what a racer's car that is almost wrecked trails while it still drives. A local player's car smokes from
// both sides of the front and the middle of the rear of its box, low down, any other from its model's steam points.
// (sic) It passes SpawnSmokeAlongLine the present place as the start of the way and the last frame's as its end.
void __stdcall FxWreckedCarSmoke(CB3EffectsManager *fxArg, CVehicle *carArg)
{
    // Must have no CONV_STACK on the parameters.
    CB3EffectsManager *fx = fxArg;
    const CVehicle *car = carArg;       // ONLY-MATCHING: with the parameter itself two loads of the third point change places
    const CRacer *racer = car->m_racer;
    if (racer->progress.crashing)
        return;
    unsigned char state = car->m_driverKind;
    int kind = (state != DRIVERKIND_LOCAL) + 0x12;     // PARTICLE_ALMOST_WRECKED_LOCAL or PARTICLE_ALMOST_WRECKED; must be the number here
    CVec2 uv(0.0f, krHalfFrame);
    const SCarDefinition *def = car->m_def;
    CMatrix m;
    m = def->m;
    CVec4 pos, dir, pt, old, step;      // must be shared by both arms
    if (state == DRIVERKIND_LOCAL) {
        const SCarPartModel *block = def->model;    // `racer` and `block` must stay named
        const float *e = &block->boxMax.x;         // the body's box: e[0..2] its largest corner, e[4..6] its smallest (m_boxMin)
        dir = car->Velocity();
        if (dir.Length() < 0.01f)
            dir = m.row[2];
        step = dir * fx->m_frameTime;
        float length = step.Length();
        {
            float front = e[2], top = e[1], bottom = e[5], otherSide = e[0];
            pt.x = otherSide * 0.0f + e[4];
            pt.y = bottom * krWheelPointBottomShare + top * krWheelPointTopShare;
            pt.z = front * krWheelPointShare;
        }
        pos = TransformPoint(m, pt);
        old = Vec4Sub(pos, step);
        SpawnSmokeAlongLine(kind, fxArg, &pos, &old, &dir, length, 1.0f, &uv, 1.0f, fx->m_smokeCarry, 0, 0);
        {
            float front = e[2], bottom = e[5], top = e[1], otherSide = e[4];
            pt.x = otherSide * 0.0f + e[0];
            pt.y = bottom * krWheelPointBottomShare + top * krWheelPointTopShare;
            pt.z = front * krWheelPointShare;
        }
        pos = TransformPoint(m, pt);
        old = Vec4Sub(pos, step);
        SpawnSmokeAlongLine(kind, fxArg, &pos, &old, &dir, length, 1.0f, &uv, 1.0f, fx->m_smokeCarry, 0, 0);
        {
            float rear = e[6], bottom = e[5], top = e[1], minusSide = e[4];
            pt.x = (minusSide + e[0]) * 0.5f;
            pt.y = bottom * 0.8f;       // must stay two statements
            pt.y += top * 0.2f;
            pt.z = rear * krWheelPointFar;
        }
        pos = TransformPoint(m, pt);
        old = Vec4Sub(pos, step);
        SpawnSmokeAlongLine(kind, fxArg, &pos, &old, &dir, length, 1.0f, &uv, 1.0f, fx->m_smokeCarry, 0, 0);
    } else {
        // car->def must be read again here, not taken from `def`.
        const SCarPartModel *b = (*(const SCarDefinition *const MATCH_VOLATILE *)&car->m_def)->model;
        const SCarFxPoint *p = b->pointLists[CAR_POINTS_STEAM];
        unsigned char count = b->pointCounts[CAR_POINTS_STEAM];
        while (count--) {               // the loop must keep this form
            pos = TransformPoint(m, CVec4(p->pos.v));
            dir = car->Velocity();
            step = dir;
            step *= fx->m_frameTime;
            old = Vec4Sub(pos, step);
            SpawnSmokeAlongLine(kind, fxArg, &pos, &old, &dir, step.Length(), 1.0f, &uv, 0.75f, &fx->m_smokeCarry[count], 0, 0);
            p++;
        }
    }
}

// FUNCTION: 0x0017fff0 SpawnWreckedSparkTrail
// Sparks, not smoke: what the rear of a local player's almost wrecked car strikes from the road above 20 mph, more of them the
// faster it drives. They start in a row across the lower rear edge of the car and take most of its velocity along.
void __stdcall SpawnWreckedSparkTrail(CB3EffectsManager *fxArg, CVehicle *car)
{
    CB3EffectsManager *fx = fxArg;
    if (DRIVERKIND_LOCAL == car->m_driverKind) {
        if (car->m_racer->progress.crashing)
            return;
        // Must be constants of the function (as in five more functions of this file: 0x3B03E4-0x3B0408).
        static const float kSparkMinSpeed = 8.938889f;      // 0x003B0408 krLowSparkMaxSpeed's value, 20 mph
        static const float kSparkMaxSpeed = 62.572224f;     // 0x003B0404 140 mph
        static const float kSparkMaxRate = 210.0f;          // 0x003B0400
        float speed = car->m_speed;
        if (kSparkMinSpeed > speed)
            return;
        // Sparks per second: 120 at 20 mph, 210 from 140 mph.
        float rateOrRear;                       // first the rate, then the z of the rear edge: must be one variable
        if (kSparkMaxSpeed > speed)
            rateOrRear = (speed - kSparkMinSpeed) * 1.6780609f + 120.0f;
        else
            rateOrRear = kSparkMaxRate;
        CMatrix m;
        float number = fx->m_frameTime * rateOrRear;
        // The row: over the middle 80 % of the car's width, half a wheel size below the rear edge of its box.
        CVec4 place;
        m = car->m_def->m;
        const CVec4 *box = &car->m_def->model->boxMax;    // [0] the largest corner, [1] the smallest
        rateOrRear = box[1].z * kPoint95;
        float bottom = box[1].y;
        place.x = box[1].x;
        place.y = bottom;
        place.z = rateOrRear;
        place = TransformPoint(m, place);
        CVec4 step = m.row[0] * (box[0].x - box[1].x);
        place.v = _mm_add_ps(place.v, (step * kJustBelowTenth).v);
        step *= kPoint8;
        place.y -= car->m_def->model->wheelScale * 0.5f;
        float height = car->m_damage->groundDist + m.row[3].y - place.y;
        CVec4 vel;
        vel = car->Velocity();
        int count = (int)number;
        if (count <= 0)
            return;
        step *= kUnity / number;
        place += step * fx->m_rng.Float();
        // Each flies up and a little to any side, and keeps 0.8 to 0.99 of the car's velocity.
        do {
            CVec4 sparkVel;
            unsigned r1 = fx->m_rng.Int();
            unsigned r2 = fx->m_rng.Int();
            sparkVel.x = (float)fx->m_rng.Int() * g_breakerRandScale - 0.5f;
            sparkVel.y = speed * 0.025f + ((float)r2 * g_breakerRandScale + 1.5f);
            sparkVel.z = (float)r1 * g_breakerRandScale;
            sparkVel.z -= 0.5f;                 // must stay a statement of its own
            float share = (float)fx->m_rng.Int() * g_breakerRandScale;
            float scaled = share * 0.19f;       // likewise, with the product in a local
            share = scaled + kPoint8;
            sparkVel.v = _mm_add_ps(sparkVel.v, (vel * share).v);
            CTrailSparkType *trail = fx->sparkTypes;
            trail->AddSpark(place, sparkVel, height, fx->m_time, false);
            place.v = _mm_add_ps(place.v, step.v);
            height = step.y + height;
        } while (--count);
    }
}

// FUNCTION: 0x001803c0 ?UpdateEffects@CVehicle@@
// The effects of a racer's car, once a frame: its wheels', then those of a crashed car or the exhaust of a driving one, and the
// smoke and sparks of a car that is almost wrecked. While the car is drawn at another place (atReplayPlace), the skid marks and
// the smoke of its wheels are moved there too.
void CVehicle::UpdateEffects(CB3EffectsManager *fx)
{
    bool wreck = (bool &)m_crashed;     // the char itself would be tested for 0 first
    SCarDamage *dmg = m_damage;
    const CMatrix *toReplayPlace = 0;
    SFxLighting pts;
    ReadFxPoints(m_def->light, &pts);
    char player;
    if (m_driverKind == DRIVERKIND_LOCAL)
        player = (unsigned char)m_playerRacer->progress.playerIndex;
    else
        player = -1;
    int flip = fx->m_frameCount & 1;
    CMatrix m;
    if (m_racer->progress.atReplayPlace) {
        m = m_invMatrix * m_racer->progress.ReplayMatrix();
        toReplayPlace = &m;
    }
    for (int i = 0; i < m_numWheels; i++) {
        int wheel = i ^ flip;
        if (dmg->wheelState[wheel] != 3)        // 3: the wheel is gone
            FxWheelEffect(fx, this, wheel, toReplayPlace, &pts, wreck, player);
    }
    if (wreck)
        FxUpdatePoints(fx, this, &pts);
    else
        SpawnExhaustSmoke(m_racer, fx, &pts);
    // carHealth < 0.1f (0x3A69C4); must be the intrinsic compare, not a plain `<`.
    if (_mm_comigt_ss(_mm_set_ss(kTenth), _mm_set_ss(m_racer->progress.carHealth))) {
        FxWreckedCarSmoke(fx, this);
        SpawnWreckedSparkTrail(fx, this);
    }
}

// FUNCTION: 0x00180520 FxCrashUpdate
// The effects of a crashed traffic car, once a frame: those of each wheel it still has (state 3: gone), in turn from the left
// and from the right, those of the wreck, and the sound that goes on while it crashes.
void FxCrashUpdate(CB3EffectsManager *fx, CVehicle *car)
{
    SCarDamage *dmg = car->m_damage;
    SFxLighting pts;
    ReadFxPoints(car->m_def->light, &pts);
    int flip = fx->m_frameCount & 1;
    int i = 0;
    while (i < car->m_numWheels) {
        int wheel = i ^ flip;
        if (dmg->wheelState[wheel] != 3)
            FxWheelEffect(fx, car, wheel, 0, &pts, 1, -1);
        i++;
    }
    FxUpdatePoints(fx, car, &pts);
    KeepWreckNoise(&g_soundMgr.m_pad47A0[256], car);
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

// FUNCTION: 0x00180650 ?ReadFxPoints@@YAXPBMPAUSFxLighting@@@Z
// How bright particles near a car are, from the light at the car (src).
inline void ReadFxPoints(const float *src, SFxLighting *out)
{
    // Tuning values; must be statics of this function.
    static float g_fxPtsOffA = 0.0f;            // 0x007547DC
    static float g_fxPtsScaleA = 1.0f;          // 0x0041A558
    static float g_fxPtsOffB = 0.1f;            // 0x0041A554
    static float g_fxPtsScaleD = 1.0f;          // 0x0041A550
    static float g_fxPtsScaleC = 1.0f;          // 0x0041A54C
    static float g_fxPtsScaleB = 1.0f;          // 0x0041A548
    // The first two coefficients of the light (BuildIrradianceMatrix): the same from all sides, and what comes from above.
    float allRound = src[0] * 2.0f;
    float fromAbove = src[1] * 2.0f;
    float darker = MinF(fromAbove, allRound);
    float allRoundPart = ClampF((allRound - g_fxPtsOffA) * g_fxPtsScaleA, 0.0f, 1.0f);
    float fromAbovePart = ClampF((fromAbove - g_fxPtsOffB) * g_fxPtsScaleD, 0.0f, 1.0f);
    float sumSquared = (allRoundPart + fromAbovePart) * (allRoundPart + fromAbovePart);
    float level;
    if (fromAbovePart > allRoundPart)
        level = allRoundPart + sumSquared;
    else
        level = fromAbovePart + sumSquared;
    float lightRange = ClampF(g_fxPtsScaleB * level, 0.0f, 1.0f);
    out->lightRange = lightRange;
    out->darkLight = ClampF(g_fxPtsScaleC * darker, 0.0f, 1.0f - lightRange);
}

// FUNCTION: 0x001807c0 ?FxWheelEffect@@YGXPAUCB3EffectsManager@@PAUCVehicle@@HPBUCMatrix@@PAUSFxLighting@@_NC@Z
// The effects of one wheel, of any car: a skid mark (in dirt and snow always, else when the wheel's mode asks for it; none for
// the front wheels of a player who looks from the front of the car), then how much tyre smoke, dust and dirt it throws up, which
// fades in and out with the kind of ground, and those particles along the way the wheel went this frame.
// Must stay as they are: `active` read twice, `t0` in two statements, spin and radius in locals before their product.
void __stdcall FxWheelEffect(CB3EffectsManager *fxArg, CVehicle *car, int wheelIdx, const CMatrix *mat, SFxLighting *pts, bool crashed, signed char player)
{
    CB3EffectsManager *fx = fxArg;
    CWheelRec *w = car->m_wheels + wheelIdx;
    CVec4 lift;
    lift.x = 0.0f;
    lift.y = krWheelLift;
    lift.z = 0.0f;
    float scale = 0.0f;
    bool localPlayer = car->m_driverKind == DRIVERKIND_LOCAL;
    bool doAdd = (bool &)w->m_onGround;
    bool active = (bool &)w->m_onGround;
    int kind = w->m_surface & 0xFF;
    const SFxSurfaceKind *sk = &g_fxSurfaceKinds[kind];
    // The mark: in dirt and snow always one of their own, else while the wheel slips, skids or drifts. One that spins at
    // the start leaves none, only smoke; one that drifts gives no smoke.
    if (doAdd) {
        if (!localPlayer || (g_playerFlows[player].m_flags & 0x20) == 0 || (wheelIdx != 0 && wheelIdx != 1)) {
            if (kind == SURFACE_ROAD_DIRT || kind == SURFACE_OFFLINE_DIRT) {
                FxSkidAddPoint((CSkidTrail *)w->m_skidTrail, &fxArg->skidMgr, SKIDKIND_DIRT, w->m_contactPoint, w->m_contactNormal, mat);
                doAdd = false;
            } else if (kind == SURFACE_ROAD_SNOW) {
                FxSkidAddPoint((CSkidTrail *)w->m_skidTrail, &fxArg->skidMgr, SKIDKIND_SNOW, w->m_contactPoint, w->m_contactNormal, mat);
                doAdd = false;
            }
        } else {
            doAdd = false;
        }
    }
    if (w->m_onGround) {
        switch (w->m_skidState) {
        case WHEEL_SPINS:
            doAdd = false;
        case WHEEL_SLIPS: case WHEEL_SKIDS: case WHEEL_WRECKED: case WHEEL_REPLAY:
            scale = 1.0f;
        case WHEEL_DRIFTS:
            if (doAdd)
                FxSkidAddPoint((CSkidTrail *)w->m_skidTrail, &fxArg->skidMgr, SKIDKIND_ROAD, w->m_contactPoint, w->m_contactNormal, mat);
        }
    }
    // How much smoke, dust and dirt this ground gives; only the rear wheels throw up its fourth kind.
    int kindIdx = PARTICLE_NONE;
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
    FxFadeByte(&w->m_smoke, t0, fx->m_frameTime);
    FxFadeByte(&w->m_dust, t1, fx->m_frameTime);
    FxFadeByte(&w->m_dirt, t2, fx->m_frameTime);
    if (kindIdx == PARTICLE_NONE && !(w->m_smoke | w->m_dust | w->m_dirt))
        return;
    // The way the wheel went this frame; over 100 m the car was put elsewhere, which counts as standing still.
    CVec4 way;
    way = Vec4Sub(w->m_pos, w->m_lastPos);
    CVec4 vel = way * fx->m_invFrameTime;
    float len = way.Length();
    if (len > 100.0f) {
        way.x = 0.0f; way.y = 0.0f; way.z = 0.0f;
        vel.x = 0.0f; vel.y = 0.0f; vel.z = 0.0f;
        len = 0.0f;
    }
    // A rear wheel throws the particles backwards. When that moves them further than the wheel went, there are up to twice as many.
    float more = 1.0f;
    if ((unsigned)wheelIdx >= 2) {
        float spin = w->m_spinRate, radius = w->m_radius;
        float treadSpeed = spin * radius;
        const CVec4 *forward = &car->m_def->m.row[2];
        CVec4 push;
        push = (*forward * treadSpeed) * krWheelPush;
        vel = Vec4Sub(vel, push);
        if (w->m_skidState == WHEEL_SPINS) {
            way = (vel * (0.0f - fx->m_frameTime)) * 0.2f;
            len = fx->m_frameTime * treadSpeed * 0.2f;
        }
        float particleWay = vel.Length();
        particleWay *= fx->m_frameTime;
        if (len < particleWay) {
            if (particleWay > len * krSparkLengthLimit)
                more = 2.0f;
            else
                more = particleWay / len;
        }
    }
    if (0.001f > len)
        return;
    // The line from last frame's place to this frame's, a little above the ground.
    CVec4 from, to;
    to = Vec4Add(w->m_contactPoint, lift);
    from = Vec4Sub(to, way);
    if (mat) {
        from = TransformPoint(*mat, from);
        to = TransformPoint(*mat, to);
    }
    const CVec2 *uv = (const CVec2 *)pts;
    if (w->m_smoke) {
        float level = (float)w->m_smoke * 0.003921569f;
        SpawnSmokeAlongLine(PARTICLE_TYRE_SMOKE, fxArg, &from, &to, &vel, len, (level * krWheelSparkShareLow + krWheelSparkShareHigh) * more, uv,
                             MinF(level * 2.0f, 1.0f), &w->m_fxFrac0, crashed && localPlayer, crashed);
        if (localPlayer)
            SpawnSmokeAlongLine(PARTICLE_TYRE_SMOKE_NEAR, fxArg, &from, &to, &vel, len, 1.0f, uv, MinF(level * 2.0f, 1.0f), &w->m_fxFrac0, 1, 0);
    }
    if (w->m_dust) {
        float level = (float)w->m_dust * 0.003921569f;
        SpawnSmokeAlongLine(PARTICLE_DUST, fxArg, &from, &to, &vel, len, (level * krWheelSparkShareLow + krWheelSparkShareHigh) * more, uv,
                             MinF(level * 2.0f, 1.0f), &w->m_fxFrac1, 0, crashed);
    }
    if (w->m_dirt) {
        float level = (float)w->m_dirt * 0.003921569f;
        SpawnSmokeAlongLine(PARTICLE_DIRT, fxArg, &from, &to, &vel, len, (level * krWheelSparkShareLow + krWheelSparkShareHigh) * more, uv,
                             MinF(level * 2.0f, 1.0f), &w->m_fxFrac2, 0, crashed);
    }
    if (kindIdx != PARTICLE_NONE)
        SpawnSmokeAlongLine(kindIdx, fxArg, &from, &to, &vel, len, more, uv, 1.0f, &w->m_fxFrac3, 0, crashed);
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
void __stdcall SpawnExhaustSmoke(CRacer *racer, CB3EffectsManager *fx, SFxLighting *pts)
{
    CONV_STACK_ASM(fx); CONV_STACK_ASM(pts);    // must stay
    static const float kExhaustMaxSpeed = 9.0f;                // 0x003B03FC a speed (must be the function's own, like the next one)
    static const float kIdlePuffRate = 14.1f;               // 0x003B03F8 puffs per second of an engine at rest
    if (racer->Definition().speed >= kExhaustMaxSpeed || racer->Damage().engineRpm >= 9999)
        return;
    CMatrix m;
    m = racer->Definition().m;
    float dt = fx->m_frameTime;
    float revs = (float)racer->Damage().engineRpm * 0.00010001f;    // 0 to 1
    float scale = revs * 1.1f + 0.15f;
    float revsLeft = 1.0f - revs;
    float thinness = 1.0f - (1.0f - racer->Definition().speed * 0.11111111f) * revsLeft;
    float intensity = 1.0f - thinness * thinness;
    const SCarPartModel *b = racer->Definition().model;
    const SCarFxPoint *pt = b->pointLists[CAR_POINTS_EXHAUST];
    float number = (revs * 11.0f + kIdlePuffRate) * dt;
    unsigned char count = b->pointCounts[CAR_POINTS_EXHAUST];
    static unsigned char s_phase;               // 0x007547D9: the part of a puff carried over to the next call
    for (; count; count--, pt++) {
        CVec4 pos = FxTransformPointExpand(m, CVec4(pt->pos.v));
        CVec4 vel = FxTransformDirectionExpand(m, CVec4(pt->dir.v)) * scale;
        FxSpawnSteam(PARTICLE_EXHAUST, fx, &pos, &vel, &vel, number, pts, intensity, &s_phase, 0, 0);
    }
}

// FxDoVehicleGlass must call FxSpawnGlass through this wrapper.
static __forceinline void FxSpawnGlassCall(int kind, unsigned char *carry, CB3EffectsManager *fx, const CVec4 *pos,
                                           const CVec4 *axis, const CVec4 *vel, float number, const SFxLighting *lighting,
                                           float intensity, bool force, bool secondRing)
{
    FxSpawnGlass(kind, carry, fx, pos, axis, vel, number, lighting, intensity, force, secondRing);
}

// FUNCTION: 0x00181130 ?FxDoVehicleGlass@@YGXPAUCB3EffectsManager@@PAUCVehicle@@PBUSFxLighting@@@Z
// All glass of a crashed car breaks at once: flat pieces and small bright bits from the model's glass points (the windows), then
// orange pieces from the indicator lamps of its two sides. The number of points shares out a fixed amount.
void __stdcall FxDoVehicleGlass(CB3EffectsManager *fx, CVehicle *car, const SFxLighting *pts)
{
    SFxLighting none;
    none.darkLight = 0.0f;
    none.lightRange = 1.0f;
    CVec4 carVel;
    carVel = car->Velocity();
    const SCarDefinition *def = car->m_def;
    CMatrix m;
    m.row[0].v = def->m.row[0].v;
    m.row[1].v = def->m.row[1].v;
    m.row[2].v = def->m.row[2].v;
    m.row[3].v = car->m_def->m.row[3].v;      // must read car->def again
    unsigned char count = car->m_def->model->pointCounts[CAR_POINTS_GLASS];
    if (count) {
        float inv = 1.0f / (float)count;
        float pieces = MinF(inv * 180.0f, krLargestSpark);      // how many flat pieces and small bits each point gives
        static const float kGlassBits = 125.0f;         // 0x003B03F4 (must be the function's own)
        float bits = MinF(inv * kGlassBits, 40.0f);
        const SCarFxPoint *pt = car->m_def->model->pointLists[CAR_POINTS_GLASS];
        do {
            CVec4 pos = TransformPoint(m, CVec4(pt->pos.v));
            CVec4 axis = TransformDirection(m, CVec4(pt->dir.v));
            float height = car->m_damage->groundDist;
            float base = car->m_def->m.row[3].y;
            FxSpawnGlassCall(PARTICLE_GLASS, 0, fx, &pos, &axis, &carVel, pieces, &none, 1.0f, 1, 1);
            SpawnBits(&axis, BITS_GLASS, fx, &pos, carVel * 1.75f, 0, carVel * 1.75f, bits, (pos.y + height) - base);
            pt++;
        } while (--count);
    }
    unsigned char c0 = car->m_def->model->pointCounts[CAR_POINTS_LAMPS_SIDE_A];
    unsigned char c1 = car->m_def->model->pointCounts[CAR_POINTS_LAMPS_SIDE_B];
    unsigned char total = c1 + c0;
    if (total) {
        float inv = 1.0f / (float)total;    // must be named: the game divides, then multiplies
        float pieces = MinF(inv * 100.0f, 25.0f);
        const SCarFxPoint *pt = car->m_def->model->pointLists[CAR_POINTS_LAMPS_SIDE_A];
        bool second = false;
        for (;;) {
            for (; c0; c0--, pt++) {
                CVec4 pos;
                pos = TransformPoint(m, CVec4(pt->pos.v));
                CVec4 axis = TransformDirection(m, CVec4(pt->dir.v));
                FxSpawnGlassCall(PARTICLE_INDICATOR_GLASS, 0, fx, &pos, &axis, &carVel, pieces, pts, 1.0f, 1, 1);
            }
            if (second)
                break;
            second = true;
            pt = car->m_def->model->pointLists[CAR_POINTS_LAMPS_SIDE_B];
            c0 = c1;
        }
    }
}

// FUNCTION: 0x00181610 ?DoVehicleSteam@CVehicle@@
// Steam from every steam point of the wreck that the crash has opened (the lower four bits of pointMask).
void CVehicle::DoVehicleSteam(CB3EffectsManager *fx, float intensity, const SFxLighting *lighting)
{
    const SCarDefinition *sd = m_def;
    CMatrix m;                          // must be copied row by row from `m_def`, not from `sd`
    m.row[0].v = m_def->m.row[0].v;
    m.row[1].v = m_def->m.row[1].v;
    m.row[2].v = m_def->m.row[2].v;
    m.row[3].v = m_def->m.row[3].v;
    static const float kSteamRate = 9.87f;              // 0x003B03F0 (must be the function's own)
    float number = fx->m_frameTime * kSteamRate;
    const SCarPartModel *model = sd->model;
    const SCarFxPoint *pt = model->pointLists[CAR_POINTS_STEAM];
    unsigned char count = model->pointCounts[CAR_POINTS_STEAM];
    unsigned char mask = m_damage->pointMask;
    unsigned char bit = 1;
    static unsigned char s_phase;               // 0x007547D8, as in 0x180EE0
    for (; count; count--, pt++, bit <<= 1) {
        if (mask & bit) {
            CVec4 p;
            p = pt->pos;
            CVec4 pos = TransformPoint(m, p);
            FxSpawnSteam(PARTICLE_STEAM, fx, &pos, &g_carVecZero, &g_carVecZero, number, lighting, intensity, &s_phase, 0, 1);
        }
    }
}

// FUNCTION: 0x00181780 ?DoVehicleFire@CVehicle@@
// Flames under every fire point of the wreck that burns (the upper four bits of pointMask). They stand on the ground, so there
// are none while the car is 1.8 m or more above it (kFireMaxHeight is that height).
void CVehicle::DoVehicleFire(CB3EffectsManager *fx, float intensity)
{
    static const float kFireMaxHeight = 1.8f;                // 0x003B03EC (must be the function's own)
    const SCarDamage *dmg = m_damage;
    float height = dmg->groundDist;
    if (height >= kFireMaxHeight)
        return;
    CMatrix m;
    m = m_def->m;
    const SCarPartModel *model = m_def->model;
    float groundY = m.row[3].y - height;
    const SCarFxPoint *pt = model->pointLists[CAR_POINTS_FIRE];
    unsigned char mask = dmg->pointMask;
    unsigned char count = model->pointCounts[CAR_POINTS_FIRE];
    unsigned char bit = 0x10;
    for (; count; count--, bit += bit, pt++) {      // must be `bit += bit`, not a shift
        if (mask & bit) {
            CVec4 p;
            p = pt->pos;
            CVec4 pos = FxTransformPointExpand(m, p);
            pos.y = groundY;
            g_fxFireSys.Spawn(&pos, intensity, fx->m_frameTime);
        }
    }
}

// FUNCTION: 0x00181900 FxUpdatePoints
// The effects of one wreck: steam, thicker the slower it moves (below 14 m/s), and fire (below 8 m/s) from its open points, then
// what its damage still has pending (EDamageEffect).
void __stdcall FxUpdatePoints(CB3EffectsManager *fx, CVehicle *car, SFxLighting *pts)
{
    unsigned char bits = car->m_damage->pointMask;
    if (bits) {
        if (bits & 0x0F) {
            float slowness = 14.0f - car->m_def->speed;
            if (slowness > 0.01f) {
                slowness = slowness * (1.0f / 14.0f);
                float speedShare = 1.0f - slowness;
                car->DoVehicleSteam(fx, 1.0f - speedShare * speedShare, pts);
            }
        }
        if (bits & 0xF0) {
            if (8.0f > car->m_def->speed)
                car->DoVehicleFire(fx, 1.0f);
        }
    }
    unsigned char flags = car->m_damage->pending;
    if (flags) {
        if (flags & (DAMAGEFX_RAM_SMOKE | DAMAGEFX_RAM_FIRE))
            car->DoRamSmoke(fx, *pts);
        if (flags & DAMAGEFX_EXPLOSION) {
            SFxCarRows rows;
            rows.a = car->m_boxMax;
            rows.b = car->m_boxMin;
            CVec4 v;
            v = car->Velocity();
            v.y = 0.0f;
            rows.StartExplosionFire(&g_fxFireSys, car->m_matrix, &v);
            car->m_damage->pending &= ~DAMAGEFX_EXPLOSION;
        }
        if (flags & DAMAGEFX_BURNT)
            FxBurntCarSmoke(car, fx, (const CVec2 *)pts);
        if (flags & DAMAGEFX_GLASS) {
            car->m_damage->pending &= ~DAMAGEFX_GLASS;
            FxDoVehicleGlass(fx, car, pts);
            g_trackAudio.PlayGlassSideOrWindscreen((CCarEntity *)car);
        }
    }
}


// ---- 0x181A80 SpawnSmokeAlongLine ----
// FUNCTION: 0x00181a80 SpawnSmokeAlongLine
// Lays smoke, dust or fire (not sparks) along the way that something went this frame, from `from` (the start of the frame) to
// `to`. Their number comes from the length of the way, `more` and the kind's density, a little random, at most 8 in each ring;
// *carry carries the rest over to the next frame. `opacity` scales their opacity. With `secondRing` a share of them goes to the
// second ring, which only a crashing player sees; `force` puts them in even when the oldest particle still lives.
// Must stay: one block per range, vectors declared first and assigned later, products in named locals.
void __stdcall SpawnSmokeAlongLine(int kind, CB3EffectsManager *fxArg, const CVec4 *from, const CVec4 *to,
                                    const CVec4 *vel, float length, float more, const CVec2 *uv,
                                    float opacity, char *carry, bool force, bool secondRing)
{
    // Must have no CONV_STACK on the parameters.
    const SFxParticleKind *def = &g_fxParticleKinds[kind];
    CB3EffectsManager *fx = fxArg;
    CParticleType *streak = &fxArg->particleTypes[def->particleType];
    float scaled = length * def->density * more;
    float base = (float)*(unsigned char *)carry * 0.00390625f;
    float number = scaled * ((float)fx->m_rng.Int() * g_breakerRandScale * 0.25f + 0.875f);
    int firstRingCount, secondRingCount;
    float frac;
    if ((char)secondRing != 0) {
        float firstSum = def->firstRingShare * number * 0.75f + base;
        firstRingCount = (int)firstSum;
        frac = (firstSum - (float)firstRingCount) + def->secondRingShare * number;
        secondRingCount = (int)frac;
        frac -= (float)secondRingCount; // both arms keep only the fraction
    } else {
        float sum = number * 0.75f + base;
        firstRingCount = (int)sum;
        secondRingCount = 0;
        frac = sum - (float)firstRingCount;
    }
    *(unsigned char *)carry = (unsigned char)(frac * 255.99f);
    if (firstRingCount + secondRingCount == 0)
        return;
    firstRingCount = Min(firstRingCount, 8);
    secondRingCount = Min(secondRingCount, 8);
    // The ranges to draw from: opacity, spin and size; brightness of the dark side, how much brighter the light side is and the weights
    // of two parts of the velocity; velocity; distance from the line.
    SFxRandRange lookRange, lightRange, velRange, offsetRange;
    float drag = def->velocityShare, half2 = 0.5f;
    CVec4 up;
    up.v = _mm_setzero_ps();
    up.y = fxArg->m_invFrameTime * def->upPush * length;
    CVec4 quarterVel;                   // of the velocity that the particles take along
    {
        CVec4 hi, lo;
        hi.x = def->opacityMax * opacity;
        hi.y = def->spin;
        hi.z = def->sizeMax;
        lo.x = def->opacityMin * opacity;
        lo.y = 0.0f - def->spin;
        lo.z = def->sizeMin;
        lookRange.base = lo;
        lookRange.scale = Vec4Sub(hi, lo);
    }
    {
        CVec4 slowest, fastest;             // the kind's own velocity
        slowest.x = 0.0f - def->sideSpeed;
        slowest.y = 0.0f;
        slowest.z = 0.0f - def->sideSpeed;
        fastest.x = def->sideSpeed;
        fastest.y = def->upSpeed;
        fastest.z = def->sideSpeed;
        float half = 0.5f;
        quarterVel.v = _mm_mul_ps(_mm_mul_ps(_mm_mul_ps(vel->v, _mm_load1_ps(&drag)), _mm_load1_ps(&half)), _mm_load1_ps(&half2));
        velRange.base = Vec4Add(slowest, quarterVel);
        velRange.scale = Vec4Sub(Vec4Add(fastest, quarterVel), velRange.base);
    }
    {
        CVec4 farthest, opposite;
        farthest.x = def->spread;
        farthest.y = def->spread;
        farthest.z = def->spread;
        opposite = -farthest;
        offsetRange.base = opposite;
        offsetRange.scale = Vec4Sub(farthest, opposite);
    }
    {
        static float g_fxSparkRange[4] = { 0.5f, 0.75f, 0.1f, 0.9f };   // 0x0041A538 (.data)
        CVec4 least, most;
        float leastDark = uv->x * g_fxSparkRange[3];
        most.x = leastDark + g_fxSparkRange[2];
        most.y = (g_fxSparkRange[1] + g_fxSparkRange[0]) * uv->y;
        most.z = 1.0f;
        most.w = 1.0f;
        least.x = leastDark;
        least.y = uv->y * g_fxSparkRange[1];
        least.z = 0.0f;
        least.w = 0.0f;
        lightRange.base = least;
        lightRange.scale = Vec4Sub(most, least);
    }
    // The second ring's particles first, then the first ring's, evenly along the way and through the frame's time.
    do {
        int count = (char)secondRing ? secondRingCount : firstRingCount;
        if (count > 0) {
            float inv = 1.0f / (float)count;
            CVec4 step;
            step = Vec4Sub(*to, *from) * inv;
            CVec4 linePoint;
            CVec4 startOffset;              // the product must be named
            startOffset = step * ((float)fx->m_rng.Int() * g_breakerRandScale);
            linePoint = Vec4Add(*from, startOffset);
            float dtStep = fx->m_frameTime * inv;
            float time = fx->m_time - fx->m_frameTime;
            do {
                CVec4 look;                 // opacity, spin, size
                look = RandPointInRange(&fx->m_rng, &lookRange);
                if (look.x > 0.01f) {
                    CVec4 light, offset;    // light: a value of lightRange
                    light = RandVec4InRange(&fx->m_rng, &lightRange);
                    offset = RandPointInRange(&fx->m_rng, &offsetRange);
                    CVec4 ownVel;
                    ownVel = RandPointInRange(&fx->m_rng, &velRange);
                    float velWeight = light.z, upWeight = light.w, offsetWeight = 0.5f;
                    // Half the offset is taken from the velocity: the particles draw together towards the line.
                    CVec4 velocity, at;
                    velocity.v = _mm_sub_ps(_mm_add_ps(_mm_add_ps(ownVel.v, _mm_mul_ps(quarterVel.v, _mm_load1_ps(&velWeight))),
                                                       _mm_mul_ps(up.v, _mm_load1_ps(&upWeight))),
                                            _mm_mul_ps(offset.v, _mm_load1_ps(&offsetWeight)));
                    // The light side, which is both together, is at most 1.
                    float lighter = light.GetY();       // must be GetY(), and GetX() below
                    float dark;
                    if (lighter >= 1.0f) {
                        lighter = 1.0f;
                        dark = 0.0f;
                    } else {
                        float x = light.GetX();
                        dark = x;
                        if (lighter + x > 1.0f)
                            dark = 1.0f - lighter;
                    }
                    at = Vec4Add(linePoint, offset);
                    // Refused (the ring is full of living particles): this pass ends.
                    if (!streak->AddParticle(at, velocity, time, dark, lighter, look.z, look.x, look.y, force, secondRing))
                        break;
                }
                linePoint = Vec4Add(linePoint, step);
                time += dtStep;
            } while (--count);
        }
        if ((char)secondRing == 0)
            return;
        secondRing = false;
    } while (true);
}

// FUNCTION: 0x001820d0 FxSpawnSteam
// About `number` particles of a kind at one place, a little random; *carry carries the rest over to the next call. Each takes a
// share of a velocity between minVelocity and maxVelocity, plus the kind's random one. `intensity` scales their opacity, `force`
// puts them in even when the ring is full, `secondRing` also gives the second ring its share.
void __stdcall FxSpawnSteam(int kind, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *minVelocity, const CVec4 *maxVelocity, float number,
                            const SFxLighting *lighting, float intensity, unsigned char *carry, bool force, bool secondRing)
{
    const SFxParticleKind *def = &g_fxParticleKinds[kind];
    CParticleType *streak = &fx->particleTypes[def->particleType];
    float base = carry ? (float)*carry * 0.00390625f : 0.5f;
    CB3EffectsManager *tf = fx;
    CRandom *rng = &tf->m_rng;
    number = number * ((float)(unsigned)rng->Int() * g_breakerRandScale * 0.25f + 0.875f);
    int firstRingCount, secondRingCount;
    float sum, frac;
    if (secondRing) {
        float firstSum = def->firstRingShare * number * 0.75f + base;
        firstRingCount = (int)firstSum;
        sum = (firstSum - (float)firstRingCount) + def->secondRingShare * number;
        secondRingCount = (int)sum;
        frac = sum - (float)secondRingCount;
    } else {
        sum = number * 0.75f + base;
        firstRingCount = (int)sum;
        secondRingCount = 0;
        frac = sum - (float)firstRingCount;
    }
    if (carry)
        *carry = (unsigned char)(frac * 255.99f);
    // The ranges to draw from: opacity, spin and size; the velocity of its own; the velocity taken along; the light (x: how much brighter
    // the light side is, y: how much of the rest goes to the dark side) with the share of the velocity taken along (z).
    CVec4 hi, lo;
    hi.x = def->opacityMax * intensity;
    hi.y = def->spin;
    hi.z = def->sizeMax;
    lo.x = def->opacityMin * intensity;
    lo.y = 0.0f - def->spin;
    lo.z = def->sizeMin;
    SFxRandRange lookRange;
    lookRange.base = lo;
    lookRange.scale.v = _mm_sub_ps(hi.v, lo.v);
    CVec4 slowest, fastest;
    slowest.x = 0.0f - def->sideSpeed;
    slowest.y = 0.0f;
    slowest.z = 0.0f - def->sideSpeed;
    fastest.x = def->sideSpeed;
    fastest.y = def->upSpeed;
    fastest.z = def->sideSpeed;
    SFxRandRange ownVelRange;
    ownVelRange.base = slowest;
    ownVelRange.scale.v = _mm_sub_ps(fastest.v, slowest.v);
    CVec4 minVel;
    minVel = *minVelocity;
    SFxRandRange takenVelRange;
    takenVelRange.base = minVel;
    takenVelRange.scale.v = _mm_sub_ps(maxVelocity->v, minVel.v);
    CVec4 most, least;
    most.x = lighting->lightRange;
    most.y = 1.0f;
    most.z = def->velocityShare * 1.1f;
    least.x = lighting->lightRange * 0.5f;
    least.y = 0.0f;
    least.z = def->velocityShare * 0.75f;
    SFxRandRange lightRange;
    lightRange.base = least;
    lightRange.scale.v = _mm_sub_ps(most.v, least.v);
    CVec4 velocity;
    CONV_EXPOSE(velocity);      // must stay
    // The second ring's particles first, then the first ring's.
    int n = secondRingCount + firstRingCount;
    while (n > 0) {
        n--;
        CVec4 look;                                     // opacity, spin, size
        look = RandPointInRange(rng, &lookRange);
        if (look.x > 0.01f) {
            CVec4 light;
            light = RandPointInRange(rng, &lightRange);
            float between = (float)(unsigned)rng->Int() * g_breakerRandScale;
            velocity = Vec4Add(takenVelRange.base, takenVelRange.scale * between);
            float share = light.z;                      // must be read before the call and used after it
            CVec4 ownVel;
            ownVel = RandPointInRange(rng, &ownVelRange);
            velocity.v = _mm_mul_ps(velocity.v, _mm_load1_ps(&share));
            velocity += ownVel;
            streak->AddParticle(*pos, velocity, tf->m_time, (lighting->lightRange - light.x) * light.y + lighting->darkLight, light.x,
                               look.z, look.x, look.y, force, n > firstRingCount);
        }
    }
}

// A range of one number: base + scale * (a random number in [0,1)).
struct SFxFloatRange { float base, scale; };

// FUNCTION: 0x001824c0 ?FxSpawnGlass@@
// As FxSpawnSteam, for pieces of glass: they fly out on the side that `axis` points to and take a share of the car's velocity
// `vel` along.
// Must stay: the ranges as {base, scale} pairs, the first box in a block of its own, the velocity summed in steps.
void __stdcall FxSpawnGlass(int kind, unsigned char *carry, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *axis, const CVec4 *vel,
                            float number, const SFxLighting *lighting, float intensity, bool force, bool secondRing)
{
    const SFxParticleKind *def = &g_fxParticleKinds[kind];
    CParticleType *streak = &fx->particleTypes[def->particleType];
    float base = carry ? (float)*carry * 0.00390625f : 0.5f;
    CB3EffectsManager *tf = fx;
    CRandom *rng = &tf->m_rng;
    number = number * ((float)(unsigned)rng->Int() * g_breakerRandScale * 0.25f + 0.875f);
    int firstRingCount, secondRingCount;
    float sum, frac;
    if (secondRing) {
        float firstSum = def->firstRingShare * number * 0.75f + base;
        firstRingCount = (int)firstSum;
        sum = (firstSum - (float)firstRingCount) + def->secondRingShare * number;
        secondRingCount = (int)sum;
        frac = sum - (float)secondRingCount;
    } else {
        sum = number * 0.75f + base;
        firstRingCount = (int)sum;
        secondRingCount = 0;
        frac = sum - (float)firstRingCount;
    }
    if (carry)
        *carry = (unsigned char)(frac * 255.99f);
    // The ranges to draw from: the velocity of its own; the car's velocity it takes along; opacity; and in one vector spin, size, how much
    // brighter the light side is and how much of the rest goes to the dark side.
    SFxRandRange ownVelRange, takenVelRange;
    {
        CVec4 fastest;
        fastest.x = def->sideSpeed;
        fastest.y = def->upSpeed;
        fastest.z = def->sideSpeed;
        CVec4 taken = *vel * def->velocityShare;
        CVec4 opposite = -fastest;
        ownVelRange.base = opposite;
        ownVelRange.scale.v = _mm_sub_ps(fastest.v, opposite.v);
        CVec4 halfTaken = taken * 0.5f;
        takenVelRange.base = halfTaken;
        takenVelRange.scale.v = _mm_sub_ps(taken.v, halfTaken.v);
    }
    float leastOpacity = def->opacityMin * intensity;
    SFxFloatRange opacityRange;
    opacityRange.base = leastOpacity;
    opacityRange.scale = def->opacityMax * intensity - leastOpacity;
    CVec4 most, least;
    most.x = def->spin;
    most.y = def->sizeMax;
    most.z = lighting->lightRange;
    most.w = 1.0f;
    least.x = 0.0f - def->spin;
    least.y = def->sizeMin;
    least.z = lighting->lightRange * 0.5f;
    least.w = 0.0f;
    SFxRandRange lookRange;
    lookRange.base = least;
    lookRange.scale.v = _mm_sub_ps(most.v, least.v);
    CVec4 velocity;     // must be declared here, not in the loop
    // The second ring's pieces first, then the first ring's.
    int n = secondRingCount + firstRingCount;
    if (n) {
        do {
            n--;
            float opacity = ((float)(unsigned)rng->Int() * g_breakerRandScale) * opacityRange.scale + opacityRange.base;
            if (opacity > 0.01f) {
                velocity = RandPointInRange(rng, &ownVelRange);
                if (velocity.Dot(*axis) < 0.0f)
                    velocity = -velocity;
                float between = (float)(unsigned)rng->Int() * g_breakerRandScale;
                CVec4 takenVel;
                takenVel = takenVelRange.base;
                takenVel += takenVelRange.scale * between;
                velocity += takenVel;
                CVec4 look;
                look = RandVec4InRange(rng, &lookRange);
                streak->AddParticle(*pos, velocity, tf->m_time, (lighting->lightRange - look.z) * look.w + lighting->darkLight, look.z,
                                   look.y, opacity, look.x, force, n >= firstRingCount);
            }
        } while (n);
    }
}

void __stdcall FxSpawnImpact(bool crashed, void *fx, const CVec4 *place, const CVec4 *vel1, const CVec4 *vel2,
                             const CVec4 *up, float number, float height);

// FUNCTION: 0x00182920 ?FxSpawnImpact@@YGX_NPAXPBUCVec4@@222MM@Z
// The sparks of one hit at `place`: `number` of them, and seven times as many more if `crashed`, which only a crashing player sees.
// Each keeps a quarter to a half of a velocity between vel1 and vel2, is thrown up, and does not fly into the surface with the
// normal `up`. Then 0.6 * number of the small sparks of pool 0, which only a crashing player sees too.
void __stdcall FxSpawnImpact(bool crashed, void *fxArg, const CVec4 *place, const CVec4 *vel1, const CVec4 *vel2,
                             const CVec4 *up, float number, float height)
{
    // Must have no CONV_STACK on the parameters.
    CB3EffectsManager *fx = (CB3EffectsManager *)fxArg;
    static float g_fxImpactAcc = 0.9999f;   // 0x0041A534 (.data): fractional spark count carried between calls
    float total = g_fxImpactAcc + number;
    int n = (int)total;
    g_fxImpactAcc = total - (float)n;
    int count = 0;
    if (crashed) {
        float big = number * krCrashSparkFactor + g_fxImpactAcc;
        count = (int)big;
        g_fxImpactAcc = big - (float)count;
    }
    // The random part of the velocity grows with the speed, up to 50 m/s.
    float lenSq = LengthSq(*vel1);
    float speedShare;
    if (lenSq > 2500.0f)
        speedShare = 1.0f;
    else
        speedShare = Sqrt(lenSq) * 0.02f;
    count += n;
    CVec4 longNormal = *up * 1.2f;
    CVec4 lo, hi, quarter;
    lo.x = -3.0f; lo.y = 0.5f; lo.z = -3.0f;
    hi.x = 3.0f; hi.y = 13.0f; hi.z = 3.0f;
    quarter.x = 0.25f; quarter.y = 0.25f; quarter.z = 0.25f;
    CVec4 slowest = lo * speedShare;
    CVec4 fastest = hi * speedShare;
    SFxRandRange placeRange, ownVelRange;
    CVec4 maxPlace = Vec4Add(*place, quarter);
    CVec4 minPlace = Vec4Sub(*place, quarter);
    placeRange.base = minPlace;
    placeRange.scale.v = _mm_sub_ps(maxPlace.v, minPlace.v);
    ownVelRange.base = slowest;
    ownVelRange.scale.v = _mm_sub_ps(fastest.v, slowest.v);
    SFxRandRange takenVelRange;             // between the two contact velocities
    takenVelRange.base = *vel1;
    takenVelRange.scale.v = _mm_sub_ps(vel2->v, vel1->v);
    if (count != 0) {
        do {
            count--;
            float between = (float)fx->m_rng.Int() * g_breakerRandScale;
            CVec4 vel = Vec4Add(takenVelRange.base, takenVelRange.scale * between);
            // Must stay two statements.
            float share = (float)fx->m_rng.Int() * g_breakerRandScale * 0.25f;
            share = share + 0.25f;
            CVec4 ownVel;
            ownVel = RandPointInRange(&fx->m_rng, &ownVelRange);
            vel.v = _mm_mul_ps(vel.v, _mm_load1_ps(&share));
            vel += ownVel;
            // One that would fly into the surface is turned away from it.
            float dot = longNormal.Dot(vel);
            if (dot < 0.0f) {
                CVec4 push;
                push = longNormal;
                push *= dot;
                vel -= push;
            }
            CVec4 pos;
            pos = RandPointInRange(&fx->m_rng, &placeRange);
            fx->sparkTypes->AddSpark(pos, vel, height, fx->m_time, count > n);
        } while (count != 0);
    }
    SpawnBits(vel1, BITS_SPARKS, fx, place, *vel2, 0, *up, number * 0.6f, height);
}

// SpawnSparkBurst and SpawnBits must call CSparkPool::Add (0x43FC0) through this wrapper.
static __forceinline void FxAddSpark(CSparkPool *pool, const RwV3d &pos, const RwV3d &vel, float height, float time)
{
    pool->Add(pos, vel, height, time);
}

// FUNCTION: 0x00182cb0 SpawnSparkBurst
// Sparks from a line: `number` of them spread from pos to pos + line, and with half of them one small spark of pool 0. They keep a
// quarter to a half of the velocity `vel`; the random part grows with its length. If `crashed`, seven times as many come first,
// which only a crashing player sees.
void __stdcall SpawnSparkBurst(const CVec4 *vel, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *line, float number, float startHeight,
                               bool crashed)
{
    static float g_fxSparkAcc = 0.999f;     // 0x0041A530 (.data): fractional spark count carried between calls
    CB3EffectsManager *effects = fx;
    float lenSq = LengthSq(*vel);
    float speedShare;                       // of 50 m/s
    if (lenSq > 2500.0f)
        speedShare = 1.0f;
    else
        speedShare = Sqrt(lenSq) * 0.02f;
    // The random velocity of the flying sparks and of the small ones, and how far off the line they start.
    SFxRandRange flyingRange, offsetRange, smallRange;
    {
        CVec4 flyingLo;
        flyingLo.x = -3.0f; flyingLo.y = 0.5f; flyingLo.z = -3.0f;
        CVec4 flyingHi;
        flyingHi.x = 3.0f; flyingHi.y = 13.0f; flyingHi.z = 3.0f;
        CVec4 smallLo;
        smallLo.x = -8.0f; smallLo.y = 0.25f; smallLo.z = -8.0f;
        CVec4 smallHi;
        smallHi.x = 8.0f; smallHi.y = 8.25f; smallHi.z = 8.0f;
        CVec4 quarter;
        quarter.x = 0.25f; quarter.y = 0.25f; quarter.z = 0.25f;
        CVec4 flyingSlowest = flyingLo * speedShare;
        CVec4 flyingFastest = flyingHi * speedShare;
        CVec4 smallSlowest = smallLo;   // must be copied, then scaled
        smallSlowest *= speedShare;
        CVec4 smallFastest = smallHi * speedShare;
        CVec4 minusQuarter = -quarter;
        offsetRange.base.v = minusQuarter.v;
        offsetRange.scale.v = _mm_sub_ps(quarter.v, minusQuarter.v);
        flyingRange.base = flyingSlowest;
        flyingRange.scale.v = _mm_sub_ps(flyingFastest.v, flyingSlowest.v);
        smallRange.base = smallSlowest;
        smallRange.scale.v = _mm_sub_ps(smallFastest.v, smallSlowest.v);
    }
    CVec4 halfVel = *vel * 0.5f;
    CVec4 quarterVel = *vel * 0.25f;
    SFxRandRange takenVelRange;             // a quarter to half of vel
    takenVelRange.base = quarterVel;
    takenVelRange.scale.v = _mm_sub_ps(halfVel.v, quarterVel.v);
    // Once, or twice if `crashed`: first those that only a crashing player sees, then the usual ones.
    for (;;) {
        float total;
        if (crashed)
            total = number * krCrashSparkFactor + g_fxSparkAcc;
        else
            total = g_fxSparkAcc + number;
        int n = (int)total;
        g_fxSparkAcc = total - (float)n;
        if (n > 0) {
            float height = startHeight;
            CVec4 linePoint;
            linePoint.v = pos->v;
            float inv = 1.0f / (float)n;
            CVec4 step = *line * inv;
            CVec4 velocity;
            do {
                float between = (float)(unsigned)effects->m_rng.Int() * g_breakerRandScale;
                CVec4 takenVel = Vec4Add(takenVelRange.base, takenVelRange.scale * between);
                velocity = RandPointInRange(&effects->m_rng, &flyingRange);
                velocity += takenVel;
                CVec4 place;
                place.v = _mm_add_ps(linePoint.v, RandPointInRange(&effects->m_rng, &offsetRange).v);
                effects->sparkTypes[0].AddSpark(place, velocity, height, effects->m_time, crashed);
                // Every second time, by chance, a small spark at the same place.
                effects->m_rng.Int();
                if (effects->m_rng.a & 1) {
                    float smallBetween = (float)(unsigned)effects->m_rng.Int() * g_breakerRandScale;
                    CVec4 smallTakenVel = Vec4Add(takenVelRange.base, takenVelRange.scale * smallBetween);
                    velocity = RandPointInRange(&effects->m_rng, &smallRange);
                    velocity += smallTakenVel;
                    FxAddSpark(&effects->sparks[0], *(const RwV3d *)&place, *(const RwV3d *)&velocity, height, effects->m_time);
                }
                height += step.y;
                linePoint.v = _mm_add_ps(linePoint.v, step.v);
            } while (--n);
        }
        if (!crashed)
            break;
        crashed = false;
    }
}

// FUNCTION: 0x00183140 ?SpawnBits@@YGXPBUCVec4@@HPAUCB3EffectsManager@@0ABU1@02MM@Z
// A spray of `number` small bits from around pos (not along a line), kind an EBits. Each
// takes a velocity between vel1 and vel2, plus a random one, and does not fly into the surface with this normal. The random part
// grows with the length of gritVel for BITS_GRIT, with that of vel1 for the others.
void __stdcall SpawnBits(const CVec4 *vel1, int kind, CB3EffectsManager *fxArg, const CVec4 *pos, const CVec4 &vel2, const CVec4 *gritVel,
                                  const CVec4 &normal, float number, float height)
{
    CB3EffectsManager *fx = fxArg;
    const SFxGlassKind *cone = &g_fxGlassCone[kind];
    static float g_fxGlassAcc = 0.9999f;    // 0x0041A52C (.data): fractional spark count carried between calls
    float total = g_fxGlassAcc + number;
    CSparkPool *pool = (CSparkPool *)(cone->pool * 0xE150 + (int)fx + 0x1890);     // &fx->sparks[cone->pool]
    int n = (int)total;
    g_fxGlassAcc = total - (float)n;
    SFxFloatRange shareRange;               // how much of the velocity a bit keeps
    float lo, hi;
    if (kind == BITS_GLASS) {
        lo = 0.95f;
        hi = 1.0f;
    } else {
        lo = 0.25f;
        hi = 0.5f;
    }
    CVec4 longNormal = normal * 1.2f;
    float speed;
    if (kind == BITS_GRIT)
        speed = gritVel->Length();
    else
        speed = vel1->Length();
    // The random part of the velocity: the spread and rise of the kind at 20 m/s, more or less in proportion.
    CVec4 coneLo, coneHi, quarter;
    coneLo.x = -cone->spread; coneLo.y = 0.25f; coneLo.z = -cone->spread;
    coneHi.x = cone->spread; coneHi.y = cone->rise + 0.25f; coneHi.z = cone->spread;
    quarter.x = 0.25f; quarter.y = 0.25f; quarter.z = 0.25f;
    float speedFactor = speed * 0.05f;
    CVec4 slowest = coneLo * speedFactor;
    CVec4 fastest = coneHi * speedFactor;
    SFxRandRange placeRange, ownVelRange;
    CVec4 maxPlace = Vec4Add(*pos, quarter);
    CVec4 minPlace = Vec4Sub(*pos, quarter);
    placeRange.base = minPlace;
    placeRange.scale.v = _mm_sub_ps(maxPlace.v, minPlace.v);
    ownVelRange.base = slowest;
    ownVelRange.scale.v = _mm_sub_ps(fastest.v, slowest.v);
    SFxRandRange takenVelRange;             // between the two velocities
    takenVelRange.base = *vel1;
    takenVelRange.scale.v = _mm_sub_ps(vel2.v, vel1->v);
    shareRange.base = lo;
    shareRange.scale = hi - lo;
    for (; n > 0; n--) {
        float between = (float)fx->m_rng.Int() * g_breakerRandScale;
        CVec4 vel = Vec4Add(takenVelRange.base, takenVelRange.scale * between);
        CONV_EXPOSE(vel);       // must stay
        float share = (float)fx->m_rng.Int() * g_breakerRandScale;
        share = share * shareRange.scale + shareRange.base;
        CVec4 ownVel;
        ownVel = RandPointInRange(&fx->m_rng, &ownVelRange);
        vel.v = _mm_mul_ps(vel.v, _mm_load1_ps(&share));
        vel += ownVel;
        // One that would fly into the surface is turned away from it.
        float dot = longNormal.Dot(vel);
        if (dot < 0.0f) {
            CVec4 push;
            push = longNormal;
            push *= dot;
            vel -= push;
        }
        CVec4 place;
        place = RandPointInRange(&fx->m_rng, &placeRange);
        FxAddSpark(pool, *(const RwV3d *)&place, *(const RwV3d *)&vel, height, fx->m_time);
    }
}

// FxBodyPartBurst must call AddParticle (0x3C0D0) through this wrapper.
static __forceinline void FxAddShapeParticle(CShapeParticlePool *pool, const CVec4 &colour, float turnsPerSecond,
                                             float time, float height, const RwV3d &spin,
                                             const RwV3d &vel, const RwV3d &pos)
{
    pool->AddParticle(colour, turnsPerSecond, time, height, vel, spin, pos);
}

// FUNCTION: 0x001834e0 ?FxBodyPartBurst@@YGXPAUCB3EffectsManager@@PBUCVec4@@11MMPBUSFxLighting@@_N1@Z
// The debris that a hard hit throws from pos: four kinds of flat debris, small bits, then `count` solid pieces from the four
// shape pools in turn. `start` and `end` are two velocities, between which every piece gets its own; nothing flies into the
// surface with this normal. If `crashed`, more of the flat debris, which only a crashing player sees.
void __stdcall FxBodyPartBurst(CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *MATCH_VOLATILE start,
                             const CVec4 *normal, float count, float height, const SFxLighting *pts, bool crashed, const CVec4 *end)
{
    // `start` must stay MATCH_VOLATILE: the game reads it from the stack at every use.
    CB3EffectsManager *tf = fx;
    FxSpawnSteam(PARTICLE_DEBRIS_1, fx, pos, start, end, count * 4.0f, pts, 1.0f, 0, false, crashed);
    FxSpawnSteam(PARTICLE_DEBRIS_2, fx, pos, start, end, count * 4.0f, pts, 1.0f, 0, false, crashed);
    FxSpawnSteam(PARTICLE_DEBRIS_3, fx, pos, start, end, count * 6.0f, pts, 1.0f, 0, false, crashed);
    FxSpawnSteam(PARTICLE_DEBRIS_4, fx, pos, start, end, count * 6.0f, pts, 1.0f, 0, false, crashed);
    SpawnBits(start, BITS_DEBRIS, fx, pos, *end, 0, *normal, count * 16.0f, height);
    // The solid pieces. The first shape pool is picked by chance.
    tf->m_rng.Int();
    unsigned poolIndex = (unsigned)tf->m_rng.a;
    poolIndex -= poolIndex / 4 * 4;
    CVec4 longNormal = *normal * 1.2f;
    CVec4 lo, hi;                           // used for one range after the other
    SFxRandRange ownVelRange, spinAxisRange, lookRange;
    hi.x = 4.0f; hi.y = 2.9f; hi.z = 4.0f;
    lo.x = -4.0f; lo.y = 2.0f; lo.z = -4.0f;
    ownVelRange.scale.v = _mm_sub_ps(hi.v, lo.v);
    ownVelRange.base = lo;
    CVec4 startVel;
    startVel = *start;
    SFxRandRange takenVelRange;
    takenVelRange.scale.v = _mm_sub_ps(end->v, startVel.v);
    takenVelRange.base = startVel;
    hi.x = 1.0f; hi.y = 1.0f; hi.z = 1.0f;
    lo.x = 0.001f; lo.y = 0.001f; lo.z = 0.001f;
    spinAxisRange.base = lo;
    spinAxisRange.scale.v = _mm_sub_ps(hi.v, lo.v);
    // lookRange = turns per second, a number whose result nothing reads (look.y below), brightness and tint. Here `hi` and High are the
    // least values, `lo` and Low the largest.
    static const float kBurstDragHigh = 0.66874f;       // 0x003B03E8 (must be the function's own, like the next one)
    static const float kBurstDragLow = 0.905006f;       // 0x003B03E4
    lo.x = 5.0f; lo.y = kBurstDragLow; lo.z = pts->darkLight; lo.w = 1.0f;
    hi.x = 0.8f; hi.y = kBurstDragHigh; hi.z = 0.0f; hi.w = 0.75f;
    lookRange.base = hi;
    lookRange.scale.v = _mm_sub_ps(lo.v, hi.v);
    int n = (int)count;
    for (; n > 0; n--) {
        CVec4 look, velocity;
        look = RandVec4InRange(&tf->m_rng, &lookRange);
        velocity = RandPointInRange(&tf->m_rng, &ownVelRange);
        // It keeps 0.5 to 0.9 of a velocity between `start` and `end`.
        unsigned shareRandom = tf->m_rng.Int();
        unsigned betweenRandom = tf->m_rng.Int();
        float between = (float)betweenRandom * g_breakerRandScale;
        float share = (float)shareRandom * g_breakerRandScale * 0.399999976f + 0.5f;   // game 0x3B1844 = 0x3ECCCCCC
        CVec4 takenVel = Vec4Add(startVel, takenVelRange.scale * between);
        velocity.v = _mm_add_ps(velocity.v, (takenVel * share).v);
        // One that would fly into the surface is turned away from it.
        float dot = longNormal.Dot(velocity);
        if (dot < 0.0f) {
            CVec4 push;
            push = longNormal;
            push *= dot;
            velocity -= push;
        }
        CVec4 spinAxis;
        spinAxis = RandPointInRange(&tf->m_rng, &spinAxisRange);
        spinAxis.Normalise();
        // ONLY-MATCHING: the game computes look.y^4 here and stores it (0x183954..0x183970), but nothing reads it. The
        // compiler removes the computation unless the store is volatile.
        float fade = look.y * look.y;
        *(MATCH_VOLATILE float *)&fade = fade * fade;
        // The colour must be built in `hi` itself (w stays 0.75).
        hi.x = look.z;
        hi.y = look.z;
        hi.z = look.w * look.z;
        FxAddShapeParticle(&fx->pools[poolIndex], hi, look.x, tf->m_time, height, *(const RwV3d *)&spinAxis, *(const RwV3d *)&velocity,
                           *(const RwV3d *)pos);
        poolIndex++;
        if (poolIndex == 4)
            poolIndex = 0;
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
void __stdcall FxHitContact(CB3EffectsManager *fx, CCollidingPair *pair);
void __stdcall FxSlidingCar(CB3EffectsManager *fxArg, CCollidingBody *carArg);
void __stdcall FxBurstRequest(CB3EffectsManager *fx, SFxBurstReq *req);

// FUNCTION: 0x001839e0 ?FxUpdateContacts@@YGXPAUCB3EffectsManager@@@Z
// The effects and sounds of everything that touched this frame. First the contacts between two entities (FxHitContact), then
// each entity that touches the world (m_contactKind): the cars of the racers, wrecks of traffic (4), props that were knocked over
// (6) and loose car parts (7); loose parts trail fire and smoke even in the air (FxLoosePartSmoke). Last the bursts of the crash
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
        if ((s->type == SLOTTYPE_PLAYER_CAR || s->type == SLOTTYPE_AI_CAR || s->type == SLOTTYPE_NETWORK_CAR
             || s->type == SLOTTYPE_WRECK || s->type == SLOTTYPE_LOOSE_PROP || s->type == SLOTTYPE_PART) && !s->dead) {
            CCollidingBody *car = s->car;
            if (car->m_contactKind) {
                switch (s->type) {
                case SLOTTYPE_PLAYER_CAR:
                    FxRacerEffects(car, fx, true);
                    break;
                case SLOTTYPE_AI_CAR:
                case SLOTTYPE_NETWORK_CAR:
                    FxRacerEffects(car, fx, false);
                    break;
                case SLOTTYPE_WRECK:
                    FxSlidingCar(fx, car);
                    break;
                case SLOTTYPE_LOOSE_PROP:
                    car->HitSound(fx, PropKind(car));
                    break;
                case SLOTTYPE_PART: {
                    unsigned char kind = car->Part()->m_partKind;
                    if (kind == LOOSEPART_WHEEL) {  // the sound only (0x183B08)
                        g_trackAudio.PlayWheelHit(true, &car->m_matrix->row[3], car->m_hitStrength);
                        break;
                    }
                    if (kind == LOOSEPART_PAYLOAD)
                        g_trackAudio.PlayPayloadHit((CCarEntity *)car, car->m_hitStrength);
                    else
                        g_trackAudio.PlayBodyPartHit(1, car->Part()->m_partIndex, &car->m_matrix->row[3], car->m_hitStrength);
                    FxScrapeSparks(fx, (CLooseBodyPart *)(CB3CollidingBody *)car);
                    break;
                }
                }
            }
            if (s->type == SLOTTYPE_PART)
                FxLoosePartSmoke(fx, (CLooseBodyPart *)(CB3CollidingBody *)s->car);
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

// FxImpact's sparks, only for metal props and loose car parts. vel2 must come in by value.
static __forceinline void FxImpactSpray(int kind, CVehicle *car, void *arg, const CVec4 &p, const CVec4 &vel1,
                                        __m128 vel2, bool isPlayer, bool flag)
{
    float h = p.y - car->m_def->m.row[3].y + car->m_damage->groundDist;
    switch (kind) {
    case PROPSOUND_METAL_BOX:
    case PROPSOUND_METAL_BARRIER:
    case PROPSOUND_SIGNPOST:
    case IMPACT_CAR_PART: {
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
static __forceinline void CallFxHitCars(const CCollidingPair *contact, CVehicle *carA, CB3EffectsManager *fx, CVehicle *carB)
{
    FxHitCars(contact, carA, fx, carB);
}
static __forceinline void CallFxHitEffects(const CCollidingPair *contact, CVehicle *car, CB3EffectsManager *fx, SFxHitEnt *e)
{
    FxHitEffects(car, contact, fx, e);
}

// FxImpact's body (0x184AD0) as an expansion, in FxImpact's (kind-last) parameter order: FxHitContact uses it for a car
// that hits a loose part.
static __forceinline void FxImpactBody(CVehicle *car, void *arg, const CPlayerCar *car2, const CVec4 *pos, int kind)
{
    bool isPlayer = car->m_racer->progress.kind == RACERKIND_PLAYER;
    bool flag;
    if (car->m_crashed || kind == IMPACT_CAR_PART)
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
void __stdcall FxImpact(CVehicle *car, void *arg, const CPlayerCar *car2, const CVec4 *pos, int kind);

// FUNCTION: 0x00183bd0 ?FxHitContact@@YGXPAUCB3EffectsManager@@PAUCCollidingPair@@@Z
// The effect of one contact between two entities, by their kinds (`first` has the lower one). A racer's car (0 to 2) against another
// one: FxHitCars; against traffic (3, 4): FxHitEffects; against a loose prop (6) or part (7): FxImpact, and the part's sound. A
// loose prop against a loose part: only the part's sound. Then the sound of the contact itself. Cars that are not simulated in
// full here, and racers whose crash is over, do nothing at all.
void __stdcall FxHitContact(CB3EffectsManager *fx, CCollidingPair *pair)
{
    CCollidingSlot *slotB = pair->m_b;
    signed char typeB = slotB->m_type;
    CCollidingSlot *slotA = pair->m_a;
    CCollidingSlot *first, *second;
    if (slotA->m_type < typeB) {
        first = slotA;
        second = slotB;
    } else {
        first = slotB;
        second = slotA;
    }
    // The cases of the racers' cars run on into the next one: only the first test of each differs.
    switch (first->m_type) {
    case SLOTTYPE_AI_CAR:
        if (!((CVehicle *)first->m_car)->m_fullPhysics)
            return;
    case SLOTTYPE_NETWORK_CAR:
        if (first->m_type == SLOTTYPE_NETWORK_CAR) {
            if (!((CPlayerCar *)first->m_car)->m_input->m_localPhysics)
                return;
        }
    case SLOTTYPE_PLAYER_CAR: {
        CVehicle *racerCar = (CVehicle *)first->m_car;
        if (racerCar->m_racer->progress.stoppedCrashing != 0)
            return;
        switch (second->m_type) {
        case SLOTTYPE_AI_CAR:
            if (!((CVehicle *)second->m_car)->m_fullPhysics)
                return;
        case SLOTTYPE_NETWORK_CAR:
            if (second->m_type == SLOTTYPE_NETWORK_CAR) {
                if (!((CPlayerCar *)second->m_car)->m_input->m_localPhysics)
                    return;
            }
        case SLOTTYPE_PLAYER_CAR:
            if (((CVehicle *)second->m_car)->m_racer->progress.stoppedCrashing != 0)
                return;
            CallFxHitCars(pair, racerCar, fx, (CVehicle *)second->m_car);
            break;
        case SLOTTYPE_TRAFFIC:
        case SLOTTYPE_WRECK:
            CallFxHitEffects(pair, racerCar, fx, (SFxHitEnt *)second);
            break;
        case SLOTTYPE_PROP:
            break;
        case SLOTTYPE_LOOSE_PROP:
            FxImpact(racerCar, fx, (const CPlayerCar *)second->m_car, &pair->m_pos, PropKind(second->m_car));
            break;
        case SLOTTYPE_PART:
            FxImpactBody(racerCar, fx, (const CPlayerCar *)second->m_car, &pair->m_pos, IMPACT_CAR_PART);
            HitCarSound(second->m_car, second->m_car->m_hitStrength);
            break;
        default:
            break;
        }
        break;
    }
    case SLOTTYPE_TRAFFIC:
    case SLOTTYPE_WRECK:
    case SLOTTYPE_PROP:
        break;
    case SLOTTYPE_LOOSE_PROP:
        switch (second->m_type) {
        case SLOTTYPE_LOOSE_PROP: {
            float unusedImpulse = pair->m_impulse;
            break;
        }
        case SLOTTYPE_PART:
            HitCarSound(second->m_car, pair->m_impulse);
            break;
        default:
            break;
        }
        break;
    case SLOTTYPE_PART: {
        float unusedImpulse = pair->m_impulse;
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
    if (in->rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
        return;
    if (in->CanRumble(player, mask) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
// The amount must be stored before the time and the fade.
static __forceinline void FxJoltLarge(CInput *in, char player, float amount, float time, float fade,
                                      unsigned mask = 1)
{
    if (in->rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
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
    case JOLTTYPE_SMALL: FxJoltSmall(&g_game.input, player, time, mask); break;
    case JOLTTYPE_LARGE: FxJoltLarge(&g_game.input, player, amount, time, fade, mask); break;
    }
}

// The jolt of one racer's controller for FxHitCars.
static __forceinline void FxHitRumble0(float amount, int playerId)
{
    FxJolt(g_fxJoltMode0, playerId, amount * g_fxJoltScale0, g_fxJoltTime0, 0.0f, g_fxJoltFade0, 1);
}

// FUNCTION: 0x00183ef0 ?FxHitCars@@YGXPBUCCollidingPair@@PAUCVehicle@@PAUCB3EffectsManager@@1@Z
// Two racers' cars hit each other: debris by the strength of the hit (m_impulse), smoke if one of them is crashed, sparks, and a
// jolt for the controllers of the local players, the stronger the faster the cars met. A side swipe (type 1) makes smoke instead
// of debris; a shunt (2) more debris, half a unit higher.
void __stdcall FxHitCars(const CCollidingPair *contact, CVehicle *carA, CB3EffectsManager *fx, CVehicle *carB)
{
    CVec4 p;
    p = contact->m_pos;
    CVec4 d;                            // the relative velocity
    {
        CVec4 vel1;
        vel1 = ((const CPlayerCar *)carA)->VelocityAt(&p);
        CVec4 vel2;
        vel2 = ((const CPlayerCar *)carB)->VelocityAt(&p);
        int type = contact->m_racerContact;
        bool localPlayer;               // a local player's car is one of them
        if (contact->m_a->m_type == SLOTTYPE_PLAYER_CAR || contact->m_b->m_type == SLOTTYPE_PLAYER_CAR)
            localPlayer = true;
        else
            localPlayer = false;
        // Smoke, if one of them is crashed: by the strength of the hit, from 1500 up to 20000.
        bool crashed;
        float smoke;
        if (carA->m_crashed || carB->m_crashed) {
            crashed = true;
            float strength = contact->m_impulse;
            if (!(strength <= krSmokeMinStrength)) {   // the test must stay in this form
                if (strength >= krFullEffectStrength)
                    smoke = krSteamRateFar;
                else
                    smoke = (strength - krSmokeMinStrength) * 0.000810810830f;   // 0x3A548C98 at 0x3B1710 (0.000810811f is 0x3A548C9B)
            } else
                smoke = 0.0f;
        } else {
            crashed = false;
            smoke = 0.0f;
        }
        // Debris, likewise from 700 up to 20000: up to 14 pieces, then at once 24.
        int debris;
        float strength = contact->m_impulse;
        if (strength <= krDebrisMinStrength)
            debris = 0;
        else if (strength >= krFullEffectStrength)
            debris = 24;
        else
            debris = (int)((strength - krDebrisMinStrength) * 0.00075129536f);  // 0x3A44F294 at 0x3B1714 (0.000751295f is 0x3A44F28E)
        float h;
        {
            SFxLighting pts;
            ReadFxPoints(carA->m_def->light, &pts);
            if (type == 1) {
                FxSpawnSteam(PARTICLE_CAR_TOUCH, fx, &p, &vel1, &vel2, 12.0f, &pts, 1.0f, 0, false, false);
                debris = 0;
            } else if (type == 2) {
                debris += 10;
                p.v = _mm_add_ps(p.v, g_fxHitShift.v);
            }
            float hA = (carA->m_damage->groundDist + p.y) - carA->m_def->m.row[3].y;
            float hB = (carB->m_damage->groundDist + p.y) - carB->m_def->m.row[3].y;
            if (hA > 1000.0f)
                h = hB;
            else if (hB > 1000.0f)
                h = hA;
            else
                h = (hB + hA) * 0.5f;
            if (debris != 0)
                FxBodyPartBurst(fx, &p, &vel1, &g_vecUp, (float)debris, h, &pts, crashed, &vel2);
            if (smoke > 0.0f)
                FxSpawnSteam(PARTICLE_HIT_SMOKE, fx, &p, &vel1, &vel2, smoke, &pts, 1.0f, 0, false, true);
        }
        if (localPlayer) {
            CVehicle *pc = carB;
            if (carA->m_driverKind == DRIVERKIND_LOCAL)
                pc = carA;
            p = FxPlacePos(pc, &p);
        }
        SpawnImpactSparks(fx, &p, &vel1, &vel2, (const char *)&g_fxHitSparkRange, h, 1.0f, crashed);
        d.v = _mm_sub_ps(vel1.v, vel2.v);
    }
    // The jolt: full when they meet at 20 m/s or more. On which side they met is computed and not used.
    if (!(LengthSq(d) < 2.3283064e-10f)) {
        float sp = d.Length() * 0.05f;
        float amount = ClampF(sp * sp, 0.0f, 1.0f);
        d.Normalise();
        CRacer *racerA = carA->m_racer;
        if (racerA->progress.kind == RACERKIND_PLAYER) {
            float dot = carA->m_matrix->row[0].Dot(d);
            float side = ClampF(-dot, -1.0f, 1.0f);
            (void)side;
            FxHitRumble0(amount, racerA->progress.playerIndex);
        }
        CRacer *racerB = carB->m_racer;
        if (racerB->progress.kind == RACERKIND_PLAYER) {
            const CVec4 *axisB = &carB->m_matrix->row[0];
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
// FUNCTION: 0x00184590 ?FxHitEffects@@YGXPAUCVehicle@@PBUCCollidingPair@@PAUCB3EffectsManager@@PAUSFxHitEnt@@@Z
// A racer's car hits traffic: debris by the strength of the hit (m_impulse; none if the traffic car still drives), smoke if the
// racer is crashed, sparks, and a jolt for the controller of a local player.
void __stdcall FxHitEffects(CVehicle *car, const CCollidingPair *contact, CB3EffectsManager *fx, SFxHitEnt *e)
{
    CVec4 p;
    p = contact->m_pos;
    CVec4 vel1;
    {
        vel1 = ((const CPlayerCar *)car)->VelocityAt(&p);   // must stay in a block of its own
    }
    {
    CVec4 vel2;
    vel2 = FxHitVelocity(e, &p);
    bool isPlayer = car->m_racer->progress.kind == RACERKIND_PLAYER;
    // Smoke and debris by the strength of the hit, as in FxHitCars.
    bool crashed = (bool &)car->m_crashed;
    float smoke;
    if (crashed) {
        float strength = contact->m_impulse;
        if (!(strength <= krSmokeMinStrength)) {   // the test must stay in this form, as in 0x183EF0
            if (strength >= krFullEffectStrength)
                smoke = krSteamRateFar;
            else
                smoke = (strength - krSmokeMinStrength) * 0.000810810830f;   // 0x3A548C98 at 0x3B1710 (0.000810811f is 0x3A548C9B)
        } else
            smoke = 0.0f;
    } else
        smoke = 0.0f;
    int debris;
    if (e->kind == SLOTTYPE_TRAFFIC)
        debris = 0;
    else {
        float strength = contact->m_impulse;
        if (strength <= krDebrisMinStrength)
            debris = 0;
        else if (strength >= krFullEffectStrength)
            debris = 24;
        else
            debris = (int)((strength - krDebrisMinStrength) * 0.00075129536f);  // 0x3A44F294 at 0x3B1714 (0.000751295f is 0x3A44F28E)
    }
    float h;
    if (e->kind == SLOTTYPE_TRAFFIC)
        h = p.y - ((CB3TrafficVehicle *)e->car)->m_matrix.row[3].y;
    else
        h = (car->m_damage->groundDist + p.y) - car->m_def->m.row[3].y;
    if (debris != 0 || smoke >= 1.0f) {
        SFxLighting pts;
        ReadFxPoints(car->m_def->light, &pts);
        if (debris != 0)
            FxBodyPartBurst(fx, &p, &vel1, &g_vecUp, (float)debris, h, &pts, crashed, &vel2);
        if (smoke > 0.0f)
            FxSpawnSteam(PARTICLE_HIT_SMOKE, fx, &p, &vel1, &vel2, smoke, &pts, 1.0f, 0, false, true);
    }
    if (isPlayer)
        p = FxPlacePos(car, &p);
    SpawnImpactSparks(fx, &p, &vel1, &vel2, (const char *)&g_fxHitSparkRange, h, 1.0f, crashed);
    if (isPlayer) {
        CVec4 d;
        d.v = _mm_sub_ps(vel1.v, vel2.v);
        CRacer *racer = car->m_racer;
        if (!(LengthSq(d) < 2.3283064e-10f)) {
            float dot = car->m_matrix->row[0].Dot(d);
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
// The sparks when a racer's car hits something made of metal: a loose prop (kind: its EPropSound) or a loose car part
// (IMPACT_CAR_PART). Other kinds make none.
void __stdcall FxImpact(CVehicle *car, void *arg, const CPlayerCar *car2, const CVec4 *pos, int kind)
{
    bool isPlayer = car->m_racer->progress.kind == RACERKIND_PLAYER;
    bool flag;
    if (car->m_crashed || kind == IMPACT_CAR_PART)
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

// CParticleType::AddParticle (0x35C00, src/render/streaks.cpp) as 0x184BE0 and 0x18AB50 expand it: same body, inlined.
static __forceinline bool StreakAddSegment(CParticleType *streak, const CVec4 &pos, const CVec4 &velocity, float segTime, float darkLight,
                                           float lightRange, float size, float opacity, float spin, bool force, bool second)
{
    CParticleRing *list = second ? &streak->lists[1] : &streak->lists[0];
    CParticle *seg = &list->segs[list->next];
    float *segVel = seg->vel;
    if (!force) {
        if (streak->time - seg->time < list->life)
            return false;
    }
    CVec4 vel;
    vel.v = velocity.v;
    seg->pos[0] = pos.x;
    seg->pos[1] = pos.y;
    seg->pos[2] = pos.z;
    seg->time = segTime;
    segVel[0] = vel.x;
    segVel[1] = vel.y;
    segVel[2] = vel.z;
    seg->spin = spin;
    seg->halfLightRange = lightRange * 0.5f;
    seg->midLight = darkLight + seg->halfLightRange;
    seg->size = size;
    seg->opacity = opacity;
    list->lastTime = segTime;
    if (!list->next)
        list->next = list->count;
    list->next--;
    return true;
}

// FUNCTION: 0x00184be0 ?DoRamSmoke@CVehicle@@QAEXPAUCB3EffectsManager@@USFxLighting@@@Z
// What a wreck does after a ram, a kick or an explosion threw it (damage->ramKick[3] holds the time): 0.025 s later one burst of
// fire under the middle of the car (pending 4; the code takes the rest of ramKick for the place of the kick in the car, but
// FireAirRamWithDirection always stores 0, 1, 0 there when it asks for fire), then for 2 s, or 0.75 s if it is not a local
// player's, smoke from the whole floor of its box while it moves, less and less (pending 2; all in the second ring, which only a
// crashing player sees).
void CVehicle::DoRamSmoke(CB3EffectsManager *fxArg, SFxLighting pts)
{
    CVehicle *car = this;
    CB3EffectsManager *fx = fxArg;
    CVec4 vel;
    vel = car->Velocity();
    float age = fx->m_time - car->m_damage->ramKick[3];
    const CMatrix *carMatrix = car->m_matrix;
    // The burst of fire: from the car's frame into the world, and not higher than the ground, or a metre below a car in the air.
    if ((car->m_damage->pending & DAMAGEFX_RAM_FIRE) && age > 0.025f) {
        float height = MinF(car->m_damage->groundDist, 1.0f);
        CVec4 firePlace;
        firePlace = *(const CVec4 *)car->m_damage->ramKick;
        float z = MaxF(0.0f, firePlace.z + 0.25f);
        firePlace.y = 0.0f;
        firePlace.x = firePlace.x * 0.5f;
        firePlace.z = z;
        firePlace = TransformPoint(*carMatrix, firePlace);
        CVec4 up;
        up.v = carMatrix->row[1].v;
        float top = carMatrix->row[3].y - height;
        firePlace.y = MinF(firePlace.y, top);
        g_fxFireSys.SpawnFireBurst(&firePlace, &up, &vel);
        car->m_damage->pending &= ~DAMAGEFX_RAM_FIRE;
    }
    // The smoke: `life` goes from 1 to 0.
    if (car->m_driverKind == DRIVERKIND_LOCAL)
        age *= 0.5f;
    else
        age *= 1.3333334f;
    float life = 1.0f - age * age;
    if (life <= 0.0f) {
        car->m_damage->pending &= ~DAMAGEFX_RAM_SMOKE;
        return;
    }
    float speed = vel.Length();
    float one = 1.0f;                           // must stay in both products below
    float number = fx->m_frameTime * speed * life * (10.0f * one);
    ReadFxPoints(car->m_def->light, &pts);
    static float g_fxEmitFracA;                // 0x007547D0: fractional emit counts carried between frames
    static float g_fxEmitFracB;                 // 0x007547D4
    // The first ring's share of them is 0, the second ring's 1.
    float firstSum = number * 0.0f + g_fxEmitFracB;
    float secondSum = (number * one) + g_fxEmitFracA;
    int firstRingCount = (int)firstSum;
    int secondRingCount = (int)secondSum;
    g_fxEmitFracB = firstSum - (float)firstRingCount;
    g_fxEmitFracA = secondSum - (float)secondRingCount;
    int count = secondRingCount + firstRingCount;
    CParticleType *streak = &fx->particleTypes[9];
    if (count <= 0)
        return;
    SFxBodyBox box;                     // must be one struct
    box.max = car->m_boxMax;
    box.min = car->m_boxMin;
    // The middle of the box's floor in the world, and the floor's two sides, which shrink with `life`.
    // The z offset must come first, and the x offset must be built from a float of its own.
    CVec4 offsetZ = carMatrix->row[2] * box.min.z;
    float minX = box.min.x;
    CVec4 offsetX;
    offsetX.v = _mm_mul_ps(carMatrix->row[0].v, _mm_load1_ps(&minX));
    CVec4 center = Vec4Add(Vec4Add(carMatrix->row[3], offsetX), offsetZ);
    CVec4 widthSide, lengthSide;
    widthSide = carMatrix->row[0] * (box.max.x - box.min.x);
    lengthSide = carMatrix->row[2] * (box.max.z - box.min.z);
    center += Vec4Add(widthSide, lengthSide) * 0.5f;
    widthSide = widthSide * life;
    lengthSide = lengthSide * life;
    SFxRandRange rangeX, rangeZ, rangeV;        // across the body box (x, z) and along the car's velocity
    FxSetRange(rangeX, widthSide * -0.5f, widthSide * 0.5f);
    FxSetRange(rangeZ, lengthSide * -0.5f, lengthSide * 0.5f);
    FxSetRange(rangeV, vel * krSparkSpreadLow, vel * 0.3f);
    // Speed away from the middle (it is negative: they draw together), spin, brightness range, brightness of the dark side.
    SFxRandRange lookRange;
    CVec4 hi, lo;
    hi.x = -1.2f;
    hi.y = 0.8f;
    hi.z = pts.lightRange * 3.5f;
    hi.w = pts.darkLight * 0.6f;
    lo.x = -0.8f;
    lo.y = -0.8f;
    lo.z = pts.lightRange * 0.5f;
    lo.w = pts.darkLight * 0.1f;
    FxSetRange(lookRange, lo, hi);
    while (count != 0) {
        CVec4 look;
        look = RandVec4InRange(&fx->m_rng, &lookRange);
        CVec4 randomZ;
        randomZ = rangeZ.scale * ((float)fx->m_rng.Int() * g_breakerRandScale);
        CVec4 offZ = Vec4Add(rangeZ.base, randomZ);
        CVec4 off = Vec4Add(FxRandInRange(rangeX, fx->m_rng), offZ);
        CVec4 pos = Vec4Add(center, off);
        float spread = look.x;
        CVec4 velocity;
        velocity.v = _mm_add_ps(_mm_mul_ps(off.v, _mm_load1_ps(&spread)), FxRandInRange(rangeV, fx->m_rng).v);
        // The light side, which is both together, is at most 1.
        float darkLight;
        if (look.z >= 1.0f) {           // the brightness range must be clamped in look.z itself
            look.z = 1.0f;
            darkLight = 0.0f;
        } else {
            darkLight = look.w;
            if (look.z + darkLight > 1.0f)
                darkLight = 1.0f - look.z;
        }
        StreakAddSegment(streak, pos, velocity, fx->m_time, darkLight, look.z, 1.0f, life, look.y, false, count > firstRingCount);
        count--;
    }
}

// ---- 0x185360 and 0x186030: the body of a racer's car, and of a crashed traffic car, touches the ground or a wall ----
// g_fxSurfaceKinds as a car body that touches the ground or a wall reads it.
struct SFxSurface
{
    char        pad00[4];
    float       smoke;                  // +0x04 how much light dust (kind 3 of g_fxParticleKinds) flies up
    float       dust;                   // +0x08 how much dirt (kind 4); where it is 0, rivals make the light dust too
    signed char kind;                   // +0x0C a third kind of particle (EParticle)
    char        bodySparks;             // +0x0D the body strikes sparks (SpawnBodyScrapeSparks)
    bool        sparks;                // +0x0E a hard hit throws debris (FxBodyPartBurst)
    char        pad0F;
};
static inline const SFxSurface *FxSurface(int idx) { return (const SFxSurface *)&g_fxSurfaceKinds[idx]; }
// One random number in [0, 1) from an object's own generator. Must be a macro, not an inline function.
#define FX_RAND(fx) ((float)(fx)->m_rng.Int() * g_breakerRandScale)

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
    CVehicle *car = (CVehicle *)carArg;
    CB3EffectsManager *tf = fx;
    // The contact: h = its height above the ground, vel = the car's velocity there, debris = how many pieces the hit throws.
    CVec4 place;
    CVec4 normal;
    place = car->m_contactPoint;
    normal = car->m_contactNormal;
    float strength = car->m_hitStrength;
    float h = place.y - car->m_def->m.row[3].y + car->m_damage->groundDist;
    const SFxSurface *surf = FxSurface(car->m_contactSurface & 0xFF);
    CVec4 vel;
    vel = ((const CPlayerCar *)car)->VelocityAt(&place);
    float speed = vel.Length();
    bool crashed = (bool &)car->m_crashed;
    int debris = 0;
    if (surf->sparks && car->m_racer->progress.crashing) {
        if (strength <= krDebrisMinStrength)
            debris = 0;
        else if (strength >= 20000.0f)
            debris = 24;
        else
            debris = (int)((strength - krDebrisMinStrength) * 0.00075129536f);
    }
    float way = effects->m_frameTime * car->m_speed;      // metres this frame
    SFxLighting pts;
    ReadFxPoints(car->m_def->light, &pts);
    // A scrape mark on the ground, if the last one is less than g_fxSkidStep away.
    {
        float r = FX_RAND(tf) * 0.25f + 0.125f;
        // The offset's and the up vector's w are never written (the game leaves the slot's old contents).
        CVec4 off;
        off.x = r;
        off.y = 0.0f;
        off.z = r;
        CVec4 at = Vec4Add(place, off);
        CVec4 upY;
        upY.x = 0.0f;
        upY.y = 1.0f;
        upY.z = 0.0f;
        float up = upY.Dot(normal);
        if (speed > krSparkMinSpeed && up > krSparkUpright) {
            CVec4 *skid = (CVec4 *)car->m_scrapeEmitter;
            CVec4 d = Vec4Sub(at, *skid);
            if (g_fxSkidStep * g_fxSkidStep > d.Dot(d))
                FxScrapeAddPoint((CScrapeEmitter *)skid, effects->ScrapeMgr(), at, normal, 0, 0);
            *skid = at;
        }
    }
    // A crashed car that moves: smoke (local players), light dust, dirt, and the ground's own kind of particle. Each lies on a
    // line from a random place near the contact to the contact, and flies in a random direction.
#ifndef ESC546_X3
    if (way > 0.005f && crashed) {
        CVec4 puffVel;
        puffVel.x = 0.0f;
        puffVel.y = 0.1f;
        puffVel.z = 0.0f;
        CVec4 to;
        CVec4 from;
        to = place;
        from = place;
        float share;                        // by the speed
        if (player) {
            // This arm and the dirt arm must call rng.Float(); the light dust arm between them must use FX_RAND.
            from.x += (tf->m_rng.Float() - 0.5f) * 4.0f;
            from.z += (tf->m_rng.Float() - 0.5f) * 4.0f;
            puffVel.x = (tf->m_rng.Float() - 0.5f) * 20.0f;
            puffVel.z = (tf->m_rng.Float() - 0.5f) * 20.0f;
            share = MinF(1.0f, way * krScrapeSpeedScale);
            float amount = (tf->m_rng.Float() + 1.0f) * (share * 0.5f) * 0.5f;
            float opacity = MinF(amount + amount, 1.0f);
            float more = amount * 0.25f;
            more += 0.75f;
            SpawnSmokeAlongLine(PARTICLE_HIT_SMOKE, fx, &from, &to, &puffVel, 0.3f, more * krScrapeSparkScale, (const CVec2 *)&pts,
                                 opacity, &car->m_damage->sparkCarry[0], 0, crashed);
        } else {
            share = MinF(0.35f, way * krScrapeSpeedScale);
        }
        if (player || surf->dust == 0.0f) {
            from.x += (FX_RAND(tf) - 0.5f) * 4.0f;
            from.z += (FX_RAND(tf) - 0.5f) * 4.0f;
            puffVel.x = (FX_RAND(tf) - 0.5f) * 20.0f;
            puffVel.z = (FX_RAND(tf) - 0.5f) * 20.0f;
            float level = MinF(1.0f, share * 7.0f + surf->smoke);
            float amount = (FX_RAND(tf) + 1.0f) * level * 0.5f;
            float opacity = MinF(amount + amount, 1.0f);
            float more = amount * 0.25f;
            more += 0.75f;
            SpawnSmokeAlongLine(PARTICLE_DUST, fx, &from, &to, &puffVel, 0.3f, more * krScrapeSparkScale, (const CVec2 *)&pts,
                                 opacity, &car->m_damage->sparkCarry[1], 0, crashed);
        }
        if (surf->dust > 0.0f) {
            from.x += (tf->m_rng.Float() - 0.5f) * 4.0f;
            from.z += (tf->m_rng.Float() - 0.5f) * 4.0f;
            puffVel.x = (tf->m_rng.Float() - 0.5f) * 20.0f;
            puffVel.z = (tf->m_rng.Float() - 0.5f) * 20.0f;
            float level = MinF(1.0f, surf->dust * share);
            if (level > 0.05f) {
                float amount = (tf->m_rng.Float() + 1.0f) * level * 0.5f;
                SpawnSmokeAlongLine(PARTICLE_DIRT, fx, &from, &to, &puffVel, 0.3f, (amount * 0.25f + 0.75f) * 5.0f, (const CVec2 *)&pts,
                                     amount, &car->m_damage->sparkCarry[2], 0, crashed);
            }
        }
        if (surf->kind != PARTICLE_NONE)
            SpawnSmokeAlongLine(surf->kind, fx, &from, &to, &puffVel, 0.3f, 5.0f, (const CVec2 *)&pts, 1.0f,
                                 &car->m_damage->sparkCarry[3], 0, crashed);
    }
#endif
    // A hard hit in a crash: dark grit; then the sparks and the debris, and the sound.
    if (car->m_racer->progress.crashing) {
        CVec4 carVel;
        carVel = car->Velocity();
        CVec4 intoSurface = -normal;
        if (0.707f > vel.Dot(intoSurface) && strength > krGritMinStrength) {      // must be a literal, here and twice below
            CVec4 gritVel = carVel * 0.75f;
            SpawnBits(&gritVel, BITS_GRIT, fx, &place, gritVel, &carVel, normal, 200.0f, h);
        }
    }
    ((CCollidingBody *)car)->SpawnBodyScrapeSparks((int)fx, &g_fxBodySpeeds);   // 0x60E010
    if (debris)
        FxBodyPartBurst(fx, &place, &vel, &normal, (float)debris, h, &pts, crashed, &vel);
#ifndef ESC546_X1
    car->PlayWorldContact(&g_trackAudio, strength);
#endif
    if (!player)
        return;
    // The controller's jolt, above 20 mph, by how fast the car goes into the surface.
    if (car->m_speed * 2.2369363f > 20.0f) {
        CRacer *racer = car->m_racer;
        // The side dot (up . the matrix's row 0, to the left) and its clamp are computed and never used (0x185CF5..0x185DF3).
        float side = car->m_contactNormal.Dot(car->m_matrix->row[0]);
        float k = MinF(fabsf(car->Velocity().Dot(car->m_contactNormal)) / g_fxRumbleRoll, 1.0f);
        k = ClampF(k * k, 0.0f, 1.0f);
        side = ClampF(-side, -1.0f, 1.0f);
        // CInput::Jolt once per tuning set (0x185E13 and 0x185F1A in the game).
        if (racer->progress.crashing)
            FxCarWorldRumbleCrashing(k, racer->progress.playerIndex);
        else
            FxCarWorldRumble(k, racer->progress.playerIndex);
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
// the sound. The scrape mark is practically never laid: `way` is the distance of one frame, yet it is compared with 12 m/s (and
// the test for the grit takes the way of one frame too), probably a mistake of the original.
void __stdcall FxSlidingCar(CB3EffectsManager *fxArg, CCollidingBody *carArg)
{
    CVehicle *car = (CVehicle *)carArg;
    CB3EffectsManager *fx = fxArg;
    // wayVec, vec and from must be declared once and reused: vec is straight up, then the velocity of the puffs, then the car's.
    CVec4 place;
    CVec4 wayVec;
    SFxLighting pts;
    float h;
    CVec4 vec;
    float strength;
    CVec4 from;
    CVec4 normal;
    place = car->m_contactPoint;
    normal = car->m_contactNormal;
    strength = car->m_hitStrength;
    h = place.y - car->m_def->m.row[3].y + car->m_damage->groundDist;
    const SFxSurface *surf = FxSurface(car->m_contactSurface & 0xFF);
    wayVec = car->Velocity() * fx->m_frameTime;
    float way = car->m_speed * fx->m_frameTime;
    ReadFxPoints(car->m_def->light, &pts);
    // The scrape mark, a random bit beside the contact.
    float r = FX_RAND(fx) * 0.25f;
    r += 0.125f;
    from.x = r;                         // must be set before vec, and its y last
    from.z = r;
    from.y = 0.0f;
    vec.x = 0.0f;
    vec.y = 1.0f;
    vec.z = 0.0f;
    float up = vec.Dot(normal);
    if (way > krSparkMinSpeed && up > krSparkUpright) {
        CVec4 p;
        p.v = _mm_add_ps(place.v, from.v);
        FxScrapeAddPoint((CScrapeEmitter *)car->m_scrapeEmitter, fxArg->ScrapeMgr(), p, normal, 0, 0);
    }
    // Smoke, then dirt where the ground has it, else light dust, on a line from a random place near the contact to the contact.
    if (way > 0.005f) {
        CVec4 to;
        vec.y = 0.1f;
        wayVec.y = 0.0f;
        to = place;
        from = place;
        from.x += (FX_RAND(fx) - 0.5f) * 4.0f;
        from.z += (FX_RAND(fx) - 0.5f) * 4.0f;
        vec.x = (FX_RAND(fx) - 0.5f) * 8.0f;
        vec.z = (FX_RAND(fx) - 0.5f) * 8.0f;
        float share = MinF(1.0f, way * 10.0f);
        float smoke = (FX_RAND(fx) + 1.0f) * (share * 0.5f) * 0.5f;
        float opacity = MinF(smoke + smoke, 1.0f);
        float more = smoke * 0.25f;
        more += 0.75f;
        SpawnSmokeAlongLine(PARTICLE_TYRE_SMOKE, fxArg, &from, &to, &vec, 0.3f, more * 4.0f, (const CVec2 *)&pts,
                             opacity, &car->m_damage->sparkCarry[0], 0, 1);
        from.x += (FX_RAND(fx) - 0.5f) * 4.0f;
        from.z += (FxRandAt(fx->m_rng) - 0.5f) * 4.0f;
        float randX = FxRandAt(fx->m_rng);
        vec.x = (randX - 0.5f) * 8.0f;
        float randZ = FxRandAt(fx->m_rng);
        vec.z = (randZ - 0.5f) * 8.0f;
        float dirtLevel = MinF(1.0f, surf->dust * share);
        if (dirtLevel > 0.05f) {
            float rand = FxRandAt(fx->m_rng);
            float dirt = (rand + 1.0f) * dirtLevel * 0.5f;
            SpawnSmokeAlongLine(PARTICLE_DIRT, fxArg, &from, &to, &vec, 0.3f, (dirt * 0.25f + 0.75f) * 4.0f, (const CVec2 *)&pts,
                                 dirt, &car->m_damage->sparkCarry[2], 0, 1);
        } else {
            float dustLevel = MinF(1.0f, share * 2.0f + surf->smoke);
            float rand = FxRandAt(fx->m_rng);
            float dust = (rand + 1.0f) * dustLevel * 0.5f;
            float dustOpacity = MinF(dust + dust, 1.0f);
            float moreDust = dust * 0.25f;
            moreDust += 0.75f;
            SpawnSmokeAlongLine(PARTICLE_DUST, fxArg, &from, &to, &vec, 0.3f, moreDust * 4.0f, (const CVec2 *)&pts,
                                 dustOpacity, &car->m_damage->sparkCarry[1], 0, 1);
        }
    }
    vec = car->Velocity();
    if (0.707f > wayVec.Dot(-normal) && strength > krGritMinStrength) {
        CVec4 scaled = vec * 0.75f;
        SpawnBits(&scaled, BITS_GRIT, fxArg, &place, scaled, &vec, normal, 150.0f, h);
    }
    ((CCollidingBody *)car)->SpawnBodyScrapeSparks((int)fxArg, &g_fxLowSparkSpeeds);
    g_trackAudio.PlayTrafficWorldHit(car);
}

struct SFxHitPose { CVec4 pos; CVec4 up; char pad20[0x40]; };   // the 0x60 bytes at car+0x160 (m_contactPoint/m_contactNormal are its first two rows)
typedef char CheckSize_SFxHitPose[sizeof(SFxHitPose) == 0x60 ? 1 : -1];


// FUNCTION: 0x001868a0 ?FxScrapeSparks@@YGXPAUCB3EffectsManager@@PAUCLooseBodyPart@@@Z
// A loose car part (not a wheel) touches the world: a scrape mark under it when the surface is within 30 degrees of level,
// and sparks. A piece of a truck's load (m_partKind 2) does nothing more unless it hits hard; then grit, debris, smoke and sparks.
void __stdcall FxScrapeSparks(CB3EffectsManager *fxArg, CLooseBodyPart *part)
{
    CB3EffectsManager *fx = fxArg;
    {
    CVec4 p;
    p = part->m_matrix->row[3];
    SFxHitPose pose = *(const SFxHitPose *)&part->m_contactPoint;
    p.y = pose.pos.y;
    CVec4 vertical;
    vertical.x = 0.0f; vertical.y = 1.0f; vertical.z = 0.0f;
    if (vertical.Dot(pose.up) > krSparkUpright) {
        float r = (float)fx->m_rng.Int() * g_breakerRandScale;
        static float g_fxScrapeSparkScale = 0.15f;      // 0x0041A520 (.data)
        float v = r * g_fxScrapeSparkScale;
        float halfScale = g_fxScrapeSparkScale * 0.5f;      // must be named
        v += halfScale;
        CVec4 off;
        off.x = v; off.y = 0.0f; off.z = v;
        CVec4 at = Vec4Add(p, off);
        FxScrapeAddPoint((CScrapeEmitter *)part->m_trailScrape, fxArg->ScrapeMgr(), at, pose.up, 0, 0);
    }
    }   // this block must stay
    CVec4 pos;
    pos = part->m_contactPoint;
    CVec4 up;
    up = part->m_contactNormal;
    float strength = part->m_hitStrength;
    float speed = ((CPlayerCar *)part)->VelocityAt(&pos).Length();
    (void)speed;
    if (part->m_partKind == LOOSEPART_PAYLOAD) {
        CVec4 vel2;
        vel2 = ((CPlayerCar *)part)->VelocityAt(&pos);
        CVec4 negUp = -up;
        if (0.707f > vel2.Dot(negUp) && strength > 1750.0f) {
            SFxLighting pts;
            float k = 0.75f;
            CVec4 scaled = vel2 * k;
            ReadFxPoints(part->m_ownerCar->m_def->light, &pts);
            SpawnBits(&scaled, BITS_GRIT, fxArg, &pos, scaled, &vel2, up, 75.0f, 0.0f);
            SpawnBits(&scaled, BITS_DEBRIS, fxArg, &pos, scaled, 0, up, 75.0f, 0.0f);
            FxSpawnSteam(PARTICLE_HIT_SMOKE, fxArg, &pos, &scaled, &scaled, 8.0f, &pts, 1.0f, 0, false, false);
            ((CCollidingBody *)part)->SpawnBodyScrapeSparks((int)fxArg, &g_fxLowSparkSpeeds);
        }
        return;
    }
    ((CCollidingBody *)part)->SpawnBodyScrapeSparks((int)fxArg, &g_fxLowSparkSpeeds);
}

// HitSound must call PlayPropHit through this wrapper.
static __forceinline void HitSoundPlay(int type, const CVec4 *pos, float f)
{
    g_trackAudio.PlayPropHit(type, pos, 1, f);
}

// FUNCTION: 0x00186bb0
// A loose prop (this) hits the world: its sound (type: EPropSound), and sparks if it is made of metal.
void CCollidingBody::HitSound(CB3EffectsManager *fx, int type)
{
    CVec4 pos = m_matrix->row[3];
    HitSoundPlay(type, &pos, m_hitStrength);
    if (type == PROPSOUND_METAL_BOX || (type > PROPSOUND_METAL_BARRIER - 1 && type <= PROPSOUND_SIGNPOST))
        SpawnBodyScrapeSparks((int)fx, &g_fxLowSparkSpeeds);
}

#ifdef B3_MVP
// CVec4::Length as a function, for src/camera/blendcamera.cpp; not in the game.
float Vec4LengthPlain(const CVec4 &v) { return v.Length(); }
#endif

// FUNCTION: 0x00186c20 FxLoosePartSmoke
// The smoke that a part leaves behind for 1.5 s after it came off a car, thinner with the time and lit as that car is.
void FxLoosePartSmoke(CB3EffectsManager *fx, CLooseBodyPart *part)
{
    if (part->m_age <= 0.0f || part->m_age >= krSmokeLifetime)
        return;
    {
        float left = 1.0f - part->m_age * 0.6666667f;       // 1 when it came off, 0 at the end
        CVec4 vel;
        vel.v = part->Velocity().v;
        CVec4 scaled = vel * fx->m_frameTime;
        CVec4 to = part->m_matrix->row[3];
        CVec4 from = to;
        from.v = _mm_sub_ps(to.v, scaled.v);
        SFxLighting uv;
        ReadFxPoints(part->m_ownerCar->m_def->light, &uv);
        SpawnSmokeAlongLine(PARTICLE_PART_TRAIL, fx, &from, &to, &vel, scaled.Length(), left * 0.25f + 0.75f, (const CVec2 *)&uv,
                             left * 0.5f, (char *)&part->m_trailCarry, 0, 1);
    }
}

// FUNCTION: 0x00186d50
// The trail of fire and smoke (particle kinds 20 to 22) that a wreck leaves for 5 s after damage->explosionTime, less of it from
// 2.5 s on.
void __stdcall FxBurntCarSmoke(CVehicle *car, CB3EffectsManager *fx, const CVec2 *uv)
{
    float age = fx->m_time - car->m_damage->explosionTime;
    if (age >= 5.0f)
        return;
    float fade;
    if (2.5f > age)
        fade = 1.0f;
    else
    {
        float gone = (age - 2.5f) * 0.4f;
        gone = gone * 0.9f;
        fade = 1.0f - gone;
    }
    float dt = fx->m_frameTime;
    CVec4 to;
    to = car->m_def->m.row[3];
    CVec4 vel;
    vel = car->Velocity();
    CVec4 scaled = vel * dt;
    CVec4 from = Vec4Sub(to, scaled);
    float length = car->m_speed * fx->m_frameTime;
    static int g_fxSparkKinds[3] = { PARTICLE_BURNT_CAR_1, PARTICLE_BURNT_CAR_2, PARTICLE_BURNT_CAR_3 };   // 0x0041A514 (.data)
    static char g_fxSparkFlags[3];                      // 0x007547CC: the fraction each kind carries to the next frame
    for (int i = 0; i < 3; i++)
        SpawnSmokeAlongLine(g_fxSparkKinds[i], fx, &from, &to, &vel, length, fade, uv, fade,
                             &g_fxSparkFlags[i], 1, 1);
}

// FUNCTION: 0x00186e70 ?FxBurstRequest@@YGXPAUCB3EffectsManager@@PAUSFxBurstReq@@@Z
// The burst when a player takes a pickup of a crash event: 100 sparks at its place, in a colour by its kind (EPickupKind,
// world/eventmarkers.h), that fly along with the player's car.
void __stdcall FxBurstRequest(CB3EffectsManager *fx, SFxBurstReq *req)
{
    CVec4 pos = req->rec->pos;
    int sparkType;                          // index of CB3EffectsManager::sparkTypes
    CVec4 vel;
    vel.v = g_slotCars[req->slot].car->Velocity().v;
    switch (req->rec->type) {
    case PICKUP_BOOST: case PICKUP_CASH_3: case PICKUP_MULTIPLIER_1:
        sparkType = 3;
        break;
    case PICKUP_CASH_1: case PICKUP_CRASHBREAKER:
        sparkType = 2;
        break;
    case PICKUP_CASH_2:
        sparkType = 5;
        break;
    case PICKUP_HEARTBREAKER:
        sparkType = 1;
        break;
    case PICKUP_MULTIPLIER_2:
        sparkType = 4;
        break;
    case PICKUP_STEAL:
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
    SFxRandRange offsetRange;
    offsetRange.base = posLo;
    offsetRange.scale.v = _mm_sub_ps(posHi.v, posLo.v);
    CVec4 velHi, velLo;
    velHi.x = 10.0f; velHi.y = 15.0f; velHi.z = 10.0f;
    velLo.x = -10.0f; velLo.y = 0.0f; velLo.z = -10.0f;
    SFxRandRange ownVelRange;
    ownVelRange.base = velLo;
    ownVelRange.scale.v = _mm_sub_ps(velHi.v, velLo.v);
    CVec4 full = vel * 1.15f;
    CVec4 base = vel * 0.55f;
    SFxRandRange takenVelRange;             // 0.55 to 1.15 of the car's velocity
    takenVelRange.base = base;
    takenVelRange.scale.v = _mm_sub_ps(full.v, base.v);
    CRandom *rng = &fx->m_rng;
    CTrailSparkPool *set = &fx->sparkTypes[sparkType].pools[0];
    int n = 100;
    do {
        CVec4 offset;
        offset.v = RandPointInRange(rng, &offsetRange).v;
        CVec4 place;
        place.v = _mm_add_ps(pos.v, offset.v);
        float between = FxRand(rng);
        CVec4 takenVel = Vec4Add(takenVelRange.base, takenVelRange.scale * between);
        CVec4 ownVel;
        ownVel.v = RandPointInRange(rng, &ownVelRange).v;
        CVec4 velocity;
        velocity.v = _mm_add_ps(ownVel.v, takenVel.v);
        // The spark goes into the pool's four rings in turn. It does not bounce: its second height is the first one again.
        CTrailSparkRing *list = &set->ring[set->current];
        float now = fx->m_time;
        int next = list->next;
        CTrailSparkGroup *block = list->groups + next / 4;
        int index = next & 3;
        CTrailSpark *point = &block->points[index];
        list->next = next + 1;
        if (list->next == list->count)
            list->next = 0;
        set->current = (set->current + 1) & 3;
        point->pos.x = place.x; point->pos.y = place.y; point->pos.z = place.z; point->pos.w = place.y;
        point->vel.x = velocity.x; point->vel.y = velocity.y; point->vel.z = velocity.z; point->vel.w = velocity.y;
        block->time[index] = now;
        list->lastTime = now;
    } while (--n);
}

// FUNCTION: 0x001871e0 DrawBoostFlameGlow
// The glow of a car's boost flames; below an intensity of 0.01 nothing. The point and direction of each exhaust are
// moved with the two bones of the body that they follow (the rest of the weight on the identity) and placed with the car's
// matrix. Three glow sprites go into the glow pool of the flame's type, at 0.08/0.14/0.18 along the exhaust
// direction, with colours flame*0.5..1, 0.28..0.56, 0.14..0.28 picked by a local generator seeded from m_frameSeed.
// Do not rename the locals passed to TransformPoint / TransformDirection.
void CB3EffectsManager::DrawBoostFlameGlow(CRacer *racer)
{
    CBoostFlame flame;
    racer->progress.boostBar.GetFlame(&flame, racer->progress.strongFlame);
    if (0.01f >= flame.intensity)
        return;
    CVec4 colour = flame.colour;
    CGlowPool *pool = (CGlowPool *)&lists[flame.type];
    CRandom rnd;
    int seed = m_frameSeed;
    rnd.b = seed;
    rnd.a = ~seed;
    const SCarFxPoint *list = racer->Definition().model->pointLists[CAR_POINTS_EXHAUST];
    unsigned char n = racer->Definition().model->pointCounts[CAR_POINTS_EXHAUST];
    CMatrix M;                          // the car's matrix; must be copied row by row
    M.row[0].v = racer->Definition().m.row[0].v;
    M.row[1].v = racer->Definition().m.row[1].v;
    M.row[2].v = racer->Definition().m.row[2].v;
    M.row[3].v = racer->Definition().m.row[3].v;
    CMatrix Id;                         // the identity
    Id.row[0].v = g_vecX.v;
    Id.row[1].v = g_vecY.v;
    Id.row[2].v = g_vecZ.v;
    Id.row[3].v = g_vecOrigin.v;
    SFxRandRange range1;                // the colours of the three sprites
    FxSetRange(range1, colour * 0.5f, colour);
    SFxRandRange range2;
    FxSetRange(range2, colour * 0.28f, colour * 0.56f);
    SFxRandRange range3;
    FxSetRange(range3, colour * 0.14f, colour * 0.28f);
    for (int i = 0; n; i++, n--) {
        // R: the two bones' matrices and the identity, mixed by their weights.
        float weight1 = list[i].w1;
        float weight2 = list[i].w2;
        float restWeight = 1.0f - (weight2 + weight1);
        unsigned char bone1 = list[i].b1;
        unsigned char bone2 = list[i].b2;
        CMatrix R;
#define parts racer->Damage().partResult
        R.row[0] = Vec4Add(Vec4Add(parts[bone1].row[0] * weight1, parts[bone2].row[0] * weight2), Id.row[0] * restWeight);
        R.row[1] = Vec4Add(Vec4Add(parts[bone1].row[1] * weight1, parts[bone2].row[1] * weight2), Id.row[1] * restWeight);
        R.row[2] = Vec4Add(Vec4Add(parts[bone1].row[2] * weight1, parts[bone2].row[2] * weight2), Id.row[2] * restWeight);
        R.row[3] = Vec4Add(Vec4Add(parts[bone1].row[3] * weight1, parts[bone2].row[3] * weight2), Id.row[3] * restWeight);
#undef parts
        // The exhaust's point and direction, first in the car's frame (Pl, Dl), then in the world (Pw, Dw).
        CVec4 Pl = TransformPoint(R, CVec4(list[i].pos.v));
        CVec4 Dl = TransformDirection(R, CVec4(list[i].dir.v));
        CVec4 Pw;                                   // must be declared, then assigned
        Pw = TransformPoint(M, Pl);
        CVec4 Dw;
        Dw = TransformDirection(M, Dl);
        CVec4 col1 = FxRandInRange(range1, rnd);
        CVec4 pos1 = Vec4Add(Pw, Dw * 0.08f);
        pool->Add(*(const RwV3d *)&pos1, col1, 800.0f, flame.intensity, flame.intensity * 0.5f);
        CVec4 col2 = FxRandInRange(range2, rnd);
        CVec4 pos2 = Vec4Add(Pw, Dw * 0.14f);
        pool->Add(*(const RwV3d *)&pos2, col2, 400.0f, flame.intensity * 0.5f, flame.intensity * 0.25f);
        CVec4 col3 = FxRandInRange(range3, rnd);
        CVec4 pos3 = Vec4Add(Pw, Dw * 0.18f);
        pool->Add(*(const RwV3d *)&pos3, col3, 200.0f, flame.intensity * 0.25f, flame.intensity * 0.125f);
    }
}
void __stdcall FxGlowStreak(const CVec4 *a, const CVec4 *b, SFxGlowOwner *owner, const RwV3d *pos, const CVec4 *colour, float size);

// FUNCTION: 0x001879e0
// A glow (FxGlowStreak) for every lamp in one of the model's lists (index: ECarPoints). `a` is the direction to the camera in the
// car's frame.
void __fastcall FxGlowStreaks(int, int index, SFxGlowOwner *owner, SCarDefinition *car, const CVec4 *colour, const CVec4 *a, float size)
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
                    FxGlowStreak(a, &dir, owner, (const RwV3d *)& world, colour, size);
                }
            }
            count--, pt++;
        }
    }
}
void __stdcall FxGlowStreak(const CVec4 *a, const CVec4 *b, SFxGlowOwner *owner, const RwV3d *pos, const CVec4 *colour, float size);

// FUNCTION: 0x00187ac0
// Like FxGlowStreaks, but with one colour for the lamps at the rear of the car (z < 0) and one for the front.
void __fastcall FxGlowStreaksSided(int, int index, SFxGlowOwner *owner, SCarDefinition *car, const CVec4 *colourFront, const CVec4 *colourBack, const CVec4 *a, float size)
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
            FxGlowStreak(a, &dir, owner, (const RwV3d *)&world, colourBack, size);
        } else {
            CVec4 dir;
            dir = pt->dir;
            FxGlowStreak(a, &dir, owner, (const RwV3d *)&world, colourFront, size);
        }
    }
}

// FUNCTION: 0x00187be0
// The glow of one lamp at pos: brightest when the lamp's direction b points at the camera (a), none when it points away.
void __stdcall FxGlowStreak(const CVec4 *a, const CVec4 *b, SFxGlowOwner *owner, const RwV3d *pos, const CVec4 *colour, float size)
{
    float d = b->Dot(*a);
    if (d > 0.0f) {
        CVec4 light = *colour * d;
        owner->pool.Add(*pos, light, 400.0f, size, 0.5f);
    }
}

// First two vectors that nothing reads, an axis without a reader too, and how much higher FxHitCars puts the debris of a shunt.
// Then, from s_glowFlashColour on, the colours of the lamps' glow (red, green, blue): the front lamps flashed and as usual, the brake
// lamps, the rear lamps, the indicators and the reversing lamps.
// Must be vectors with a constructor, in the order of the addresses.
#include "core/vec4init.h"
extern CVec4F g_unread416160, g_unread416170, g_fxAxisY;
CVec4F g_unread416160(491.15646f, 721.33453f, 551.7273f, 301.12344f); // 0x00416160 (this and the next are in world/eventdata.cpp too)
CVec4F g_unread416170(8388608.0f, 8388608.0f, 8388608.0f, 8388608.0f); // 0x00416170
CVec4F g_fxAxisY(0.0f, 1.0f, 0.0f, 0.0f);           // 0x00416180
CVec4F g_fxHitShift(0.0f, 0.5f, 0.0f, 0.0f);             // 0x00416190
static CVec4F s_glowFlashColour(1.5f, 1.5f, 1.5f, 0.0f);        // 0x004161A0
static CVec4F s_glowFrontColour(1.0f, 1.0f, 1.0f, 0.0f);        // 0x004161B0
static CVec4F s_glowBrakeColour(1.4f, 0.0f, 0.0f, 0.0f);        // 0x004161C0
static CVec4F s_glowRearColour(1.1f, 0.0f, 0.0f, 0.0f);        // 0x004161D0
static CVec4F s_glowIndicatorColour(1.0f, 0.9f, 0.0f, 0.0f);        // 0x004161E0
static CVec4F s_glowReverseColour(0.9f, 0.9f, 0.9f, 0.0f);        // 0x004161F0

// FUNCTION: 0x00187c70 DrawCarLightGlow
// The glow of a car's lamps. It grows with the distance from the camera (m_anchor, taken into the car's frame); each bit of the
// car's lights selects a list of lamps, a colour and a size. With sidedIndicators the rear indicators glow red, not amber.
#pragma inline_depth(0)             // the game calls TransformPoint (0x13CA0) out of line
void DrawCarLightGlow(CB3EffectsManager *fx, SCarDefinition *car, unsigned char sidedIndicators)
{
    CMatrix m;
    for (int i = 0; i < 4; i++)
        m.row[i].v = car->m.row[i].v;
    InvertRigid(&m);
    CVec4 a;
    a.v = TransformPoint(m, fx->m_anchor).v;
    float len = a.NormaliseLength();
    float size = len * 0.02f + 1.0f;
    SFxGlowOwner *owner = (SFxGlowOwner *)fx;
    if (car->lights & CARLIGHT_FLASH)
        FxGlowStreaks(0, CAR_POINTS_LAMPS_FRONT, owner, car, (const CVec4 *)&s_glowFlashColour, &a, size * 1.25f);
    else if (car->lights & CARLIGHT_FRONT)
        FxGlowStreaks(0, CAR_POINTS_LAMPS_FRONT, owner, car, (const CVec4 *)&s_glowFrontColour, &a, size);
    if (car->lights & CARLIGHT_BRAKE)
        FxGlowStreaks(0, CAR_POINTS_LAMPS_BRAKE, owner, car, (const CVec4 *)&s_glowBrakeColour, &a, size * 0.75f);
    else if (car->lights & CARLIGHT_REAR)
        FxGlowStreaks(0, CAR_POINTS_LAMPS_REAR, owner, car, (const CVec4 *)&s_glowRearColour, &a, size * 0.5f);
    if (car->lights & CARLIGHT_LEFT) {
        if (sidedIndicators)
            FxGlowStreaksSided(0, CAR_POINTS_LAMPS_SIDE_A, owner, car, (const CVec4 *)&s_glowIndicatorColour, (const CVec4 *)&s_glowRearColour, &a, size * 0.5f);
        else
            FxGlowStreaks(0, CAR_POINTS_LAMPS_SIDE_A, owner, car, (const CVec4 *)&s_glowIndicatorColour, &a, size * 0.5f);
    }
    if (car->lights & CARLIGHT_RIGHT) {
        if (sidedIndicators)
            FxGlowStreaksSided(0, CAR_POINTS_LAMPS_SIDE_B, owner, car, (const CVec4 *)&s_glowIndicatorColour, (const CVec4 *)&s_glowRearColour, &a, size * 0.5f);
        else
            FxGlowStreaks(0, CAR_POINTS_LAMPS_SIDE_B, owner, car, (const CVec4 *)&s_glowIndicatorColour, &a, size * 0.5f);
    }
    if (car->lights & CARLIGHT_REVERSE)
        FxGlowStreaks(0, CAR_POINTS_LAMPS_REVERSE, owner, car, (const CVec4 *)&s_glowReverseColour, &a, size * 0.5f);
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

// The six faces of a body's box, in the order of those directions.
enum EScrapeFace { SCRAPEFACE_MIN_X, SCRAPEFACE_MAX_X, SCRAPEFACE_MAX_Y, SCRAPEFACE_MIN_Y, SCRAPEFACE_MAX_Z, SCRAPEFACE_MIN_Z };

// FUNCTION: 0x00187e40
// The sparks of a body (a car, a loose part or a metal prop) that scrapes along the world, if the ground is one that strikes
// sparks: more of them the faster it moves (tbl is an SFxSpeedRamp). The place of the contact picks the nearest face of its box;
// the sparks start along a line across that face through the contact, pulled 20% towards the middle and much shorter when the
// face does not lie flat on the surface.
void CCollidingBody::SpawnBodyScrapeSparks(int fxArg, const void *tblArg)
{
    CVehicle *car = (CVehicle *)this;   // its members behind +0x220 only for a car
    CVec4 contact, normal, carPlace;    // must be copied through `.v`
    const SFxSurface *surf = FxSurface(car->m_contactSurface & 0xFF);
    contact.v = car->m_contactPoint.v;
    normal.v = car->m_contactNormal.v;
#define FX_CARMAT (*(const CMatrix **)&car->m_matrix)   // must be read again at each use
    carPlace.v = FX_CARMAT->row[3].v;
    CVec4 vel;
    vel.v = ((const CPlayerCar *)car)->VelocityAt(&contact).v;
    float speed = vel.Length();
    bool crashed = (bool &)car->m_crashed;
    if (!surf->bodySparks)
        return;
    // How many sparks in this frame, by the speed.
    // tbl must be declared here, not at the top, and frameTime must be read before the test of tbl[0].
    CB3EffectsManager *effects = (CB3EffectsManager *)fxArg;
    float frameTime = effects->m_frameTime;
    const float *tbl = (const float *)tblArg;
    if (tbl[0] >= speed)
        return;
    float number;
    if (speed >= tbl[1])                // frameTime must be multiplied in each arm
        number = frameTime * tbl[3];
    else
        number = frameTime * ((speed - tbl[0]) / (tbl[1] - tbl[0]) * (tbl[3] - tbl[2]) + tbl[2]);
    if (0.0f >= number)
        return;
    int driverKind = car->m_driverKind;
    float height;                       // of the contact above the ground, only known for a racer's car
    if (driverKind > 0 && driverKind <= 3)
        height = contact.y - car->m_def->m.row[3].y + car->m_damage->groundDist;
    else
        height = 0.0f;
    // The face of the box that is nearest to the contact, of those on the contact's side of the middle.
    float best = 1000.0f;
    SFxBodyBox box;                     // must be one struct, with `face` set between its corners
    box.max.v = car->m_boxMax.v;
    int face = 0;
    box.min.v = car->m_boxMin.v;
    const CMatrix &inv = car->m_invMatrix;
    CVec4 localContact;
    localContact = TransformPoint(inv, contact);        // must be assigned, not constructed
#define FX_PLANE(k) (*(const CVec4 *)&effects->m_axes[k])   // must go through `effects` at each use
    float contactAlong[6], faceAlong[6];    // how far out the contact and the face lie in each direction
    FxPlaneDots(contactAlong, localContact, &FX_PLANE(0));
    faceAlong[SCRAPEFACE_MAX_X] = Abs(box.max.x);   // must be Abs, not fabsf
    faceAlong[SCRAPEFACE_MIN_X] = Abs(box.min.x);
    faceAlong[SCRAPEFACE_MAX_Y] = Abs(box.max.y);
    faceAlong[SCRAPEFACE_MIN_Y] = Abs(box.min.y);
    faceAlong[SCRAPEFACE_MAX_Z] = Abs(box.max.z);
    faceAlong[SCRAPEFACE_MIN_Z] = Abs(box.min.z);
    for (int i = 0; i < 6; i++) {
        if (contactAlong[i] > 0.0f) {
            float distance = Abs(contactAlong[i] - faceAlong[i]);
            if (best > distance) {
                face = i;
                best = distance;
            }
        }
    }
    // 1 when that face lies flat on the surface.
    CVec4 localNormal;
    localNormal = TransformDirection(inv, normal);
    CVec4 inward = -FX_PLANE(face);
#undef FX_PLANE
    float flatness = localNormal.Dot(inward);
    // The line across the face.
    CVec4 end1, end2;
    switch (face) {
    // Must stay six separate arms, each with its fixed coordinate in a local.
    case SCRAPEFACE_MIN_X: {
        float x = box.min.x;
        end1.x = x; end1.y = localContact.y; end1.z = box.min.z;
        end2.x = x; end2.y = localContact.y; end2.z = box.max.z;
        break;
    }
    case SCRAPEFACE_MAX_X: {
        float x = box.max.x;
        end1.x = x; end1.y = localContact.y; end1.z = box.min.z;
        end2.x = x; end2.y = localContact.y; end2.z = box.max.z;
        break;
    }
    case SCRAPEFACE_MAX_Y: {
        float y = box.max.y;
        end1.x = localContact.x; end1.y = y; end1.z = box.min.z;
        end2.x = localContact.x; end2.y = y; end2.z = box.max.z;
        break;
    }
    case SCRAPEFACE_MIN_Y: {
        float y = box.min.y;
        end1.x = localContact.x; end1.y = y; end1.z = box.min.z;
        end2.x = localContact.x; end2.y = y; end2.z = box.max.z;
        break;
    }
    case SCRAPEFACE_MAX_Z: {
        float z = box.max.z;
        end1.x = box.min.x; end1.y = localContact.y; end1.z = z;
        end2.x = box.max.x; end2.y = localContact.y; end2.z = z;
        break;
    }
    case SCRAPEFACE_MIN_Z: {
        float z = box.min.z;
        end1.x = box.min.x; end1.y = localContact.y; end1.z = z;
        end2.x = box.max.x; end2.y = localContact.y; end2.z = z;
        break;
    }
    }
    // Into the world, and towards the middle of the car. The two ends must be changed in place.
    end1 = TransformPoint(*FX_CARMAT, end1);
    end2 = TransformPoint(*FX_CARMAT, end2);
#undef FX_CARMAT
    CVec4 line;
    end1 += Vec4Sub(carPlace, end1) * 0.2f;
    end2 += Vec4Sub(carPlace, end2) * 0.2f;
    float lengthShare = flatness * flatness;
    lengthShare = lengthShare * lengthShare;
    line.v = _mm_sub_ps(end2.v, end1.v);
    line *= lengthShare;
    // It starts at the end that is nearer to the surface.
    CVec4 start;
    if (line.Dot(normal) > 0.0f) {      // must be CVec4::Dot, not FxDot3
        start = end1;
    } else {
        start = end2;
        line = FxNegate(line);
    }
    if (car->m_driverKind == DRIVERKIND_LOCAL)
        start = FxPlacePos(car, &start);
    SpawnSparkBurst(&vel, (CB3EffectsManager *)effects, &start, &line, number, height, crashed);
}

// FUNCTION: 0x00188600 SpawnImpactSparks
// The sparks of a hit between two things: their number from the faster of the two (tbl is an SFxSpeedRamp), times `factor`.
void __stdcall SpawnImpactSparks(void *arg, const CVec4 *place, const CVec4 *vel1, CVec4 *vel2, const char *tbl, float height, float factor,
                                 bool crashed)
{
    const float *ramp = (const float *)tbl;
    float speed = Sqrt(MaxF(LengthSq(*vel1), LengthSq(*vel2)));
    float dt = ((CB3EffectsManager *)arg)->m_frameTime;
    float number;
    if (ramp[0] >= speed)
        number = 0.0f;
    else if (speed >= ramp[1])
        number = ramp[3] * dt;
    else
        number = ((speed - ramp[0]) / (ramp[1] - ramp[0]) * (ramp[3] - ramp[2]) + ramp[2]) * dt;
    FxSpawnImpact(crashed, arg, place, vel1, vel2, &g_vecUp, number * factor, height);
}

// FUNCTION: 0x00188720
// Starts the bluish white flash over the whole screen (0.8 s) if none runs.
void StartScreenFlash(CScreenFlash *t)
{
    if (t->m_mode == CScreenFlash::FLASH_NONE) {
        t->m_time = 0.0f;
        t->m_mode = CScreenFlash::FLASH_BLUISH;
        t->m_duration = 0.8f;
    }
}

extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00

// FUNCTION: 0x0018ab50?SpawnFireBurst@SFxFireSys@@QAEXPBUCVec4@@00@Z
// The burst of fire under a wreck that was thrown up (DoRamSmoke): 16 particles of type 22, orange at first and
// then smoke, start in a flat ring around `centre` and are drawn in towards it, some with a part of the wreck's velocity `vel`, within
// 0.06 s.
void SFxFireSys::SpawnFireBurst(const CVec4 *centre, const CVec4 *up, const CVec4 *vel)
{
    float epoch = g_fxEpoch;            // 0x0060DF78; must be read first
    static SFxFlameTune s_tune =        // 0x0041A570 (.data)
        { 22, 16, 0.5f, 2.5f, 0.1f, 0.2f, 0.0f, 0.0f, 0.0f, 0.4f, -1.5f, 0.0f, 0.0f, 0.4f, 0.06f, 0.0f, 1.0f, true };
    const SFxFlameTune &tune = s_tune;
    CVec4 dirHi, dirLo;                 // w left unset: the game never writes it
    dirHi.x = 0.5f; dirHi.y = 0.5f; dirHi.z = 0.5f;
    dirLo.x = -0.5f; dirLo.y = 0.005f; dirLo.z = -0.5f;
    SFxRandRange dirRange;              // box for the outward direction
    dirRange.base = dirLo;
    dirRange.scale.v = _mm_sub_ps(dirHi.v, dirLo.v);
    CVec4 radiusHi, radiusLo;
    radiusHi.x = tune.dirHiXZ; radiusHi.y = tune.dirY * tune.dirHiXZ; radiusHi.z = tune.dirHiXZ;
    radiusLo.x = tune.dirLoXZ; radiusLo.y = tune.dirLoXZ * tune.dirY; radiusLo.z = tune.dirLoXZ;
    SFxRandRange radiusRange;           // how far out along it, per axis: flat
    radiusRange.base = radiusLo;
    radiusRange.scale.v = _mm_sub_ps(radiusHi.v, radiusLo.v);
    CVec4 lookHi, lookLo;
    lookLo.w = epoch;                   // must be set before pushHi/pushLo
    CVec4 pushHi, pushLo;
    pushHi.x = tune.sideHalf; pushHi.y = tune.sideYHi; pushHi.z = tune.sideHalf;
    pushLo.x = -tune.sideHalf; pushLo.y = tune.sideYLo; pushLo.z = -tune.sideHalf;
    SFxRandRange pushRange;             // small random push on the velocity
    pushRange.base = pushLo;
    pushRange.scale.v = _mm_sub_ps(pushHi.v, pushLo.v);
    CRandom *rng = &m_rng;
    CParticleType *streak = &g_effectsManager.particleTypes[tune.streak];
    lookHi.x = tune.lifeXHi; lookHi.y = tune.lifeYHi; lookHi.z = tune.lifeZ; lookHi.w = tune.lifeSpan + epoch;
    lookLo.x = tune.lifeXLo; lookLo.y = tune.lifeYLo; lookLo.z = -tune.lifeZ;
    SFxRandRange lookRange;             // (up weight, vel weight, spin, time)
    lookRange.base = lookLo;
    lookRange.scale.v = _mm_sub_ps(lookHi.v, lookLo.v);
    int n = tune.count;
    do {
        CVec4 look, dir;
        look = RandVec4InRange(rng, &lookRange);
        dir = RandPointInRange(rng, &dirRange);
        dir.Normalise();
        float between = FxRand(rng);
        CVec4 radius;
        radius.v = _mm_add_ps(radiusRange.base.v, (radiusRange.scale * between).v);
        CVec4 place;                    // first from the centre, below in the world
        place.v = _mm_mul_ps(dir.v, radius.v);
        CONV_EXPOSE(place);
        CVec4 push;
        push = RandPointInRange(rng, &pushRange);
        // The three factors must be copied out first. outWeight is negative: inwards.
        float outWeight = tune.outScale, upWeight = look.x, velWeight = look.y;
        CVec4 velocity;
        velocity.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(push.v, _mm_mul_ps(place.v, _mm_load1_ps(&outWeight))),
                                           _mm_mul_ps(up->v, _mm_load1_ps(&upWeight))),
                                _mm_mul_ps(vel->v, _mm_load1_ps(&velWeight)));
        place.v = _mm_add_ps(place.v, centre->v);
        StreakAddSegment(streak, place, velocity, look.w, tune.segInner, tune.segWidth, 1.0f, 1.0f, look.z, true, tune.second);
    } while (--n);
}

#ifdef B3_WHOLE_PROGRAM
// Not in the game: takes the addresses of 0x181780, 0x184BE0 and 0x1871E0, so that the compiler keeps the normal
// calling convention for them, as the game has it.
void LinkOnly_FxMemberPins(void (CVehicle::**fire)(CB3EffectsManager *, float),
                           void (CVehicle::**sub)(CB3EffectsManager *, SFxLighting),
                           void (CB3EffectsManager::**exhaust)(CRacer *))
{
    *fire = &CVehicle::DoVehicleFire;
    *sub = &CVehicle::DoRamSmoke;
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
