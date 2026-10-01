// Radial-blur parameter TU (config/tu_split.csv tu 85, 0x458C0-0x45EE0, .CRT$XCU segment 79).
// TODO(merge): include the H1 H2 H3 H5 H4 header-constant headers once include/core has them.
// Not yet attempted: 0x459C0 (the blur set-up, 0x51B bytes; called from 0x1AE620). It calls nine
// helpers with LTCG conventions (0x13E50, 0x40AE0, 0x13CA0, 0x13C10, 0x11570, 0x116A0, 0x115C0,
// 0x36220, 0x328B0) that each need a stand-in with matching register usage first.
#include "render/radialblur.h"

// FUNCTION: 0x000458c0
// Divides v in place and returns a copy (the caller keeps using v: 0x45CD4, then 0x13C10).
CVec4 DivideInPlace(CVec4 &v, float s)
{
    float t = s;
    v.v = _mm_div_ps(v.v, _mm_load1_ps(&t));
    return v;
}

// FUNCTION: 0x00045910
CVec4 CosV(const CVec4 &a)
{
    CVec4 r;
    r.x = CosF(a.x);
    r.y = CosF(a.y);
    r.z = CosF(a.z);
    r.w = CosF(a.w);
    return r;
}
