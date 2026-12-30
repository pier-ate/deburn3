// The fire effects: the flames of a burning vehicle (SFxFireSys::Spawn, called while it burns) and the explosion of one
// (SFxCarRows::StartExplosionFire). Both add particles to the types in g_effectsManager.particleTypes (render/trails.h).
#ifndef B3_WHOLE_PROGRAM
#include "core/consts/unitscale.h"       // harness only: there 0x18AB50 needs the 1.0 of Normalise as a constant; the game's file has none (K 0x3A3FEC)
#endif
#include "core/vec4.h"
#include "core/conv.h"
#include "core/random.h"
#include "core/maths.h"
#include "core/rdataconst.h"
#include "core/matrix.h"
#include "fx/effectsmanager.h"
#include "render/trails.h"
#include "fx/addparticle.h"              // StreakAddSegment
#include "audio/trackaudio.h"
#include "core/vec2.h"
#include "render/shapeparticles.h"
#include "core/consts/barrier.h"
#include "core/inobject.h"
#include "cg1/viewcamera.h"
#include "app/racetask.h"
#include "render/graphicsmgr.h"
#include "core/assign.h"                // AssignRef
#include "vehicle/playercar.h"
#include "traffic/trafficcar.h"         // CB3TrafficVehicle
#include "vehicle/looseobjects.h"       // CCollidingBody
#include "vehicle/entitytable.h"        // SLOTTYPE_
#include "world/eventmarkers.h"         // PICKUP_
#include "audio/soundmgr.h"
#include "audio/sound3d.h"              // g_slotCars
#include "game/racers.h"
#include "race/playerflow.h"
#include "game/b3game.h"
#include "world/entitymgr.h"
#include "ai/airoad.h"
#include "render/viewrender.h"
#include <stddef.h>
#include "frontend/fefade.h"
#include "render/scrapes.h"
#include "vehicle/surfacetypes.h"
#include "fx/fxtypes.h"
#include "track/texdict.h"
#include "render/sparkpool.h"
#include "world/environment.h"
#include "render/trailcamhist.h"        // g_trailCamHist: 0x005492F0 is its first entry's time
#include "score/boostbar.h"
#include "core/vec4init.h"

extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00
extern float g_breakerRandScale;        // 0x0054F46C (include/fx/fxtypes.h)

// One layer of the flames of SFxFireSys::Spawn (0x40 bytes each, three of them at 0x0041A6D8, .data). Each adds particles to
// the second ring of one of g_effectsManager.particleTypes (a "streak" here is a type of particle: render/trails.h).
struct SFxFireSpawnKind
{
    int   streak;                       // +0x00 0xF smoke, 0x10 fire, 0x11 smoke
    float rate;                         // +0x04 particles per second at intensity 1
    float boxHalf;                      // +0x08 start offset: +-x/z of the box
    float boxYLo, boxYHi;               // +0x0C, +0x10 start offset y range
    float dirScale;                     // +0x14 x/z scale of the start offset in the velocity
    float velHalf;                      // +0x18 velocity jitter +-x/z
    float velYLo, velYHi;               // +0x1C, +0x20
    float spinHalf;                    // +0x24 spin, turns per second = +-this
    float minSize, minOpacity, minDark;                // +0x28, +0x2C, +0x30 least size, opacity and brightness on the dark side
    float maxDark;                          // +0x34 most brightness on the dark side (the most of size and opacity is 1)
    float minLit, maxLit;                     // +0x38, +0x3C how much brighter the side in the light is: least and most
};

static __forceinline float FxRand(CRandom *r) { return (float)(unsigned)r->Int() * g_breakerRandScale; }

// A random scalar: base + scale * [0, 1).
struct SFxFloatRange { float base, scale; };
static __forceinline void SetFloatRange(SFxFloatRange &range, const float &lo, const float &hi)
{
    range.base = lo;
    range.scale = hi - lo;
}

// Stores both vectors once both arguments are known. Must stay a helper: `a` is computed after the call that returns b.
static __forceinline void SetPair(CVec4 &a, CVec4 &b, __m128 av, const CVec4 &bv)
{
    a.v = av;
    b.v = bv.v;
}

// FUNCTION: 0x00189d50 ?Spawn@SFxFireSys@@QAEXPAUCVec4@@MM@Z
// The flames at one fire point of a vehicle, called every frame by CVehicle::DoVehicleFire 0x181780. Each layer adds
// particles in a square around `pos`; they drift inwards (dirScale is negative) and up, with random spin, size, opacity and
// brightness. The part of a particle that is left over is kept in g_fxFireAcc for the next call.
// The named intermediate values and their order must stay.
void SFxFireSys::Spawn(CVec4 *pos, float intensity, float dt)
{
    static SFxFireSpawnKind g_fxFireSpawnKinds[3] =     // 0x0041A6D8 (.data)
    {
        { 0xF,  19.5f, 1.0f, 0.0f, 0.0f, -0.8f, 0.1f,  0.5f, 2.0f, 0.5f, 1.0f, 1.0f, 0.5f, 1.0f, 0.0f, 0.0f },
        { 0x10, 60.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.05f, 0.0f, 0.5f, 0.8f, 0.4f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f },
        { 0x11, 15.5f, 1.0f, 0.0f, 0.0f, -0.6f, 0.4f,  0.3f, 2.0f, 0.5f, 1.0f, 1.0f, 0.0f, 0.0f, 0.2f, 1.0f },
    };
    static float g_fxFireAcc[3];                // 0x007547E4: shared by all burning points
    float epoch = g_fxEpoch;
    CRandom *rng = &m_rng;
    CVec4 dirScale;
    float amount = FxRand(rng);
    // 0.8 to 1.2 times the intensity
    float scaled = amount * 0.4f;
    float x = (scaled + 0.8f) * (intensity * dt);
    dirScale.y = 0.0f;
    CVec4 loD;
    CVec4 hiD;
    hiD.x = 1.0f;
    hiD.y = 1.0f;
    CVec4 vel;
    for (int i = 0; i < 3; i++) {
        const SFxFireSpawnKind *k = &g_fxFireSpawnKinds[i];
        float *acc = &g_fxFireAcc[i];
        float v = k->rate * x + *acc;
        int n = (int)v;
        *acc = v - (float)n;
        dirScale.x = k->dirScale;       // must stay stored first
        dirScale.z = k->dirScale;
        CVec4 hiA;
        hiA.x = k->boxHalf; hiA.y = k->boxYHi; hiA.z = k->boxHalf;
        CVec4 loA;
        loA.x = 0.0f - k->boxHalf; loA.y = k->boxYLo; loA.z = 0.0f - k->boxHalf;
        SFxRandRange rangeA;            // start offset box
        rangeA.base = loA;
        rangeA.scale.v = _mm_sub_ps(hiA.v, loA.v);
        CVec4 hiB;
        hiB.x = k->velHalf; hiB.y = k->velYHi; hiB.z = k->velHalf;
        CVec4 loB;
        loB.x = 0.0f - k->velHalf; loB.y = k->velYLo; loB.z = 0.0f - k->velHalf;
        SFxRandRange rangeB;            // random push
        rangeB.base = loB;
        rangeB.scale.v = _mm_sub_ps(hiB.v, loB.v);
        SFxFloatRange spin;
        SetFloatRange(spin, 0.0f - k->spinHalf, k->spinHalf);
        hiD.z = k->maxDark;
        hiD.w = k->maxLit;
        loD.x = k->minSize; loD.y = k->minOpacity; loD.z = k->minDark; loD.w = k->minLit;
        SFxRandRange rangeD;            // size, opacity, dark brightness, extra brightness in the light
        rangeD.base = loD;
        rangeD.scale.v = _mm_sub_ps(hiD.v, loD.v);
        CParticleType *streak = &g_effectsManager.particleTypes[k->streak];
        while (n) {
            CVec4 q1;
            q1 = RandPointInRange(rng, &rangeA);
            CVec4 off, q2;
            SetPair(off, q2, _mm_mul_ps(q1.v, dirScale.v), RandPointInRange(rng, &rangeB));
            q1.v = _mm_add_ps(q1.v, pos->v);
            unsigned raw = rng->Int();      // drawn here, converted below: must stay apart
            CVec4 w;
            w = RandVec4InRange(rng, &rangeD);
            CParticle *seg = &streak->lists[1].segs[streak->lists[1].next];
            vel.v = _mm_add_ps(q2.v, off.v);
            seg->pos[0] = q1.x;
            seg->pos[1] = q1.y;
            seg->pos[2] = q1.z;
            seg->time = epoch;
            float *velocity = seg->vel;     // must stay a pointer
            velocity[0] = vel.x;
            velocity[1] = vel.y;
            velocity[2] = vel.z;
            float r = (float)raw * g_breakerRandScale;
            float turn = r * spin.scale;
            seg->spin = turn + spin.base;
            seg->halfLightRange = w.w * 0.5f;
            seg->midLight = seg->halfLightRange + w.z;
            seg->size = w.x;
            seg->opacity = w.y;
            streak->lists[1].lastTime = epoch;
            if (streak->lists[1].next == 0)
                streak->lists[1].next = streak->lists[1].count;
            streak->lists[1].next--;
            n--;
        }
    }
}

// One burst of StartExplosionFire (0x38 bytes, five of them at 0x0041A5C0, .data): particles of one type in the upper half
// of a ball around the car that grows (or shrinks) in the first moments, from ramp 0 to 1.
struct SFxCarFireRec
{
    int   streak;                       // +0x00 the type of particle: 0x15 fire, 0x16 smoke, 0x17 flash, 0x0E smoke
    int   count;                        // +0x04 particles laid out along the ramp
    float timeBase, timeScale;          // +0x08, +0x0C a particle begins at now + base + scale * ramp
    float radLo, radHi;                 // +0x10, +0x14 radius of the ball at ramp 0 and 1, in units of the box's `half`
    float ySquash;                      // +0x18 vertical squash of the direction
    float velScale;                     // +0x1C outward speed per radius
    float spinHalf, minSize;                     // +0x20 spin, turns per second = +-this; +0x24 least size (the most is 1)
    float maxCarVelocity;                         // +0x28 the most of the car's velocity that a particle keeps (a share)
    float minBrightness, maxBrightness;                     // +0x2C, +0x30 least and most brightness
    float pad34;
};
typedef char CheckSize_SFxCarFireRec[sizeof(SFxCarFireRec) == 0x38 ? 1 : -1];

// (sin yaw, cos yaw, sin pitch, cos pitch). Must stay returned by value.
static __forceinline CVec4 SinCosPair(float yaw, float pitch)
{
    CVec4 t;
    t.x = Sin(yaw);
    t.y = Cos(yaw);
    t.z = Sin(pitch);
    t.w = Cos(pitch);
    return t;
}

// The unit direction for a yaw and a pitch, flattened by ySquash.
// Must stay: d and t are the caller's variables, ySquash is a reference, and d.z is made in two steps.
static __forceinline void SphereDirInto(CVec4 &d, CVec4 &t, float yaw, float pitch, const float &ySquash)
{
    t = SinCosPair(yaw, pitch);
    d.z = t.y;
    d.x = t.x * t.w;
    d.y = t.z * ySquash;
    d.z *= t.w;
}

// The fire system's random generator. Must stay fetched at each use, not kept in a local.
static __forceinline CRandom *FireRng(SFxFireSys *sys)
{
    return &sys->m_rng;
}

// The car's three axes, later scaled to the box (the scaled y is never read).
struct SFxAxes { CVec4 x, y, z; };

// a * w.x + b * w.y + c * w.z. The weights must stay copied first.
static __forceinline CVec4 CombineAxes(const CVec4 &a, const CVec4 &b, const CVec4 &c, const CVec4 &w)
{
    float x = w.x;
    float y = w.y;
    float z = w.z;
    CVec4 r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(a.v, _mm_load1_ps(&x)), _mm_mul_ps(b.v, _mm_load1_ps(&y))),
                     _mm_mul_ps(c.v, _mm_load1_ps(&z)));
    return r;
}

// FUNCTION: 0x0018a170 ?StartExplosionFire@SFxCarRows@@QAEXPAUSFxFireSys@@PBUCMatrix@@PAUCVec4@@@Z
// The explosion of a vehicle, called by FxUpdatePoints 0x181900 (fx/effectsmanager.cpp). `this` holds the two corners of the car's
// box, `place` its axes and position, `groundVel` its velocity along the ground (the caller sets y to 0). Works out a narrower box round the
// middle of the car's floor, adds five bursts of fire and smoke there, throws up 1-4 sparks and plays the sound of the explosion.
// This form is fragile: the locals, their scopes and the order of the statements must stay.
void SFxCarRows::StartExplosionFire(SFxFireSys *sys, const CMatrix *place, CVec4 *groundVel)
{
    CONV_STACK(place);          // ONLY-MATCHING: keeps place on the stack
    static SFxCarFireRec g_fxCarFireRecs[5] =   // 0x0041A5C0 (.data)
    {
        { 0x15, 0x78, 0.0f,   0.125f, 0.3f, 3.0f,  0.5f,  0.4f,  0.5f,  0.2f, 0.25f, 0.1f, 1.0f, 0.0f },
        { 0x15, 0x2D, 0.0825f, 0.8f,  2.7f, 0.4f,  0.75f, 0.6f,  0.5f,  0.2f, 0.25f, 0.1f, 0.8f, 0.0f },
        { 0x16, 0xA0, 0.0f,   0.12f, 0.5f, 5.0f,  0.75f, 0.5f,  0.3f,  1.0f, 0.25f, 0.0f, 1.0f, 0.0f },
        { 0x17, 0x10, 0.0f,   0.02f, 0.1f, 4.0f,  1.0f,  1.0f,  0.0f,  1.0f, 0.25f, 1.0f, 1.0f, 0.0f },
        { 0x0E, 0x64, 0.0f,   0.12f, 0.5f, 3.5f,  0.75f, 0.5f,  0.3f,  1.0f, 0.25f, 1.0f, 1.0f, 0.0f },
    };
    static bool s_evenInside = true;            // 0x0041A5B8: overwrite particles that are still alive when the ring is full
    const CMatrix *carMatrix = place;

    // In the car's space: the middle of the box's floor, and a quarter of the box's width and length (evened out by
    // `skew`) with half its height.
    CVec4 wgt;                          // weights of box row a
    CVec4 out;                          // scaled direction, velocity; the sparks' direction
    wgt.x = 0.5f; wgt.z = 0.5f; wgt.y = 0.0f;
    CVec4 pa = a * wgt;
    CVec4 wgtB;
    wgtB.x = 0.5f; wgtB.y = 1.0f; wgtB.z = 0.5f;
    CVec4 centre = Vec4Add(b * wgtB, pa);
    CVec4 half;
    half.v = _mm_sub_ps(a.v, centre.v);
    float ratio = half.x / half.z * 0.5f;
    ratio += 0.5f;
    CVec4 skew;
    skew.x = 1.0f / ratio;
    skew.y = 1.0f;
    skew.z = ratio;
    half.v = _mm_mul_ps(half.v, skew.v);
    half = half * 0.5f;

    // the box: its centre in the world, the car's axes scaled to the half extents
    CMatrix box;
    SFxAxes axes;
    axes.z = carMatrix->row[2];
    CVec4 oz = axes.z * centre.z;
    axes.y = carMatrix->row[1];
    CVec4 oy = axes.y * centre.y;
    axes.x = carMatrix->row[0];
    CVec4 ox = axes.x * centre.x;
    box.row[3] = Vec4Add(Vec4Add(Vec4Add(carMatrix->row[3], ox), oy), oz);
    box.row[0] = axes.x * half.x;
    box.row[1] = axes.y * half.y;
    box.row[2] = axes.z * half.z;
    axes.x = box.row[0];

    CVec4 up;
    up.x = 0.0f; up.y = 1.0f; up.z = 0.0f;

    // range1 (picks `aim`): yaw, pitch, share of the car's velocity; range2 (picks `look`): brightness, size, spin
    CVec4 hi1;
    hi1.x = kPiRadians; hi1.y = kPiRadians;  // pi; must stay read from the constant at 0x39BF24
    axes.y = box.row[1];
    axes.z = box.row[2];
    CVec4 lo1;
    lo1.x = -3.14159274f; lo1.y = 0.0f; lo1.z = 0.0f;   // -pi (0x3B1874)
    SFxRandRange range1;
    range1.base = lo1;
    CVec4 hi2;
    hi2.y = 1.0f;
    CVec4 particlePos;                            // a particle's direction, then its world position
    CVec4 aim, look;
    CVec4 trig;                         // both loops' sin / cos vector (must stay shared)
    for (int recIndex = 0; recIndex < 5; recIndex++) {
        const SFxCarFireRec *rec = &g_fxCarFireRecs[recIndex];
        int count = rec->count;
        CParticleType *streak = &g_effectsManager.particleTypes[rec->streak];
        float inv = 1.0f / (float)(count - 1);
        hi1.z = rec->maxCarVelocity;
        range1.scale.v = _mm_sub_ps(hi1.v, lo1.v);
        hi2.x = rec->maxBrightness; hi2.z = rec->spinHalf;
        CVec4 lo2;
        lo2.x = rec->minBrightness; lo2.y = rec->minSize; lo2.z = 0.0f - rec->spinHalf;
        SFxRandRange range2;
        range2.base = lo2;
        range2.scale.v = _mm_sub_ps(hi2.v, lo2.v);
        for (int i = 0; i < count; i++) {
            CRandom *rng = FireRng(sys);
            aim = RandPointInRange(rng, &range1);
            look = RandPointInRange(rng, &range2);
            float t = (float)i * inv;
            float w = t * 2.0f - t * t;
            float dh = rec->radHi - rec->radLo;
            float time = (w * rec->timeScale + g_fxEpoch) + rec->timeBase;
            float rad = dh * w + rec->radLo;
            SphereDirInto(particlePos, trig, aim.x, aim.y, rec->ySquash);
            particlePos *= rad;
            out = particlePos * rec->velScale;
            particlePos = TransformPoint(box, particlePos);
            CVec4 dir = CombineAxes(axes.x, up, axes.z, out);
            out = Vec4Add(dir, *groundVel * aim.z);
            CParticleRing *list = &streak->lists[1];
            CParticle *seg = &list->segs[list->next];
            if (!s_evenInside) {
                if (list->life > streak->time - seg->time)
                    break;
            }
            CVec4 vel;
            vel.v = out.v;
            seg->pos[0] = particlePos.x;
            seg->pos[1] = particlePos.y;
            seg->pos[2] = particlePos.z;
            seg->time = time;
            float *velocity = seg->vel;     // must stay a pointer, as in Spawn 0x189D50
            velocity[0] = vel.x;
            velocity[1] = vel.y;
            velocity[2] = vel.z;
            seg->spin = look.z;
            seg->halfLightRange = 0.0f;
            seg->midLight = look.x;
            seg->size = look.y;
            seg->opacity = 1.0f;
            list->lastTime = time;
            if (list->next == 0)
                list->next = list->count;
            list->next--;
        }
    }

    // 1-4 sparks thrown up from the same point (aim: yaw, pitch, speed), each into a free slot or the one with the least life left
    static float s_pitchLo = kPiRadians / 10.0f;        // 0x754B70 pi/10 (0x3B1DAC)
    static float s_pitchHi = kPiRadians * 2.0f / 5.0f;  // 0x754B6C 2pi/5 (0x3B1DA8)
    CRandom *sparkRng = FireRng(sys);
    unsigned n = (sparkRng->Int() & 3) + 1;
    CVec4 hi3;
    hi3.x = 6.28318548f; hi3.y = s_pitchHi; hi3.z = 30.0f;
    CVec4 lo3;
    lo3.x = 0.0f; lo3.y = s_pitchLo; lo3.z = 12.5f;
    range1.base = lo3;
    range1.scale.v = _mm_sub_ps(hi3.v, lo3.v);
    for (unsigned k = 0; k < n; k++) {
        aim = RandPointInRange(FireRng(sys), &range1);
        SphereDirInto(out, trig, aim.x, aim.y, 1.0f);
        out *= aim.z;
        float best = 3.40282347e+38f;   // FLT_MAX (0x3B172C)
        SSparkParticle *pick = 0;
        SSparkParticle *slot = sys->m_sparks;
        for (int j = 0; j < 5; slot++, j++) {
            if (slot->life > 0.0f) {
                float life = slot->life;    // must stay read again here
                if (best > life) {
                    best = life;
                    pick = slot;
                }
            } else {
                pick = slot;
                break;
            }
        }
        pick->pos = box.row[3];
        pick->vel = out;
        pick->life = 1.0f;
        pick->dead = false;
    }
    g_trackAudio.PlayExplosion(&carMatrix->row[3]);
}

// ---- from effectsmanager.cpp (tools/filemerge.py --move) ----
#define krFxValue24 g_k3A35C4
#define krFxValue20000 g_k3A35E4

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

SFxFireSys g_fxFireSys;                                  // 0x0060E200

// ---- firesparks.cpp before the merge (tools/filemerge.py) ----
struct CB3EffectsManager;

// 0x00181A80 (fx/effectsmanager.cpp; what the parameters mean: fx/effectsmanager.h). kind = the kind of trail.
void __stdcall SpawnSmokeAlongLine(int kind, CB3EffectsManager *fx, const CVec4 *from, const CVec4 *to,
                                    const CVec4 *vel, float length, float more, const CVec2 *uv,
                                    float opacity, char *carry, bool force, bool secondRing);

// The pull on a spark, straight down (-9.8 metres per second, each second).
struct SGravity
{
    CVec4 v;
    SGravity()
    {
        v.x = 0.0f;
        v.y = kParticleGravity;
        v.z = 0.0f;
    }
};

// FUNCTION: 0x0018af90
// Moves the five sparks (SFxFireSys::m_sparks) for one frame (gravity applied after the step). Each one that is alive leaves trails of
// the three kinds in g_sparkKinds (they index g_fxParticleKinds, fx/effectsmanager.h). `life` is in seconds left and starts at 1; the trails
// have fewer and fainter puffs in the last 0.8 s. The road does not stop them. `vel *= dt` must stay a step of its own.
void __stdcall UpdateSparks(SSparkParticle *sparks, float dt)
{
    CONV_STACK(dt);
    static SGravity gravity;
    static int  g_sparkKinds[3] = { PARTICLE_SPARK_1, PARTICLE_SPARK_2, PARTICLE_SPARK_3 };   // 0x0041A560 (.data)
    static char g_sparkFlags[3];                            // 0x007547E0: the fraction each kind carries to the next step
    CVec2 uv(0.0f, 1.0f);
    SSparkParticle *p = sparks;
    int n = 5;
    do {
        if (p->life > 0.0f) {
            CVec4 oldPos;
            oldPos = p->pos;
            CVec4 vel;
            vel = p->vel;
            vel *= dt;
            CVec4 newPos = Vec4Add(oldPos, vel);
            float length = Vec4Sub(newPos, oldPos).Length();
            float fade;
            if (p->life > kPoint8)
                fade = 1.0f;
            else
                fade = p->life * 1.25f;
            for (int i = 0; i < 3; i++)
                SpawnSmokeAlongLine(g_sparkKinds[i], &g_effectsManager, &newPos, &oldPos, &p->vel, length, fade,
                                     &uv, fade, &g_sparkFlags[i], 1, 1);
            p->pos = newPos;
            p->vel += gravity.v * dt;
            p->life -= dt;
        }
        p++;
    } while (--n);
}
