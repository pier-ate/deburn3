// World environment + pickups (config/tu_split.csv tu 484, 0x189D50-0x18AF90): the burning-wreck flame
// spawners. Only SFxFireSys::Spawn is decompiled here so far (0x18A170 and 0x18AB50 live elsewhere).
// SFxCarRows::Func18A170 (0x18A170, 0x9D7 bytes, p510_mix): the burning-wreck flame burst.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/vec4.h"
#include "core/conv.h"
#include "core/random.h"
#include "core/maths.h"
#include "core/rdataconst.h"            // g_k39BF24
#include "core/matrix.h"
#include "physics/corona.h"
#include "render/trails.h"
#include "audio/trackaudio.h"

extern CB3EffectsManager g_effectsManager;                  // 0x005A9A00
extern float g_breakerRandScale;        // 0x0054F46C (include/fx/fxtypes.h, which clashes with corona.h)

// One flame kind of SFxFireSys::Spawn (0x40 bytes each, three of them at 0x0041A6D8, .data). Each kind adds
// segments to the second list of one streak of the effects object (g_effectsManager + 0x90 + (streak << 8)).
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

// A random scalar: base + scale * [0, 1).
struct SFxFloatRange { float base, scale; };
static __forceinline void SetFloatRange(SFxFloatRange &range, const float &lo, const float &hi)
{
    range.base = lo;
    range.scale = hi - lo;
}

// Stores both vectors once both arguments are known (the game computes `a` after the call that returns b).
static __forceinline void SetPair(CVec4 &a, CVec4 &b, __m128 av, const CVec4 &bv)
{
    a.v = av;
    b.v = bv.v;
}

// FUNCTION: 0x00189d50 ?Spawn@SFxFireSys@@QAEXPAUCVec4@@MM@Z (MATCH since h9c, 39 -> 0: `scaled` and `fade` as named products, seg read before vel is written, the colour stores through a pointer (they keep seg->time in front of them); h5p 176 -> 39: the alpha range is a base and scale pair set through const float refs (its scale is the 4-byte local under dirScale: the 0x10 frame difference), off and q2 stored together by an inline whose arguments are the product and the call, `while (n)`, the first random in a named local, loD and vel at function scope. Left: scheduling only (hiD.y and the accumulator pointer stores, the raw random and seg->time reads, seg->v before the alpha store); CStreak::AddSegment's body inlined (corona.cpp StreakAddSegment) and every store order: also 39. History: w49ai (slotrefs.py, game vs ours): the 0x10 frame difference is a 4-byte local: the game keeps alphaScale at [esp+0xAC], directly under dirScale ([esp+0xB0]), i.e. in the named-local region, ours in the low spill region ([esp+0x24]); declaring alphaScale at function scope changed nothing (176); frame order ascending in the game: hiA 0x70, loB 0x80, hiB 0x90, alphaScale 0xAC, dirScale 0xB0, loA 0xC0, vel 0xD0, q2 0xE0, off 0xF0, rangeA 0x100/0x110, rangeD 0x120/0x130, rangeB 0x140/0x150; ours hiA 0x70, hiB 0x80, loA 0x90, dirScale 0xA0, loB 0xB0, vel 0xC0, off 0xD0, q2 0xE0 (the game has off above q2, loB below hiB, loA above dirScale: reference counts differ, ltcg-matching.md "w6a: stack slot order"); esc555 269 -> 176: the list fields through the CStreak pointer (game EDI = streak, [edi+0x1c..0x34] = lists[1]) 261, p written back into q1 (the game stores q1 + pos into q1's slot [0x30]; 288 when esc439 tried it, 214 now) 214, seg->alpha first 179, dirScale declared and stored before hiD 176; left: frame 0x174 vs 0x184, off = q1 * dirScale computed before the q2 copy in the game (off moved above the q2 call 184, vel next to off 239); esc439 370 -> 281 with a BEHAVIOUR FIX: x = (rand*0.4 + 0.8) * (intensity*dt) and hiD.y = 1.0 (the draft had folded the 0.8 into hiD.y: 349), dirScale.x/z stored first in the kind loop (311), q2 assigned like q1 (the game copies it out of [eax] now: 281); left: the game keeps epoch, x and dirScale in stack slots (ours xmm4/xmm7/xmm6), computes off before the inline RNG and stores it, frame 0x184 vs 0x144; tried: p written into q1 (288), off = q1 * dirScale via operator* (288). esc179: Rand*InRange called directly, q1/w assigned (game reads EAX), 375->370)
// this=EAX (g_fxFireSys; the generator is at +0xF0), pos/intensity/dt on the stack, ret 0xC; caller
// CB3EffectsManager::DoVehicleFire 0x181780. Per kind: the segment count is the fractional accumulator plus
// rate * random * intensity * dt; each segment starts at pos plus a random box point and flies with that
// point scaled per axis plus a random push, with a random alpha and a random (u, v, width, time) vector.
void SFxFireSys::Spawn(CVec4 *pos, float intensity, float dt)
{
    float epoch = g_fxEpoch;
    CRandom *rng = (CRandom *)((char *)this + 0xF0);
    CVec4 dirScale;
    float amount = FxRand(rng);
    // esc439 BEHAVIOUR FIX: the game adds 0.8 to the scaled random (fadd [0x3A5600] before the
    // intensity*dt multiply) and hiD.y is 1.0 (two stores of [0x3B168C]); the draft had folded the 0.8 into hiD.y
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
        dirScale.x = k->dirScale;       // esc439: the game stores these first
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
        SFxFloatRange alpha;
        SetFloatRange(alpha, 0.0f - k->alphaHalf, k->alphaHalf);
        hiD.z = k->wZ1;
        hiD.w = k->wW1;
        loD.x = k->wX0; loD.y = k->wY0; loD.z = k->wZ0; loD.w = k->wW0;
        SFxRandRange rangeD;            // (u, v, inner width, time)
        rangeD.base = loD;
        rangeD.scale.v = _mm_sub_ps(hiD.v, loD.v);
        CStreak *streak = (CStreak *)((char *)&g_effectsManager + 0x90 + (k->streak << 8));
        while (n) {
            CVec4 q1;
            q1 = RandPointInRange(rng, &rangeA);
            CVec4 off, q2;
            SetPair(off, q2, _mm_mul_ps(q1.v, dirScale.v), RandPointInRange(rng, &rangeB));
            q1.v = _mm_add_ps(q1.v, pos->v);
            unsigned raw = rng->Int();      // stepped here, converted after the vector draw (h10c)
            CVec4 w;
            w = RandVec4InRange(rng, &rangeD);
            CStreakSegment *seg = &streak->lists[1].segs[streak->lists[1].next];
            vel.v = _mm_add_ps(q2.v, off.v);
            seg->pos[0] = q1.x;
            seg->pos[1] = q1.y;
            seg->pos[2] = q1.z;
            seg->time = epoch;
            float *colour = seg->colour;
            colour[0] = vel.x;
            colour[1] = vel.y;
            colour[2] = vel.z;
            float r = (float)raw * g_breakerRandScale;
            float fade = r * alpha.scale;
            seg->alpha = fade + alpha.base;
            seg->inner = w.w * 0.5f;
            seg->outer = seg->inner + w.z;
            seg->u = w.x;
            seg->v = w.y;
            streak->lists[1].lastTime = epoch;
            if (streak->lists[1].next == 0)
                streak->lists[1].next = streak->lists[1].count;
            streak->lists[1].next--;
            n--;
        }
    }
}

// One burst kind of Func18A170 (0x38 bytes, five of them at 0x0041A5C0, .data): segments of one streak of the
// effects object placed on a spherical shell around the car's box, plus its speed/time ramps.
struct SFxCarFireRec
{
    int   streak;                       // +0x00 which streak of g_effectsManager (fx + 0x90 + (n << 8))
    int   count;                        // +0x04 segments laid out along the ramp
    float timeBase, timeScale;          // +0x08, +0x0C segment time = epoch + base + scale * ramp
    float radLo, radHi;                 // +0x10, +0x14 shell radius at ramp 0 and 1
    float ySquash;                      // +0x18 vertical squash of the direction
    float velScale;                     // +0x1C outward speed per radius
    float a20, a24;                     // +0x20, +0x24 the second range: lo.y, hi.x
    float maxZ;                         // +0x28 upper end of the third angle range
    float b2C, b30;                     // +0x2C, +0x30 the second range: lo.x, hi.x
    float pad34;
};
SFxCarFireRec g_fxCarFireRecs[5] =      // 0x0041A5C0
{
    { 0x15, 0x78, 0.0f,   0.125f, 0.3f, 3.0f,  0.5f,  0.4f,  0.5f,  0.2f, 0.25f, 0.1f, 1.0f, 0.0f },
    { 0x15, 0x2D, 0.0825f, 0.8f,  2.7f, 0.4f,  0.75f, 0.6f,  0.5f,  0.2f, 0.25f, 0.1f, 0.8f, 0.0f },
    { 0x16, 0xA0, 0.0f,   0.12f, 0.5f, 5.0f,  0.75f, 0.5f,  0.3f,  1.0f, 0.25f, 0.0f, 1.0f, 0.0f },
    { 0x17, 0x10, 0.0f,   0.02f, 0.1f, 4.0f,  1.0f,  1.0f,  0.0f,  1.0f, 0.25f, 1.0f, 1.0f, 0.0f },
    { 0x0E, 0x64, 0.0f,   0.12f, 0.5f, 3.5f,  0.75f, 0.5f,  0.3f,  1.0f, 0.25f, 1.0f, 1.0f, 0.0f },
};
typedef char CheckSize_SFxCarFireRec[sizeof(SFxCarFireRec) == 0x38 ? 1 : -1];

// A car-fire spark (0x30 bytes, five at the start of g_fxFireSys).
struct SFxFireSlot
{
    CVec4 pos;                          // +0x00
    CVec4 vel;                          // +0x10
    float life;                         // +0x20 <= 0: free
    bool  dead;                         // +0x24
    char  pad25[0x0B];
};
typedef char CheckSize_SFxFireSlot[sizeof(SFxFireSlot) == 0x30 ? 1 : -1];

// The car's basis: three axes and the position (SFxCarVec30 as the game sees it).
struct SFxCarBasis { CVec4 row[3]; CVec4 pos; };

// (sin yaw, cos yaw, sin pitch, cos pitch) by value: the game copies the 16-byte result once with four integer moves.
static __forceinline CVec4 SinCosPair(float yaw, float pitch)
{
    CVec4 t;
    t.x = Sin(yaw);
    t.y = Cos(yaw);
    t.z = Sin(pitch);
    t.w = Cos(pitch);
    return t;
}

// w45b: ySquash by const reference (the game reads rec->ySquash where the product needs it, after the sin / cos
// of the angles, not into a register at the call).
// w48i: the direction is written into the caller's vector, which is then scaled in place and (streak loop) turned
// into the world position in the same vector: the game has one 16-byte local there.
// h18c: d.z in two steps gives the game's order of the three products (0x18A605-0x18A636, 0x18AA6B-0x18AA78).
// j1v: t is the caller's: with a local per expansion the two loops of 0x18A170 gave t and the by-value result each
// other's slots.
static __forceinline void SphereDirInto(CVec4 &d, CVec4 &t, float yaw, float pitch, const float &ySquash)
{
    t = SinCosPair(yaw, pitch);
    d.z = t.y;
    d.x = t.x * t.w;
    d.y = t.z * ySquash;
    d.z *= t.w;
}

// The fire system's random generator, derived at each use (h9c: a local kept across the function costs a register).
static __forceinline CRandom *FireRng(SFxFireSys *sys)
{
    return (CRandom *)((char *)sys + 0xF0);
}

// The car's three axes, later scaled to the box (0x1E0-0x20F in the game's frame; its y copy is never read).
struct SFxAxes { CVec4 x, y, z; };

// a * w.x + b * w.y + c * w.z, the weights copied first (the game stores all three before the first product,
// 0x18A6FD-0x18A71E).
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

// FUNCTION: 0x0018a170 ?Func18A170@SFxCarRows@@QAEXPAUSFxFireSys@@PBUSFxCarVec30@@PAUCVec4@@@Z
// (j1v 87 -> 0: the sin / cos vector is one variable of the function, handed to both SphereDirInto expansions (8), and the spark
// slot's life read into a local inside the `best` test (0). Older notes: h19c 295 -> 87:
// frame 0x214 as in the game with three separate weight vectors (row a, row b, the skew; one shared `wgt` had cost 32 bytes)
// and `p` at function scope; CombineAxes takes the weights as a vector (x copied first, 0x18A6E0). Left: the slots of the
// trig vector and its copy (game 0x70 -> 0x50, ours 0x50 -> 0x70) and of the loop counters, two jumps to padded loop
// heads, XMM1 / XMM2 in the spark slot scan; 550 forms of the trig helpers, the scan and the locals' scopes: 87.
// h18c 399 -> 295, instruction count = the game's: the axes are one struct, loaded one by one with their product for the box position, the
// box rows are the products and the axes are read back from them; the skew goes into `wgt`; one `out` for velocity
// scale, velocity and the sparks' direction, copied to `vel` after the interval test; CombineAxes; the trig vector is a
// by-value CVec4. Left: nearly only stack slots. Frame 0x1F4 against 0x214: the game keeps p (0x10) apart from wgt (0x30, which
// it shares with TransformPoint's result) and out (0xA0) apart from the row-1 product (0xB0, q2's slot); ours shares p / wgt
// and out / product. No effect: names of ten locals, p / q1 / q2 at function scope, the box set-up as a helper or in a
// block of its own, the world position through a named copy. And XMM1 / XMM2 swapped in the spark slot scan. h16c 427 -> 399:
// the box position reads the matrix rows, not the copies, and the copies are three vectors taken z first (about 900 climbed
// forms; the skew written into `wgt`, whose slot the game uses, is still +6). h14c 525 -> 427: the
// car's axes copied into a three-vector struct and scaled there after the box position (its unread y copy keeps a slot, game
// 0x1E0 / 0x200), the spark count unsigned with a counted loop, `l > 0` with the empty slot in the else, the velocity in two
// steps; ~3,000 forms. Left: frame 0x1E4 against 0x214, the skew in the weights' slot. h12c 596 -> 525: the weights written whole
// for each use, the world position as nested Vec4Add calls (arguments evaluated right to left, as in the game), q1 and
// range1 used again for the sparks, a walked slot pointer; 2,100 climbed forms. Left: frame 0x1C4 against 0x214, the
// skew in the weights' slot, vel copied once more after the interval test. h9c 653 -> 596:the generator derived at each use instead of one local (653 -> 624) and `count` read before the streak index (-> 596); orders of the scalar stores give 590 at best; w53b 653 unchanged: tried (reverted) the box weights and the skew as expression temporaries through a `Vec3Weights(x, y, z)` forceinline helper 671 (temporaries get slots 0x34 / 0x84 / 0x34, the game one slot 0x24 for all three), and ONE named weight vector with all three lanes rewritten at each of its three uses (weights for pa, for centre, the skew) 664 (insns 501 vs 496; the opening 40 instructions then agree with the game's apart from slot addresses: wgt/half/centre at 0x04/0x24/0x74 here, 0x24/0x84/0xB4 in the game, frame 0x1F4 vs 0x214, so two 16-byte locals the game has are still missing); w48i 747 -> 653 (insns 496 = the game's, frame 0x1F4 vs 0x214): the direction is ONE vector written through a reference (SphereDirInto(p, ..), the by-value SphereDir returned a second slot and a copy), scaled in place (`p *= rad`, `out = p * velScale`) and turned into the world position in the same vector (`p = TransformPoint(box, p)`: the game's dword copy lands in the slot the three scalar stores wrote, [esp+0x10]); the sparks loop likewise (`sv`); 747 -> 705 -> 653; `seg->inner = 0` stored before `seg->outer = q2.x` as the game does (747 -> 742); tried: the skew vector reusing wgt's slot as the game seems to (0x24 in both uses) 685 (reverted); `seg->time` moved before the pos stores: no change, VC sinks the time store (xmm2) to just before `v`, the game stores it right after pos[2]; left: frame 0x1F4 vs 0x214 (two 16-byte locals fewer than the game), the wgt/half/centre slots (game wgt 0x24, half 0x84, centre 0xB4), the t-copy slot (game 0x50, ours 0x20), prologue scheduling (the game loads b after the first product; 1.0 is loaded early into xmm4), `l <= 0.0f` in the spark slot scan is `comiss xmm1,[0.0]` in the game and a hoisted xorps register in ours; earlier w45b 762 -> 747 (insns 492, game 496, frame 0x204 vs 0x214): SphereDir / SphereDirOf take ySquash as `const float &` (the game loads rec->ySquash at the product, after the sin / cos; by value it sat in xmm1 across them) and the products are `t.x * t.w`, `t.y * t.w` (762 -> 753 -> 747; the `t.w * t.x` form puts t.x in a register); the guarded statics already match (0x754B74 bits, 0x754B70/6C loads agree); left: the `world` sum (pos + cx + cy + cz) is scheduled after the ax scale in ours, the game stores it (0x134) before; the game's dir `d` shares the low slot 0x10 with the trig arg copy (ours its own 0x180); frame 16 bytes short; hi1/lo1/range constants built in other slots; tried: swapped d.y operands (same score); earlier esc461: CONV_STACK(vecs), conv now SAME (ours took vecs in EAX), 875 -> 858; tried esc461: two scoped wgt temporaries (865), `static float s = PI / 10.0f` (folded, no guard emitted: the game's guarded statics need a non-constant initializer, untried: a const float variable); esc179: RandPointInRange called directly and assigned at all three sites, 917->875)
// NONMATCHING: logic follows the disassembly (frame 0x1c4 vs the game's 0x214, ~490 diff lines, convention and call
// targets agree). The game builds each CVec4 scalar-splat/axis through different stack slots and keeps ~5 more
// 16-byte locals (the ranges' hi/lo and base/scale kept as separate objects, X/Z axes copied out of the matrix);
// the guarded function statics (0x754B70/6C, bits of 0x754B74) are compile-time constants here. Tried: single
// weight vector, SphereDir with a by-value trig struct, hoisting the angle range 1 constants out of the record
// loop, axis locals separate from the matrix. Not tried: per-axis scale helpers (operator*= forms), static guards.
// this=ECX (the car box rows a, b), sys/vecs/v on the stack, ret 0xC; caller CB3EffectsManager::
// UpdateCrashingVehicleEffectsPoints 0x181900. Builds a world-space box from rows a/b and the car basis, fills five
// streak rings with segments on a shell inside it, scatters 1-4 sparks into the fire object's five slots,
// then notifies the track audio. The two function-local floats are guarded statics in the game (0x754B70/6C).
void SFxCarRows::Func18A170(SFxFireSys *sys, const SFxCarVec30 *vecs, CVec4 *v)
{
    CONV_STACK(vecs);           // esc461: the game reads vecs from [ebp+0xc] (ours took it in EAX): 875 -> 858
    const SFxCarBasis *m = (const SFxCarBasis *)vecs;

    // box centre and half extents in car space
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
    box.row[3] = Vec4Add(Vec4Add(Vec4Add(m->pos, ox), oy), oz);
    box.row[0] = axes.x * half.x;
    box.row[1] = axes.y * half.y;
    box.row[2] = axes.z * half.z;
    axes.x = box.row[0];

    CVec4 up;
    up.x = 0.0f; up.y = 1.0f; up.z = 0.0f;

    CVec4 hi1;                          // angle range 1: yaw, pitch, radius-ish
    hi1.x = g_k39BF24; hi1.y = g_k39BF24;   // the game reads pi from the .rdata object 0x39BF24 (esc208)
    axes.y = box.row[1];
    axes.z = box.row[2];
    CVec4 lo1;
    lo1.x = -3.14159274f; lo1.y = 0.0f; lo1.z = 0.0f;   // 0xC0490FDB at 0x3B1874 (3.14159f is 0x40490FD0)
    SFxRandRange range1;
    range1.base = lo1;
    CVec4 hi2;
    hi2.y = 1.0f;
    CVec4 p;                            // a segment's direction, then its world position
    CVec4 q1, q2;
    CVec4 trig;                         // both loops' sin / cos vector (j1v)
    for (int r = 0; r < 5; r++) {
        const SFxCarFireRec *rec = &g_fxCarFireRecs[r];
        int count = rec->count;
        CStreak *streak = (CStreak *)((char *)&g_effectsManager + 0x90 + (rec->streak << 8));
        float inv = 1.0f / (float)(count - 1);
        hi1.z = rec->maxZ;
        range1.scale.v = _mm_sub_ps(hi1.v, lo1.v);
        hi2.x = rec->b30; hi2.z = rec->a20;
        CVec4 lo2;
        lo2.x = rec->b2C; lo2.y = rec->a24; lo2.z = 0.0f - rec->a20;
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
            if (!g_fxFlameTune.m48) {
                if (list->interval > streak->time - seg->time)
                    break;
            }
            CVec4 vel;
            vel.v = out.v;
            seg->pos[0] = p.x;
            seg->pos[1] = p.y;
            seg->pos[2] = p.z;
            seg->time = time;
            float *colour = seg->colour;    // keeps seg->time in front of the three stores, as in Spawn 0x189D50
            colour[0] = vel.x;
            colour[1] = vel.y;
            colour[2] = vel.z;
            seg->alpha = q2.z;
            seg->inner = 0.0f;
            seg->outer = q2.x;
            seg->u = q2.y;
            seg->v = 1.0f;
            list->lastTime = time;
            if (list->next == 0)
                list->next = list->count;
            list->next--;
        }
    }

    // 1-4 free-flying sparks from the box centre
    static float s_pitchLo = g_k39BF24 / 10.0f;         // 0x754B70 (pi/10, from 0x3B1DAC; esc208: was 0.314159f)
    static float s_pitchHi = g_k39BF24 * 2.0f / 5.0f;   // 0x754B6C (2pi/5, from 0x3B1DA8; esc208: was 1.25664f)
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
        float best = 3.40282347e+38f;   // FLT_MAX (0x7F7FFFFF at 0x3B172C; esc208: was 3.40282e+38f)
        SFxFireSlot *pick = 0;
        SFxFireSlot *slot = (SFxFireSlot *)sys;
        for (int j = 0; j < 5; slot++, j++) {
            if (slot->life > 0.0f) {
                float life = slot->life;    // j1v: read again here (VC merges the loads): the game's XMM1 / XMM2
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
    g_trackAudio.Func_1516C0(&m->pos);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
SFxFlameTune g_fxFlameTune = { 22, 16, 0.5f, 2.5f, 0.1f, 0.2f, 0.0f, 0.0f, 0.0f, 0.4f, -1.5f, 0.0f, 0.0f, 0.4f, 0.06f, 0.0f, 1.0f, true, { 0 }, true, { 0 } }; // 0x0041A570
CRandom g_fxRng;                                         // 0x0060E2F0
// ==== end of data ====
