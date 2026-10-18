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

// FUNCTION: 0x0019dc60 (NONMATCHING the 0xFF test in the entry block (game: mov dl,0xff kept in DL for every 0xFF compare, ours cmp al,0xff) and the scripted-lane read order (game: mov ecx,edi; cmp [ecx+0x5e],dl before movsx ebx,[ecx+0x5c]); tried: 0xFF as a const local, inline driver/path lookups sharing it (85 -> 33), point-before/after start order (55); suspect: the constant register for 0xFF is not chosen from the inlined lookups; best score 33)
// Moves on to the next point while the probe misses; when not yet on the path, searches back
// (up to 10 points) from the driver's position for the quad under the car.
bool CTrafficAxle::Advance()
{
    const unsigned char none = 0xFF;
    if (m_path == none)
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

    CB3TrafficVehicle *driver = m_driver == none ? 0 : &g_trafficDrivers[m_driver];
    int point;
    CTrafficPath *start;
    const SScriptedLane *scripted = (const SScriptedLane *)driver->m_10c;
    if (scripted) {
        point = scripted->point;
        start = scripted->path == none ? 0 : &g_trafficPaths[scripted->path];
    } else {
        point = (int)driver->m_route->m_30;
        start = driver->m_route->m_path == none ? 0 : &g_trafficPaths[driver->m_route->m_path];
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

// FUNCTION: 0x0019ddf0 (NONMATCHING; tried: pos/p/seg/normal/offset declaration orders, pointer order d,a,b,c and d,c,b,a, seg[1] first, in-place normal, p-copy removed, seg as two CVec4s, float t/u/v hoisted; suspect: XMM allocation of pos (game XMM3, ours XMM2) and the scalar operator*(float) temp slot 0xC vs ours 0x10; best score 74)
// Intersects a vertical probe (10 up to 10 down along m_dir) with the two triangles of the current
// quad; on a hit, snaps the height and takes the quad's normal.
bool CTrafficAxle::Probe()
{
    float t, u, v;
    const CVec4 *a = &m_points[m_quad[0]];
    const CVec4 *b = &m_points[m_quad[1]];
    const CVec4 *c = &m_points[m_quad[2]];
    const CVec4 *d = &m_points[m_quad[3]];
    CVec4 pos;
    pos.v = m_pos.v;
    CVec4 seg[2];
    seg[0] = Vec4Add(pos, m_dir * 10.0f);
    seg[1] = Vec4Add(pos, m_dir * -10.0f);
    bool hit = IntersectSegmentTriangle(seg, a, b, c, &t, &u, &v);
    if (hit || (hit = IntersectSegmentTriangle(seg, c, b, d, &t, &u, &v)) != false) {
        CVec4 across = Vec4Add(Vec4Sub(*c, *a), Vec4Sub(*d, *b));
        CVec4 along = Vec4Add(Vec4Sub(*a, *b), Vec4Sub(*c, *d));
        float offset = t * -20.0f;
        offset += 10.0f;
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
