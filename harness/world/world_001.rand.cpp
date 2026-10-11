// Real bodies of CRandom::PointInRange (0x17E600) and Vec4InRange (0x17E6E0), copied from
// src/physics/corona.cpp, as callees of SFxFireSys::Spawn (0x189D50).
#include "core/hconst.h"
#include "core/vec4.h"
#include "core/random.h"
#include "physics/corona.h"

CVec4 CRandom::PointInRange(const SFxRandRange *volatile range)
{
    CVec4 v;
    unsigned r1 = Int();
    unsigned r2 = Int();
    unsigned r3 = Int();
    v.x = (float)r3;
    v.y = (float)r2;
    v.z = (float)r1;
    CVec4 s;
    s = v * kRandScale;
    const SFxRandRange *rr = range;
    CVec4 r;
    r.v = _mm_add_ps(rr->base.v, _mm_mul_ps(rr->scale.v, s.v));
    return r;
}

CVec4 CRandom::Vec4InRange(const SFxRandRange *volatile range)
{
    CVec4 v;
    unsigned r1 = Int();
    unsigned r2 = Int();
    unsigned r3 = Int();
    unsigned r4 = Int();
    v.x = (float)r4;
    v.y = (float)r3;
    v.z = (float)r2;
    v.w = (float)r1;
    CVec4 s;
    s = v * kRandScale;
    const SFxRandRange *rr = range;
    CVec4 r;
    r.v = _mm_add_ps(rr->base.v, _mm_mul_ps(rr->scale.v, s.v));
    return r;
}
