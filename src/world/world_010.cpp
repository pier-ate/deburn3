// Traffic lane tracker (provisional; config/tu_split.csv tu 509, 0x19DFD0-0x19E160). See
// include/world/trafficaxle.h. Placeholder names.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/conv.h"
#include "world/trafficaxle.h"

// v / s with the scale copied before its address is taken (vec4.h's operator*(float) form).
static __forceinline CVec4 Div2Splat(const CVec4 &v, float s)
{
    float t = s;
    CVec4 r;
    r.v = _mm_div_ps(v.v, _mm_load1_ps(&t));
    return r;
}

// The game calls CVec4::Normalise / Dot / Length out of line here: only these forwarding wrappers sit under
// inline_depth(0), the vector maths in the function expand as header inlines.
#pragma inline_depth(0)
static __forceinline void FollowNormalise(CVec4 &v) { v.Normalise(); }
static __forceinline float FollowDot(const CVec4 &a, const CVec4 &b) { return a.Dot(b); }
static __forceinline float FollowLength(const CVec4 &v) { return v.Length(); }
#pragma inline_depth()

// FUNCTION: 0x0019dfd0 (h5p 53 -> MATCH: both divides in one block with a named 2.0 each and the results stored through
// `.v`; dir, point and base are reused for the later values (their slots are the game's); the scaled dir is stored before
// the target is read; the exposed `along` is gone. History: f43j 67 -> 53: CONV_EXPOSE(along) (local-exposure sweep): with the Dot
// result in an exposed variable (the game stores it at [esp+0xc] at 0x19E0B5 and reads it back for the splat)
// `pos - tgt` and the *target load stay below the Dot call and the frame is the game's 0x48. Left: the slots are
// permuted (game pos 0x40 / near 0x20 / rel + tgt 0x30, ours 0x20 / 0x30 / 0x40), the game reloads pos from its
// slot for the subtraction and stores the two 2.0 splat copies to [esp+8] / [esp+0xc] before the first divide
// (ours one slot). No change (53): the splat copy exposed in Div2Splat (near, far, both), both divides in one
// expression, `pos.v = _mm_sub_ps(..)`, pos declared first, pos / near_ exposed; worse: function-scope hf / hn
// floats passed by reference 66, far_ before near_ 83. w60g: the per-call depth toggles are now one wrapper region (FollowNormalise / FollowDot / FollowLength), identical score 67; esc629: the extra 0x10 is the post-subtraction `pos` getting its own slot because
// ours schedules `pos - tgt` (and the *target load) above the Dot call; the game keeps one pos slot and stores tgt into
// rel's slot after the call. No change (67, same code) from: pos through a CVec4 pointer, rel in a block with a raw
// _mm_sub_ps, `#define tgt (*target)`, `const CVec4 &tgt`, an `extern inline` copy of Dot (still hoisted, so LTCG keeps
// treating it as memory-pure); esc397 133 -> 67: the vector maths as header inlines (Vec4Add/Vec4Sub/operator*(float) and a DivSplat-style helper) at inline_depth() with inline_depth(0) before each out-of-line Normalise/Dot/Length (esc392), farSum named first: q1 now stays in BX and the point loads/adds follow the game. Left: frame 0x58 vs 0x48: ours computes `pos - tgt` (and loads *target) before the Dot call into its own slot, the game stores the m_pos copy first and subtracts after the call; the two 2.0 splat copies share one slot in ours (game: [esp+8] near, [esp+0xc] far, both stored before the first divide). Tried esc397: `pos -= tgt` (83: operator-= called out of line), the far divide inline in the Vec4Sub (67), function-scope halfFar/halfNear floats with raw _mm_div_ps (80); older: Vec4Add/DivBy inline helpers under the file-wide inline_depth(0), hand-expanded divide with float locals, sums-before-divisor order, __m128 vs CVec4 locals)
// Slides the axle's position toward the lane centre line: projects it onto the quad's mid-line
// (near edge midpoint to far edge midpoint) and re-places it at the original distance from
// target along the direction from target to that projected point.
void CTrafficAxle::Follow(const CVec4 *target)
{
    unsigned short q0 = m_quad.v[0];
    if (q0 == 0xFFFF)
        return;
    unsigned short q1 = m_quad.v[1];
    if (q1 == 0xFFFF)
        return;
    unsigned short q2 = m_quad.v[2];
    if (q2 == 0xFFFF)
        return;
    unsigned short q3 = m_quad.v[3];
    if (q3 == 0xFFFF)
        return;

    // esc397: the vector maths are header inlines, the CVec4 member calls stay out of line.
    CVec4 point, dir;       // the near edge's midpoint, then the projected point relative to the target
    {
        CVec4 farSum = Vec4Add(m_points[q2], m_points[q3]);
        float farHalf = 2.0f;
        CVec4 farMid;
        farMid.v = Div2Splat(farSum, farHalf).v;
        float nearHalf = 2.0f;
        point.v = Div2Splat(Vec4Add(m_points[q0], m_points[q1]), nearHalf).v;
        dir = Vec4Sub(farMid, point);
    }
    FollowNormalise(dir);
    CVec4 pos;
    pos.v = m_pos.v;
    CVec4 base = Vec4Sub(pos, point);   // the position from the near midpoint, then the target
    float along = FollowDot(dir, base);
    dir = dir * along;
    base.v = target->v;
    CVec4 fromTarget = Vec4Sub(pos, base);
    point = Vec4Sub(Vec4Add(point, dir), base);
    FollowNormalise(point);
    float len = FollowLength(fromTarget);
    dir = Vec4Add(base, point * len);
    m_pos.x = dir.x;
    m_pos.y = dir.y;
    m_pos.z = dir.z;
}
