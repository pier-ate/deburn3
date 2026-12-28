// esc464: callees of PoolCarUpdate's tow link (0x120F30, 0x121051-0x121383): the out-of-line vector helpers
// (operator- 0x11570, operator*= 0x115C0, Normalise 0x11640, TransformPoint 0x13CA0, Dot 0x13C60) as the real
// bodies, TorqueAt 0x106590 (ApplyImpulse 0x1064B0's callee), VelocityAt 0x1066A0 and ContactImpulse2 as the real
// bodies. Same pattern as carbody.wheels.cpp.
#include "common/pin.h"
#include "core/conv.h"
#include "vehicle/playercar.h"
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#include "../../src/app/mathcopies.cpp"
#pragma inline_depth()
#include "vehicle/carentity.h"

// 0x106590 TorqueAt: this in EAX; return slot, point and force on the stack (ret 0xC); the real body.
extern inline __declspec(noinline) void CCarEntity::TorqueAt(CVec4 &out, const CVec4 &point, const CVec4 &force) const   // f1d: COMDAT as in applyforce.cpp
{
    out = Vec4Cross(Vec4Sub(point, GetPosition()), force);
}

// 0x1066A0: this=ECX, return slot=EAX, p on the stack, ret 4; the real body (src/vehicle/rigidbody.cpp).
// h3d: a stand-in with CONV_STACK(p) made the caller's pa / pb escape (slots and an unfolded subps: 0x120F30).
extern inline __declspec(noinline) CVec4 CPlayerCar::VelocityAt(const CVec4 *p) const
{
    CVec4 pos = m_matrix->row[3];
    CVec4 out;
    CVec4 tmp0;
    tmp0 = Vec4Cross(m_angVelocity, Vec4Sub(*p, pos));
    out.v = _mm_add_ps(tmp0.v, *(const __m128 *)&m_velocityX);
    return out;
}

// 0x123000 (playercarphysics.cpp): car=ECX, dt on the stack, ret 4 (was unresolved: an opaque cdecl call).
#include "vehicle/vehiclesim.h"
static float g_crashSink;
void CVehicle::CrashStep(float dt)
{
    CONV_STACK(dt);
    g_crashSink = *(const float *)((const char *)this + 0xBC) * dt;
}
void (CVehicle::*volatile harness_pin_crashstep)(float) = &CVehicle::CrashStep;    // keeps this=ECX (virtual slot 0)

// 0x10F8D0 (entitytable.cpp): a=ECX, b=EAX, six stack arguments, ret 0x18, j in XMM0.
// esc465: the real body (a copy of src/vehicle/entitytable.cpp's, which gets the game's ECX/EAX there); the
// shaped stand-in came out EDX + 7 stack.
#include "traffic/carview.h"
#include <math.h>
struct CImpactBody
{
    char     pad00[0x40];
    CMat3    m_invInertia;              // +0x40
    char     pad70[0x1F0 - 0x70];
    float    m_mass;                    // +0x1F0
    char     pad1F4[0x204 - 0x1F4];
    CMatrix *m_matrix;                  // +0x204
};
static __forceinline CVec4 ImpactSpin(const CImpactBody *b, const CVec4 &r, const CVec4 &n)
{
    CVec4 rxn = Vec4Cross(r, n);
    float x = rxn.x, y = rxn.y, z = rxn.z;
    __m128 pz = _mm_mul_ps(b->m_invInertia.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(b->m_invInertia.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(b->m_invInertia.row[0].v, _mm_load1_ps(&x));
    CVec4 w;
    w.v = _mm_add_ps(_mm_add_ps(px, py), pz);
    return w;
}
static __forceinline CVec4 ImpactAngular(const CImpactBody *b, const CVec4 &r, const CVec4 &n)
{
    CVec4 w = ImpactSpin(b, r, n);
    return Vec4Cross(w, r);
}
float __stdcall ContactImpulse2(CImpactBody *a, CImpactBody *b, const CVec4 *pa, const CVec4 *pb, const CVec4 *vel, const CVec4 *n, float e, CVec4 *out)
{
    CONV_STACK(n);
    __m128 nv = n->v;
    float vn = n->Dot(*vel);
    CVec4 ra = Vec4Sub(*pa, a->m_matrix->row[3]);
    CVec4 rb = Vec4Sub(*pb, b->m_matrix->row[3]);
    CVec4 wa = ImpactSpin(a, ra, *n);
    __m128 wa1 = _mm_shuffle_ps(wa.v, wa.v, 0xC9);
    __m128 ra1 = _mm_shuffle_ps(ra.v, ra.v, 0xD2);
    CVec4 cb = ImpactAngular(b, rb, *n);
    __m128 wa2 = _mm_shuffle_ps(wa1, wa1, 0xC9);
    __m128 ra2 = _mm_shuffle_ps(ra1, ra1, 0xD2);
    CVec4 ca;
    ca.v = _mm_sub_ps(_mm_mul_ps(wa1, ra1), _mm_mul_ps(wa2, ra2));
    CVec4 sum = Vec4Add(cb, ca);
    float num = (e + 1.0f) * vn;
    float denom = sum.Dot(*n) + (1.0f / b->m_mass + 1.0f / a->m_mass);
    float j = (0.0f - num) / denom;
    float mag = 0.0f - fabsf(j);
    out->v = _mm_mul_ps(nv, _mm_load1_ps(&mag));
    return j;
}
