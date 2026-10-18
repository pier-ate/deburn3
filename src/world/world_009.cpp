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

// FUNCTION: 0x0019dc60 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// Moves on to the next point while the probe misses; when not yet on the path, searches back
// (up to 10 points) from the driver's position for the quad under the car.
bool CTrafficAxle::Advance()
{
    if (m_path == 0xFF)
        return false;
    CTrafficPath *path = &g_trafficPaths[m_path];
    if (m_point >= 0) {
        if (Probe())
            return true;
        if (m_point < path->curve.m_table->count - 2) {
            m_point++;
            m_quad[0] = m_quad[2];
            m_quad[1] = m_quad[3];
            m_quad[2] = path->curve.m_table->edges[m_point + 1].left;
            m_quad[3] = path->curve.m_table->edges[m_point + 1].right;
            if (Probe())
                return true;
        }
        m_point = -1;
        return false;
    }

    CB3TrafficVehicle *driver = GetTrafficDriver(m_driver);
    int point;
    CTrafficPath *start;
    const SScriptedLane *scripted = (const SScriptedLane *)driver->m_10c;
    if (scripted) {
        point = scripted->point;
        start = GetTrafficPath(scripted->path);
    } else {
        point = (int)driver->m_route->m_30;
        start = GetTrafficPath(driver->m_route->m_path);
    }
    m_dir = driver->m_matrix.row[1];
    int last = point - 10;
    m_quad[0] = start->curve.m_table->edges[point + 1].left;
    m_quad[1] = start->curve.m_table->edges[point + 1].right;
    for (; point >= 0 && point >= last; point--) {
        m_quad[2] = m_quad[0];
        m_quad[3] = m_quad[1];
        m_quad[0] = start->curve.m_table->edges[point].left;
        m_quad[1] = start->curve.m_table->edges[point].right;
        if (Probe()) {
            m_path = start->m_47;
            m_point = point;
            return true;
        }
    }
    m_point = -1;
    return false;
}

// FUNCTION: 0x0019ddf0 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py); esc175: 79 with the shared NormaliseLength COMDAT stand-in, 75 with the old real body + xorps xmm4-7; the first differences are the frame (0x48 vs ours 0x58) and XMM2/XMM3 swapped before the first call, not the NormaliseLength call)
// Intersects a vertical probe (10 up to 10 down along m_dir) with the two triangles of the current
// quad; on a hit, snaps the height and takes the quad's normal.
bool CTrafficAxle::Probe()
{
    const CVec4 *a = &m_points[m_quad[0]];
    const CVec4 *b = &m_points[m_quad[1]];
    const CVec4 *c = &m_points[m_quad[2]];
    const CVec4 *d = &m_points[m_quad[3]];
    CVec4 pos;
    pos.v = m_pos.v;
    CVec4 seg[2];
    seg[0] = Vec4Add(pos, m_dir * 10.0f);
    seg[1] = Vec4Add(pos, m_dir * -10.0f);
    float t, u, v;
    bool hit = IntersectSegmentTriangle(seg, a, b, c, &t, &u, &v);
    if (hit || (hit = IntersectSegmentTriangle(seg, c, b, d, &t, &u, &v)) != false) {
        float offset = t * -20.0f;
        offset += 10.0f;
        CVec4 across = Vec4Add(Vec4Sub(*c, *a), Vec4Sub(*d, *b));
        CVec4 along = Vec4Add(Vec4Sub(*a, *b), Vec4Sub(*c, *d));
        CVec4 normal = Vec4Cross(across, along);
        if (normal.NormaliseLength() == 0.0f) {
            normal.x = 0.0f;
            normal.y = 1.0f;
            normal.z = 0.0f;
        }
        CVec4 p;
        p.v = pos.v;
        m_pos.y = (m_pos.w + offset) * m_dir.y + p.y;
        m_pos.z = p.z;
        m_pos.x = p.x;
        m_dir = normal;
    }
    return hit;
}
