// The AI drivers' way along the road: walking the road segments and their links, the planner that picks the point to
// steer for (CAIPlanner), and the spline through the lane points ahead (CAISplineBlock). Many names are placeholders.
#define OWN_g_pickupState            // g_pickupState belongs to this file (config/inobject_keep.txt)
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/movetime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"

const float krLookAheadScale = 80.0f;
const float krFullShare      = 1.0f;
const float krBrakeMargin    = 1.02f;

#include "core/consts/fadelevel.h"
#include "core/consts/fardistance.h"
#include "ai/airoad.h"
#include "ai/aiplanner.h"
#include "core/rdataconst.h"
#include "ai/aibehaviour.h"
#include "ai/aiavoidance.h"
#include "ai/aituning.h"
#include "ai/b3aidriver.h"
#include <string.h>
#include "game/racers.h"
#include <stdlib.h>
#include "core/conv.h"
#include "core/maths.h"
#include "world/worldenv.h"
#include "camera/cameratuning.h"
#include "vehicle/netsnapshot.h"
#include "game/raceobj.h"
#include "core/vec2.h"
#include "core/assign.h"
#include "ai/aispline.h"
#include "ai/aicar.h"
#include "audio/sound3d.h"
#include "core/normaliseone.h"
#include <math.h>

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
const float krPlanDistance = 150.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants473(float r) { return r * krFullShare + r * krPlanDistance; }

// Must stay: it takes g_worldTime's address, so that the compiler reads it again after stores through pointers, as the
// game does (AIBehaviour_End, CAIPlanner::Reset). The linker drops the array.
__declspec(selectany) void *volatile g_linkEscapeAiWorldTime[] = { &g_worldTime };

// FUNCTION: 0x001746f0
// The right-hand vector (up x direction, not normalised) of the segment at `node`.
void CRoadSeg::GetRightVector(unsigned short node, CVec4 *out)
{
    CONV_STACK(node);
    CVec4 v;
    Point(node, &v);
    *out = Vec4Cross(g_vecUp, v);
}

// An entry of a track's point list: two indices into the road point table.
struct SRoadPtPair { unsigned short m_a, m_b; };

// FUNCTION: 0x00174740 ?Point@CRoadSeg@@QAEXGPAUCVec4@@@Z
// The direction of the road at `node`, not normalised: the four points of the next two entries minus the four points of
// this entry and the next. The entries are index pairs into the road point table (g_pickupState[4]).
void CRoadSeg::Point(unsigned short node, CVec4 *out)
{
    CONV_STACK_THIS();      // none on `out`: it would change the callers' code (0x1772A0)
#define PTS ((const SRoadPtPair *)m_track->m_points)
    unsigned e0, e1, e2, e3;
    if (node == m_track->m_count - 2) {
        if (m_track->m_loops) {
            e2 = PTS[1].m_a;
            e3 = PTS[1].m_b;
        } else {
            e2 = PTS[m_track->m_count].m_a;
            e3 = PTS[m_track->m_count].m_b;
        }
        e0 = PTS[node + 2].m_a;
        e1 = PTS[node + 2].m_b;
    } else if (node == m_track->m_count - 1) {
        if (m_track->m_loops) {
            e0 = PTS[1].m_a;
            e1 = PTS[1].m_b;
            e2 = PTS[2].m_a;
            e3 = PTS[2].m_b;
        } else {
            e2 = e0 = PTS[m_track->m_count].m_a;
            e3 = e1 = PTS[m_track->m_count].m_b;
        }
    } else {
        e0 = PTS[node + 2].m_a;
        e1 = PTS[node + 2].m_b;
        e2 = PTS[node + 3].m_a;
        e3 = PTS[node + 3].m_b;
    }
    // Must stay uneven: this entry is indexed through the track at each use, only the next one goes through a pointer.
    const SRoadPtPair *next = PTS + node + 1;
#define T ((const CVec4 *)g_pickupState[4])    // must be read again at each use: a local gives other code
    CVec4 lo = Vec4Add(Vec4Add(T[PTS[node].m_a], T[PTS[node].m_b]), T[next->m_a]);
    CVec4 hi = Vec4Add(Vec4Add(T[e0], T[e1]), T[e2]);
    *out = Vec4Sub(Vec4Add(hi, T[e3]), Vec4Add(lo, T[next->m_b]));
#undef T
#undef PTS
}

// FUNCTION: 0x00174a50
// True when node a is ahead of node b along the track (within half its length on a loop).
// Must stay free of stores through pointers or references: the callers' code depends on it (0x176AF0).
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

// FUNCTION: 0x00174fe0
// Neighbour segment across `link` from *node (0 if none); advances *node onto it.
// The parameter order and the second read of seg->m_track must stay: they decide the registers.
CRoadSeg *RoadNextOnLink(unsigned short *node, CRoadSeg *seg, int link)
{
    unsigned char id = seg->m_track->m_nodes[*node].m_seg[link];
    if (id == 0xFF)
        return 0;
    *node = seg->m_track->m_nodes[*node].m_next[link];
    return &g_roadSegs[id];
}

// FUNCTION: 0x00175360
// Follows `link` from *node to the next stop (RoadFind, forwards); returns that segment and writes its node to *node.
CRoadSeg *CRoadSeg::Step(unsigned short *node, int link)
{
    unsigned char id = m_id;
    RoadFind(this, *node, link, &id, node, true);
    return &g_roadSegs[id];
}

// The key table behind a CKeyHandle (+0x04): word pairs (the two points of a segment) indexing the point array.
struct CKeySegPoints { unsigned short m_a, m_b; };
bool RoadRangeClear(unsigned char slot, unsigned short count, unsigned short start);

// ONLY-MATCHING: ClearAhead for UpdateCurrentSegment 0x176290 and UpdateTarget 0x175B10. The game reads the planner's and the
// driver's fields again behind these calls although ClearAhead writes nothing (why is not known). The compiler barrier
// forces that and makes no code of its own; other compilers get the plain call.
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
extern "C" void _ReadWriteBarrier(void);       // an intrinsic of this compiler (/O2 turns intrinsics on)
#define FIELDS_READ_AGAIN() _ReadWriteBarrier()
#else
#define FIELDS_READ_AGAIN()
#endif
static __forceinline bool ClearAheadSeen(CRoadTrack *t, unsigned short from, unsigned short count)
{
    bool clear = t->ClearAhead(from, count);
    FIELDS_READ_AGAIN();
    return clear;
}

// CRoadTrack::ClearAhead (0x173C60) expanded in place, as the game does in AILanePoint, AILaneLength and
// UpdateCurrentSegment's lane hop: false when one of the `count` nodes from `from` on is of kind 5 (blocked).
static __forceinline bool ClearAheadInline(CRoadTrack *t, unsigned short from, unsigned short count)
{
    while (count != 0) {
        count--;
        if ((t->m_nodes[from].m_flags & 7) == 5)
            return false;
        from++;
        if (from >= t->m_count) {
            if (!t->m_loops)
                return true;
            from = 0;
        }
    }
    return true;
}

// RoadRangeClear 0x173C40 for one node, as its callers expand it. SegNodeClear keeps the ClearAhead call,
// SegNodeClearInline expands that too. `slot` = segment id, 0xFF = none (not clear).
static __forceinline bool SegNodeClear(unsigned char slot, unsigned short node)
{
    if (slot == 0xFF)
        return false;
    return ClearAheadSeen(g_roadSegs[slot].m_track, node, 1);
}
static __forceinline bool SegNodeClearInline(unsigned char slot, unsigned short node)
{
    if (slot == 0xFF)
        return false;
    return ClearAheadInline(g_roadSegs[slot].m_track, node, 1);
}

// FUNCTION: 0x00178190
// Stores (+0x1DC) how far along the target node (+0x210) of the planner's segment (+0x1D4) the target point m_targetPoint is.
void CAIPlanner::UpdateRoadDistance()
{
    CRoadSeg *seg = *(CRoadSeg **)((char *)this + 0x1D4);
    *(float *)((char *)this + 0x1DC) = seg->Distance(m_node210, &m_targetPoint, 0.0f);
}

// FUNCTION: 0x00178aa0
// The path's current direction (m_70 when m_151 is set, else m_10).
CVec4Raw CAIPathState::GetDirection()
{
    if (m_151) {
        return *((const CVec4Raw *) & m_70);
    }
    return *((const CVec4Raw *) & m_10);
}

struct CRoadDist { float m_d; float m_pad; };       // 8-byte entries at CRoadTrack+0x04

// FUNCTION: 0x00175190
// Follows `link` from `node` of `seg` through successive segments while the node reached is
// clear (CRoadTrack::ClearAhead(next, 1)); outSeg/outNode get the last clear segment and node
// (0xFF / 0xFFFF when there is none).
void __stdcall RoadStepFind(CRoadSeg *seg, unsigned short node, int link, unsigned char *outSeg, unsigned short *outNode)
{
    CONV_STACK(seg);
    CONV_STACK(node);
    CONV_STACK(link);
    CONV_STACK(outSeg);
    CONV_STACK(outNode);
    unsigned short *outNode_0 = outNode;
    *outSeg = 0xFF;
    *outNode_0 = 0xFFFF;
    unsigned char id = seg->m_track->m_nodes[node].m_seg[link];
    unsigned short next = seg->m_track->m_nodes[node].m_next[link];
    while (SegNodeClearInline(id, next)) {      // id and next must be read in front of the loop and again at its end
        *outSeg = id;
        *outNode_0 = next;
        CRoadSeg *w = &g_roadSegs[id];
        id = w->m_track->m_nodes[next].m_seg[link];
        next = w->m_track->m_nodes[next].m_next[link];
    }
}

// FUNCTION: 0x001752a0
// From `node` of `seg`, follows link `link` road to road until the node reached is a stop (forwards: kind 4 or 5;
// backwards: kind 5 with no further link); reports the segment id and node. No link: the start itself.
// `node` must not be reassigned (the walk has its own `next`): that would change the calling convention.
void __stdcall RoadFind(CRoadSeg *seg, unsigned short node, int link, unsigned char *outSeg, unsigned short *outNode,
                        bool fwd)
{
    unsigned short next = node;
    unsigned short *cursor = &next;         // the store through a pointer must stay: it makes the callers (0x15F5E0) read memory again
    if (seg->m_track->m_nodes[next].m_seg[link] == 0xFF) {
        *outSeg = seg->m_id;
        *outNode = node;
        return;
    }
    unsigned char id;
    for (;;) {
        id = seg->m_track->m_nodes[next].m_seg[link];
        *cursor = seg->m_track->m_nodes[next].m_next[link];
        seg = &g_roadSegs[id];
        if (fwd) {
            unsigned char kind = seg->m_track->m_nodes[next].m_flags & 7;
            if (kind == 5 || kind == 4)
                break;
        } else {
            CRoadNode *p = &seg->m_track->m_nodes[next];
            if ((p->m_flags & 7) == 5 && p->m_seg[link] == 0xFF)
                break;
        }
    }
    *outNode = next;
    *outSeg = id;
}

// FUNCTION: 0x00174880
// The sideways vector of the lane at a node (direction x up, not normalised): GetRightVector's with the other sign.
void __stdcall AILaneRight(CAISegHolder *lane, unsigned short seg, CVec4 *out)
{
    CRoadSeg *s = (CRoadSeg *)lane;
    CVec4 v;
    s->Point(seg, &v);
    *out = Vec4Cross(v, g_vecUp);
}

// FUNCTION: 0x00175250
// The last clear segment along `link` from *node (RoadStepFind), or this one when there is none; updates *node.
CRoadSeg *CRoadSeg::StepSeg(unsigned short *node, int link)
{
    unsigned char id = m_id;
    unsigned short n = *node;
    RoadStepFind(this, n, link, &id, &n);
    if (id == 0xFF)
        return this;
    *node = n;
    return &g_roadSegs[id];
}

// The track distance at the start of node `n` (0 for the first one).
static __forceinline float RoadNodeEnd(CRoadSeg *s, unsigned short n)
{
    int i = n - 1;
    if (i < 0)
        return 0.0f;
    return ((const CRoadDist *)s->m_track->m_04)[i].m_d;
}

// FUNCTION: 0x00174a90
// The track distance from node b forward to node a, going round the end of the track when a is before b.
// Only the first read goes through RoadNodeEnd, and one result variable serves both arms: both must stay.
float CRoadSeg::Span(unsigned short a, unsigned short b)
{
    float fa = RoadNodeEnd(this, a);
    float fb = 0.0f;
    int ib = b - 1;
    if (ib >= 0)
        fb = ((const CRoadDist *)m_track->m_04)[ib].m_d;
    float r;
    if (b <= a)
        r = fa - fb;
    else
        r = ((const CRoadDist *)m_track->m_04)[m_track->m_count - 1].m_d - fb + fa;
    return r;
}

// FUNCTION: 0x001782b0
float CAIPlanner::DistanceToCarSeg()
{
    char *car = *(char * *)((char *)m_driver + 0x2440);
    CVec4 pos = *(CVec4 *)(*(char * *)(car + 0x204) + 0x30);
    return (*(CRoadSeg * *)((char *)this + 0x1D4))->DistanceTo(m_node, &pos);
}

// FUNCTION: 0x001787d0
// Sets the flag at +0x212: heading for the middle or far lane node (m_cornerStage 1 or 2) with +0x1EC above the value at +0x298,
// and the car faster than the drift threshold. Each test must keep its own `= false`.
void CAIPlanner::UpdateDriftFlag()
{
    char *p = (char *)this;
    if (m_cornerKind != 0) {
        *(bool *)(p + 0x212) = false;
        return;
    }
    if (m_cornerStage != 1 && m_cornerStage != 2) {
        *(bool *)(p + 0x212) = false;
        return;
    }
    if (!(*(float *)(p + 0x1EC) > *(float *)(p + 0x298))) {
        *(bool *)(p + 0x212) = false;
        return;
    }
    if (*(float *)(*(char **)((char *)m_driver + 0x2440) + 0xBC) > g_aiTuning.m_driftSpeedThreshold) {
        *(bool *)(p + 0x212) = true;
        return;
    }
    *(bool *)(p + 0x212) = false;
}

// FUNCTION: 0x00178250
// How far (0..1) the car is along the planner's current node. `extern inline` must stay: it changes the code of the
// callers 0x1712E0 and 0x178100.
extern inline __declspec(noinline) float CAIPlanner::DistanceToCarSegFwd()
{
    char *car = *(char **)((char *)m_driver + 0x2440);
    CVec4 pos = *(CVec4 *)(*(char **)(car + 0x204) + 0x30);
    CRoadSeg *seg = *(CRoadSeg **)((char *)this + 0x1D4);
    return seg->Distance(m_node, &pos, 0.0f);
}

// FUNCTION: 0x00174e70
// The track distance at fractional node t (linear between the cumulative distances).
float CRoadSeg::DistanceAtNode(float t)
{
    CRoadTrack *tr = m_track;
    int count = tr->m_count;
    const CRoadDist *d = (const CRoadDist *)tr->m_04;
    unsigned short k = (unsigned short)(unsigned)t;
    if (k > count)
        k = (unsigned short)count;
    int i = k;
    int im1 = i - 1;
    float lo = (im1 >= 0) ? d[im1].m_d : 0.0f;
    if (i < count)
        return lo + (d[i].m_d - lo) * (t - (float)i);
    return lo;
}

// Lane flags contributed by one node of a track for a planner (as RoadLaneState, added to r).
// When driver+0x1920 is 0 (probably a human driver) the first loop of LanesAreSideBySide adds 1 only for kind-4 nodes,
// but its other two loops add 1 for every node, without looking at it (0x178420, 0x1784A0): checkKind.
static __forceinline void LaneNodeFlags(unsigned &r, const CRoadNode *nd, const char *p, bool checkKind)
{
    if (*(int *)(*(char **)(p + 4) + 0x1920) == 0) {
        if (!checkKind || (nd->m_flags & 7) == 4)
            r |= 1;
    } else {
        if (!p[0x1F1] && (nd->m_flags & 7) == 4)
        {
            if (p[0x291])
                r |= 1;
            else
                r |= 4;
        }
        if (!p[0x1F0] && ((nd->m_flags & 7) == 1 || (nd->m_flags & 7) == 3) && *(int *)(p + 0x1FC))
        {
            if (p[0x292])
                r |= 1;
            else
                r |= 4;
        }
    }
}

// FUNCTION: 0x00178310
// Lane flags over the nodes from..to of this segment's track (wrapping on a loop; clamped to the
// last node with bit 2 set on an open track): 4 = a blocked node at the start, else the OR of
// each node's LaneNodeFlags.
int CRoadSeg::LanesAreSideBySide(unsigned short from, CAIPlanner *pl, unsigned short to)
{
    CONV_STACK(pl); CONV_STACK(to);
    unsigned r = 0;
    if ((m_track->m_nodes[from].m_flags & 7) == 5)
        return 4;
    if (to >= m_track->m_count) {
        if (m_track->m_loops)
            to -= m_track->m_count;
        else {
            to = m_track->m_count - 1;
            r = 2;
        }
    }
    unsigned short i;
    if (from > to) {
        for (i = from; i < m_track->m_count; i++)
            LaneNodeFlags(r, &m_track->m_nodes[i], (const char *)pl, true);
        for (i = 0; i <= to; i++)
            LaneNodeFlags(r, &m_track->m_nodes[i], (const char *)pl, false);
    } else {
        for (i = from; i <= to; i++)
            LaneNodeFlags(r, &m_track->m_nodes[i], (const char *)pl, false);
    }
    return r;
}

// FUNCTION: 0x001785c0
// 4 = no route; otherwise the lane flags (LanesAreSideBySide) of the nodes from..to on the slot's track.
// The planner must stay the first parameter (order of evaluation in the callers).
int __stdcall RoadLaneCheck(CAIPlanner *a, unsigned char slot, unsigned short from, unsigned short to)
{
    CONV_STACK(a); CONV_STACK(from); CONV_STACK(to);
    int d = to - from;
    if (d < 0)
        d += g_roadSegs[slot].m_track->m_count;
    // The gotos must stay: two `return 4;` or an `||` give another block layout.
    if (slot == 0xFF)
        goto none;
    if (!g_roadSegs[slot].m_track->ClearAhead(from, (unsigned short)d))
        goto none;
    return g_roadSegs[slot].LanesAreSideBySide(from, a, to);
none:
    return 4;
}

// FUNCTION: 0x00174f70
// Moves *node by delta along this segment (wrapping on a loop); off the end it steps to a
// neighbouring segment (link 0, then 1) and returns it.
// Must stay as they are: the parameter order, `n` declared late, seg->m_track read each time, the nested `if (!r)`.
CRoadSeg *RoadAdvanceNode(unsigned short *node, signed char delta, CRoadSeg *seg)
{
    int v = *node + delta;
    if (v >= 0 && v < seg->m_track->m_count) {
        *node = (unsigned short)v;
        return seg;
    }
    if (seg->m_track->m_loops) {
        *node = (unsigned short)((v + seg->m_track->m_count) % seg->m_track->m_count);
        return seg;
    }
    unsigned short n = *node;
    CRoadSeg *r = seg->StepLink(0, &n);
    if (!r) {
        r = seg->StepLink(1, &n);
        if (!r)
            return 0;
    }
    return r;
}

// FUNCTION: 0x00178830
// Clears the path follower; `v` is its driver (+0x154, stored as an int). Always returns true.
bool CAIPathReset(CAIPathState *p, int v)
{
    char *b = (char *)p;
    *(int *)(b + 0x154) = v;
    b[0x151] = 0;
    b[0x150] = 0;
    CVec4 *q = (CVec4 *)b;
    q[0xE].v = _mm_setzero_ps();
    q[0xF].v = _mm_setzero_ps();
    q[0xC].v = _mm_setzero_ps();
    q[0xD].v = _mm_setzero_ps();
    q[0x11].v = _mm_setzero_ps();
    q[0x13].v = _mm_setzero_ps();
    q[0x10].v = _mm_setzero_ps();
    q[0x12].v = _mm_setzero_ps();
    q[0x14].v = _mm_setzero_ps();
    for (int i = 0; i < 6; i++) {
        q[i].v = _mm_setzero_ps();
        q[i + 6].v = _mm_setzero_ps();
    }
    return true;
}
bool AILaneRight2(CAILaneView *v, unsigned short i, CVec4 *out);

// FUNCTION: 0x001748d0
// The flat length (height ignored) of link `i`, between its two points.
float CAILaneView::SegLength(unsigned short i)
{
    const CAILaneLink *l = m_links->m_links + i;
    const CVec4 *pts = (const CVec4 *)g_pickupState[4];
    CVec4 d = Vec4Sub(pts[l->m_a], pts[l->m_b]);
    d.y = 0.0f;
    return d.Length();
}

#pragma inline_depth(0)             // the game calls CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x001781c0
// The point `dist` (a fraction of the link's flat length) along the planner's current link.
void CAIPlanner::PointAlong(unsigned short node, float dist, CVec4 *out)
{
    const CAILaneLink *l = (*(CAILaneView **)((char *)this + 0x1D4))->m_links->m_links + node;
    const CVec4 *pts = (const CVec4 *)g_pickupState[4];
    CVec4 a;
    a.v = pts[l->m_a].v;
    CVec4 d;
    d.v = _mm_sub_ps(pts[l->m_b].v, a.v);
    d.Normalise();
    float s = (*(CAILaneView *MATCH_VOLATILE *)((char *)this + 0x1D4))->SegLength(node) * dist;   // MATCH_VOLATILE: the only form found (ONLY-MATCHING)
    CVec4 t;
    t.v = _mm_mul_ps(d.v, _mm_load1_ps(&s));
    out->v = _mm_add_ps(t.v, a.v);
}
#pragma inline_depth()

// FUNCTION: 0x00178100
// *out = the point on `node` as far along as the car is on its own node, kept between 0.4 and 0.6 of the way.
void CAIPlanner::SetAheadPoint(unsigned short node, CVec4 *out)
{
    float lo = 0.4f;
    *(unsigned char *)&m_edgeSegs[1] = 0xFF;
    *(unsigned short *)&m_edgeNodes[1] = 0xFFFF;
    m_edgeSides[1] = 16;
    float d = MaxF(DistanceToCarSegFwd(), lo);
    float hi = 0.6f;
    d = MinF(d, hi);
    PointAlong(node, d, out);
}

// FUNCTION: 0x00174ee0 ?AdvanceNode@CRoadSeg@@QAEPAU1@PAGC@Z
// Moves *node by delta along this segment (wrapping on a loop); off the end of a non-looped
// track it steps onto the first reachable neighbour (link 0, then 1). Returns the segment.
// As RoadAdvanceNode 0x174F70, but the link-0 step is taken even onto a blocked node.
CRoadSeg *CRoadSeg::AdvanceNode(unsigned short *node, signed char delta)
{
    CONV_STACK(delta);
    int v = *node + delta;
    if (v >= 0 && v < m_track->m_count) {
        *node = (unsigned short)v;
        return this;
    }
    if (m_track->m_loops) {
        *node = (unsigned short)((v + m_track->m_count) % m_track->m_count);
        return this;
    }
    unsigned short n = *node;
    CRoadSeg *r;
    unsigned char id = m_track->m_nodes[n].m_seg[0];   // RoadNextOnLink(&n, this, 0) expanded
    if (id == 0xFF)
        r = 0;
    else {
        n = m_track->m_nodes[n].m_next[0];
        r = &g_roadSegs[id];
    }
    if (!r) {
        r = RoadNextOnLink(&n, this, 1);
        if (!r)
            return 0;
    }
    return r;
}

// FUNCTION: 0x00175020 ?StepLink@CRoadSeg@@QAEPAU1@HPAG@Z
// Steps along link 0/1 to the neighbouring segment if its first node ahead is not blocked.
// Must stay as they are: m_track->m_nodes read each time, the null test on `s`, one `return 0`, `left` before `k`.
CRoadSeg *CRoadSeg::StepLink(int link, unsigned short *node)
{
    CRoadSeg *s = 0;
    unsigned short next;
    unsigned char id = m_track->m_nodes[*node].m_seg[link];
    if (id != 0xFF) {
        next = m_track->m_nodes[*node].m_next[link];
        s = &g_roadSegs[id];
    }
    if (s) {
        CRoadTrack *t = s->m_track;                 // ClearAhead(next, 1) expanded here
        unsigned short left = 1;
        unsigned short k = next;
        bool ok = true;
        while (left != 0) {
            left--;
            if ((t->m_nodes[k].m_flags & 7) == 5) { ok = false; break; }
            k++;
            if (k >= t->m_count) {
                if (!t->m_loops)
                    break;
                k = 0;
            }
        }
        if (ok) {
            *node = next;
            return s;
        }
    }
    return 0;
}
// FUNCTION: 0x00178520 ?RoadLaneState@@YGIPAUCAIPlanner@@PAUCRoadSeg@@G@Z
// Must stay a free function with this parameter order. airoad.h also declares it as a member, which is unused.
// Lane state of node `node` on this segment for the planner: 4 = blocked, 1 = lane free, 4/1
// from the planner's side flags otherwise.
unsigned __stdcall RoadLaneState(CAIPlanner *pl, CRoadSeg *seg, unsigned short node)
{
    unsigned r = 0;
    unsigned char kind = seg->m_track->m_nodes[node].m_flags & 7;
    const char *p = (const char *)pl;
    if (kind == 5)
        return 4;
    if (*(int *)((char *)pl->m_driver + 0x1920) == 0) {
        if (kind == 4)
            return 1;
    } else {
        if (!p[0x1F1] && kind == 4)
            r = p[0x291] ? 1 : 4;
        if (!p[0x1F0] && (kind == 1 || kind == 3) && *(int *)(p + 0x1FC)) {
            if (p[0x292])
                return r | 1;
            return r | 4;
        }
    }
    return r;
}

// The segment reached from node `n` of `s` along link `link` (0 / 1), or 0 at the end of the track.
static inline CRoadSeg *MvpLinkSeg(CRoadSeg *s, unsigned short n, int link, unsigned short *next)
{
    const CRoadNode &nd = s->m_track->m_nodes[n];
    *next = nd.m_next[link];
    return nd.m_seg[link] == 0xFF ? 0 : &g_roadSegs[nd.m_seg[link]];
}

// The driver's road position (CB3AIDriver +0x18C4 segment, +0x18C8 node), read fresh at each use as the game does.
static __forceinline CRoadSeg *DriverRoadSeg(const char *drv)
{
    return *(CRoadSeg *const *)(drv + 0x18C4);
}
static __forceinline unsigned short DriverRoadNode(const char *drv)
{
    return *(const unsigned short *)(drv + 0x18C8);
}

// UpdateCurrentSegment's view of the planner: the road position it keeps.
struct SPlannerRoad
{
    char           pad0[0x04];
    const char    *m_driver;            // +0x004
    char           pad8[0x1D4 - 0x08];
    CRoadSeg      *m_seg;               // +0x1D4
    unsigned short m_node;              // +0x1D8
    char           pad1DA[0x290 - 0x1DA];
    unsigned char  m_lane;               // +0x290
};

#if defined(_M_IX86) && _MSC_VER < 1400
#define HOPPED_FLAG(name) bool name             // unset, as in the original
#else
#define HOPPED_FLAG(name) bool name = false
#endif
// One walk of UpdateCurrentSegment's lane hop: from node `n` of the planner's segment along `link`, stop at the first
// segment whose node range is not clear ahead (or at the end of the track), hop to the first one whose lane check fails.
static __forceinline bool HopAlongLink(CAIPlanner *pl, SPlannerRoad &road, CRoadSeg *s, unsigned short n, int link)
{
    int slot = s->m_track->m_nodes[n].m_seg[link];
    int next = s->m_track->m_nodes[n].m_next[link];
    while (SegNodeClearInline(slot, next)) {
        if (!RoadLaneCheck(pl, slot, next, next + 8)) {
            road.m_seg = &g_roadSegs[slot];
            road.m_node = next;
            road.m_lane = 0;
            pl->ResetLanes();
            return true;
        }
        const CRoadNode &nx = g_roadSegs[slot].m_track->m_nodes[next];
        slot = nx.m_seg[link];
        next = nx.m_next[link];
    }
    return false;
}

// ONLY-MATCHING: both arms are equal, so it means just `value`; it makes the compiler choose other registers there.
#define EQ_ARMS(cond, value) ((cond) ? (value) : (value))

// FUNCTION: 0x00176290 UpdateCurrentSegment
// Keeps the planner's segment/node (+0x1D4/+0x1D8) on the car (the game's class is probably CB3AITarget):
// - no node yet: the driver's segment/node if clear, else the clear neighbour along link 0/1 (both clear: the
//   side of the lane centre the driver is on), else the nearest drivable segment (0x173CB0);
// - when the lanes beside the node are not side by side (0x178310), hop to the first linked segment whose lane
//   check (0x1785C0) fails, along link 0 then link 1;
// - then KeyNodeFlags 0x174050 against the car position steps the node +1 (bit 4) or -1 (bit 8), wrapping on a
//   looped track and handing over to the linked segment (or the nearest one) at the ends.
// The end-of-track arms' flag [esp+0xf] ("the link-0 hop was taken") is only ever set to true: the original declares it
// without a value, so when link 0 is not clear it reads stack garbage and may skip link 1. HOPPED_FLAG keeps that for the
// matching build and starts it at false everywhere else.
// Always returns true. The order of the reads (HopAlongLink's slot before the node index, slot1 before next0) must stay.
bool __stdcall UpdateCurrentSegment(CAIPlanner *pl)
{
    SPlannerRoad &road = *(SPlannerRoad *)pl;
    const char *drv = road.m_driver;
    const char *car = *(const char *const *)(drv + 0x2440);
    CVec4 carPos = *(const CVec4 *)(*(const char *const *)(car + 0x204) + 0x30);
    if (road.m_node == 0xFFFF) {
        // The driver's segment/node are read again where the game reads them (no local copies).
        CRoadSeg *dseg = DriverRoadSeg(drv);
        if (dseg) {
            unsigned short dnode = DriverRoadNode(drv);
            if (ClearAheadSeen(dseg->m_track, dnode, 1)) {
                road.m_seg = dseg;
                road.m_node = DriverRoadNode(drv);
            } else {
                const CRoadNode &nd = *DriverRoadSeg(drv)->Node(DriverRoadNode(drv));
                unsigned char slot1 = 0;    // ONLY-MATCHING: the early assignment changes the order of the stores
                unsigned char slot0 = nd.m_seg[0];
                slot1 = nd.m_seg[1];
                unsigned short next0 = nd.m_next[0];
                unsigned short next1 = nd.m_next[1];
                bool clear0 = SegNodeClear(slot0, next0);
                bool clear1 = SegNodeClear(slot1, next1);
                if (clear0 && !clear1) {
                    road.m_seg = &g_roadSegs[slot0];
                    road.m_node = next0;
                } else if (!clear0 && clear1) {
                    road.m_seg = &g_roadSegs[slot1];
                    road.m_node = next1;
                } else if (clear0 && clear1) {
                    // Both clear: the side of this node's lane centre the driver is on.
                    const unsigned short *w = (const unsigned short *)DriverRoadSeg(drv)->m_track->m_points
                                              + DriverRoadNode(drv) * 2;
                    const CVec4 *P = (const CVec4 *)g_pickupState[4];
                    CVec4 c = Vec4Add(Vec4Add(Vec4Add(P[w[0]], P[w[1]]), P[w[2]]), P[w[3]]);
                    c *= 0.25f;
                    c = Vec4Sub(*(const CVec4 *)(drv + 0x40), c);
                    CVec4 right;
                    dseg->GetRightVector(dnode, &right);
                    if (c.Dot(right) > 0.0f) {
                        road.m_seg = &g_roadSegs[slot0];
                        road.m_node = next0;
                    } else {
                        road.m_seg = &g_roadSegs[slot1];
                        road.m_node = next1;
                    }
                } else {
                    FindClosestDriveableAILaneSegment(&road.m_seg, &road.m_node, &road.m_lane, &carPos, (signed char)road.m_lane);
                }
            }
        } else {
            FindClosestDriveableAILaneSegment(&road.m_seg, &road.m_node, &road.m_lane, &carPos, (signed char)road.m_lane);
        }
    }

    // Lanes not side by side: hop to the first linked segment that fails the lane check, along link 0 then link 1
    // (the game expands the walk twice).
    {
        CRoadSeg *s = road.m_seg;
        unsigned short n = road.m_node;
        if (s->LanesAreSideBySide(n, pl, (unsigned short)(n + 8))) {
            if (!HopAlongLink(pl, road, road.m_seg, n, 0))
                HopAlongLink(pl, road, road.m_seg, n, 1);
        }
    }

    unsigned flags = road.m_seg->KeyNodeFlags(road.m_node, (CKeyCtx *)&carPos);
    unsigned short next;                // must be one variable for every link's node
    if (flags & 4) {
        CRoadSeg *s = road.m_seg;
        if (road.m_node == s->m_track->m_count - 1) {
            int at = road.m_node;
            if (s->m_track->m_loops) {
                road.m_node = 0;
                return true;
            }
            HOPPED_FLAG(hopped);
            next = s->m_track->m_nodes[at].m_next[0];
            unsigned char slot0 = s->m_track->m_nodes[at].m_seg[0];
            if (SegNodeClear(slot0, next)) {
                road.m_seg = &g_roadSegs[slot0];
                road.m_node = next;
                hopped = true;
            }
            if (!hopped) {
                unsigned char slot1 = s->m_track->m_nodes[at].m_seg[1];
                next = s->m_track->m_nodes[at].m_next[1];
                if (SegNodeClear(slot1, next)) {
                    road.m_seg = &g_roadSegs[slot1];
                    road.m_node = next;
                } else {
                    road.m_node = 0xFFFF;
                    const char *ent = *(const char *const *)(road.m_driver + 0x2440);
                    CVec4 pos = *(const CVec4 *)(*(const char *const *)(ent + 0x204) + 0x30);
                    FindClosestDriveableAILaneSegment(&road.m_seg, &road.m_node, &road.m_lane, &pos, (signed char)road.m_lane);
                }
            }
            pl->ResetLanes();
        } else {
            road.m_node++;
        }
        return true;
    }
    if (flags & 8) {
        if (road.m_node == 0) {
            CRoadSeg *s = road.m_seg;
            if (s->m_track->m_loops) {
                road.m_node = s->m_track->m_count - 1;
                return true;
            }
            const CRoadNode &nd0 = road.m_seg->m_track->m_nodes[0];
            unsigned char slot0 = nd0.m_seg[0];
            next = nd0.m_next[0];
            HOPPED_FLAG(hopped);
            if (SegNodeClear(slot0, next)) {
                road.m_seg = &g_roadSegs[slot0];
                road.m_node = next;
                hopped = true;
            }
            if (!hopped) {
                const CRoadNode &nd1 = EQ_ARMS(pl, road.m_seg)->m_track->m_nodes[0];
                unsigned char slot1 = nd1.m_seg[1];
                next = nd1.m_next[1];
                if (RoadRangeClear(slot1, 1, next)) {
                    road.m_seg = &g_roadSegs[slot1];
                    road.m_node = next;
                } else {
                    road.m_node = 0xFFFF;
                    // The returned position must be passed directly, without a local.
                    FindClosestDriveableAILaneSegment(&road.m_seg, &road.m_node, &road.m_lane,
                                                      &(const CVec4 &)(*(CCarEntity *const *)(road.m_driver + 0x2440))->GetPosition(),
                                                      (signed char)road.m_lane);
                }
            }
            pl->ResetLanes();
        } else {
            road.m_node--;
        }
        return true;
    }
    return true;
}

// UpdateTarget must make its next two calls through these inlines: called directly, UpdateRoadDistance 0x178190 and
// CalculateSplineVectors 0x178E10 would get another calling convention.
static __forceinline void CallNextTargetPosition(CAIPlanner *pl)
{
    pl->CalculateNextTargetPosition();
}
static __forceinline void CallSplineVectors(CAISplineBlock *b)
{
    b->CalculateSplineVectors();
}

// The driver's road position (CB3AIDriver +0x18C4 segment, +0x18C8 node, +0x18CA lane).
struct SDriverRoad
{
    char           pad0[0x18C4];
    CRoadSeg      *m_seg;               // +0x18C4
    unsigned short m_node;              // +0x18C8
    unsigned char  m_lane;              // +0x18CA
};

// UpdateTarget's walk from the planner's position along `link` towards the driver's segment `dseg`: true when it is
// reached, false at the end of the track. `end` is the last segment passed.
static __forceinline bool WalkToDriver(const SPlannerRoad &road, int link, const CRoadSeg *dseg, CRoadSeg *&end)
{
    end = road.m_seg;
    unsigned short n = road.m_node;
    while (end->Node(n)->m_seg[link] != 0xFF) {
        unsigned char slot = end->Node(n)->m_seg[link];
        n = end->Node(n)->m_next[link];
        end = &g_roadSegs[slot];
        if (end == dseg)
            return true;
    }
    return false;
}

// The second try (link 1). ONLY-MATCHING: the game reads the planner's node and segment again here (0x175C1E); the compiler
// barrier forces that. It makes no code of its own.
static __forceinline bool WalkToDriverAgain(const SPlannerRoad &road, int link, const CRoadSeg *dseg, CRoadSeg *&end)
{
    FIELDS_READ_AGAIN();
    return WalkToDriver(road, link, dseg, end);
}

// The same walk, given up at the first segment whose node reached is not clear ahead.
// `next` must be the caller's, one 16-bit variable for both clear walks: that decides the places on the stack.
static __forceinline bool WalkToDriverWhileClear(const SPlannerRoad &road, int link, const CRoadSeg *dseg, CRoadSeg *&end, unsigned short &next)
{
    const CRoadNode *nd = road.m_seg->Node(road.m_node);    // must stand before `end = ..`
    end = road.m_seg;
    unsigned char slot = nd->m_seg[link];
    next = nd->m_next[link];
    while (SegNodeClear(slot, next)) {
        end = &g_roadSegs[slot];
        if (end == dseg)
            return true;
        nd = end->Node(next);
        slot = nd->m_seg[link];
        next = nd->m_next[link];
    }
    return false;
}

// True if x lies strictly between -k and k.
static __forceinline bool WithinRange(float x, float k)
{
    return k > x && x > -k;
}

// FUNCTION: 0x00175b10 ?UpdateTarget@CAIPlanner@@QAEXXZ
// Keeps the planner's target segment/node (+0x1D4/+0x1D8) in step with the driver's road position
// (driver+0x18C4/+0x18C8/+0x18CA), advances the lane-change state m_cornerStage (0 -> 1 -> 2 -> 4) when the car passes the lane
// nodes m_cornerStartNode/m_cornerApexNode/m_218 (or is close to / level with its target point), and refreshes the target offset (+0x280),
// distance (+0x1E0), brake distance, spline vectors and behaviour. Without UpdateCurrentSegment the node would not follow
// the car and the rivals would steer for a point behind them.
// Must stay as they are: both sides of the segment compare read in place and dseg only behind it; the position as members
// of `road`, not through references; the segment stored before m_driver is read; slot1 read before n1.
void CAIPlanner::UpdateTarget()
{
    char *self = (char *)this;
    SPlannerRoad &road = *(SPlannerRoad *)this;
    bool force = false;
    if (m_forceTarget) {
        m_forceTarget = false;
        force = true;
    }
    if (!UpdateCurrentSegment(this))
        return;
    const SDriverRoad *drv = (const SDriverRoad *)m_driver;
    if (road.m_seg != drv->m_seg) {
        CRoadSeg *dseg = drv->m_seg;
        if (!dseg->LanesAreSideBySide(drv->m_node, this, (unsigned short)(drv->m_node + 8))) {
            road.m_seg = dseg;
            road.m_node = drv->m_node;
            road.m_lane = drv->m_lane;
        } else {
            unsigned short here = drv->m_node;
            unsigned short next;                // the node reached, one variable for both clear walks
            CRoadSeg *last;                     // the last segment of the link-1 walk (set by it)
            // The driver's segment reached along a link: the planner keeps its own position.
            if (!dseg->m_track->ClearAhead(here, 1)) {
                if (WalkToDriver(road, 0, dseg, last) || WalkToDriverAgain(road, 1, dseg, last))
                    goto located;
            } else {
                if (WalkToDriverWhileClear(road, 0, dseg, last, next) || WalkToDriverWhileClear(road, 1, dseg, last, next))
                    goto located;
            }
            if (dseg->m_track->ClearAhead(here, 1)) {
                road.m_seg = dseg;
                const SDriverRoad *d1 = (const SDriverRoad *)m_driver;
                road.m_node = d1->m_node;
                road.m_lane = d1->m_lane;
            } else {
                // The driver's node index read in the last segment's track (as the original does).
                const SDriverRoad *d2 = (const SDriverRoad *)m_driver;
                unsigned char slot = last->m_track->m_nodes[d2->m_node].m_seg[0];
                const CRoadNode &nd = last->m_track->m_nodes[d2->m_node];
                int n0 = nd.m_next[0];
                if (RoadRangeClear(slot, 1, (unsigned short)n0)) {
                    road.m_seg = &g_roadSegs[slot];
                    road.m_node = n0;
                    road.m_lane = d2->m_lane;
                } else {
                    const CRoadNode &nd1 = last->m_track->m_nodes[d2->m_node];
                    unsigned char slot1 = nd1.m_seg[1];
                    unsigned short n1 = nd1.m_next[1];
                    if (RoadRangeClear(slot1, 1, (unsigned short)n1)) {
                        road.m_seg = &g_roadSegs[slot1];
                        road.m_node = n1;
                        road.m_lane = d2->m_lane;
                    }
                }
            }
        }
        ResetLanes();
        force = true;
    }
located:
    CVec4 d;
    d = Vec4Sub(m_targetPoint, m_driver->m_car->GetPosition());
    float len = d.Length();
    if (g_aiTuning.m_distUpdateTargetPos > len)
        force = true;
    CRoadSeg *s = road.m_seg;
    unsigned short n = road.m_node;
    CVec4 dir;
    s->Point(n, &dir);
    dir.y = 0.0f;
    dir.Normalise();
    float dot = dir.Dot(d);
    bool step = WithinRange(dot, g_aiTuning.m_perpDistUpdateTargetPos) ? true : force;
    bool calc = false;
    switch (m_cornerStage) {
    case 0:
        if (step || s->IsBefore(n, (unsigned short)m_cornerStartNode)) {
            m_cornerStage = 1;
            calc = true;
        }
        break;
    case 1:
        if (step || s->IsBefore(n, (unsigned short)m_cornerApexNode)) {
            m_cornerStage = 2;
            calc = true;
        }
        break;
    case 2:
        if (step || s->IsBefore(n, (unsigned short)m_node218)) {
            m_cornerStage = 4;
            m_cornerKind = 2;
            calc = true;
        }
        break;
    }
    if (calc) {
        CallNextTargetPosition(this);
        UpdateDriftFlag();
    }
    ((CVec4 *)(self + 0x280))->v = Vec4Sub(m_targetPoint, m_driver->m_car->GetPosition()).v;
    *(float *)(self + 0x1E0) = DistanceToCarSeg();
    UpdateBrakeDistance();
    CallSplineVectors((CAISplineBlock *)&m_path);
    ((CAIBehaviour *)&m_behaviourState)->Update();
}

// FUNCTION: 0x00176090 ?ResetLanes@CAIPlanner@@QAEXXZ
// Resets the lane-tracking state to "no lane": nodes follow the planner's node, side slots empty.
void CAIPlanner::ResetLanes()
{
    m_cornerKind = m_cornerStage = 2;
    m_node218 = m_node;
    m_cornerSide = 5;
    m_1f3 = 0;
    *(unsigned short *)& m_cornerStartNode = 0xFFFF;
    m_node210 = m_node;
    *(unsigned short *)& m_cornerApexNode = 0xFFFF;
    *(unsigned short *)& m_2a4 = 0xFFFF;
    *(unsigned short *)& m_2a6 = 0xFFFF;
    m_cornerStart.v = _mm_setzero_ps();
    m_cornerApex.v = _mm_setzero_ps();
    m_cornerExit.v = _mm_setzero_ps();
    (*m_edgeSegs) = 0xFF;
    *(unsigned short *)& (*m_edgeNodes) = 0xFFFF;
    (*m_edgeSides) = 16;
    m_edgeSegs[1] = 0xFF;
    *(unsigned short *)& m_edgeNodes[1] = (signed char) 0xFF;
    m_edgeSides[1] = 16;
    m_edgeSegs[2] = 0xFF;
    *(unsigned short *)& 2 [m_edgeNodes] = 0xFFFF;
    m_edgeSides[2] = 16;
    m_exitDir.v = _mm_setzero_ps();
}


// FUNCTION: 0x00175390 ?AILanePoint@@YGXPAUCAISegHolder@@GHPAUCVec4@@@Z
// The road point at a node's left (side == 1) or right edge, after following the node's link
// (side == 1: link 0, else link 1) through successive segments while the node reached is clear.
// `lane` is the segment and `seg` the node index.
void __stdcall AILanePoint(CAISegHolder *lane, unsigned short seg, int side, CVec4 *out)
{
    unsigned short node = seg;
    unsigned pt;
    int link;
    if (side == 1) {
        pt = ((const SRoadPtPair *)((CRoadSeg *)lane)->m_track->m_points)[node].m_a;
        link = 0;
    } else {
        pt = ((const SRoadPtPair *)((CRoadSeg *)lane)->m_track->m_points)[node].m_b;
        link = 1;
    }
    CRoadSeg *w = (CRoadSeg *)lane;
    unsigned char id = w->m_track->m_nodes[node].m_seg[link];
    unsigned short next = w->m_track->m_nodes[node].m_next[link];
    while (SegNodeClearInline(id, next)) {      // id and next must be read in front of the loop and again at its end
        w = &g_roadSegs[id];
        if (side == 1)
            pt = ((const SRoadPtPair *)w->m_track->m_points)[next].m_a;
        else
            pt = ((const SRoadPtPair *)w->m_track->m_points)[next].m_b;
        id = w->m_track->m_nodes[next].m_seg[link];
        next = w->m_track->m_nodes[next].m_next[link];
    }
    *out = ((const CVec4 *)g_pickupState[4])[pt];
}

#pragma inline_depth(0)             // the game calls CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x001754b0
// Signed distance of `pos` from the lane's start point along the lane's flat right vector
// (direction x up, y cleared, normalised), divided by AILaneLength. `lane` is the segment, `seg` the node index.
float __stdcall AILaneOffset(CAISegHolder *lane, unsigned short seg, const CVec4 *pos)
{
    float len = AILaneLength(seg, lane, seg);
    CVec4 dir;
    ((CRoadSeg *)lane)->Point(seg, &dir);
    // Vec4Cross(dir, g_vecUp), written out: inline_depth(0) would also out-line the header inline
    __m128 a1 = _mm_shuffle_ps(dir.v, dir.v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    dir.v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    dir.y = 0.0f;
    dir.Normalise();
    CVec4 p;
    AILanePoint(lane, seg, 1, &p);
    __m128 sq = _mm_mul_ps(_mm_sub_ps(pos->v, p.v), dir.v);       // Dot(pos - p, dir)
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 sum3 = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    sum3 = _mm_add_ss(sum3, zwxy);
    float d;
    _mm_store_ss(&d, sum3);
    return d / len;
}
#pragma inline_depth()

// A node of a road track (10 bytes): the links to the next segments live at +4/+5 (segment) and +6/+8 (node).
struct SRoadNodeLinks
{
    unsigned short m_0;
    unsigned short m_2;
    unsigned char  m_seg;               // +0x04
    unsigned char  m_seg2;              // +0x05
    unsigned short m_node;              // +0x06
    unsigned short m_node2;             // +0x08
};

// CRoadSeg::IsBefore 0x174A50 as CalculateNextTargetPosition expands it: one compare per sign.
static __forceinline bool SegIsBefore(const CRoadSeg *s, unsigned short a, unsigned short b)
{
    CRoadTrack *t = s->m_track;
    int half = t->m_count >> 1;
    int d = a - b;
    if (t->m_loops) {
        if (d >= 0) {
            if (d < half)
                return true;
            return false;
        }
        if (d >= -half)
            return false;
        return true;
    }
    if (d >= 0)
        return true;
    return false;
}

// UpdateRoadDistance 0x178190 as CalculateNextTargetPosition expands it at its last two exits.
static __forceinline void UpdateRoadDistanceInl(CAIPlanner *p)
{
    *(float *)((char *)p + 0x1DC) = (*(CRoadSeg **)((char *)p + 0x1D4))->Distance(p->m_node210, &p->m_targetPoint, 0.0f);
}

// The lane's three edge points (current, middle, far) on the side the lane step picked (1 = left, 2 = right).
// The side and the first node must be parameters: after the lane step the game tests its own copies (0x177075, 0x1770A6).
static __forceinline void LaneEdgeSetup(CAIPlanner *p, const int &side, const unsigned short &first)
{
    if (side == 2) {
        p->CalculateNearEdgePosition(first, 2, &p->m_cornerStart, (unsigned char *)&p->m_edgeSegs[0], (unsigned short *)&p->m_edgeNodes[0]);
        p->CalculateNearEdgePosition(p->m_node218, 2, &p->m_cornerExit, (unsigned char *)&p->m_edgeSegs[2], (unsigned short *)&p->m_edgeNodes[2]);
        p->CalculateEdgePosition(p->m_cornerApexNode, p->m_cornerStartNode, 1, &p->m_cornerApex, (unsigned char *)&p->m_edgeSegs[1], (unsigned short *)&p->m_edgeNodes[1]);
        p->m_edgeSides[0] = 2;
        p->m_edgeSides[1] = 1;
        p->m_edgeSides[2] = 2;
    } else {
        p->CalculateNearEdgePosition(first, 1, &p->m_cornerStart, (unsigned char *)&p->m_edgeSegs[0], (unsigned short *)&p->m_edgeNodes[0]);
        p->CalculateNearEdgePosition(p->m_node218, 1, &p->m_cornerExit, (unsigned char *)&p->m_edgeSegs[2], (unsigned short *)&p->m_edgeNodes[2]);
        p->CalculateEdgePosition(p->m_cornerApexNode, p->m_cornerStartNode, 2, &p->m_cornerApex, (unsigned char *)&p->m_edgeSegs[1], (unsigned short *)&p->m_edgeNodes[1]);
        p->m_edgeSides[0] = 1;
        p->m_edgeSides[1] = 2;
        p->m_edgeSides[2] = 1;
    }
}

// Moves the planner onto a node of another segment and forgets its lane.
static __forceinline void StepOntoRoad(CAIPlanner *p, CRoadSeg *road, unsigned short node)
{
    SPlannerRoad &at = *(SPlannerRoad *)p;
    at.m_seg = road;
    at.m_node = node;
    at.m_lane = 0;
}

// The planner's current road segment. TODO: CAIPlanner's +0x1D4 as a member.
static __forceinline CRoadSeg *&SegOf(CAIPlanner *p)
{
    return ((SPlannerRoad *)p)->m_seg;
}

// The lane node to head for, with the state that says which of the three it is (0 near, 1 middle, 2 far).
static __forceinline void ChooseLaneNode(CAIPlanner *p, int state, unsigned short node)
{
    p->m_cornerStage = state;
    p->m_node210 = node;
}

// FUNCTION: 0x00176af0
// Moves the planner's target on to the next lane step and chooses which of its three nodes (m_cornerStartNode near, m_cornerApexNode middle,
// m_node218 far) to head for. The repeated ends, the two whole AILaneStep calls and the order of the stores must stay.
void CAIPlanner::CalculateNextTargetPosition()
{
    CONV_STACK_THIS();
    char *base = (char *)this;
    // The segment, the state (m_cornerStage), the chosen node (m_node210) and m_driftCorner must be used as members, not through references.

    if (m_cornerKind != 0 && m_cornerKind != 1) {
        // Lane following is off (or being re-acquired): step the lanes, hopping to the linked segments until
        // one has a lane step (link 0 first, then link 1).
        if (!StepLanes()) {
            CRoadSeg *startSeg = SegOf(this);
            int startNode = (unsigned short)m_node;
            do {
                int here = (unsigned short)m_node;
                const SRoadNodeLinks *nl = (const SRoadNodeLinks *)SegOf(this)->m_track->m_nodes + here;
                unsigned char next = nl->m_seg;
                unsigned short nextNode = nl->m_node;
                if (RoadLaneCheck(this, next, nextNode, nextNode + 8) & 4) {
                    SegOf(this) = startSeg;
                    m_node = startNode;
                    goto link1;
                }
                StepOntoRoad(this, &g_roadSegs[next], nextNode);
                ResetLanes();
            } while (!StepLanes());
            goto stepped;
        link1:
            do {
                int here = (unsigned short)m_node;
                const SRoadNodeLinks *nl = (const SRoadNodeLinks *)SegOf(this)->m_track->m_nodes + here;
                unsigned char next = nl->m_seg2;
                unsigned short nextNode = nl->m_node2;
                if (RoadLaneCheck(this, next, nextNode, nextNode + 8) & 4)
                    goto noStep;
                StepOntoRoad(this, &g_roadSegs[next], nextNode);
                ResetLanes();
            } while (!StepLanes());
            goto stepped;
        noStep:
            // no lane step found: start from the node itself, half way along its track
            m_cornerSide = 0;
            m_cornerStartNode = m_node;
            m_node218 = SegOf(this)->m_track->m_count - 1;
            m_cornerApexNode = (short)(((unsigned short)m_node218 + (unsigned short)m_cornerStartNode) / 2);
            *(float *)(base + 0x298) = 5000.0f;
            *(float *)(base + 0x29C) = 5000.0f;
            *(float *)(base + 0x2A0) = 0.1f;
            m_cornerSide = 0;
            m_cornerKind = 1;
            *(char *)(base + 0x213) = 0;
        }
    stepped:
        m_edgeSegs[0] = -1;
        m_edgeNodes[0] = -1;
        m_edgeSegs[1] = -1;
        m_edgeNodes[1] = -1;
        m_edgeSegs[2] = -1;
        m_edgeNodes[2] = -1;
        if (m_cornerSide != 0)
            LaneEdgeSetup(this, m_cornerSide, *(const unsigned short *)&m_cornerStartNode);
        {
            if (SegIsBefore(SegOf(this), m_node, m_cornerApexNode))
                goto apply_node218;
            unsigned short first = (unsigned short)m_cornerStartNode;
            if (SegOf(this)->IsBefore((unsigned short)m_node, first)) {
                m_node210 = m_cornerApexNode;
                m_cornerStage = 1;
                ApplyLaneChoice();
                UpdateRoadDistance();
                return;
            }
            m_cornerStage = 0;
            m_node210 = first;
            *(char *)&m_driftCorner = 0;
            ApplyLaneChoice();
            UpdateRoadDistance();
            return;
        }
    apply_node218:
        ChooseLaneNode(this, 2, m_node218);     // through the helper: it loads the node before it stores the state
        ApplyLaneChoice();                      // every path must have its own copy of the end
        UpdateRoadDistanceInl(this);
        return;
    } else {
        switch (m_cornerStage) {
        case 1:
            ApplyLaneChoice();
            UpdateRoadDistanceInl(this);
            return;
        case 2: {
            {
                CRoadSeg *s = SegOf(this);
                int n = (unsigned short)m_node218 + 12;
                if (s->m_track->m_loops)
                    n = (n + s->m_track->m_count) % s->m_track->m_count;
                else
                    n = Clamp(n, 0, s->m_track->m_count - 1);
                int ahead = (unsigned short)n;
                unsigned short a, b, c;
                float d, e, f;
                char i, j;
                int g, h;
                bool ok;
                if (g_pickupState[6] > 0)
                    ok = AILaneStep(this, SegOf(this), (unsigned short)m_cornerApexNode, (short *)&a, (short *)&b, (short *)&c, &d, &e,
                                    &f, &g, &h, &i, &j);
                else
                    ok = AILaneStep(this, SegOf(this), (unsigned short)m_2a6, (short *)&a, (short *)&b, (short *)&c, &d, &e,
                                    &f, &g, &h, &i, &j);
                if (ok && g != 0) {
                    CRoadSeg *road = SegOf(this);
                    unsigned short first = a;
                    if (road->IsBefore(ahead, first)) {
                        unsigned short here = (unsigned short)m_node;
                        m_cornerKind = 0;
                        if (road->IsBefore(first, here)) {
                            m_cornerStage = 0;
                            m_node210 = first;
                            *(char *)&m_driftCorner = 0;
                        } else if (road->IsBefore(b, here)) {
                            m_cornerStage = 1;
                            m_node210 = b;
                        } else {
                            m_cornerStage = 2;
                            m_node210 = c;
                        }
                        // The order of these statements must stay: it decides the registers.
                        m_cornerApexNode = b;
                        m_node218 = c;
                        m_cornerSide = g;
                        *(float *)(base + 0x298) = d;
                        *(float *)(base + 0x29C) = e;
                        *(float *)(base + 0x2A0) = f;
                        m_cornerKind = h;
                        *(char *)(base + 0x213) = i;
                        m_1f3 = j;
                        m_cornerStartNode = first;
                        m_edgeSegs[0] = -1;
                        m_edgeNodes[0] = -1;
                        m_edgeSegs[1] = -1;
                        m_edgeNodes[1] = -1;
                        m_edgeSegs[2] = -1;
                        m_edgeNodes[2] = -1;
                        LaneEdgeSetup(this, g, a);
                        ApplyLaneChoice();
                        UpdateRoadDistance();
                        return;
                    }
                }
            }
            ApplyLaneChoice();
            UpdateRoadDistanceInl(this);
            return;
        }
        default:
            return;
        }
    }
}

// FUNCTION: 0x001771d0
// Steps the planner's lane state: from its lane-following node (+0x210) or, when that is unset,
// from the planner's node (+0x1D8). The two calls differ only in that argument.
bool CAIPlanner::StepLanes()
{
    char *base = (char *)this;
    if ((unsigned short)m_node210 == 0xFFFF) {
        return AILaneStep(this, *(CRoadSeg **)(base + 0x1D4), (unsigned short)m_node, &m_cornerStartNode, &m_cornerApexNode, &m_node218,
                          (float *)(base + 0x298), (float *)(base + 0x29C), (float *)(base + 0x2A0),
                          &m_cornerSide, &m_cornerKind, base + 0x213, &m_1f3);
    }
    return AILaneStep(this, *(CRoadSeg **)(base + 0x1D4), (unsigned short)m_node210, &m_cornerStartNode, &m_cornerApexNode, &m_node218,
                      (float *)(base + 0x298), (float *)(base + 0x29C), (float *)(base + 0x2A0),
                      &m_cornerSide, &m_cornerKind, base + 0x213, &m_1f3);
}

// An entry of the lane-step table (g_pickupState[2], 12 bytes, sorted by m_seg; count g_pickupState[6]).
struct SLaneStepEntry
{
    unsigned short m_a;                 // +0x00
    unsigned short m_node;              // +0x02
    unsigned short m_c;                 // +0x04
    unsigned short m_d;                 // +0x06 (a float for the caller)
    unsigned char  m_seg;               // +0x08
    unsigned char  m_09;
    unsigned char  m_flags;             // +0x0A bit 2: j; low two bits: the state
    unsigned char  m_0b;
};
#define LANE_TABLE ((SLaneStepEntry *)g_pickupState[2])

// Node `x` moved within the track: wrapped on a loop, else clamped to the range.
// The track must be read from the segment at each use, not passed in.
static __forceinline unsigned short LaneWrapNode(const CRoadSeg *seg, int x)
{
    if (seg->m_track->m_loops)
        return (unsigned short)((x + seg->m_track->m_count) % seg->m_track->m_count);
    return (unsigned short)Clamp(x, 0, seg->m_track->m_count - 1);
}

// Moves a node `delta` along the segment's track (wrapping on a loop, clamped otherwise).
// The two returns must stay (one reassigned `node` gives other code in AILaneStep).
static __forceinline unsigned short LaneStepNode(const CRoadSeg *seg, unsigned short node, short delta)
{
    if (!delta)
        return node;
    return LaneWrapNode(seg, node + delta);
}

// The tail of the lane step: the angle (degrees) between the directions at the two nodes.
#define LANE_STEP_ANGLE(self, seg)     do {         (seg)->Point((self)->m_cornerStartNode, &p0);         (seg)->Point((self)->m_node218, &p1);         p0.Normalise();         p1.Normalise();         *(float *)((char *)(self) + 0x2A0) = AIAcosf(p0.Dot(p1)) * 57.29578f;     } while (0)

// FUNCTION: 0x001772a0
// Looks the segment up in the lane table (sorted by segment): the nearest corner entry ahead of `node` gives the lane
// state, and its first and last nodes are moved outwards by the corner distance, which grows with the speed (more when
// drifting). Without one, a corner whose last node is still ahead is taken as it is. *f = the corner's angle in degrees.
bool __stdcall AILaneStep(CAIPlanner *self, CRoadSeg *seg, unsigned short node, short *a, short *b, short *c,
                          float *d, float *e, float *f, int *g, int *h, char *i, char *j)
{
    CONV_STACK(self); CONV_STACK(seg); CONV_STACK(node); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    CONV_STACK(d); CONV_STACK(e); CONV_STACK(f); CONV_STACK(g); CONV_STACK(h); CONV_STACK(i); CONV_STACK(j);
    CVec4 p0, p1;                       // LANE_STEP_ANGLE's two directions: must be one pair for both uses
    int best = 10000;
    for (int k = 0; k < g_pickupState[6]; k++) {
        int ent = LANE_TABLE[k].m_seg;
        int id = *(int *)seg;
        if (id == ent) {
            int dist = LANE_TABLE[k].m_node - node;
            if (dist < 0)
                dist = seg->m_track->m_loops ? dist + seg->m_track->m_count : 10000;
            if (dist < best && dist > 0) {
                best = dist;
                *a = LANE_TABLE[k].m_a;
                *b = LANE_TABLE[k].m_node;
                *c = LANE_TABLE[k].m_c;
                *d = (float)LANE_TABLE[k].m_d;
                *j = (LANE_TABLE[k].m_flags & 4) == 4;
                *e = 0.0f;
                *f = 0.0f;
                unsigned char st = LANE_TABLE[k].m_flags & 3;
                if (st == 0) {
                    *g = 0;
                    *h = 1;
                    *i = 0;
                } else if (st == 1) {
                    *g = 2;
                    *h = 0;
                } else {
                    *g = 4;
                    *h = 0;
                }
            }
        } else if (id < ent) {
            break;
        }
    }
    if (best < 10000) {
        float v = self->m_driver->m_car->m_speed * 2.2369363f;
        v = v * 0.00666666683f;             // 1/150: the full extra distance from 150 mph on
        float t = MinF(v, 1.0f);
        unsigned short total;
        unsigned short extra;
        if (*(float *)((char *)self + 0x1EC) > *d) {
            *i = 1;
            extra = (unsigned short)(g_aiTuning.m_cornerExtraSegmentsDrifting * t);
            total = extra + g_aiTuning.m_cornerStartSegmentsDrifting;
        } else {
            *i = 0;
            extra = (unsigned short)(g_aiTuning.m_cornerExtraSegments * t);
            total = extra + g_aiTuning.m_cornerStartSegments;
        }
        short step = (short)total;
        const CRoadSeg *road = seg;         // must be a local, not the parameter
        *a = LaneStepNode(road, *a, (short)-step);
        *c = LaneStepNode(road, *c, step);
        LANE_STEP_ANGLE(self, seg);
        return true;
    }
    for (int k = 0; k < g_pickupState[6]; k++) {
        int id = *(int *)seg;
        if (id == LANE_TABLE[k].m_seg) {
            int dist = LANE_TABLE[k].m_c - node;     // the corner's last node here, not m_node (0x1776B0)
            if (dist < 0) {
                if (!seg->m_track->m_loops)
                    continue;
                dist += seg->m_track->m_count;
            }
            if (dist >= 10000 || dist <= 0)
                continue;
            *a = LANE_TABLE[k].m_a;
            *b = LANE_TABLE[k].m_node;
            *c = LANE_TABLE[k].m_c;
            *d = (float)LANE_TABLE[k].m_d;
            *j = (LANE_TABLE[k].m_flags & 4) == 4;
            *e = 0.0f;
            *f = 0.0f;
            unsigned char st = LANE_TABLE[k].m_flags & 3;
            if (st == 0) {
                *g = 0;
                *h = 1;
                *i = 0;                     // must be written in both arms of the outer test
            } else {
                if (st == 1) {
                    *g = 2;
                    *h = 0;
                } else {
                    *g = 4;
                    *h = 0;
                }
                *i = 0;
            }
            LANE_STEP_ANGLE(self, seg);
            return true;
        } else if (id < LANE_TABLE[k].m_seg) {
            break;
        }
    }
    return false;
}

// 0x178B80 (defined below). Must be a free function with this parameter order: they decide the registers.
void __stdcall AILaneAfter(CVec4 *at, CAILaneView *v, unsigned short node, int unk, CVec4 *out);

// AILaneLerp must call 0x178B80 through this inline: a direct call would change the callee's calling convention.
static __forceinline void LaneAfter(CVec4 *at, CAILaneView *v, unsigned short node, int unk, CVec4 *out)
{
    AILaneAfter(at, v, node, unk, out);
}

// The point `t` (a fraction of the flat link length) along link `node`; a degenerate link gives its end point.
// As CAIPlanner::PointAlong (0x1781C0) plus that case. Must be defined under inline_depth(0): the game calls
// CVec4::Normalise (0x11640) and SegLength out of line here.
#pragma inline_depth(0)
static __forceinline void LanePointAt(CAILaneView *v, unsigned short node, CVec4 *out, float t)
{
    const CAILaneLink *l = v->m_links->m_links + node;
    if (l->m_a != l->m_b) {
        CVec4 a;
        a.v = ((const CVec4 *)g_pickupState[4])[l->m_a].v;
        CVec4 d;
        d.v = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[l->m_b].v, a.v);
        d.Normalise();
        float s = v->SegLength(node) * t;
        CVec4 m;
        m.v = _mm_mul_ps(d.v, _mm_load1_ps(&s));
        out->v = _mm_add_ps(m.v, a.v);
    } else {
        unsigned short ia = l->m_a;
        out->v = ((const CVec4 *)g_pickupState[4])[ia].v;
    }
}
#pragma inline_depth()

// FUNCTION: 0x00178ad0
// The point `t` (a fraction of the flat link length) along link `node` of a lane view, written to *out and then
// moved sideways where the lane must be left (AILaneAfter 0x178B80). `unk` is the spline block.
void __stdcall AILaneLerp(int unk, CAILaneView *v, unsigned short node, CVec4 *out, float t)
{
    LanePointAt(v, node, out, t);
    LaneAfter(out, v, node, unk, out);
}

// The game calls CVec4::Normalise (0x11640) and SegLength out of line in Distance but expands CVec4::Dot: only these
// wrappers may stand under inline_depth(0).
#pragma inline_depth(0)
static __forceinline void DistNormalise(CVec4 &d) { d.Normalise(); }
static __forceinline float DistSegLength(CAILaneView *v, unsigned short node) { return v->SegLength(node); }
#pragma inline_depth()

// FUNCTION: 0x00175930
// How far `pos` is along link `node` (from its first to its second point), between `f` from either end, as a
// fraction of the usable length (0.5 for a degenerate link). `extern inline` must stay: it changes the code of 0x178E10.
extern inline __declspec(noinline) float CRoadSeg::Distance(unsigned short node, CVec4 *pos, float f)
{
    CAILaneView *v = (CAILaneView *)this;
    const CAILaneLink *l = v->m_links->m_links + node;
    float r;                            // must be one result variable, built in two steps
    if (l->m_b != l->m_a) {
        CVec4 p0;
        p0.v = ((const CVec4 *)g_pickupState[4])[l->m_a].v;
        CVec4 d;
        d.v = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[l->m_b].v, p0.v);
        DistNormalise(d);
        CVec4 rel;
        rel.v = _mm_sub_ps(pos->v, p0.v);
        float dot = rel.Dot(d);
        r = dot - f;
        r = r / (DistSegLength(v, node) - f * 2.0f);
    } else
        r = 0.5f;
    return r;
}

// FUNCTION: 0x00175860
// Fraction (capped at 1) of the way along link `node`'s span that `pos` projects to.
float CRoadSeg::DistanceTo(unsigned short node, CVec4 *pos)
{
    // Every distance must be read through m_track again, without a local.
    float len;
    if (node > 0)
        len = ((const CRoadDist *)m_track->m_04)[node].m_d - ((const CRoadDist *)m_track->m_04)[node - 1].m_d;
    else
        len = ((const CRoadDist *)m_track->m_04)[node].m_d;
    CVec4 dir;
    Point(node, &dir);
    DistNormalise(dir);                 // 0x175860 calls CVec4::Normalise (0x11640) and Point out of line
    const CAILaneLink *l = ((const CAILaneLinks *)m_track)->m_links + node;
    __m128 sq = _mm_mul_ps(_mm_sub_ps(pos->v, ((const CVec4 *)g_pickupState[4])[l->m_a].v), dir.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 sum3 = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    sum3 = _mm_add_ss(sum3, zwxy);
    float dot;
    _mm_store_ss(&dot, sum3);
    float one = 1.0f;
    float t = dot / len;
    return MinF(t, one);
}

#pragma inline_depth(0)             // FollowLink / GetSplineIndices below: the game calls the helpers out of line

// FUNCTION: 0x001750c0 ?FollowLink@CRoadSeg@@QAEPAU1@PAGH@Z
// Follows `link` from *node, hopping segment to segment while the node reached is blocked
// (kind 5); returns the segment where it settled (0 if the link runs out) and updates *node.
// The same forms must stay as in StepLink 0x175020.
CRoadSeg *CRoadSeg::FollowLink(unsigned short *node, int link)
{
    CRoadSeg *seg = 0;
    unsigned short next;
    unsigned char id = m_track->m_nodes[*node].m_seg[link];
    if (id != 0xFF) {
        next = m_track->m_nodes[*node].m_next[link];
        seg = &g_roadSegs[id];
    }
    while (seg) {
        CRoadTrack *t = seg->m_track;           // ClearAhead(next, 1) expanded here
        unsigned short left = 1;
        unsigned short k = next;
        bool ok = true;
        while (left != 0) {
            left--;
            if ((t->m_nodes[k].m_flags & 7) == 5) { ok = false; break; }
            k++;
            if (k >= t->m_count) {
                if (!t->m_loops)
                    break;
                k = 0;
            }
        }
        if (ok) {
            *node = next;
            return seg;
        }
        id = seg->m_track->m_nodes[next].m_seg[link];
        if (id == 0xFF)
            break;
        next = seg->m_track->m_nodes[next].m_next[link];
        seg = &g_roadSegs[id];
    }
    return 0;
}

#pragma inline_depth()

#pragma inline_depth(0)
// FUNCTION: 0x00178d20 ?GetSplineIndices@CRoadTrack@@QAE_NGPAH@Z
// The six spline control indices around `node` (node-1, node, node+1 .. node+4), wrapped on a
// looped track or with the index clamped to the track otherwise; false when the track has fewer
// than six nodes. The looped arm must use the parameter itself, not a copy.
bool CRoadTrack::GetSplineIndices(unsigned short node, int *out)
{
    int count = m_count;
    if (count < 6)
        return false;
    if (m_loops) {
        out[0] = node - 1;
        out[2] = node + 1;
        out[3] = node + 2;
        out[4] = node + 3;
        out[5] = node + 4;
        out[1] = node;
        if (node == count - 4) {
            out[5] = 0;
        } else if (node == count - 3) {
            out[4] = 0;
            out[5] = 1;
        } else if (node == count - 2) {
            out[3] = 0;
            out[4] = 1;
            out[5] = 2;
        } else if (node == count - 1) {
            out[2] = 0;
            out[3] = 1;
            out[4] = 2;
            out[5] = 3;
        } else if (node == 0) {
            out[0] = count - 1;
        }
    } else {
        int p = (unsigned short)Clamp(node, 1, count - 5);
        out[0] = p - 1;
        out[2] = p + 1;
        out[1] = p;
        out[3] = p + 2;
        out[4] = p + 3;
        out[5] = p + 4;
    }
    return true;
}
#pragma inline_depth()

// FUNCTION: 0x00174960
// Keeps a car's key (handle *hp, index *idxp) up to date for the position ctx (its first three
// floats): finds a key when there is none yet, re-looks it up, and optionally scores it into *out.
// False when ctx is the zero vector or the key table is empty.
bool KeyAcquire(CKeyHandle **hp, unsigned char *flag, float *out, bool alt, unsigned short *idxp, CKeyCtx *ctx)
{
    CONV_STACK(hp);
    unsigned short idx = *idxp;
    CKeyHandle *h = *hp;
    const float *c = (const float *)ctx;
    if ((c[0] == 0.0f && c[1] == 0.0f && c[2] == 0.0f) || g_pickupState[5] <= 0)
        return false;
    if (h == 0 || idx == -1) {
        KeyFind(&h, &idx, flag, ctx);
        if (h == 0)
            return false;
        *hp = h;
        *idxp = idx;
        *flag = 0;
    }
    unsigned short found = idx;
    h = KeyLookup(idx, (unsigned)h, &found, ctx);
    *hp = h;
    *idxp = found;
    *flag = 0;
    if (out != 0) {
        if (alt)
            *out = h->ScoreAlt(found, ctx);
        else
            *out = h->Score(found, ctx);
    }
    return true;
}
#undef PT
#undef POS

// FUNCTION: 0x00175570 ?KeyLookup@@YIPAUCKeyHandle@@GIPAGPAUCKeyCtx@@@Z
// Walks the road from `seg` (passed as `id`) and node *idx towards the node that `ctx` is nearest (at most 0x80
// steps, never reversing the direction it came from), writes that node to *idx and returns its segment.
// The last two arms must assign `cur` directly, without a local for the next node.
CKeyHandle * __fastcall KeyLookup(unsigned short idxHint, unsigned id, unsigned short *idx, CKeyCtx *ctx)
{
    CRoadSeg *seg = (CRoadSeg *) id;
    unsigned short node = *idx;
    unsigned short cur = node;
    int from = 16;
    int count = 0;
    unsigned flags;
    for (flags = seg->KeyNodeFlags(node, ctx); flags; flags = seg->KeyNodeFlags(node, ctx)) {
        if (0x80 == ++count) {
            break;
        }
        if (flags & 4) {
            if (from == 8) {
                break;
            }
            CRoadSeg *s = seg->AdvanceNode(&cur, 1);
            if (!s) {
                break;
            }
            from = 4;
            node = cur;
            seg = s;
        } else if (flags & 8) {
            if (from == 4) {
                break;
            }
            CRoadSeg *s = seg->AdvanceNode(&cur, -1);
            if (!s) {
                break;
            }
            from = 8;
            node = cur;
            seg = s;
        } else if (flags & 1) {
            if (from == 2) {
                break;
            }
            CRoadNode *nd = &seg->m_track->m_nodes[cur];
            if (nd->m_seg[0] == 0xFF) {
                break;
            }
            cur = nd->m_next[0];
            CRoadSeg *s = &g_roadSegs[nd->m_seg[0]];
            if (!s) {
                break;
            }
            from = 1;
            node = cur;
            seg = s;
        } else if (flags & 2) {
            if (from == 1) {
                break;
            }
            CRoadNode *nd = &seg->m_track->m_nodes[cur];
            if (nd->m_seg[1] == 0xFF) {
                break;
            }
            cur = nd->m_next[1];
            CRoadSeg *s = &g_roadSegs[nd->m_seg[1]];
            if (!s) {
                break;
            }
            from = 2;
            node = cur;
            seg = s;
        }
    }
    *idx = node;
    return (CKeyHandle *) seg;
}

// FUNCTION: 0x00175a10
// Starts the planner: resets the path follower and the behaviour timer, clears every lane/steering
// slot and sets the "no node yet" markers. Always returns true.
bool CAIPlanner::Prepare()
{
    CAIPathReset((CAIPathState *)&m_path, (int)m_driver);
    ((CAIBehaviour *)&m_behaviourState)->Start((CAIOwner *)m_driver);
    char *b = (char *)this;
    m_targetPoint.v = _mm_setzero_ps();
    m_roadSpeed = 0.0f;
    ((CVec4 *)(b + 0x280))->v = _mm_setzero_ps();
    b[0x212] = 0;
    b[0x213] = 0;
    *(int *)(b + 0x1D4) = 0;
    m_forceTarget = true;
    *(float *)(b + 0x1DC) = 0.0f;
    *(float *)(b + 0x1E0) = 0.0f;
    *(unsigned short *)&m_node = 0xFFFF;
    *(unsigned char *)(b + 0x290) = 0xFF;
    ResetLanes();
    b[0x1F1] = 0;
    b[0x294] = 0;
    b[0x295] = 0;
    m_2a4 = 0;
    m_2a6 = 0;
    m_1f3 = 0;
    *(float *)(b + 0x298) = 0.0f;
    *(float *)(b + 0x29C) = 0.0f;
    *(float *)(b + 0x2A0) = 0.0f;
    *(float *)(b + 0x1E4) = 0.0f;
    *(float *)(b + 0x1E8) = 0.0f;
    *(float *)(b + 0x1EC) = 0.0f;
    b[0x1F0] = 1;
    b[0x1F2] = 1;
    b[0x291] = 1;
    b[0x292] = 1;
    b[0x293] = 1;
    m_exitDir.v = _mm_setzero_ps();
    return true;
}

// CRoadSeg::DistanceAtNode as RoadSpanBetween expands it. The low distance and the result must be one variable, and
// the track must be read through `s` in each expansion.
static __forceinline float SegDistanceAt(CRoadSeg *s, float t)
{
    int n = s->m_track->m_count;
    const CRoadDist *d = (const CRoadDist *)s->m_track->m_04;
    unsigned short k = (unsigned short)(unsigned)t;
    if (k > n)
        k = (unsigned short)n;
    int i = k;
    int im1 = i - 1;
    float r = (im1 >= 0) ? d[im1].m_d : 0.0f;
    if (i < n)
        r = r + (d[i].m_d - r) * (t - (float)i);
    return r;
}

// FUNCTION: 0x00174be0
// Track distance travelled from node b to node a (fractional nodes); a looped track adds a full lap
// when b is past a. No volatile reads here: they would change the code of its caller 0x178E10.
float __stdcall RoadSpanBetween(CRoadSeg *seg, float a, float b)
{
    CONV_STACK(seg);
    float count = (float)seg->m_track->m_count;
    float r = SegDistanceAt(seg, a) - SegDistanceAt(seg, b);
    if (seg->m_track->m_loops && b > a)
        r += seg->DistanceAtNode(count);
    return r;
}

// FUNCTION: 0x00176150 ?UpdateBrakeDistance@CAIPlanner@@QAEXXZ
// Sets the distance the planner brakes for (+0x1D0) from the speed at +0x298 (scaled 1.02 when the flag at
// +0x213 is set), plus the tuning factor times how far the car is across the node's span when no lane
// change is pending; otherwise the driver's own value (+0x2408). Never more than the driver's value.
void CAIPlanner::UpdateBrakeDistance()
{
    char *self = (char *)this;
    if (m_cornerKind == 0 && *(float *)(self + 0x298) > 0.0f) {
        // each arm must read +0x298 itself
        float f;
        if (*(bool *)(self + 0x213))
            f = *(float *)(self + 0x298) * krBrakeMargin;
        else
            f = *(float *)(self + 0x298);
        if (m_cornerStage == 0) {
            CRoadSeg *seg = *(CRoadSeg **)(self + 0x1D4);
            float span = seg->Span((unsigned short)m_cornerStartNode, (unsigned short)m_node);
            char *car = *(char **)((char *)m_driver + 0x2440);
            CVec4 pos = *(CVec4 *)(*(char **)(car + 0x204) + 0x30);
            float d = span - seg->LateralOffset(&pos, (unsigned short)m_node);
            m_roadSpeed = g_aiTuning.m_distToBrakeSpeedFactor * d + f;
        } else
            m_roadSpeed = f;
    } else
        m_roadSpeed = *(float *)((char *)m_driver + 0x2408);
    m_roadSpeed = MinF(m_roadSpeed, *(float *)((char *)m_driver + 0x2408));
}

#pragma inline_depth(0)             // the game tail-jumps to CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x001769e0
// Latches the lane chosen by the lane picker (m_cornerStage = which of the three candidates; m_cornerKind = 0: take the
// stored candidate position, otherwise aim at the point ahead on that candidate's node).
// The copies must go through _mm_store_ps: with `m_targetPoint.v = ...` the node is read before the store.
void CAIPlanner::ApplyLaneChoice()
{
    if (m_cornerKind == 0) {
        switch (m_cornerStage) {
        case 2:
            _mm_store_ps(&m_targetPoint.x, m_cornerExit.v);
            m_node210 = m_node218;
            if (m_edgeSegs[2] != -1) {
                g_roadSegs[(unsigned char)m_edgeSegs[2]].Point(m_edgeNodes[2], &m_exitDir);
                m_exitDir.Normalise();
            } else {
                m_exitDir.v = _mm_setzero_ps();
            }
            break;
        case 1:
            _mm_store_ps(&m_targetPoint.x, m_cornerApex.v);
            m_node210 = m_cornerApexNode;
            break;
        case 0:
            _mm_store_ps(&m_targetPoint.x, m_cornerStart.v);
            m_node210 = m_cornerStartNode;
            break;
        }
    } else {
        switch (m_cornerStage) {
        case 2: {
            unsigned short n = m_node218;
            m_node210 = n;
            SetAheadPoint(n, &m_targetPoint);
            break;
        }
        case 1: {
            unsigned short n = m_cornerApexNode;
            m_node210 = n;
            SetAheadPoint(n, &m_targetPoint);
            break;
        }
        case 0: {
            unsigned short n = m_cornerStartNode;
            m_node210 = n;
            SetAheadPoint(n, &m_targetPoint);
            break;
        }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x00174af0
// How far `pos` is from the link's first point, measured on the vector AILaneRight2 gives (the road direction if it gives
// none), at most the link's length along the track. Used by UpdateBrakeDistance (0x176150).
float CRoadSeg::LateralOffset(CVec4 *pos, unsigned short node)
{
    // m_track->m_04 must be read at every use, without a local, as in DistanceTo 0x175860.
    float len;
    if (node > 0)
        len = ((const CRoadDist *)m_track->m_04)[node].m_d - ((const CRoadDist *)m_track->m_04)[node - 1].m_d;
    else
        len = ((const CRoadDist *)m_track->m_04)[node].m_d;
    CVec4 diff;
    diff.v = _mm_sub_ps(pos->v, ((const CVec4 *)g_pickupState[4])[((const SRoadPtPair *)m_track->m_points)[node].m_a].v);
    CVec4 right;
    if (!AILaneRight2((CAILaneView *)this, node, &right))
        Point(node, &right);
    DistNormalise(right);               // the game calls CVec4::Normalise (0x11640) out of line here
    __m128 sq = _mm_mul_ps(diff.v, right.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 sum3 = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    sum3 = _mm_add_ss(sum3, zwxy);
    float d;
    _mm_store_ss(&d, sum3);
    return MinF(d, len);
}

// FUNCTION: 0x00174cf0
// Finds the road segment and key-quad nearest to the position ctx (its first three floats must not be all
// zero): the quad's four road points are averaged and compared by squared distance. *out gets the segment,
// *idx the quad's index in its track, *flag 0; *out is null / *idx 0xFFFF when nothing is found.
void KeyFind(CKeyHandle **out, unsigned short *idx, unsigned char *flag, CKeyCtx *ctx)
{
    *out = 0;
    *idx = 0xFFFF;
    const float *c = (const float *)ctx;
    if (g_pickupState[5] != 0 && (c[0] != 0.0f || c[1] != 0.0f || c[2] != 0.0f)) {
        float best = 3.402823466e+38f;
        for (int s = 0; s < g_pickupState[5]; s++) {
            CRoadSeg *seg = &g_roadSegs[s];
            for (int i = 0; i < seg->m_track->m_count; i++) {
                const CKeySegPoints *e = (const CKeySegPoints *)seg->m_track->m_points + i;
                const CVec4 *pts = (const CVec4 *)g_pickupState[4];
                float quarter = 0.25f;
                CVec4 sum = Vec4Add(Vec4Add(Vec4Add(pts[e[0].m_a], pts[e[0].m_b]), pts[e[1].m_a]), pts[e[1].m_b]);
                CVec4 d;
                d.v = _mm_sub_ps(_mm_mul_ps(sum.v, _mm_load1_ps(&quarter)), ((const CVec4 *)ctx)->v);
                float d2 = d.Dot(d);
                if (d2 < best) {
                    best = d2;
                    *out = (CKeyHandle *)seg;
                    *idx = (unsigned short)i;
                    *flag = 0;
                }
            }
        }
    }
}

// RoadAdvanceNode's body (0x174F70), expanded in line by KeyLookupSeg's forward step.
static __forceinline CRoadSeg *RoadAdvanceNodeInl(signed char delta, unsigned short *node, CRoadSeg *seg)
{
    int v = *node + delta;
    if (v >= 0 && v < seg->m_track->m_count) {
        *node = (unsigned short)v;
        return seg;
    }
    if (seg->m_track->m_loops) {
        *node = (unsigned short)((v + seg->m_track->m_count) % seg->m_track->m_count);
        return seg;
    }
    unsigned short n = *node;
    CRoadSeg *r = seg->StepLink(0, &n);
    if (!r) {
        r = seg->StepLink(1, &n);
        if (!r)
            return 0;
    }
    return r;
}

// FUNCTION: 0x001756e0 ?KeyLookupSeg@@YIPAUCRoadSeg@@HPAU1@PAGPAUCKeyCtx@@@Z
// As KeyLookup (0x175570), but it never steps sideways or backwards onto a blocked segment (StepLink): starts at node
// *idx of `start`, follows the key flags towards the node nearest ctx (at most 0x80 steps, never reversing), writes the
// node to *idx and returns the segment reached. KeyNodeFlags must be called with `node`, not `cur`.
CRoadSeg * __fastcall KeyLookupSeg(int unused, CRoadSeg *start, unsigned short *idx, CKeyCtx *ctx)
{
    CRoadSeg *seg = start;
    unsigned short node = *idx;
    int from = 16;
    int count = 0;
    unsigned short cur = node;
    unsigned flags = seg->KeyNodeFlags(node, ctx);
    while (flags) {
        if (++count == 0x80)
            break;
        if (flags & 4) {
            if (from == 8)
                break;
            CRoadSeg *s = RoadAdvanceNodeInl(1, &cur, seg);
            if (!s)
                break;
            node = cur;
            seg = s;
            from = 4;
        } else if (flags & 8) {
            if (from == 4)
                break;
            CRoadSeg *s = RoadAdvanceNode(&cur, -1, seg);
            if (!s)
                break;
            node = cur;
            seg = s;
            from = 8;
        } else if (flags & 1) {
            if (from == 2)
                break;
            CRoadSeg *s = seg->StepLink(0, &cur);
            if (!s)
                break;
            node = cur;
            seg = s;
            from = 1;
        } else if (flags & 2) {
            if (from == 1)
                break;
            CRoadSeg *s = seg->StepLink(1, &cur);
            if (!s)
                break;
            node = cur;
            seg = s;
            from = 2;
        }
        flags = seg->KeyNodeFlags(node, ctx);
    }
    *idx = node;
    return seg;
}
void FindClosestDriveableAILaneSegment(CRoadSeg **outSeg, unsigned short *outNode, unsigned char *outFlag, const CVec4 *pos, signed char side);

// CRoadTrack::ClearAhead (0x173C60) as the game expands it inside RoadLinkReaches.
static __forceinline bool LaneClearAhead(CRoadTrack *t, unsigned short from, unsigned short count)
{
    while (count != 0) {
        count--;
        if ((t->m_nodes[from].m_flags & 7) == 5)
            return false;
        from++;
        if (from >= t->m_count) {
            if (!t->m_loops)
                return true;
            from = 0;
        }
    }
    return true;
}

// FUNCTION: 0x00178630
// True when from each of `count` nodes starting at `node` (wrapping on a looped track) the lane reaches `target`:
// walk from the node along link 0 (stopping when the next node is of kind 5), else along link 1.
bool __stdcall RoadLinkReaches(CRoadSeg *seg, CRoadSeg *target, unsigned short node, unsigned short count)
{
    CONV_STACK(seg); CONV_STACK(target); CONV_STACK(node); CONV_EXPOSE(count);
    if (count > 0) {
    // CONV_EXPOSE(count) must stay: it makes the compiler read seg->m_track again behind each change of `count`; only
    // this local keeps its value over the loop.
    CRoadNode *nodes = seg->m_track->m_nodes;
    do {
        CRoadSeg *s0 = seg;                         // the walker; must be set before id and n are read
        unsigned off = node * sizeof(CRoadNode);    // must be a byte offset
        unsigned char id = ((CRoadNode *)((char *)nodes + off))->m_seg[0];
        unsigned short n = ((CRoadNode *)((char *)nodes + off))->m_next[0];
        do {
            if (id == 0xFF)
                break;
            if (!LaneClearAhead(g_roadSegs[id].m_track, n, 1))
                break;
            s0 = &g_roadSegs[id];
            if (s0 == target)
                goto step;
            CRoadNode *ns = s0->m_track->m_nodes + n;
            id = ns->m_seg[0];
            n = ns->m_next[0];
        } while (s0 != target);
        // link 1 starts again from the node, which must be read through seg
        unsigned short n1;              // must be a node index of its own, while the walker is shared with link 0
        id = seg->m_track->m_nodes[node].m_seg[1];
        n1 = seg->m_track->m_nodes[node].m_next[1];
        for (;;) {
            if (id == 0xFF)
                return false;
            if (!LaneClearAhead(g_roadSegs[id].m_track, n1, 1))
                return false;
            s0 = &g_roadSegs[id];
            if (s0 == target)
                break;
            CRoadNode *ns = s0->m_track->m_nodes + n1;
            id = ns->m_seg[1];
            n1 = ns->m_next[1];
        }
    step:
        node++;
        if (node >= seg->m_track->m_count) {
            if (!seg->m_track->m_loops)
                return false;
            node -= seg->m_track->m_count;
        }
    } while (--count > 0);
    }
    return true;
}

// FUNCTION: 0x00178b80
// Walks the lane from `node` of the view (a road segment) along the side (link 0 or 1) that KeyNodeFlags(at)
// selects, one node at a time while the next node is clear and its lane state (0x178520) has bit 4 clear. The walk's
// result is not used: *out is only written (*out = *at) when neither side is selected. `unk` is the spline block.
void __stdcall AILaneAfter(CVec4 *at, CAILaneView *v, unsigned short node, int unk, CVec4 *out)
{
    CRoadSeg *seg = (CRoadSeg *)v;
    unsigned f = seg->KeyNodeFlags(node, (CKeyCtx *)at);
    int side;
    if (f & 1) {
        side = 0;
    } else if (f & 2) {
        side = 1;
    } else {
        *out = *at;
        return;
    }
    CRoadNode *nd = &seg->m_track->m_nodes[node];
    unsigned char id = nd->m_seg[side];
    unsigned short n = nd->m_next[side];
    CONV_EXPOSE(n);                     // keeps n on the stack, as in the game
    unsigned k;
    if (!SegNodeClear(id, n))
        k = 4;
    else
        k = RoadLaneState((CAIPlanner *)(*(char **)((char *)unk + 0x154) + 0x1A00), &g_roadSegs[id], n);
    while (!(k & 4)) {
        unsigned char ahead = nd->m_seg[side];      // must be read once, in front of the test
        if (k & 1)
            nd = &g_roadSegs[ahead].m_track->m_nodes[n];
        else
            nd = &g_roadSegs[ahead].m_track->m_nodes[nd->m_next[side]];
        id = nd->m_seg[side];
        n = nd->m_next[side];
        if (!SegNodeClearInline(id, n))
            k = 4;
        else
            k = RoadLaneState((CAIPlanner *)(*(char **)((char *)unk + 0x154) + 0x1A00), &g_roadSegs[id], n);
    }
}

// What CAIPlannerPath::Direction reads (offsets from the path, planner+0x10; names are placeholders).
struct CAIPathRacerView
{
    char    m_pad000[0x40];
    CVec4   m_pos;                      // +0x40
    char    m_pad050[0x1BF8 - 0x50];
    int     m_cornerStage;                     // +0x1BF8 2 = following a lane
    int     m_cornerKind;                     // +0x1BFC
    char    m_pad1C00[0x1C40 - 0x1C00];
    CVec4   m_cornerExit;                     // +0x1C40
    CVec4   m_exitDir;                     // +0x1C50
    char    m_pad1C60[2];
    unsigned char m_1c62;               // +0x1C62 0xFF = none
    char    m_pad1C63[0x2440 - 0x1C63];
    CCarEntity *m_car;                  // +0x2440
};
struct CAIPathView
{
    char    m_pad000[0x110];
    CVec4   m_direction, m_point, m_divertedDir, m_divertedPoint;
    char    m_pad150;
    bool    m_diverted;                      // +0x151 selects the second pair
    char    m_pad152[2];
    CAIPathRacerView *m_racer;          // +0x154
};

// FUNCTION: 0x001788a0
// The direction the planner steers along (written to out, normalised unless the lane-following
// shortcut applies) and, returned, how many seconds away the point is: the shortcut returns the projection of the
// next lane point onto the lane direction, divided by the speed and clamped to 0.1..0.5.
// `out->v = ..` and the two steps at the end must stay as they are.
float CAIPlannerPath::Direction(CVec4 *out)
{
    CAIPathView *p = (CAIPathView *)this;
    if (p->m_racer->m_cornerKind == 0 && p->m_racer->m_cornerStage == 2) {
        int mode = *(int *)((char *)p->m_racer->m_car + 0x1524);
        if ((mode == 2 || mode == 1) && p->m_racer->m_1c62 != 0xFF) {
            out->v = p->m_racer->m_exitDir.v;
            CVec4 d = Vec4Sub(p->m_racer->m_cornerExit, p->m_racer->m_pos);
            float speed = p->m_racer->m_car->m_speed;
            float len;
            if (speed > 1.0f)
                len = out->Dot(d) / speed;
            else
                len = out->Dot(d);
            return ClampF(len, 0.1f, 0.5f);
        }
    }
    CVec4 b;
    if (p->m_diverted) {
        b.v = p->m_divertedPoint.v;
        out->v = p->m_divertedDir.v;
    } else {
        b.v = p->m_point.v;
        out->v = p->m_direction.v;
    }
    CVec4 d = Vec4Sub(b, p->m_racer->m_pos);
    float speed = p->m_racer->m_car->m_speed;
    float len;
    if (speed > 1.0f)
        len = d.Length() / speed;
    else
        len = d.Length();
    *out = *out * krLookAheadScale;
    out->v = _mm_add_ps(out->v, d.v);
    out->Normalise();
    return len;
}
float __stdcall AILaneLength(unsigned short from, CAISegHolder *lane, unsigned short to);

// FUNCTION: 0x001792f0 ?AISplineEval@@YGXPAUCAISplineBlock@@PBHPAUCAILaneView@@PBMPAUCVec4@@444@Z
// Evaluates the cubic spline through six lane points: each point is AILaneLerp'ed along its lane, then the
// racer's clamped parameter gives the basis weights; `pos` (p8) is the point between the middle control
// points, p5/p6/p7 the tangents through the first, middle and last four. Near the end of an open track the
// missing tangents are copied from the neighbouring one.
void __stdcall AISplineEval(CAISplineBlock *s, const int *nodes, CAILaneView *seg, const float *lanes,
                            CVec4 *p5, CVec4 *p6, CVec4 *p7, CVec4 *p8)
{
    CONV_STACK(seg);
    CVec4 *pts = s->m_second ? s->m_pts2 : s->m_pts;
    for (int i = 0; i < 6; i++)
        AILaneLerp((int)s, seg, (unsigned short)nodes[i], &pts[i], lanes[i]);
    CVec4 powers;               // t^3, t^2, t
    // ONLY-MATCHING: the vector, the `* one` and the conditions with two equal arms make the compiler choose the same registers.
    float one = 1.0f;
    powers.z = ClampF(s->m_racer->m_t, 0.0f, 1.0f) * one;
    powers.y = (int)p8 > 0 ? powers.GetZ() * powers.GetZ() : powers.GetZ() * powers.GetZ();
    powers.x = (int)p8 > 0 ? powers.GetY() * powers.GetZ() : powers.GetY() * powers.GetZ();
    float t = powers.z, t2 = powers.y, t3 = powers.x;
    if (p8) {
        CVec4 w = Vec4Add(Vec4Add(Vec4Add(g_splineBasis[0] * t3, g_splineBasis[1] * t2), g_splineBasis[2] * t),
                          g_splineBasis[3] * 1.0f);
        CVec4 r = Vec4Add(Vec4Add(Vec4Add(pts[1] * w.x, pts[2] * w.y), pts[3] * w.z), pts[4] * w.w);
        p8->v = r.v;
    }
    CVec4 w = Vec4Add(Vec4Add(Vec4Add(g_splineBasis[4] * t3, g_splineBasis[5] * t2), g_splineBasis[6] * t),
                      g_splineBasis[7] * 1.0f);
    float wx = w.x, wy = w.y, wz = w.z;
    if (p5) {
        CVec4 r = Vec4Add(Vec4Add(Vec4Add(pts[0] * wx, pts[1] * wy), pts[2] * wz), pts[3] * w.w);
        p5->v = r.v;
    }
    if (p6) {
        CVec4 r = Vec4Add(Vec4Add(Vec4Add(pts[1] * wx, pts[2] * wy), pts[3] * wz), pts[4] * w.w);
        p6->v = r.v;
    }
    if (p7) {
        CVec4 r = Vec4Add(Vec4Add(Vec4Add(pts[2] * wx, pts[3] * wy), pts[4] * wz), pts[5] * w.w);
        p7->v = r.v;
    }
    CRoadTrack *tr = ((CRoadSeg *)seg)->m_track;
    if (!tr->m_loops) {
        int count = tr->m_count;
        int node = nodes[1];
        if (node == count - 3) {
            if (p7) {
                if (p6) {
                    p7->v = p6->v;
                    return;
                }
                if (p5)
                    p7->v = p5->v;
            }
        } else if (node == count - 2 || node == count - 1) {
            if (p7 && p5)
                p7->v = p5->v;
            if (p6 && p5)
                p6->v = p5->v;
        }
    }
}

// The planner fields 0x1778C0 reads: the lane's segment (+0x1D4), an offset distance (+0x298) and the owning
// racer (+4, whose +0x2444 is a scale).
struct CAINearEdgeOwner { char pad00[0x2444]; float m_carWidth; };
struct CAINearEdgeView
{
    char              pad00[4];
    CAINearEdgeOwner *m_owner;          // +0x04
    char              pad08[0x1D4 - 0x08];
    CRoadSeg         *m_seg;            // +0x1D4
    char              pad1D8[0x298 - 0x1D8];
    float             m_cornerRadius;            // +0x298
};

// The inlined copy of RoadLaneCheck in the 0x1778C0 loop.
static __forceinline int NearLaneCheck(unsigned char slot, CAIPlanner *a, unsigned short from, unsigned short to)
{
    int d = to - from;
    if (d < 0)
        d += g_roadSegs[slot].m_track->m_count;
    if (slot == 0xFF)
        goto none;
    if (!g_roadSegs[slot].m_track->ClearAhead(from, (unsigned short)d))
        goto none;
    return g_roadSegs[slot].LanesAreSideBySide(from, a, to);
none:
    return 4;
}

// The game calls CVec4::Normalise (0x11640) out of line in CalculateNearEdgePosition but inlines NearLaneCheck there:
// only this wrapper may stand under inline_depth(0).
#pragma inline_depth(0)
static __forceinline void NormaliseOutOfLine(CVec4 &d)
{
    d.Normalise();
}
#pragma inline_depth()

// FUNCTION: 0x001778c0 ?CalculateNearEdgePosition@CAIPlanner@@QAEXGHPAUCVec4@@PAEPAG@Z
// Walks the lane (link `side`) from `node` along the following segments while the lanes ahead stay clear and
// side by side, stores the segment and node reached, and the point `m_cornerRadius / cornerRadius` (clamped) of the way
// along the edge there, from the start point of the first link, to *out.
void CAIPlanner::CalculateNearEdgePosition(unsigned short node, int side, CVec4 *out, unsigned char *outSeg, unsigned short *outNode)
{
    CONV_STACK_THIS();
    CAINearEdgeView *v = (CAINearEdgeView *)this;
    int lane = 1;
    // m_seg, the point pairs and the point table must be read again at each use, without locals.
    unsigned startPt;
    if (side == 1) {
        startPt = ((const SRoadPtPair *)v->m_seg->m_track->m_points)[node].m_a;
        lane = 0;
    } else {
        startPt = ((const SRoadPtPair *)v->m_seg->m_track->m_points)[node].m_b;
    }
    unsigned short rnode = node;
    // MATCH_VOLATILE: the only form found (ONLY-MATCHING); the game reads m_seg once more here
    CRoadSeg *rseg = *(CRoadSeg *MATCH_VOLATILE *)&v->m_seg;
    unsigned char rid = rseg->m_id;
    unsigned short first = rseg->m_track->m_nodes[node].m_next[lane];
    int flags = RoadLaneCheck(this, rseg->m_track->m_nodes[node].m_seg[lane], first, first + 8);
    while (!(flags & 4)) {
        CRoadTrack *track = rseg->m_track;
        unsigned char nid = track->m_nodes[rnode].m_seg[lane];
        unsigned short nx = track->m_nodes[rnode].m_next[lane];
        CRoadSeg *nseg = &g_roadSegs[nid];
        unsigned short n2 = nseg->m_track->m_nodes[nx].m_next[lane];
        flags = NearLaneCheck(nseg->m_track->m_nodes[nx].m_seg[lane], this, n2, n2 + 8);
        if (flags & 4)
            break;
        rid = nid;
        rnode = nx;
        rseg = nseg;
    }
    *outSeg = rid;
    *outNode = rnode;
#define EP ((const SRoadPtPair *)rseg->m_track->m_points)
    short b = EP[rnode].m_b;
    short a = EP[rnode].m_a;
    if (b == a) {
        if (rnode > 0)
            rnode--;
        else
            rnode++;
        b = EP[rnode].m_b;
        a = EP[rnode].m_a;
    }
#undef EP
    float f = ClampF(v->m_cornerRadius / g_aiTuning.m_cornerRadiusGiveMaxOffsetPos, 0.0f, 1.0f);
#define P ((const CVec4 *)g_pickupState[4])
    CVec4 d;
    if (side == 1)
        d.v = _mm_sub_ps(P[b].v, P[a].v);
    else
        d.v = _mm_sub_ps(P[a].v, P[b].v);
    CVec4 r;
    if (IsNearZero(d)) {
        r.v = _mm_setzero_ps();
    } else {
        NormaliseOutOfLine(d);
        float s = v->m_owner->m_carWidth * f;
        r.v = _mm_mul_ps(d.v, _mm_load1_ps(&s));
    }
    out->v = _mm_add_ps(r.v, P[startPt].v);
#undef P
}

// What CalculateSplineVectors reads of the car at spline-block+0x154 (the same object CAISplineRacer views).
struct CSplineVecRacer
{
    char           pad00[0x1BD4];
    CRoadSeg      *m_seg;               // +0x1BD4
    unsigned short m_node;              // +0x1BD8
    char           pad1BDA[2];
    float          m_lane;              // +0x1BDC lane offset the six points are placed at
    char           pad1BE0[0x1BF3 - 0x1BE0];
    bool           m_1bf3;              // +0x1BF3
    char           pad1BF4[0x1BF8 - 0x1BF4];
    int            m_mode;              // +0x1BF8 1 / 2 = a diversion is active
    int            m_cornerKind;              // +0x1BFC
    char           pad1C00[0x1C14 - 0x1C00];
    unsigned short m_n0, m_n1, m_n2;    // +0x1C14, +0x1C16, +0x1C18
    char           pad1C1A[0x1C20 - 0x1C1A];
    CVec4          m_cornerStart;              // +0x1C20
    CVec4          m_cornerApex;              // +0x1C30
};

// Normalise expanded in place (the game's first four copies in CalculateSplineVectors are inline; the fifth is the
// out-of-line CVec4::Normalise 0x11640).
static __forceinline void NormaliseInline(CVec4 *p)
{
    __m128 v = p->v;
    __m128 sq = _mm_mul_ps(v, v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_sqrt_ss(len);
    __m128 inv = _mm_div_ss(NormaliseOne(), len);
    p->v = _mm_mul_ps(v, _mm_shuffle_ps(inv, inv, 0));
}

// FUNCTION: 0x00178e10 ?CalculateSplineVectors@CAISplineBlock@@QAEXXZ
// Builds the six control points through the car's current segment/node (the six nodes from GetSplineIndices)
// and derives the edge directions m_e0/m_c0 (tangents at the ends of the middle span, normalised), their right
// vectors m_f0/m_d0 (up x dir) and the extra position m_100. While a diversion is active (car mode 1 or 2) it
// builds a second spline whose lane offsets blend from the distance to the car's diversion point to the
// car's lane offset; the second set (m_divertedDir/m_divertedPoint) is flagged in m_151, otherwise m_point/m_direction copy m_100/m_c0.
void CAISplineBlock::CalculateSplineVectors()
{
    int idx[6];
    float lanes[6];
    CRoadTrack *track = ((CSplineVecRacer *)m_racer)->m_seg->m_track;
    if (!track->GetSplineIndices(((CSplineVecRacer *)m_racer)->m_node, idx))
        return;
    CVec4 *c0 = (CVec4 *)((char *)this + 0xC0);
    CVec4 *e0 = (CVec4 *)((char *)this + 0xE0);
    CVec4 *f0 = (CVec4 *)((char *)this + 0xF0);
    CVec4 *d0 = (CVec4 *)((char *)this + 0xD0);
    CVec4 *p100 = (CVec4 *)((char *)this + 0x100);
    CVec4 *p110 = (CVec4 *)((char *)this + 0x110);
    CVec4 *p120 = (CVec4 *)((char *)this + 0x120);
    CVec4 *p130 = (CVec4 *)((char *)this + 0x130);
    float lane = ((CSplineVecRacer *)m_racer)->m_lane;
    m_second = false;
    lanes[0] = lane; lanes[1] = lane; lanes[2] = lane; lanes[3] = lane; lanes[4] = lane; lanes[5] = lane;
    AISplineEval(this, idx, (CAILaneView *)((CSplineVecRacer *)m_racer)->m_seg, lanes, e0, 0, c0, p100);
    NormaliseInline(e0);
    NormaliseInline(c0);
    _mm_store_ps((float *)f0, Vec4Cross(g_vecUp, *e0).v);
    NormaliseInline(f0);
    {
        // Through a copy: c0 must be read before g_vecUp here.
        CVec4 c;
        c.v = c0->v;
        _mm_store_ps((float *)d0, Vec4Cross(g_vecUp, c).v);
    }
    NormaliseInline(d0);
    CSplineVecRacer *car = (CSplineVecRacer *)m_racer;
    if (car->m_cornerKind == 0 && car->m_1bf3) {
        if (car->m_mode == 1) {
            CRoadSeg *seg = car->m_seg;
            unsigned short n = car->m_n0;
            float b = (float)n;
            float span = RoadSpanBetween(seg, (float)car->m_n1, b);
            float d = seg->Distance(n, &car->m_cornerStart, 0.0f);
            float inv = 1.0f / span;
            for (int i = 0; i < 6; i++) {
                float x = RoadSpanBetween(seg, (float)idx[i], b) * inv;
                lanes[i] = (1.0f - x) * d + ((CSplineVecRacer *)m_racer)->m_lane * x;
            }
            m_second = true;
            AISplineEval(this, idx, (CAILaneView *)((CSplineVecRacer *)m_racer)->m_seg, lanes, 0, 0, p130, (CVec4 *)((char *)this + 0x140));
            p130->Normalise();
            m_diverted = true;
        } else if (car->m_mode == 2) {
            CRoadSeg *seg = car->m_seg;
            unsigned short n = car->m_n1;
            float b = (float)n;
            int n2 = car->m_n2;
            float span = RoadSpanBetween(seg, (float)n2, b);
            float d = seg->Distance(n, &car->m_cornerApex, 0.0f);
            float inv = 1.0f / span;
            for (int i = 0; i < 6; i++) {
                float x = RoadSpanBetween(seg, (float)idx[i], b) * inv;
                lanes[i] = (1.0f - x) * d + ((CSplineVecRacer *)m_racer)->m_lane * x;
            }
            m_second = true;
            AISplineEval(this, idx, (CAILaneView *)((CSplineVecRacer *)m_racer)->m_seg, lanes, 0, 0, p130, (CVec4 *)((char *)this + 0x140));
            p130->Normalise();
            m_diverted = true;
        } else {
            m_diverted = false;
        }
    } else {
        m_diverted = false;
    }
    if (!m_diverted) {
        p120->v = p100->v;
        p110->v = p100[-4].v;           // this is *c0; writing it so gives other registers
    }
}

// `*out` = the point `dist` from p[from] towards p[to].
static __forceinline void PointAlongEdge(CVec4 *out, const CVec4 *p, int from, int to, float dist)
{
    CVec4 dir;
    dir.v = _mm_sub_ps(p[to].v, p[from].v);
    dir.Normalise();
    *out = Vec4Add(dir * dist, p[from]);
}

// The node `step` nodes on from `node` on the segment's track: wrapped on a loop, else held at the ends.
static __forceinline unsigned short StepNode(CRoadSeg *seg, unsigned short node, short step)
{
    if (step == 0)
        return node;
    int n = node + step;
    if (seg->m_track->m_loops)
        return (n + seg->m_track->m_count) % seg->m_track->m_count;
    return Clamp(n, 0, seg->m_track->m_count - 1);
}

// RoadLaneCheck as 0x177B90's walk expands it.
static __forceinline int EdgeLaneCheck(CAIPlanner *a, unsigned char slot, unsigned short from, unsigned short to)
{
    int d = to - from;
    if (d < 0)
        d += g_roadSegs[slot].m_track->m_count;
    if (slot == 0xFF)
        goto none;
    if (!g_roadSegs[slot].m_track->ClearAhead(from, (unsigned short)d))
        goto none;
    return g_roadSegs[slot].LanesAreSideBySide(from, a, to);
none:
    return 4;
}

// FUNCTION: 0x00177B90 ?CalculateEdgePosition@CAIPlanner@@QAEXGGHPAUCVec4@@PAEPAG@Z
// From node216 on the planner's segment: while the lanes there are blocked, step along link `lane` (then from the
// start along the other link) to the first node whose lanes are free; from there walk link `lane` while the lanes
// ahead stay clear (taking a step only when RoadLinkReaches says the lane reaches it from node214 within
// min(node216 - node214, 20) nodes). *outSeg/*outNode get the last step taken (0xFF/0xFFFF if none). *out is the
// edge point of the node reached, moved along the edge (towards the other point of its pair) by the owner's
// +0x2444 (0 if the walk ended on a different segment), + that again if m_1f3, + "far away from true apex" if m_drifting.
struct CAIEdgeView
{
    char              pad00[4];
    CAINearEdgeOwner *m_owner;          // +0x04
    char              pad08[0x1D4 - 0x08];
    CRoadSeg         *m_seg;            // +0x1D4
    char              pad1D8[0x1F3 - 0x1D8];
    bool              m_1f3;            // +0x1F3
    char              pad1F4[0x213 - 0x1F4];
    bool              m_drifting;            // +0x213
};
void CAIPlanner::CalculateEdgePosition(unsigned short node216, unsigned short node214, int side, CVec4 *out,
                                       unsigned char *outSeg, unsigned short *outNode)
{
    CAIEdgeView *v = (CAIEdgeView *)this;
    *outSeg = 0xFF;
    *outNode = 0xFFFF;
    unsigned short cur = node216;
    CRoadSeg *curSeg = v->m_seg;
    unsigned lane, other;
    if (side == 1) {
        lane = 0;
        other = 1;
    } else {
        lane = 1;
        other = 0;
    }
    // MATCH_VOLATILE: the game reads m_seg again here, as 0x1778C0 does
    unsigned cnt = Min(StepNode(*(CRoadSeg *MATCH_VOLATILE *)&v->m_seg, node216, (short)-(short)node214), 0x14);
    CRoadSeg *edgeSeg = curSeg;
    if (curSeg->LanesAreSideBySide(node216, this, node216 + 8) & 4) {
        // blocked here: find the first free node along link `lane`, else along the other link from the start
        if (curSeg->LanesAreSideBySide(node216, this, node216 + 8) != 0) {
            unsigned nn;
            do {
                unsigned char ns = curSeg->m_track->m_nodes[cur].m_seg[lane];
                nn = curSeg->m_track->m_nodes[cur].m_next[lane];
                if (!SegNodeClearInline(ns, nn))
                    break;
                cur = nn;
                curSeg = &g_roadSegs[ns];
                *outSeg = ns;
                *outNode = nn;
            } while (curSeg->LanesAreSideBySide(nn, this, nn + 8) != 0);
        }
        edgeSeg = curSeg;
        if (curSeg->LanesAreSideBySide(cur, this, cur + 8) != 0) {
            curSeg = v->m_seg;
            cur = node216;
            unsigned nn;
            do {
                unsigned char ns = curSeg->m_track->m_nodes[cur].m_seg[other];
                nn = curSeg->m_track->m_nodes[cur].m_next[other];
                if (!SegNodeClearInline(ns, nn))
                    break;
                cur = nn;
                curSeg = &g_roadSegs[ns];
                *outSeg = ns;
                *outNode = nn;
            } while (curSeg->LanesAreSideBySide(nn, this, nn + 8) != 0);
            edgeSeg = curSeg;
        }
    }
    // the walk along link `lane` from (curSeg, cur)
    float dist;
    {
        curSeg = edgeSeg;
        CRoadSeg *walkSeg = curSeg;
        unsigned short node = cur;
        unsigned first = walkSeg->m_track->m_nodes[node].m_next[lane];
        int r = RoadLaneCheck(this, walkSeg->m_track->m_nodes[node].m_seg[lane], first, (unsigned short)(first + 8));
        while (!(r & 4)) {
            unsigned char ns = walkSeg->m_track->m_nodes[node].m_seg[lane];
            if (r & 1) {
                node = walkSeg->m_track->m_nodes[node].m_next[lane];
                walkSeg = &g_roadSegs[ns];
            } else {
                if (!RoadLinkReaches(v->m_seg, &g_roadSegs[ns], node214, (unsigned short)cnt))
                    break;
                cur = walkSeg->m_track->m_nodes[node].m_next[lane];
                *outSeg = ns;
                *outNode = cur;
                node = walkSeg->m_track->m_nodes[node].m_next[lane];
                curSeg = &g_roadSegs[ns];
                walkSeg = &g_roadSegs[ns];
            }
            r = EdgeLaneCheck(this, walkSeg->m_track->m_nodes[node].m_seg[lane], walkSeg->m_track->m_nodes[node].m_next[lane],
                              walkSeg->m_track->m_nodes[node].m_next[lane] + 8);
        }
        if (walkSeg == curSeg)
            dist = v->m_owner->m_carWidth;
        else
            dist = 0.0f;
    }
    if (v->m_1f3)
        dist = v->m_owner->m_carWidth + dist;
    if (v->m_drifting)
        dist = g_aiTuning.m_farAwayFromTrueApexMove + dist;
#define PP ((const SRoadPtPair *)curSeg->m_track->m_points)
    if (PP[cur].m_b == PP[cur].m_a) {
        if (cur > 0)
            cur--;
        else
            cur++;
    }
#define P ((const CVec4 *)g_pickupState[4])
    if (side == 1)
        PointAlongEdge(out, P, PP[cur].m_a, PP[cur].m_b, dist);
    else
        PointAlongEdge(out, P, PP[cur].m_b, PP[cur].m_a, dist);
#undef P
#undef PP
}

// FUNCTION: 0x00175a00
// acosf; also called from the RenderWare audio code (0x1F7EAE).
float AIAcosf(float x)
{
    return (float)acos(x);
}

// ==== data this file owns ====
// Rows of the cubic B-spline basis (t^3, t^2, t, 1): four for the point, four for its derivative.
CVec4F g_splineBasis[8] = {                              // 0x00415BA0
    CVec4F(-0.16666667f, 0.5f, -0.5f, 0.16666667f), CVec4F(0.5f, -1.0f, 0.5f, 0.0f), CVec4F(-0.5f, 0.0f, 0.5f, 0.0f),
    CVec4F(0.16666667f, 0.6666667f, 0.16666667f, 0.0f), CVec4F(0.0f, 0.0f, 0.0f, 0.0f), CVec4F(-0.5f, 1.5f, -1.5f, 0.5f),
    CVec4F(1.0f, -2.0f, 1.0f, 0.0f), CVec4F(-0.5f, 0.0f, 0.5f, 0.0f),
};
CAITuning g_aiTuning;                                    // 0x0047A140
// ==== end of data ====
