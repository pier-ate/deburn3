// Traffic lane tracker (provisional; config/tu_split.csv tu 509, 0x19DFD0-0x19E160). See
// include/world/trafficaxle.h. Placeholder names.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "world/trafficaxle.h"

#pragma inline_depth(0)
// FUNCTION: 0x0019dfd0 (NONMATCHING frame 0x58 vs 0x48 and schedule: the game keeps q1 in BX and loads the pooled 2.0 after the four point loads, this build loads it first and re-reads q1 from memory; tried: Vec4Add/DivBy inline helpers (blocked by inline_depth(0)), hand-expanded divide with float locals, sums-before-divisor order, __m128 vs CVec4 locals)
// Slides the axle's position toward the lane centre line: projects it onto the quad's mid-line
// (near edge midpoint to far edge midpoint) and re-places it at the original distance from
// target along the direction from target to that projected point.
void CTrafficAxle::Follow(const CVec4 *target)
{
    unsigned short q0 = m_quad[0];
    if (q0 == 0xFFFF)
        return;
    unsigned short q1 = m_quad[1];
    if (q1 == 0xFFFF)
        return;
    unsigned short q2 = m_quad[2];
    if (q2 == 0xFFFF)
        return;
    unsigned short q3 = m_quad[3];
    if (q3 == 0xFFFF)
        return;

    const CVec4 *pts = m_points;
    __m128 farSum = _mm_add_ps(pts[q2].v, pts[q3].v);
    __m128 nearSum = _mm_add_ps(pts[q0].v, pts[q1].v);
    float halfA = 2.0f;
    float halfB = 2.0f;
    __m128 near_ = _mm_div_ps(nearSum, _mm_load1_ps(&halfB));
    __m128 far_ = _mm_div_ps(farSum, _mm_load1_ps(&halfA));
    CVec4 dir;
    dir.v = _mm_sub_ps(far_, near_);
    dir.Normalise();
    CVec4 pos;
    pos.v = m_pos.v;
    CVec4 rel;
    rel.v = _mm_sub_ps(pos.v, near_);
    float along = dir.Dot(rel);
    __m128 tgt = target->v;
    pos.v = _mm_sub_ps(pos.v, tgt);
    CVec4 toward;
    float s = along;
    toward.v = _mm_sub_ps(_mm_add_ps(near_, _mm_mul_ps(dir.v, _mm_load1_ps(&s))), tgt);
    toward.Normalise();
    float len = pos.Length();
    float s2 = len;
    CVec4 result;
    result.v = _mm_add_ps(tgt, _mm_mul_ps(toward.v, _mm_load1_ps(&s2)));
    m_pos.x = result.x;
    m_pos.y = result.y;
    m_pos.z = result.z;
}
#pragma inline_depth()
