// Traffic lane trackers (provisional; config/tu_split.csv tu 508, 0x19DBF0-0x19DFD0). See
// include/world/trafficaxle.h. Placeholder names.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"

const float krMaxScriptDistance = 1000.0f;

#include "core/consts/smallranges.h"
#include "core/consts/oldnames.h"
#include "world/trafficaxle.h"
#include "traffic/trafficcar.h"
#include "core/conv.h"

// The file's own constants, in the game's order (row 507 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants507(float r) { return r * krMaxScriptDistance; }

inline CB3TrafficVehicle *GetTrafficDriver(unsigned char index)
{
    if (index == 0xFF)
        return 0;
    return &g_trafficDrivers[index];
}

// FUNCTION: 0x0019dbf0
void CTrafficAxle::Attach(const CB3TrafficVehicle *driver)
{
    const SScriptedLane *scripted = (const SScriptedLane *)driver->m_10c;
    if (scripted) {
        m_path = scripted->path;
    } else {
        m_path = driver->m_route->m_path;
    }
    m_driver = driver->m_index;
    m_pos.w = driver->m_120;
    m_points = GetTrafficPath(m_path)->curve.m_table->points;
    m_point = -1;
    Advance();
}

// FUNCTION: 0x0019dc60 (MATCH: the scripted lane read through driver->m_10c again in the branch, which keeps
// Keeps the axle on its lane: while on the path, steps to the next point when the probe misses; when off
// the path, searches back (up to 10 points) from the driver's position for the quad under the car.
bool CTrafficAxle::Advance()
{
    unsigned char noPath = 0xFF;
    if (m_path == noPath)
        return false;
    CTrafficPath *path = &g_trafficPaths[m_path];
    if (m_point >= 0) {
        if (Probe())
            return true;
        if (m_point < path->curve.m_table->count - 2) {
            m_point++;
            m_quad.v[0] = m_quad.v[2];
            m_quad.v[1] = m_quad.v[3];
            m_quad.v[2] = path->curve.m_table->edges[m_point + 1].left;
            m_quad.v[3] = path->curve.m_table->edges[m_point + 1].right;
            if (Probe())
                return true;
        }
        m_point = -1;
        return false;
    }

    CB3TrafficVehicle *driver = GetTrafficDriver(m_driver);
    int point;
    CTrafficPath *startPath;
    const SScriptedLane *scriptedLane = (const SScriptedLane *)driver->m_10c;
    if (driver->m_10c) {
        point = ((const SScriptedLane *)driver->m_10c)->point;
        startPath = ((const SScriptedLane *)driver->m_10c)->path == noPath ? 0 : &g_trafficPaths[scriptedLane->path];
    } else {
        point = (int)driver->m_route->m_30;
        startPath = driver->m_route->m_path == noPath ? 0 : &g_trafficPaths[driver->m_route->m_path];
    }
    m_dir = driver->m_matrix.row[1];
    int lowestPoint = point - 10;
    m_quad.v[0] = startPath->curve.m_table->edges[point + 1].left;
    m_quad.v[1] = startPath->curve.m_table->edges[point + 1].right;
    for (; point >= 0 && point >= lowestPoint; point--) {
        m_quad.v[2] = m_quad.v[0];
        m_quad.v[3] = m_quad.v[1];
        m_quad.v[0] = startPath->curve.m_table->edges[point].left;
        m_quad.v[1] = startPath->curve.m_table->edges[point].right;
        if (Probe()) {
            m_path = startPath->m_47;
            m_point = point;
            return true;
        }
    }
    m_point = -1;
    return false;
}

// FUNCTION: 0x0019ddf0 (MATCH i5v 9 -> 0: the harness's IntersectSegmentTriangle kept seg and v0; with its real body linked the
// corners loaded b, d, a, c match, the one order of 24 that does. i4v 17 -> 9: the across sum and its first edge bound to
// const references (one expression tree). h13c 25 -> 17: the upward offset bound to a const reference first. Left: the edge sums'
// XMM homes and load order (1,384 climbed forms unchanged). h10c: 25 at best after 118 forms (the two probe ends through inlines x the edge sums); h5p 39 -> 25: seg, hit, pos declared in that order, corners loaded d,a,c,b, two edges named, the whole position written back from p. History; tried: pos/p/seg/normal/offset declaration orders, pointer order d,a,b,c and d,c,b,a, seg[1] first, in-place normal, p-copy removed, seg as two CVec4s, float t/u/v hoisted; suspect: XMM allocation of pos (game XMM3, ours XMM2) and the scalar operator*(float) temp slot 0xC vs ours 0x10; best score 74)
// Intersects a vertical probe, 10 up to 10 down along m_dir, with the two triangles of the current
// quad; on a hit, snaps the height and takes the quad's normal.
bool CTrafficAxle::Probe()
{
    float t;
    const CVec4 *a = &m_points[m_quad.v[0]];
    const CVec4 *b = &m_points[m_quad.v[1]];
    const CVec4 *c = &m_points[m_quad.v[2]];
    const CVec4 *d = &m_points[m_quad.v[3]];
    CVec4 seg[2];
    bool hit;
    CVec4 pos;
    pos.v = m_pos.v;
    const CVec4 &up = m_dir * 10.0f;
    seg[0] = Vec4Add(pos, up);
    seg[1] = Vec4Add(pos, m_dir * -10.0f);
    {
        float u, v;
        hit = IntersectSegmentTriangle(seg, a, b, c, &t, &u, &v);
        if (!hit)
            hit = IntersectSegmentTriangle(seg, c, b, d, &t, &u, &v);
    }
    if (hit) {
        float offset = t * -20.0f;
        offset += 10.0f;
        __m128 vb = b->v;
        __m128 vd = d->v;
        __m128 va = a->v;
        __m128 vc = c->v;
        const CVec4 &edgeBD = CVec4(_mm_sub_ps(vd, vb));
        const CVec4 &across = CVec4(_mm_add_ps(_mm_sub_ps(vc, va), edgeBD.v));
        CVec4 along;
        along.v = _mm_add_ps(_mm_sub_ps(va, vb), _mm_sub_ps(vc, vd));
        CVec4 normal = Vec4Cross(across, along);
        if (normal.NormaliseLength() == 0.0f) {
            normal.x = 0.0f;
            normal.y = 1.0f;
            normal.z = 0.0f;
        }
        CVec4 p;
        p.v = pos.v;
        p.y = (m_pos.w + offset) * m_dir.y + p.y;
        m_pos.x = p.x;
        m_pos.y = p.y;
        m_pos.z = p.z;
        m_dir = normal;
    }
    return hit;
}

// ---- world_010.cpp until q2x (tools/filemerge.py) ----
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
