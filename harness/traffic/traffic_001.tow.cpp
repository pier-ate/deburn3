// esc464: callees of PoolCarUpdate's tow link (0x120F30, 0x121051-0x121383): the out-of-line vector helpers
// (operator- 0x11570, operator*= 0x115C0, Normalise 0x11640, TransformPoint 0x13CA0, Dot 0x13C60) as the real
// bodies, TorqueAt 0x106590 as the real body (ApplyImpulse 0x1064B0's callee), VelocityAt 0x1066A0 and
// Func_10F8D0 as stand-ins with the original's conventions. Same pattern as C_vt_003B1188.wheels.cpp.
#include "common/pin.h"
#include "core/conv.h"
#include "vehicle/playercar.h"
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#include "../../src/app/app_001.cpp"
#pragma inline_depth()
#include "vehicle/carentity.h"

// 0x106590 TorqueAt: this in EAX; return slot, point and force on the stack (ret 0xC); the real body.
void CCarEntity::TorqueAt(CVec4 &out, const CVec4 &point, const CVec4 &force) const
{
    out = Vec4Cross(Vec4Sub(point, GetPosition()), force);
}

static CVec4 g_velAtSrc;
// 0x1066A0: this=ECX, return slot=EAX, p on the stack, ret 4.
CVec4 CPlayerCar::VelocityAt(const CVec4 *p) const
{
    CONV_STACK(p);
    CVec4 out;
    out.v = _mm_add_ps(_mm_mul_ps(p->v, g_velAtSrc.v), *(const __m128 *)((const char *)this + 0xB0));
    return out;
}

// 0x123000 (playercarrumble.cpp): car=ECX, dt on the stack, ret 4 (was unresolved: an opaque cdecl call).
struct CVehicle;
static float g_crashSink;
void __fastcall Mvp_CrashParts_123000(CVehicle *car, int, float dt)
{
    CONV_STACK(dt);
    g_crashSink = *(const float *)((const char *)car + 0xBC) * dt;
}
PIN_FUNC(Mvp_CrashParts_123000);        // keeps the declared ECX (an unpinned copy took car in EAX)

// 0x10F8D0 (surfaces.cpp): a=ECX, b=EAX, six stack arguments, ret 0x18, j in XMM0.
struct CImpactBody;
static CVec4 *volatile g_escTow;
float __stdcall Func_10F8D0(CImpactBody *a, CImpactBody *b, const CVec4 *pa, const CVec4 *pb, const CVec4 *vel,
                            const CVec4 *n, float e, CVec4 *out)
{
    // Shaped like the real body (aligned frame, the stack params n and vel read through EDX first), which is
    // what leaves EDX busy and sends b to EAX.
    CONV_STACK(pa); CONV_STACK(pb); CONV_STACK(vel); CONV_STACK(n); CONV_STACK(e); CONV_STACK(out);
    CVec4 t;
    t.v = _mm_mul_ps(n->v, vel->v);
    float dot = t.x + t.y + t.z;
    CVec4 ra;
    ra.v = _mm_sub_ps(pa->v, (*(CMatrix *const *)((const char *)a + 0x204))->row[3].v);
    CVec4 rb;
    rb.v = _mm_sub_ps(pb->v, (*(CMatrix *const *)((const char *)b + 0x204))->row[3].v);
    g_escTow = &ra;
    g_escTow = &rb;
    out->v = _mm_mul_ps(n->v, _mm_set_ps1(dot * e));
    return dot;
}
