// The camera that goes over from one camera to another (vtable 0x3AA0C4): it asks both for their pose and blends the two over
// a given time. CFlowTimer (at CB3PlayerCameraManager+0x920) is that camera seen from its owner. Its callers ask
// for the curves LINEAR and VERY_SMOOTH, and in a rolling start (race/rollingstartcamerastate.cpp) SMOOTH; the spring curve, with
// its cameras before and after, is never used.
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
#include "core/rdataconst.h"
#include "camera/camerarig.h"           // CCamOut
#include "camera/flowtimercamera.h"
#include "core/vec4.h"
#include "core/maths.h"

// The timer's owner is its CB3PlayerCameraManager.
static inline CB3PlayerCameraManager *OwnerOf(CFlowTimer *t) { return (CB3PlayerCameraManager *)t->owner; }

// The owner's clock without the slow motion (which = 1), or the one that slows down with the game.
static inline float OwnerClock(CFlowTimer *t, int which)
{
    return which ? OwnerOf(t)->m_timeNoSlowMo : OwnerOf(t)->m_time;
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
    __m128 product = _mm_mul_ps(x->v, y->v);
    __m128 turned1 = _mm_shuffle_ps(product, product, 0x39);
    __m128 sum = _mm_add_ss(product, turned1);
    __m128 turned2 = _mm_shuffle_ps(turned1, turned1, 0x39);
    sum = _mm_add_ss(sum, turned2);
    __m128 turned3 = _mm_shuffle_ps(turned2, turned2, 0x39);
    sum = _mm_add_ss(sum, turned3);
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
    float shareB = t;
    float shareA = 1.0f - t;
    float cosine = Dot4(a, b);
    bool neg;
    CVec4 r;
    if (cosine < 0.0f) {
        cosine = 0.0f - cosine;
        neg = true;
    } else {
        neg = false;
    }
    if (cosine < 0.999f) {
        float angle = kHalfPi - ATan2(cosine, Sqrt(1.0f - cosine * cosine));
        float inv = 1.0f / SinSeries(angle);
        shareA = SinSeries(angle * shareA) * inv;
        shareB = SinSeries(angle * t) * inv;
    }
    if (neg)
        shareB = 0.0f - shareB;
    r.x = a->x * shareA + b->x * shareB;
    r.y = a->y * shareA + b->y * shareB;
    r.z = a->z * shareA + b->z * shareB;
    r.w = a->w * shareA + b->w * shareB;
    return r;
}

// FUNCTION: 0x0015d090 ?Start@CFlowTimer@@
// Starts a blend of `seconds` from the camera `from` to the camera `to`; curve: ECameraBlendCurve, mode: ECameraBlendClock.
// The order of the parameters must stay.
void CFlowTimer::Start(int to, int curve, int from, float seconds, int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(to); CONV_STACK(curve);
    this->toState = to;
    this->mode = mode;
    this->fromState = from;
    this->curve = curve;
    this->duration = seconds;
    switch (mode) {
    case BLENDCLOCK_GAME:
        startTime = OwnerClock(this, 0);
        break;
    case BLENDCLOCK_REAL:
        startTime = OwnerClock(this, 1);
        break;
    case BLENDCLOCK_OWN:
        startTime = 0.0f;
        ownTime = 0.0f;
        break;
    }
    CB3PlayerCameraManager *flow = OwnerOf(this);
    flow->m_flags &= ~(1ui64 << from);
    flow = OwnerOf(this);
    if (flow->m_live)
        flow->m_states[10]->Enter(flow->m_context);
    flow->m_flags |= PLAYERFLOW_BLENDING;
}

// Fills one of the timer's pose records: the fields of a CCamOut from +0x10 up (its first 0x10 bytes are not copied).
static __forceinline void CopyPose(char *rec, const CCamOut *src)
{
    CCamOut *d = (CCamOut *)rec;
    d->m_fov = src->m_fov;
    d->m_14 = src->m_14;
    d->quat = src->quat;
    d->pos = src->pos;
    d->m_lens = src->m_lens;
    d->m_44 = src->m_44;
    d->m_48 = src->m_48;
    d->m_4c = src->m_4c;
}

__forceinline bool CFlowTimer::Apply(const CCamOut *out)
{
    CopyPose(startPose, out);
    CopyPose(endPose, out);
    OwnerOf(this)->m_states[toState]->Enter(endPose);
    OwnerOf(this)->m_states[fromState]->m_posed = true;
    OwnerOf(this)->m_states[toState]->m_posed = true;
    if (curve == BLENDCURVE_SPRING) {
        if (!noBefore) {
            CopyPose(beforePose, out);
            OwnerOf(this)->m_states[beforeState]->Enter(beforePose);
            OwnerOf(this)->m_states[beforeState]->m_posed = true;
        }
        if (!noAfter) {
            CopyPose(afterPose, out);
            OwnerOf(this)->m_states[afterState]->Enter(afterPose);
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

// Moves both cameras on by a frame and blends their poses by the share of the time that has gone, eased by `curve`. At the end
// the camera entered becomes the current one (with the spring curve the place still has to come up to it).
__forceinline void CFlowTimer::Update(CCamOut *out, float dt)
{
#define startCam ((CCamOut *)startPose)    // must stay macros, not locals
#define endCam ((CCamOut *)endPose)
    if (mode == BLENDCLOCK_OWN)
        ownTime += dt;
    // How far the blend has come, 0 to 1, and the new pose of the camera entered.
    float now;
    switch (mode) {
    case BLENDCLOCK_GAME:  now = OwnerClock(this, 0); break;
    case BLENDCLOCK_REAL:  now = OwnerClock(this, 1); break;
    case BLENDCLOCK_OWN:   now = ownTime; break;
    }
    float progress = (now - startTime) / duration;
    ((CB3BehaviourCluster *)OwnerOf(this)->m_states[toState])->Update(endCam, dt);
    // The end: its pose is the picture from now on.
    if (progress >= 1.0f) {
        if (curve == BLENDCURVE_SPRING) {
            CVec4 acc;
            acc.x = 0.0f;
            acc.y = 0.0f;
            acc.z = 0.0f;
            CVec4 way;
            way = endCam->pos;
            way -= out->pos;
            CVec4 pull = way * g_camFollowGain;
            const float &len = LengthCall(way);
            CVec4 *vel = (CVec4 *)followVelocityRaw;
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
            out->pos += *(CVec4 *)followVelocityRaw * dt;
        } else {
            out->quat = endCam->quat;
            out->pos = endCam->pos;
        }
        out->m_fov = endCam->m_fov;
        OwnerOf(this)->m_flags |= 1ui64 << toState;
        OwnerOf(this)->LeaveSubState(CAMVIEW_BLEND);
        OwnerOf(this)->m_states[fromState]->m_posed = false;
        OwnerOf(this)->m_states[toState]->m_posed = false;
        return;
    }
    // On the way: ease the share, move the camera that is being left as well, and blend place, turn and field of view.
    float share;    // curve > 3 leaves it unset, in the game too
    switch (curve) {
    case BLENDCURVE_LINEAR:
    case BLENDCURVE_SPRING:
        share = progress;
        break;
    case BLENDCURVE_VERY_SMOOTH: {
        float once = (3.0f - progress * 2.0f) * progress * progress;
        share = (3.0f - once * 2.0f) * once * once;
        break;
    }
    case BLENDCURVE_SMOOTH:
        share = (3.0f - progress * 2.0f) * progress * progress;
        break;
    }
    ((CB3BehaviourCluster *)OwnerOf(this)->m_states[fromState])->Update(startCam, dt);
    if (curve == BLENDCURVE_SPRING)
        TrackPose(&out->pos, dt);
    else
        out->pos = LerpCall(startCam->pos, endCam->pos, share);
    out->quat = QuatSlerp(&startCam->quat, &endCam->quat, share);
    float from = startCam->m_fov;   // must be read only once
    out->m_fov = (endCam->m_fov - from) * share + from;
}
#undef startCam
#undef endCam

// FUNCTION: 0x0015d340 ?Update@CB3BehaviourInterpolate@@
void CB3BehaviourInterpolate::Update(CCamOut *out, float dt)
{
    ((CFlowTimer *)this)->Update(out, dt);
}

// FUNCTION: 0x0015d6c0 ?Elapsed@CFlowTimer@@
float CFlowTimer::Elapsed()
{
    float now;      // unset for a mode outside 0..2, in the game too
    switch (mode) {
    case BLENDCLOCK_GAME:  now = OwnerClock(this, 0); break;
    case BLENDCLOCK_REAL:  now = OwnerClock(this, 1); break;
    case BLENDCLOCK_OWN:   now = ownTime; break;
    }
    return now - startTime;
}

// FUNCTION: 0x0015d730 ?Progress@CFlowTimer@@
float CFlowTimer::Progress()
{
    float now;
    switch (mode) {
    case BLENDCLOCK_GAME:  now = OwnerClock(this, 0); break;
    case BLENDCLOCK_REAL:  now = OwnerClock(this, 1); break;
    case BLENDCLOCK_OWN:   now = ownTime; break;
    }
    return (now - startTime) / duration;
}

// The follow spring's velocity. Must stay a function: it is then read again after a store.
static __forceinline CVec4 &FollowVel(CFlowTimer *t)
{
    return *(CVec4 *)t->followVelocityRaw;
}

// FUNCTION: 0x0015d7c0
// Brings the poses of the cameras before and after up to date (copied from the start and end pose where there is no such
// camera), then damps *pos towards `goal` as a spring with the follow velocity (goal is read uninitialised in the original).
void CFlowTimer::TrackPose(CVec4 *pos, float dt)
{
    if (noBefore)
        CopyPose(beforePose, (CCamOut *)startPose);
    else
        ((CB3BehaviourCluster *)OwnerOf(this)->m_states[beforeState])->Update((CCamOut *)beforePose, dt);
    if (noAfter)
        CopyPose(afterPose, (CCamOut *)endPose);
    else
        ((CB3BehaviourCluster *)OwnerOf(this)->m_states[afterState])->Update((CCamOut *)afterPose, dt);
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
