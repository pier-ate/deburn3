// Real bodies of RandPointInRange (0x17E600) and RandVec4InRange (0x17E6E0), copied from
// src/fx/effectsmanager.cpp, as callees of the functions of world/vehiclefire.cpp. That file stands in front in the game too:
// HARNESS-ORDER: link-first
#include "core/consts/randomconsts.h"
#include "core/vec4.h"
#include "core/random.h"
#include "fx/effectsmanager.h"

extern inline CVec4 __stdcall RandPointInRange(CRandom *rng, const SFxRandRange *volatile range)
{
    CVec4 v;
    unsigned r1 = rng->Int();
    unsigned r2 = rng->Int();
    unsigned r3 = rng->Int();
    v.x = (float)r3;
    v.y = (float)r2;
    v.z = (float)r1;
    CVec4 s = v * krRandomIntToUnit;
    const SFxRandRange *rr = range;
    CVec4 r;
    r.v = _mm_add_ps(rr->base.v, _mm_mul_ps(rr->scale.v, s.v));
    return r;
}

extern inline CVec4 __stdcall RandVec4InRange(CRandom *rng, const SFxRandRange *volatile range)
{
    CVec4 v;
    unsigned r1 = rng->Int();
    unsigned r2 = rng->Int();
    unsigned r3 = rng->Int();
    unsigned r4 = rng->Int();
    v.x = (float)r4;
    v.y = (float)r3;
    v.z = (float)r2;
    v.w = (float)r1;
    CVec4 s;
    s = v * krRandomIntToUnit;
    const SFxRandRange *rr = range;
    CVec4 r;
    r.v = _mm_add_ps(rr->base.v, _mm_mul_ps(rr->scale.v, s.v));
    return r;
}
