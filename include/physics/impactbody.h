// The two-body impulse 0x10F8D0 (src/vehicle/vehicle_r370.cpp) and what it reads of a body.
#ifndef PHYSICS_IMPACTBODY_H
#define PHYSICS_IMPACTBODY_H

// CMat3 comes from traffic/carview.h, which has no include guard: include it first.

// The world-space inverse inertia rows at +0x40, the mass at +0x1F0 and the body matrix pointer at +0x204
// (the same layout as CImpulseBody in C_vt_003B1108.cpp).
struct CImpactBody
{
    char     pad00[0x40];
    CMat3    m_invInertia;              // +0x40
    char     pad70[0x1F0 - 0x70];
    float    m_mass;                    // +0x1F0
    char     pad1F4[0x204 - 0x1F4];
    CMatrix *m_matrix;                  // +0x204
};

float __stdcall Func_10F8D0(CImpactBody *a, CImpactBody *b, const CVec4 *pa, const CVec4 *pb, const CVec4 *vel, const CVec4 *n, float e, CVec4 *out);   // 0x0010F8D0

#endif
