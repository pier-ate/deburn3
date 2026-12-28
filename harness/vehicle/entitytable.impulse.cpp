// 0x1205E0 CCarEntity::ApplyImpulseCapped for src/vehicle/entitytable.cpp (w49r): a copy of the matching body in
// src/vehicle/playercarphysics.cpp, so RaceCarRaceCarResponse / VehicleTrafficResponse see the game's convention (this=EAX, impulse=EDI,
// point on the stack, ret 4) instead of a g_tFp stand-in that took the impulse in ECX. Its callees ApplyImpulse
// 0x1064B0 / TorqueAt 0x106590 are the real bodies (applyforce.cpp).
#include "core/defs.h"
#include "core/conv.h"
#include "core/maths.h"
#include "vehicle/carentity.h"

// 0x106590 (copy of applyforce.cpp's body; ApplyImpulse 0x1064B0 is the header inline in carentity.h)
extern inline __declspec(noinline) void CCarEntity::TorqueAt(CVec4 &out, const CVec4 &point, const CVec4 &force) const
{
    out = Vec4Cross(Vec4Sub(point, GetPosition()), force);
}

struct CCarSpinView
{
    char  pad000[0xD0];
    CVec4 m_angVelocity;                         // +0xD0
    char  pad0E0[0x1524 - 0xE0];
    int   m_powerslide;                       // +0x1524 state (1 and 2 take the plain path)
};

#pragma inline_depth(0)
extern inline void CCarEntity::ApplyImpulseCapped(const CVec4 &impulse, const CVec4 &point)
{
    const CCarSpinView *v = (const CCarSpinView *)this;
    CVec4 d = v->m_angVelocity;
    CVec4 t;
    TorqueAt(t, point, impulse);
    bool plain = v->m_powerslide == 2 || v->m_powerslide == 1;
    if (!plain) {
        float spin = d.y;
        __asm fld spin
        __asm fabs
        __asm fstp spin
        MATCH_VOLATILE union { float f; unsigned int u; } s;
        float sa;
        plain = spin > 2.0f && (s.f = d.y, s.u = (s.u & 0xbf800000) | 0x3f800000, sa = s.f,
                                s.f = t.y, s.u = (s.u & 0xbf800000) | 0x3f800000, sa == s.f);
    }
    if (plain)
        m_force.v = _mm_add_ps(m_force.v, impulse.v);
    else
        ApplyImpulse(impulse, point);
}
#pragma inline_depth()
