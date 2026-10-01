// World car entity (provisional; vehicle_002/vehicle_003, 0x1064B0-0x106630).
// Only the fields the decompiled functions touch are named. The four accumulators at +0xF0..+0x12F
// are rigid-body impulse/force sums, cleared and integrated by the physics step.
#ifndef VEHICLE_CARENTITY_H
#define VEHICLE_CARENTITY_H

#include "core/matrix.h"

// CVec4 add/sub/cross are not in core/vec4.h yet (TODO(merge): move them there).
// Accumulating through Vec4Add (`m_force = Vec4Add(m_force, f)`) keeps the store ahead of later
// loads from the same object, as in 0x106500; a direct `m_force.v = _mm_add_ps(...)` lets VC hoist them.
inline CVec4 Vec4Add(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}

inline CVec4 Vec4Sub(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
    r.v = _mm_sub_ps(a.v, b.v);
    return r;
}

// a x b with SSE shuffles: a.yzx * b.zxy - a.zxy * b.yzx (w = 0).
inline CVec4 Vec4Cross(const CVec4 &a, const CVec4 &b)
{
    __m128 a1 = _mm_shuffle_ps(a.v, a.v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(b.v, b.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    CVec4 r;
    r.v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return r;
}

struct CCarEntity
{
    char     pad000[0xBC];
    float    m_speed;                   // +0xBC metres per second
    char     pad0C0[0xF0 - 0xC0];
    CVec4    m_impulse;         // +0xF0
    CVec4    m_angImpulse;      // +0x100
    CVec4    m_force;           // +0x110
    CVec4    m_torque;          // +0x120
    char     pad130[0x204 - 0x130];
    CMatrix *m_matrix;          // +0x204: world matrix (row 3 = position)
    char     pad208[0x1400 - 0x208];
    float    m_throttle;        // +0x1400
    char     pad1404[0x1444 - 0x1404];
    bool     m_boosting;        // +0x1444 (placeholder meaning: clamps throttle to [0.8, 1])
    char     pad1445[0x149C - 0x1445];
    float    m_engineSpeed;     // +0x149C rad/s (x 60/2pi = rpm)
    char     pad14A0[0x14A4 - 0x14A0];
    int      m_engineOff;       // +0x14A4
    char     pad14A8[0x14C8 - 0x14A8];
    int      m_gear;            // +0x14C8

    // Header inline; out-of-line copy at 0x001064B0 (this=ESI, impulse=EAX, point on the stack).
    void ApplyImpulse(const CVec4 &impulse, const CVec4 &point)
    {
        m_impulse = Vec4Add(m_impulse, impulse);
        CVec4 t;
        TorqueAt(t, point, impulse);
        m_angImpulse = Vec4Add(m_angImpulse, t);
    }

    void  ApplyForce(const CVec4 &force, const CVec4 &point);
    void  TorqueAt(CVec4 &out, const CVec4 &point, const CVec4 &force) const;
    // Header inline; out-of-line copy at 0x00106600 (this=ECX, return slot=EAX).
    CVec4 GetPosition() const { return m_matrix->row[3]; }
};

// Per-player slots at 0x0064B380 (stride 0x30); the car pointer is at +0xC (0x64B38C).
struct CPlayerSlot
{
    char        pad00[0xC];
    CCarEntity *car;            // +0x0C
    char        pad10[0x30 - 0x10];
};
extern CPlayerSlot g_playerSlots[];     // 0x0064B380

#endif
