// World environment + pickups (config/tu_split.csv tu 484, 0x189D50-0x18AF90): the burning-wreck flame
// spawners. Only SFxFireSys::Spawn is decompiled here so far (0x18A170 and 0x18AB50 live elsewhere).
// SFxCarRows::Func18A170 (0x18A170, 0x9D7 bytes) is NOT attempted yet (p508_mix ran out of budget): it
// walks the five 0x38-byte records at 0x41A5C0 (+0 streak, +4 count, then ranges), builds two
// SFxRandRange boxes from the car rows (this->a/b) and the 0x41A5B8 tuning, calls CRandom::PointInRange
// twice per segment on g_fxFireSys+0xF0, converts the two random angles with fsin/fcos into a
// rotation, and fills the segment at (0x5A9A90 + (streak << 8)); then 4 more random segments.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/vec4.h"
#include "core/conv.h"
#include "core/random.h"
#include "physics/corona.h"
#include "render/trails.h"

extern CCoronaFx g_fx;                  // 0x005A9A00
extern float g_breakerRandScale;        // 0x0054F46C (include/fx/fxtypes.h, which clashes with corona.h)

// One flame kind of SFxFireSys::Spawn (0x40 bytes each, three of them at 0x0041A6D8, .data). Each kind adds
// segments to the second list of one streak of the effects object (g_fx + 0x90 + (streak << 8)).
struct SFxFireSpawnKind
{
    int   streak;                       // +0x00 0xF, 0x10, 0x11
    float rate;                         // +0x04 segments per (random * intensity * dt)
    float boxHalf;                      // +0x08 start offset: +-x/z of the box
    float boxYLo, boxYHi;               // +0x0C, +0x10 start offset y range
    float dirScale;                     // +0x14 x/z scale of the start offset in the velocity
    float velHalf;                      // +0x18 velocity jitter +-x/z
    float velYLo, velYHi;               // +0x1C, +0x20
    float alphaHalf;                    // +0x24 alpha = +-this
    float wX0, wY0, wZ0;                // +0x28, +0x2C, +0x30 low end of the (u, v, inner width, time) range
    float wZ1;                          // +0x34 high end of the third
    float wW0, wW1;                     // +0x38, +0x3C low and high end of the fourth
};
SFxFireSpawnKind g_fxFireSpawnKinds[3] =    // 0x0041A6D8
{
    { 0xF,  19.5f, 1.0f, 0.0f, 0.0f, -0.8f, 0.1f,  0.5f, 2.0f, 0.5f, 1.0f, 1.0f, 0.5f, 1.0f, 0.0f, 0.0f },
    { 0x10, 60.0f, 1.0f, 0.0f, 0.0f, -1.0f, 0.05f, 0.0f, 0.5f, 0.8f, 0.4f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f },
    { 0x11, 15.5f, 1.0f, 0.0f, 0.0f, -0.6f, 0.4f,  0.3f, 2.0f, 0.5f, 1.0f, 1.0f, 0.0f, 0.0f, 0.2f, 1.0f },
};
float g_fxFireAcc[3];                   // 0x007547E4 (fractional segment counts)

static __forceinline float FxRand(CRandom *r) { return (float)(unsigned)r->Int() * g_breakerRandScale; }

// FUNCTION: 0x00189d50 ?Spawn@SFxFireSys@@QAEXPAUCVec4@@MM@Z (NONMATCHING)
// NONMATCHING: logic follows the disassembly (219 diff lines). The game strength-reduces the kind loop
// onto a pointer biased +0x14 into the table (EBX = &kind->dirScale, loop end 0x41A7AC) with the
// accumulator pointer in a stack slot and a plain do/while; ours keeps EDI = &kind, a count and a guard
// jump. Frame 0x184 vs 0x144 (the game keeps more range temporaries). Tried: pointer vs index loop,
// separate hi/lo locals per range, 0.4 factor placement.
// this=EAX (g_fxFireSys; the generator is at +0xF0), pos/intensity/dt on the stack, ret 0xC; caller
// CB3EffectsManager::DoVehicleFire 0x181780. Per kind: the segment count is the fractional accumulator plus
// rate * random * intensity * dt; each segment starts at pos plus a random box point and flies with that
// point scaled per axis plus a random push, with a random alpha and a random (u, v, width, time) vector.
void SFxFireSys::Spawn(CVec4 *pos, float intensity, float dt)
{
    float epoch = g_fxEpoch;
    CRandom *rng = (CRandom *)((char *)this + 0xF0);
    float x = FxRand(rng) * 0.4f * (intensity * dt);
    CVec4 hiD;
    hiD.x = 1.0f;
    hiD.y = 1.0f + 0.8f;
    CVec4 dirScale;
    dirScale.y = 0.0f;
    for (int i = 0; i < 3; i++) {
        const SFxFireSpawnKind *k = &g_fxFireSpawnKinds[i];
        float *acc = &g_fxFireAcc[i];
        float v = k->rate * x + *acc;
        int n = (int)v;
        *acc = v - (float)n;
        CVec4 hiA, loA, hiB, loB;
        hiA.x = k->boxHalf; hiA.y = k->boxYHi; hiA.z = k->boxHalf;
        loA.x = 0.0f - k->boxHalf; loA.y = k->boxYLo; loA.z = 0.0f - k->boxHalf;
        SFxRandRange rangeA;            // start offset box
        rangeA.base = loA;
        rangeA.scale.v = _mm_sub_ps(hiA.v, loA.v);
        dirScale.x = k->dirScale;
        dirScale.z = k->dirScale;
        hiB.x = k->velHalf; hiB.y = k->velYHi; hiB.z = k->velHalf;
        loB.x = 0.0f - k->velHalf; loB.y = k->velYLo; loB.z = 0.0f - k->velHalf;
        SFxRandRange rangeB;            // random push
        rangeB.base = loB;
        rangeB.scale.v = _mm_sub_ps(hiB.v, loB.v);
        float alphaLo = 0.0f - k->alphaHalf;
        float alphaScale = k->alphaHalf - alphaLo;
        hiD.z = k->wZ1;
        hiD.w = k->wW1;
        CVec4 loD;
        loD.x = k->wX0; loD.y = k->wY0; loD.z = k->wZ0; loD.w = k->wW0;
        SFxRandRange rangeD;            // (u, v, inner width, time)
        rangeD.base = loD;
        rangeD.scale.v = _mm_sub_ps(hiD.v, loD.v);
        CStreakList *list = &((CStreak *)((char *)&g_fx + 0x90 + (k->streak << 8)))->lists[1];
        if (n != 0) {
            do {
                CVec4 q1 = rng->PointInRange(&rangeA);
                CVec4 q2 = rng->PointInRange(&rangeB);
                CVec4 off;
                off.v = _mm_mul_ps(q1.v, dirScale.v);
                float r = FxRand(rng);
                CVec4 p;
                p.v = _mm_add_ps(q1.v, pos->v);
                CVec4 w = rng->Vec4InRange(&rangeD);
                CVec4 vel;
                vel.v = _mm_add_ps(q2.v, off.v);
                CStreakSegment *seg = &list->segs[list->next];
                seg->pos[0] = p.x;
                seg->pos[1] = p.y;
                seg->pos[2] = p.z;
                seg->time = epoch;
                seg->colour[0] = vel.x;
                seg->colour[1] = vel.y;
                seg->colour[2] = vel.z;
                seg->inner = w.w * 0.5f;
                seg->outer = seg->inner + w.z;
                seg->u = w.x;
                seg->alpha = r * alphaScale + alphaLo;
                seg->v = w.y;
                list->lastTime = epoch;
                if (list->next == 0)
                    list->next = list->count;
                list->next--;
            } while (--n);
        }
    }
}
