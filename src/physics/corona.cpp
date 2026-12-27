// corona (config/tu_split.csv tu 482, 0x17E490-0x188750): crash effects (placeholder name; the
// range may hold several TUs). See include/physics/corona.h. Not yet attempted: most of the range.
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
extern const float g_k3A35C4      = 24.0f;               // 0x003A35C4 (q37x: the copy all code reads; from C_vt_003AB5D0.cpp)
#define krFxValue24 g_k3A35C4
const float krWheelPointShare     = 0.8f;
const float krScrapeSparkScale    = 5.0f;
const float krFxHalfB             = 0.5f;
const float krWheelPointHigh      = 0.9f;
const float krFxValue8            = 8.0f;
const float krWheelPointFar       = 0.9f;
const float krSteamMiddle         = 1500.0f;
extern const float g_k3A35E4      = 20000.0f;            // 0x003A35E4 (q37x: the copy all code reads; from C_vt_003B122C.cpp)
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

// The file's own constants, in the game's order (row 481 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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

// (q18x) The three glow lists: how many particles each may hold, and its texture.
struct SFxListInfo { int count; const char *texture; };
extern const SFxListInfo g_fxListInfo[3] = { { 126, "coronaglow" }, { 72, "coronaboost" }, { 72, "coronaboostred" } };   // 0x003A3E78

#include "core/consts/smallranges.h"
#include "core/inobject.h"
#include "physics/corona.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"
#include "core/conv.h"
#include "core/assign.h"                // AssignRef (esc631)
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

// esc65: the effect bodies below hold CVec4s (and esp); called directly from them, the emitters' AddPoint
// (CScrapeMgr 0x44EF0, CSkidMgr 0x3B350) lost EDX and their callees CScrapeMgr::Alloc 0x44E10 /
// CSkidMgr::CopyPoint 0x3B0B0 lost EBX/EDX in the final link (esc57). Calls go through wrappers that hold no
// aligned object.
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

// 0x17E490 (EAX = return slot, EDX = placement): the third column of the placement's rotation,
// from the quaternion scaled by sqrt(2).
CVec4 PlacementDirection(const CQuatPos &q);

// ---- p345_phys: 0x17EE00 (resets the whole effects object) ----
#include "track/texdict.h"
#include "render/sparkpool.h"
#include "world/environment.h"
#include "render/trailcamhist.h"        // g_trailCamHist: 0x005492F0 is its first entry's time (k1t; was a second object, g_fxStamps)

// (0x1871E0 below is harness-visible, p566)

// ---- 0x1871E0: the boost flame glow of one car (mvp_loop54 draft; harness-visible since p566) ----
#include "score/boostbar.h"
SFxFireSys g_fxFireSys;                                  // 0x0060E200



// FUNCTION: 0x0017e490 PlacementDirection (i1p 14 -> MATCH: the components through the by-value accessors GetX() .. GetW(),
// as in QuatRight, plain sums. Earlier notes: w20a 22 -> 14: written as CQuat::ToMatrix's third row (matrix.h, matched 0x13D10): product locals xx, yz, wx, xz, wy, yy in that order, then `CVec4 r` with r.x = wy + xz, r.y = yz - wx, r.z = 1 - xx - yy (w left unset, as QuatUp); left only x and y swapped between xmm1/xmm2 (game x=xmm1, y=xmm2, z=xmm3, w=xmm0); w20a variants 10-41: yy first 41, wy/xz first 24, xx last 31, locals x,y,z,w first 44, yy before xx 31, wx/xz/wy order 23; the old in-place form was 22; older: z/w in xmm0/xmm3 swapped, w*x scheduled late; tried: in-place s with w-first float locals = best, operand orders canonicalised, product locals wy/wx/xz, ry temp, store orders, decl orders; suspect: R8b reference-weight tie of z vs w; esc304: QuatUp's form (separate `CVec4 r`, w unset, its slot shared with s) with `r.x = s.y*s.w + s.x*s.z; r.y = s.z*s.y - s.x*s.w` scores 22 but leaves r.w uninitialised in source (kept the in-place form, which returns s.w explicitly as the game does); 18 other operand orders/product locals 10-23 diff lines, none moves w to xmm0: the game computes w*x in place right after w*y (w dies there), ours keeps z*y in place; best score 23; esc586 23 -> 22: declaring the locals y, w, x, z (the only lever: other declaration orders 23-50); operand orders, product/sum temporaries, `w *= x`, s.y first all 22 (canonicalised); permuter --gen mix 540 s nothing)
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
// esc516: `extern inline` (esc514's COMDAT form): callers spill XMM values across it (0x181F4E store / 0x181F61
// reload; 10 of 23 sites spill, none keeps a value in a free register). Corona callers 9249 -> 8806.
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
// esc516: `extern inline` like RandPointInRange (0 of 6 sites keep a value across it; 0x184BE0 649 -> 615).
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

// ---- p357_phys: 0x17E8A0 (CB3EffectsManager::Construct) ----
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
// h9b: the components arrive as scaled float arguments (evaluated w, z, y, x: the game's load order).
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

// m4p (8): AssignRef on any one or all of the direction stores or on g_trailMemoryUsed 8-11, BLOCK_BORDER before dirs[4] / dirs[5] 8.
// m22p: MATCH once the harness no longer escapes g_trailMemoryUsed (8 -> 0); in the link it also needs g_fxListNext not escaped (18 -> 0).
// FUNCTION: 0x0017e8a0 ?Construct@CB3EffectsManager@@QAEXXZ (history: h9b 85 -> 8: FxSetColour takes the four scaled components as arguments (46), the three lists are set up in a loop (all count stores in the game's places), the directions through FxSetDir; left: `pop edi` one store later than the game's; per-direction styles and store orders all 8. Older: h2b 91 -> 85: FxAllocList stores items, end, start, then advances n (all orders measured: 85-155); left: 255.0 is loaded before the first def store in the game (tried: scale parameter by value / const ref, named local, def local, set-colour helper: all 85; def stored after colA 174). Older: esc567 102 -> 99: harness/physics/corona.p357.cpp no longer escapes &g_fxListNext (tools/escprune.py); esc542 161 -> 102: the spark colours go through a local `float t[4]` (FxScale255: load order w,z,y,x and store order z,y,x,w now the game's, 123) and colB is read through the def pointer (FxScale255B; a `const float *` to s.def->colB left a dead `add eax,0x24`, 102); left: m_ad70's lea scheduled above the 0x80 store, the list count stores (game: lists 0/1 counts after list 2's start), 255.0 loaded after the first def store; tried: FxAllocList orders end-first 151 / start,items,n,end 106 / all counts after the three lists 105, 255 and 1.75 as locals before the loop (no change), a CVec4 copy (557), the array inlined in the loop (233); older: convention (this=EBX direct, no stack), prologue, loops (pools EDI/ESI, 24 streaks, 6 trails), calls, ctor without null check and constants match; differs: the game stores m_ad78=0x80 before m_ad70, interleaves the three list set-ups differently (items/start/end store order and when n advances), and in the four spark colour blocks loads w,z,y,x then multiplies/stores z,y,x,w with xmm0=255 hoisted first while ours orders mul/store (z,x,y or x,y,z); tried: placement new (null check stays; explicit ctor call fixes it), FxAllocList helper, colour helper in z,y,x,w and x,y,z,w store order, args vs named w,z,y,x loads; esc408: m_ad78 stored before m_ad70 in source (the game's order, score-neutral 161, kept), the colour helper as a struct returned by value and assigned (581); the game hoists 255.0 (xmm0) and 1.75 (xmm1) across the four unrolled spark blocks and loads w,z,y,x before any store; the convention is right: this=EBX first read after the AllocTrailMemory call, which convprobe reports as regs[-])
// CB3EffectsManager::Construct (this in EBX): the object's one-time set-up (trail memory, scrape
// manager, list windows into the shared particle array, shape pools, layers, spark and trail
// defaults, direction table).
void CB3EffectsManager::Construct()
{
    SFxConstructView *f = (SFxConstructView *)this;
    g_trailMemoryUsed = 0;
    AllocTrailMemory();
    int *cap = &f->m_ad78;              // esc622: through a slot the 0x80 store stays before m_ad70 (99 -> 91)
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

// HAND-ASM: three-operand MaxF (one asm block, `maxss` twice), as cg1/math/math_001.cpp's MaxF3; esc540:
// FxInit17EE00 reads cz, cy, cx with no stored intermediate (0x17EF83..0x17EF8F).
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

// FUNCTION: 0x0017ee00 FxInit17EE00
// esc631 7 -> MATCH: g_fxRng.a stored through AssignRef (core/assign.h; keeps `pop edi` below the f->rng stores, as in the game).
// History (NONMATCHING esc628 22 -> 7: env colours read x, y, z (13); a_one plain and
// a_src through `int *as` read from m_f4 at the store (8; the `src` local gave a_count/m_f4 the swapped EAX/ECX);
// `mgr = fx` param copy (permuter, 7: SIB order in the a_items loop); left: only `pop edi` before the f->rng stores
// (game after them); no effect on it: rng through fx/mgr/CRandom*/slots/seed local/struct copy, g_fxRng first.
// esc622 67 -> 22:m_ambient written through a `CVec4 *amb`
// (incl. w), a_one/a_neg/b_one through `float *` slots (b_neg plain: a slot stores it before the m_f4 load),
// m_f4 read into a local before the a_* stores, rng.b stored before rng.a in source (the game's EAX/ECX pairing);
// left: the env temporaries' slot/store order (5 !s, 4 !i), the `pop edi` before the rng stores, one ECX/EDX swap
// in the a_items loop; no effect: a_last/b_last/b_src/m_bc slots, amb declared before the if, the zero arm through
// the pointer, seed locals. History: esc540 135 -> 67: the max is ONE asm block over three operands
// (FxMaxF3(cx, cy, cz): the game has no stored intermediate, 0x17EF83) and the test is `sum <= 0.001f` (gives the
// game's hoisted `movss xmm4,[0.001]` + `comiss xmm4,sum; jb`); left: the env temporaries' store order, the
// ambient x store after the 1/m (game before), and the layer loop's a_*/b_* stores, which ours sinks below the
// b_count load / hoists the m_f4 load above (game: source order); tried esc540: MaxF3(cz,cy,cx) (69), cz/cy/cx
// computed in z,y,x order (71-73), eps local (136). esc401: 144 -> 135 by declaring ey before ez: each
// FxEnvColour() is its own CVec4 temporary (four dword copies) and the slot/load order follows the
// declarations, the game's temporaries are z at +0x20, y at +0x30, x at +0x40 with the loads z,y,x,w; left: the
// game hoists 0.001 into xmm4 (before the m_poolArg store) and compares `comiss xmm4, sum; jb`, ours
// `comiss sum, [0.001]; ja`, plus the stores of the three temporaries in a different order; tried with the
// new order: `!(sum > 0.001f)` (same code). Older: only the ambient-tint prelude differs: the game hoists 0.001 into xmm4 before loading the four environment dwords in z,y,x,w order and copies them to three CVec4 temporaries stored in a different order, then compares jb; ours loads y,z,x, keeps the 0.001 as a memory operand and orders the temporaries differently; the rest (lists, pools, layers, sparks, trails, skid/scrape init, seeds) matches instruction for instruction apart from jump offsets; tried: one env copy, three named CVec4 copies in both lane orders, per-lane temporaries, 0.001f < sum vs sum > 0.001f, swapped if/else arms)
// CB3EffectsManager::Init: resets every pool and list, the ambient tint from the environment, the
// textures, and seeds the generators.
bool __stdcall FxInit17EE00(CB3EffectsManager *fx)
{
    CB3EffectsManager *mgr = fx;        // esc628 (permuter param_to_local, 8 -> 7): the a_items loop's [items+offset] SIB order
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
    float ex = FxEnvColour().x;     // esc628: x, y, z (22 -> 13; the earlier y, z, x order was esc401's)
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
        CVec4 *amb = &f->m_ambient;     // esc622: the member through a named pointer (46 -> 40 with the slots)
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
        y.a_one = 1.0f;                 // esc628: a_one plain, a_src through an int slot read from m_f4 there
        int *as = &y.a_src;             // (13 -> 8: the a_count/m_f4 EAX/ECX pairing; esc622's `src` local swapped it)
        *as = y.m_f4;
        float *an = &y.a_neg;
        *an = -9999.0f;
        for (unsigned i = 0; i < y.b_count; i++)
            y.b_items[i].m_0c = -9999.0f;
        y.b_last = y.b_count - 1;
        float *bo = &y.b_one;
        *bo = 1.0f;
        y.b_neg = -9999.0f;             // plain: a slot here stores it before the m_f4 load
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
    f->rng.b = 0x02B9D6F8;              // esc622: b first in source gives the game's register pairing
    f->rng.a = (int)0xFD462907;
    AssignRef(g_fxRng.a, (int)0xFD462907);  // esc631: the dead reference result keeps `pop edi` below the rng stores (a plain store lets it rise)
    g_fxRng.b = 0x02B9D6F8;
    return true;
}

// Fields of the effects object that 0x17F290 maintains (offsets from the code; p103_phys).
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

// ---- added by p330_phys: 0x17F360 (per-frame update of the spark system and the 24 wobbling points) ----
struct SSparkParticle;
void __stdcall UpdateSparks(SSparkParticle *sparks, float dt);          // 0x18AF90 (world_002.cpp), ret 8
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

// h2b: a by-value setter ending with z: the last field stored is where VC anchors the loop's walk pointer.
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

// m4p (8): 21 forms with AssignRef / volatile / equal arms on time, old, def (8-481); a BLOCK_BORDER stops the unrolling (392).
// m10l (8): 13 more forms, 8-481: volatile and equal arms stop the unrolling as well.
// m22p (8): 31 forms: loop shapes, slot indexing, helpers, scopes 8-344.
// FUNCTION: 0x0017f360 (MATCH, m27p 8 -> 0: `slots[3][8]` a member of the view, one reference per slot (54) and no local for s.def (0). Older: h15b 56 -> 8: written as 3 x 8 loops with a def local, each wobble in a named float (`def->scale * wx`) and the generator step in place (rng->Int() 26): every crossed mulss is the game's. Left: one movaps of the first unrolled copy a few rows early. h9b: 56 holds, 118 climber builds over 3 x 8 nested loops, walking / indexed / referenced slots, a def or scale local. h6b 75 -> 56: written out in the loop with the slot indexed (`s[i].`) and x / z computed straight into `old`: base, stores and head pad are the game's. Left: the two factors of mulss crossed in some of the eight unrolled copies (scale first / wobble first differs per copy) and one movaps a row early; ~250 climber builds over statement order, operand order, two-statement products and helpers give nothing lower. h3b: 18 more forms (references, parentheses, scaled helpers), 74 at best with a split product, not applied. h2b 163 -> 75: the slot pointer walks (`s++`), x and z go into `old` first and are stored back x, y, z by a by-value setter: walk pointer base and store order now the game's. Left: z's mulss operands crossed (game loads wobbleB, multiplies by def->scale) and the loop-head pad behind it; with z passed directly instead of through old.z the operands are right but x's cross and the registers swap (101 / 130); manual 8x unrolling 152-334. Older: w51f 172 -> 163 (the generator tail is CRandom::Int on a CRandom * at +0x64558, then `rng->a` copied to +0x64550: the game's `sar/shl/add edx,ecx/add eax,edx; store a; add eax,ecx; store b; reload a` tail now matches; the old local-copy form (`a = (a << 16) + ((a >> 16) + b)` in registers) gave the right sums but kept b in ECX and no reload: 172 -> 170 only); w49ah 181 -> 172: stores in the order z, x, y (`s->v.z = z; s->v.x = x; s->v.y = old.y`, x computed before the copy; the stores come out x, y, z in the emitted code, the game has x, z, y); the induction anchor follows the statement order, not a field: with time first it is slot1.def (+0x10C), with time last slot1.v (+0x170), the game's is slot0.v.z (+0x78); `unsigned i`, `i != 24` (no unroll: 385), nested 3x8 with `s += 8`: same loop layout; ours enters the loop with `jmp head; pad` (a jmp over the head pad: the game has no pad, its head sits at +0x35 unaligned); older: convention, frame (0x10, one shared CVec4 temp), call and tail match; the loop differs: the game walks slot 0 of each block (eax=this+0x138, +0x100 steps, z-store before the y-store, wobbleB loaded first) while ours rebases the induction pointer mid-block, pads the loop head and orders the x/z loads differently; tried: nested for, do-while 3x8 forceinline helper, per-element local CVec4 (0x80 frame), shared CVec4 reference param, z computed first, int-copy of the vector; esc422: a plain `for (i < 24)` loop is unrolled 8x by the compiler into the same 3x8 shape (200 either way); with it, z as a float local computed BEFORE the vector copy loads wobbleB first as in the game: 200 -> 181 (z after the copy 181, stores x,z,y 217, block-local CVec4 181); left: the induction base (game eax = slot0+0x78, ours slot1+0xC) shifts every displacement, the loop head gets an 11-byte pad (`jmp; lea esp,[esp]; mov edi,edi`; game none at the same +0x35 offset), XMM0/XMM1 swapped between the copy and z; best score 181)
// CB3EffectsManager::Update: steps the sparks, latches the world time and stamps it on 3x8 slots whose
// x/z get the wobble scaled by their def; then advances the additive generator.
void CB3EffectsManager::Func_17F360()
{
    SFxWobbleView *w = (SFxWobbleView *)this;
    UpdateSparks((SSparkParticle *)&g_fxFireSys, w->m_dt);
    w->m_time = g_worldTime;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 8; j++) {
            SFxWobbleSlot &s = w->slots[i][j];  // m27p: the slots as a 3 x 8 member of the view, s.def read at each use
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
// the car is flagged out (m_18fa).
void CB3EffectsManager::Func_17F730(SFxCar *car)
{
    CONV_STACK(car);
    if (car->m_68)
        FxSub187C70(this, car->m_10, car->m_1900);
    if (!car->m_18fa)
        Func_1871E0(car);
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

// ---- p345_phys: 0x17FB10 (crash sparks along the car's wheel lines) ----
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
struct SFxLineRacer { char pad00[0x18FA]; char m_18fa; };   // +0x18FA
struct SFxLineDef { CMatrix m; SFxLineBlock *block; };    // matrix at +0, block at +0x40
struct SFxLineCar
{
    char           pad00[0xB0];
    CVec4          vel;                 // +0xB0
    char           padC0[0x215 - 0xC0];
    unsigned char  m_215;               // +0x215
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

// m4p (6): 17 forms with volatile / AssignRef / equal arms on def, state, uv, kind, and 4 places for BLOCK_BORDER (6 or 39-42).
// m10l (6): 14 more of these with other conditions, 6-156.
// FUNCTION: 0x0017fb10 FxSub17FB10 (MATCH, t4x 6 -> 0, from tools/schedorder.py: a load through a pinned (CONV_STACK) parameter has every later store to an address-taken local as successor, + 1 priority each. Older: j1b 8 -> 6: the third anchor's y in two statements. h8b 27 -> 8, and 366 -> 8 in the whole-program link: the loop is `while (count--)` over the byte with `&fx->flags[count]`; without an `if (count)` around it the inliner expands TransformPoint in the loop and calls it three times before, as the game does. Left: car->def loaded one row early and e[5] / e[1] of the third anchor crossed (36 declaration orders and spellings: 8 or worse). h6b 110 -> 27: the loop's point is an unnamed argument copy, `TransformPoint(m, CVec4(p->pos.v))` (110 -> 97, all stack slots are the game's), `step = dir; step *= dt` there (75), each anchor's box coordinates read into locals before the three component statements (47 -> 27, load order per anchor). Left: car->def is loaded one row early, the count in EAX (game ECX) with the loop's flag / counter set-up behind it, e[5] / e[1] of the third anchor in the other load order (hy first: 31). Loop forms on an index, a byte count, a while: 45-166. h5b 319 -> 110: pos / dir / pt / old / step declared once and shared by both arms (their slots are shared in the game), `old = Vec4Sub(pos, step)`, the point count as a byte tested around the loop, y / z / x of an anchor computed before the stores. Left: frame 0xe4 vs 0xf4 (the game's loop point has its own slot at 0xb0), kind and dt in each other's slot, the x/y/z register roles of the three anchors; h3b 342 -> 319: SpawnSparksAlongLine's pins and CONV_EXPOSE(kind) removed; dropping fxArg/carArg's pins as well is worse (326). w49h: no change (342; conv agrees, the only structural gap is the frame: 0xf4 vs 0xd4, two more 16-byte vector slots in the game); w25b 467 -> 333: the loop reads the point into a local first (`CVec4 pt(p->pos.v)`: a movaps copy, like the game's [esp+0xb0] pt) and passes that to TransformPoint: the game's loop expands TransformPoint inline (esc417's T60 left it a call here because the argument was the pointed-to p->pos) while the three straight-line calls stay calls; fx=EBX/car=EDI now match; hoisting pt above the do-while: no change; left: frame 0xf4 vs 0xd4 (the game's locals are spread 0x20 wider: kind [esp+0x1c], length 0x14, dt 0x18, uv 0x38, loop pt next to the matrix copy at 0xb0/0xc0) and the first anchor's load/spill schedule; earlier: transcribed from the disassembly (three anchor/TransformPoint/SpawnSparksAlongLine calls for state 1, per-point inline-transform loop otherwise) but not matching: the game keeps fx=EBX and car=EDI (both loaded from the stack at entry) and a 0xf4 frame with the 0x1c kind slot, while ours loads car into EAX/fx into EDI, frame 0xd4, reloads car->m_215 and car->def and orders the matrix copy and the scalar spills differently; tried: no pin, CONV_STACK on both stack params, SFxLineCar field padding fixed; esc443 486 -> 467: state (m_215) and def read once into locals before the matrix copy 480 (the game reads both once; `b = def->block` in the else arm 491, kept car->def), CONV_EXPOSE(kind) (the game keeps it in [esp+0x1c] and reloads it per call) 469, the first anchor's components computed into locals before the stores 467; left: the game loads fx into EBX before the m_18fa test and keeps car=EDI, frame 0xf4 vs 0xd4)
// m13l (6, unchanged): equal arms on car->def and other uv / kind forms 6-180.
// Sparks along the lines a car's wheels sweep this frame: three anchors transformed by the car matrix for
// the car in state 1, else one per listed point.
void __stdcall FxSub17FB10(CB3EffectsManager *fxArg, SFxCrashCarEx *carArg)
{
    // t4x: no CONV_STACK here. A pinned carArg may point to `m`, so its loads get the stores into m as successors and are scheduled too early.
    SFxLineFx *fx = (SFxLineFx *)fxArg;
    const SFxLineCar *car = (const SFxLineCar *)carArg;
    const SFxLineRacer *racer = car->racer;
    if (racer->m_18fa)
        return;
    unsigned char state = car->m_215;
    int kind = (state != 1) + 0x12;
    CVec2 uv(0.0f, krHalfFrame);
    const SFxLineDef *def = car->def;
    CMatrix m;
    m = def->m;
    CVec4 pos, dir, pt, old, step;      // shared by both arms, as their stack slots are in the game
    if (state == 1) {
        const SFxLineBlock *block = def->block;     // t4x: `racer` and `block` as names put e[4] in front of e[0] in the third anchor (symbol number of e)
        const float *e = &block->f[0];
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
            pt.y = hy * 0.8f;           // j1b: two statements load e[5] before e[1], as the game does
            pt.y += ly * 0.2f;
            pt.z = az * krWheelPointFar;
        }
        pos = TransformPoint(m, pt);
        old = Vec4Sub(pos, step);
        SpawnSparksAlongLine(kind, fxArg, &pos, &old, &dir, length, 1.0f, &uv, 1.0f, fx->flags, 0, 0);
    } else {
        // t4x: the game reads car->def again here (0x17FE3B); plain forms take it from `def`, a pinned carArg moves the first read
        const SFxLineBlock *b = (*(const SFxLineDef *const MATCH_VOLATILE *)&car->def)->block;
        const SFxGlowPoint *p = b->pts;
        unsigned char count = b->count;
        while (count--) {               // h8b: this form is what makes TransformPoint expand here and nowhere else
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
struct SFxTrailRacer { char pad00[0x18FA]; char m_18fa; };           // +0x18FA
struct SFxTrailSmokeCar
{
    char           pad00[0xB0];
    CVec4          vel;                                              // +0xB0 (w = speed)
    char           padC0[0x215 - 0xC0];
    unsigned char  m_215;                                            // +0x215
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

// FUNCTION: 0x0017fff0 FxSub17FFF0 (MATCH, k1p's form, landed by k1b 8 -> 0: `float scaled = sc * 0.19f; sc = scaled + g_k3A5600;`. Older: f18b 36 -> 8: two expressions of the loop split into two statements each move their x87 instructions to the game's places: `sc = (float)Int() * scale; sc = sc * 0.19f + g_k3A5600;` (36 -> 30: the fmul 0.19 lands after the h reload) and `v.z = (float)r1 * scale; v.z -= 0.5f;` (30 -> 8: the fsub/fstp sink into the fourth generator step); `v.z -= 0.5f` written after the sc statement 30, a float local for the product 36. Left (one moved row): the game's `movaps xmm5,xmm6` (h into AddPoint's register) is the last instruction before the call, after the v store; ours sits right after `add eax,0x39dd0`. No change (8): `trail` declared before sc / before the v.v statement, `v += vel * sc`, a `CVec4 dv = vel * sc` local, a `float hh = h` copy, `h += d.y`, `p += d`; h updated before p 30, h updated before the call 54. At the game's two other AddPoint sites (0x182C60, 0x18302A) the v store is last, so this is site-specific. esc248:decompdecomp's body (pool constants g_k3A69B8/g_k3B1B54/g_k3A5600/g_k3B1684/g_k3B168C[0], e80/e90 through one CVec4 pointer, body inside `if (1 == m_215)`) plus the AddPoint stand-in without an opaque call: 118 -> 40; left: in the loop the game sinks the v.z fsub/fstp and the 0.19 fmul below the fourth generator step and moves `movaps xmm5,xmm6` (h) after the v store; tried: r4 as a local before v.z (93), v.z after sc (93), z in a float local stored after sc (40); older notes: branch/FP/RNG/call structure and constants match (p setup, operator*= x2, Float, AddPoint call set-up); differs: stack layout, the game's frame is 0xb4 with the height float h at [esp+0x3c] inside an otherwise unused 16-byte slot (n at 0x14, count at 0x18) and the TransformPoint result sharing the vel slot, ours is 0xa4 with h/n/count in the scalar area, and the game takes edi=block+0xe80 once for the e80/e90 reads; tried: reverse/forward p stores, p from locals, `float *q = &b->m_e80`, h as CVec4.w (frame size matches then but a 7th slot appears), declaration order, dead named CVec4 temp; esc335: 40 -> 36: 0.8 is the named .rdata object 0x3A5600 in both reads (d *= and the loop's + 0.8) and 0.5 the pool literal 0x3B1684 in both (block->m_18 * 0.5 and the loop's - 0.5); one form per constant per function (foldaudit SPLIT))
// f42a (8): ptrescape's ESCAPES-OURS row for CTrail::AddPoint is not the cause: a stand-in that reads pos / vel
// through the references instead of storing their addresses leaves this at 8 (and 0x182920 158 -> 164; reverted).
// f20a (8, unchanged): the late `movaps xmm5,xmm6` does not follow the call's source form or the callee's
// declaration: AddPoint declared (height, big, ..) in header + definition + stand-in + every call site gives
// identical code, as do a stand-in that reads height first or overwrites XMM5 at its end (the game's 0x365D0
// does, at +0xC1), the v add written inside the argument list (comma expression / `CVec4 &` helper), a
// forceinline wrapper around the call (with or without the v add), `fx->m_time` in a local and a `const float`
// copy of h made at the loop top. `v += vel * sc` as the argument 134.
// The crash smoke trail of a fast car: from the transformed trail anchor, a point per generator
// round is added to the fx trail pool, drifting along the car's row 0 with a random velocity
// that carries the car's own.
void __stdcall FxSub17FFF0(CB3EffectsManager *fxArg, SFxCrashCarEx *carArg)
{
    // esc248: decompdecomp's body (pool constants as g_k objects, the e80/e90 reads through one CVec4
    // pointer q, the whole body inside `if (m_215 == 1)`, v block-scoped in the loop).
    SFxTrailFx *fx = (SFxTrailFx *)fxArg;
    const SFxTrailSmokeCar *car = (const SFxTrailSmokeCar *)carArg;
    if (1 == car->m_215) {
        if (car->racer->m_18fa)
            return;
        // (q37x) The function's own constants: these three, and the like in five more functions of the file, stand among the strings (0x3B03E4-0x3B0408),
        // the last one written first.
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
            v.z -= 0.5f;                        // f18b: its own statement (the game's fsub sits inside the fourth step)
            float sc = (float)fx->rng.Int() * g_breakerRandScale;
            float scaled = sc * 0.19f;          // f18b: its own statement (the game's fmul 0.19 sits after the h reload)
            sc = scaled + g_k3A5600;            // k1p: the product in its own local (8 -> 0)
            v.v = _mm_add_ps(v.v, (vel * sc).v);
            CTrail *trail = (CTrail *)((char *)fx + 0x39DD0);
            trail->AddPoint(p, v, h, fx->m_time, false);
            p.v = _mm_add_ps(p.v, d.v);
            h = d.y + h;
        } while (--count);
    }
}

// FUNCTION: 0x001803c0 ?UpdateEffects@SFxCrashCarEx@@
// History: esc159 (FxWheelEffect's flag is a bool), esc219 (FxUpdatePoints convention via the Func18A170/Func_14D580
// stand-ins and the (fx, car, pts) declaration: 35 -> 9; 0.1f from the object g_k3A69C4), esc221 (the final compare
// as `_mm_comigt_ss(_mm_set_ss(k), _mm_set_ss(x))`: 9 -> MATCH; `_mm_load_ss(&..)` operands 12 (addresses
// materialised in registers), `_mm_set_ps1` 9, C forms (float locals, k > x, !(x >= k), Less helpers) 9-10).
// Matrix-carrying variant of FxCrashUpdate: with a racer matrix the wheel effect gets the car matrix
// times it; the points are updated either with the crashing-vehicle effect or the racer's.
void SFxCrashCarEx::UpdateEffects(CB3EffectsManager *fx)
{
    bool wet = m_210;
    SFxDamage *dmg = damage;
    const CMatrix *mp = 0;
    SFxPoints pts;
    FxPoints180650((const float *)(def + 0x5C), &pts);
    char sel;
    if (m_215 == 1)
        sel = slot->m_27d0;
    else
        sel = -1;
    int flip = fx->m_64584 & 1;
    CMatrix m;
    if (racer->m_19ab) {
        m = m_70 * racer->m_1930;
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
        FxSub180EE0(racer, fx, &pts);
    // racer->m_16c4 < 0.1f as an SSE intrinsic compare: both operands loaded into registers (x, then k) and
    // `comiss k, x`; a plain C `<` folds one operand into comiss as memory. 0.1f is the .rdata object 0x3A69C4.
    if (_mm_comigt_ss(_mm_set_ss(g_k3A69C4), _mm_set_ss(racer->m_16c4))) {
        FxSub17FB10(fx, this);
        FxSub17FFF0(fx, this);
    }
}

// FUNCTION: 0x00180520 FxCrashUpdate
// esc248: harness MATCH with this body once the callee stand-ins took decompdecomp's shapes (CStreak::AddSegment
// as the real leaf body in corona.streak.cpp, CScrapeEmitter::AddPoint / Func_14E780 reading their EDX params,
// GetFlame shaped like the real body; all four in one step, so which one removed the 4 spare frame bytes is not
// isolated).
// Earlier notes (esc221, score 2; the spare 4 bytes are ours, game frame 0xC = dmg + pts); tried: `int i` at the top, while-loop counter (2, tie, kept), dmg in a block (18), flip first (16), count local (27), no wheel local (3), dmg re-read (19), pts declared before a separately assigned dmg, `i ^ flip` without the wheel local and explicit true/(signed char)-1 (3); without the FxSoundSub call the 2 frame rows stay (diagnostic); esc219: best score 2, only the frame: sub esp 0x10 vs the game's 0xC (4 spare bytes at the top; slots, homes, SIB and call set-up match); fixed by the Func18A170/Func_14D580 stand-ins (53 -> 13), plain dmg/pts locals instead of the struct (13 -> 8) and FxUpdatePoints declared (fx, car, pts) (8 -> 2); tried: pts declared first, unsigned flip, no wheel local, dmg re-read (25), a non-aligned noinline driver helper; suspect: a dead spill slot)
// sv19_09 (best score 53): cause is the callee 0x181900 FxUpdatePoints: ours takes pts on the stack (lea ecx; push ecx) where the game
// passes pts=EDI direct, which pulls our car/flip homes (EDI/ESI) and fx (ECX->EBX) off; fix that convention first. Untried: swapping the
// (fx, car) declaration order (needs entitymgr.cpp:2194 + header + driver edits).
// p479: the wheel-state compare encodes base/index swapped: game `cmp byte [ecx+eax+0x4ac],3` (damage pointer as base), ours
// `[eax+ecx+0x4ac]`; and the register homes are swapped: game car=ESI, flip=EDI (flip loaded after the first call), ours car=EDI,
// flip=ESI; tried: wheel[table], signed/unsigned flip, struct-field vs pointer local, integer address arithmetic
// (esc30 SIB form: no change), flip declared in the for-init.
// esc46_sib: a plain `SFxDamage *dmg = car->damage;` local (with or without the struct) gives the game's `[ecx+eax+0x4ac]`
// (re-checked) but the frame becomes 0x14 and the car=EDI/fx=EBX homes stay: the remaining work is the convention, not the SIB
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
// Two blend factors from the pair at src (src=EAX, out=ECX).
inline void FxPoints180650(const float *src, SFxPoints *out)
{
    // Tuning values, .data (q34x: statics of this function; LTCG lays them out last one first, the zero one in .bss)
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
    float         m_50;                 // +0x50
    char          pad54[0x5C - 0x54];
    float         m_5c;                 // +0x5C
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
// i2p MATCH (3 -> 0): `t0 = sk->t0; t0 *= scale;` and the wheel's spin and radius in two locals before their product; each change alone
// scores 107 / 9, both together put the three colour bytes in the game's order. History: (h5b 358 -> 3: 0x3B350 as a CSkidMgr member, `active` read twice from the record (doAdd and active each `= w->active`), the surface kind a 16-bit bit-field, `flag && wet` and `c * 2.0f` written in the call, positions declared then assigned, the push its own vector, `vl *= step` a statement of its own. Left: only the load order of the three colour bytes in the `!(a | b | c)` test (game 1, 0, 2; ours 2, 1, 0): all 6 orders x plain / grouped / named bytes / members / inline helpers / unsigned char, sum and mask forms give 3 or worse, 96 climber builds too. Older notes, superseded: w49h: no change (358; conv agrees; slotrefs: the whole frame order differs, 0x84 vs 0x94, not just old/new/vel); w18b: `unsigned short kind : 8` (+0xB0, esc557) in SFxWheelRec gives the game's `xor edx,edx; mov dl,[w+0xb0]; .. and edx,0xff` load but the score goes 368 -> 401 (kind then lands in EAX/ESI, `wet` is not kept in CL: `cmp byte [eax+0x215],1; sete [esp+0xf]`), so the plain byte stays; combine with the game's EDI for kind and ESI for sk only after the registers agree; structure/frame (0x84)/call order match; differs: the original keeps kind in EDI/sk in ESI/w in EBX and fx reloaded into EDI late (ours sk=ESI w=EBX but the XMM zero/vector registers are numbered differently), the three CVec4 slots are old=0x30 new=0x40 vel=0x50 (ours vel=0x30 old=0x40 new=0x50), and the first SpawnSparks call pushes the raw bool in EAX (ours movzx); tried: bool/int flag, shared e/d vector, local declaration order, SFxWheelRec field names; esc438: wet read before active 351 -> 345; the game loads kind as `xor edx,edx; mov dl,[ebx+0xb0]` plus a redundant `and edx,0xff` into EDI: `unsigned kind = w->kind & 0xFF` (351) and `(unsigned char)` cast (351) do not produce it)
// Per-wheel crash effects: skid points for the surface the wheel runs on, then the colour fades
// and the spark/smoke streaks along the wheel's last-frame path.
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
        float spin = w->m_5c, radius = w->m_50;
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

// g11: TransformPoint / TransformDirection (core/matrix.h) expanded whatever the inline threshold. The game
// expands both in FxSub180EE0 0x180EE0 and DoVehicleFire 0x181780, but at the game's own -inlT56 the
// whole-program link calls the header inlines out of line there (106 / 65 instructions against the game's
// 140 / 93; the harness driver hides it with -inlT60, esc417). With these copies the whole-program bodies
// are the harness ones (0x181780: 196 -> 60 there). Same bodies as the header's; merge item: a shared
// forceinline form in core/matrix.h.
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
// MATCH h6b (62 -> 0): each transform's input is an unnamed argument, `FxTransformPointExpand(m, CVec4(pt->pos.v))`; the frame
// time is read before the damage, `h = 1 - d` is a local, the block is read behind the float maths, and the loop is
// `for (; count; count--, pt++)` over the byte. Notes from before the match (superseded): (h3b: ~90 more forms (statement orders, wear / damage locals, no block local), all >= 62. h2b 77 -> 62: each transform's input vector in its own block (vector slots now the game's); left: ours loads r->block before the matrix copy into ECX (game: after it, into EAX), so fx and the count byte sit elsewhere, k / intensity slots; tried: for loop 93, block load after d 85 or at count 77, d before the copy 100, int count 94, pt read inside the loop's if 124. Older: convention (racer=EAX, ret 8), the FP arithmetic order, constants, two inlined TransformPoint/TransformDirection, FxSpawnSteam call set-up and loop match; differs: the game reuses EAX for the block pointer (mov eax,[eax+0x50] after the matrix copy, byte count in AL, fx in ECX) where we take the block into ESI/CL and fx into EAX, and its scalar spill slots are intensity=[esp+0x24], k=[esp+0x2c] (ours the other way round; declaration order and inlining k into the call do not change it); tried: early return vs wrapping if, do-while with byte count, dt/k/intensity declaration orders, k inlined in the call; esc417: the driver's -inlT56 out-lined TransformPoint here (game expands it): T60 189 -> 81, count read after k 77; left: k/scale/n and p/q/pos slot permutation and loop-head padding; p/q/pos declaration orders, `vel *= scale` all 77; f10b: the register roles follow one choice: the game reads m_10bc into ECX and the block into EAX over the dying racer pointer (so its block load cannot move above the matrix copy), ours gives EAX to fx; count read before d 81 (block in ESI), the frame time read at its use in k 77, without the CONV_STACK_ASM pins 77)
// A steam puff at every point of the racer's smoke list while it is not yet worn out (m_64 < 9) and the
// damage counter is below 9999; the puffs grow with the damage, the intensity peaks mid-way.
void __stdcall FxSub180EE0(SFxCrashRacer *racer, CB3EffectsManager *fx, SFxPoints *pts)
{
    CONV_STACK_ASM(fx); CONV_STACK_ASM(pts);    // esc693: both on the stack in the game (ret 8); the whole-program link passed one in EDI (0x1803C0)
    static const float kBurnTime = 9.0f;                // 0x003B03FC (q37x, like the next one: the function's own, among the strings)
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

// esc501: FxDoVehicleGlass is aligned and passes its CVec4 locals by address (R11); a forwarding wrapper
// with no aligned object is FxSpawnGlass's pre-inlining caller, so it keeps its scratch registers (esc497).
static __forceinline void FxSpawnGlassCall(int kind, unsigned char *tbl, CB3EffectsManager *fx, const CVec4 *pos,
                                           const CVec4 *axis, const CVec4 *vel, float k, const SFxPoints *lighting,
                                           float intensity, bool zero, bool one)
{
    FxSpawnGlass(kind, tbl, fx, pos, axis, vel, k, lighting, intensity, zero, one);
}

// FUNCTION: 0x00181130 ?FxDoVehicleGlass@@YGXPAUCB3EffectsManager@@PAUSFxGlassCar@@PBUSFxPoints@@@Z
// MATCH h6b (130 -> 0): each transform's input is an unnamed argument (`TransformPoint(m, CVec4(pt->pos.v))`: 130 -> 47),
// both loops run on their byte counts, `car` is the parameter itself (no cast copy), and the matrix is copied row by row
// with `car->def` read again for the last row. Notes from before the match (superseded): (h5b 191 -> 130 (~440 climber builds): the first loop's count in an unsigned local with do/while, pos and axis declared then assigned, the counts read through car->def->block (no block local), the second loop a `for` over a byte; h4b 226 -> 191: one vector for the point and its direction in the second loop (frame 0x114 = game, 214) and count0 read before count1 (191); the same reuse in the first loop, a second light product and do/while(--count) are worse (214-262). Older: w57a no change 226: the extra 0x10 of the game's frame is its fifth 16-byte slot at [esp+0x80] holding the 4-byte `&m` spill ([esp+0x8c]) below p, ours puts the `&m` / `&p` spills above the matrix ([esp+0x90]/[0x94]) and the loop counter is a dword ([esp+0x14]) where the game's is the byte at [esp+0xf], which frees [0x14] for `&p`; `do { .. } while (--count)` gives the byte counter and the game's frame 0x114 but car/def swap EAX/ECX and every slot reverses (261: p 0x60 .. ret-pt 0x90, the game has ret-pt 0x50 .. p 0x90); declaring q before p changes nothing; w23b 261 -> 226 (w49ab re-measured 226; a named `CVec4 lit = light * 1.75f` passed twice gives the game's 292 insns but frame 0xf4 and 243, declared at the top 293, one named + one expression 227: the game's frame 0x114 needs two more CVec4 slots than any of these): FxGlassSpray183140's convention is SAME now (its loop is a `for (; n > 0; n--)`) and the glass loop is `for (; count; count--)` instead of do/while(count): car/def are EAX/ECX as in the game (regalloc 57 -> 22); left: the frame is 0x104 vs 0x114 and the small slots sit elsewhere (the game keeps `count` in a stack byte [esp+0xf] around the loop, ours holds it in a register now: the do/while form had that spill but the old register homes), the loop locals' slot order; a for-loop for the second loop 229, do/while(--count) 261, light before m no change; older: score 261; esc501: FxSpawnGlass called through FxSpawnGlassCall (its conv now SAME), 285 -> 261; FxGlassSpray183140 still DIFF (ours kind=ECX tbl=EDX, game tbl=EAX->ESI kind=ECX: same count, so not R11); older: convention (3 stack args, ret 0xC), flow, constants, min via MinF, TransformPoint/Direction and both call set-ups match in shape; differs: frame 0x124 vs 0x114 and local layout (game: hoisted light*1.75 temporaries at the top above light, matrix, lighting pair; ours leaves a 0x20 hole between them), car loaded into ECX/def into EAX where the game has car=EAX/def=ECX, 1.75 in XMM3 vs XMM1; tried: MinF, named scaled locals (frame 0x104 but scaled at the bottom), temporaries via const CVec4& params, car->m_b0*1.75 instead of the light copy; esc436 298 -> 285: the frame is now 0x114 (= game) and `1.0f / total` is named (in one expression 1/t*100 folds to 100/t: the game's divss + mulss 100); left: car in ECX/def in EAX (game EAX/ECX), small slots packed 0xC higher than the game's (count/second byte at +0x3 in the game), FxSpawnGlass/FxGlassSpray183140 conventions DIFF (callee bodies, esc430); tried: the glass part in its own `{ }` block (285, no change))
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
    m.row[3].v = car->def->m.row[3].v;      // the member again: all four through `def` rotates EAX / ECX / EDX (99)
    unsigned char count = car->def->block->glassCount;
    if (count) {
        float inv = 1.0f / (float)count;
        float size = MinF(inv * 180.0f, krLargestSpark);
        static const float kMistShare = 125.0f;         // 0x003B03F4 (q37x: the function's own, among the strings)
        float mist = MinF(inv * kMistShare, 40.0f);
        const SFxGlowPoint *pt = car->def->block->glass;
        do {
            CVec4 pos = TransformPoint(m, CVec4(pt->pos.v));
            CVec4 axis = TransformDirection(m, CVec4(pt->dir.v));
            float heat = car->damage->heat;
            float base = ((float *)car->def)[0x34 / 4];
            FxSpawnGlassCall(12, 0, fx, &pos, &axis, &light, size, &none, 1.0f, 1, 1);
            FxGlassSpray183140(&axis, 2, fx, &pos, light * 1.75f, 0, light * 1.75f, mist, (pos.y + heat) - base);
            pt++;
        } while (--count);
    }
    unsigned char c0 = car->def->block->count0;
    unsigned char c1 = car->def->block->count1;
    unsigned char total = c1 + c0;
    if (total) {
        float inv = 1.0f / (float)total;    // named: in one expression 1/t*100 folds to 100/t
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
// MATCH h6b (77 -> 0): `sd` read first, the matrix copied as four `m.row[i].v = def->m.row[i].v` statements through the
// member (def is loaded twice, as in the game), the points and the byte count before the mask, and
// `for (; count; count--, pt++, bit <<= 1)` on the byte. Notes from before the match (superseded): (h1b no change (77): a do-while form scores 49 but costs this = EDX and the match of 0x181900; exposing the matrix, _mm_store_ps row copies, a source reference and CONV_STACK_THIS never make VC reload this->def (54-105). convention (this=ECX, ret 0xC, FxSpawnSteam kind=EAX), frame, matrix movaps copy and the call set-up match; scheduling differs: the game reloads this->def into EDX before loading fx/damage and keeps the steam block in ESI (count tested in AL, loop mask in CL), we load fx into EDX and keep steam in EAX/EBX; also the pos result copy order; tried: CMatrix m = x (rep movsd), cached def pointer, p as copy-construct vs assignment, steam/mask loaded first, matrix first, k computed before the matrix (97), k after steam/mask (77), pos hoisted out of the loop (77), while/while-with-n-- (77), guarded do-while (79), for n>0 (79), unsigned mask/bit (89), int mask/bit (89), local steam def pointer (77); suspect: the game's early `mov edx,[ecx+0xcc0]` reload and fx/damage load order, and the pre-loop count test placement; best score 77; esc369: `unsigned char count = s->count;` read before the mask, pts after it, then `if (count) { int n = count; do {..} while (--n); }` scores 49 (the game's test al,al / movzx eax,al guard) BUT LTCG then gives `this` EDX (game ECX) and the caller FxUpdatePoints 0x181900 loses its MATCH (7), so it is not kept; with that order: k after the reads 83, explicit dmg/sd locals 49, row loop copy 49, a static inline CMatrix-returning copy 82 (none reload def or keep this=ECX); a for loop with the new order gives back 77/ECX; next: find what makes the do-while body want ECX for this (the game loads fx late into EAX, ours hoists it into ECX); f42b: in the 49 form `this` moves to EDX because the count takes CL: our steam block sits in EAX (the one merged def load), the game's in ESI because EAX (fx), ECX (damage) and EDX (a SECOND load of this->def, right after the matrix's first row load, no store between) are all busy. sd/dmg locals read right after the matrix copy 49, uchar index loop 97, int index over a uchar count 76, `s->pts[i]` 98: none loads def twice)
// A steam puff at every point of the car's steam list whose damage bit is set.
void SFxCrashCarEx::DoVehicleSteam(CB3EffectsManager *fx, float intensity, const SFxPoints *lighting)
{
    const SFxSteamDef *sd = (const SFxSteamDef *)def;
    CMatrix m;                          // row by row: the game reads `def` again behind the first row's load
    m.row[0].v = ((const SFxSteamDef *)def)->m.row[0].v;
    m.row[1].v = ((const SFxSteamDef *)def)->m.row[1].v;
    m.row[2].v = ((const SFxSteamDef *)def)->m.row[2].v;
    m.row[3].v = ((const SFxSteamDef *)def)->m.row[3].v;
    static const float kSteamRate = 9.87f;              // 0x003B03F0 (q37x: the function's own, among the strings)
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

// FUNCTION: 0x00181780 ?DoVehicleFire@SFxCrashCarEx@@ (MATCH h15b 54 -> 0: y, pt, mask, count, bit declared in that order, a for loop, `bit += bit` on an unsigned char (`bit <<= 1` 76), and the real SFxFireSys::Spawn in the harness (corona.fire.cpp; the stand-in kept &pos: 21). Older: h9b: 54 holds, 143 climber builds. h2b: 54, no gain from the flame as a forceinline helper 54, p in its own block 54, one vector for both 57, for loop 59 (byte bit 72), byte bit with pt / n / bit declared elsewhere 76-91. Older: score 191 (was 201): heat check uses g_k3B03EC (1.8f, now defined in harness/physics/corona.rdata.nogl.cpp), heat kept in a local, guarded do-while loop; remaining: regalloc (game keeps heat in XMM0 and the matrix copy in XMM1, we load row3.y into XMM0), pts pointer in ECX/ESI vs EBX, mask/bit spill slots; tried: heat inline vs local, y before/after mask, pts-first, for vs do-while vs guarded do-while, int vs unsigned char counter; suspect: the game's statement order around the pts/count loads and the bit/mask spill; esc417: driver T60 expands TransformPoint like the game (191 -> 76), `int bit` 54 (game keeps bit in BL and spills pts/mask; int mask 80, bit first 76, indexed pts 77))
// g11 (root of FxUpdatePoints 0x181900 in the whole-program link, with 0x184BE0): TransformPoint through the
// forceinline copy above (whole-program 196 -> 60, the harness body; harness 54 unchanged). Still open there:
// `this` arrives in EAX, the game has ECX (plain thiscall shape: ECX + stack, like 0x184BE0 / 0x1871E0 / 0x181610 /
// 0x186E70; the two last get ECX in our link because their first statement loads `[this+..]` into EAX). The
// game keeps dmg in EDX and never touches ESI/EDI outside the expanded asm; ours takes ESI for dmg (pushes at
// the top). Harness forms measured (all keep pt in EBX and spill bit; the game has bit in BL, pt/mask/n spilled):
// `unsigned char bit` 76 (pt++ before or after the shift), for-loop with a count-down n 72, `for (i < count)` 78,
// indexed `pts[i].pos` with uchar bit 78 / int count 74 / int bit 64 / `f->pts[i]` 81, shift in the for header 78.
// A flame at every point of the car's fire list (bits 4..) whose damage bit is set, until it has burnt out.
void SFxCrashCarEx::DoVehicleFire(CB3EffectsManager *fx, float intensity)
{
    static const float kBurntOut = 1.8f;                // 0x003B03EC (q37x: the function's own, it stands among the strings)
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
    for (; count; count--, bit += bit, pt++) {      // h15b: `bit <<= 1` works on a promoted int and costs BL (76)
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
// esc219: MATCH from two harness stand-ins (SFxCarRows::Func18A170 this=ECX, CTrackAudio::Func_14D580
// this=ECX/car=ESI): with them in ESI/EDI the body had no register left for pts.
// The per-point effects of one crashing car: steam and fire by how burnt it is, then whatever the damage
// flags still have pending (sub effect, sparks, glass).
void __stdcall FxUpdatePoints(CB3EffectsManager *fx, SFxCrashCar *car, SFxPoints *pts)
{
    SFxUpdCar *c = (SFxUpdCar *)car;
    SFxCrashCarEx *ex = (SFxCrashCarEx *)car;
    unsigned char bits = c->damage->mask;
    if (bits) {
        if (bits & 0x0F) {
            float t = 14.0f - c->def->m_54;
            if (t > 0.01f) {
                t = t * (1.0f / 14.0f);
                float u = 1.0f - t;
                ex->DoVehicleSteam(fx, 1.0f - u * u, pts);
            }
        }
        if (bits & 0xF0) {
            if (8.0f > c->def->m_54)
                ex->DoVehicleFire(fx, 1.0f);
        }
    }
    unsigned char flags = c->damage->flags;
    if (flags) {
        if (flags & 6)
            ex->DoVehicleSub184BE0(fx, *pts);
        if (flags & 8) {
            SFxCarRows rows;
            rows.a = c->m_1d0;
            rows.b = c->m_1e0;
            CVec4 v;
            v = c->m_b0;
            v.y = 0.0f;
            rows.Func18A170(&g_fxFireSys, c->m_204, &v);
            c->damage->flags &= 0xF7;
        }
        if (flags & 0x10)
            FxCrashSparks((SFxFlashCar *)car, fx, (const CVec2 *)pts);
        if (flags & 1) {
            c->damage->flags &= 0xFE;
            FxDoVehicleGlass(fx, (SFxGlassCar *)car, pts);
            g_trackAudio.Func_14D580((CCarEntity *)car);
        }
    }
}


// ---- p363_phys: 0x181A80 SpawnSparksAlongLine ----
// The 0x3A3648 table as the spark line sees it (stride 0x38; SFxSteamKind in corona.h names other fields).
struct SFxSparkKind
{
    int   stream;                       // +0x00 streak index (fx + 0x90 + (stream << 8))
    float density;                      // +0x04
    float m08;                          // +0x08
    float m0c, m10, m14, m18, m1c;      // +0x0C
    float m20, m24, m28, m2c, m30, m34; // +0x20
};
// FUNCTION: 0x00181a80 SpawnSparksAlongLine
// i1p MATCH (27 -> 0): the clamp reads the random pair through GetY() / GetX(). History: (h15b 29 -> 27, BEHAVIOUR: AddSegment's point and velocity were crossed (the game passes the point `at` in EDX, 0x18206A, and pushes &q last, 0x182058; ours passed q as the point), which was the `q / col in each other's slot` below. Left: the clamp only; 25 forms of it 27-155 (clamped in place in r2.y 62), 3,200 climber builds. h9b 36 -> 29: the start point is newPos + a named product, with r2 declared before j (one without the other 130). Left: the clamp of wd / inner as below, and q / col in each other's slot. h5b 301 -> 36: BEHAVIOUR: with `b` set the byte stored to *flag is the fraction left after n1 as well (+0xfb jumps into the shared cvtsi2ss/subss; ours kept the whole part); the counts clamped in place (`n0 = Min(n0, 8)`), the four ranges declared together and one block per range so hi/lo, c/d, e/f, g0/g1 share slots, g1.x/g1.y before g0's stores, step/p/q/col declared then assigned. Left: the game loads the 1.0 of the wd clamp after r2.y and sums in XMM4, ours before it and in place (eight forms of the clamp tried), and `*newPos + step * r` is added in the other operand order (eleven forms); h1b 484 -> 301: BEHAVIOUR: the inner loop stops when AddSegment refuses a segment (`test al,al; je` past the loop at +0x5F7; ours ignored the result); vh's and q's factors copied to locals before the products (_mm_load1_ps), up zeroed whole then y stored, `f = -e`, CRandom::Int for both generator steps, the wd clamp tested `>= 1` first with r2.x read in its else arm, `b = false`. Left: frame 0x1a4 vs 0x194 (e has a slot of its own at 0x70, the game shares 0x20 with g0/v1), the n0/n1 store after the if, the rcol set-up order (g_fxSparkRange[1] in a local first and g1.x before g0.y: 341), the generator step (game stores the shifted sum without the reload, `fild [edi]`; a word-local form 323). w52e 521 -> 484: `vh = *vel * m0c * 0.5f * 0.5f` is declared right before `rpos` (after the c/d stores), as the game's mulps chain sits there (the earlier "vh first" below was the older, worse placement); left: the game stores the three operator scalars (m0c and both 0.5s) to their slots ahead of the dt/up set-up while the loads and mulps stay late, ours emits scalar copies and chain together; dt is loaded first in ours (the game: after the scalar stores); w22d 585 -> 521:the loop's vector maths and the range set-up use the CVec4 header forms like FxSpawnSteam (`Vec4Sub(*oldPos, *newPos) * inv`, `Vec4Add(*newPos, step * r)`, `q = Vec4Sub(Vec4Add(Vec4Add(o, vh * r2.z), up * r2.w), j * 0.5f)`, `rpos.base = Vec4Add(c, vh)`: the game's per-scalar slot + `lea ecx,[slot]; movss xmm,[ecx]; shufps` pattern, 572 -> 521 with the rpos pair alone 544 -> 521), and vh / up are computed first (the game stores m0c and 0.5 to slots, then `up` at [esp+0x90], before the hi/lo stores; 585 -> 565); left: the game defers vh's `mulps` chain past the hi/lo and c/d scalar stores (ours multiplies at the statement), the temporaries' slots (game: three distinct slots 0x44/0x2c/0x28, ours one), frame 0x194 vs 0x184, AddSegment's raw a/b dwords; esc179: Rand*InRange called directly, v1/r2/j assigned (game reads EAX), o initialised (game reads the slot), 656->637;convention (kind=EAX, eleven stack dwords, ret 0x2c) and the first third (table lookup, x87 k, count split, frac byte, both Min calls) match; differs: the generator step stores a to the stack before the fild (game: fild straight from [edi], then the b store), the three range vectors are built in a different order/frame (0x154 vs 0x194), the CVec4 loop body is in intrinsics, and AddSegment gets a/b as bools where the game pushes the raw dwords; tried: CONV_STACK on all params, inline_depth(0) (kills Int inlining), scaled-first x87 order, SparkRngStep single-expression with/without local copies)
// Spawns streak segments for a spark moving from oldPos to newPos: the number of segments comes from
// the length, fade and kind density (jittered by the effects generator, the fraction carried in
// *flag as a byte); with `second` set the work is done twice, once for each of the two counts.
void __stdcall SpawnSparksAlongLine(int kind, CB3EffectsManager *fxArg, const CVec4 *newPos, const CVec4 *oldPos,
                                    const CVec4 *vel, float length, float fade, const CVec2 *uv,
                                    float width, char *flag, bool a, bool b)
{
    // t3 / h3b: no CONV_STACK pins: every pinned pointer escapes the caller's locals (0x186C20 11 -> 6, 0x186030 286 -> 238
    // for `uv` alone); the convention is the game's without them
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
        frac -= (float)n1;              // h5b: both arms keep only the fraction (the game's jump into the shared subss)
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
        hi.x = def->m2c * width;
        hi.y = def->m18;
        hi.z = def->m24;
        lo.x = def->m28 * width;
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
            CVec4 jit;                      // h9b: a named product gives the game's operand order (newPos + jit)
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
                    float wd = r2.GetY();       // by value: the member read `r2.y` gives other homes (i1p)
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
                    // A refused segment (too soon after the last one) ends this pass (game: test al,al; je at +0x5F7).
                    // h15b (behaviour fix): the point is `at`, the segment's velocity `q`; they were passed the other way round
                    // (game: `at` in EDX = AddSegment's pos, stored at 0x18206A; q's address is the last push, 0x182058).
                    if (!streak->AddSegment(at, q, time, inner, wd, v1.z, v1.x, v1.y, a, b))   // (a and b raw in the game)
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
// h1b MATCH (107 -> 0): AddSegment's stand-in repaired (96); the velocity is a {base, scale} range whose base store
// is dead (the frame's two top slots); p really exposed (CONV_EXPOSE: the game stores it before the call and reloads
// it after), and the size copied to a local before the jitter call but multiplied in after it.
// History (up to 107): (esc552 157 -> 107: the loop's vector maths written with the CVec4 header operators (`dir * rf`, `p * r2.z`: their `float t = s; _mm_load1_ps(&t)` is the game's fstp + `lea ecx,[slot]; movss xmm0,[ecx]`), and the jitter add as ONE expression with the RandPointInRange call inside (`q = Vec4Add(p * r2.z, RandPointInRange(rng, &rjit))`, q a new local passed to AddSegment); the frame is now 0x114 like the game; left: the game stores p before the call and multiplies by r2.z after it (ours multiplies first and spills the product), and the slots of dir (game 0x110, ours 0x70), za and the three ranges; tried: `CVec4 dir = Vec4Sub(..)` (same), `p = za; p += dir * rf` (125). f12a: the game's order in the loop tail is store p, `t = r2.z` (the operator's scalar copy, 0x1c), the RandPointInRange call, then load p, splat t, mulps, and the addps in the middle of AddSegment's pushes (the sum is the argument temporary 0x70); tried: the sum nested in the AddSegment argument (same code as q, 107), `Vec4Add(Rand.., p * r2.z)` 108, `float rz = r2.z; jit = Rand..; Vec4Add(p * rz, jit)` 124 (the multiply moves after the call, but so does the scalar copy), a TU-local scale helper reading `&s` of its own parameter 107, `CVec4 p; p = ..` 119. esc430: frac computed in each arm of `if (one)` (no `last` local): the game's SSE cvtsi2ss/subss at the join + spill for the x87 byte conversion, 251 -> 223. esc179: RandPointInRange called directly and assigned, 283->264;convention (kind=EAX, one as byte, ret 0x28), flow, calls and constants match in shape; differs: our build hoists the 0.5 and 0.75 constants into XMM registers at entry (the game loads them from memory at each use), keeps frac-to-byte in x87 (fild/fsubr) where the game computes it in SSE and spills it, and the frame is smaller (0xd4 vs 0x114: the game keeps zeroA, dir and the three range pairs in separate slots); tried: ternary vs if/else base, bool params, zeroA local copy, declaration orders)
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
    hi.x = def->m2c * intensity;
    hi.y = def->m18;
    hi.z = def->m24;
    lo.x = def->m28 * intensity;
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
    CONV_EXPOSE(p);     // the game keeps p in its slot [esp+0x50] across the RandPointInRange call (h1b)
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
            float scale = r2.z;                         // copied before the call, multiplied after it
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
// h1b MATCH (51 -> 0): the velocity and the size are {base, scale} RANGES like the direction and the life box. Their
// `base` stores are dead (forwarded), which is the frame's "dead" 16-byte slot below rest and the float at 0x54 (the
// second member of an 8-byte object in the box vector's dead slot); the box vectors in a block of their own; the
// velocity summed in three steps (dv = base; dv += scale * r; v += dv); AddSegment's stand-in repaired.
// History (up to 51): (f18b (51 holds, 30 forms, specs build/agent_f18b/g1..g4.py): the game's frame has 13 sixteen-byte slots, ours 12: game v 0x20, na/e 0x30, f/r 0x40, a 0x50, hv 0x70, rdir 0x80/0x90, rlife 0xa0/0xb0, RandPointInRange result 0xc0, RandVec4InRange result 0xd0, a slot 0xe0 that no instruction references, rest 0xf0; ours rest 0x70, hv 0x80, rlife 0x90/0xa0, rdir 0xb0/0xc0, second result 0xd0, first result 0xe0. So the game has one dead CVec4 object and ranks rest LAST (above the call results), and the pairs rdir/rlife and result 1/result 2 sit in call order where ours has them reversed; spread is at 0x54 = a.y's place. No form changed our frame (all 51 unless noted): `CVec4 w; w = *vel * s`, `CVec4 hv; hv = w * 0.5f`, `CVec4 hv(w.v); hv *= 0.5f`, `CVec4 w(vel->v); w *= s` (also `w.v = vel->v` / `w = *vel` first), rest as `Vec4Sub` assigned / `CVec4 rest = w; rest -= hv` / `CVec4 rest(Vec4Sub(w, hv).v)` / `const CVec4 rest` / `const CVec4 &rest = Vec4Sub(w, hv)` (also with `const CVec4 &hv`), a `CVec4 dv = rest * rf2` local in the loop, `dv = hv; dv += rest * rf2`; `dv = rest * rf2; dv += hv` 57; `v += Vec4Add(hv, rest * rf2)` and `Vec4Add(v, ..)` 64 (the game's v-first addps, frame still 0xe4); rest computed in the loop 127. Only `CVec4 w = *vel; w *= s` gave the game's 0xf4 frame, but through a memberwise copy of *vel the game does not have (181). Lead, not kept: spread as the y member of a new CVec4 local (`CVec4 life; life.y = def->m2c * intensity - lo;`) gives the game's 0xf4 frame and 13 slots (53; life takes its own slot 0x80 where the game's value sits at 0x54 in a's dead slot, and rest/hv/rdir/rlife stay in our order); spread stored into `a.y` itself 59 (a moves to 0x40, frame 0xe4). So spread probably is the second float of some 16-byte-aligned object that shares a's slot; which one is open (the game's scalar area also has 8 unreferenced bytes at 0x60). Open too: which object the dead slot 0xe0 is. esc668 92 -> 51:v declared at function scope (82: it keeps its own slot 0x20 below e/f and the negate temporaries share e's 0x30, as in the game) and the summed velocity written back into v, `v = Vec4Add(Vec4Add(hv, rest * rf2), v)` (51: the game stores the sum in v's slot and passes &v to AddSegment; there was never a p). Left: the frame is now 0x10 SMALLER than the game's (0xe4 vs 0xf4): the game keeps rest in a slot of its own above the call results (0xf0; hv 0x70, rdir 0x80, rlife 0xa0; ours rest 0x70, hv 0x80, rlife 0x90, rdir 0xb0), spread in a's dead slot (0x54) and lo at 0x18, and adds `addps v,sum` (ours sum,v; the v-first forms `Vec4Add(v, ..)`, `+=`, `.v =` give that add but 64). Tried esc668 (specs build/agent_esc668/s1824c0_*.py): v at function scope with a/na/rdir and/or e/f in blocks 124-125, e/f block alone no change, `CVec4 v = Rand..` 89, v block-scoped with the reuse 97, rest computed in the loop (`Vec4Sub(w, hv) * rf2`) 127-130, rdir/rlife declared at the top in either order 51, rest as `w -= hv` / `w.v = ..` / `w = Vec4Sub(w, hv)` 51, rest declared first 51, `CVec4 rest = Vec4Sub(w, hv)` 51. Before: esc552 116 -> 92: `p = Vec4Add(v, Vec4Add(hv, rest * rf2))` (header operator* = the game's `lea ecx,[slot]; fstp [slot]; movss xmm0,[ecx]`), and `(x * g_breakerRandScale) * spread + lo` parenthesised: unparenthesised VC multiplies by the spread local first (fmul [spread]; fmul [scale]), the game scale first; left: stack slots only (game shares a/na's slots with e/f/spread: a 0x50, na/e 0x30, f 0x40, spread 0x54; wrapping a/na/rdir in { } cost 97 -> 105) and the register choice in the AddSegment pushes. Older: score 194; esc501: the convention is the game's (tbl=EAX, kind=ECX, ret 0x24, conv SAME) once FxDoVehicleGlass calls it through the forwarding wrapper FxSpawnGlassCall: R11, the caller passes its aligned CVec4 locals by address (215 -> 194); left: frame 0xd4 vs 0xf4 and the stack slots of the float temporaries; esc430: frac computed in each arm of `if (one)` (no `last` local), 231 -> 215. The convention was NEVER the game's: esc179's own sources (a9ab3b70) built with today's harness give the same DIFF, so esc179's "matches" was a misreading. kind is register-INELIGIBLE in our body: declaration order (tbl, kind) gives identical bytes, CONV_STACK(tbl) leaves no register param at all (244); restoring esc179's driver CallGlass changes nothing. Cause open (FxSpawnSteam's identical kind use gets EAX). esc428: the convention is DIFF (ours tbl=EAX only, kind on the stack, ret 0x28) and it is NOT the driver's -inlT60: the same verdict at -inlT56 and at the default threshold; the esc224 order (stack params first, kind, tbl last) gives no register param at all (ret 0x2c), reverted. esc179: Rand*InRange called directly and assigned, 272->237;convention matched then (tbl=EAX, kind=ECX, ret 0x24, bool flags) and the loop shape is as the game; differs: constants 0.5/0.75 hoisted at entry, x87 frac conversion, smaller frame (0xd4 vs 0xf4), second-flag and force handling (game pushes the raw force dword); tried: kind/tbl declaration order, ternary base, bool zero/one)
// As FxSpawnSteam, for the glass shards: the velocity is drawn from a symmetric box mirrored to the
// side of `axis`, the velocity scale comes from vel, and the shard's size/alpha from a four-vector.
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
    float lo = def->m28 * intensity;
    SFxFloatRange rsize;
    rsize.base = lo;
    rsize.scale = def->m2c * intensity - lo;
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
    CVec4 v;        // esc668: function scope, so it keeps a slot of its own below e/f (92 -> 82)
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
                v += dv;                                     // esc668: the velocity goes back into v (the game's slot)
                CVec4 r;
                r = RandVec4InRange(rng, &rlife);
                streak->AddSegment(*pos, v, tf->m_time, (lighting->b - r.z) * r.w + lighting->a, r.z, r.y, rf, r.x,
                                   zero, n >= n0);
            }
        } while (n);
    }
}

// 0x182920 (flag=AL, fx/p/vel1/vel2/up/scale/h on the stack, ret 0x1C): the effect spawner behind the impact effects.
void __stdcall FxSpawnImpact(bool flag, void *fx, const CVec4 *p, const CVec4 *vel1, const CVec4 *vel2,
                             const CVec4 *up, float scale, float h);

// ---- added by p407_phys ----

// FUNCTION: 0x00182920 ?FxSpawnImpact@@YGX_NPAXPBUCVec4@@222MM@Z
// h4b: 22 -> MATCH once CTrail::AddPoint 0x365D0 takes `big` last (pos, vel, height, time, big). Older: ( h2b: 22, no gain from a `big` local, `n < count`, a ternary, trail / time locals (22), by-value __m128 wrappers 59-137, time before the vector 38. h1b 138 -> 22: the velocity is a {base, scale} range (dead base = the extra 16-byte slot), the box corners pmax/pmin through Vec4Add/Vec4Sub, `s` multiplied into vel after the RandPointInRange call through _mm_load1_ps(&s), vel += jitter, `push = u; push *= dot; vel -= push`. Left: only the AddPoint call set-up: the game loads fx->m_time into EDX before `movaps xmm0,[eax]` (the RandPointInRange result), ours copies the result first and takes EAX for the time; tried, all 22: a CTrail pointer local before/after, m_time in a local, copy-construction of pos, a __forceinline wrapper with const& / by-value-style pos, the pos temporary passed directly (26), fxArg re-read (30), exact clobbers in the AddPoint stand-in. esc219: best score 206: the x*0.25f+0.25f fold is gone with the multiply and the add in two statements (211 -> 206; LerpF(0.25f, 0.5f, r) 214, 0.25f + r*(0.5f-0.25f) 211); esc179: RandPointInRange called directly, w assigned from it then added to q*s (in-expression 230; game: call before the q*s product), pos assigned, 220->208; the game keeps x*0.25f+0.25f as fmul/fadd where ours folds it to (x+1)*0.25 (tried 0.25f+x*0.25f, quarter.x operands: no change);flow, constants, RNG/call sequence and the final FxGlassSpray call match; differs: frame (game 0xe4, ours 0xb4: the game keeps lo/quarter/hi/up/ranges/diff in separate 16-byte slots with diff at +0xe0) and XMM numbering (game: scale in XMM5, k in XMM3; ours XMM6/XMM2); tried: scalar vs Dot() for the plane test (Dot is right), LengthSq/Sqrt k, range build order; the extent starts a false function at 0x182AB0; esc367: score now 213 (frame 0xe4 vs ours 0xa4): scorebisect puts the 206 -> 213 step at 2c80462e, esc248's faithful CTrail::AddPoint leaf stand-in (the opaque call removed; xmmclobber finds no clobber-set difference), so the 206 was measured against an unfaithful stand-in)
// The sparks of one impact: int(scale + carry) trail points (seven times the rate when `flag` is
// set, the extra ones drawn big) from around p, drifting between the two contact velocities and
// pushed out of the plane of `up`, then a glass-style spray at 0.6 of the scale.
void __stdcall FxSpawnImpact(bool flag, void *fxArg, const CVec4 *p, const CVec4 *vel1, const CVec4 *vel2,
                             const CVec4 *up, float scale, float h)
{
    // h3b: no CONV_STACK pins: the vector pointers' pins made every caller's vectors escape (0x183EF0 33 -> 0)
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
            // esc219: two statements; in one expression VC factors `x * 0.25f + 0.25f` into
            // `(x + 1) * 0.25f` (fadd 1.0; fmul), the game keeps fmul 0.25; fadd 0.25.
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
    FxGlassSpray183140(vel1, 0, (CB3EffectsManager *)fx, p, *vel2, 0, *up, scale * 0.6f, h);
}

// ---- p345_phys: 0x182CB0 (a burst of trail points and sparks along a segment) ----

// esc499: FxBurst182CB0 and FxGlassSpray183140 hold CVec4 locals and pass them by address to
// CSparkPool::Add (0x43FC0: pos=EAX, vel=EDI, height=XMM5); a direct call costs its register
// params (R11). This wrapper holds no aligned object (esc44/esc497).
static __forceinline void FxAddSpark(CSparkPool *pool, const RwV3d &pos, const RwV3d &vel, float height, float time)
{
    pool->Add(pos, vel, height, time);
}
// FUNCTION: 0x00182cb0 FxBurst182CB0 (h13b MATCH, 12 -> 0: `lo2 = c; lo2 *= k;` instead of `lo2 = c * k`. h4b 183 -> 12: one velocity vector `v` for the trail point and the spark (144, frame 0x144 = game), the A and C ranges filled after B (62), half before q (12); the CONV pins were not needed. Left: `c.y` store and the load of c come two rows early (c's store order, declaration order, separate assignments: 12-16; other product orders 63-242). Older: h1b 193 -> 183: the drift q..dir*0.5 is a {base, scale} range (its dead base is the extra slot); left: slots of the constant vectors (game a 0x70, b 0x60, c 0x50, d 0x20, quarter 0x30; own blocks per box 185-237), `half` as a named copy 185. w57a no change 193: the five constant vectors as ctor-built expression temporaries (`struct : CVec4 { ctor(x,y,z) }`, `SFxV3(-3, .5, -3) * k`) put all four in ONE packed temp slot (0x20) and quarter at 0x30 as the game, but the game's a/b/c sit in three distinct slots (0x70/0x60/0x50) with all constants stored before the products: 204; with only d a temporary 203; so a/b/c are named locals and d / nq share a lower slot than quarter for a reason not found; w49ab 228 -> 193 (insns 277 -> 269 = game, frame 0x144 = game): (1) `CVec4 nq = -quarter; rangeB.base.v = nq.v; rangeB.scale.v = sub(quarter, nq)`: the asm operator- copies r out through four integer moves into whatever it is assigned to (`rangeB.base = -quarter`, `.v = (-quarter).v`, `nq` read back through rangeB.base: 8 extra instructions, rangeB.base at 0x90 as dwords); a named nq read for both the base and the scale gives the game's `movaps [esp+0x20],xmm0 / movaps xmm0,[esp+0x20]` (228 -> 200); (2) a/b/c/d/quarter/lo/hi/nq in one inner block with the three ranges declared before it (200 -> 193, frame 0x154 -> 0x144: q/dq reuse the constants' slots as in the game). Left: quarter sits at 0x20 and d/nq at 0x30 (game d/r 0x20, quarter 0x30), step/p/inv slots 0x80/0x40/0x3c (game 0x30/0x50/0x4c), k in XMM1 (game XMM0); no change: declaration order of d/quarter, nq in its own block, `k` as a ternary; worse: d in its own block with hi2 assigned (248). Older: esc440 357 -> 297: the rate add per arm (`if (big) total = rate*7 + acc; else total = acc + rate;`: the game loads rate inside each arm, acc first in the plain one) and `p.v = pos->v` (movaps copy), 357 -> 322; `vec = Vec4Add(q, dq * r); CONV_EXPOSE(vec);` (the game builds vec BEFORE the first RandPointInRange call and adds it from its slot), 306, the same for vec2, 297; tried: the a..d constants and the lo/hi products in their own block (373); left: the range set-up slots (game a 0x70, b 0x60, c 0x50, d 0x20, -quarter's temp in d's slot) and frame 0x144 vs 0x134; esc179: RandPointInRange called directly inside the expressions, 371->356;convention (dir=EAX, fx on the stack via CONV_STACK, ret 0x18) and flow/constants/callee set-up are as the game, but the setup of the three random ranges differs: the game interleaves the four constant-vector products (k in xmm0, constants -3/13/0.5/0.25 held in xmm1/2/6/3) and spills to [esp+0xa0..0xf0] while ours keeps k in xmm1 and orders the movaps/mulps differently (frame 0x134 vs 0x144), which shifts the loop's stack slots; tried: ranges built directly, four named products then ranges, quarter vector before/after, CONV_STACK on fx)
// Emits int(rate + carry) trail points (and, on every other random draw, a spark) spread along the segment
// pos .. pos + vel, with random offsets scaled by the length of dir; run twice (the second time at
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
        CVec4 lo2 = c;                  // h13b: copied, then scaled: the last two rows (12 -> 0)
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


// m4p (6): range set-up through helpers, equal arms, AssignRef on the vectors 6-130; what is left is the order of two reloads at the loop head.
// m12l (6): 17 forms: dead assignments 6, separate vectors 34, a scale-first range 7.
// m9l (6 unchanged, 14 forms): an else arm or a self assignment 6; equal arms on n in the loop 122-235, and they break six neighbours.
// m22p: MATCH with g_breakerRandScale not escaped in the harness (6 -> 0; escaped in the link: 6).
// FUNCTION: 0x00183140 ?FxGlassSpray183140@@YGXPBUCVec4@@HPAUCB3EffectsManager@@0ABU1@02MM@Z (history: i7b: 6 in the harness, now with the real CSparkPool::Add 0x43FC0 linked; `vel` escapes through CONV_EXPOSE (without it 78, as the link gave: the old stand-in of Add stored its pointers and hid that). h2b: 6, unchanged by a separate product vector, assign then +=, intrinsics or an int loop; add operands swapped 77, scale product first 8. h1b 170 -> 6: the velocity is a {base, scale} range and so is the speed factor (SFxFloatRange), pmax/pmin through Vec4Add/Vec4Sub, k after the constants, s in two statements, the push form. Left: only the order of the two reloads at the loop bottom (game rangeV.scale then rangeV.base, ours the reverse); 40 forms tried, all 6 (local v0/v1 copies, scale before base, declaration order and names of the range, while / for, r inline, CONV_EXPOSE of vel). w49ah 172 -> 170: `w.v = _mm_add_ps(RandPointInRange(..).v, (q * s).v)` (the call operand first, q*s after it as in the game's `call; mulps; addps`: ours still multiplies before the call and sinks nothing); the game stores q = v0 + diff*r to its own slot ([esp+0x40]) before the second rng and reloads it after the call (that slot is the frame's 0x10 difference, 0x104 vs 0xf4); tried w49ah: a named `jitter = RandPointInRange()` 194 (q's add sunk below the call, v0 reloaded), `w = Rand..; w.v = add(q*s, w.v)` 176, `CVec4 q = Vec4Add(v0, diff * r)` 182; older: w23b 240 -> 172: the spark loop is `for (; n > 0; n--)` instead of `if (n > 0) do {..} while (--n)`: the conv verdict is SAME (tbl=EAX, kind=ECX; was ECX/EDX, the root of the DIFF(regs) lines in every caller: 0x181130, 0x1834E0, 0x182920, 0x1868A0, ...); the guard + do/while form made the allocator keep n in a callee-saved register and fx split around the Add call's EDI; left: frame 0xe4 vs 0x104, n/pool spill slots; esc224: (stack params..., kind, tbl) / (..., tbl, kind) / (kind, ..., tbl) all 244, callers +3..+5: the register params' homes come from the body (tbl copied to ESI), not the declaration; esc179: RandPointInRange called directly (in-expression for w; w-assigned-first and a named temp both 247), p assigned, 262->244;convention (game: tbl=EAX copied to ESI, fx=EBX, n and the pool pointer spilled to [esp+0x18]/[esp+0x50] because CSparkPool::Add takes vel in EDI; ours keeps tbl in EDX and pool/n in callee-saved registers) and frame (0x104 vs 0xc4); flow, constants and the call set-ups are as the game; tried: tbl first in the declaration, Dot() for the plane test, CSparkPool::Add stand-in fixed to vel=EDI; esc432: in the loop the game keeps fx in EBX and n in memory (`dec [esp+0x18]`) where ours keeps n in EBX and re-reads fx from [ebp+8] every iteration (EDI is Add's vel register); the game's frame keeps diff at +0x100 and two return slots at +0xd0/+0xe0 (its 0x30 extra); `w = RandPointInRange(..); w.v = add(q*s, w.v)` again 247)
// A spray of sparks from around pos along the segment tbl..axis, one spark pool per kind: int(size + carry)
// sparks whose velocities spread from the direction `vel` and are pushed out of its plane. Kind 3 scales the
// spread by the length of `spd`, the others by the length of tbl.
void __stdcall FxGlassSpray183140(const CVec4 *tbl, int kind, CB3EffectsManager *fxArg, const CVec4 *pos, const CVec4 &axis, const CVec4 *spd,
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
        CONV_EXPOSE(vel);       // i7b: the real CSparkPool::Add keeps no pointer to vel; without this the sum moves behind the call (78)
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

// ---- added by p353_phys ----

// esc499: FxBurst1834E0 holds CVec4 locals and passes &hi; calling AddParticle (0x3C0D0) directly
// costs its third scratch register (R11). This wrapper holds no aligned object (esc44/esc497).
static __forceinline void FxAddShapeParticle(CShapeParticlePool *pool, const CVec4 &colour, float size,
                                             float time, float height, const RwV3d &spin,
                                             const RwV3d &vel, const RwV3d &pos)
{
    pool->AddParticle(colour, size, time, height, vel, spin, pos);
}
// FUNCTION: 0x001834e0 ?FxBurst1834E0@@YGXPAUCB3EffectsManager@@PBUCVec4@@11MMPBUSFxPoints@@_N1@Z (l1t: 46 -> MATCH: the unread r.y^4 is kept by a volatile store, not by exposing the local. History: k1b 99 -> 46: `start` volatile, hi before lo in the third range, the segment's base read from s. i3p: the unread r.y^4 below; 2,100 climbed forms, none better; exposing `start` gives pos its ESI (-13) but costs the callers. h16b 126 -> 120: AddParticle takes vel before spin, as the call at 0x1839A5 sets them up. h4b 174 -> 126: `idx -= idx / 4 * 4;` on the variable itself gives the game's `neg ecx; lea edx,[eax+ecx*4]` (every one-expression form gives shl / sub), and the ranges' scale is written before the base. Left: start in ESI where the game has pos (a tie: with one use of start less, pos gets it; wrappers with another parameter order do not move it), the 1.0f / 0.001f constants' XMM register, the dead r.y^4 store (removed in all of 14 forms, dead `v * y4` included). h3b 130 -> 174 ON PURPOSE: f43g's CONV_EXPOSE(start) removed; it made every caller's velocity escape, and 0x184590 and 0x185360 match only without it. Left on top of the list below: start sits in ESI and pos in [ebp+0xc], the game the other way round. Tried for that: no `s` / s from start->v / s later or earlier, start or pos through a second pointer, idx as % 4 / signed / later, CONV_STACK_ASM(start) (all 174-233; the pin also costs 0x184590 and 0x185360). h1b 229 -> 130: the position is a {base, scale} range (its dead base is the game's extra 16-byte slot: the frame is right now), q by copy-init from Vec4Add, Dot() for the plane test, `push = dir12; push *= dot; p -= push`, hi's constants before lo's. Left: (1) the game's `neg ecx; lea edx,[eax+ecx*4]` for idx (kept in EDX over the constants, ours `shl; sub` into EAX: every form of a0 - 4 * (a0 / 4), int / unsigned / inline helper / -4 * q, gives the same code; idx computed later 160-208), which shifts the registers and the schedule of the set-up block; (2) the dead `r.y^4` store at [esp+0x18]: an operator* with an unused result, a scoped CONV_EXPOSE and a dead _mm_load_ss are all removed; a function-level exposed `fade` keeps the four instructions but takes a slot of its own (129, frame shifted), not kept. f43g 279 -> 229: CONV_EXPOSE(start) for the dead CONV_STACK(start) pin: start is no longer enregistered (it was ours' ESI), `pos` gets ESI and start is reloaded from [ebp+0x10] at each use as in the game; the other seven pins exposed one at a time: fx 362, count 383, pos / dir / h / pts / flag 279 (same code), all eight 469; left: frame 0x134 vs 0x144 and the range set-up order below; w49m 279 unchanged (re-measured; conv verdict agrees): `a0 - 4 * (a0 / 4)` for idx = same shr/shl/sub; the game's slots: s 0x70, dir12 0x80, diff 0x140 (top slot, frame 0x144 = ours + one CVec4); the game computes r.y*r.y*(r.y*r.y) right before the AddParticle call and stores it to the 4-byte slot 0x18 (the (int)count conversion temp) where nothing reads it in the loop (0x183954..0x18396E: `mulss xmm0,xmm0; movaps xmm1,xmm0; mulss xmm1,xmm0; movss [esp+0x24],xmm1` at three pushes deep): ours has none of those four instructions (not guessed, no source form known); w23b 285 -> 279: the particle loop is `for (; n > 0; n--)` (was if/do-while); FxGlassSpray183140's convention is SAME now (tbl=EAX), so the spray call's set-up is the game's except that ours still homes `start` ([ebp+0x10]) in ESI where the game homes `pos` ([ebp+0xc]) (regwebs: the same 5-use web in the first segment, only the parameter differs; diff from `s` instead of `*start` no change); then the game's `mov eax,[ebp+0x10]` for tbl vs our `mov eax,esi`; esc499 346 -> 329: AddParticle (0x3C0D0) called through the esc44 wrapper FxAddShapeParticle and the driver's stand-in replaced by a copy of the real body: callee conv SAME (pos=EAX this=ECX vel=EDX spin=EDI height=XMM5, ret 0xC); left as below, FxGlassSpray183140's own conv DIFF (ECX/EDX vs EAX/ECX); esc442 375 -> 346: the conv verdict is SAME now (end=EAX, ret 0x20; esc440's DIFF did not reproduce); `hi` doubles as the AddParticle colour (the game stores r.z, r.z, r.w*r.z into hi's slot, w = rC's 0.75; no col local) and rE is built before s/diff (the game's order; rE-first alone 377); tried: r as `lo` (the game's r slot is lo's, [esp+0x20]) 355; AddParticle stand-in with a 3-register sink 379 (R11: the sink gets two scratch registers; 0x3C0D0 is in the esc19 exception cluster); CONV_EXPOSE(pool) in FxGlassSpray183140 no change; left: ESI holds start where the game keeps pos (FxGlassSpray183140 takes start in EDX in ours, EAX in the game: its own convention DIFF), idx as shr/shl/sub vs the game's shr/neg/lea, frame 0x134 vs 0x144; esc440: conv verdict was DIFF(regs+ret); tried: CONV_EXPOSE(dir12) + `s.v = start->v` + CONV_EXPOSE(s) (375 -> 380, reverted); esc179: Rand*InRange called directly and assigned, 467->405;convention (end=EAX, ret 0x20, FxSpawnSteam/FxGlassSpray call set-ups, rng step and loop flow match in shape); differs: our end/pos land in ESI/EDI the other way round from the game (pos=ESI, end=EDI, fx=EBX), the game keeps rng=ESI while ours takes EDI, ours hoists the 4/6/7-lane range constants into XMM4/XMM6/XMM7 and the dir*1.2 / start copies into XMM3/XMM5 where the game keeps them on the stack ([esp+0x80], [esp+0x70], [esp+0x140]) with a bigger frame (0x144 vs 0x114); tried: end as first param (lands on the stack), end last, end second, signed vs unsigned idx)
// A burst along the segment start..end: four steam puffs, a glass-style spray, then `count` shape
// particles whose positions are spread along the segment and pushed out of the plane of `dir`.
void __stdcall FxBurst1834E0(CB3EffectsManager *fx, const CVec4 *pos, const CVec4 *MATCH_VOLATILE start,
                             const CVec4 *dir, float count, float h, const SFxPoints *pts, bool flag, const CVec4 *end)
{
    // k1b: start is MATCH_VOLATILE: the game reads it from [ebp+0x10] at every use, and pos gets ESI (99 -> 83). Exposing
    // it (f43g's CONV_EXPOSE) does the same here but makes the callers' velocities escape (h3b); this form does not.
    SFxTrailFx *tf = (SFxTrailFx *)fx;
    FxSpawnSteam(14, fx, pos, start, end, count * 4.0f, pts, 1.0f, 0, false, flag);
    FxSpawnSteam(15, fx, pos, start, end, count * 4.0f, pts, 1.0f, 0, false, flag);
    FxSpawnSteam(16, fx, pos, start, end, count * 6.0f, pts, 1.0f, 0, false, flag);
    FxSpawnSteam(17, fx, pos, start, end, count * 6.0f, pts, 1.0f, 0, false, flag);
    FxGlassSpray183140(start, 1, fx, pos, *end, 0, *dir, count * 16.0f, h);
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
    static const float kBurstDragHigh = 0.66874f;       // 0x003B03E8 (q37x, like the next one: the function's own, among the strings)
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
        // i3p (120 -> 99): the game computes r.y^4 here and stores it (0x183954..0x183970), but nothing reads it: a
        // leftover of the original. VC deletes the computation unless the store is volatile.
        // l1t (46 -> MATCH): only-matching form. A volatile STORE keeps the four instructions and lets the local share
        // the float conversion slot 0x18; an exposed local gets a slot of its own and moves every vector in the frame.
        float fade = r.y * r.y;
        *(MATCH_VOLATILE float *)&fade = fade * fade;
        // The colour is `hi` itself (w stays rC's 0.75): the game stores into hi's slot.
        hi.x = r.z;
        hi.y = r.z;
        hi.z = r.w * r.z;
        FxAddShapeParticle(&fx->pools[idx], hi, r.x, tf->m_time, h, *(const RwV3d *)&v, *(const RwV3d *)&p, *(const RwV3d *)pos);
        idx++;
        if (idx == 4)
            idx = 0;
    }
}

// ---- p407_phys: 0x183BD0 (the contact dispatcher of the effects manager) ----

// The cue table's sound kind for a car (by its record's byte +2).
static __forceinline int CueKind(const CCueCar *car)
{
    return g_cueTable[car->m_220[2]];
}

// ---- 0x1839E0: the effects' per-frame hit update (p551: harness-visible; mvp_loop54 draft) ----
// The entity slots (0x64B380, 0x30 each) as this pass reads them: kind, dead flag, the car at +0xC.
struct SFxHitSlot { signed char type; char dead; char pad02[0x0A]; CCueCar *car; char pad10[0x20]; };
// The contact cues (0x731FA0, 0x30 each = CTrackCue): the two slots at +0x24/+0x28, live flag +0x2C.
struct SFxCueSlot { char pad00[0x24]; SFxHitSlot *a; SFxHitSlot *b; bool live; char pad2D[3]; };
// (SFxBurstReq: above, with FxBurst186E70.)
#define g_fxCueSlots IN_OBJECT(g_world, 0x1235a0, SFxCueSlot (*)[])  // 0x00731FA0
#define g_fxContactCount IN_OBJECT(g_world, 0x1265a0, int *)  // 0x00734FA0
#define g_fxHitSlots IN_OBJECT(g_world, 0x3c980, SFxHitSlot (*)[])  // 0x0064B380
#define g_numEntities IN_OBJECT(g_world, 0x59480, int *)  // 0x00667E80
#define g_fxBurstReqs IN_OBJECT(g_world, 0x1265c0, SFxBurstReq (*)[20])  // 0x00734FC0
void __stdcall FxCarEffects185360(CCueCar *car, CB3EffectsManager *fx, bool player);   // 0x185360 (car=EBX; MVP draft below)
void FxTrailSparks(CB3EffectsManager *fx, SFxTrailCar *car);
void __stdcall FxHitSparks1868A0(CB3EffectsManager *fxArg, SCarBody *car);
void __stdcall FxHitContact(CB3EffectsManager *fx, CTrackCue *cue);
void __stdcall FxCar186030(CB3EffectsManager *fxArg, CCueCar *carArg);
void __stdcall FxBurst186E70(CB3EffectsManager *fx, SFxBurstReq *req);

// FUNCTION: 0x001839e0 ?FxUpdate_1839E0@@YGXPAUCB3EffectsManager@@@Z
// h2b 111 -> MATCH, the last 6 by CTrackAudio::Func_150480's parameter order (flag first), so the `Left` below is
// closed. (One counting-down for loop per list with its own variable, s->type at every use (walk pointer based on field 0), case 2 first in the source, HitSound / FxTrailSparks / FxBurst186E70 with fx first. Left: the `push 1` at the Func_150480 call; a MATCH in a scratch build with that function's parameters as (bool flag, const CVec4 *pos, float t) (build/reports/h2b.txt, merge item M1). The older notes below are superseded: p551: flow, calls and conventions follow the game; differs: register homes (game keeps fx only in its stack argument slot [esp+0x10], the slot counts in [esp+0xc]/`push ecx`, car=EBX loaded per case, hit-slot pointer in EBP; ours holds the count in a register and car in EDI) and the jump-table/branch displacements; tried: fx as register param (EBX for the whole body), CONV_STACK(fx) (kept: score 162), volatile fx local (195, removed esc104), plain fx (171); esc408 158 -> 154: the root cause is FxCarEffects185360's convention: the game calls it `push 1/0; push fx` with car in EBX (its body reads car through EBX from the first instruction), ours gave fx the EBX register (pushing car), so fx sat in EBX for this whole body; declared now (car, fx, player): fx/player on the stack in the game's order, but our 0x185360 draft (2032) still takes car from the stack ([ebp+8]) rather than EBX; CONV_STACK(fx) in 0x185360 with the old order gave 152 (car on the stack too); the rest follows once 0x185360 takes car in EBX: probably needs that draft's body closer to the game; esc546: 0x185360 now takes car in EBX (conv SAME), 160 -> 111)
// fx on the stack, ret 4. Contact cues -> FxHitContact; every live car slot of kind 0..2/4/6/7 with
// car+0x198 set -> its effect by kind (7 also gets the cue sound and the scrape sparks; 7 always the
// trail sparks); then the pending burst requests.
void __stdcall FxUpdate_1839E0(CB3EffectsManager *fx)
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
        // h2b: s->type written at every use (no local): the reference count picks the walk pointer's base.
        if ((s->type == 2 || s->type == 0 || s->type == 1 || s->type == 4 || s->type == 6 || s->type == 7) && !s->dead) {
            CCueCar *car = s->car;
            if (*(int *)((char *)car + 0x198)) {
                switch (s->type) {
                case 2:
                    FxCarEffects185360(car, fx, true);
                    break;
                case 0:
                case 1:
                    FxCarEffects185360(car, fx, false);
                    break;
                case 4:
                    FxCar186030(fx, car);
                    break;
                case 6:
                    ((SFxHitCar *)car)->HitSound(fx, CueKind(car));
                    break;
                case 7: {
                    unsigned char state = *(unsigned char *)&car->m_2BA;
                    if (state == 0) {               // steady contact: the sound only (0x183B08)
                        g_trackAudio.Func_150480(true, &car->m_matrix->row[3], car->m_194);
                        break;
                    }
                    if (state == 2)
                        g_trackAudio.Func_14DDF0((CCarEntity *)car, car->m_194);
                    else
                        g_trackAudio.Func_14E780(1, car->m_2B8, &car->m_matrix->row[3], car->m_194);
                    FxHitSparks1868A0(fx, (SCarBody *)car);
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
            FxBurst186E70(fx, req);
            req->pending = false;
        }
        req++;
    } while (--left);
}

// FxImpact's spray (kinds 3, 5, 6, 8). vel2 comes in by value: as an expanded parameter it is a compiler
// temporary, so it shares the VelocityAt return slot (the game's vel2 holds both returns and is copied
// onto itself; a named CVec4 vel2 gets a slot of its own). From decompdecomp (esc248).
static __forceinline void FxImpactSpray(int kind, SFxImpCar *car, void *arg, const CVec4 &p, const CVec4 &vel1,
                                        __m128 vel2, bool noRacer, bool flag)
{
    float h = p.y - car->def->m_34 + car->dmg->m_49c;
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
        FxSub188600(arg, &p, &vel1, (CVec4 *)&vel2, (const char *)&g_fxLowSparkSpeeds, h, f, flag);
        break;
    }
    }
}

// The cue sound for a car by its contact state (0: steady at the car's position, 2: crash cue, else the typed one).
static __forceinline void HitCarSound(CCueCar *car, const float &t)
{
    unsigned char state = *(unsigned char *)&car->m_2BA;
    if (state == 0)
        g_trackAudio.Func_150480(false, &car->m_matrix->row[3], t);
    else if (state == 2)
        g_trackAudio.Func_14DDF0((CCarEntity *)car, t);
    else
        g_trackAudio.Func_14E780(0, car->m_2B8, &car->m_matrix->row[3], t);
}

// The hit effects are called through wrappers that hold no aligned object, so FxHitContact's aligned
// body does not re-home their register parameters on the stack (esc44).
static __forceinline void CallFxHit183EF0(const SFxHitSrcB *src, SFxRumbleCar *carA, CB3EffectsManager *fx, SFxRumbleCar *carB)
{
    FxHit183EF0(src, carA, fx, carB);
}
static __forceinline void CallFxHitEffects(const SFxHitSrc *src, SFxRumbleCar *car, CB3EffectsManager *fx, SFxHitEnt *e)
{
    FxHitEffects(car, src, fx, e);
}

// FxImpact's body (0x184AD0) as an expansion, in FxImpact's (kind-last) parameter order: FxHitContact's
// car-on-car contact is it with kind 8.
static __forceinline void FxImpactBody(SFxImpCar *car, void *arg, const CPlayerCar *car2, const CVec4 *pos, int kind)
{
    bool noRacer = car->racer->m_1920 == 0;
    bool flag;
    if (car->m_210 || kind == 8)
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
// h2b 12 -> MATCH: the parameter order of CTrackAudio::Func_150480 (bool flag, const CVec4 *pos, float t). The
// scheduling explanations below are superseded. (Older: esc292: the 0x150480 stand-in given the game body's early-out shape moves pos to the stack (68-70: any early return in that stand-in changes its convention), so the push-late of the flag needs the real 0x150480 body (src/audio/audio_015.cpp, whose callers 0x14E960 MATCH with the push after `add edx,0x30`) or a stand-in of the same register pressure; esc248: 290 -> 18 with decompdecomp's body (b loaded first, case 7 as FxImpactBody with kind 8, CueKind, HitCarSound taking const float &, empty case-6/7 blocks reading m_t), FxImpact declared kind-last, FxHitEffects car-first and no driver call to FxHitEffects; left: three scheduling swaps, `lea edx,[esp+0x20]` before `test ecx,ecx` in case 7 and `push 0` before `add edx,0x30` at both Func_150480 calls (the game pushes after, also at 0x183AFC and 0x14EA3D); tried for those: the 0x150480 stand-in with flag tested instead of CONV_STACK (76, convention broke), pos used after the opaque call (150), CONV_STACK_ASM(flag) (bool operand does not assemble); f4c (score 12 = only the two `push 0` / `add edx,0x30` swaps are left): the real 0x150480 body pasted into corona.p407.cpp, also with two more callers (plain frame + variable flag, variable this), takes this in ESI in this harness (146); stand-in with `__asm mov al, flag` instead of CONV_STACK (12), stand-in reading pos->x instead of forwarding pos (12), pos and t as locals in HitCarSound (12, same code); f6a (still 12): the real 0x150480 body in the harness WITH a Play 0x1CD8D0 stand-in taking player=ESI / params=EDI gets this=EAX as the game (R3f: the body writes ESI, so `this` is copied; f4c's ESI entry was the missing Play convention) and the caller still pushes before the add, so the callee is ruled out; stand-in without CONV_STACK(flag) (12, same code); HitCarSound with a `bool flag` or `char flag` parameter passed to both calls (FxUpdate 0x1839E0 passes 1 to both, 0x14E960 0 to both: one inline helper in the original) 12, same code; with the audio object as a `CTrackAudio *` parameter 110. The matching site in 0x14E960 differs only in having no `mov eax,imm` for `this` after the push (this is live in EAX there): a scheduling tie around the three one-uop instructions and the push; older notes: both jump tables (kinds 0..7, fall-through cases) are produced and the case bodies follow; differs: register homes (game: cue=ESI, secondary entity=EDI, primary car=EBX loaded late; ours cue=EBX, primary car=ESI loaded in case 0) and the 0x60-vector copies; tried: cached primary-car local vs re-reading p->m_car at every use (macro), if-chain vs fall-through switch)
// Picks the lower-kind emitter of a contact as primary and spawns the effect for the pair: kinds 0..2 with
// 0..2 (FxHit183EF0), with 3/4 (FxHitEffects), with 6 (FxImpact), with 7 (a spray at the contact);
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
            CallFxHit183EF0((const SFxHitSrcB *)cue, (SFxRumbleCar *)pc, fx, (SFxRumbleCar *)s->m_car);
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
            HitCarSound(s->m_car, s->m_car->m_194);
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
    g_trackAudio.Func_14E960(cue);
}

// ---- p357_phys: 0x184590 ----
// CInput::JoltSmall / JoltLarge as the game expands them (header inlines; src/game/game_004.cpp).
// h2b: `in` is a parameter (the members' `this`) and the level is indexed at every use: that is what keeps
// `lea ecx,[eax*4+largeAmount]` for its two stores; a local `in` or a level pointer folds it away.
static __forceinline void FxJoltSmall(CInput *in, char player, float time, unsigned mask = 1)
{
    if (in->rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
        return;
    if (in->CanRumble(player, mask) && time > in->smallTime[player])
        in->smallTime[player] = time;
}
// h4b: the amount is stored before the time and the fade. With it stored last VC merges the clamped tails of two jolts
// expanded in one function (0x184590, 0x185360); the game keeps them apart.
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
// CInput::Jolt (0x17EC0) as the game expands it: player stays an int (a dword load of the racer's index) and
// becomes a char only at JoltSmall/JoltLarge's parameter (`movsx eax,cl` inside the expansion).
static __forceinline void FxJolt(int type, int player, float amount, float time, float delay, float fade,
                                 unsigned mask)
{
    switch (type) {
    case 0: FxJoltSmall(&g_game.input, player, time, mask); break;
    case 1: FxJoltLarge(&g_game.input, player, amount, time, fade, mask); break;
    }
}

// ---- p363_phys: 0x183EF0 ----
// The rumble tail for one racer of 0x183EF0 (both cars use the same mode-0 tuning).
static __forceinline void FxHitRumble0(float amount, int playerId)
{
    FxJolt(g_fxJoltMode0, playerId, amount * g_fxJoltScale0, g_fxJoltTime0, 0.0f, g_fxJoltFade0, 1);
}

// FUNCTION: 0x00183ef0 ?FxHit183EF0@@YGXPBUSFxHitSrcB@@PAUSFxRumbleCar@@PAUCB3EffectsManager@@1@Z
// MATCH h3b (64 -> 0): FxSpawnImpact's pointer pins (CONV_STACK of its vector pointers) made vel1 / vel2 escape here,
// so `vel1 - vel2` loaded vel2 on its own instead of folding it, and that load order also decides the slots of vel1, vel2
// and the return temporaries. Without the pins: plain locals in one block, `n += 10` before the shift, axisB read
// before -d. Notes from before the match (their slot theories are superseded):
// h2b: 99 -> 64: FxJoltLarge takes the input object as a parameter and indexes largeAmount[player] at every use
// (the game's `lea ecx,[eax*4+level]`; the JoltLarge notes below are solved). Left: vel1/d slots, carB's m_vec reload.
// esc567: 129 -> 99: the driver no longer escapes &g_fxJoltFade0 (tools/escprune.py).
// esc544: 140 -> 129. The middle (sparks/steam/kick-up, d = vel1 - vel2) is the forceinline FxHit183EF0Mid taking
// vel2 as a by-value __m128 (FxImpact's esc248 form; a const& gives 140 back, unnamed by-value args 199, a CVec4
// by-value param does not compile: C2719), frame 0x68 = game; vel1 at function scope (in the block: 137). Left:
// the second VelocityAt temporary at +0x20 (game +0x60, vel2's slot), vel1/d slots swapped (declaration order
// does not move them), the JoltLarge tail (esc193) and carB's m_vec reload in racer B's block.
// esc434: 277 -> 140. The k/n block now matches: `!(dist <= 1500)` (comiss 1500,dist; jae to the shared k=0),
// `dist >= 20000 ? 25 : compute` order, n as `dist <= 700 ? 0 : dist >= 20000 ? 24 : compute` from one dist
// local; pts in an inner block (221 -> 146: frame overlay is by block scope) and vel1/vel2 in a block ending
// after d (-> 140). Left: frame 0x78 vs 0x68: the game puts BOTH VelocityAt return temporaries in vel2's own
// slot (+0x60; temp copied onto itself), ours gives the second its own slot; vel1 +0x60 vs game +0x50, so
// the vel slots shift. Tried with no gain: `CVec4 d` declared right after p (no change at all), copy-init
// of both velocities (frame right but RVO drops the game's copies: 168), copy-init vel2 only (161), a
// __forceinline VelocityAt wrapper for vel2 (154). The JoltLarge note below still applies.
// esc193: the rumble tail is CInput::Jolt expanded (FxJolt, int player: the dword m_27d0 load now matches): 264 -> 258;
// left in the JoltLarge block: ours loads the fade global before the mode switch and drops the game's
// `lea ecx,[eax*4+level]` (same with a level pointer before/inside the if, const-ref time/fade, mask/delay params);
// best score 258.
// p516_r3f: boundary fixed (src=EAX->ESI, carA=EBX direct): FxHitContact calls it through the CallFxHit183EF0
// wrapper (esc44). Left: (older note follows) calls and push sets, the Steam/Burst/PlacePos/188600 call set-ups and the rumble tail logic match in shape; differs: frame 0x78 vs 0x68 (the game keeps vel2 at +0x60, d at +0x40; ours vel2 at +0x40, d at +0x60) so every later slot shifts, the k/n block is laid out differently (game: n computed once in a join after both k paths, hit arm placed in the middle), the game loads racer->m_27d0 as a dword where ours loads a byte, and the Jolt tail loads/stores differ in constant order; tried: three k/n layouts, int type, 1500<dist operand order, Length once, Dot(-d) without a named temp, open-coded jolt tail (CanRumble became a call))
// Sparks, steam and rumble for a contact between two cars: like FxHitEffects (0x184590) but the
// height of the contact is averaged over both cars and both racers get a jolt along the relative velocity.
void __stdcall FxHit183EF0(const SFxHitSrcB *src, SFxRumbleCar *carA, CB3EffectsManager *fx, SFxRumbleCar *carB)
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
        if (carA->m_210 || carB->m_210) {
            hit = true;
            float dist = src->dist;
            if (!(dist <= krSteamMiddle)) {   // the game's `comiss 1500,dist; jae k0` with the compute arm falling through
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
            float hA = (carA->dmg->m_49c + p.y) - *(float *)(carA->def + 0x34);
            float hB = (carB->dmg->m_49c + p.y) - *(float *)(carB->def + 0x34);
            if (hA > 1000.0f)
                h = hB;
            else if (hB > 1000.0f)
                h = hA;
            else
                h = (hB + hA) * 0.5f;
            if (n != 0)
                FxBurst1834E0(fx, &p, &vel1, &g_vecUp, (float)n, h, &pts, hit, &vel2);
            if (k > 0.0f)
                FxSpawnSteam(2, fx, &p, &vel1, &vel2, k, &pts, 1.0f, 0, false, true);
        }
        if (alt) {
            SFxPlaceCar *pc = (SFxPlaceCar *)carB;
            if (((SFxCrashCarEx *)carA)->m_215 == 1)
                pc = (SFxPlaceCar *)carA;
            p = FxPlacePos(pc, &p);
        }
        FxSub188600(fx, &p, &vel1, &vel2, (const char *)&g_fxHitSparkRange, h, 1.0f, hit);
        d.v = _mm_sub_ps(vel1.v, vel2.v);
    }
    if (!(LengthSq(d) < 2.3283064e-10f)) {
        float sp = d.Length() * 0.05f;
        float amount = ClampF(sp * sp, 0.0f, 1.0f);
        d.Normalise();
        SFxRumbleRacer *racerA = carA->racer;
        if (racerA->m_1920 == 0) {
            float dot = carA->m_vec->Dot(d);
            float side = ClampF(-dot, -1.0f, 1.0f);
            (void)side;
            FxHitRumble0(amount, racerA->m_27d0);
        }
        SFxRumbleRacer *racerB = carB->racer;
        if (racerB->m_1920 == 0) {
            const CVec4 *axisB = carB->m_vec;
            float dot = axisB->Dot(-d);
            float side = ClampF(-dot, -1.0f, 1.0f);
            (void)side;
            FxHitRumble0(amount, racerB->m_27d0);
        }
    }
}
// h3b: the two tuning sets of 0x184590 (B while the racer is crashing). A helper each: the player index is then loaded
// after the amount, as in the game.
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
// MATCH h3b (134 -> 0): the callees' pointer pins removed (FxSub188600, FxBurst1834E0: vel1 / vel2 no longer escape,
// 134 -> 93); the two jolts' clamped tails stay apart (-> 8; h4b: from FxJoltLarge's store order, not two symbols); one helper per
// tuning set (player loaded after the amount). Notes from before the match (superseded): (h2b 148 -> 134: FxJoltLarge takes the input object as a parameter and indexes largeAmount[player] at every use. Left: the game puts d in vel2's slot and subtracts vel2 from memory (d as a reference to vel2: frame right, vel1/vel2 crossed, 139-161 in 8 forms), and our two jolt tails merge. Older: w23b 153 -> 148 (frame slot order vel1 0x34 / vel2 0x44 now the game's, from the relative velocity going into its own CVec4 `d` instead of back into vel2: the in-place store counted as a vel2 reference and put vel2's shared slot below vel1's; left: d has its own slot (frame 0x64 vs 0x54; the game stores the difference over vel2's slot and loads vel1 first, subps with vel2 as the memory operand, and its racer/m_1920 loads precede the vel2 copy); tried: d declared before vel2 / at function scope 155, `CVec4 d(vel1.v); d -= vel2` 148 (same code), CVec4 vel2 = FxHitVelocity() 190, noRacer before hit 148; esc567 172 -> 153: harness/physics/corona.p357.cpp no longer escapes &g_fxJoltFadeA/&g_fxJoltFadeB (tools/escprune.py); convention (src=EAX, car=ECX, ret 8), call set-ups, frame 0x54 and the rumble tail logic are as the game but the register homes differ: game src=EBX (reused for h later), car=EDI, n=ESI, ours src=EDI, car=EBX, n=EDX; game loads dist into XMM0 before each compare (comiss xmm1,xmm0) and keeps 20000 in XMM2, ours compares against memory; the n/k blocks are scheduled differently; vel2 = vel1 - vel2 goes through xmm1 in ours; tried: if (alt) first, ClampF for both clamps; not tried: dist as a local, k/n helpers; esc193: the jolt tail as two FxJolt (CInput::Jolt) expansions with the int player: 350 -> 288, the JoltLarge block keeps the fade-load hoist / missing lea of 0x183EF0; best score 288)
// esc549: 175 -> 172: the VelocityAt assignment in its own block and the rest of the body in a sibling block, so the
// return temporary shares vel2's slot: frame 0x54 = game. Left: vel1 (ours +0x50) and the vel2 group (+0x40)
// swapped against the game (vel1 +0x40, vel2 +0x50; vel1 declared before p, or a named block temp `t`: 172/193),
// the JoltLarge `lea ecx,[eax*4+level]` (a float& setter helper: no change) and its untail-merged copies.
// esc434: 276 -> 175 with 0x183EF0's k/n form (`if (hit) { dist local; if (!(dist <= 1500)) {dist >= 20000 ? 25 :
// compute} else 0 } else 0`, n from its own dist local as `<= 700 ? 0 : >= 20000 ? 24 : compute`): the k/n block now
// lines up. Left: frame 0x64 vs 0x54 and slot order: the game has vel1 +0x40, vel2 +0x50, the VelocityAt return temp
// in vel2's slot and the FxHitVelocity/FxPlacePos temps at +0x20; ours swaps vel1/vel2 and gives the second temp its
// own slot (same symptom as 0x183EF0). Declaring vel2 before vel1 changed nothing (slot order is not declaration order).
// Sparks and steam for a contact (scaled by its distance), the kick-up of 0x188600, and the
// controller jolt for the player's car when the relative speed is high enough.
void __stdcall FxHitEffects(SFxRumbleCar *car, const SFxHitSrc *src, CB3EffectsManager *fx, SFxHitEnt *e)
{
    CVec4 p;
    p = src->pos;
    CVec4 vel1;
    {
        vel1 = ((const CPlayerCar *)car)->VelocityAt(&p);   // esc549: own block (temp shares vel2's slot)
    }
    {
    CVec4 vel2;
    vel2 = FxHitVelocity(e, &p);
    bool noRacer = car->racer->m_1920 == 0;
    bool hit = car->m_210;
    float k;
    if (hit) {
        float dist = src->dist;
        if (!(dist <= krSteamMiddle)) {   // esc434: as 0x183EF0 (comiss 1500,dist; jae to the shared k=0)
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
        h = (car->dmg->m_49c + p.y) - *(float *)(car->def + 0x34);
    if (n != 0 || k >= 1.0f) {
        SFxPoints pts;
        FxPoints180650((const float *)(car->def + 0x5C), &pts);
        if (n != 0)
            FxBurst1834E0(fx, &p, &vel1, &g_vecUp, (float)n, h, &pts, hit, &vel2);
        if (k > 0.0f)
            FxSpawnSteam(2, fx, &p, &vel1, &vel2, k, &pts, 1.0f, 0, false, true);
    }
    if (noRacer)
        p = FxPlacePos((SFxPlaceCar *)car, &p);
    FxSub188600(fx, &p, &vel1, &vel2, (const char *)&g_fxHitSparkRange, h, 1.0f, hit);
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
            if (racer->m_18fa != 0)
                FxHitRumbleB(amount, racer->m_27d0);
            else
                FxHitRumbleA(amount, racer->m_27d0);
        }
    }
    }
}

// FUNCTION: 0x00184ad0
// Impact effect for kinds 3, 5, 6, 8: the contact velocities of both cars at pos and the height of
// pos above the car's reference point go to the effect spawner (0x188600).
void __stdcall FxImpact(SFxImpCar *car, void *arg, const CPlayerCar *car2, const CVec4 *pos, int kind)
{
    bool noRacer = car->racer->m_1920 == 0;
    bool flag;
    if (car->m_210 || kind == 8)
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
    CVec4         m_1d0;                // +0x1D0
    CVec4         m_1e0;                // +0x1E0
    char          pad1F0[0x204 - 0x1F0];
    const CMatrix *m_204;               // +0x204
    char          pad208[0x215 - 0x208];
    unsigned char m_215;                // +0x215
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

// The generator step as the game inlines it on the effect objects' own generators (w51f: moved up from the
// spark code): one expression, so the compiler adds b to the high half first (`mov ecx,[b]; sar; shl;
// add edx,ecx; add eax,edx; store a; fild [a]; add eax,ecx; store b`).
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

// CStreak::AddSegment (0x35C00, src/render/render_007.cpp) as 0x184BE0 and 0x18AB50 expand it: same body, inlined.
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

// m4p (38): 22 forms of the count sums and of dx, 38-76; both fraction globals read as volatile 35 (not kept).
// m10l (38): 20 more forms 38-100; n, the fractions or the box corners copied out with memcpy 82-170.
// m12l (19): 11 forms: age / vel declaration order and `* one` on the box differences 19-79, on row 0 187.
// m11l 38 -> 19: `float one = 1.0f` inside BOTH products of the counts (either one alone 38): the second accumulator is added from memory as in the
// game. Left: box.hi.x in XMM3 and the product in XMM6 (ours exchanged, 7 rows), age reloaded one instruction early. 51 forms, 19-187.
// m14l (19): the half sizes named or by getter, `* one` 19; the centre in two statements 181; age by a ternary 40; 8 forms.
// m22p: MATCH: x offset splatted from its own float behind the z offset (19 -> 6), g_breakerRandScale not escaped (6 -> 0; escaped in the link: 6).
// FUNCTION: 0x00184be0 ?DoVehicleSub184BE0@SFxCrashCarEx@@QAEXPAUCB3EffectsManager@@USFxPoints@@@Z (history: h15b 99 -> 38: the body corners are one {lo, hi} box (the game's frame and slots), the width is clamped in place in r.z, a while loop. Left: the count's second accumulator is added from a register in ours, dx / center.x registers, the loop's pad. 1,100 climber builds and 20 written forms of the counts, dx / dz and the centre give no less. h6b 210 -> 99: the first block and the loop are the game's (car->damage read at every use, z clamped into a local, `up.v =`, the spans through FxSetRange / FxRandInRange, the z term's product in a named `dz`). Left: frame 0x124 vs 0x134 (the game gives `a` its own slot 0x60, shared with RandVec4InRange's result; ours puts it in p's and the result in one of its own), which moves every slot and the loop's pad; 1.0f loaded after v2 in the game, before it in ours. ~1,200 climber builds; p / up at the top 193, p reused as lo 213, a / b constructed 111. h1b 608 -> 210: three {base, scale} ranges (hi product before lo), center summed in two statements around r0/r2, the segment write is CStreak::AddSegment inlined (force = false), the generator through `fx->rng` and not a CRandom * local (302 -> 216: the game reloads both words per step), r.x copied before the third step, streak set before the count test, p built in place. Left: frame/slot order, `lea` register rotation from the first block (game ECX, ours EAX for car->damage), the first-block temporaries. w51f 615 -> 608 (the three per-particle generator steps through SparkRngStep (hi + b first, locals) instead of rng->Int(): the game's `mov ecx,[b]; sar; shl; add edx,ecx; add eax,edx` order; left: ours spills the step's value to [esp+0x14] before the fild, the game does `fild [esi]` straight from the stored word (SparkRngMem, Advance + `rng->a`: 615 / 608); the same row as SpawnSparksAlongLine's); esc179: RandVec4InRange called directly and assigned (game reads the result through EAX), 650->649; first half transcribed and this=ECX/pts/0x180650 call match; differs: frame 0x134 vs ours 0xd4 (the game spills the b0/v60/c0/v40/d0/v20 vectors to stack slots 0x80-0x130), the 0x18ab50 stand-in takes this on the stack/ESI instead of EAX (so its call-site differs), and the loop body is not compared past the emit-count split; tried: movaps copies via assign, PIN_METHOD for this=ECX, stand-in this-first/after/shift-busy-ECX)
// A burning car's flame sparks: once the burn flag is set the flame object is placed at the car's
// damage point, then for the rest of the burn (fading with its age) streak particles are emitted
// across the car's body box into the two streak rings, trailing the car's own velocity.
void SFxCrashCarEx::DoVehicleSub184BE0(CB3EffectsManager *fxArg, SFxPoints pts)
{
    SFxBurnCar *car = (SFxBurnCar *)this;
    SFxBurnFx *fx = (SFxBurnFx *)fxArg;
    CVec4 vel;
    vel = car->vel;
    float age = fx->time - ((float *)car->damage)[0xFFC / 4];
    const CMatrix *m = car->m_204;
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
        g_fxFireSys.Func18AB50(&p, &up, &vel);
        car->damage->flags &= 0xFB;
    }
    if (car->m_215 == 1)
        age *= 0.5f;
    else
        age *= 1.3333334f;
    float life = 1.0f - age * age;
    if (life <= 0.0f) {
        car->damage->flags &= 0xFD;
        return;
    }
    float speed = vel.Length();
    float one = 1.0f;                           // m11l: in both products, no instruction; the sum then lands in n's register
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
    SFxBodyBox box;                     // h15b: one struct (99 -> 60, the game's frame and slots)
    box.lo = car->m_1d0;
    box.hi = car->m_1e0;
    // m22p: the z offset first, the x offset splatted from its own float (19 -> 6: hx in XMM3, the product in XMM6)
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
        if (r.z >= 1.0f) {              // h15b: the width clamped in place in r.z, no local for it (60 -> 38)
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

// ---- mvploop92: 0x186030 (the type-4 hit slot: a crashed car scraping: sparks, smoke, dust, glass) ----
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
// The surface byte of the car record (+0x190) as an 8-bit bitfield: the game loads it xor edx/mov dl and adds
// `and edx,0xff` (esc557; SCarBody::m_190 is a plain unsigned char in the shared header).
struct SFxCarSurfaceByte
{
    char           pad000[0x190];
    unsigned short kind : 8;            // +0x190
};
// h1b: one random number in [0, 1) from an object's own generator, written out at the use. A macro, not an inline taking
// a CRandom *: through a pointer local or parameter VC forwards the two words between steps, while the game reloads
// both (0x186030 394 -> 286, 0x185360 604 -> 483, 0x184BE0 302 -> 216).
#define FX_RAND(fx) ((float)(fx)->rng.Int() * g_breakerRandScale)

// (SFxSurface / FxSurface / FxDot3: above, with FxCar186030.)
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
struct SFxCarEffRacer { char pad00[0x18FA]; char m_18fa; char pad18fb[0x27D0 - 0x18FB]; int m_27d0; };
// h3b: the car-against-world jolt, one helper per tuning set (see FxHitRumbleB / FxHitRumbleA).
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

// FUNCTION: 0x00185360 FxCarEffects185360
// MATCH h3b (469 -> 0): the callees' pointer pins removed (SpawnSparksAlongLine, FxGlassSpray183140, FxBurst1834E0:
// all slots right, 469 -> 117); `size = a * 0.25f; size += 0.75f;` in two statements where the game keeps the x87 add
// apart; the jolt tails as in 0x184590. Notes from before the match (superseded): (h2b 483 -> 469: the FxJoltLarge form of 0x183EF0. h1b 604 -> 483: FX_RAND (`tf->rng.Int()` written out) for every inlined step, no CRandom * local (smoke arm alone 493, `FxRand(&tf->rng)` 514); left: stack slots (192 rows). w51f 672 -> 604 (the smoke arm's five generator steps through FxRandLoc (`int av = r->a; r->a = (av << 16) + ((av >> 16) + r->b); r->b += r->a;`, the w51a hi + b first form): plain FxRand (CRandom::Int) forwarded EAX/ECX between the steps while the game reloads both words per step; with both words in locals and `r->b = bv + r->a` 643; all in memory (`r->a = (r->a << 16) + ((r->a >> 16) + r->b)`) 698; the first step stays plain FxRand; left: the game's steps keep `add eax,ecx; store b; reload a; test` (ours `add ecx,eax; test eax`) and read the next fild after the b store); w39c 696 -> 672 (skeleton diff 96 -> 84): `float speed = vel.Length();` BEFORE `bool flag = ..partsLocked` (the game reads the flag byte early but stores it after the sqrt: the prologue, the first generator step and the surface/count block are now equal up to slot offsets); tried, no gain: the step as references / members / `v = (float)(unsigned)a` before `b += a` (the game's `add eax,ecx; mov [esi+4],eax; mov eax,[esi]; test` order is reproduced by plain FxRand for the FIRST step only; the four steps of the smoke arm schedule differently: 691..766, reverted), `FxRandAt(fx->rng)` (reads b through ebx: 766), JoltLarge's `level` pointer declared inside the if (696, same); left: the two FxJolt expansions: the game keeps `lea ecx,[eax*4+0x4aed78]` after the compare and does NOT tail-merge the two identical clamped tails (ours: no lea, `jmp` into the first copy, 744 vs 760 insns; the same untail-merged copies are noted in 0x184590); frame 0xa8 vs 0xb8 and the slot order below; w29a 661 -> 645: the car's surface byte is read through SFxCarSurfaceByte (esc557's bitfield: the game's `xor edx,edx; mov dl,[car+0x190]; .. and edx,0xff`, as in 0x186030); w29a slot table (tools/slotrefs.py): the game interleaves scalars with the aggregates (U, surf, h, share, count, share, Q2, t, pts, A, vel bottom to top) while ours puts surf/h/count/t above A/U/vel as spill slots; stmtsweep 0x185360 found no gain; esc546 rewrite from the disassembly, 1496 -> 662: CVec4 copies through operator= (movaps), vel.Length()/Dot()/MinF/ClampF as the game expands them, the skid block's locals in their own scope (frame 0xd4 -> 0xb4), V0.z written before each MinF; car arrives in EBX (conv SAME, caller 0x1839E0 160 -> 111) once the rumble block reads car->racer FIRST: read after the dots, racer reused car's EBX (`mov ebx,[ebx+0x13f4]`) and LTCG then passed car in EAX; SpawnSparksAlongLine's a/b are bools (raw dword pushes); left: frame 0xb8 vs 0xa8 and the slot layout (game shares 0x40 between off/upY/Q1/N/W and 0x60 between P/V0/V1), the redundant `count = 0` store for t <= 700 (tried: ternary 750, else count = 0 772), the smoke arm's generator steps (game reloads [esi]/[esi+4] per step), surf as xor/mov dl/and 0xff via EDX (esc456: regalloc), the JoltLarge `lea ecx` level pointer; best score 662; w5c: slot order does not follow declaration order, scope, local names (U/A/pts renames) or the vel declaration form: ~25 variants all 662; `CVec4 vel = VelocityAt(&A)` makes the frame 0xa8 (= game, the return temp disappears; the game keeps the temp and vel in ONE slot with a movaps copy through eax) but scores 668; game slots bottom to top (G = esp0-relative): 4 asm float temps 0..0xc, sv 0x10, flag 0x14, U 0x18, surf 0x30, h 0x34, share-slot 0x38 (Length temp/off/upY/Q1/N/W), count 0x54, share-slot 0x58 (P/V0/V1), Q2 0x68, t 0x7c, pts 0x80, A 0x88, vel 0x98; ours: temps 0xc, pts 0x1c, sv 0x24, share 0x28/0x38/0x48, flag 0x64, A 0x68, U 0x78, vel 0x88, surf 0x98, h 0x9c, count 0xa0, t 0xa4; harness conv line: callee 0x183140 game regs[eax ecx] vs ours [ecx edx])
// car=EBX, fx and the player flag on the stack, ret 8 (kinds 0/1: false, kind 2: true). A racer's
// per-frame effects: the skid trail (scrape manager), surface smoke/dust along the car's path
// (SpawnSparksAlongLine kinds 2/3/4/surface), the glass spray when sliding hard, 0x187E40, the
// scrape-spark burst by car+0x194, the car audio step and (player) the side-jolt pad rumble.
void __stdcall FxCarEffects185360(CCueCar *carArg, CB3EffectsManager *fx, bool player)
{
    static float g_fxSkidStep = 1.0f;           // 0x0041A528 (.data): max distance between skid points
    static float g_fxRumbleRoll = 20.0f;        // 0x0041A524
    SCarBody *car = (SCarBody *)carArg;
    char *f = (char *)fx;
    SFxTrailFx *tf = (SFxTrailFx *)fx;
    CVec4 A;
    CVec4 U;
    A = car->m_160;
    U = car->m_170;
    float t = car->m_194;
    float h = A.y - car->def->m.row[3].y + car->damage->heat;
    const SFxSurface *surf = FxSurface(((SFxCarSurfaceByte *)car)->kind);
    CVec4 vel;
    vel = ((const CPlayerCar *)car)->VelocityAt(&A);
    float speed = vel.Length();
    bool flag = *(const bool *)&car->partsLocked;
    int count = 0;
    if (surf->sparks && ((SFxCarEffRacer *)car->racer)->m_18fa) {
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
            // esc486: the player and dust arms call CRandom::Float 0x48760 (0x18566E.., 0x185A17..); the
            // smoke arm between them expands the step (0x185813..).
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
    if (((SFxCarEffRacer *)car->racer)->m_18fa) {
        CVec4 V1;
        V1 = car->vel;
        CVec4 N = -U;
        if (0.707f > vel.Dot(N) && t > krSparkHotTime) {      // literal here and twice below: the value's address is the pool's (q24x)
            CVec4 W = V1 * 0.75f;
            FxGlassSpray183140(&W, 3, fx, &A, W, &V1, U, 200.0f, h);
        }
    }
    ((SFxHitCar *)car)->Func_187E40((int)fx, &g_fxBodySpeeds);   // push 0x60E010 (was the raw address)
    if (count)
        FxBurst1834E0(fx, &A, &vel, &U, (float)count, h, &pts, flag, &vel);
#ifndef ESC546_X1
    ((CTrackCar *)car)->Func_14D0F0(&g_trackAudio, t);
#endif
    if (!player)
        return;
    if (car->vel.w * 2.2369363f > 20.0f) {
        SFxCarEffRacer *racer = (SFxCarEffRacer *)car->racer;
        // The side dot (up . the matrix's right row) and its clamp are computed and never used (0x185CF5..0x185DF3).
        float side = car->m_170.Dot(*(const CVec4 *)car->matrix);
        float k = MinF(fabsf(car->vel.Dot(car->m_170)) / g_fxRumbleRoll, 1.0f);
        k = ClampF(k * k, 0.0f, 1.0f);
        side = ClampF(-side, -1.0f, 1.0f);
        // CInput::Jolt once per tuning set (esc193: two expansions in the game, 0x185E13 and 0x185F1A).
        if (racer->m_18fa)
            FxCarWorldRumbleCrashing(k, racer->m_27d0);
        else
            FxCarWorldRumble(k, racer->m_27d0);
    }
}
static inline float FxDot3(const CVec4 &a, const CVec4 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
// One generator step as the effects inline it: a float in [0, 1).
static __forceinline float FxRand(CRandom *r) { return (float)(unsigned)r->Int() * g_breakerRandScale; }
// The same step with the rotate and the add in one expression: VC then re-reads `a` from memory for the sign test
// and converts it before `b` is stored, as in the later steps of 0x186030 (h4b). In a longer function FX_RAND gives
// that code by itself: VC stops forwarding stored values once the function has too many expressions.
static __forceinline float FxRandAt(CRandom &rng)
{
    rng.a = (rng.a << 16) + (rng.a >> 16) + rng.b;
    rng.b += rng.a;
    return (float)(unsigned)rng.a * g_breakerRandScale;
}

// FUNCTION: 0x00186030 ?FxCar186030@@YGXPAUCB3EffectsManager@@PAUCCueCar@@@Z
// m22p: MATCH in the harness with g_breakerRandScale not escaped; a link that still escapes it gives 6 (config/data_noescape.csv row needed).
// h4b 22 -> MATCH: FxRandAt with the one-expression step (6), then 0x44EF0 as `CScrapeMgr::AddPoint(CScrapeEmitter *, ..)`
// (the `lea edx,[fx+0x5b9b0]` / `add edi,0x11b0` order at the scrape point). Older: (h3b 286 -> 22: SpawnSparksAlongLine's and this function's CONV_STACK pins removed (286 -> 146, the slots); `scaled` a CVec4 of its own for the spray (frame 0xa8 -> 0x98: 84 -> 42); r / size / size3 in two statements (`x *= ..; x += 0.75f`); the random number in a local before the arithmetic for the smoke arm's x, z and both sizes (42 -> 22). Left, scheduling only: `lea edx,[fx+0x5b9b0]` before instead of after `add edi,0x11b0` at the scrape point, and `fild [fx+0x64558]` after instead of before the `b` store in the two size steps (+0x5E2, +0x6B9). Tried: 9 FxRandAt bodies (22-55), FX_RAND at any of those five steps (42-122), manager / emitter locals, mgr through fx / fxArg / int, p by Vec4Add, += or as a temporary, size2 split (all 22); permuter 330 s nothing. The slot notes below are superseded. h1b 394 -> 286: FX_RAND (`fx->rng.Int()` written out) for the FxRand(rng) sites; FxRandAt kept after the first SpawnSparksAlongLine call (FX_RAND everywhere 358, `FxRand(&fx->rng)` 316); left: stack slots (113 rows). w51a 476 -> 394 (500 -> 495 insns of 492): FxRandAt reads BOTH generator words into locals first (`int av = a, bv = b; a = (av << 16) + ((av >> 16) + bv); b = bv + a;`): the game reloads a and b from memory at every step and adds hi + b before the shifted word, where the reference form (a and b read where used) forwarded EAX/ECX between the steps; steps 2+ of the smoke arm now match row for row. Only `av` local: 476; `b += a`: 488; `volatile` words: 480; hi/b/shl reassociation spellings of the old form (three statements, `b + hi + shl`): identical code; the first step after the SpawnSparksAlongLine call as FxRandAt: 398 (game's first step has `add ecx,eax` before the stores and the test before them; steps 2+ use the matched shape); `V = car->vel * 0.75f` for `V0 * 0.75f`: no change (the game keeps car->vel in XMM2 across the `-U` build, ours XMM0 + a reload from V0's slot); V before h/surf: 426. Left: frame 0x98 vs 0xa8 and the slot ORDER (game puts A at the top 0x88..0x98 with U/Q1 below, ours A at 0x38: same reference counts, last use 471 vs 474), the early hoist of def/damage/vel loads above the first store, the -U temporary slot. Older: w18b 486 -> 461: the car's surface byte +0x190 read through `struct { char pad[0x190]; unsigned short kind : 8; }` (esc557's bitfield) gives the game's `xor edx,edx; mov dl,[car+0x190]; .. and edx,0xff` exactly (SCarBody::m_190 in cardamage.h is a plain unsigned char: merge item); left: frame 0x98 vs 0xa8 (the `-U` temporary of V.Dot(-U) sits in its own slot 0xa0, the game puts it in Q1's slot 0x70, Q1 reused as the temp 486 -> 537; the game's Q1 has 3 pointer uses + the temp), slot order, and the rng steps: the game reloads BOTH generator words from memory at every step (`mov eax,[fx+0x64558]; mov ecx,[fx+0x6455c]` after each fild), ours keeps the stored `a` in EAX after the first FxRandAt; esc248: decompdecomp's body, 803 -> 486 (in ddc's own build 395, where the fx offsets are D_ symbols); esc446: `*(signed char *)..+0x190 & 0xFF` still movzx (486); the conv verdict's FxGlassSpray183140 DIFF is that callee's own body convention)
// fx=EBX, car on the stack, ret 4. A car sliding on its roof/side: a scrape point on the ground
// (when fast and upright), the spark / smoke / dust streaks along the movement (kinds 0, then 4 or 3),
// the glass spray when it is hit from above hard (car+0x194 > 3500), then the body sparks and the cue sound.
void __stdcall FxCar186030(CB3EffectsManager *fxArg, CCueCar *carArg)
{
    SCarBody *car = (SCarBody *)carArg;
    char *f = (char *)fxArg;
    SFxTrailFx *fx = (SFxTrailFx *)fxArg;
    // esc248: decompdecomp's body (locals declared up front, V/V0/Q2 reused as the game reuses their slots;
    // the smoke amount is MinF(1, m * 2 + smoke), not m2 * 2).
    CVec4 A;
    CVec4 V;
    SFxPoints pts;
    float h;
    CVec4 V0;
    float t;
    CVec4 Q2;
    CVec4 U;
    A = car->m_160;
    U = car->m_170;
    t = car->m_194;
    h = A.y - car->def->m.row[3].y + car->damage->heat;
    const SFxSurface *surf = FxSurface(((SFxCarSurfaceByte *)car)->kind);
    V = car->vel * *(float *)(f + 0x6457C);
    float k = *(float *)((char *)car + 0xBC) * *(float *)(f + 0x6457C);
    FxPoints180650((const float *)((char *)car->def + 0x5C), &pts);
    float r = FX_RAND(fx) * 0.25f;
    r += 0.125f;
    Q2.x = r;                           // m22p: Q2 before V0 (0; V0 first 6) with g_breakerRandScale not escaped; escaped it is the reverse
    Q2.z = r;                           // o5x: y last: 0 at all 64 symbol pads (6 at 8 of them with x, y, z)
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
        FxGlassSpray183140(&scaled, 3, fxArg, &A, scaled, &V0, U, 150.0f, h);
    }
    ((SFxHitCar *)car)->Func_187E40((int)fxArg, &g_fxLowSparkSpeeds);
    g_trackAudio.Func_14D2C0((CCarEntity *)car);
}

// ---- p407_phys: 0x1868A0 (scrape sparks under an upright car, then the hit sound) ----
struct SFxHitPose { CVec4 pos; CVec4 up; char pad20[0x40]; };   // the 0x60 bytes at car+0x160 (m_160/m_170 are its first two rows)
typedef char CheckSize_SFxHitPose[sizeof(SFxHitPose) == 0x60 ? 1 : -1];


// FUNCTION: 0x001868a0 ?FxHitSparks1868A0@@YGXPAUCB3EffectsManager@@PAUSCarBody@@@Z (MATCH, h10b 12 -> 0: the half range `halfScale` is a named local, `v += halfScale`; that moves the push of &at and the EDX load at the AddPoint call. Older: h4b 138 -> 12 with 0x44EF0 as a CScrapeMgr member: the offset and the point are two vectors (slots), the Func_187E40 call written in both arms (tail-merged). Left with the merge item: around the AddPoint call the game pushes &at after `fst [off.x]` and loads EDX after the addps, ours does both earlier; ~35 forms of the offset, the sum, the factor and named mgr / emitter locals do not move it. h3b 143 -> 138 (callee pins removed); AddPoint wrapper / direct call, a velocity local, heat inline: no gain (138-145). The permuter reaches 87 only with junk (a copied generator, dead vector copies), not applied; its hint is that `car` wants a second pointer from `pos` on. h2b 170 -> 143: the scrape point's offset is its own vector (v, 0, v): the old draft reused `vertical` with y = 1 and laid the points a unit too high. Left: car in EDX here (game EDI), slots of pos / up / vel2. Older: w49ah 178 -> 170 (insns 194 -> 196 = game): `float v = r * K; v += K * 0.5f;` in two statements: the one-line `r * K + K * 0.5f` was FACTORED by VC into (r + 0.5) * K (`fadd 0.5; fmul K`), the game reads K twice (`fmul [K]; fld [K]; fmul [0.5]; faddp`); left: slot positions (game p at +0x3c/+0x44 above the 0x20 temp, ours at +0x1c/+0x24), the game keeps the car in EDX (ours EAX, then EDI reloaded after VelocityAt), `xorps xmm2` zero shared with a second store of 0 to vertical.x before `fst` (the game writes x = 0 again before x = v: a dead store ours lacks), the Length temp slot 0x30 vs 0x40, declaration order of p/pose/vertical (pose first 188, vertical first 170); older: frame now 0xb8 like the game (esc47: p/pose/vertical in their own block, so their slots are packed with the later locals); stack slot order and the interleaving of the rng/x87 chain with the vector adds differ; body, calls and call set-ups (FxGlassSpray x2, FxSpawnSteam, Func_187E40) are as the game; tried: CVec4 copy by assignment vs construction, reusing the vertical vector as the offset (the game does: x = z = r*s + s*0.5, y = 1))
// Scrape sparks: while the car sits roughly upright (its up row within 30 degrees of vertical) a scrape
// point is laid at the car's position, nudged by a random offset; then, depending on the car's contact
// state, the hit spray and steam are spawned when the car is hit hard from above.
void __stdcall FxHitSparks1868A0(CB3EffectsManager *fxArg, SCarBody *car)
{
    SFxTrailFx *fx = (SFxTrailFx *)fxArg;
    {
    CVec4 p;
    p = car->matrix->row[3];
    SFxHitPose pose = *(const SFxHitPose *)&car->m_160;
    p.y = pose.pos.y;
    CVec4 vertical;
    vertical.x = 0.0f; vertical.y = 1.0f; vertical.z = 0.0f;
    if (vertical.Dot(pose.up) > krSparkUpright) {
        float r = (float)fx->rng.Int() * g_breakerRandScale;
        static float g_fxScrapeSparkScale = 0.15f;      // 0x0041A520 (.data)
        float v = r * g_fxScrapeSparkScale;
        float halfScale = g_fxScrapeSparkScale * 0.5f;
        v += halfScale;
        // h2b: the offset is a vector of its own with y = 0 (the game's `movss [y],xmm2` at +0xF9), and the sum
        // goes over it; the draft reused `vertical` and laid the scrape points 1 unit too high.
        CVec4 off;
        off.x = v; off.y = 0.0f; off.z = v;
        CVec4 at = Vec4Add(p, off);
        FxScrapeAddPoint((CScrapeEmitter *)((char *)car + 0x290), (CScrapeMgr *)((char *)fx + 0x5B9B0), at, pose.up, 0, 0);
    }
    }   // p, pose and vertical end here: the game packs their slots with the later locals (frame 0xb8, esc47)
    CVec4 pos;
    pos = car->m_160;
    CVec4 up;
    up = car->m_170;
    float heat = car->m_194;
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
            FxGlassSpray183140(&scaled, 3, fxArg, &pos, scaled, &vel2, up, 75.0f, 0.0f);
            FxGlassSpray183140(&scaled, 1, fxArg, &pos, scaled, 0, up, 75.0f, 0.0f);
            FxSpawnSteam(2, fxArg, &pos, &scaled, &scaled, 8.0f, &pts, 1.0f, 0, false, false);
            ((SFxHitCar *)car)->Func_187E40((int)fxArg, &g_fxLowSparkSpeeds);
        }
        return;
    }
    ((SFxHitCar *)car)->Func_187E40((int)fxArg, &g_fxLowSparkSpeeds);
}

// esc593: HitSound's aligned frame (its CVec4 pos, the game's own `and esp,-16`) carried the aligned context
// into Func_14E510 and took FindSound 0x1C9E50's EBX id away in the whole program (keep-ddmin culprit on the
// audio_015 path, esc591). Called through this call-free-context forceinline wrapper (esc500/esc575: wrap the
// call when the holder's aligned object is the game's own) the path keeps EBX.
static __forceinline void HitSoundPlay(int type, const CVec4 *pos, float f)
{
    g_trackAudio.Func_14E510(type, pos, 1, f);
}

// FUNCTION: 0x00186bb0
// Plays the hit sound for a car at its anchor, and for types 3 and 5..6 also runs the second effect.
void SFxHitCar::HitSound(CB3EffectsManager *fx, int type)
{
    CVec4 pos = m_vecs->v30;
    HitSoundPlay(type, &pos, m_194);
    if (type == 3 || (type > 4 && type <= 6))
        Func_187E40((int)fx, &g_fxLowSparkSpeeds);
}

#ifdef B3_MVP
// CVec4::Length as a function: src/camera/C_vt_003AA0C4.cpp still calls it by this name, and only the play build
// links it (h3b: this file no longer uses it).
float Vec4LengthPlain(const CVec4 &v) { return v.Length(); }
#endif

// FUNCTION: 0x00186c20 FxTrailSparks (h3b 11 -> MATCH: SpawnSparksAlongLine's CONV_STACK pins let uv and the frame time
// escape here; without them the plain `vel * dt` and `scaled.Length()` match and the w57a frame-time temporary is gone.
// Notes from before: w57a 13 -> 11 (the harness scored this annotation as `Vec4LengthPlain` = 248 while that declaration sat between the annotation and the function: helpers go above the FUNCTION line, annbind.py): the instruction stream is the game's (76 insns, only stack-slot rows); the frame time is an 8-byte expression temporary (`ScaleBy(vel, SFxFrameTime(fx))`, ctor-built, one movss store like the game's `t`), uv a named local; left: the game keeps the frame-time temporary and uv in ONE slot at [esp+4] below k ([esp+0xc]), ours puts the temporary on oldPos's first dword ([esp+0x10]) and uv at [esp+0x28] (frame 0x5C vs 0x4C); tried w57a: uv as a ctor temporary in the call's argument list (`SFxPointsOf(src)` + a const-ref call wrapper, the game evaluates FxPoints180650 inside the argument list right to left: 19, the by-value helper return copies it 49), the frame time as a `const float &` temporary of a forceinline ScaleBy (19, same slots), a plain `vel * dt` (19); older: the game keeps oldPos as dword copies at esp+0x10 (from [ecx], ecx = m_vecs+0x30) and dt as a stored local it reloads via lea; ours uses movaps copies and a different slot layout (frame 0x5C vs 0x4C); tried: dt before/after k, vel by assignment vs copy, _mm_set1_ps(dt), oldPos first, newPos copy-ctor, length before uv, inline_depth(0) with intrinsics; suspect: the scalar dword copy of the CVec4 from m_vecs and the dt address-taken local; best score 62; esc369: `vel * dt` (CVec4::operator*, its `t` local is the stored dt) + Vec4LengthPlain (0x13C10 twin) instead of inline_depth(0) 62 -> 59, same as dt in its own block; left: the game's dt slot is shared with uv (both [esp+4], frame 0x4C), ours keeps them apart (frame 0x5C) - tried dt block + uv block siblings, a static inline scale helper with an address-taken param: no sharing; best score 59; esc617 59 -> 55: dt and uv in one union (frame 0x4C as the game); left: the union sits at +8 and the spilled k at +4 (game: dt/uv +4, k +0xC) and k's spill store is scheduled early; tried: union declared first/after vel/outer scope/late, k computed after dt or late (67-69), k a struct member beside the union (slots right, 62: k no longer in a register), float[2] buffer and a double member (55), operator* with u.dt (65), a `float s` param-address helper (59))
// While the car's trail timer (0 .. 1.5 s) is running, spawns a spark line from last frame's
// position along the car's velocity; the effect fades with the remaining time.
void FxTrailSparks(CB3EffectsManager *fx, SFxTrailCar *car)
{
    if (car->m_2b4 <= 0.0f || car->m_2b4 >= krSmokeLifetime)
        return;
    {
        float k = 1.0f - car->m_2b4 * 0.6666667f;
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

// FUNCTION: 0x00186d50 (NONMATCHING esc565: vel read first into an `__m128` temp (with or without a `const CVec4 &` / pointer to def->pos) 6, so the load order does not follow the source; CVec4 value copies 109; 600 s permuter 6; only the order of the two movaps loads: the game loads car->vel (xmm1) before def->pos (xmm0), we load pos first; everything else (convention, frame, constants, loop, call) matches; tried: pos/vel statement order, scaled temp, constant folding split, dt re-read, vel-first copy (worse, 13 lines), operator-= on a newPos copy, raw _mm_sub_ps/_mm_mul_ps, Vec4Sub on car fields directly (worse); sv67_04: _mm_sub_ps with inline vel*dt, newPos=vel*dt then sub, .v copies, both decls first (all same 6), def-pointer local / vel-first assignment / car->vel*dt (worse); suspect: scheduler tie between two independent movaps, maybe a different helper shape for pos - vel*dt; esc322: the game fills the def-pointer load's latency with the vel load (load-fill, address use); vel statement first (with or without a `const CVec4 &` to def->pos) loads vel before the def pointer (26), `_mm_load_ps` both (12), `const CVec4 &` to car->vel / to def->pos in place, a `float &` to fx's dt: all 6; class: load-fill tie (esc281), best score 6)
// f3a (8 forms, none kept): a `SFxFlashDef *def` / `const CVec4 *src` local with the vel copy between it and the
// pos copy 26 (the def load is forwarded to its use, vel then loads before it), vel copied after newPos 23, dt read
// in the product 27, pos and vel through `__m128` locals in the game's store order 6, newPos reused for the scaled
// velocity 6.
// While a crash is under 5 s old, leaves a spark trail along the car's path over the last frame
// for each of three spark kinds; the trail fades out between 2.5 s and 5 s.
void __stdcall FxCrashSparks(SFxFlashCar *car, CB3EffectsManager *fx, const CVec2 *uv)
{
    float t = *(float *)((char *)fx + 0x64578) - car->dmg->m_100c;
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

// (SFxBurstReq / SFxBurstRec: physics/corona.h.)
// The particle set of one kind (0x39E10 + kind * 0xF0 in the effects object): a ring of four lists of
// segment blocks (a header of four times, then four 0x20-byte segments).
struct SFxBurstList { char *base; int count; int next; int pad0C; float lastTime; };
struct SFxBurstSet { SFxBurstList lists[4]; int head; char pad54[0xF0 - 0x54]; };

// FUNCTION: 0x00186e70 ?FxBurst186E70@@YGXPAUCB3EffectsManager@@PAUSFxBurstReq@@@Z
// h1b MATCH (106 -> 0): the velocity is a {base, scale} range (its dead base is the extra 16-byte slot), each box
// has its own hi/lo pair, rng is taken right before set, the ring slot is an `index` local (its own register: the
// game copies EDX to EBX for the point pointer) and the point is written as two CVec4s.
// History (up to 106): (esc544 113 -> 106: the segment's velocity stored in index order seg[4..7] (the game stores v.z before the second v.y); left: frame 0xd4 vs 0xe4 (game keeps extra at the top slot 0xe0; an __m128 extra changed nothing), list->count loaded into EBX with set spilled; esc438 331 -> 153: the dead speed clamp of FxBurst182CB0 written out (LengthSq/Sqrt, result unused: the game keeps Sqrt's address-taken store) 291; vel loaded with `.v` before the switch 225; full/base through CVec4::operator*(float) (address-taken splat) 179; vb = Vec4Add(base, extra * r) 156; CONV_EXPOSE(vb) 153. Left: the game keeps pos/base/extra in memory across RandPointInRange (frame 0xe4, ours 0x94; rangeA 0x90, rangeB 0x70, extra 0xe0); tried: CONV_EXPOSE of base 175 / pos 175 / extra 156 / extra+pos 162 / all three 179, hi/lo in their own block (no change); older attempts in build/attempts/0x186e70)
void __stdcall FxBurst186E70(CB3EffectsManager *fx, SFxBurstReq *req)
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
    // The speed clamp of FxBurst182CB0, its result unused (the game keeps Sqrt's address-taken temporary).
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

// FUNCTION: 0x001871e0 Func_1871E0
// MATCH h6b (539 -> 0): the colour spans are SFxRandRange structs set by FxSetRange(lo, hi) (hi computed first), the
// exhausts an indexed array whose byte count runs down beside the index, the bones car->bones[b].row[k] at every use,
// and the point / direction copies unnamed arguments, `TransformPoint(R, CVec4(list[i].pos.v))` (a named local 202, as
// argument 22). TransformPoint / TransformDirection are hand-asm inlines, so the slots of their named arguments follow
// identifiers and declaration forms (esc670): `CVec4 Pw; Pw = ..` 22 -> 0.
// this=ECX, car on the stack, ret 4 (only caller 0x17F75E). Below an intensity of 0.01 nothing.
// Otherwise, for each exhaust of the car's model (model+0x1684, count model+0x16B4, 0x30 each: point,
// direction, two bone weights at +0x24/+0x28 and bone indices +0x2C/+0x2D), the point and direction are
// skinned by the two bone matrices at car+0x590 (rest weight on the identity) and placed with the
// car's matrix (car+0x10); three glow sprites go into glow pool [flame type] along the exhaust
// direction (0.08/0.14/0.18) with colours flame*0.5..1, 0.28..0.56, 0.14..0.28 picked by a generator
// seeded from fx+0x64550 (local copy; the fx state is not advanced).
void CB3EffectsManager::Func_1871E0(SFxCar *carArg)
{
    const SFxExhaustCar *car = (const SFxExhaustCar *)carArg;
    CBoostFlame fl;
    ((const CBoostBar *)car->boostBar)->GetFlame(&fl, car->m_1901);   // esc459: the byte pushed as is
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
    CMatrix M;                          // esc450: four movaps row copies (the aggregate copy was rep movsd)
    M.row[0].v = car->m.row[0].v;
    M.row[1].v = car->m.row[1].v;
    M.row[2].v = car->m.row[2].v;
    M.row[3].v = car->m.row[3].v;
    CMatrix Id;                         // esc459: the identity built from g_vecX/Y/Z/g_vecOrigin, four row copies to the stack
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
        CVec4 Pw;                                   // declared, then assigned: this orders the slots of Pl / Dl and M / R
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
struct __declspec(align(16)) SFxGlowVel { float x, y, z, w; };
static SFxGlowVel s_glowVelA = { 1.5f, 1.5f, 1.5f, 0.0f };      // 0x4161A0
static SFxGlowVel s_glowVelB = { 1.0f, 1.0f, 1.0f, 0.0f };      // 0x4161B0
static SFxGlowVel s_glowVelC = { 1.4f, 0.0f, 0.0f, 0.0f };      // 0x4161C0
static SFxGlowVel s_glowVelD = { 1.1f, 0.0f, 0.0f, 0.0f };      // 0x4161D0
static SFxGlowVel s_glowVelE = { 1.0f, 0.9f, 0.0f, 0.0f };      // 0x4161E0
static SFxGlowVel s_glowVelF = { 0.9f, 0.9f, 0.9f, 0.0f };      // 0x4161F0

// FUNCTION: 0x00187c70 FxSub187C70 (the bit-7 test is `& 0x80` (game: test al,al / jns), not a (signed char) < 0 (jge))
// Glow streaks around the car (p = its matrix + glow-point definition): the streak size grows with
// the distance from the effects anchor (the anchor is taken to the car's local space), and each
// flag bit at +0x58 selects a slot, velocity and size scale. b picks the two-sided variant for slots 5 and 6.
#pragma inline_depth(0)             // the game calls TransformPoint (0x13CA0) out of line
void FxSub187C70(CB3EffectsManager *fx, void *p, unsigned char b)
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

// h8b: the negation in an else arm of 0x187E40, expanded in the game; the plain `-dir` is a call to CVec4::operator- in
// the whole-program link (180 there and at -inlT54, 40 with this).
static __forceinline CVec4 FxNegate(const CVec4 &v)
{
    return -v;
}
// The distances of a point from the box's six planes (fx+0x644D0). h8b: a __forceinline of its own: written out in
// 0x187E40 the whole-program link (and the harness at the game's -inlT56) calls CVec4::Dot six times, 356 there and
// 444 in the link; plane 1 comes before plane 0, as in the game (0x188009). A loop is not unrolled the same way.
static __forceinline void FxPlaneDots(float *d, const CVec4 &p, const CVec4 *planes)
{
    d[1] = p.Dot(planes[1]);
    d[0] = p.Dot(planes[0]);
    d[2] = p.Dot(planes[2]);
    d[3] = p.Dot(planes[3]);
    d[4] = p.Dot(planes[4]);
    d[5] = p.Dot(planes[5]);
}

// esc496: the game CALLS TransformPoint 0x13CA0 (x3) and TransformDirection 0x31330 here. matrix.h's inline asm
// bodies, expanded, write ESI/EDI (`mov esi, m; mov edi, p`), so no value can live in ESI/EDI across them: `this`
// was homed in EBX, and an EBX-homed param is never a register param on an aligned call edge (esc456), so the
// table took EAX and `this` went to the stack (HitSound 0x186BB0 lost its MATCH). Called out of line through
// these depth-0 wrappers (esc444's form), `this` arrives in EAX -> EDI as in the game (mini case
// build/agent_esc496/mv6.cpp: HitSound MATCH, 1007 -> 878).
// esc496: built everywhere now (was `#if defined(B3_MVP) || defined(B3_FINAL_DRAFTS)`, esc64/p565); TU build: 877
// (drafts build 1006 before), HitSound 0x186BB0 MATCH, 0x1868A0 unchanged (195), conv SAME (this=EAX -> EDI).
// h6b: the wrappers are gone: the plain inlines are called out of line here now, the convention and HitSound hold.
// f35a (160, no change; 10 variants): source order of the case 4 / case 5 arms swapped 158 (not kept: no slot moves, two rows of
// arm layout), x reads before the z read in arms 4/5 (160), `speed` reused as the amount (`speed = tbl[3]` .. `speed *= rate`,
// or `float amt = speed * rate`: 161, the amount still goes to 0xf8 and the mulss operands cross), hh declared before amt (160).
// Open, in the order worth trying: (1) the L call's result is read by its slot because FxTransformPointCall is a depth-0
// __forceinline wrapper; the game reads through EAX, as a real out-of-line TransformPoint copy gives (compare 0x126D40, which
// calls core/matrix.h TransformPoint directly and matches); (2) the game's amount is stored into 0x9c, the slot of
// CVec4::Length's address-taken `r` (speed), and hh gets a new slot 0xdc; ours gives 0x9c to hh.
// FUNCTION: 0x00187e40 (MATCH h15b 40 -> 0: `rate` multiplied inside each arm of the amount, not after the join, and `face` set between the box's two corners. Older: h8b 54 -> 40, and 444 -> 40 in the whole-program link (FxPlaneDots, FxNegate): the box is one struct, which gives the game's box slots. Left: stack slots of the amount (game 0x9c, the slot of Length's temporary) and hh (game 0xdc) and with them the frame, 16 bytes short; 8 forms of the amount x 6 of hh (helpers, out parameter, ternary, speed reused) 40-162. h6b 149 -> 54: TransformPoint / TransformDirection used directly, not through the FxTransform*Call wrappers (the wrappers' result was read from its slot instead of through EAX), B0 loaded first, `amt = rate * amt`. All 413 instructions are the game's; left are stack slots only: B0 0xb0 / B1 0xc0 crossed, amt 0x9c / hh 0xdc crossed, the frame one 16-byte slot short. Tried: a box[2] array 95, amt / hh / speed shared or renamed 54-77, case 4 written after case 5 52 (not landed). h5b 160 -> 149: Ul assigned, B1 loaded before B0, the pull towards the centre as `S1 += Vec4Sub(Pm, S1) * 0.2f` (no t1 / t2), `dir *= k`; 139 only with the six E[] stores in the order 0, 5, 3, 2, 1, 4 (~250 climber builds), not landed: no reading of the game's code asks for it; f34a 167 -> 160: `CVec4 L; L = FxTransformPointCall(inv, A);` (assigned: the game's return slot for
// the call is a temporary at 0xe0 that the D[] array then reuses, it reads the result through EAX and stores L at 0xa0 after five of the
// six dots; ours still reads the wrapper's result by its slot, `movaps xmm0,[esp+0xa8]`, because the __forceinline call wrapper's
// return value is the named temporary: `L.v = ..v` is the same 160). Tried f34a: `float x0 = B0.x` read first in arms 4/5 so that B1
// has the later last reference (no change: B0 0xc0 / B1 0xb0 stay crossed). w48e 219 -> 167 (413 of 413 insns): the face switch is six separate arms, each a full S1 then S2 store group
// (S1.x,S1.y,S1.z,S2.x,S2.y,S2.z) with the varying value in a one-use float local (`float x = B1.x;` / y / z): this gives the game's six-target
// jump table AND its shared tails (the x/y stores shared by faces 0/1 and 2/3, the z stores shared by 0..3), the shape w48c could not find
// (the first draft's direct `S1.x = S2.x = B1.x` arms had no shared tails; ternary pairs gave a compare chain). Left (167): the B0/B1
// slots (game B0 0xb0 < B1 0xc0, ours B1 < B0: the six E loads and the arm loads are the 48 stack-slot rows; slot order = reference count,
// ties by last use: writing case 5's S2 group before S1 swaps them (34 slot rows) but loses the shared tail, 180), the t1/t2 sub order
// (`t1.v = (t1*0.2f).v; t2..` before the adds: 178, worse), frame 0x144 vs 0x134, vel/temp/Pm slot order. Older: w48c 876 -> 219 (413 of the game's 413 insns; fx in EBX, face loop rolled, jump table, as the game): the cause of the whole "fx in EBX / loop unrolled" problem below was `fabsf`: the game uses core/maths.h Abs() (x87 `movss [esp+0x18]; fld; fabs; fstp; movss`) for the six E[] values and the compare loop's |D - E|; the intrinsic fabsf kept them in registers, so ours had 12 more EBX uses and an unrollable loop (876 -> 441 with Abs alone; the six `D` dots stay straight-line); then the surface byte through SFxCarSurfaceByte (xor/mov al + and 0xff, as 0x186030), surf declared before A/U/Pm (the game's prologue order, 369), S1/S2 left uninitialised (the game writes only their x/y/z in the switch arms, 315), CVec4::Dot for dir . U instead of scalar FxDot3 (222), the transformed ends written back into S1 / S2 in place (the game stores them to the same stack slots; 219), `bool flag` pushed as the byte (no setne), `int ct` with `ct > 0` (movsx/test/jle), `rate` read before the `tbl[0] >= speed` test; left (219): frame 0x144 vs 0x134 and the slot order of the vel / return temp / Pm (game vel 0x120 < temp 0x124 < Pm 0x134, ours Pm 0x124 < vel 0x130 < temp 0x134), amt/hh/speed slots (the game keeps amt in speed's 0x9c slot: renaming speed to amt moved hh into it and made the mulss operand order worse, 225), the face switch (game: six jump-table targets with shared tails `movss xmm1,[B1.x]; jmp` into common x/y then z stores; `case 0: case 1:` pairs with a ternary give a compare chain, six separate full arms give the table but no shared tails: 321 vs 315), the t1/t2 sub order (the game forms both Pm - S before either mulps); older: w43d 877 -> 876 (moved rows 351 -> 139, insns 395 -> 441 of 413): the six plane dots as straight-line statements (index 1 before 0, as the game: [ebx+0x644E0] first) and the fabs values likewise instead of a rolled loop, `rate` read before the speed ramp; the game's compare loop (face/best) stays ROLLED (face in [esp+0x5c]) where ours is fully unrolled (face in EBX); the cause is the register home: the game has fx in EBX for the whole body (every plane operand is [ebx+0x644D0+16k], `mov eax,[ebp+0xC]` loads tbl late into a scratch), ours loads tbl into EBX at entry (`mov ebx,[ebp+0xC]`) and re-homes fx in ESI after the call, so a register is free for face and VC unrolls; tried w43d: `rate` local first, six dots: the fx/tbl homes did not move; next: make fx the more-used parameter (all six plane operands and the planes[face] negate through `f` directly, not a `planes` pointer local); p565: harness-visible it differs, but then the matched caller 0x186BB0 HitSound (and the 0x1868A0/FxCar callers) lose their match: the real body is compiled with this on the stack (`push edi` after the table, no `mov eax,edi`; the game has this=EAX), also with CONV_STACK(fxArg/tblArg), CONV_STACK_ASM, and with no pin (then fx/tbl go to registers); 4 runs)
// p574 (lab build/agent_p574/c, stand-in removed): ours takes fx in EAX (copied to ESI) and `this` ([ebp+8]) on the stack;
// the CVec4 loads of car+0x160/0x170 are dword copies, not movaps, so the whole body allocates differently (game: this EAX
// copied to EDI, fx EBX, surf ESI). Tried: no named `f` local (macro for fxArg), no named `car` local (macro for this):
// no change (12/54 vs 13/54: HitSound lost). Needs the body's CVec4 copies matched first (checklist b).
// esc471: the copies are movaps now (`A.v = ...->v`): 1284 -> 1144 with /DB3_FINAL_DRAFTS, conv still fx=EAX,
// this on the stack, so HitSound 0x186BB0 still 9 (its call pushes this and passes the table in EAX: the conv
// line says SAME because it counts registers, the caller diff shows WHICH parameter is in EAX).
// esc479 (drafts build 1144 -> 1006): the speed and the six plane distances are CVec4::Length/Dot (mulps + shufps
// 0x39), not scalar FxDot3; the car matrix is re-read per TransformPoint. The EAX param is still wrong, and it is
// the TABLE, not fx: ours tbl=EAX (copied to EDI, read tbl[0..3]), this=[ebp+8] -> EBX, fx=[ebp+0xC]. With fx
// replaced by a global, `this` still stays on the stack; with the body cut after `amt`, this=ECX (VelocityAt's
// register, R3 first use). Open: what in the face/transform half pushes `this` to the stack. HitSound still 9.
// this=EAX (the car), fx and the speed table on the stack, ret 8. Body-scrape sparks: when the
// ground surface allows them (surface +0xD) and the car is faster than tbl[0], the spark rate is
// tbl[2]..tbl[3] over the speeds tbl[0]..tbl[1] (x fx+0x6457C). The car's position in its own frame
// (car+0x70) picks the box face (car+0x1D0/+0x1E0) closest to one of the six planes at fx+0x644D0;
// that face's edge, pulled 20% towards the car's centre and scaled by dot^4 of the up vector with
// the plane, is where FxBurst182CB0 lays the sparks (callers: 0x185C75, HitSound 0x186B9B/0x186C0F).
void SFxHitCar::Func_187E40(int fxArg, const void *tblArg)
{
    char *car = (char *)this;
    CVec4 A, U, Pm;                     // esc471: movaps copies (`.v =`), as the game
    const SFxSurface *surf = FxSurface(((SFxCarSurfaceByte *)car)->kind);   // w48c: xor/mov al + and 0xff (esc557)
    A.v = ((const CVec4 *)(car + 0x160))->v;
    U.v = ((const CVec4 *)(car + 0x170))->v;
#define FX_CARMAT (*(const CMatrix **)(car + 0x204))   // esc479: re-read per use, as the game (0x188416, 0x188431)
    Pm.v = FX_CARMAT->row[3].v;
    CVec4 vel;
    vel.v = ((const CPlayerCar *)car)->VelocityAt(&A).v;
    float speed = vel.Length();         // esc479: mulps/shufps 0x39 at 0x187EBC (CVec4::Length), not scalar
    bool flag = *(const bool *)(car + 0x210);   // w48c: the game pushes the byte as is (no setne)
    if (!*((const char *)surf + 0xD))
        return;
    // esc479: tbl is first read here, after the surface test (game `mov eax, [ebp+0xC]` at 0x187F11): declared at the
    // top it took the EAX param (and EDI) from `this`, which then went to the stack and cost HitSound 0x186BB0.
    char *f = (char *)fxArg;
    float rate = *(float *)(f + 0x6457C);   // w43d: the game loads it before the speed ramp (fx is EBX throughout); w48c: before the tbl test
    const float *tbl = (const float *)tblArg;
    if (tbl[0] >= speed)
        return;
    float amt;
    if (speed >= tbl[1])                // h15b: the rate multiplied in each arm (amt then takes the game's slot 0x9c)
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
    SFxBodyBox box;                     // h8b: one struct, not two vectors (the slot order: 54 -> 40)
    box.lo.v = ((const CVec4 *)(car + 0x1D0))->v;
    int face = 0;
    box.hi.v = ((const CVec4 *)(car + 0x1E0))->v;
    const CMatrix &inv = *(const CMatrix *)(car + 0x70);
    CVec4 L;
    L = TransformPoint(inv, A);         // assigned, not constructed; the inline itself, no call wrapper (h6b)
#define FX_PLANE(k) (*(const CVec4 *)(f + 0x644D0 + 16 * (k)))   // w48c: through fx at each use (a `planes` local took the uses)
    float D[6], E[6];
    FxPlaneDots(D, L, &FX_PLANE(0));
    E[1] = Abs(box.lo.x);               // w48c: the game's x87 helper (movss [esp+0x18]; fld; fabs; fstp), not the intrinsic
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
    float dn = Ul.Dot(np);              // esc479: mulps/shufps 0x39 after the xorps negate (0x1882F1)
    CVec4 S1, S2;                       // w48c: the game writes only x/y/z of each, in the arms (no copy of L first)
    switch (face) {
    // w48c: the game dispatches through a six-entry jump table whose arms share tails (`movss xmm1,[B1.x]; jmp` into
    // the common x/y stores, then the common z stores); these pairs give a compare chain (315), six separate arms give
    // the table but no shared tails (321)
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
    // w48c: the game transforms the two edge ends in place (the returned point is copied back into S1 / S2's own
    // slots at 0x20 / 0x30, and the pulled-in ends are stored there again before the dot test)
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
    if (dir.Dot(U) > 0.0f) {            // w48c: CVec4::Dot (mulps + shufps 0x39 at 0x1884DE), not the scalar FxDot3
        start = S1;
    } else {
        start = S2;
        dir = FxNegate(dir);
    }
    if (car[0x215] == 1)
        start = FxPlacePos((SFxPlaceCar *)car, &start);
    FxBurst182CB0(&vel, (CB3EffectsManager *)f, &start, &dir, amt, hh, flag);
}

// FUNCTION: 0x00188600 FxSub188600
// esc219: MATCH once the register params vel2/tbl are declared after the stack params p/vel1 (with
// vel2 first among them the stack vel1 load takes EDX and vel2 ECX, as in the game).
// Maps the faster of the two contact speeds through the table (below tbl[0] nothing, above tbl[1]
// the maximum, linear in between), scales by the frame time and the factor, and spawns the effect.
void __stdcall FxSub188600(void *arg, const CVec4 *p, const CVec4 *vel1, CVec4 *vel2, const char *tbl, float h, float f, bool flag)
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

// ---- mvploop92: 0x18AB50 (a burst of flame/smoke streak segments at a damage point) ----
extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00

// h1b MATCH (213 -> 0): the tail is CStreak::AddSegment inlined with force = true (its colour copy `c` is the slot at
// +0x50); the three factors are copied to locals before the products (_mm_load1_ps of each); u assigned, not
// initialised; loD.w = epoch before hiB/loB (their slots no longer overlap); rng and streak set before rangeD.
// History: esc557: 225 -> 213: g_fxEpoch read into a local first (the game loads 0x60DF78 at +0x48 and keeps it in XMM2
// until loD.w; read where used it comes after t.lifeSpan); loD before hiD 233. Left: stack packing (game hiB at
// 0x50 and loD at 0x30, ours both at 0x20; frame).
// FUNCTION: 0x0018ab50?Func18AB50@SFxFireSys@@QAEXPBUCVec4@@00@Z
// Notes from before the match: (score 213 (w57a, no change: the three products as separate named statements `sd = d * outScale; su = ..; sv = ..` then the nested Vec4Add 218; the game stores its three operator* float temps first (outScale [0x64], w.x [0x68], w.y [0x6c]) and multiplies right to left with the vector loads late, ours loads d/up/vel early and interleaves store+mul per operand; the hi/lo slot sharing: the game shares hiB with v (0x50) and loD with d (0x30), ours shares hiB/loD with d (0x20) and keeps v at 0x60; (w49ab: hiB/loB and hiD/loD each in an inner block = 213 unchanged: function-scope hi/lo pairs already share three slots (0x10/0x20/0x40) where the game uses four (hi 0x10/0x10/0x50/0x30, lo 0x40/0x40/0x10/0x10)); esc179: Rand*InRange called directly, w/q assigned (game reads EAX), u initialised (game reads the slot at 0x18AE1D), 465->450; esc443 439 -> 310: own hi/lo pair per range with w left unset (the game never writes it) 347, q.Normalise() (the game's inline 0x11640 body) for Sqrt/1/len, rangeC.scale * r through CVec4::operator*(float), pos = d updated in place 340, CONV_EXPOSE(d) 339, v as nested Vec4Add (args evaluated right to left: vel*w.y first, as the game) 334, the list choice (t.second) inside the loop 310; left: ours keeps rangeC (base/scale) and segWidth in XMM5-7 across the Rand calls, the game reloads them from slots 0x40/0x120 (frame 0x124 vs 0xf4), which also reorders the range setup; tried: CONV_EXPOSE(loC)+(scaleC) as plain vectors 325, CONV_EXPOSE(rangeC) 336, lo/scale through a by-reference inline helper 310 (no change))
// this=EAX (g_fxFireSys; the generator is at +0xF0), p/up/vel on the stack, ret 0xC. Lays g_fxFlameTune.count
// segments into a streak: the start is p plus a random outward direction (a random point on a +-0.5 box,
// normalised, scaled per axis), the colour field carries the velocity (outward * -1.5 + up * w.x + vel * w.y +
// a small random push), the 4-vector w gives alpha (z) and the segment time (w).
void SFxFireSys::Func18AB50(const CVec4 *p, const CVec4 *up, const CVec4 *vel)
{
    float epoch = g_fxEpoch;            // read first: the game loads it at +0x48, before any range store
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
    loD.w = epoch;                      // h1b: written before hiB/loB, so hiB and loD get slots of their own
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
        // The three factors are copied out first, then the products are taken right to left.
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
// Link-only (g11, docs/research/batches/g11.md; the form of g9's LinkOnly_MusicStreamUpdate): this function is
// NOT in the image; nothing references it and /OPT:REF drops it. DoVehicleFire 0x181780, DoVehicleSub184BE0
// 0x184BE0 and Func_1871E0 0x1871E0 keep their DECLARED convention in the game (this=ECX, the rest on the stack,
// callee-pop: plain thiscall) although each has one direct caller in this file and no pointer to any of them is in
// the image. LTCG gives the single scratch register parameter of a customised function EAX whatever its
// position (measured: as members, as `extern inline` COMDATs, and as free __stdcall functions with the object
// declared first or second, `this`/the object arrives in EAX each time), so ECX means R1: the original took
// their addresses somewhere the linker removed. Their callers FxUpdatePoints 0x181900 and Func_17F730 0x17F730
// differ in the whole-program link only by `mov ecx,esi` / `mov ecx,edi` (ours `mov eax,..`) without this.
// Whole-program link only: the harness driver pins the three with member pointers of its own.
void LinkOnly_FxMemberPins(void (SFxCrashCarEx::**fire)(CB3EffectsManager *, float),
                           void (SFxCrashCarEx::**sub)(CB3EffectsManager *, SFxPoints),
                           void (CB3EffectsManager::**exhaust)(SFxCar *))
{
    *fire = &SFxCrashCarEx::DoVehicleFire;
    *sub = &SFxCrashCarEx::DoVehicleSub184BE0;
    *exhaust = &CB3EffectsManager::Func_1871E0;
}
#endif

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
int g_trailMemorySize = 0x1AC00;                         // 0x003F7314 (q27x: nothing reads it)
int g_trailMemoryUsed = -1;                              // 0x003F7318
int g_fxMemOff[10] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }; // 0x003F731C
// (q38x) Nothing reads these three; the first two are in world/pickups.cpp too.
CVec4F g_unread416160(491.15646f, 721.33453f, 551.7273f, 301.12344f); // 0x00416160
CVec4F g_unread416170(8388608.0f, 8388608.0f, 8388608.0f, 8388608.0f); // 0x00416170
CVec4F g_unread416180(0.0f, 1.0f, 0.0f, 0.0f);           // 0x00416180
CVec4F g_fxHitShift(0.0f, 0.5f, 0.0f, 0.0f);             // 0x00416190 (q33x: from core/vecdata.cpp)
CRandom g_trailRng;                                      // 0x0045D1A0
SFxParticle g_fxListParticles[270];                      // 0x0045D4C0
CB3EffectsManager g_effectsManager;                      // 0x005A9A00
// ==== end of data ====
