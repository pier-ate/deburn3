// Keeps an axle of a traffic vehicle on the road: finds the road quad under it, sets its height and takes the road's normal
// (CTrafficAxle, see include/world/trafficaxle.h). The vehicle steers and moves its axles itself (traffic/trafficvehicle.cpp).
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"

const float krMaxScriptDistance = 1000.0f;

#include "core/consts/smallranges.h"
#include "world/trafficaxle.h"
#include "traffic/trafficcar.h"
#include "core/conv.h"

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants507(float r) { return r * krMaxScriptDistance; }

inline CB3TrafficVehicle *GetTrafficDriver(unsigned char index)
{
    if (index == 0xFF)
        return 0;
    return &g_trafficDrivers[index];
}

// FUNCTION: 0x0019dbf0
// Puts the axle on the lane of its vehicle, a towed one's on the lane that the towing vehicle's rear axle is on, and then down on
// the road. m_pos must be set before.
void CTrafficAxle::Attach(const CB3TrafficVehicle *driver)
{
    const CTrafficAxle *leaderAxles = (const CTrafficAxle *)driver->m_leader;       // the towing vehicle begins with its two axles
    if (leaderAxles) {
        m_path = leaderAxles[1].m_path;
    } else {
        m_path = driver->m_route->path;
    }
    m_driver = driver->m_index;
    m_pos.w = driver->m_wheelRadius;
    m_points = GetTrafficPath(m_path)->curve.m_table->points;
    m_point = -1;
    Advance();
}

// FUNCTION: 0x0019dc60
// Sets the axle down on the road where it now stands. While its quad is known, tries that one and the next. When both miss (false,
// the caller then takes a normal from elsewhere), the next call searches anew: from the vehicle's place on its lane, for a towed one
// from the rear axle in front of it, up to 10 points back. That can move the axle on to the lane the vehicle has turned into.
// driver->m_leader must stay read again in the branch.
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
    const CTrafficAxle *leaderAxles = (const CTrafficAxle *)driver->m_leader;
    if (driver->m_leader) {
        point = ((const CTrafficAxle *)driver->m_leader)[1].m_point;
        startPath = ((const CTrafficAxle *)driver->m_leader)[1].m_path == noPath ? 0 : &g_trafficPaths[leaderAxles[1].m_path];
    } else {
        point = (int)driver->m_route->pathParam;
        startPath = driver->m_route->path == noPath ? 0 : &g_trafficPaths[driver->m_route->path];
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
            m_path = startPath->ownIndex;
            m_point = point;
            return true;
        }
    }
    m_point = -1;
    return false;
}

// FUNCTION: 0x0019ddf0
// Is the axle over (or up to 10 m under) its quad? Tests the line from 10 m above to 10 m below it, along m_dir, against the quad's
// two triangles. On a hit sets the height so that a wheel stands on the road and takes the quad's normal; x and z stay.
// Must stay: the order of the locals, the corners loaded in the order back right, front right, back left, front left, and the const
// references.
bool CTrafficAxle::Probe()
{
    float t;
    const CVec4 *backLeft = &m_points[m_quad.v[0]];
    const CVec4 *backRight = &m_points[m_quad.v[1]];
    const CVec4 *frontLeft = &m_points[m_quad.v[2]];
    const CVec4 *frontRight = &m_points[m_quad.v[3]];
    CVec4 seg[2];
    bool hit;
    CVec4 pos;
    pos.v = m_pos.v;
    const CVec4 &up = m_dir * 10.0f;
    seg[0] = Vec4Add(pos, up);
    seg[1] = Vec4Add(pos, m_dir * -10.0f);
    {
        float u, v;
        hit = IntersectSegmentTriangle(seg, backLeft, backRight, frontLeft, &t, &u, &v);
        if (!hit)
            hit = IntersectSegmentTriangle(seg, frontLeft, backRight, frontRight, &t, &u, &v);
    }
    if (hit) {
        float offset = t * -20.0f;      // the road above the axle, in metres along m_dir: 10 - 20 t
        offset += 10.0f;
        __m128 backRightV = backRight->v;
        __m128 frontRightV = frontRight->v;
        __m128 backLeftV = backLeft->v;
        __m128 frontLeftV = frontLeft->v;
        const CVec4 &rightEdge = CVec4(_mm_sub_ps(frontRightV, backRightV));
        const CVec4 &forwards = CVec4(_mm_add_ps(_mm_sub_ps(frontLeftV, backLeftV), rightEdge.v));
        CVec4 toLeft;
        toLeft.v = _mm_add_ps(_mm_sub_ps(backLeftV, backRightV), _mm_sub_ps(frontLeftV, frontRightV));
        CVec4 normal = Vec4Cross(forwards, toLeft);
        if (normal.NormaliseLength() == 0.0f) {
            normal.x = 0.0f;
            normal.y = 1.0f;
            normal.z = 0.0f;
        }
        CVec4 newPos;
        newPos.v = pos.v;
        newPos.y = (m_pos.w + offset) * m_dir.y + newPos.y;
        m_pos.x = newPos.x;
        m_pos.y = newPos.y;
        m_pos.z = newPos.z;
        m_dir = normal;
    }
    return hit;
}

// v / s with the scale copied before its address is taken (vec4.h's operator*(float) form).
static __forceinline CVec4 Div2Splat(const CVec4 &v, float s)
{
    float t = s;
    CVec4 r;
    r.v = _mm_div_ps(v.v, _mm_load1_ps(&t));
    return r;
}

// ONLY-MATCHING: Follow must call these three CVec4 members, not inline them, hence the pragma and the wrappers.
#pragma inline_depth(0)
static __forceinline void FollowNormalise(CVec4 &v) { v.Normalise(); }
static __forceinline float FollowDot(const CVec4 &a, const CVec4 &b) { return a.Dot(b); }
static __forceinline float FollowLength(const CVec4 &v) { return v.Length(); }
#pragma inline_depth()

// FUNCTION: 0x0019dfd0
// Only for what runs on rails (trams, the monorail): moves the axle to the middle of the lane. Projects it onto the quad's
// mid-line (near edge midpoint to far edge midpoint) and puts it in that direction from `target` (the axle or hitch in front of
// it), as far away as it was before.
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

    // The three vectors must stay used again for the later values, and both halves named.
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
