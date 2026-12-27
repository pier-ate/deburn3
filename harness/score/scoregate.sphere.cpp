// Stand-in for 0x1B0500 SegmentHitsSphere (cg1 math/intersection): sphere in EAX, segment in ECX, a leaf
// that uses XMM0-7 and calls the out-of-line CVec4::Dot (0x13C60).
#include "score/scoregate.h"

int SegmentHitsSphere(const CMoveSegment *seg, const CVec4 *sphere)
{
    CVec4 c, to, from;
    c.v = sphere->v;
    float r2 = sphere->w;
    to.v = seg->to.v;
    from.v = seg->from.v;
    float dTo = LengthSq(Vec4Sub(c, to));
    CVec4 cf = Vec4Sub(c, from);
    r2 *= r2;
    float dFrom = LengthSq(cf);
    if (dTo <= r2)
        return dFrom <= r2 ? 2 : 1;
    if (dFrom <= r2)
        return 1;
    CVec4 dir = Vec4Sub(to, from);
    float t = cf.Dot(dir) / LengthSq(dir);
    if (t < 0.0f || t > 1.0f)
        return 0;
    CVec4 p = Vec4Sub(Vec4Add(from, dir * t), c);
    if (p.Dot(p) <= r2)
        return 1;
    return 0;
}
