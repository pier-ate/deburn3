// The camera that goes over from one camera to another (vtable 0x3AA0C4): it asks both for their pose and blends the two over
// a given time. CFlowTimer (at CB3PlayerCameraManager+0x920) is that camera seen from its owner.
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
#include "camera/camerarig.h"           // CCamOut
#include "camera/flowtimercamera.h"
#include "core/vec4.h"
#include "core/maths.h"

// The timer's owner is its CB3PlayerCameraManager (SFlowView names the fields used here).
static inline CB3PlayerCameraManager *OwnerOf(CFlowTimer *t) { return (CB3PlayerCameraManager *)t->owner; }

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

// HAND-ASM: Criterion's four-lane dot product.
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
// The rotation at the share t between a and b, the shorter way round; nearly equal ones are blended in a straight line.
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
// Starts a blend: i170 / i174 = the camera left and the camera entered, f168 = seconds, i180 = the curve (see Update), mode =
// the clock it counts. The order of the parameters must stay.
void CFlowTimer::Start(int i174, int i180, int i170, float f168, int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(i174); CONV_STACK(i180);
    this->toState = i174;
    this->mode = mode;
    this->fromState = i170;
    *(int *)((char *)this + 0x180) = i180;
    this->duration = f168;
    switch (mode) {
    case 0:
        startTime = OwnerClock(this, 0);
        break;
    case 1:
        startTime = OwnerClock(this, 1);
        break;
    case 2:
        startTime = 0.0f;
        ownTime = 0.0f;
        break;
    }
    CB3PlayerCameraManager *o = OwnerOf(this);
    o->m_flags &= ~(1ui64 << i170);
    o = OwnerOf(this);
    if (o->m_live)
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
    OwnerOf(this)->m_states[toState]->Enter((char *)this + 0x60);
    OwnerOf(this)->m_states[fromState]->m_posed = true;
    OwnerOf(this)->m_states[toState]->m_posed = true;
    if (curve == 2) {
        if (!noBefore) {
            CopyPose(this, 0xB0, out);
            OwnerOf(this)->m_states[beforeState]->Enter((char *)this + 0xB0);
            OwnerOf(this)->m_states[beforeState]->m_posed = true;
        }
        if (!noAfter) {
            CopyPose(this, 0x100, out);
            OwnerOf(this)->m_states[afterState]->Enter((char *)this + 0x100);
            OwnerOf(this)->m_states[afterState]->m_posed = true;
        }
    }
    return true;
}

// FUNCTION: 0x0015d170 ?Prepare@CB3BehaviourInterpolate@@
bool CB3BehaviourInterpolate::Prepare(const CCamOut *out)
{
    return ((CFlowTimer *)this)->Apply(out);
}

// v * s as a bare __m128. Must stay: a sum of such products is then one expression, which CVec4 operators break up.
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

// Mode 2 counts its own clock (ownTime); progress p runs from startTime over duration. The state at toState is asked for the
// end pose (+0x60) every frame. Once p reaches 1 the end pose is taken over (mode-2 shots keep damping the
// position towards it) and the states are released; before that p is eased by curve and the pose is blended from
// the start record (+0x10) towards the end record (+0x60).
__forceinline void CFlowTimer::Update(CCamOut *out, float dt)
{
#define rec10 ((CCamOut *)((char *)this + 0x10))   // must stay macros, not locals
#define rec60 ((CCamOut *)((char *)this + 0x60))
    if (mode == 2)
        ownTime += dt;
    float t;
    switch (mode) {
    case 0:  t = OwnerClock(this, 0); break;
    case 1:  t = OwnerClock(this, 1); break;
    case 2:  t = ownTime; break;
    }
    float p = (t - startTime) / duration;
    ((CB3BehaviourCluster *)OwnerOf(this)->m_states[toState])->Update(rec60, dt);
    if (p >= 1.0f) {
        if (curve == 2) {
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
            // ONLY-MATCHING: a pointer to the temporary, whose place on the stack VC 7.1 leaves alone until the sum
            // below has read it. Other compilers may use it again, so they take the named copy.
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
        OwnerOf(this)->m_flags |= 1ui64 << toState;
        OwnerOf(this)->LeaveSubState(10);
        OwnerOf(this)->m_states[fromState]->m_posed = false;
        OwnerOf(this)->m_states[toState]->m_posed = false;
        return;
    }
    float s;    // curve > 3 leaves it unset, in the game too
    switch (curve) {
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
    ((CB3BehaviourCluster *)OwnerOf(this)->m_states[fromState])->Update(rec10, dt);
    if (curve == 2)
        TrackPose(&out->pos, dt);
    else
        out->pos = LerpCall(rec10->pos, rec60->pos, s);
    out->quat = QuatSlerp(&rec10->quat, &rec60->quat, s);
    float from = rec10->m_10;   // must be read only once
    out->m_10 = (rec60->m_10 - from) * s + from;
}
#undef rec10
#undef rec60

// FUNCTION: 0x0015d340 ?Update@CB3BehaviourInterpolate@@
void CB3BehaviourInterpolate::Update(CCamOut *out, float dt)
{
    ((CFlowTimer *)this)->Update(out, dt);
}

// FUNCTION: 0x0015d6c0 ?Elapsed@CFlowTimer@@
float CFlowTimer::Elapsed()
{
    float t;    // unset for a mode outside 0..2, in the game too
    switch (mode) {
    case 0:  t = OwnerClock(this, 0); break;
    case 1:  t = OwnerClock(this, 1); break;
    case 2:  t = ownTime; break;
    }
    return t - startTime;
}

// FUNCTION: 0x0015d730 ?Progress@CFlowTimer@@
float CFlowTimer::Progress()
{
    float t;
    switch (mode) {
    case 0:  t = OwnerClock(this, 0); break;
    case 1:  t = OwnerClock(this, 1); break;
    case 2:  t = ownTime; break;
    }
    return (t - startTime) / duration;
}

// The follow spring's velocity (+0x150). Must stay a function: it is then read again after a store.
static __forceinline CVec4 &FollowVel(CFlowTimer *t)
{
    return *(CVec4 *)((char *)t + 0x150);
}

// FUNCTION: 0x0015d7c0
// Refreshes the pose records at +0xB0 and +0x100 (copied from +0x10 / +0x60 while their flags are set,
// otherwise asked from the flow's states 0x178 / 0x17C), then damps *pos towards `goal` as a spring
// with the velocity at +0x150 (goal is read uninitialised in the original).
void CFlowTimer::TrackPose(CVec4 *pos, float dt)
{
    if (noBefore)
        CopyPose(this, 0xB0, (CCamOut *)((char *)this + 0x10));
    else
        ((CB3BehaviourCluster *)OwnerOf(this)->m_states[beforeState])->Update((CCamOut *)((char *)this + 0xB0), dt);
    if (noAfter)
        CopyPose(this, 0x100, (CCamOut *)((char *)this + 0x60));
    else
        ((CB3BehaviourCluster *)OwnerOf(this)->m_states[afterState])->Update((CCamOut *)((char *)this + 0x100), dt);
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
    // must stay one __m128 expression, bound to a reference (see ScaleV)
    const CVec4 &sum = CVec4(_mm_add_ps(_mm_add_ps(acc.v, pull.v), ScaleV(-FollowVel(this), g_camFollowDamp)));
    acc = sum;
    FollowVel(this) += acc * dt;
    *pos += FollowVel(this) * dt;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
float g_camFollowGain = 1.0f;                            // 0x003F7204
float g_camFollowDamp = 15.0f;                           // 0x003F7208
// The basis of a Catmull-Rom curve (the camera editor's names have "Catmull" among the blends); nothing reads it.
#include "core/vec4init.h"
CVec4F g_catmullRomK[4] = {                              // 0x00413B40
    CVec4F(-0.5f, 1.5f, -1.5f, 0.5f), CVec4F(1.0f, -2.5f, 2.0f, -0.5f), CVec4F(-0.5f, 0.0f, 0.5f, 0.0f), CVec4F(0.0f, 1.0f, 0.0f, 0.0f),
};
// ==== end of data ====
