// The fire effects: the flames of a burning vehicle (SFxFireSys::Spawn, called while it burns) and the explosion of one
// (SFxCarRows::StartExplosionFire). Both add particles to the types of g_effectsManager.streaks (render/trails.h).
#include "core/vec4.h"
#include "core/conv.h"
#include "core/random.h"
#include "core/maths.h"
#include "core/rdataconst.h"
#include "core/matrix.h"
#include "physics/corona.h"
#include "render/trails.h"
#include "audio/trackaudio.h"

extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00
extern float g_breakerRandScale;        // 0x0054F46C (include/fx/fxtypes.h, which clashes with corona.h)

// One layer of the flames of SFxFireSys::Spawn (0x40 bytes each, three of them at 0x0041A6D8, .data). Each adds particles to
// the second ring of one of the particle types g_effectsManager.streaks (a "streak" is a type of particle: render/trails.h).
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
        CStreak *streak = &g_effectsManager.streaks[k->streak];
        while (n) {
            CVec4 q1;
            q1 = RandPointInRange(rng, &rangeA);
            CVec4 off, q2;
            SetPair(off, q2, _mm_mul_ps(q1.v, dirScale.v), RandPointInRange(rng, &rangeB));
            q1.v = _mm_add_ps(q1.v, pos->v);
            unsigned raw = rng->Int();      // drawn here, converted below: must stay apart
            CVec4 w;
            w = RandVec4InRange(rng, &rangeD);
            CStreakSegment *seg = &streak->lists[1].segs[streak->lists[1].next];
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

// A spark of an explosion (0x30 bytes, five at the start of g_fxFireSys): SSparkParticle of physics/corona.h with one more field.
// UpdateSparks 0x18AF90 moves them.
struct SFxFireSlot
{
    CVec4 pos;                          // +0x00
    CVec4 vel;                          // +0x10
    float life;                         // +0x20 seconds left; <= 0: free
    bool  dead;                         // +0x24 only cleared; no reader is known
    char  pad25[0x0B];
};
typedef char CheckSize_SFxFireSlot[sizeof(SFxFireSlot) == 0x30 ? 1 : -1];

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
// The explosion of a vehicle, called by FxUpdatePoints 0x181900 (physics/corona.cpp). `this` holds the two corners of the car's
// box, `place` its axes and position, `v` its velocity along the ground (the caller sets y to 0). Works out a narrower box round the
// middle of the car's floor, adds five bursts of fire and smoke there, throws up 1-4 sparks and plays the sound of the explosion.
// This form is fragile: the locals, their scopes and the order of the statements must stay.
void SFxCarRows::StartExplosionFire(SFxFireSys *sys, const CMatrix *place, CVec4 *v)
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
    const CMatrix *m = place;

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
    axes.z = m->row[2];
    CVec4 oz = axes.z * centre.z;
    axes.y = m->row[1];
    CVec4 oy = axes.y * centre.y;
    axes.x = m->row[0];
    CVec4 ox = axes.x * centre.x;
    box.row[3] = Vec4Add(Vec4Add(Vec4Add(m->row[3], ox), oy), oz);
    box.row[0] = axes.x * half.x;
    box.row[1] = axes.y * half.y;
    box.row[2] = axes.z * half.z;
    axes.x = box.row[0];

    CVec4 up;
    up.x = 0.0f; up.y = 1.0f; up.z = 0.0f;

    // range1: yaw, pitch, share of the car's velocity; range2: brightness, size, spin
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
    CVec4 p;                            // a particle's direction, then its world position
    CVec4 q1, q2;
    CVec4 trig;                         // both loops' sin / cos vector (must stay shared)
    for (int r = 0; r < 5; r++) {
        const SFxCarFireRec *rec = &g_fxCarFireRecs[r];
        int count = rec->count;
        CStreak *streak = &g_effectsManager.streaks[rec->streak];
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
            q1 = RandPointInRange(rng, &range1);
            q2 = RandPointInRange(rng, &range2);
            float t = (float)i * inv;
            float w = t * 2.0f - t * t;
            float dh = rec->radHi - rec->radLo;
            float time = (w * rec->timeScale + g_fxEpoch) + rec->timeBase;
            float rad = dh * w + rec->radLo;
            SphereDirInto(p, trig, q1.x, q1.y, rec->ySquash);
            p *= rad;
            out = p * rec->velScale;
            p = TransformPoint(box, p);
            CVec4 dir = CombineAxes(axes.x, up, axes.z, out);
            out = Vec4Add(dir, *v * q1.z);
            CStreakList *list = &streak->lists[1];
            CStreakSegment *seg = &list->segs[list->next];
            if (!s_evenInside) {
                if (list->life > streak->time - seg->time)
                    break;
            }
            CVec4 vel;
            vel.v = out.v;
            seg->pos[0] = p.x;
            seg->pos[1] = p.y;
            seg->pos[2] = p.z;
            seg->time = time;
            float *velocity = seg->vel;     // must stay a pointer, as in Spawn 0x189D50
            velocity[0] = vel.x;
            velocity[1] = vel.y;
            velocity[2] = vel.z;
            seg->spin = q2.z;
            seg->halfLightRange = 0.0f;
            seg->midLight = q2.x;
            seg->size = q2.y;
            seg->opacity = 1.0f;
            list->lastTime = time;
            if (list->next == 0)
                list->next = list->count;
            list->next--;
        }
    }

    // 1-4 sparks thrown up from the same point (q1: yaw, pitch, speed), each into a free slot or the one with the least life left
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
        q1 = RandPointInRange(FireRng(sys), &range1);
        SphereDirInto(out, trig, q1.x, q1.y, 1.0f);
        out *= q1.z;
        float best = 3.40282347e+38f;   // FLT_MAX (0x3B172C)
        SFxFireSlot *pick = 0;
        SFxFireSlot *slot = (SFxFireSlot *)sys;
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
    g_trackAudio.PlayExplosion(&m->row[3]);
}

SFxFireSys g_fxFireSys;                                  // 0x0060E200
