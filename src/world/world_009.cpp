// Traffic lane trackers (provisional; config/tu_split.csv tu 508, 0x19DBF0-0x19DFD0). See
// include/world/trafficaxle.h. Placeholder names.
#include "world/trafficaxle.h"
#include "traffic/trafficcar.h"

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
