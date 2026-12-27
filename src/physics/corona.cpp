// The effects manager (CB3EffectsManager) and what it draws: sparks, steam, smoke, glass, skid and scrape marks of
// the cars, the boost flames and the glow (corona) of their lights. See include/physics/corona.h.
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
#include "core/rdataconst.h"            // g_k3A1248 (pi/180)
#include "audio/trackaudio.h"
#include "vehicle/playercar.h"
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

// 0x17E490: the third column of the placement's rotation,
// from the quaternion scaled by sqrt(2).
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
// The velocity of a hit entity: kind 3 scales its direction by the car's speed; the car kinds ask the car
// for its velocity at p; anything else gives zero (w is left as it was).
CVec4 __stdcall FxHitVelocity(SFxHitEnt *e, const CVec4 *p)
{
    CVec4 vel;
    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = 0.0f;
    unsigned char k = e->kind;
    if (k == 3) {
        float speed = *(float *)((char *)e->car + 0xC4);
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
// Where to place an effect of a car: pos itself, or, when the car's player has flag 0x20 set and pos lies ahead of the
// car's middle, one unit further back.
CVec4 FxPlacePos(SFxPlaceCar *car, const CVec4 *pos)
{
    if (g_playerFlows[car->m_racer->progress.playerIndex].m_flags & 0x20) {
        CVec4 local;
        local = TransformPoint(car->m_70, *pos);
        if (local.z > 0.0f) {
            float s = -1.0f;
            CVec4 r;
            r.v = _mm_add_ps(pos->v, (car->m_matrix->row[2] * s).v);
            return r;
        }
    }
    return *pos;
}
// One of the 24 sprite layers at fx+0x90 (stride 0x100): two particle windows and a texture.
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
    float              m_bc;            // +0xBC
    char               padC0[0xF4 - 0xC0];
    int                m_f4;            // +0xF4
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
    float               m_poolArg;      // +0x64578
    char                pad6457C[8];
    unsigned            m_64584;        // +0x64584
};
extern int g_fxMemOff[10];              // 0x003F731C..0x003F7340 (-1 until first use)
#define g_hudTextures IN_OBJECT(g_game, 0x2ae40, CTexDict **)  // 0x004D1FE0 (hud/hudwidget.h)

static __forceinline CVec4 FxEnvColour() { return *(const CVec4 *)&g_environment.m_pad00[0x60]; }

struct SFxSparkSetup                    // a CSparkPool seen from its set-up code (stride 0xE150)
{
    char               pad0000[0xE10C];
    char               padE10C[4];
    const SFxSparkDef *def;             // +0xE110
    char               padE114[0xE11C - 0xE114];
    int                m_e11c;          // +0xE11C
    float              size;            // +0xE120
    char               padE124[4];
    int                m_e128;          // +0xE128
    int                m_e12c;          // +0xE12C
    float              colA[4];         // +0xE130
    float              colB[4];         // +0xE140
};
struct SFxConstructView
{
    float              m_00, m_04;      // +0x00
    int                m_08;            // +0x08
    SFxList            lists[3];        // +0x0C
    CShapeParticlePool pools[4];        // +0x30
    char               layers[24][0x100];   // +0x90 (CStreak)
    SFxSparkSetup      sparks[4];       // +0x1890 (CSparkPool, stride 0xE150)
    SFxTrailSlot       trails[6];       // +0x39DD0
    char               pad3A370[0x5AD70 - 0x3A370];
    void              *m_ad70;          // +0x5AD70
    char               pad5AD74[4];
    int                m_ad78;          // +0x5AD78
    char               pad5AD7C[0x5B9A4 - 0x5AD7C];
    int                m_b9a4;          // +0x5B9A4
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
// The object's one-time set-up (trail memory, scrape
// manager, list windows into the shared particle array, shape pools, layers, spark and trail
// defaults, direction table).
void CB3EffectsManager::Construct()
{
    SFxConstructView *f = (SFxConstructView *)this;
    g_trailMemoryUsed = 0;
    AllocTrailMemory();
    int *cap = &f->m_ad78;              // must be written through a pointer
    *cap = 0x80;
    f->m_ad70 = (char *)f + 0x5AD7C;
    g_trailRng.b = 0x02B9D6F8;
    g_trailRng.a = (int)0xFD462907;
    f->m_b9a8 = -1;
    f->m_b9a4 = 0;
    ((CScrapeMgr *)f->scrapeMgr)->CScrapeMgr::CScrapeMgr();
    int n = g_fxListNext;
    f->m_08 = 0;
    f->m_00 = 0.0f;
    f->m_04 = 0.0f;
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
        s.m_e128 = s.def->m_04;
        s.m_e12c = s.def->m_08;
        s.size = s.def->size * 1.75f;
        s.m_e11c = *(const int *)&s.def->m_44;      // the float's bits, copied through a register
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
// CB3EffectsManager::Init: resets every pool and list, the ambient tint from the environment, the
// textures, and seeds the generators.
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
    f->m_poolArg = 0.0f;
    f->m_64584 = 0;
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
            list.items[i].m_0c = 0.0f;
        list.start = 0;
        f->listTex[l] = g_hudTextures->Find(g_fxListInfo[l].texture);
    }
    for (int p = 0; p < 4; p++) {
        CShapeParticlePool &pool = f->pools[p];
        for (unsigned i = 0; i < (unsigned)pool.maxParticles; i++) {
            *(float *)((char *)pool.particles + i * 0x60 + 0x30) = -9999.0f;
            *(float *)((char *)pool.particles + i * 0x60 + 0x34) = -9999.0f;
        }
        pool.next = 0;
    }
    for (int n = 0; n < 24; n++) {
        SFxLayer &y = f->layers[n];
        y.texture = g_hudTextures->Find(y.cfg->name);
        for (unsigned i = 0; i < y.a_count; i++)
            y.a_items[i].m_0c = -9999.0f;
        y.a_last = y.a_count - 1;
        y.a_one = 1.0f;
        int *as = &y.a_src;
        *as = y.m_f4;
        float *an = &y.a_neg;
        *an = -9999.0f;
        for (unsigned i = 0; i < y.b_count; i++)
            y.b_items[i].m_0c = -9999.0f;
        y.b_last = y.b_count - 1;
        float *bo = &y.b_one;
        *bo = 1.0f;
        y.b_neg = -9999.0f;
        y.b_src = y.m_f4;
        y.m_bc = 0.0f;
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

// Fields of the effects object that 0x17F290 maintains (offsets from the code).
struct SFxFrameView
{
    char     pad00[0x64570];
    float    m_wobbleA;                 // +0x64570
    float    m_wobbleB;                 // +0x64574
    float    m_time;                    // +0x64578 (seconds, advanced elsewhere)
    float    m_dt;                      // +0x6457C
    float    m_invDt;                   // +0x64580
    unsigned m_frame;                   // +0x64584
};

// FUNCTION: 0x0017f290
// CB3EffectsManager::EndUpdate: latches the frame time (and its inverse), counts the frame, derives
// two sinusoidal wobble values from the running time (27.07 and 21.05 degrees per second) and
// updates the skid and scrape managers.
void CB3EffectsManager::EndUpdate()
{
    SFxFrameView *v = (SFxFrameView *)this;
    v->m_dt = g_frameTime;
    v->m_invDt = 1.0f / v->m_dt;
    float a = v->m_time * 21.0526314f;
    v->m_frame++;
    a = a * g_k3A1248;
    float wb = Sin(a);
    float c = v->m_time * 27.0676689f;
    c = c * g_k3A1248;
    v->m_wobbleA = Sin(c);
    v->m_wobbleB = wb;
    ((CSkidMgr *)skidMgr)->Update();
    ((CScrapeMgr *)scrapeMgr)->Update();
}
extern float g_breakerRandScale;        // 0x0054F46C (fx/fxtypes.h)

// ---- 0x17F360: per-frame update of the spark system and the 24 wobbling points ----
void __stdcall UpdateSparks(SSparkParticle *sparks, float dt);          // 0x18AF90 (firesparks.cpp)
struct SFxWobbleDef { char pad00[0x48]; float scale; };                 // +0x48
struct SFxWobbleSlot                                                    // stride 0x100, first one at fx+0xC0
{
    char          pad00[0x0C];
    SFxWobbleDef *def;                                                  // +0x0C
    char          pad10[0x60];
    CVec4         v;                                                    // +0x70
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

// A car body's box, as the car record holds it (+0x1D0 / +0x1E0).
struct SFxBodyBox { CVec4 lo, hi; };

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
// CB3EffectsManager::Update: steps the sparks, latches the world time and stamps it on 3x8 slots whose
// x/z get the wobble scaled by their def; then advances the additive generator.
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
    // The CRandom::Int step in place: the game stores a, b and re-reads a for the copy at +0x64550
    CRandom *rng = (CRandom *)((char *)this + 0x64558);
    rng->a = (rng->a << 16) + (rng->a >> 16) + rng->b;
    rng->b += rng->a;
    *(int *)((char *)this + 0x64550) = rng->a;
}

// FUNCTION: 0x0017f670
// Anchors the effects 2 units behind the current view's placement and empties the lists.
void CB3EffectsManager::ResetAnchor()
{
    CViewTarget *t = g_graphicsManager.m_currentView->m_target;
    CVec4 dir = PlacementDirection(t->m_placement);
    m_anchor.v = _mm_add_ps(t->m_placement.pos.v, (dir * -krCoronaBehind).v);
    for (int l = 0; l < 3; l++)
        lists[l].start = 0;
}

// FUNCTION: 0x0017f6e0 ClearLists
// Zeroes the m_0c field of every particle in the three lists' live windows.
void CB3EffectsManager::ClearLists()
{
    for (int l = 0; l < 3; l++) {
        SFxList &list = lists[l];
        unsigned short s = list.start;
        SFxParticle *p = list.items + s;
        unsigned short d = list.end - list.start;
        while (d--) {
            p->m_0c = 0.0f;
            p++;
        }
    }
}

// FUNCTION: 0x0017f730
// Per-car update: the crash particles while the car is live (m_68), then the boost flame glow unless
// the car is flagged out (m_crashing).
void CB3EffectsManager::UpdateRaceCarEffects(SFxCar *car)
{
    CONV_STACK(car);
    if (car->m_68)
        DrawCarLightGlow(this, car->m_10, car->m_1900);
    if (!car->m_crashing)
        DrawBoostFlameGlow(car);
}

void BeginShapeParticleDraw();                  // 0x3C2A0
void EndShapeParticleDraw();                    // 0x3C790
// DrawShapePool (0x3C390: pool in EDI, time on the stack, caller-pop) comes from render/shapeparticles.h.

// FUNCTION: 0x0017f770
// Draws the mesh particles, the skid marks and (unless the HUD is hidden for the view) the scrapes.
void CB3EffectsManager::Render(int view)
{
    // g_graphicsManager+0x64: byte flag, set while the 3D scene is being drawn (its field name is not known yet).
    if (*((bool *)&g_graphicsManager + 0x64)) {
        BeginShapeParticleDraw();
        for (int i = 0; i < 4; i++)
            DrawShapePool(&pools[i], m_poolArg);
        EndShapeParticleDraw();
        ((CSkidMgr *)skidMgr)->Render();
        if ((&g_hudHidden)[view * 0x27E0])
            ((CScrapeMgr *)scrapeMgr)->Render();
    }
}

// ---- 0x17FB10: crash sparks along the car's wheel lines ----
// The car and effects record as 0x17FB10 reads them.
struct SFxLineBlock
{
    char          pad00[0xE80];
    float         f[7];                 // +0xE80 .. +0xE98: two anchor triples (+0xE80 and +0xE90)
    char          padE9C[0x168C - 0xE9C];
    SFxGlowPoint *pts;                  // +0x168C
    char          pad1690[0x16B6 - 0x1690];
    unsigned char count;                // +0x16B6
};
struct SFxLineRacer { char pad00[0x18FA]; char m_crashing; };   // +0x18FA
struct SFxLineDef { CMatrix m; SFxLineBlock *block; };    // matrix at +0, block at +0x40
struct SFxLineCar
{
    char           pad00[0xB0];
    CVec4          vel;                 // +0xB0
    char           padC0[0x215 - 0xC0];
    unsigned char  driverKind;               // +0x215
    char           pad216[0xCC0 - 0x216];
    SFxLineDef    *def;                 // +0xCC0
    char           padCC4[0x13F4 - 0xCC4];
    SFxLineRacer  *racer;               // +0x13F4
};
struct SFxLineFx
{
    char     pad00[0x6457C];
    float    m_dt;                      // +0x6457C
    char     pad64580[0x64588 - 0x64580];
    char     flags[1];                  // +0x64588 (one byte per point, passed on by address)
};

// FUNCTION: 0x0017fb10 FxWheelLineSparks
// Sparks along the lines a car's wheels sweep this frame: three anchors transformed by the car matrix for
// the car in state 1, else one per listed point.
void __stdcall FxWheelLineSparks(CB3EffectsManager *fxArg, SFxCrashCarEx *carArg)
{
    // Must have no CONV_STACK on the parameters.
    SFxLineFx *fx = (SFxLineFx *)fxArg;
    const SFxLineCar *car = (const SFxLineCar *)carArg;
    const SFxLineRacer *racer = car->racer;
    if (racer->m_crashing)
        return;
    unsigned char state = car->driverKind;
    int kind = (state != 1) + 0x12;
    CVec2 uv(0.0f, krHalfFrame);
    const SFxLineDef *def = car->def;
    CMatrix m;
    m = def->m;
    CVec4 pos, dir, pt, old, step;      // must be shared by both arms
    if (state == 1) {
        const SFxLineBlock *block = def->block;     // `racer` and `block` must stay named
        const float *e = &block->f[0];              // the body's box: e[0..2] one corner, e[4..6] the other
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
        const SFxLineBlock *b = (*(const SFxLineDef *const MATCH_VOLATILE *)&car->def)->block;
        const SFxGlowPoint *p = b->pts;
        unsigned char count = b->count;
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

// The car and effects record as 0x17FFF0 reads them.
struct SFxTrailBlock { char pad00[0x18]; float m_18; char pad1C[0xE80 - 0x1C]; float m_e80; char padE84[0xC]; float m_e90, m_e94, m_e98; };
struct SFxTrailDef   { CMatrix m; SFxTrailBlock *block; };           // the car def: matrix at +0, block at +0x40
struct SFxTrailDmg   { char pad00[0x49C]; float heat; };             // +0x49C
struct SFxTrailRacer { char pad00[0x18FA]; char m_crashing; };           // +0x18FA
struct SFxTrailSmokeCar
{
    char           pad00[0xB0];
    CVec4          vel;                                              // +0xB0 (w = speed)
    char           padC0[0x215 - 0xC0];
    unsigned char  driverKind;                                            // +0x215
    char           pad216[0xCC0 - 0x216];
    SFxTrailDef   *def;                                              // +0xCC0
    SFxTrailDmg   *dmg;                                              // +0xCC4
    char           padCC8[0x13F4 - 0xCC8];
    SFxTrailRacer *racer;                                            // +0x13F4
};
struct SFxTrailFx
{
    char     pad00[0x64558];
    CRandom  rng;                                                    // +0x64558
    char     pad64560[0x64578 - 0x64560];
    float    m_time;                                                 // +0x64578
    float    m_dt;                                                   // +0x6457C
};

// FUNCTION: 0x0017fff0 SpawnCrashSmokeTrail
// The crash smoke trail of a fast car: from the transformed trail anchor, a point per generator
// round is added to the fx trail pool, drifting along the car's row 0 with a random velocity
// that carries the car's own.
void __stdcall SpawnCrashSmokeTrail(CB3EffectsManager *fxArg, SFxCrashCarEx *carArg)
{
    SFxTrailFx *fx = (SFxTrailFx *)fxArg;
    const SFxTrailSmokeCar *car = (const SFxTrailSmokeCar *)carArg;
    if (1 == car->driverKind) {
        if (car->racer->m_crashing)
            return;
        // Must be constants of the function (as in five more functions of this file: 0x3B03E4-0x3B0408).
        static const float kSmokeMinSpeed = 8.938889f;      // 0x003B0408 krLowSparkMaxSpeed's value, 20 mph
        static const float kSmokeMaxSpeed = 62.572224f;     // 0x003B0404 140 mph
        static const float kSmokeMaxRate = 210.0f;          // 0x003B0400
        float speed = car->vel.w;
        if (kSmokeMinSpeed > speed)
            return;
        float k;
        if (kSmokeMaxSpeed > speed)
            k = (speed - kSmokeMinSpeed) * 1.6780609f + 120.0f;
        else
            k = kSmokeMaxRate;
        CMatrix m;
        float n = fx->m_dt * k;
        CVec4 p;
        m = car->def->m;
        const CVec4 *q = (const CVec4 *)((char *)car->def->block + 0xe80);
        k = q[1].z * g_k3A69B8;
        float py = q[1].y;
        p.x = q[1].x;
        p.y = py;
        p.z = k;
        p = TransformPoint(m, p);
        CVec4 d = m.row[0] * (q[0].x - q[1].x);
        p.v = _mm_add_ps(p.v, (d * g_k3B1B54).v);
        d *= g_k3A5600;
        p.y -= car->def->block->m_18 * 0.5f;
        float h = car->dmg->heat + m.row[3].y - p.y;
        CVec4 vel;
        vel = car->vel;
        int count = (int)n;
        if (count <= 0)
            return;
        d *= g_k3B168C[0] / n;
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
            sc = scaled + g_k3A5600;
            v.v = _mm_add_ps(v.v, (vel * sc).v);
            CTrail *trail = (CTrail *)((char *)fx + 0x39DD0);
            trail->AddPoint(p, v, h, fx->m_time, false);
            p.v = _mm_add_ps(p.v, d.v);
            h = d.y + h;
        } while (--count);
    }
}

// FUNCTION: 0x001803c0 ?UpdateEffects@SFxCrashCarEx@@
// Matrix-carrying variant of FxCrashUpdate: with a racer matrix the wheel effect gets the car matrix
// times it; the points are updated either with the crashing-vehicle effect or the racer's.
void SFxCrashCarEx::UpdateEffects(CB3EffectsManager *fx)
{
    bool wet = crashed;
    SFxDamage *dmg = damage;
    const CMatrix *mp = 0;
    SFxPoints pts;
    FxPoints180650((const float *)(def + 0x5C), &pts);
    char sel;
    if (driverKind == 1)
        sel = slot->m_playerIndex;
    else
        sel = -1;
    int flip = fx->m_64584 & 1;
    CMatrix m;
    if (racer->m_atReplayPlace) {
        m = invMatrix * racer->m_replayMatrix;
        mp = &m;
    }
    for (int i = 0; i < numWheels; i++) {
        int wheel = i ^ flip;
        if (dmg->wheelState[wheel] != 3)
            FxWheelEffect(fx, (SFxCrashCar *)this, wheel, mp, &pts, wet, sel);
    }
    if (wet)
        FxUpdatePoints(fx, (SFxCrashCar *)this, &pts);
    else
        SpawnDamageSteam(racer, fx, &pts);
    // racer->m_16c4 < 0.1f (0x3A69C4); must be the intrinsic compare, not a plain `<`.
    if (_mm_comigt_ss(_mm_set_ss(g_k3A69C4), _mm_set_ss(racer->m_16c4))) {
        FxWheelLineSparks(fx, this);
        SpawnCrashSmokeTrail(fx, this);
    }
}

// FUNCTION: 0x00180520 FxCrashUpdate
// Per-car crash update: refreshes the car's wheel points, runs the wheel effect for each wheel whose
// state is not 3 (the wheel order flips with bit 0 of a counter), updates the crashing-vehicle
// effect points and kicks the sound manager.
void FxCrashUpdate(CB3EffectsManager *fx, SFxCrashCar *car)
{
    SFxDamage *dmg = car->damage;
    SFxPoints pts;
    FxPoints180650((const float *)(car->def + 0x5C), &pts);
    int flip = fx->m_64584 & 1;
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

// FUNCTION: 0x00180650 ?FxPoints180650@@YAXPBMPAUSFxPoints@@@Z
// Two blend factors from the pair at src.
inline void FxPoints180650(const float *src, SFxPoints *out)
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

// The racer as 0x180EE0 reads it: its matrix at +0x10 and the smoke-point block it points at.
struct SFxSmokeBlock { char pad00[0x1684]; SFxGlowPoint *pts; char pad1688[0x16B4 - 0x1688]; unsigned char count; };
struct SFxRacerSmoke
{
    char           pad00[0x10];
    CMatrix        m;                                      // +0x10
    SFxSmokeBlock *block;                                  // +0x50
    char           pad54[0x64 - 0x54];
    float          m_64;                                   // +0x64
    char           pad68[0x10BC - 0x68];
    int            m_10bc;                                 // +0x10BC
};

// One wheel effect record of a car (0xC0 bytes each, from car+0x820).
struct SFxWheelRec
{
    CVec4         m_00;                 // +0x00 position this frame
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
    char          flags[4];             // +0xA4 the per-effect fraction bytes
    char          padA8[0xB0 - 0xA8];
    unsigned short kind : 8;            // +0xB0 surface kind
    char          padB2[0xB3 - 0xB2];
    bool          active;               // +0xB3
    char          padB4[0xC0 - 0xB4];
};
typedef char CheckSize_SFxWheelRec[sizeof(SFxWheelRec) == 0xC0 ? 1 : -1];

// The effects object's per-frame fields the wheel code reads.
struct SFxWheelFx { char pad00[0x6457C]; float step; float vscale; };

// FUNCTION: 0x001807c0 ?FxWheelEffect@@YGXPAUCB3EffectsManager@@PAUSFxCrashCar@@HPBUCMatrix@@PAUSFxPoints@@_NC@Z
// Per-wheel crash effects: skid points for the surface the wheel runs on, then the colour fades
// and the spark/smoke streaks along the wheel's last-frame path.
// Must stay as they are: `active` read twice, `t0` in two statements, spin and radius in locals before their product.
void __stdcall FxWheelEffect(CB3EffectsManager *fxArg, SFxCrashCar *car, int wheelIdx, const CMatrix *mat, SFxPoints *pts, bool flag, signed char sel)
{
    SFxWheelFx *fx = (SFxWheelFx *)fxArg;
    SFxWheelRec *w = (SFxWheelRec *)((char *)car + 0x820) + wheelIdx;
    CVec4 off;
    off.x = 0.0f;
    off.y = krWheelLift;
    off.z = 0.0f;
    float scale = 0.0f;
    bool wet = ((unsigned char *)car)[0x215] == 1;
    bool doAdd = w->active;
    bool active = w->active;
    int kind = w->kind;
    const SFxSurfaceKind *sk = &g_fxSurfaceKinds[kind];
    if (doAdd) {
        if (!wet || (g_playerFlows[sel].m_flags & 0x20) == 0 || (wheelIdx != 0 && wheelIdx != 1)) {
            if (kind == 4 || kind == 0xE) {
                FxSkidAddPoint(&w->trail, (CSkidMgr *)((char *)fxArg + 0x3A370), 2, w->pos, w->nrm, mat);
                doAdd = false;
            } else if (kind == 0xB) {
                FxSkidAddPoint(&w->trail, (CSkidMgr *)((char *)fxArg + 0x3A370), 3, w->pos, w->nrm, mat);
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
                FxSkidAddPoint(&w->trail, (CSkidMgr *)((char *)fxArg + 0x3A370), 1, w->pos, w->nrm, mat);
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
    e = Vec4Sub(w->m_00, w->prev);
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
        const CVec4 *up = (const CVec4 *)(((SFxCrashCar *)car)->def + 0x20);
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

// TransformPoint and TransformDirection (core/matrix.h), always expanded: SpawnDamageSteam 0x180EE0 and DoVehicleFire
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
// A steam puff at every point of the racer's smoke list while it is not yet worn out (m_64 < 9) and the
// damage counter is below 9999; the puffs grow with the damage, the intensity peaks mid-way.
void __stdcall SpawnDamageSteam(SFxCrashRacer *racer, CB3EffectsManager *fx, SFxPoints *pts)
{
    CONV_STACK_ASM(fx); CONV_STACK_ASM(pts);    // must stay
    static const float kBurnTime = 9.0f;                // 0x003B03FC (must be the function's own, like the next one)
    static const float kBurnRate = 14.1f;               // 0x003B03F8
    const SFxRacerSmoke *r = (const SFxRacerSmoke *)racer;
    if (r->m_64 >= kBurnTime || r->m_10bc >= 9999)
        return;
    CMatrix m;
    m = r->m;
    float dt = *(float *)((char *)fx + 0x6457C);
    float d = (float)r->m_10bc * 0.00010001f;
    float scale = d * 1.1f + 0.15f;
    float h = 1.0f - d;
    float u = 1.0f - (1.0f - r->m_64 * 0.11111111f) * h;
    float intensity = 1.0f - u * u;
    const SFxSmokeBlock *b = r->block;
    const SFxGlowPoint *pt = b->pts;
    float k = (d * 11.0f + kBurnRate) * dt;
    unsigned char count = b->count;
    static unsigned char s_phase;               // 0x007547D9: how far the last segment got, carried to the next one
    for (; count; count--, pt++) {
        CVec4 pos = FxTransformPointExpand(m, CVec4(pt->pos.v));
        CVec4 vel = FxTransformDirectionExpand(m, CVec4(pt->dir.v)) * scale;
        FxSpawnSteam(10, fx, &pos, &vel, &vel, k, pts, intensity, &s_phase, 0, 0);
    }
}

// The car as 0x181130 reads it: the light direction at +0xB0, the def (matrix at +0, point block at +0x40)
// and the damage record.
struct SFxGlassBlock
{
    char           pad00[0x1678];
    SFxGlowPoint  *lists[2];                               // +0x1678 / +0x167C
    char           pad1680[0x1688 - 0x1680];
    SFxGlowPoint  *glass;                                  // +0x1688
    char           pad168C[0x16B1 - 0x168C];
    unsigned char  count0, count1;                         // +0x16B1 / +0x16B2
    char           pad16B3[0x16B5 - 0x16B3];
    unsigned char  glassCount;                             // +0x16B5
};
struct SFxGlassDef { CMatrix m; SFxGlassBlock *block; char pad44[4]; };
struct SFxGlassCar
{
    char          pad00[0xB0];
    CVec4         m_b0;                                    // +0xB0
    char          padC0[0xCC0 - 0xC0];
    SFxGlassDef  *def;                                     // +0xCC0
    SFxFireDmg   *damage;                                  // +0xCC4
};

// FxDoVehicleGlass must call FxSpawnGlass through this wrapper.
static __forceinline void FxSpawnGlassCall(int kind, unsigned char *tbl, CB3EffectsManager *fx, const CVec4 *pos,
                                           const CVec4 *axis, const CVec4 *vel, float k, const SFxPoints *lighting,
                                           float intensity, bool zero, bool one)
{
    FxSpawnGlass(kind, tbl, fx, pos, axis, vel, k, lighting, intensity, zero, one);
}

// FUNCTION: 0x00181130 ?FxDoVehicleGlass@@YGXPAUCB3EffectsManager@@PAUSFxGlassCar@@PBUSFxPoints@@@Z
// Glass shards (and a second spray of fragments) from the car's glass points, then shards from the
// two per-side point lists.
void __stdcall FxDoVehicleGlass(CB3EffectsManager *fx, SFxGlassCar *car, const SFxPoints *pts)
{
    SFxPoints none;
    none.a = 0.0f;
    none.b = 1.0f;
    CVec4 light;
    light = car->m_b0;
    const SFxGlassDef *def = car->def;
    CMatrix m;
    m.row[0].v = def->m.row[0].v;
    m.row[1].v = def->m.row[1].v;
    m.row[2].v = def->m.row[2].v;
    m.row[3].v = car->def->m.row[3].v;      // must read car->def again
    unsigned char count = car->def->block->glassCount;
    if (count) {
        float inv = 1.0f / (float)count;
        float size = MinF(inv * 180.0f, krLargestSpark);
        static const float kMistShare = 125.0f;         // 0x003B03F4 (must be the function's own)
        float mist = MinF(inv * kMistShare, 40.0f);
        const SFxGlowPoint *pt = car->def->block->glass;
        do {
            CVec4 pos = TransformPoint(m, CVec4(pt->pos.v));
            CVec4 axis = TransformDirection(m, CVec4(pt->dir.v));
            float heat = car->damage->heat;
            float base = ((float *)car->def)[0x34 / 4];
            FxSpawnGlassCall(12, 0, fx, &pos, &axis, &light, size, &none, 1.0f, 1, 1);
            SpawnParticlesAlongLine(&axis, 2, fx, &pos, light * 1.75f, 0, light * 1.75f, mist, (pos.y + heat) - base);
            pt++;
        } while (--count);
    }
    unsigned char c0 = car->def->block->count0;
    unsigned char c1 = car->def->block->count1;
    unsigned char total = c1 + c0;
    if (total) {
        float inv = 1.0f / (float)total;    // must be named: the game divides, then multiplies
        float size = MinF(inv * 100.0f, 25.0f);
        const SFxGlowPoint *pt = car->def->block->lists[0];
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
            pt = car->def->block->lists[1];
            c0 = c1;
        }
    }
}

// FUNCTION: 0x00181610 ?DoVehicleSteam@SFxCrashCarEx@@
// A steam puff at every point of the car's steam list whose damage bit is set.
void SFxCrashCarEx::DoVehicleSteam(CB3EffectsManager *fx, float intensity, const SFxPoints *lighting)
{
    const SFxSteamDef *sd = (const SFxSteamDef *)def;
    CMatrix m;                          // must be copied row by row from `def`, not from `sd`
    m.row[0].v = ((const SFxSteamDef *)def)->m.row[0].v;
    m.row[1].v = ((const SFxSteamDef *)def)->m.row[1].v;
    m.row[2].v = ((const SFxSteamDef *)def)->m.row[2].v;
    m.row[3].v = ((const SFxSteamDef *)def)->m.row[3].v;
    static const float kSteamRate = 9.87f;              // 0x003B03F0 (must be the function's own)
    float k = *(float *)((char *)fx + 0x6457C) * kSteamRate;
    const SFxSteamPts *s = sd->steam;
    const SFxGlowPoint *pt = s->pts;
    unsigned char count = s->count;
    unsigned char mask = ((const SFxSteamDmg *)damage)->mask;
    unsigned char bit = 1;
    static unsigned char s_phase;               // 0x007547D8, as in 0x180EE0
    for (; count; count--, pt++, bit <<= 1) {
        if (mask & bit) {
            CVec4 p;
            p = pt->pos;
            CVec4 pos = TransformPoint(m, p);
            FxSpawnSteam(11, fx, &pos, &g_vecZero4A3830, &g_vecZero4A3830, k, lighting, intensity, &s_phase, 0, 1);
        }
    }
}

// FUNCTION: 0x00181780 ?DoVehicleFire@SFxCrashCarEx@@
// A flame at every point of the car's fire list (bits 4..) whose damage bit is set, until it has burnt out.
void SFxCrashCarEx::DoVehicleFire(CB3EffectsManager *fx, float intensity)
{
    static const float kBurntOut = 1.8f;                // 0x003B03EC (must be the function's own)
    const SFxFireDmg *dmg = (const SFxFireDmg *)damage;
    float heat = dmg->heat;
    if (heat >= kBurntOut)
        return;
    CMatrix m;
    m = ((const SFxFireDef *)def)->m;
    const SFxFirePts *f = ((const SFxFireDef *)def)->fire;
    float y = m.row[3].y - heat;
    const SFxGlowPoint *pt = f->pts;
    unsigned char mask = dmg->mask;
    unsigned char count = f->count;
    unsigned char bit = 0x10;
    for (; count; count--, bit += bit, pt++) {      // must be `bit += bit`, not a shift
        if (mask & bit) {
            CVec4 p;
            p = pt->pos;
            CVec4 pos = FxTransformPointExpand(m, p);
            pos.y = y;
            g_fxFireSys.Spawn(&pos, intensity, *(float *)((char *)fx + 0x6457C));
        }
    }
}

// FUNCTION: 0x00181900 FxUpdatePoints
// The per-point effects of one crashing car: steam and fire by how burnt it is, then whatever the damage
// flags still have pending (sub effect, sparks, glass).
void __stdcall FxUpdatePoints(CB3EffectsManager *fx, SFxCrashCar *car, SFxPoints *pts)
{
    SFxUpdCar *c = (SFxUpdCar *)car;
    SFxCrashCarEx *ex = (SFxCrashCarEx *)car;
    unsigned char bits = c->damage->mask;
    if (bits) {
        if (bits & 0x0F) {
            float t = 14.0f - c->def->speed;
            if (t > 0.01f) {
                t = t * (1.0f / 14.0f);
                float u = 1.0f - t;
                ex->DoVehicleSteam(fx, 1.0f - u * u, pts);
            }
        }
        if (bits & 0xF0) {
            if (8.0f > c->def->speed)
                ex->DoVehicleFire(fx, 1.0f);
        }
    }
    unsigned char flags = c->damage->flags;
    if (flags) {
        if (flags & 6)
            ex->DoBurningSparks(fx, *pts);
        if (flags & 8) {
            SFxCarRows rows;
            rows.a = c->boxMax;
            rows.b = c->boxMin;
            CVec4 v;
            v = c->m_b0;
            v.y = 0.0f;
            rows.StartExplosionFire(&g_fxFireSys, c->matrix, &v);
            c->damage->flags &= 0xF7;
        }
        if (flags & 0x10)
            FxCrashSparks((SFxFlashCar *)car, fx, (const CVec2 *)pts);
        if (flags & 1) {
            c->damage->flags &= 0xFE;
            FxDoVehicleGlass(fx, (SFxGlassCar *)car, pts);
            g_trackAudio.PlayGlassSideOrWindscreen((CCarEntity *)car);
        }
    }
}


// ---- 0x181A80 SpawnSparksAlongLine ----
// The 0x3A3648 table as the spark line sees it (stride 0x38; SFxSteamKind in corona.h names other fields).
struct SFxSparkKind
{
    int   stream;                       // +0x00 streak index (fx + 0x90 + (stream << 8))
    float density;                      // +0x04
    float m08;                          // +0x08
    float m0c, m10, m14, m18, m1c;      // +0x0C
    float m20, m24, sizeMin, sizeMax, m30, m34; // +0x20
};
// FUNCTION: 0x00181a80 SpawnSparksAlongLine
// Spawns streak segments for a spark moving from oldPos to newPos: the number of segments comes from
// the length, fade and kind density (jittered by the effects generator, the fraction carried in
// *flag as a byte); with `b` set the work is done twice, once for each of the two counts.
// Must stay: one block per range, vectors declared first and assigned later, products in named locals.
void __stdcall SpawnSparksAlongLine(int kind, CB3EffectsManager *fxArg, const CVec4 *newPos, const CVec4 *oldPos,
                                    const CVec4 *vel, float length, float fade, const CVec2 *uv,
                                    float width, char *flag, bool a, bool b)
{
    // Must have no CONV_STACK on the parameters.
    const SFxSparkKind *def = &((const SFxSparkKind *)g_fxSteamKinds)[kind];
    SFxTrailFx *fx = (SFxTrailFx *)fxArg;
    CStreak *streak = (CStreak *)((char *)fxArg + 0x90 + (def->stream << 8));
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
    if (n0 + n1 == 0)
        return;
    n0 = Min(n0, 8);
    n1 = Min(n1, 8);
    SFxRandRange rsize, rcol, rpos, rjit;
    float drag = def->m0c, half2 = 0.5f;
    CVec4 up;
    up.v = _mm_setzero_ps();
    up.y = *(float *)((char *)fxArg + 0x64580) * def->m1c * length;
    CVec4 vh;                           // a quarter of the dragged velocity
    {
        CVec4 hi, lo;
        hi.x = def->sizeMax * width;
        hi.y = def->m18;
        hi.z = def->m24;
        lo.x = def->sizeMin * width;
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
                    // A refused segment (too soon after the last one) ends this pass. `at` is the point, `q` its velocity.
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
// Spawns a burst of steam puffs: the number of puffs is the damage-scaled k (jittered by the effects
// generator) times the kind's density, the fractional part going into the caller's byte. Each puff
// is a streak segment whose velocity is zeroA + (zeroB - zeroA) * random, size and alpha drawn from
// three ranges derived from the kind table and the lighting pair.
void __stdcall FxSpawnSteam(int kind, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *zeroA, const CVec4 *zeroB, float k,
                            const SFxPoints *lighting, float intensity, unsigned char *tbl, bool zero, bool one)
{
    const SFxSteamKind *def = &g_fxSteamKinds[kind];
    CStreak *streak = (CStreak *)((char *)fx + 0x90 + (def->stream << 8));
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
    hi.x = def->sizeMax * intensity;
    hi.y = def->m18;
    hi.z = def->m24;
    lo.x = def->sizeMin * intensity;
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
    za = *zeroA;
    SFxRandRange rvel;
    rvel.base = za;
    rvel.scale.v = _mm_sub_ps(zeroB->v, za.v);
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

// A random size: base + scale * (a random number in [0,1)).
struct SFxFloatRange { float base, scale; };

// FUNCTION: 0x001824c0 ?FxSpawnGlass@@
// As FxSpawnSteam, for the glass shards: the velocity is drawn from a symmetric box mirrored to the
// side of `axis`, the velocity scale comes from vel, and the shard's size/alpha from a four-vector.
// Must stay: the ranges as {base, scale} pairs, the first box in a block of its own, the velocity summed in steps.
void __stdcall FxSpawnGlass(int kind, unsigned char *tbl, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *axis, const CVec4 *vel,
                            float k, const SFxPoints *lighting, float intensity, bool zero, bool one)
{
    const SFxSteamKind *def = &g_fxSteamKinds[kind];
    CStreak *streak = (CStreak *)((char *)fx + 0x90 + (def->stream << 8));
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
    float lo = def->sizeMin * intensity;
    SFxFloatRange rsize;
    rsize.base = lo;
    rsize.scale = def->sizeMax * intensity - lo;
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

// 0x182920: the effect spawner behind the impact effects.
void __stdcall FxSpawnImpact(bool flag, void *fx, const CVec4 *p, const CVec4 *vel1, const CVec4 *vel2,
                             const CVec4 *up, float scale, float h);

// FUNCTION: 0x00182920 ?FxSpawnImpact@@YGX_NPAXPBUCVec4@@222MM@Z
// The sparks of one impact: int(scale + carry) trail points (seven times the rate when `flag` is
// set, the extra ones drawn big) from around p, drifting between the two contact velocities and
// pushed out of the plane of `up`, then a glass-style spray at 0.6 of the scale.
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
            ((CTrail *)((char *)fx + 0x39DD0))->AddPoint(pos, vel, h, fx->m_time, count > n);
        } while (count != 0);
    }
    SpawnParticlesAlongLine(vel1, 0, (CB3EffectsManager *)fx, p, *vel2, 0, *up, scale * 0.6f, h);
}

// FxBurst182CB0 and SpawnParticlesAlongLine must call CSparkPool::Add (0x43FC0) through this wrapper.
static __forceinline void FxAddSpark(CSparkPool *pool, const RwV3d &pos, const RwV3d &vel, float height, float time)
{
    pool->Add(pos, vel, height, time);
}

// FUNCTION: 0x00182cb0 FxBurst182CB0
// Emits int(rate + carry) trail points (and, on every other random draw, a spark) spread along the segment
// pos .. pos + vel, with random offsets scaled by the length of dir; run twice (the first time at
// seven times the rate) when `big` is set.
void __stdcall FxBurst182CB0(const CVec4 *dir, CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *vel, float rate, float h, bool big)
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
                ((CTrail *)&f->trails[0])->AddPoint(p1, v, height, f->m_poolArg, big);
                f->rng.Int();
                if (f->rng.a & 1) {
                    float r2 = (float)(unsigned)f->rng.Int() * g_breakerRandScale;
                    CVec4 vec2 = Vec4Add(rangeD.base, rangeD.scale * r2);
                    v = RandPointInRange(&f->rng, &rangeC);
                    v += vec2;
                    FxAddSpark(&f->sparks[0].pool, *(const RwV3d *)&p1, *(const RwV3d *)&v, height, f->m_poolArg);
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
// A spray of sparks from around pos along the segment tbl..axis, one spark pool per kind: int(size + carry)
// sparks whose velocities spread from the direction `vel` and are pushed out of its plane. Kind 3 scales the
// spread by the length of `spd`, the others by the length of tbl.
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
// A burst along the segment start..end: four steam puffs, a glass-style spray, then `count` shape
// particles whose positions are spread along the segment and pushed out of the plane of `dir`.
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

// The cue table's sound kind for a car (by its record's byte +2).
static __forceinline int CueKind(const CCueCar *car)
{
    return g_cueTable[car->m_220[2]];
}

// ---- 0x1839E0: the effects' per-frame hit update ----
// The entity slots (0x64B380, 0x30 each) as this pass reads them: kind, dead flag, the car at +0xC.
struct SFxHitSlot { signed char type; char dead; char pad02[0x0A]; CCueCar *car; char pad10[0x20]; };
// The contact cues (0x731FA0, 0x30 each = CTrackCue): the two slots at +0x24/+0x28, live flag +0x2C.
struct SFxCueSlot { char pad00[0x24]; SFxHitSlot *a; SFxHitSlot *b; bool live; char pad2D[3]; };
#define g_fxCueSlots IN_OBJECT(g_world, 0x1235a0, SFxCueSlot (*)[])  // 0x00731FA0
#define g_fxContactCount IN_OBJECT(g_world, 0x1265a0, int *)  // 0x00734FA0
#define g_fxHitSlots IN_OBJECT(g_world, 0x3c980, SFxHitSlot (*)[])  // 0x0064B380
#define g_numEntities IN_OBJECT(g_world, 0x59480, int *)  // 0x00667E80
#define g_fxBurstReqs IN_OBJECT(g_world, 0x1265c0, SFxBurstReq (*)[20])  // 0x00734FC0
void __stdcall FxRacerEffects(CCueCar *car, CB3EffectsManager *fx, bool player);   // 0x185360
void FxTrailSparks(CB3EffectsManager *fx, SFxTrailCar *car);
void __stdcall FxScrapeSparks(CB3EffectsManager *fxArg, SCarBody *car);
void __stdcall FxHitContact(CB3EffectsManager *fx, CTrackCue *cue);
void __stdcall FxSlidingCar(CB3EffectsManager *fxArg, CCueCar *carArg);
void __stdcall FxBurstRequest(CB3EffectsManager *fx, SFxBurstReq *req);

// FUNCTION: 0x001839e0 ?FxUpdateContacts@@YGXPAUCB3EffectsManager@@@Z
// Contact cues -> FxHitContact; every live car slot of kind 0..2/4/6/7 with
// car+0x198 set -> its effect by kind (7 also gets the cue sound and the scrape sparks; 7 always the
// trail sparks); then the pending burst requests.
void __stdcall FxUpdateContacts(CB3EffectsManager *fx)
{
    CONV_STACK(fx);
    SFxCueSlot *c = g_fxCueSlots;
    for (int contacts = g_fxContactCount; contacts; contacts--) {
        if (c->live && !c->a->dead && !c->b->dead)
            FxHitContact(fx, (CTrackCue *)c);
        c++;
    }
    SFxHitSlot *s = g_fxHitSlots;
    for (int n = g_numEntities; n; n--) {
        // s->type must be read at every use, not kept in a local.
        if ((s->type == 2 || s->type == 0 || s->type == 1 || s->type == 4 || s->type == 6 || s->type == 7) && !s->dead) {
            CCueCar *car = s->car;
            if (*(int *)((char *)car + 0x198)) {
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
                    ((SFxHitCar *)car)->HitSound(fx, CueKind(car));
                    break;
                case 7: {
                    unsigned char state = *(unsigned char *)&car->m_2BA;
                    if (state == 0) {               // steady contact: the sound only (0x183B08)
                        g_trackAudio.PlayWheelHit(true, &car->m_matrix->row[3], car->m_hitStrength);
                        break;
                    }
                    if (state == 2)
                        g_trackAudio.PlayPayloadHit((CCarEntity *)car, car->m_hitStrength);
                    else
                        g_trackAudio.PlayBodyPartHit(1, car->m_2B8, &car->m_matrix->row[3], car->m_hitStrength);
                    FxScrapeSparks(fx, (SCarBody *)car);
                    break;
                }
                }
            }
            if (s->type == 7)
                FxTrailSparks(fx, (SFxTrailCar *)s->car);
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

// FxImpact's spray (kinds 3, 5, 6, 8). vel2 must come in by value.
static __forceinline void FxImpactSpray(int kind, SFxImpCar *car, void *arg, const CVec4 &p, const CVec4 &vel1,
                                        __m128 vel2, bool noRacer, bool flag)
{
    float h = p.y - car->def->m_34 + car->dmg->m_groundHeight;
    switch (kind) {
    case 3:
    case 5:
    case 6:
    case 8: {
        float f;
        if (noRacer)
            f = 1.5f;
        else
            f = 1.0f;
        SpawnImpactSparks(arg, &p, &vel1, (CVec4 *)&vel2, (const char *)&g_fxLowSparkSpeeds, h, f, flag);
        break;
    }
    }
}

// The cue sound for a car by its contact state (0: steady at the car's position, 2: crash cue, else the typed one).
static __forceinline void HitCarSound(CCueCar *car, const float &t)
{
    unsigned char state = *(unsigned char *)&car->m_2BA;
    if (state == 0)
        g_trackAudio.PlayWheelHit(false, &car->m_matrix->row[3], t);
    else if (state == 2)
        g_trackAudio.PlayPayloadHit((CCarEntity *)car, t);
    else
        g_trackAudio.PlayBodyPartHit(0, car->m_2B8, &car->m_matrix->row[3], t);
}

// FxHitContact must call the hit effects through these two wrappers.
static __forceinline void CallFxHitCars(const SFxHitSrcB *src, SFxRumbleCar *carA, CB3EffectsManager *fx, SFxRumbleCar *carB)
{
    FxHitCars(src, carA, fx, carB);
}
static __forceinline void CallFxHitEffects(const SFxHitSrc *src, SFxRumbleCar *car, CB3EffectsManager *fx, SFxHitEnt *e)
{
    FxHitEffects(car, src, fx, e);
}

// FxImpact's body (0x184AD0) as an expansion, in FxImpact's (kind-last) parameter order: FxHitContact's
// car-on-car contact is it with kind 8.
static __forceinline void FxImpactBody(SFxImpCar *car, void *arg, const CPlayerCar *car2, const CVec4 *pos, int kind)
{
    bool noRacer = car->racer->m_kind == 0;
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
    FxImpactSpray(kind, car, arg, p, vel1, vel2, noRacer, flag);
}
void __stdcall FxImpact(SFxImpCar *car, void *arg, const CPlayerCar *car2, const CVec4 *pos, int kind);

// FUNCTION: 0x00183bd0 ?FxHitContact@@YGXPAUCB3EffectsManager@@PAUCTrackCue@@@Z
// Picks the lower-kind emitter of a contact as primary and spawns the effect for the pair: kinds 0..2 with
// 0..2 (FxHitCars), with 3/4 (FxHitEffects), with 6 (FxImpact), with 7 (a spray at the contact);
// primary kind 6 with a car (7) only plays the cue sound. Every path then updates the track audio cue.
void __stdcall FxHitContact(CB3EffectsManager *fx, CTrackCue *cue)
{
    CCueEmitter *b = cue->m_b;
    signed char tb = b->m_type;
    CCueEmitter *a = cue->m_a;
    CCueEmitter *p, *s;
    if (a->m_type < tb) {
        p = a;
        s = b;
    } else {
        p = b;
        s = a;
    }
    switch (p->m_type) {
    case 0:
        if (*(unsigned char *)((char *)p->m_car + 0x1550) == 0)
            return;
    case 1:
        if (p->m_type == 1) {
            if (*(unsigned char *)(*(char **)((char *)p->m_car + 0x1550) + 0x1AA0) == 0)
                return;
        }
    case 2: {
        SCarBody *pc = (SCarBody *)p->m_car;
        if (*(char *)((char *)pc->racer + 0x18FB) != 0)
            return;
        switch (s->m_type) {
        case 0:
            if (*(unsigned char *)((char *)s->m_car + 0x1550) == 0)
                return;
        case 1:
            if (s->m_type == 1) {
                if (*(unsigned char *)(*(char **)((char *)s->m_car + 0x1550) + 0x1AA0) == 0)
                    return;
            }
        case 2:
            if (*(char *)(*(char **)((char *)s->m_car + 0x13F4) + 0x18FB) != 0)
                return;
            CallFxHitCars((const SFxHitSrcB *)cue, (SFxRumbleCar *)pc, fx, (SFxRumbleCar *)s->m_car);
            break;
        case 3:
        case 4:
            CallFxHitEffects((const SFxHitSrc *)cue, (SFxRumbleCar *)pc, fx, (SFxHitEnt *)s);
            break;
        case 5:
            break;
        case 6:
            FxImpact((SFxImpCar *)pc, fx, (const CPlayerCar *)s->m_car, &cue->m_pos, CueKind(s->m_car));
            break;
        case 7:
            FxImpactBody((SFxImpCar *)pc, fx, (const CPlayerCar *)s->m_car, &cue->m_pos, 8);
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
            float t = cue->m_t;
            break;
        }
        case 7:
            HitCarSound(s->m_car, cue->m_t);
            break;
        default:
            break;
        }
        break;
    case 7: {
        float t = cue->m_t;
        break;
    }
    default:
        break;
    }
    g_trackAudio.PlayCue(cue);
}

// CInput::JoltSmall / JoltLarge as the game expands them (header inlines; src/game/game_004.cpp).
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

// The rumble tail for one racer of 0x183EF0 (both cars use the same mode-0 tuning).
static __forceinline void FxHitRumble0(float amount, int playerId)
{
    FxJolt(g_fxJoltMode0, playerId, amount * g_fxJoltScale0, g_fxJoltTime0, 0.0f, g_fxJoltFade0, 1);
}

// FUNCTION: 0x00183ef0 ?FxHitCars@@YGXPBUSFxHitSrcB@@PAUSFxRumbleCar@@PAUCB3EffectsManager@@1@Z
// Sparks, steam and rumble for a contact between two cars: like FxHitEffects (0x184590) but the
// height of the contact is averaged over both cars and both racers get a jolt along the relative velocity.
void __stdcall FxHitCars(const SFxHitSrcB *src, SFxRumbleCar *carA, CB3EffectsManager *fx, SFxRumbleCar *carB)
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
        bool alt;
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
            FxPoints180650((const float *)(carA->def + 0x5C), &pts);
            if (type == 1) {
                FxSpawnSteam(5, fx, &p, &vel1, &vel2, 12.0f, &pts, 1.0f, 0, false, false);
                n = 0;
            } else if (type == 2) {
                n += 10;
                p.v = _mm_add_ps(p.v, g_fxHitShift.v);
            }
            float hA = (carA->dmg->m_groundHeight + p.y) - *(float *)(carA->def + 0x34);
            float hB = (carB->dmg->m_groundHeight + p.y) - *(float *)(carB->def + 0x34);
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
            SFxPlaceCar *pc = (SFxPlaceCar *)carB;
            if (((SFxCrashCarEx *)carA)->driverKind == 1)
                pc = (SFxPlaceCar *)carA;
            p = FxPlacePos(pc, &p);
        }
        SpawnImpactSparks(fx, &p, &vel1, &vel2, (const char *)&g_fxHitSparkRange, h, 1.0f, hit);
        d.v = _mm_sub_ps(vel1.v, vel2.v);
    }
    if (!(LengthSq(d) < 2.3283064e-10f)) {
        float sp = d.Length() * 0.05f;
        float amount = ClampF(sp * sp, 0.0f, 1.0f);
        d.Normalise();
        SFxRumbleRacer *racerA = carA->racer;
        if (racerA->m_kind == 0) {
            float dot = carA->m_vec->Dot(d);
            float side = ClampF(-dot, -1.0f, 1.0f);
            (void)side;
            FxHitRumble0(amount, racerA->m_playerIndex);
        }
        SFxRumbleRacer *racerB = carB->racer;
        if (racerB->m_kind == 0) {
            const CVec4 *axisB = carB->m_vec;
            float dot = axisB->Dot(-d);
            float side = ClampF(-dot, -1.0f, 1.0f);
            (void)side;
            FxHitRumble0(amount, racerB->m_playerIndex);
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
struct SFxCarA4 { char pad00[0xA4]; float m_a4; };      // +0xA4 (a car's reference height)

// FUNCTION: 0x00184590 ?FxHitEffects@@YGXPAUSFxRumbleCar@@PBUSFxHitSrc@@PAUCB3EffectsManager@@PAUSFxHitEnt@@@Z
// Sparks and steam for a contact (scaled by src->dist: probably the strength of the hit, not a distance), the
// kick-up of 0x188600, and the controller jolt for the player's car when the relative speed is high enough.
void __stdcall FxHitEffects(SFxRumbleCar *car, const SFxHitSrc *src, CB3EffectsManager *fx, SFxHitEnt *e)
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
    bool noRacer = car->racer->m_kind == 0;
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
        h = p.y - ((SFxCarA4 *)e->car)->m_a4;
    else
        h = (car->dmg->m_groundHeight + p.y) - *(float *)(car->def + 0x34);
    if (n != 0 || k >= 1.0f) {
        SFxPoints pts;
        FxPoints180650((const float *)(car->def + 0x5C), &pts);
        if (n != 0)
            FxBodyPartBurst(fx, &p, &vel1, &g_vecUp, (float)n, h, &pts, hit, &vel2);
        if (k > 0.0f)
            FxSpawnSteam(2, fx, &p, &vel1, &vel2, k, &pts, 1.0f, 0, false, true);
    }
    if (noRacer)
        p = FxPlacePos((SFxPlaceCar *)car, &p);
    SpawnImpactSparks(fx, &p, &vel1, &vel2, (const char *)&g_fxHitSparkRange, h, 1.0f, hit);
    if (noRacer) {
        CVec4 d;
        d.v = _mm_sub_ps(vel1.v, vel2.v);
        SFxRumbleRacer *racer = car->racer;
        if (!(LengthSq(d) < 2.3283064e-10f)) {
            float dot = car->m_vec->Dot(d);
            float sp = d.Length() * 0.05f;
            float amount = ClampF(sp * sp, 0.0f, 1.0f);
            float side = ClampF(-dot, -1.0f, 1.0f);
            (void)side;
            if (racer->m_crashing != 0)
                FxHitRumbleB(amount, racer->m_playerIndex);
            else
                FxHitRumbleA(amount, racer->m_playerIndex);
        }
    }
    }
}

// FUNCTION: 0x00184ad0
// Impact effect for kinds 3, 5, 6, 8: the contact velocities of both cars at pos and the height of
// pos above the car's reference point go to the effect spawner (0x188600).
void __stdcall FxImpact(SFxImpCar *car, void *arg, const CPlayerCar *car2, const CVec4 *pos, int kind)
{
    bool noRacer = car->racer->m_kind == 0;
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
    FxImpactSpray(kind, car, arg, p, vel1, vel2, noRacer, flag);
}

// The car record as 0x184BE0 sees it: velocity, the two row vectors of the body box, the matrix.
struct SFxBurnDmg { char pad00[0x49C]; float heat; char pad4A0[0xFF0 - 0x4A0]; CVec4 m_ff0; char pad1000[0x1015 - 0x1000]; unsigned char flags; };
struct SFxBurnCar
{
    char          pad00[0xB0];
    CVec4         vel;                  // +0xB0
    char          padC0[0x1D0 - 0xC0];
    CVec4         boxMax;                // +0x1D0
    CVec4         boxMin;                // +0x1E0
    char          pad1F0[0x204 - 0x1F0];
    const CMatrix *matrix;               // +0x204
    char          pad208[0x215 - 0x208];
    unsigned char driverKind;                // +0x215
    char          pad216[0xCC0 - 0x216];
    char         *def;                  // +0xCC0
    SFxBurnDmg   *damage;               // +0xCC4
};
// One streak particle (0x30 bytes) and the ring of them (0x1C bytes; two of them at fx+0x990).
struct SFxStreakPart { float x, y, z, time, vx, vy, vz, m_1c, v1, v0, one, life; };
struct SFxStreakList { SFxStreakPart *items; int count; int cursor; int m_0c; int m_10; float interval; float last; };
struct SFxStreakPool { SFxStreakList list[2]; char pad38[0xBC - 0x38]; float time; };
struct SFxBurnFx { char pad00[0x990]; SFxStreakPool pool; char padA50[0x64558 - 0x990 - sizeof(SFxStreakPool)]; CRandom rng; char pad64560[0x64578 - 0x64560]; float time; float step; };
typedef char CheckSize_SFxBurnFx[(sizeof(SFxStreakPool) == 0xC0 && offsetof(SFxBurnFx, rng) == 0x64558 && offsetof(SFxBurnFx, time) == 0x64578) ? 1 : -1];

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
// A burning car's flame sparks: once the burn flag is set the flame object is placed at the car's
// damage point, then for the rest of the burn (fading with its age) streak particles are emitted
// across the car's body box into the two streak rings, trailing the car's own velocity.
void SFxCrashCarEx::DoBurningSparks(CB3EffectsManager *fxArg, SFxPoints pts)
{
    SFxBurnCar *car = (SFxBurnCar *)this;
    SFxBurnFx *fx = (SFxBurnFx *)fxArg;
    CVec4 vel;
    vel = car->vel;
    float age = fx->time - ((float *)car->damage)[0xFFC / 4];
    const CMatrix *m = car->matrix;
    if ((car->damage->flags & 4) && age > 0.025f) {
        float heat = MinF(car->damage->heat, 1.0f);
        CVec4 p;
        p = car->damage->m_ff0;
        float z = MaxF(0.0f, p.z + 0.25f);
        p.y = 0.0f;
        p.x = p.x * 0.5f;
        p.z = z;
        p = TransformPoint(*m, p);
        CVec4 up;
        up.v = m->row[1].v;
        float top = m->row[3].y - heat;
        p.y = MinF(p.y, top);
        g_fxFireSys.SpawnFireBurst(&p, &up, &vel);
        car->damage->flags &= 0xFB;
    }
    if (car->driverKind == 1)
        age *= 0.5f;
    else
        age *= 1.3333334f;
    float life = 1.0f - age * age;
    if (life <= 0.0f) {
        car->damage->flags &= 0xFD;
        return;
    }
    float speed = vel.Length();
    float one = 1.0f;                           // must stay in both products below
    float n = fx->step * speed * life * (10.0f * one);
    FxPoints180650((const float *)(car->def + 0x5C), &pts);
    static float g_fxEmitFracA;                 // 0x007547D0: fractional emit counts carried between frames
    static float g_fxEmitFracB;                 // 0x007547D4
    float nb = n * 0.0f + g_fxEmitFracB;
    float na = (n * one) + g_fxEmitFracA;
    int ib = (int)nb;
    int ia = (int)na;
    g_fxEmitFracB = nb - (float)ib;
    g_fxEmitFracA = na - (float)ia;
    int count = ia + ib;
    CStreak *streak = (CStreak *)&fx->pool;
    if (count <= 0)
        return;
    SFxBodyBox box;                     // must be one struct
    box.lo = car->boxMax;
    box.hi = car->boxMin;
    // The z offset must come first, and the x offset must be built from a float of its own.
    CVec4 offsetZ = m->row[2] * box.hi.z;
    float hx = box.hi.x;
    CVec4 offsetX;
    offsetX.v = _mm_mul_ps(m->row[0].v, _mm_load1_ps(&hx));
    CVec4 center = Vec4Add(Vec4Add(m->row[3], offsetX), offsetZ);
    CVec4 r0, r2;
    r0 = m->row[0] * (box.lo.x - box.hi.x);
    r2 = m->row[2] * (box.lo.z - box.hi.z);
    center += Vec4Add(r0, r2) * 0.5f;
    r0 = r0 * life;
    r2 = r2 * life;
    SFxRandRange rangeX, rangeZ, rangeV;        // across the body box (x, z) and along the car's velocity
    FxSetRange(rangeX, r0 * -0.5f, r0 * 0.5f);
    FxSetRange(rangeZ, r2 * -0.5f, r2 * 0.5f);
    FxSetRange(rangeV, vel * krSparkSpreadLow, vel * 0.3f);
    SFxRandRange range;                         // (outward speed, alpha, width, inner)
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

// ---- 0x185360 (a racer's effects) and 0x186030 (a crashed car scraping: sparks, smoke, dust, glass) ----
// The ground surface records (0x3A3BF8, 0x10 each, indexed by car+0x190); the same table as g_fxSurfaceKinds.
struct SFxSurface
{
    char        pad00[4];
    float       smoke;                  // +0x04 base of the kind-3 smoke amount
    float       dust;                   // +0x08 kind-4 dust (0: the kind-3 smoke also for the rivals)
    signed char kind;                   // +0x0C a third particle kind (0x1A = none)
    char        pad0D;
    bool        sparks;                 // +0x0E scrape sparks by car+0x194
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
// The racer (car+0x13F4) as 0x185360 reads it: the crashing flag and the pad index.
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
// A racer's per-frame effects (player: kind 2; false for kinds 0/1): the scrape trail (scrape manager), surface
// smoke/dust along the car's path (SpawnSparksAlongLine kinds 2/3/4/surface), the glass spray when sliding hard,
// 0x187E40, the scrape-spark burst by car+0x194, the car audio step and (player) the side-jolt pad rumble.
void __stdcall FxRacerEffects(CCueCar *carArg, CB3EffectsManager *fx, bool player)
{
    static float g_fxSkidStep = 1.0f;           // 0x0041A528 (.data): max distance between skid points
    static float g_fxRumbleRoll = 20.0f;        // 0x0041A524
    SCarBody *car = (SCarBody *)carArg;
    char *f = (char *)fx;
    SFxTrailFx *tf = (SFxTrailFx *)fx;
    CVec4 A;
    CVec4 U;
    A = car->contactPoint;
    U = car->contactNormal;
    float t = car->hitStrength;
    float h = A.y - car->def->m.row[3].y + car->damage->heat;
    const SFxSurface *surf = FxSurface(((SFxCarSurfaceByte *)car)->kind);
    CVec4 vel;
    vel = ((const CPlayerCar *)car)->VelocityAt(&A);
    float speed = vel.Length();
    bool flag = *(const bool *)&car->partsLocked;
    int count = 0;
    if (surf->sparks && ((SFxCarEffRacer *)car->racer)->m_crashing) {
        if (t <= krSteamNear)
            count = 0;
        else if (t >= 20000.0f)
            count = 24;
        else
            count = (int)((t - krSteamNear) * 0.00075129536f);
    }
    float sv = *(float *)(f + 0x6457C) * car->vel.w;
    SFxPoints pts;
    FxPoints180650((const float *)((char *)car->def + 0x5C), &pts);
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
            CVec4 *skid = (CVec4 *)((char *)car + 0x11B0);
            CVec4 d = Vec4Sub(P, *skid);
            if (g_fxSkidStep * g_fxSkidStep > d.Dot(d))
                FxScrapeAddPoint((CScrapeEmitter *)skid, (CScrapeMgr *)(f + 0x5B9B0), P, U, 0, 0);
            *skid = P;
        }
    }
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
                                 w, (char *)car->damage + 0x1017, 0, flag);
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
                                 w, (char *)car->damage + 0x1018, 0, flag);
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
                                     a, (char *)car->damage + 0x1019, 0, flag);
            }
        }
        if (surf->kind != 0x1A)
            SpawnSparksAlongLine(surf->kind, fx, &Q2, &Q1, &V0, 0.3f, 5.0f, (const CVec2 *)&pts, 1.0f,
                                 (char *)car->damage + 0x101A, 0, flag);
    }
#endif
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
    ((CTrackCar *)car)->PlayWorldContact(&g_trackAudio, t);
#endif
    if (!player)
        return;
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

// FUNCTION: 0x00186030 ?FxSlidingCar@@YGXPAUCB3EffectsManager@@PAUCCueCar@@@Z
// A car sliding on its roof/side: a scrape point on the ground
// (when fast and upright), the spark / smoke / dust streaks along the movement (kinds 0, then 4 or 3),
// the glass spray when it is hit from above hard (car+0x194 > 3500), then the body sparks and the cue sound.
void __stdcall FxSlidingCar(CB3EffectsManager *fxArg, CCueCar *carArg)
{
    SCarBody *car = (SCarBody *)carArg;
    char *f = (char *)fxArg;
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
    h = A.y - car->def->m.row[3].y + car->damage->heat;
    const SFxSurface *surf = FxSurface(((SFxCarSurfaceByte *)car)->kind);
    V = car->vel * *(float *)(f + 0x6457C);
    float k = *(float *)((char *)car + 0xBC) * *(float *)(f + 0x6457C);
    FxPoints180650((const float *)((char *)car->def + 0x5C), &pts);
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
        FxScrapeAddPoint((CScrapeEmitter *)((char *)car + 0x11B0), (CScrapeMgr *)(f + 0x5B9B0), p, U, 0, 0);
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
                             w, (char *)car->damage + 0x1017, 0, 1);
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
                                 q2, (char *)car->damage + 0x1019, 0, 1);
        } else {
            float m3 = MinF(1.0f, m * 2.0f + surf->smoke);
            float r3 = FxRandAt(fx->rng);
            float q3 = (r3 + 1.0f) * m3 * 0.5f;
            float w3 = MinF(q3 + q3, 1.0f);
            float size3 = q3 * 0.25f;
            size3 += 0.75f;
            SpawnSparksAlongLine(3, fxArg, &Q2, &Q1, &V0, 0.3f, size3 * 4.0f, (const CVec2 *)&pts,
                                 w3, (char *)car->damage + 0x1018, 0, 1);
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

// ---- 0x1868A0 (scrape sparks under an upright car, then the hit sound) ----
struct SFxHitPose { CVec4 pos; CVec4 up; char pad20[0x40]; };   // the 0x60 bytes at car+0x160 (contactPoint/contactNormal are its first two rows)
typedef char CheckSize_SFxHitPose[sizeof(SFxHitPose) == 0x60 ? 1 : -1];


// FUNCTION: 0x001868a0 ?FxScrapeSparks@@YGXPAUCB3EffectsManager@@PAUSCarBody@@@Z
// Scrape sparks: while the car sits roughly upright (its up row within 30 degrees of vertical) a scrape
// point is laid at the car's position, nudged by a random offset; then, depending on the car's contact
// state, the hit spray and steam are spawned when the car is hit hard from above.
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
        FxScrapeAddPoint((CScrapeEmitter *)((char *)car + 0x290), (CScrapeMgr *)((char *)fx + 0x5B9B0), at, pose.up, 0, 0);
    }
    }   // this block must stay
    CVec4 pos;
    pos = car->contactPoint;
    CVec4 up;
    up = car->contactNormal;
    float heat = car->hitStrength;
    float speed = ((CPlayerCar *)car)->VelocityAt(&pos).Length();
    (void)speed;
    if (*((unsigned char *)car + 0x2BA) == 2) {
        CVec4 vel2;
        vel2 = ((CPlayerCar *)car)->VelocityAt(&pos);
        CVec4 negUp = -up;
        if (0.707f > vel2.Dot(negUp) && heat > 1750.0f) {
            SFxPoints pts;
            float k = 0.75f;
            CVec4 scaled = vel2 * k;
            FxPoints180650((const float *)((char *)((SCarBody *)car->trailOwner)->def + 0x5C), &pts);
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
// Plays the hit sound for a car at its anchor, and for types 3 and 5..6 also runs the second effect.
void SFxHitCar::HitSound(CB3EffectsManager *fx, int type)
{
    CVec4 pos = m_vecs->v30;
    HitSoundPlay(type, &pos, m_hitStrength);
    if (type == 3 || (type > 4 && type <= 6))
        SpawnBodyScrapeSparks((int)fx, &g_fxLowSparkSpeeds);
}

#ifdef B3_MVP
// CVec4::Length as a function, for src/camera/blendcamera.cpp; not in the game.
float Vec4LengthPlain(const CVec4 &v) { return v.Length(); }
#endif

// FUNCTION: 0x00186c20 FxTrailSparks
// While the car's trail timer (0 .. 1.5 s) is running, spawns a spark line from last frame's
// position along the car's velocity; the effect fades with the remaining time.
void FxTrailSparks(CB3EffectsManager *fx, SFxTrailCar *car)
{
    if (car->age <= 0.0f || car->age >= krSmokeLifetime)
        return;
    {
        float k = 1.0f - car->age * 0.6666667f;
        CVec4 vel;
        vel.v = car->vel.v;
        CVec4 scaled = vel * *(const float *)((const char *)fx + 0x6457C);   // the frame time
        CVec4 oldPos = car->m_vecs->v30;
        CVec4 newPos = oldPos;
        newPos.v = _mm_sub_ps(oldPos.v, scaled.v);
        SFxPoints uv;
        FxPoints180650((const float *)(car->owner->def + 0x5C), &uv);
        SpawnSparksAlongLine(8, fx, &newPos, &oldPos, &vel, scaled.Length(), k * 0.25f + 0.75f, (const CVec2 *)&uv,
                             k * 0.5f, &car->flag, 0, 1);
    }
}

// FUNCTION: 0x00186d50
// While a crash is under 5 s old, leaves a spark trail along the car's path over the last frame
// for each of three spark kinds; the trail fades out between 2.5 s and 5 s.
void __stdcall FxCrashSparks(SFxFlashCar *car, CB3EffectsManager *fx, const CVec2 *uv)
{
    float t = *(float *)((char *)fx + 0x64578) - car->dmg->m_partTargetTime;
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
    float dt = *(float *)((char *)fx + 0x6457C);
    CVec4 oldPos;
    oldPos = car->def->pos;
    CVec4 vel;
    vel = car->vel;
    CVec4 scaled = vel * dt;
    CVec4 newPos = Vec4Sub(oldPos, scaled);
    float length = car->vel.w * *(float *)((char *)fx + 0x6457C);
    static int g_fxSparkKinds[3] = { 20, 21, 22 };      // 0x0041A514 (.data)
    static char g_fxSparkFlags[3];                      // 0x007547CC: the fraction each kind carries to the next frame
    for (int i = 0; i < 3; i++)
        SpawnSparksAlongLine(g_fxSparkKinds[i], fx, &newPos, &oldPos, &vel, length, fade, uv, fade,
                             &g_fxSparkFlags[i], 1, 1);
}

// The particle set of one kind (0x39E10 + kind * 0xF0 in the effects object): a ring of four lists of
// segment blocks (a header of four times, then four 0x20-byte segments).
struct SFxBurstList { char *base; int count; int next; int pad0C; float lastTime; };
struct SFxBurstSet { SFxBurstList lists[4]; int head; char pad54[0xF0 - 0x54]; };

// FUNCTION: 0x00186e70 ?FxBurstRequest@@YGXPAUCB3EffectsManager@@PAUSFxBurstReq@@@Z
// The particles of one burst request, at the record's position, with a velocity taken from the car's.
void __stdcall FxBurstRequest(CB3EffectsManager *fx, SFxBurstReq *req)
{
    CVec4 pos = req->rec->pos;
    int k;
    CVec4 vel;
    vel.v = ((const CVec4 *)((char *)g_slotCars[req->slot].car + 0xB0))->v;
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
    // The speed clamp of FxBurst182CB0; the game computes it and does not use it.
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
    CRandom *rng = (CRandom *)((char *)fx + 0x64558);
    SFxBurstSet *set = (SFxBurstSet *)((char *)fx + 0x39E10 + k * 0xF0);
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
        SFxBurstList *list = &set->lists[set->head];
        float now = *(float *)((char *)fx + 0x64578);
        int next = list->next;
        char *block = list->base + (next / 4) * 0x90;
        int index = next & 3;
        CVec4 *point = (CVec4 *)(block + 0x10 + index * 0x20);   // position, velocity
        list->next = next + 1;
        if (list->next == list->count)
            list->next = 0;
        set->head = (set->head + 1) & 3;
        point[0].x = p.x; point[0].y = p.y; point[0].z = p.z; point[0].w = p.y;
        point[1].x = v.x; point[1].y = v.y; point[1].z = v.z; point[1].w = v.y;
        ((float *)block)[index] = now;
        list->lastTime = now;
    } while (--n);
}

// An exhaust of a car model: its point and direction, skinned to two bones (0x30 bytes).
struct SFxExhaust
{
    CVec4         pos;                  // +0x00
    CVec4         dir;                  // +0x10
    char          pad20[4];
    float         w1, w2;               // +0x24 bone weights, the rest goes to the identity
    unsigned char b1, b2;               // +0x2C bone indices
    char          pad2E[2];
};
struct SFxExhaustModel { char pad00[0x1684]; SFxExhaust *exhausts; char pad1688[0x16B4 - 0x1688]; unsigned char nExhausts; };
struct SFxExhaustCar
{
    char             pad00[0x10];
    CMatrix          m;                 // +0x10
    SFxExhaustModel *model;             // +0x50
    char             pad54[0x590 - 0x54];
    CMatrix          bones[1];          // +0x590
    char             pad5D0[0x119C - 0x5D0];
    char             boostBar[0x1901 - 0x119C];   // +0x119C (CBoostBar)
    bool             m_1901;            // +0x1901
};

// FUNCTION: 0x001871e0 DrawBoostFlameGlow
// The glow of a car's boost flames; below an intensity of 0.01 nothing. The point and direction of each exhaust are
// skinned by two bone matrices (car+0x590; the rest of the weight on the identity) and placed with the car's matrix
// (car+0x10). Three glow sprites go into the glow pool of the flame's type, at 0.08/0.14/0.18 along the exhaust
// direction, with colours flame*0.5..1, 0.28..0.56, 0.14..0.28 picked by a local generator seeded from fx+0x64550.
// Do not rename the locals passed to TransformPoint / TransformDirection.
void CB3EffectsManager::DrawBoostFlameGlow(SFxCar *carArg)
{
    const SFxExhaustCar *car = (const SFxExhaustCar *)carArg;
    CBoostFlame fl;
    ((const CBoostBar *)car->boostBar)->GetFlame(&fl, car->m_1901);
    if (0.01f >= fl.intensity)
        return;
    CVec4 C = fl.colour;
    CGlowPool *pool = (CGlowPool *)((char *)this + 0xC + fl.type * 0xC);
    CRandom rnd;
    int seed = *(int *)((char *)this + 0x64550);
    rnd.b = seed;
    rnd.a = ~seed;
    const SFxExhaust *list = car->model->exhausts;
    unsigned char n = car->model->nExhausts;
    CMatrix M;                          // must be copied row by row
    M.row[0].v = car->m.row[0].v;
    M.row[1].v = car->m.row[1].v;
    M.row[2].v = car->m.row[2].v;
    M.row[3].v = car->m.row[3].v;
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
        R.row[0] = Vec4Add(Vec4Add(car->bones[b1].row[0] * w1, car->bones[b2].row[0] * w2), Id.row[0] * w0);
        R.row[1] = Vec4Add(Vec4Add(car->bones[b1].row[1] * w1, car->bones[b2].row[1] * w2), Id.row[1] * w0);
        R.row[2] = Vec4Add(Vec4Add(car->bones[b1].row[2] * w1, car->bones[b2].row[2] * w2), Id.row[2] * w0);
        R.row[3] = Vec4Add(Vec4Add(car->bones[b1].row[3] * w1, car->bones[b2].row[3] * w2), Id.row[3] * w0);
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
// Queues a glow streak (FxGlowStreak) for every point of one slot's list, with the point moved into
// world space by the car's matrix.
void __fastcall FxGlowStreaks(int, int index, SFxGlowOwner *owner, SFxMatCar *car, const CVec4 *vel, const CVec4 *a, float size)
{
    CVec4 dir;
    SFxMatCar *tmp2 = car;
    int count = tmp2->def->counts[index];
    CVec4 local;
    SFxGlowPoint *tmp1;
    SFxGlowPoint *pt;
    {
        pt = tmp2->def->lists[index];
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
// Like FxGlowStreaks, but each point picks its velocity by the side of the car it is on: points
// with z < 0 use velBack, the others velFront.
void __fastcall FxGlowStreaksSided(int, int index, SFxGlowOwner *owner, SFxMatCar *car, const CVec4 *velFront, const CVec4 *velBack, const CVec4 *a, float size)
{
    SFxGlowDef *def = car->def;
    int count = def->counts[index];
    SFxGlowPoint *pt = def->lists[index];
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
// Queues a glow sprite whose direction is vel scaled by the (positive) alignment of a with b.
void __stdcall FxGlowStreak(const CVec4 *a, const CVec4 *b, SFxGlowOwner *owner, const RwV3d *pos, const CVec4 *vel, float size)
{
    float d = b->Dot(*a);
    if (d > 0.0f) {
        CVec4 dir = *vel * d;
        owner->pool.Add(*pos, dir, 400.0f, size, 0.5f);
    }
}

// Glow streak velocity/colour vectors for 0x187C70 (.data 0x4161A0-0x4161FF; 16 bytes each).
// Must be vectors with a constructor, in the order of the addresses. Nothing reads the three g_unread vectors.
#include "core/vec4init.h"
extern CVec4F g_unread416160, g_unread416170, g_unread416180;
CVec4F g_unread416160(491.15646f, 721.33453f, 551.7273f, 301.12344f); // 0x00416160 (this and the next are in world/pickups.cpp too)
CVec4F g_unread416170(8388608.0f, 8388608.0f, 8388608.0f, 8388608.0f); // 0x00416170
CVec4F g_unread416180(0.0f, 1.0f, 0.0f, 0.0f);           // 0x00416180
CVec4F g_fxHitShift(0.0f, 0.5f, 0.0f, 0.0f);             // 0x00416190
static CVec4F s_glowVelA(1.5f, 1.5f, 1.5f, 0.0f);        // 0x004161A0
static CVec4F s_glowVelB(1.0f, 1.0f, 1.0f, 0.0f);        // 0x004161B0
static CVec4F s_glowVelC(1.4f, 0.0f, 0.0f, 0.0f);        // 0x004161C0
static CVec4F s_glowVelD(1.1f, 0.0f, 0.0f, 0.0f);        // 0x004161D0
static CVec4F s_glowVelE(1.0f, 0.9f, 0.0f, 0.0f);        // 0x004161E0
static CVec4F s_glowVelF(0.9f, 0.9f, 0.9f, 0.0f);        // 0x004161F0

// FUNCTION: 0x00187c70 DrawCarLightGlow
// Glow streaks around the car (p = its matrix + glow-point definition): the streak size grows with
// the distance from the effects anchor (the anchor is taken to the car's local space), and each
// flag bit at +0x58 selects a slot, velocity and size scale. b picks the two-sided variant for slots 5 and 6.
#pragma inline_depth(0)             // the game calls TransformPoint (0x13CA0) out of line
void DrawCarLightGlow(CB3EffectsManager *fx, void *p, unsigned char b)
{
    SFxMatCar *car = (SFxMatCar *)p;
    CMatrix m;
    for (int i = 0; i < 4; i++)
        m.row[i].v = car->m.row[i].v;
    NormaliseLook(&m);
    CVec4 a;
    a.v = TransformPoint(m, fx->m_anchor).v;
    float len = a.NormaliseLength();
    float size = len * 0.02f + 1.0f;
    SFxGlowOwner *owner = (SFxGlowOwner *)fx;
    if (((unsigned char *)p)[0x58] & 2)
        FxGlowStreaks(0, 0, owner, car, (const CVec4 *)&s_glowVelA, &a, size * 1.25f);
    else if (((unsigned char *)p)[0x58] & 4)
        FxGlowStreaks(0, 0, owner, car, (const CVec4 *)&s_glowVelB, &a, size);
    if (((unsigned char *)p)[0x58] & 0x10)
        FxGlowStreaks(0, 2, owner, car, (const CVec4 *)&s_glowVelC, &a, size * 0.75f);
    else if (((unsigned char *)p)[0x58] & 8)
        FxGlowStreaks(0, 1, owner, car, (const CVec4 *)&s_glowVelD, &a, size * 0.5f);
    if (((unsigned char *)p)[0x58] & 0x20) {
        if (b)
            FxGlowStreaksSided(0, 5, owner, car, (const CVec4 *)&s_glowVelE, (const CVec4 *)&s_glowVelD, &a, size * 0.5f);
        else
            FxGlowStreaks(0, 5, owner, car, (const CVec4 *)&s_glowVelE, &a, size * 0.5f);
    }
    if (((unsigned char *)p)[0x58] & 0x40) {
        if (b)
            FxGlowStreaksSided(0, 6, owner, car, (const CVec4 *)&s_glowVelE, (const CVec4 *)&s_glowVelD, &a, size * 0.5f);
        else
            FxGlowStreaks(0, 6, owner, car, (const CVec4 *)&s_glowVelE, &a, size * 0.5f);
    }
    if (((unsigned char *)p)[0x58] & 0x80)
        FxGlowStreaks(0, 4, owner, car, (const CVec4 *)&s_glowVelF, &a, size * 0.5f);
}
#pragma inline_depth()

// A negation that is always expanded; one place in 0x187E40 must use it instead of a plain `-dir`.
static __forceinline CVec4 FxNegate(const CVec4 &v)
{
    return -v;
}
// The distances of a point from the box's six planes (fx+0x644D0). Must stay a function of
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
// Body-scrape sparks: when the ground surface allows them (surface +0xD) and the car is faster than tbl[0],
// the spark rate is tbl[2]..tbl[3] over the speeds tbl[0]..tbl[1] (x fx+0x6457C). The car's position in its own frame
// (car+0x70) picks the box face (car+0x1D0/+0x1E0) closest to one of the six planes at fx+0x644D0;
// that face's edge, pulled 20% towards the car's centre and scaled by dot^4 of the up vector with
// the plane, is where FxBurst182CB0 lays the sparks.
void SFxHitCar::SpawnBodyScrapeSparks(int fxArg, const void *tblArg)
{
    char *car = (char *)this;
    CVec4 A, U, Pm;                     // must be copied through `.v`
    const SFxSurface *surf = FxSurface(((SFxCarSurfaceByte *)car)->kind);
    A.v = ((const CVec4 *)(car + 0x160))->v;
    U.v = ((const CVec4 *)(car + 0x170))->v;
#define FX_CARMAT (*(const CMatrix **)(car + 0x204))   // must be read again at each use
    Pm.v = FX_CARMAT->row[3].v;
    CVec4 vel;
    vel.v = ((const CPlayerCar *)car)->VelocityAt(&A).v;
    float speed = vel.Length();
    bool flag = *(const bool *)(car + 0x210);
    if (!*((const char *)surf + 0xD))
        return;
    // tbl must be declared here, not at the top, and rate must be read before the test of tbl[0].
    char *f = (char *)fxArg;
    float rate = *(float *)(f + 0x6457C);   // the frame time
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
    int ct = (signed char)car[0x215];
    float hh;
    if (ct > 0 && ct <= 3)
        hh = A.y - *(float *)(*(char **)(car + 0xCC0) + 0x34) + *(float *)(*(char **)(car + 0xCC4) + 0x49C);
    else
        hh = 0.0f;
    float best = 1000.0f;
    SFxBodyBox box;                     // must be one struct, with `face` set between its corners
    box.lo.v = ((const CVec4 *)(car + 0x1D0))->v;
    int face = 0;
    box.hi.v = ((const CVec4 *)(car + 0x1E0))->v;
    const CMatrix &inv = *(const CMatrix *)(car + 0x70);
    CVec4 L;
    L = TransformPoint(inv, A);         // must be assigned, not constructed
#define FX_PLANE(k) (*(const CVec4 *)(f + 0x644D0 + 16 * (k)))   // must go through f at each use
    float D[6], E[6];
    FxPlaneDots(D, L, &FX_PLANE(0));
    E[1] = Abs(box.lo.x);               // must be Abs, not fabsf
    E[0] = Abs(box.hi.x);
    E[2] = Abs(box.lo.y);
    E[3] = Abs(box.hi.y);
    E[4] = Abs(box.lo.z);
    E[5] = Abs(box.hi.z);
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
    CVec4 S1, S2;                       // the two ends of the face's edge
    switch (face) {
    // Must stay six separate arms, each with its fixed coordinate in a local.
    case 0: {
        float x = box.hi.x;
        S1.x = x; S1.y = L.y; S1.z = box.hi.z;
        S2.x = x; S2.y = L.y; S2.z = box.lo.z;
        break;
    }
    case 1: {
        float x = box.lo.x;
        S1.x = x; S1.y = L.y; S1.z = box.hi.z;
        S2.x = x; S2.y = L.y; S2.z = box.lo.z;
        break;
    }
    case 2: {
        float y = box.lo.y;
        S1.x = L.x; S1.y = y; S1.z = box.hi.z;
        S2.x = L.x; S2.y = y; S2.z = box.lo.z;
        break;
    }
    case 3: {
        float y = box.hi.y;
        S1.x = L.x; S1.y = y; S1.z = box.hi.z;
        S2.x = L.x; S2.y = y; S2.z = box.lo.z;
        break;
    }
    case 4: {
        float z = box.lo.z;
        S1.x = box.hi.x; S1.y = L.y; S1.z = z;
        S2.x = box.lo.x; S2.y = L.y; S2.z = z;
        break;
    }
    case 5: {
        float z = box.hi.z;
        S1.x = box.hi.x; S1.y = L.y; S1.z = z;
        S2.x = box.lo.x; S2.y = L.y; S2.z = z;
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
    if (car[0x215] == 1)
        start = FxPlacePos((SFxPlaceCar *)car, &start);
    FxBurst182CB0(&vel, (CB3EffectsManager *)f, &start, &dir, amt, hh, flag);
}

// FUNCTION: 0x00188600 SpawnImpactSparks
// Maps the faster of the two contact speeds through the table (below tbl[0] nothing, above tbl[1]
// the maximum, linear in between), scales by the frame time and the factor, and spawns the effect.
void __stdcall SpawnImpactSparks(void *arg, const CVec4 *p, const CVec4 *vel1, CVec4 *vel2, const char *tbl, float h, float f, bool flag)
{
    const float *t = (const float *)tbl;
    float speed = Sqrt(MaxF(LengthSq(*vel1), LengthSq(*vel2)));
    float dt = *(float *)((char *)arg + 0x6457c);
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
// Arms a timer record on first use: value 0, state 2, limit 0.8.
void ArmTimer(SFxTimer *t)
{
    if (t->state == 0) {
        t->value = 0.0f;
        t->state = 2;
        t->limit = 0.8f;
    }
}

// ---- 0x18AB50: a burst of flame/smoke streak segments at a damage point ----
extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00

// FUNCTION: 0x0018ab50?SpawnFireBurst@SFxFireSys@@QAEXPBUCVec4@@00@Z
// Lays s_tune.count segments into a streak: the start is p plus a random outward direction (a random point on
// a +-0.5 box, normalised, scaled per axis), the colour field carries the velocity (outward * -1.5 + up * w.x + vel * w.y +
// a small random push), the 4-vector w gives alpha (z) and the segment time (w).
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
    CRandom *rng = (CRandom *)((char *)this + 0xF0);
    CStreak *streak = (CStreak *)((char *)&g_effectsManager + 0x90 + (t.streak << 8));
    hiD.x = t.lifeXHi; hiD.y = t.lifeYHi; hiD.z = t.lifeZ; hiD.w = t.lifeSpan + epoch;
    loD.x = t.lifeXLo; loD.y = t.lifeYLo; loD.z = -t.lifeZ;
    SFxRandRange rangeD;                // (up weight, vel weight, alpha, time)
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
                           void (CB3EffectsManager::**exhaust)(SFxCar *))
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
