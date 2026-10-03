// AI road/planner helpers (config/tu_split.csv tu 472, 0x1718A0-0x179760). Only the small
// functions are decompiled so far. Names are placeholders.
#include "ai/airoad.h"
#include "ai/aiplanner.h"
#include "core/conv.h"

// FUNCTION: 0x00172780
// qsort comparator: entries with the flag clear sort after those with it set, then by m_4, m_0.
int CompareSortEntries(const CAISortEntry *a, const CAISortEntry *b)
{
    if (a->m_8 == b->m_8) {
        int x = a->m_4;
        int y = b->m_4;
        if (x == y) {
            x = a->m_0;
            y = b->m_0;
        }
        return x - y;
    }
    return a->m_8 ? -1 : 1;
}

// FUNCTION: 0x001746f0
void CRoadSeg::Func1746F0(unsigned short node, CVec4 *out)
{
    CONV_STACK(node);
    CVec4 v;
    Point(node, &v);
    *out = Vec4Cross(g_vecUp, v);
}

// FUNCTION: 0x00174a50
// True when node a is ahead of node b along the track (within half its length on a loop).
bool CRoadSeg::IsBefore(unsigned short a, unsigned short b)
{
    CRoadTrack *t = m_track;
    int half = t->m_count >> 1;
    int d = a - b;
    if (t->m_loops) {
        if (d < 0)
            half = -half;
        if (d < half)
            return true;
        return false;
    }
    if (d >= 0)
        return true;
    return false;
}

// FUNCTION: 0x00174fe0 (NONMATCHING: body identical, link/node take ESI/EDI swapped; tried: member this=ECX, free function with every parameter order, node/n locals)
CRoadSeg *RoadNextOnLink(int link, CRoadSeg *seg, unsigned short *node)
{
    CRoadNode *nodes = seg->m_track->m_nodes;
    unsigned n = *node;
    unsigned char id = nodes[n].m_seg[link];
    if (id == 0xFF)
        return 0;
    *node = nodes[n].m_next[link];
    return &g_roadSegs[id];
}

// FUNCTION: 0x00175360
CRoadSeg *CRoadSeg::Step(unsigned short *node, int link)
{
    unsigned char id = m_id;
    RoadFind(*node, this, link, &id, node, true);
    return &g_roadSegs[id];
}

// FUNCTION: 0x00173c40
bool RoadRangeClear(unsigned char slot, unsigned short count, int start)
{
    CONV_STACK(start);
    if (slot == 0xFF)
        return false;
    return g_roadSegs[slot].m_track->ClearAhead(start, count);
}

// FUNCTION: 0x00173c60
bool CRoadTrack::ClearAhead(unsigned short from, unsigned short count)
{
    while (count != 0) {
        count--;
        if ((m_nodes[from].m_flags & 7) == 5)
            return false;
        from++;
        if (from >= m_count) {
            if (!m_loops)
                return true;
            from = 0;
        }
    }
    return true;
}

// FUNCTION: 0x00178190
// The planner's current road segment (+0x1D4) and node (+0x210); caller set: 0x176E33.. (this=EBX).
void CAIPlanner::UpdateRoadDistance()
{
    CRoadSeg *seg = *(CRoadSeg **)((char *)this + 0x1D4);
    *(float *)((char *)this + 0x1DC) = seg->Distance(m_node210, &m_200, 0.0f);
}

// FUNCTION: 0x00178aa0 (NONMATCHING: body identical but `push esi`/`mov edx,eax` are placed after the branch instead of before it; tried: out-param, free function (both arg orders), member, hidden-return-slot struct, local copy, ternary of references)
// The path's current direction (m_70 when m_151 is set, else m_10); returned through a hidden
// slot in EAX (the caller 0x16AC10 passes `lea eax,[esp+0x2c]`).
CVec4Raw CAIPathState::GetDirection()
{
    const CVec4Raw *src = m_151 ? (const CVec4Raw *)&m_70 : (const CVec4Raw *)&m_10;
    return *src;
}
