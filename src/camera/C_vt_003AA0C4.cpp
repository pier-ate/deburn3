// The player-flow timer at CPlayerFlow+0x920 and its neighbours (config/tu_split.csv tu 445,
// 0x15CDF0-0x15DA10, vtable 0x3AA0C4).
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
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "race/playerflow.h"
#include "core/conv.h"
#include "core/rdataconst.h"            // g_k39A25C
#include "camera/C_vt_003A93D0.h"       // CCamOut
#include "camera/flowtimercamera.h"
#include "core/vec4.h"
#include "core/maths.h"

// The timer's owner is its CPlayerFlow (SFlowView names the fields used here).
static inline CPlayerFlow *OwnerOf(CFlowTimer *t) { return (CPlayerFlow *)t->owner; }

// +0xC28 / +0xC2C of the owner: the two clocks the modes 0 and 1 count from.
static inline float OwnerClock(const CFlowTimer *t, int which)
{
    return *(float *)(t->owner + 0xC28 + which * 4);
}

// Sine by its Taylor series (the game's own, inlined at each use).
static inline float SinSeries(float x)
{
    float x2 = x * x;
    float p = x2 * 1.58969102e-10f;
    p = p - 2.50507597e-08f;
    p = p * x2;
    p = p + 2.75573143e-06f;
    p = p * x2;
    p = p - 0.000198412701f;
    p = p * x2;
    p = p + 0.00833333377f;
    p = p * x2;
    p = p - 0.166666672f;
    return p * (x2 * x) + x;
}

// HAND-ASM: Criterion's four-lane dot product (it names both pointers, so they live in ESI/EDI).
static inline float Dot4(const CVec4 *x, const CVec4 *y)
{
#if defined(_M_IX86)
    float r;
    __asm {
        mov     esi, x
        mov     edi, y
        movaps  xmm0, [esi]
        mulps   xmm0, [edi]
        movaps  xmm1, xmm0
        shufps  xmm1, xmm1, 0x39
        addss   xmm0, xmm1
        shufps  xmm1, xmm1, 0x39
        addss   xmm0, xmm1
        shufps  xmm1, xmm1, 0x39
        addss   xmm0, xmm1
        movss   r, xmm0
    }
    return r;
#else
    __m128 m = _mm_mul_ps(x->v, y->v);
    __m128 r1 = _mm_shuffle_ps(m, m, 0x39);
    __m128 sum = _mm_add_ss(m, r1);
    __m128 r2 = _mm_shuffle_ps(r1, r1, 0x39);
    sum = _mm_add_ss(sum, r2);
    __m128 r3 = _mm_shuffle_ps(r2, r2, 0x39);
    sum = _mm_add_ss(sum, r3);
    float r;
    _mm_store_ss(&r, sum);
    return r;
#endif
}

// FUNCTION: 0x0015cdf0 ?QuatSlerp@@YA?AUCVec4@@PBU1@0M@Z
CVec4 QuatSlerp(const CVec4 *a, const CVec4 *b, float t)
{
    CONV_STACK(a);
    CONV_STACK(b);
    float w1 = t;
    float w0 = 1.0f - t;
    float d = Dot4(a, b);
    bool neg;
    CVec4 r;
    if (d < 0.0f) {
        d = 0.0f - d;
        neg = true;
    } else {
        neg = false;
    }
    if (d < 0.999f) {
        float ang = g_k39A25C - ATan2(d, Sqrt(1.0f - d * d));
        float inv = 1.0f / SinSeries(ang);
        w0 = SinSeries(ang * w0) * inv;
        w1 = SinSeries(ang * t) * inv;
    }
    if (neg)
        w1 = 0.0f - w1;
    r.x = a->x * w0 + b->x * w1;
    r.y = a->y * w0 + b->y * w1;
    r.z = a->z * w0 + b->z * w1;
    r.w = a->w * w0 + b->w * w1;
    return r;
}

// FUNCTION: 0x0015d090 ?Start@CFlowTimer@@
// esc663: stack parameters first, mode last (the caller's evaluation order, see include/race/playerflow.h).
void CFlowTimer::Start(int i174, int i180, int i170, float f168, int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(i174); CONV_STACK(i180);
    this->i174 = i174;
    this->mode = mode;
    this->i170 = i170;
    *(int *)((char *)this + 0x180) = i180;
    this->f168 = f168;
    switch (mode) {
    case 0:
        f164 = OwnerClock(this, 0);
        break;
    case 1:
        f164 = OwnerClock(this, 1);
        break;
    case 2:
        f164 = 0.0f;
        f16C = 0.0f;
        break;
    }
    CPlayerFlow *o = OwnerOf(this);
    o->m_flags &= ~(1ui64 << i170);
    o = OwnerOf(this);
    if (o->m_c44)
        o->m_states[10]->Enter(o->m_context);
    o->m_flags |= PLAYERFLOW_FLAG_400;
}

// The timer's pose record at +off: the fields of a CCamOut from +0x10 up (its first 0x10 bytes are not copied).
static __forceinline void CopyPose(CFlowTimer *t, int off, const CCamOut *src)
{
    CCamOut *d = (CCamOut *)((char *)t + off);
    d->m_10 = src->m_10;
    d->m_14 = src->m_14;
    d->quat = src->quat;
    d->pos = src->pos;
    d->m_40 = src->m_40;
    d->m_44 = src->m_44;
    d->m_48 = src->m_48;
    d->m_4c = src->m_4c;
}

__forceinline bool CFlowTimer::Apply(const CCamOut *out)
{
    CopyPose(this, 0x10, out);
    CopyPose(this, 0x60, out);
    OwnerOf(this)->m_states[i174]->Enter((char *)this + 0x60);
    OwnerOf(this)->m_states[i170]->m_04 = true;
    OwnerOf(this)->m_states[i174]->m_04 = true;
    if (i180 == 2) {
        if (!b188) {
            CopyPose(this, 0xB0, out);
            OwnerOf(this)->m_states[i178]->Enter((char *)this + 0xB0);
            OwnerOf(this)->m_states[i178]->m_04 = true;
        }
        if (!b189) {
            CopyPose(this, 0x100, out);
            OwnerOf(this)->m_states[i17c]->Enter((char *)this + 0x100);
            OwnerOf(this)->m_states[i17c]->m_04 = true;
        }
    }
    return true;
}

// FUNCTION: 0x0015d170 ?V02@CFlowTimerCamera@@
bool CFlowTimerCamera::V02(const CCamOut *out)
{
    return ((CFlowTimer *)this)->Apply(out);
}

// v * s as a bare __m128, so that a sum of such products stays one expression tree. VC copies a product it still
// needs to a second register (`mulps xmm2,xmm0; movaps xmm3,xmm2`) only inside a tree; CVec4 operators break it up.
static __forceinline __m128 ScaleV(const CVec4 &v, float s)
{
    float t = s;
    return _mm_mul_ps(v.v, _mm_load1_ps(&t));
}

// The same through the factor's own slot (a call result bound to a reference), without another copy of it.
static __forceinline __m128 ScaleByRef(const CVec4 &v, const float &s)
{
    return _mm_mul_ps(v.v, _mm_load1_ps(&s));
}

// The game calls CVec4::Length (0x13C10) and CVec4::operator- (0x11570) out of line here.
#pragma inline_depth(0)
static __forceinline float LengthCall(const CVec4 &v) { return v.Length(); }
#pragma inline_depth()

// (i1p 29 -> MATCH: the force sum as one __m128 tree (ScaleV / ScaleByRef), Length's
// result bound to a reference and used from its own slot, operator-'s result read through a pointer to the temporary.
// Earlier notes: h15a 29 in the harness AND in the link (was 26 / 68): the real CVec4::Length and
// operator- instead of the Vec4LengthPlain / Vec4NegPlain stand-ins, of which the second had no definition in the link. Left: the negated
// vector is read from its slot where the game reads it through EAX, and the order of the two products. ~85 forms: a plain `float len` 80,
// two `acc +=` 102, `pl.v = _mm_mul_ps(pull.v, splat of len)` drops the second len slot but scores 31; h9a 37 -> 26: the sum bound to a const reference before it is assigned (as a plain local 37); left: Length's result copied to a second slot, neg*damp multiplied in place where the game copies it to XMM2 (the same copy as in 0x15D7C0); tried: 40 combinations of scale helpers (by reference, copy first, splat first, out parameter); h5a 37: TrackPose's spring form (74 -> 15 there) and a hill climb score 37-131 here. Structure, calls and all arms agree; pilotA: Length/neg/Lerp now out of line via Vec4*Plain stand-ins (esc174: driver stand-ins are COMDATs with the originals' bodies, 195 -> 171; acc as Vec4Add(Vec4Add(acc, pull*len), neg*damp) with pull/len locals: 125; left: the game calls Length before Neg, ours after (LTCG sinks the COMDAT call), and keeps neg*damp in XMM2 instead of a slot) and rec10/rec60 macros (R3b) fixed the prologue, remaining: frame 0x44 vs 0x34 and spill order of the acc expression; keeps the constant 2 (i180 / mode compares) in EDI and addresses rec60/rec10 by lea at use, ours hoists them into ESI/EDI; frame 0x44 vs 0x34; tried: -inlT20/-inlfcsw10 link thresholds (broke the matched Apply), pinned Update (this=ECX, stack args); esc541 121 -> 37: the tail's rec10->m_10 loaded once (`from`, 104); the Length stand-in writes a global (the game keeps Length before the opaque Neg call: callers treat 0x13C10 as memory-writing, 66); `out->pos += *(this+0x150) * dt` through a second access path (the game reloads vel after `*vel += acc`, 47); vel declared after len (lea at the Neg push, 39); LeaveSubState's real body in the driver (ESI/EDI order, 37); left: dt loaded early into XMM3 and an extra len slot copy before the pull*len splat (the game keeps neg*damp in XMM2); `pull * Length(d)` inline 79, a named damp local 104 (before the Length fix); f9b: `pull * Vec4LengthPlain(d)` as the argument again, after the Length fix: Neg is then called first (79); the game stores Length's result straight into the scale temporary's slot (ours copies len slot -> same slot) and loads pull and dt late; f42g (rocallee READONLY-WRITES on the Length stand-in is esc541's deliberate sink store, left): a `__m128 pl = (pull * Vec4LengthPlain(d)).v` temporary before the Neg call reproduces the game's direct store of Length's result into operator*'s scale slot before the call with the mulps sunk after it, but every sum form around it is worse than 37 because dt's load and splat then move up to the Neg return: 3-sum of __m128 / two `acc.v = add` / `acc += CVec4(pl)` 94, Vec4Add over CVec4(pl) 39, nd inline or a CVec4 nd 56, the whole `(..) * dt` as intrinsics 61, `CVec4 pl` named 116, two `acc +=` statements 130)
// Mode 2 counts its own clock (f16C); progress p runs from f164 over f168. The state at i174 is asked for the
// end pose (+0x60) every frame. Once p reaches 1 the end pose is taken over (mode-2 shots keep damping the
// position towards it) and the states are released; before that p is eased by i180 and the pose is blended from
// the start record (+0x10) towards the end record (+0x60).
__forceinline void CFlowTimer::Update(CCamOut *out, float dt)
{
#define rec10 ((CCamOut *)((char *)this + 0x10))   // R3b: no named copy (the game addresses them at use)
#define rec60 ((CCamOut *)((char *)this + 0x60))
    if (mode == 2)
        f16C += dt;
    float t;
    switch (mode) {
    case 0:  t = OwnerClock(this, 0); break;
    case 1:  t = OwnerClock(this, 1); break;
    case 2:  t = f16C; break;
    }
    float p = (t - f164) / f168;
    ((C_vt_003A93D0 *)OwnerOf(this)->m_states[i174])->V04(rec60, dt);
    if (p >= 1.0f) {
        if (i180 == 2) {
            CVec4 acc;
            acc.x = 0.0f;
            acc.y = 0.0f;
            acc.z = 0.0f;
            CVec4 d;
            d = rec60->pos;
            d -= out->pos;
            CVec4 pull = d * g_camFollowGain;
            const float &len = LengthCall(d);
            CVec4 *vel = (CVec4 *)((char *)this + 0x150);
#if defined(_M_IX86) && _MSC_VER < 1400
            // The game reads operator-'s result through the returned pointer: a pointer to the temporary, whose
            // slot VC 7.1 leaves alone until the sum below has read it. Other compilers (the PC port is x86 too) may
            // reuse the slot, so they take the named copy.
#pragma inline_depth(0)
            const CVec4 *back = &(-*vel);
#pragma inline_depth()
#else
            CVec4 back_ = -*vel;
            const CVec4 *back = &back_;
#endif
            const CVec4 &sum = CVec4(_mm_add_ps(_mm_add_ps(acc.v, ScaleByRef(pull, len)), ScaleV(*back, g_camFollowDamp)));
            acc = sum;
            acc *= dt;
            *vel += acc;
            out->pos += *(CVec4 *)((char *)this + 0x150) * dt;
        } else {
            out->quat = rec60->quat;
            out->pos = rec60->pos;
        }
        out->m_10 = rec60->m_10;
        OwnerOf(this)->m_flags |= 1ui64 << i174;
        OwnerOf(this)->LeaveSubState(10);
        OwnerOf(this)->m_states[i170]->m_04 = false;
        OwnerOf(this)->m_states[i174]->m_04 = false;
        return;
    }
    float s;    // esc635: i180 > 3 leaves it unset; the game's default (ja 0x15D60B) reads [esp+0x18] unset too
    switch (i180) {
    case 0:
    case 2:
        s = p;
        break;
    case 1: {
        float q = (3.0f - p * 2.0f) * p * p;
        s = (3.0f - q * 2.0f) * q * q;
        break;
    }
    case 3:
        s = (3.0f - p * 2.0f) * p * p;
        break;
    }
    ((C_vt_003A93D0 *)OwnerOf(this)->m_states[i170])->V04(rec10, dt);
    if (i180 == 2)
        TrackPose(&out->pos, dt);
    else
        out->pos = LerpCall(rec10->pos, rec60->pos, s);
    out->quat = QuatSlerp(&rec10->quat, &rec60->quat, s);
    float from = rec10->m_10;   // esc541: loaded once into a register (game 0x15D683)
    out->m_10 = (rec60->m_10 - from) * s + from;
}
#undef rec10
#undef rec60

// FUNCTION: 0x0015d340 ?V04@CFlowTimerCamera@@
void CFlowTimerCamera::V04(CCamOut *out, float dt)
{
    ((CFlowTimer *)this)->Update(out, dt);
}

// FUNCTION: 0x0015d6c0 ?Elapsed@CFlowTimer@@
float CFlowTimer::Elapsed()
{
    float t;    // mode outside 0..2 reads the stack slot (the game's uninitialised local)
    switch (mode) {
    case 0:  t = OwnerClock(this, 0); break;
    case 1:  t = OwnerClock(this, 1); break;
    case 2:  t = f16C; break;
    }
    return t - f164;
}

// FUNCTION: 0x0015d730 ?Progress@CFlowTimer@@
float CFlowTimer::Progress()
{
    float t;
    switch (mode) {
    case 0:  t = OwnerClock(this, 0); break;
    case 1:  t = OwnerClock(this, 1); break;
    case 2:  t = f16C; break;
    }
    return (t - f164) / f168;
}

// The follow spring's velocity (+0x150), addressed anew at each use: the game reloads it after the store.
static __forceinline CVec4 &FollowVel(CFlowTimer *t)
{
    return *(CVec4 *)((char *)t + 0x150);
}

// FUNCTION: 0x0015d7c0 (i1p 15 -> MATCH: the sum as one __m128 tree with ScaleV, bound to a const reference before it is
// assigned. Earlier notes: h9a unchanged, 15 forms of the damped sum (const references as in 0x15D340: 16+) and every
// one-step edit; h5a 74 -> 15: the velocity through an accessor at each use (a pointer or reference
// local 50), both force terms in one Vec4Add nest, `vel += acc * dt`. Left: the game copies the damping term to another
// register (`movaps xmm3,xmm2` after its mulps; 0x15D340 has the same copy), ours has no copy; about 900 builds
// (h5a: hill climb over statement order, scale and sum spellings, named / array / helper damping terms). Earlier: convention, pose copies and both vcalls match; the spring maths schedules differently: the game computes goal-pos with goal first, stores the gain/len splat temps early but multiplies d*gain*len after -vel*damp, ours multiplies d*gain first; goal is the game's uninitialised aligned local at [esp+0x30]; m27: `s = d * gain; s *= len` (scaled in place) 70 -> 47 diff lines, the multiplies now come after -vel*damp as in the game; left: dt is hoisted into XMM5 (game reads [ebp+0xc] twice, late) and the final adds pair differently; tried: sub intrinsic vs d=goal;d-=*pos, d scaled in place, -vel*damp first as a named local (57-58); f10b (score 74): the game also RELOADS *vel right after storing it (`movaps [eax],xmm1; movaps xmm1,[eax]`) and puts both dt splats in one slot [esp+0x1c]; `*vel += acc * dt` 73 (same rows, not kept), a `CVec4 step = *vel; step *= dt` copy 88 (dword copy)) ?TrackPose@CFlowTimer@@
// f42b (74 holds): `*pos += (*vel += acc) * dt` 88, a named copy of operator+='s returned value 88, *vel read
// through a second access path 89, the damped term as a named local before the gain term 104 (also with d scaled
// in place), one sum expression 137. The reload after the *vel store is not the by-value return of operator+=.
// Refreshes the pose records at +0xB0 and +0x100 (copied from +0x10 / +0x60 while their flags are set,
// otherwise asked from the flow's states 0x178 / 0x17C), then damps *pos towards `goal` as a spring
// with the velocity at +0x150 (goal is read uninitialised in the original).
void CFlowTimer::TrackPose(CVec4 *pos, float dt)
{
    if (b188)
        CopyPose(this, 0xB0, (CCamOut *)((char *)this + 0x10));
    else
        ((C_vt_003A93D0 *)OwnerOf(this)->m_states[i178])->V04((CCamOut *)((char *)this + 0xB0), dt);
    if (b189)
        CopyPose(this, 0x100, (CCamOut *)((char *)this + 0x60));
    else
        ((C_vt_003A93D0 *)OwnerOf(this)->m_states[i17c])->V04((CCamOut *)((char *)this + 0x100), dt);
    CVec4 acc;
    acc.x = 0.0f;
    acc.y = 0.0f;
    acc.z = 0.0f;
    CVec4 goal;
    CVec4 d;
    d = goal;
    d -= *pos;
    float len = d.Length();
    CVec4 pull = d * g_camFollowGain;
    pull *= len;
    // One __m128 expression: the game keeps the damping product in a temporary of the tree (see ScaleV).
    const CVec4 &sum = CVec4(_mm_add_ps(_mm_add_ps(acc.v, pull.v), ScaleV(-FollowVel(this), g_camFollowDamp)));
    acc = sum;
    FollowVel(this) += acc * dt;
    *pos += FollowVel(this) * dt;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
float g_camFollowGain = 1.0f;                            // 0x003F7204
float g_camFollowDamp = 15.0f;                           // 0x003F7208
// (q38x) The basis of a Catmull-Rom curve (the camera editor's names have "Catmull" among the blends); nothing reads it.
#include "core/vec4init.h"
CVec4F g_catmullRomK[4] = {                              // 0x00413B40
    CVec4F(-0.5f, 1.5f, -1.5f, 0.5f), CVec4F(1.0f, -2.5f, 2.0f, -0.5f), CVec4F(-0.5f, 0.0f, 0.5f, 0.0f), CVec4F(0.0f, 1.0f, 0.0f, 0.0f),
};
// ==== end of data ====
