// AI road/planner helpers (config/tu_split.csv tu 472, 0x1718A0-0x179760). Only the small
// functions are decompiled so far. Names are placeholders.
#include "ai/airoad.h"
#include "ai/aiplanner.h"
#include "ai/aiavoidance.h"
#include "ai/aituning.h"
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

// FUNCTION: 0x00178aa0
// The path's current direction (m_70 when m_151 is set, else m_10); returned through a hidden
// slot in EAX (the caller 0x16AC10 passes `lea eax,[esp+0x2c]`).
CVec4Raw CAIPathState::GetDirection()
{
    if (m_151) {
        return *((const CVec4Raw *) & m_70);
    }
    return *((const CVec4Raw *) & m_10);
}

struct CRoadDist { float m_d; float m_pad; };       // 8-byte entries at CRoadTrack+0x04

// Stand-in callee (0x175190, not decompiled): steps seg/node along a link, writing the new ones.
void __stdcall RoadStepFind(CRoadSeg *seg, unsigned node, int link, unsigned char *outSeg, unsigned *outNode);

// FUNCTION: 0x00174880
// The unit right-hand vector of the lane at a node (point x up); this=ECX is the lane/segment.
void __stdcall AILaneRight(CAISegHolder *lane, unsigned short seg, CVec4 *out)
{
    CRoadSeg *s = (CRoadSeg *)lane;
    CVec4 v;
    s->Point(seg, &v);
    *out = Vec4Cross(v, g_vecUp);
}

// FUNCTION: 0x00175250 (NONMATCHING: ours movzx-loads the node and stores the id byte after the pushes, original does `mov [esp+3],al` first and `xor eax,eax; mov ax,[edi]`; tried: n/id declaration order, n=0 then assign, unsigned short temp, inverted if)
CRoadSeg *CRoadSeg::StepSeg(unsigned short *node, int link)
{
    unsigned char id = m_id;
    unsigned n = *node;
    RoadStepFind(this, n, link, &id, &n);
    if (id == 0xFF)
        return this;
    *node = (unsigned short)n;
    return &g_roadSegs[id];
}

// FUNCTION: 0x00174a90 (NONMATCHING: same ops and registers but xmm zero lives in xmm1 and the a-1<0 arm is hoisted before the jcc instead of if/else layout with zero in xmm2; tried: a-1 expression vs --ia, fa=0 vs fa=fb, ternary, declaration order)
float CRoadSeg::Span(unsigned short a, unsigned short b)
{
    float fa, fb = 0.0f;
    int ia = a;
    --ia;
    if (ia < 0)
        fa = fb;
    else
        fa = ((const CRoadDist *)m_track->m_04)[ia].m_d;
    int ib = b;
    --ib;
    if (ib >= 0)
        fb = ((const CRoadDist *)m_track->m_04)[ib].m_d;
    if (b <= a)
        return fa - fb;
    return ((const CRoadDist *)m_track->m_04)[m_track->m_count - 1].m_d - fb + fa;
}

// FUNCTION: 0x001782b0 (NONMATCHING: this arrives in EAX here, ECX in the original; PIN_METHOD fixes this but then the float returns in ST0 instead of XMM0; tried: plain method, PIN_METHOD)
float CAIPlanner::DistanceToCarSeg()
{
    char *car = *(char **)((char *)m_driver + 0x2440);
    CVec4 pos = *(CVec4 *)(*(char **)(car + 0x204) + 0x30);
    CRoadSeg *seg = *(CRoadSeg **)((char *)this + 0x1D4);
    return seg->DistanceTo(m_node, &pos);
}

// FUNCTION: 0x001787d0 (NONMATCHING: original keeps a zero in EDX (xor edx,edx; cmp ecx,edx; mov [eax+0x212],dl), ours folds to test/imm 0; tried: early-clear store, bool flag var, nested ifs, if/return)
void CAIPlanner::UpdateDriftFlag()
{
    char *p = (char *)this;
    if (m_1fc == 0 && (m_1f8 == 1 || m_1f8 == 2) && *(float *)(p + 0x1EC) > *(float *)(p + 0x298)
        && *(float *)(*(char **)((char *)m_driver + 0x2440) + 0xBC) > g_aiTuning.m_driftSpeedThreshold) {
        *(bool *)(p + 0x212) = true;
        return;
    }
    *(bool *)(p + 0x212) = false;
}

// FUNCTION: 0x00178250 (NONMATCHING: 4-line schedule diff, original loads the last CVec4 dword (mov edx,[edx+0xc]) before push edi, ours after; tried: seg-first, node temp, float temp; permuter candidate)
float CAIPlanner::DistanceToCarSegFwd()
{
    char *car = *(char **)((char *)m_driver + 0x2440);
    CVec4 pos = *(CVec4 *)(*(char **)(car + 0x204) + 0x30);
    CRoadSeg *seg = *(CRoadSeg **)((char *)this + 0x1D4);
    return seg->Distance(m_node, &pos, 0.0f);
}
