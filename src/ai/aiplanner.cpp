// How the AI drivers find their way along the road. Three parts:
// - walking the road network (include/ai/airoad.h): along a lane from node to node, or sideways to the next lane;
// - CAIPlanner: keeps the driver's lane and node, looks up the next corner in the track's corner table and picks the point to
//   steer for: the corner's start, its apex, then its end, each at a chosen edge of the road;
// - CAISplineBlock: the smooth curve through the nodes ahead, and the direction it gives.
// Words: a road segment (CRoadSeg) is one lane; "link 0 / 1" or "side" leads to the lane beside it on that side; a node's two
// points m_a and m_b are its lane's edges on side 0 and on side 1. Side 0 is the left and side 1 the right, seen in driving
// direction. The parameters `side` of AILanePoint and the edge positions are ERoadEdge, which counts from 1.
#define OWN_g_trackDataTables            // g_trackDataTables belongs to this file (config/inobject_keep.txt)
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
#include "world/eventdata.h"
#include "camera/cameratuning.h"
#include "vehicle/snapshotbuffer.h"
#include "game/b3game.h"
#include "core/vec2.h"
#include "core/assign.h"
#include "ai/aispline.h"
#include "ai/cargap.h"
#include "ai/b3aicar.h"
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
// The vector across the lane at `node` (up x direction, not normalised). It points to the left, to side 0 with the points m_a, as the
// first row of a car's matrix does.
void CRoadSeg::GetLeftVector(unsigned short node, CVec4 *out)
{
    CONV_STACK(node);
    CVec4 v;
    GetRoadDirection(node, &v);
    *out = Vec4Cross(g_vecUp, v);
}

// FUNCTION: 0x00174740 ?GetRoadDirection@CRoadSeg@@QAEXGPAUCVec4@@@Z
// The direction of the lane at `node` (not a point), not normalised: the edge points of the second and third node ahead minus
// those of this node and the next. A track that loops goes on at its start, an open one repeats its last pair of points.
void CRoadSeg::GetRoadDirection(unsigned short node, CVec4 *out)
{
    CONV_STACK_THIS();      // none on `out`: it would change the callers' code (0x1772A0)
#define PTS ((const CAILaneLink *)m_track->m_points)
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
    const CAILaneLink *next = PTS + node + 1;
#define T ((const CVec4 *)g_trackDataTables[4])    // must be read again at each use: a local gives other code
    CVec4 lo = Vec4Add(Vec4Add(T[PTS[node].m_a], T[PTS[node].m_b]), T[next->m_a]);
    CVec4 hi = Vec4Add(Vec4Add(T[e0], T[e1]), T[e2]);
    *out = Vec4Sub(Vec4Add(hi, T[e3]), Vec4Add(lo, T[next->m_b]));
#undef T
#undef PTS
}

// FUNCTION: 0x00174a50
// True when node a is at or ahead of node b. On a loop, ahead means by less than half of it.
// Must stay free of stores through pointers or references: the callers' code depends on it (0x176AF0).
bool CRoadSeg::IsAtOrAhead(unsigned short a, unsigned short b)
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
// The lane beside *node on side `link` (0 if none); *node becomes the node there.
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
// The first lane on side `link` of *node that is blocked or restricted (RoadFind, forwards); *node becomes the node there.
CRoadSeg *CRoadSeg::Step(unsigned short *node, int link)
{
    unsigned char id = m_id;
    RoadFind(this, *node, link, &id, node, true);
    return &g_roadSegs[id];
}

// In the position search a CRoadSegView is a road segment (CRoadSeg), a CWorldPos a position (CVec4).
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

// CRoadTrack::ClearAhead (0x173C60) expanded in place, as the game does in AILanePoint, AILaneTotalWidth and
// UpdateCurrentSegment's lane hop: false when one of the `count` nodes from `from` on is of kind 5 (blocked).
static __forceinline bool ClearAheadInline(CRoadTrack *t, unsigned short from, unsigned short count)
{
    while (count != 0) {
        count--;
        if ((t->m_nodes[from].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED)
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
// Stores how far across the target node (m_targetNode) of the planner's segment the target point is.
void CAIPlanner::UpdateTargetAcross()
{
    CRoadSeg *seg = m_seg;
    m_targetAcross = seg->Distance(m_targetNode, &m_targetPoint, 0.0f);
}

// FUNCTION: 0x00178aa0
// The point at the car's node of the spline in use (the second one when m_diverted is set). The caller weighs the
// risk at that place.
CVec4Raw CAISplineBlock::GetTargetPosition()
{
    if (m_diverted) {
        return *((const CVec4Raw *) & m_pts2[1]);
    }
    return *((const CVec4Raw *) & m_pts[1]);
}

// FUNCTION: 0x00175190
// Goes sideways from `node` of `seg`, lane by lane on side `link`, while the node reached is not blocked: outSeg and outNode
// get the outermost lane that can be driven on and the node there (0xFF / 0xFFFF when there is none).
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
// Goes sideways from `node` of `seg`, lane by lane on side `link`, until a node stops it: with `fwd` a blocked or restricted one,
// without it a blocked one that has no further lane beside it. Reports that lane's id and node; the start itself when it has no
// lane on that side.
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
            unsigned char kind = seg->m_track->m_nodes[next].m_flags & NODEKIND_MASK;
            if (kind == NODEKIND_BLOCKED || kind == NODEKIND_RESTRICTED)
                break;
        } else {
            CRoadNode *p = &seg->m_track->m_nodes[next];
            if ((p->m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED && p->m_seg[link] == 0xFF)
                break;
        }
    }
    *outNode = next;
    *outSeg = id;
}

// FUNCTION: 0x00174880
// The vector across the lane at node `seg` (direction x up, not normalised), to the driver's right: from side 0 to side 1, the opposite
// of GetLeftVector's.
void __stdcall AILaneRight(CRoadSeg *lane, unsigned short seg, CVec4 *out)
{
    CRoadSeg *s = lane;
    CVec4 v;
    s->GetRoadDirection(seg, &v);
    *out = Vec4Cross(v, g_vecUp);
}

// FUNCTION: 0x00175250
// The outermost lane on side `link` of *node that can be driven on (RoadStepFind), or this one when there is none; updates
// *node.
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
static __forceinline float RoadNodeStart(CRoadSeg *s, unsigned short n)
{
    int i = n - 1;
    if (i < 0)
        return 0.0f;
    return s->m_track->m_distances[i].m_atEnd;
}

// FUNCTION: 0x00174a90
// The track distance from node b forward to node a, going round the end of the track when a is before b.
// Only the first read goes through RoadNodeStart, and one result variable serves both arms: both must stay.
float CRoadSeg::Span(unsigned short a, unsigned short b)
{
    float fa = RoadNodeStart(this, a);
    float fb = 0.0f;
    int ib = b - 1;
    if (ib >= 0)
        fb = m_track->m_distances[ib].m_atEnd;
    float r;
    if (b <= a)
        r = fa - fb;
    else
        r = m_track->m_distances[m_track->m_count - 1].m_atEnd - fb + fa;
    return r;
}

// FUNCTION: 0x001782b0
// How far along the road the car is between the planner's node and the next, as a fraction (at most 1).
float CAIPlanner::CarAlongShare()
{
    CCarEntity *car = m_driver->progress.car;
    CVec4 pos = car->m_matrix->row[3];
    return m_seg->DistanceTo(m_node, &pos);
}

// FUNCTION: 0x001787d0
// Sets m_driftCorner: heading for the apex or the end of a corner tight enough to drift through (its radius is under
// m_driftCornerRadius, 170 m), and the car faster than the drift threshold. Each test must keep its own `= false`.
void CAIPlanner::UpdateDriftFlag()
{
    if (m_cornerKind != CORNER_REAL) {
        m_driftCorner = false;
        return;
    }
    if (m_cornerStage != CORNERSTAGE_APEX && m_cornerStage != CORNERSTAGE_END) {
        m_driftCorner = false;
        return;
    }
    if (!(m_driftCornerRadius > m_cornerRadius)) {
        m_driftCorner = false;
        return;
    }
    if (m_driver->progress.car->m_speed > g_aiTuning.m_driftSpeedThreshold) {
        m_driftCorner = true;
        return;
    }
    m_driftCorner = false;
}

// FUNCTION: 0x00178250
// How far across its lane the car is at the planner's node: 0 at the edge on side 0, 1 at the other (outside 0..1 beside it).
// `extern inline` must stay: it changes the code of the callers 0x1712E0 and 0x178100.
extern inline __declspec(noinline) float CAIPlanner::CarAcrossShare()
{
    CCarEntity *car = m_driver->progress.car;
    CVec4 pos = car->m_matrix->row[3];
    CRoadSeg *seg = m_seg;
    return seg->Distance(m_node, &pos, 0.0f);
}

// FUNCTION: 0x00174e70
// The track distance at fractional node t (linear between the cumulative distances).
float CRoadSeg::DistanceAtNode(float t)
{
    CRoadTrack *tr = m_track;
    int count = tr->m_count;
    const CRoadDistance *d = tr->m_distances;
    unsigned short k = (unsigned short)(unsigned)t;
    if (k > count)
        k = (unsigned short)count;
    int i = k;
    int im1 = i - 1;
    float lo = (im1 >= 0) ? d[im1].m_atEnd : 0.0f;
    if (i < count)
        return lo + (d[i].m_atEnd - lo) * (t - (float)i);
    return lo;
}

// Adds to `use` what one node gives this planner's driver (ELaneUse): nothing when it may be used, else "avoid" or "forbidden".
// It depends on what the driver is allowed now: the restricted nodes and the oncoming lanes. While the planner has a real corner
// (m_cornerKind 0) the oncoming lanes are always allowed.
// For the player's own car the first loop of GetLaneUseFlags adds "avoid" only for restricted nodes,
// but its other two loops add it for every node, without looking at it (0x178420, 0x1784A0): checkKind.
static __forceinline void LaneNodeFlags(unsigned &use, const CRoadNode *nd, const CAIPlanner *planner, bool checkKind)
{
    if (planner->m_driver->progress.kind == RACERKIND_PLAYER) {
        if (!checkKind || (nd->m_flags & NODEKIND_MASK) == NODEKIND_RESTRICTED)
            use |= LANEUSE_AVOID;
    } else {
        if (!planner->m_restrictedAllowed && (nd->m_flags & NODEKIND_MASK) == NODEKIND_RESTRICTED)
        {
            if (planner->m_restrictedSoft)
                use |= LANEUSE_AVOID;
            else
                use |= LANEUSE_FORBIDDEN;
        }
        if (!planner->m_oncomingAllowed && ((nd->m_flags & NODEKIND_MASK) == NODEKIND_ONCOMING_1 ||
                                            (nd->m_flags & NODEKIND_MASK) == NODEKIND_ONCOMING_3) && planner->m_cornerKind)
        {
            if (planner->m_oncomingSoft)
                use |= LANEUSE_AVOID;
            else
                use |= LANEUSE_FORBIDDEN;
        }
    }
}

// FUNCTION: 0x00178310
// Whether this planner's driver may use the nodes from..to of this lane: ELaneUse, 0 = yes. A blocked node `from` makes it
// forbidden at once.
int CRoadSeg::GetLaneUseFlags(unsigned short from, CAIPlanner *pl, unsigned short to)
{
    CONV_STACK(pl); CONV_STACK(to);
    unsigned use = 0;
    if ((m_track->m_nodes[from].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED)
        return LANEUSE_FORBIDDEN;
    if (to >= m_track->m_count) {
        if (m_track->m_loops)
            to -= m_track->m_count;
        else {
            to = m_track->m_count - 1;
            use = LANEUSE_TRACK_ENDS;
        }
    }
    unsigned short i;
    if (from > to) {
        for (i = from; i < m_track->m_count; i++)
            LaneNodeFlags(use, &m_track->m_nodes[i], pl, true);
        for (i = 0; i <= to; i++)
            LaneNodeFlags(use, &m_track->m_nodes[i], pl, false);
    } else {
        for (i = from; i <= to; i++)
            LaneNodeFlags(use, &m_track->m_nodes[i], pl, false);
    }
    return use;
}

// FUNCTION: 0x001785c0
// As GetLaneUseFlags for the lane with the number `slot`: also forbidden when there is no such lane (0xFF) or when one of the
// nodes before `to` is blocked. 0 = the driver may use it.
// The planner must stay the first parameter (order of evaluation in the callers).
int __stdcall RoadLaneCheck(CAIPlanner *planner, unsigned char slot, unsigned short from, unsigned short to)
{
    CONV_STACK(planner); CONV_STACK(from); CONV_STACK(to);
    int count = to - from;
    if (count < 0)
        count += g_roadSegs[slot].m_track->m_count;
    // The gotos must stay: two returns or an `||` give another block layout.
    if (slot == 0xFF)
        goto none;
    if (!g_roadSegs[slot].m_track->ClearAhead(from, (unsigned short)count))
        goto none;
    return g_roadSegs[slot].GetLaneUseFlags(from, planner, to);
none:
    return LANEUSE_FORBIDDEN;
}

// FUNCTION: 0x00174f70
// Moves *node by delta along the lane (round a loop). Past the end of an open track it steps to the lane beside it instead, on
// side 0 or else side 1, if that is not blocked, but leaves *node as it was: the node there (`n`) is lost, probably the game's
// mistake. Returns the lane, 0 if there is none.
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
// Clears the planner's spline and gives it its racer. Always returns true.
bool CAIPathReset(CAISplineBlock *s, CRacer *racer)
{
    s->m_racer = racer;
    s->m_diverted = 0;
    s->m_second = 0;
    s->m_firstDir.v = _mm_setzero_ps();
    s->m_firstLeft.v = _mm_setzero_ps();
    s->m_lastDir.v = _mm_setzero_ps();
    s->m_lastLeft.v = _mm_setzero_ps();
    s->m_direction.v = _mm_setzero_ps();
    s->m_divertedDir.v = _mm_setzero_ps();
    s->m_splinePoint.v = _mm_setzero_ps();
    s->m_point.v = _mm_setzero_ps();
    s->m_divertedPoint.v = _mm_setzero_ps();
    for (int i = 0; i < 6; i++) {
        s->m_pts[i].v = _mm_setzero_ps();
        s->m_pts2[i].v = _mm_setzero_ps();
    }
    return true;
}
bool AILaneForward(CAILaneView *v, unsigned short i, CVec4 *out);

// FUNCTION: 0x001748d0
// The width of the lane at node `i`: the distance between its two edge points, height ignored.
float CAILaneView::GetWidth(unsigned short i)
{
    const CAILaneLink *l = m_track->m_points + i;
    const CVec4 *pts = (const CVec4 *)g_trackDataTables[4];
    CVec4 d = Vec4Sub(pts[l->m_a], pts[l->m_b]);
    d.y = 0.0f;
    return d.Length();
}

#pragma inline_depth(0)             // the game calls CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x001781c0
// The point at `node` of the planner's lane that lies `dist` of the way across it (0 = the edge on side 0, 1 = the other).
void CAIPlanner::PointAlong(unsigned short node, float dist, CVec4 *out)
{
    const CAILaneLink *l = m_seg->m_track->m_points + node;
    const CVec4 *pts = (const CVec4 *)g_trackDataTables[4];
    CVec4 edge;
    edge.v = pts[l->m_a].v;
    CVec4 acrossDir;
    acrossDir.v = _mm_sub_ps(pts[l->m_b].v, edge.v);
    acrossDir.Normalise();
    float metres = (*(CAILaneView *MATCH_VOLATILE *)&m_seg)->GetWidth(node) * dist;   // MATCH_VOLATILE: the only form found (ONLY-MATCHING)
    CVec4 offset;
    offset.v = _mm_mul_ps(acrossDir.v, _mm_load1_ps(&metres));
    out->v = _mm_add_ps(offset.v, edge.v);
}
#pragma inline_depth()

// FUNCTION: 0x00178100
// *out = the point at `node` as far across the lane as the car is now, kept near the middle (0.4 to 0.6 of the way).
void CAIPlanner::SetAheadPoint(unsigned short node, CVec4 *out)
{
    float lo = 0.4f;
    *(unsigned char *)&m_edgeSegs[1] = 0xFF;
    *(unsigned short *)&m_edgeNodes[1] = 0xFFFF;
    m_edgeSides[1] = ROADEDGE_NONE;
    float d = MaxF(CarAcrossShare(), lo);
    float hi = 0.6f;
    d = MinF(d, hi);
    PointAlong(node, d, out);
}

// FUNCTION: 0x00174ee0 ?AdvanceNode@CRoadSeg@@QAEPAU1@PAGC@Z
// As RoadAdvanceNode, but the lane it steps to at the end of an open track may be blocked.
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
// The lane beside *node on side `link`, with *node set to the node there; 0 when there is none or that node is blocked.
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
            if ((t->m_nodes[k].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED) { ok = false; break; }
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
// Whether this planner's driver may use one node: ELaneUse, 0 = yes. The rules are LaneNodeFlags'.
unsigned __stdcall RoadLaneState(CAIPlanner *pl, CRoadSeg *seg, unsigned short node)
{
    unsigned use = 0;
    unsigned char kind = seg->m_track->m_nodes[node].m_flags & NODEKIND_MASK;
    if (kind == NODEKIND_BLOCKED)
        return LANEUSE_FORBIDDEN;
    if (pl->m_driver->progress.kind == RACERKIND_PLAYER) {
        if (kind == NODEKIND_RESTRICTED)
            return LANEUSE_AVOID;
    } else {
        if (!pl->m_restrictedAllowed && kind == NODEKIND_RESTRICTED)
            use = pl->m_restrictedSoft ? LANEUSE_AVOID : LANEUSE_FORBIDDEN;
        if (!pl->m_oncomingAllowed && (kind == NODEKIND_ONCOMING_1 || kind == NODEKIND_ONCOMING_3) && pl->m_cornerKind) {
            if (pl->m_oncomingSoft)
                return use | LANEUSE_AVOID;
            return use | LANEUSE_FORBIDDEN;
        }
    }
    return use;
}

// The lane beside node `n` of `s` on side `link`, or 0 when there is none; *next = the node there. Not used.
static inline CRoadSeg *MvpLinkSeg(CRoadSeg *s, unsigned short n, int link, unsigned short *next)
{
    const CRoadNode &nd = s->m_track->m_nodes[n];
    *next = nd.m_next[link];
    return nd.m_seg[link] == 0xFF ? 0 : &g_roadSegs[nd.m_seg[link]];
}

// The driver's road position, read fresh at each use as the game does.
static __forceinline CRoadSeg *DriverRoadSeg(const CRacer *drv)
{
    return drv->progress.roadSegment;
}
static __forceinline unsigned short DriverRoadNode(const CRacer *drv)
{
    return drv->progress.roadNode;
}

#if defined(_M_IX86) && _MSC_VER < 1400
#define HOPPED_FLAG(name) bool name             // unset, as in the original
#else
#define HOPPED_FLAG(name) bool name = false
#endif
// One walk of UpdateCurrentSegment's lane change: goes from node `n` of `s` sideways on side `link` and moves the planner to the
// first lane whose next 8 nodes the driver may use. Gives up (false) at a blocked node or where there is no further lane.
static __forceinline bool HopAlongLink(CAIPlanner *pl, CAIPlanner &road, CRoadSeg *s, unsigned short n, int link)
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
// Keeps the planner's lane and node up with the car (the game's class is probably CB3AITarget):
// 1. No node yet: the driver's own lane and node if not blocked, else the lane beside it on side 0 or 1 (both possible: the
//    side of the lane's middle the driver is on), else the nearest lane that can be driven on.
// 2. The driver may not use, or should avoid, the lane's next 8 nodes: change to the first lane it may use, looking on side 0,
//    then on side 1.
// 3. The car has left the node's stretch (OutsideFlags): one node on or back. At the end of an open track it
//    goes over to the lane beside it, or to the nearest one.
// The flag `hopped` ("side 0 was taken") of step 3 is only ever set to true: the original declares it without a value, so when
// side 0 is blocked it reads stack garbage and may skip side 1. HOPPED_FLAG keeps that for the matching build and starts it at
// false everywhere else.
// Always returns true. The order of the reads (HopAlongLink's slot before the node index, slot1 before next0) must stay.
bool __stdcall UpdateCurrentSegment(CAIPlanner *pl)
{
    CAIPlanner &road = *pl;
    const CRacer *drv = road.m_driver;
    const CCarEntity *car = drv->progress.car;
    CVec4 carPos = car->m_matrix->row[3];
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
                    const CVec4 *P = (const CVec4 *)g_trackDataTables[4];
                    CVec4 c = Vec4Add(Vec4Add(Vec4Add(P[w[0]], P[w[1]]), P[w[2]]), P[w[3]]);
                    c *= 0.25f;
                    c = Vec4Sub(drv->Position(), c);
                    CVec4 left;
                    dseg->GetLeftVector(dnode, &left);
                    if (c.Dot(left) > 0.0f) {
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

    // The way ahead is not free for this driver: change lanes, side 0 first (the game expands the walk twice).
    {
        CRoadSeg *s = road.m_seg;
        unsigned short n = road.m_node;
        if (s->GetLaneUseFlags(n, pl, (unsigned short)(n + 8))) {
            if (!HopAlongLink(pl, road, road.m_seg, n, 0))
                HopAlongLink(pl, road, road.m_seg, n, 1);
        }
    }

    unsigned flags = road.m_seg->OutsideFlags(road.m_node, (CWorldPos *)&carPos);
    unsigned short next;                // must be one variable for every link's node
    if (flags & OUTSIDE_AHEAD) {        // the car is past the node's stretch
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
                    const CCarEntity *ent = road.m_driver->progress.car;
                    CVec4 pos = ent->m_matrix->row[3];
                    FindClosestDriveableAILaneSegment(&road.m_seg, &road.m_node, &road.m_lane, &pos, (signed char)road.m_lane);
                }
            }
            pl->ResetLanes();
        } else {
            road.m_node++;
        }
        return true;
    }
    if (flags & OUTSIDE_BEHIND) {       // the car is before it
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
                                                      &(const CVec4 &)road.m_driver->progress.car->GetPosition(),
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

// UpdateTarget must make its next two calls through these inlines: called directly, UpdateTargetAcross 0x178190 and
// CalculateSplineVectors 0x178E10 would get another calling convention.
static __forceinline void CallNextTargetPosition(CAIPlanner *pl)
{
    pl->CalculateNextTargetPosition();
}
static __forceinline void CallSplineVectors(CAISplineBlock *b)
{
    b->CalculateSplineVectors();
}

// UpdateTarget's walk from the planner's lane sideways on side `link`: true when it comes to the driver's lane `dseg`, false
// when there is no further lane. `end` is the last lane reached.
static __forceinline bool WalkToDriver(const CAIPlanner &road, int link, const CRoadSeg *dseg, CRoadSeg *&end)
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
static __forceinline bool WalkToDriverAgain(const CAIPlanner &road, int link, const CRoadSeg *dseg, CRoadSeg *&end)
{
    FIELDS_READ_AGAIN();
    return WalkToDriver(road, link, dseg, end);
}

// The same walk, given up at the first lane that is blocked at the node reached.
// `next` must be the caller's, one 16-bit variable for both clear walks: that decides the places on the stack.
static __forceinline bool WalkToDriverWhileClear(const CAIPlanner &road, int link, const CRoadSeg *dseg, CRoadSeg *&end, unsigned short &next)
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
// The planner's update for one frame:
// 1. its lane and node follow the car (UpdateCurrentSegment); where the driver has come to be on another lane, the planner
//    takes that one over, unless the driver may not use it and it lies beside the planner's own;
// 2. when the car passes the corner's start, apex or end, or is close to its target point, the target moves on to the next of
//    them (m_cornerStage);
// 3. what follows from it: the offset to the target point, the speed for the road ahead, the spline and the behaviour.
// Must stay as they are: both sides of the segment compare read in place and dseg only behind it; the position as members
// of `road`, not through references; the segment stored before m_driver is read; slot1 read before n1.
void CAIPlanner::UpdateTarget()
{
    CAIPlanner &road = *this;
    bool force = false;
    if (m_forceTarget) {
        m_forceTarget = false;
        force = true;
    }
    if (!UpdateCurrentSegment(this))
        return;
    const CRacer *drv = m_driver;
    if (road.m_seg != drv->progress.roadSegment) {
        CRoadSeg *dseg = drv->progress.roadSegment;
        if (!dseg->GetLaneUseFlags(drv->progress.roadNode, this, (unsigned short)(drv->progress.roadNode + 8))) {
            road.m_seg = dseg;
            road.m_node = drv->progress.roadNode;
            road.m_lane = drv->progress.roadLane;
        } else {
            unsigned short here = drv->progress.roadNode;
            unsigned short next;                // the node reached, one variable for both clear walks
            CRoadSeg *last;                     // the last lane reached by the walk on side 1
            // The driver's lane lies beside the planner's: the planner keeps its own.
            if (!dseg->m_track->ClearAhead(here, 1)) {
                if (WalkToDriver(road, 0, dseg, last) || WalkToDriverAgain(road, 1, dseg, last))
                    goto located;
            } else {
                if (WalkToDriverWhileClear(road, 0, dseg, last, next) || WalkToDriverWhileClear(road, 1, dseg, last, next))
                    goto located;
            }
            if (dseg->m_track->ClearAhead(here, 1)) {
                road.m_seg = dseg;
                const CRacer *d1 = m_driver;
                road.m_node = d1->progress.roadNode;
                road.m_lane = d1->progress.roadLane;
            } else {
                // The driver's node number is used in the last lane's track, although it belongs to the driver's lane (as the
                // original does).
                const CRacer *d2 = m_driver;
                unsigned char slot = last->m_track->m_nodes[d2->progress.roadNode].m_seg[0];
                const CRoadNode &nd = last->m_track->m_nodes[d2->progress.roadNode];
                int n0 = nd.m_next[0];
                if (RoadRangeClear(slot, 1, (unsigned short)n0)) {
                    road.m_seg = &g_roadSegs[slot];
                    road.m_node = n0;
                    road.m_lane = d2->progress.roadLane;
                } else {
                    const CRoadNode &nd1 = last->m_track->m_nodes[d2->progress.roadNode];
                    unsigned char slot1 = nd1.m_seg[1];
                    unsigned short n1 = nd1.m_next[1];
                    if (RoadRangeClear(slot1, 1, (unsigned short)n1)) {
                        road.m_seg = &g_roadSegs[slot1];
                        road.m_node = n1;
                        road.m_lane = d2->progress.roadLane;
                    }
                }
            }
        }
        ResetLanes();
        force = true;
    }
located:
    // Is the car close to its target point, or level with it along the road?
    CVec4 toTarget;
    toTarget = Vec4Sub(m_targetPoint, m_driver->progress.car->GetPosition());
    float len = toTarget.Length();
    if (g_aiTuning.m_distUpdateTargetPos > len)
        force = true;
    CRoadSeg *seg = road.m_seg;
    unsigned short here = road.m_node;
    CVec4 dir;
    seg->GetRoadDirection(here, &dir);
    dir.y = 0.0f;
    dir.Normalise();
    float dot = dir.Dot(toTarget);
    bool step = WithinRange(dot, g_aiTuning.m_perpDistUpdateTargetPos) ? true : force;
    bool calc = false;
    switch (m_cornerStage) {            // then, or when it has passed the node, go on to the next stage of the corner
    case CORNERSTAGE_START:
        if (step || seg->IsAtOrAhead(here, (unsigned short)m_cornerStartNode)) {
            m_cornerStage = CORNERSTAGE_APEX;
            calc = true;
        }
        break;
    case CORNERSTAGE_APEX:
        if (step || seg->IsAtOrAhead(here, (unsigned short)m_cornerApexNode)) {
            m_cornerStage = CORNERSTAGE_END;
            calc = true;
        }
        break;
    case CORNERSTAGE_END:
        if (step || seg->IsAtOrAhead(here, (unsigned short)m_cornerEndNode)) {
            m_cornerStage = CORNERSTAGE_PASSED;
            m_cornerKind = CORNER_UNKNOWN;
            calc = true;
        }
        break;
    }
    if (calc) {
        CallNextTargetPosition(this);
        UpdateDriftFlag();
    }
    m_targetOffset.v = Vec4Sub(m_targetPoint, m_driver->progress.car->GetPosition()).v;
    m_carAlong = CarAlongShare();
    UpdateRoadSpeed();
    CallSplineVectors(&m_spline);
    ((CAIBehaviour *)&m_behaviourState)->Update();
}

// FUNCTION: 0x00176090 ?ResetLanes@CAIPlanner@@QAEXXZ
// Forgets the corner, so that the next update looks for one again: its end and the target are the planner's own node, its other
// nodes and edge positions are empty.
void CAIPlanner::ResetLanes()
{
    m_cornerKind = m_cornerStage = 2;   // CORNER_UNKNOWN, CORNERSTAGE_END: one assignment for both, as the game stores them
    m_cornerEndNode = m_node;
    m_cornerSide = CORNERSIDE_RESET;
    m_wideApex = 0;
    *(unsigned short *)& m_cornerStartNode = 0xFFFF;
    m_targetNode = m_node;
    *(unsigned short *)& m_cornerApexNode = 0xFFFF;
    *(unsigned short *)& m_unusedCornerNode = 0xFFFF;
    *(unsigned short *)& m_cornerSearchNode = 0xFFFF;
    m_cornerStart.v = _mm_setzero_ps();
    m_cornerApex.v = _mm_setzero_ps();
    m_cornerExit.v = _mm_setzero_ps();
    (*m_edgeSegs) = 0xFF;
    *(unsigned short *)& (*m_edgeNodes) = 0xFFFF;
    (*m_edgeSides) = ROADEDGE_NONE;
    m_edgeSegs[1] = 0xFF;
    *(unsigned short *)& m_edgeNodes[1] = (signed char) 0xFF;
    m_edgeSides[1] = ROADEDGE_NONE;
    m_edgeSegs[2] = 0xFF;
    *(unsigned short *)& 2 [m_edgeNodes] = 0xFFFF;
    m_edgeSides[2] = ROADEDGE_NONE;
    m_exitDir.v = _mm_setzero_ps();
}


// FUNCTION: 0x00175390 ?AILanePoint@@YGXPAUCAISegHolder@@GHPAUCVec4@@@Z
// The edge of the drivable road beside a node: goes sideways (`side` is an ERoadEdge) lane by lane while the lane is not
// blocked and gives the outer edge point of the last one. `lane` is the road segment and `seg` the node.
void __stdcall AILanePoint(CAISegHolder *lane, unsigned short seg, int side, CVec4 *out)
{
    unsigned short node = seg;
    unsigned pt;
    int link;
    if (side == ROADEDGE_SIDE0) {
        pt = ((const CAILaneLink *)((CRoadSeg *)lane)->m_track->m_points)[node].m_a;
        link = 0;
    } else {
        pt = ((const CAILaneLink *)((CRoadSeg *)lane)->m_track->m_points)[node].m_b;
        link = 1;
    }
    CRoadSeg *w = (CRoadSeg *)lane;
    unsigned char id = w->m_track->m_nodes[node].m_seg[link];
    unsigned short next = w->m_track->m_nodes[node].m_next[link];
    while (SegNodeClearInline(id, next)) {      // id and next must be read in front of the loop and again at its end
        w = &g_roadSegs[id];
        if (side == ROADEDGE_SIDE0)
            pt = ((const CAILaneLink *)w->m_track->m_points)[next].m_a;
        else
            pt = ((const CAILaneLink *)w->m_track->m_points)[next].m_b;
        id = w->m_track->m_nodes[next].m_seg[link];
        next = w->m_track->m_nodes[next].m_next[link];
    }
    *out = ((const CVec4 *)g_trackDataTables[4])[pt];
}

#pragma inline_depth(0)             // the game calls CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x001754b0
// How far across the whole drivable road `pos` is at a node: 0 at its left edge (side 0), 1 at the right one (all lanes that are
// not blocked; AILaneTotalWidth is their width). `lane` is the road segment, `seg` the node.
float __stdcall AILaneOffset(CRoadSeg *lane, unsigned short seg, const CVec4 *pos)
{
    float len = AILaneTotalWidth(seg, lane, seg);
    CVec4 dir;
    lane->GetRoadDirection(seg, &dir);
    // Vec4Cross(dir, g_vecUp), written out: inline_depth(0) would also out-line the header inline
    __m128 a1 = _mm_shuffle_ps(dir.v, dir.v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    dir.v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    dir.y = 0.0f;
    dir.Normalise();
    CVec4 edge;
    AILanePoint((CAISegHolder *)lane, seg, ROADEDGE_SIDE0, &edge);
    __m128 sq = _mm_mul_ps(_mm_sub_ps(pos->v, edge.v), dir.v);       // Dot(pos - edge, dir)
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 sum3 = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    sum3 = _mm_add_ss(sum3, zwxy);
    float fromEdge;
    _mm_store_ss(&fromEdge, sum3);
    return fromEdge / len;
}
#pragma inline_depth()

// CRoadSeg::IsAtOrAhead 0x174A50 as CalculateNextTargetPosition expands it: one compare per sign. True when `node` is level with
// `other` or past it.
static __forceinline bool SegIsAtOrPast(const CRoadSeg *seg, unsigned short node, unsigned short other)
{
    CRoadTrack *track = seg->m_track;
    int half = track->m_count >> 1;
    int ahead = node - other;
    if (track->m_loops) {
        if (ahead >= 0) {
            if (ahead < half)
                return true;
            return false;
        }
        if (ahead >= -half)
            return false;
        return true;
    }
    if (ahead >= 0)
        return true;
    return false;
}

// UpdateTargetAcross 0x178190 as CalculateNextTargetPosition expands it at its last two exits.
static __forceinline void UpdateTargetAcrossInl(CAIPlanner *p)
{
    p->m_targetAcross = p->m_seg->Distance(p->m_targetNode, &p->m_targetPoint, 0.0f);
}

// Works out the corner's three points at the edges of the road: the start and the end on its outside, the apex on its inside.
// `side` is m_cornerSide.
// The side and the first node must be parameters: after the search the game tests its own copies (0x177075, 0x1770A6).
static __forceinline void LaneEdgeSetup(CAIPlanner *p, const int &side, const unsigned short &first)
{
    if (side == CORNERSIDE_SIDE1) {
        p->CalculateNearEdgePosition(first, ROADEDGE_SIDE1, &p->m_cornerStart, (unsigned char *)&p->m_edgeSegs[0],
                                     (unsigned short *)&p->m_edgeNodes[0]);
        p->CalculateNearEdgePosition(p->m_cornerEndNode, ROADEDGE_SIDE1, &p->m_cornerExit, (unsigned char *)&p->m_edgeSegs[2],
                                     (unsigned short *)&p->m_edgeNodes[2]);
        p->CalculateEdgePosition(p->m_cornerApexNode, p->m_cornerStartNode, ROADEDGE_SIDE0, &p->m_cornerApex,
                                 (unsigned char *)&p->m_edgeSegs[1], (unsigned short *)&p->m_edgeNodes[1]);
        p->m_edgeSides[0] = ROADEDGE_SIDE1;
        p->m_edgeSides[1] = ROADEDGE_SIDE0;
        p->m_edgeSides[2] = ROADEDGE_SIDE1;
    } else {
        p->CalculateNearEdgePosition(first, ROADEDGE_SIDE0, &p->m_cornerStart, (unsigned char *)&p->m_edgeSegs[0],
                                     (unsigned short *)&p->m_edgeNodes[0]);
        p->CalculateNearEdgePosition(p->m_cornerEndNode, ROADEDGE_SIDE0, &p->m_cornerExit, (unsigned char *)&p->m_edgeSegs[2],
                                     (unsigned short *)&p->m_edgeNodes[2]);
        p->CalculateEdgePosition(p->m_cornerApexNode, p->m_cornerStartNode, ROADEDGE_SIDE1, &p->m_cornerApex,
                                 (unsigned char *)&p->m_edgeSegs[1], (unsigned short *)&p->m_edgeNodes[1]);
        p->m_edgeSides[0] = ROADEDGE_SIDE0;
        p->m_edgeSides[1] = ROADEDGE_SIDE1;
        p->m_edgeSides[2] = ROADEDGE_SIDE0;
    }
}

// Moves the planner onto a node of another lane.
static __forceinline void StepOntoRoad(CAIPlanner *p, CRoadSeg *road, unsigned short node)
{
    p->m_seg = road;
    p->m_node = node;
    p->m_lane = 0;
}

// Heads for `node`, the corner's node for this stage.
static __forceinline void ChooseLaneNode(CAIPlanner *p, int stage, unsigned short node)
{
    p->m_cornerStage = stage;
    p->m_targetNode = node;
}

// FUNCTION: 0x00176af0
// Moves the planner's target point on.
// - No corner known (also after passing one): looks for the next one on this lane, then on the lanes beside it
//   (side 0, then side 1), and heads for its start, apex or end, whichever lies ahead. If there is none it makes a straight one
//   up from here to the end of the track.
// - Heading for the apex: takes its point.
// - Heading for the end: if the next corner starts at most 12 nodes after this one's end, goes over to it at once; if
//   not, takes the end's point.
// The repeated ends, the two whole AIFindNextCorner calls and the order of the stores must stay.
void CAIPlanner::CalculateNextTargetPosition()
{
    CONV_STACK_THIS();
    // The segment, the state (m_cornerStage), the chosen node (m_targetNode) and m_driftCorner must be used as members, not through references.

    if (m_cornerKind != CORNER_REAL && m_cornerKind != CORNER_STRAIGHT) {
        // Look for a corner; the planner itself moves over to the lane where one is found.
        if (!FindNextCorner()) {
            CRoadSeg *startSeg = m_seg;
            int startNode = (unsigned short)m_node;
            do {
                int here = (unsigned short)m_node;
                const CRoadNode *nl = m_seg->m_track->m_nodes + here;
                unsigned char next = nl->m_seg[0];
                unsigned short nextNode = nl->m_next[0];
                if (RoadLaneCheck(this, next, nextNode, nextNode + 8) & LANEUSE_FORBIDDEN) {
                    m_seg = startSeg;
                    m_node = startNode;
                    goto link1;
                }
                StepOntoRoad(this, &g_roadSegs[next], nextNode);
                ResetLanes();
            } while (!FindNextCorner());
            goto stepped;
        link1:
            do {
                int here = (unsigned short)m_node;
                const CRoadNode *nl = m_seg->m_track->m_nodes + here;
                unsigned char next = nl->m_seg[1];
                unsigned short nextNode = nl->m_next[1];
                if (RoadLaneCheck(this, next, nextNode, nextNode + 8) & LANEUSE_FORBIDDEN)
                    goto noStep;
                StepOntoRoad(this, &g_roadSegs[next], nextNode);
                ResetLanes();
            } while (!FindNextCorner());
            goto stepped;
        noStep:
            // No corner anywhere: from this node to the end of the track, "apex" half way, with a radius of 5000 m (straight).
            // The planner stays on the last lane that the walk on side 1 reached.
            m_cornerSide = CORNERSIDE_NONE;
            m_cornerStartNode = m_node;
            m_cornerEndNode = m_seg->m_track->m_count - 1;
            m_cornerApexNode = (short)(((unsigned short)m_cornerEndNode + (unsigned short)m_cornerStartNode) / 2);
            m_cornerRadius = 5000.0f;
            m_unusedCornerSpeed = 5000.0f;
            m_cornerAngle = 0.1f;
            m_cornerSide = CORNERSIDE_NONE;
            m_cornerKind = CORNER_STRAIGHT;
            m_takeDrifting = 0;
        }
        // Lay the corner's three points at the edges of the road, and head for the first of its nodes that is still ahead.
    stepped:
        m_edgeSegs[0] = -1;
        m_edgeNodes[0] = -1;
        m_edgeSegs[1] = -1;
        m_edgeNodes[1] = -1;
        m_edgeSegs[2] = -1;
        m_edgeNodes[2] = -1;
        if (m_cornerSide != CORNERSIDE_NONE)
            LaneEdgeSetup(this, m_cornerSide, *(const unsigned short *)&m_cornerStartNode);
        {
            if (SegIsAtOrPast(m_seg, m_node, m_cornerApexNode))     // already past the apex
                goto headForEnd;
            unsigned short first = (unsigned short)m_cornerStartNode;
            if (m_seg->IsAtOrAhead((unsigned short)m_node, first)) {
                m_targetNode = m_cornerApexNode;
                m_cornerStage = CORNERSTAGE_APEX;
                ApplyLaneChoice();
                UpdateTargetAcross();
                return;
            }
            m_cornerStage = CORNERSTAGE_START;
            m_targetNode = first;
            m_driftCorner = 0;
            ApplyLaneChoice();
            UpdateTargetAcross();
            return;
        }
    headForEnd:
        // through the helper: it loads the node before it stores the state
        ChooseLaneNode(this, CORNERSTAGE_END, m_cornerEndNode);
        ApplyLaneChoice();                      // every path must have its own copy of the end
        UpdateTargetAcrossInl(this);
        return;
    } else {
        switch (m_cornerStage) {
        case CORNERSTAGE_APEX:
            ApplyLaneChoice();
            UpdateTargetAcrossInl(this);
            return;
        case CORNERSTAGE_END: {
            {
                // The corner after this one, and whether it starts within 12 nodes after this one's end.
                CRoadSeg *seg = m_seg;
                int n = (unsigned short)m_cornerEndNode + 12;
                if (seg->m_track->m_loops)
                    n = (n + seg->m_track->m_count) % seg->m_track->m_count;
                else
                    n = Clamp(n, 0, seg->m_track->m_count - 1);
                int ahead = (unsigned short)n;
                unsigned short startNode, apexNode, endNode;
                float radius, unusedSpeed, angle;
                char takeDrifting, wideApex;
                int side, kind;
                bool ok;
                if (g_trackDataTables[6] > 0)
                    ok = AIFindNextCorner(this, m_seg, (unsigned short)m_cornerApexNode, (short *)&startNode, (short *)&apexNode,
                                    (short *)&endNode, &radius, &unusedSpeed, &angle, &side, &kind, &takeDrifting, &wideApex);
                else
                    ok = AIFindNextCorner(this, m_seg, (unsigned short)m_cornerSearchNode, (short *)&startNode, (short *)&apexNode,
                                    (short *)&endNode, &radius,&unusedSpeed, &angle, &side, &kind, &takeDrifting, &wideApex);
                if (ok && side != CORNERSIDE_NONE) {
                    CRoadSeg *road = m_seg;
                    unsigned short first = startNode;
                    if (road->IsAtOrAhead(ahead, first)) {
                        // Go over to it: head for its first node that is still ahead, and take over all that is known of it.
                        unsigned short here = (unsigned short)m_node;
                        m_cornerKind = CORNER_REAL;
                        if (road->IsAtOrAhead(first, here)) {
                            m_cornerStage = CORNERSTAGE_START;
                            m_targetNode = first;
                            m_driftCorner = 0;
                        } else if (road->IsAtOrAhead(apexNode, here)) {
                            m_cornerStage = CORNERSTAGE_APEX;
                            m_targetNode = apexNode;
                        } else {
                            m_cornerStage = CORNERSTAGE_END;
                            m_targetNode = endNode;
                        }
                        // The order of these statements must stay: it decides the registers.
                        m_cornerApexNode = apexNode;
                        m_cornerEndNode = endNode;
                        m_cornerSide = side;
                        m_cornerRadius = radius;
                        m_unusedCornerSpeed = unusedSpeed;
                        m_cornerAngle = angle;
                        m_cornerKind = kind;
                        m_takeDrifting = takeDrifting;
                        m_wideApex = wideApex;
                        m_cornerStartNode = first;
                        m_edgeSegs[0] = -1;
                        m_edgeNodes[0] = -1;
                        m_edgeSegs[1] = -1;
                        m_edgeNodes[1] = -1;
                        m_edgeSegs[2] = -1;
                        m_edgeNodes[2] = -1;
                        LaneEdgeSetup(this, side, startNode);
                        ApplyLaneChoice();
                        UpdateTargetAcross();
                        return;
                    }
                }
            }
            ApplyLaneChoice();
            UpdateTargetAcrossInl(this);
            return;
        }
        default:
            return;
        }
    }
}

// FUNCTION: 0x001771d0
// Looks for the next corner on the planner's lane, from its target node or, when that is unset, from its own node, and stores it
// in the planner's corner fields. False when there is none.
bool CAIPlanner::FindNextCorner()
{
    if ((unsigned short)m_targetNode == 0xFFFF) {
        return AIFindNextCorner(this, m_seg, (unsigned short)m_node, &m_cornerStartNode, &m_cornerApexNode, &m_cornerEndNode,
                          &m_cornerRadius, &m_unusedCornerSpeed, &m_cornerAngle, &m_cornerSide, &m_cornerKind, &m_takeDrifting, &m_wideApex);
    }
    return AIFindNextCorner(this, m_seg, (unsigned short)m_targetNode, &m_cornerStartNode, &m_cornerApexNode, &m_cornerEndNode,
                      &m_cornerRadius, &m_unusedCornerSpeed, &m_cornerAngle, &m_cornerSide, &m_cornerKind, &m_takeDrifting, &m_wideApex);
}

// A corner of the track: an entry of the corner table (g_trackDataTables[2], 12 bytes, sorted by m_seg; count g_trackDataTables[6]).
// m_radius is in metres: in the tracks' files it is what the road's own points give (47 for a bend of about 40 m, some 30000 on a
// straight). The driver takes the number as it is for the speed there, in m/s (UpdateRoadSpeed).
struct SCornerEntry
{
    unsigned short m_startNode;                 // +0x00
    unsigned short m_apexNode;              // +0x02
    unsigned short m_endNode;                 // +0x04
    unsigned short m_radius;                // +0x06 metres (a float for the caller)
    unsigned char  m_seg;               // +0x08
    unsigned char  m_tightness;                // +0x09 about 255 - m_radius / 20; never used
    unsigned char  m_flags;             // +0x0A CORNERFLAG_
    unsigned char  m_pad0b;
};
enum
{
    CORNERFLAG_SIDE_MASK = 3,           // the corner's outside: 0 = it has none, 1 = side 1 of the road, else side 0
    CORNERFLAG_SIDE1     = 1,
    CORNERFLAG_WIDE_APEX = 4            // CAIPlanner::m_wideApex
};
#define CORNER_TABLE ((SCornerEntry *)g_trackDataTables[2])

// Node `x` moved within the track: wrapped on a loop, else clamped to the range.
// The track must be read from the segment at each use, not passed in.
static __forceinline unsigned short CornerWrapNode(const CRoadSeg *seg, int x)
{
    if (seg->m_track->m_loops)
        return (unsigned short)((x + seg->m_track->m_count) % seg->m_track->m_count);
    return (unsigned short)Clamp(x, 0, seg->m_track->m_count - 1);
}

// Moves a node `delta` along the segment's track (wrapping on a loop, clamped otherwise).
// The two returns must stay (one reassigned `node` gives other code in AIFindNextCorner).
static __forceinline unsigned short CornerStepNode(const CRoadSeg *seg, unsigned short node, short delta)
{
    if (!delta)
        return node;
    return CornerWrapNode(seg, node + delta);
}

// The end of AIFindNextCorner: the angle (degrees) between the directions of the road at the planner's corner start and end.
#define CORNER_ANGLE(self, seg)     do {         (seg)->GetRoadDirection((self)->m_cornerStartNode, &p0);         (seg)->GetRoadDirection((self)->m_cornerEndNode, &p1);         p0.Normalise();         p1.Normalise();         (self)->m_cornerAngle = AIAcosf(p0.Dot(p1)) * 57.29578f;     } while (0)

// FUNCTION: 0x001772a0
// Finds the next corner of a lane in the corner table. It is the nearest one whose apex is ahead of `node`; its start and end
// are moved outwards by a number of nodes that grows with the car's speed (other values when the corner is one to drift).
// Without one, a corner whose end is still ahead is taken as it is. False when there is neither.
// The results are the planner's corner fields of those names; *unusedSpeed and *angle only get 0: the angle always goes into
// self->m_cornerAngle, from self's own start and end. Nothing reads it.
bool __stdcall AIFindNextCorner(CAIPlanner *self, CRoadSeg *seg, unsigned short node, short *startNode,
                                short *apexNode, short *endNode, float *radius, float *unusedSpeed, float *angle, int *side,
                                int *kind, char *takeDrifting, char *wideApex)
{
    CONV_STACK(self); CONV_STACK(seg); CONV_STACK(node); CONV_STACK(startNode); CONV_STACK(apexNode); CONV_STACK(endNode);
    CONV_STACK(radius); CONV_STACK(unusedSpeed); CONV_STACK(angle); CONV_STACK(side); CONV_STACK(kind);
    CONV_STACK(takeDrifting); CONV_STACK(wideApex);
    CVec4 p0, p1;                       // CORNER_ANGLE's two directions: must be one pair for both uses
    int best = 10000;
    // The nearest corner whose apex is ahead (the table is sorted by lane).
    for (int k = 0; k < g_trackDataTables[6]; k++) {
        int ent = CORNER_TABLE[k].m_seg;
        int id = *(int *)seg;
        if (id == ent) {
            int dist = CORNER_TABLE[k].m_apexNode - node;
            if (dist < 0)
                dist = seg->m_track->m_loops ? dist + seg->m_track->m_count : 10000;
            if (dist < best && dist > 0) {
                best = dist;
                *startNode = CORNER_TABLE[k].m_startNode;
                *apexNode = CORNER_TABLE[k].m_apexNode;
                *endNode = CORNER_TABLE[k].m_endNode;
                *radius = (float)CORNER_TABLE[k].m_radius;
                *wideApex = (CORNER_TABLE[k].m_flags & CORNERFLAG_WIDE_APEX) == CORNERFLAG_WIDE_APEX;
                *unusedSpeed = 0.0f;
                *angle = 0.0f;
                unsigned char sideBits = CORNER_TABLE[k].m_flags & CORNERFLAG_SIDE_MASK;
                if (sideBits == 0) {
                    *side = CORNERSIDE_NONE;
                    *kind = CORNER_STRAIGHT;
                    *takeDrifting = 0;
                } else if (sideBits == CORNERFLAG_SIDE1) {
                    *side = CORNERSIDE_SIDE1;
                    *kind = CORNER_REAL;
                } else {
                    *side = CORNERSIDE_SIDE0;
                    *kind = CORNER_REAL;
                }
            }
        } else if (id < ent) {
            break;
        }
    }
    if (best < 10000) {
        // The faster the car, the earlier it starts to turn in and the later the corner ends.
        float fast = self->m_driver->progress.car->m_speed * 2.2369363f;
        fast = fast * 0.00666666683f;       // 1/150: the full extra distance from 150 mph on
        float share = MinF(fast, 1.0f);
        unsigned short total;
        unsigned short extra;
        if (self->m_driftCornerRadius > *radius) {
            *takeDrifting = 1;
            extra = (unsigned short)(g_aiTuning.m_cornerExtraSegmentsDrifting * share);
            total = extra + g_aiTuning.m_cornerStartSegmentsDrifting;
        } else {
            *takeDrifting = 0;
            extra = (unsigned short)(g_aiTuning.m_cornerExtraSegments * share);
            total = extra + g_aiTuning.m_cornerStartSegments;
        }
        short step = (short)total;
        const CRoadSeg *road = seg;         // must be a local, not the parameter
        *startNode = CornerStepNode(road, *startNode, (short)-step);
        *endNode = CornerStepNode(road, *endNode, step);
        CORNER_ANGLE(self, seg);
        return true;
    }
    // No apex ahead: the first corner of this lane whose end still is.
    for (int k = 0; k < g_trackDataTables[6]; k++) {
        int id = *(int *)seg;
        if (id == CORNER_TABLE[k].m_seg) {
            int dist = CORNER_TABLE[k].m_endNode - node;     // the corner's last node here, not m_apexNode (0x1776B0)
            if (dist < 0) {
                if (!seg->m_track->m_loops)
                    continue;
                dist += seg->m_track->m_count;
            }
            if (dist >= 10000 || dist <= 0)
                continue;
            *startNode = CORNER_TABLE[k].m_startNode;
            *apexNode = CORNER_TABLE[k].m_apexNode;
            *endNode = CORNER_TABLE[k].m_endNode;
            *radius = (float)CORNER_TABLE[k].m_radius;
            *wideApex = (CORNER_TABLE[k].m_flags & CORNERFLAG_WIDE_APEX) == CORNERFLAG_WIDE_APEX;
            *unusedSpeed = 0.0f;
            *angle = 0.0f;
            unsigned char sideBits = CORNER_TABLE[k].m_flags & CORNERFLAG_SIDE_MASK;
            if (sideBits == 0) {
                *side = CORNERSIDE_NONE;
                *kind = CORNER_STRAIGHT;
                *takeDrifting = 0;          // must be written in both arms of the outer test
            } else {
                if (sideBits == CORNERFLAG_SIDE1) {
                    *side = CORNERSIDE_SIDE1;
                    *kind = CORNER_REAL;
                } else {
                    *side = CORNERSIDE_SIDE0;
                    *kind = CORNER_REAL;
                }
                *takeDrifting = 0;
            }
            CORNER_ANGLE(self, seg);
            return true;
        } else if (id < CORNER_TABLE[k].m_seg) {
            break;
        }
    }
    return false;
}

// 0x178B80 (defined below). Must be a free function with this parameter order: they decide the registers.
void __stdcall AILaneAfter(CVec4 *at, CAILaneView *v, unsigned short node, int spline, CVec4 *out);

// AILaneLerp must call 0x178B80 through this inline: a direct call would change the callee's calling convention.
static __forceinline void LaneAfter(CVec4 *at, CAILaneView *v, unsigned short node, int spline, CVec4 *out)
{
    AILaneAfter(at, v, node, spline, out);
}

// The point `t` of the way across the lane at `node`; where the lane has no width, its edge point.
// As CAIPlanner::PointAlong (0x1781C0) plus that case. Must be defined under inline_depth(0): the game calls
// CVec4::Normalise (0x11640) and GetWidth out of line here.
#pragma inline_depth(0)
static __forceinline void LanePointAt(CAILaneView *v, unsigned short node, CVec4 *out, float t)
{
    const CAILaneLink *l = v->m_track->m_points + node;
    if (l->m_a != l->m_b) {
        CVec4 edge;
        edge.v = ((const CVec4 *)g_trackDataTables[4])[l->m_a].v;
        CVec4 acrossDir;
        acrossDir.v = _mm_sub_ps(((const CVec4 *)g_trackDataTables[4])[l->m_b].v, edge.v);
        acrossDir.Normalise();
        float metres = v->GetWidth(node) * t;
        CVec4 offset;
        offset.v = _mm_mul_ps(acrossDir.v, _mm_load1_ps(&metres));
        out->v = _mm_add_ps(offset.v, edge.v);
    } else {
        unsigned short ia = l->m_a;
        out->v = ((const CVec4 *)g_trackDataTables[4])[ia].v;
    }
}
#pragma inline_depth()

// FUNCTION: 0x00178ad0
// *out = the point `t` of the way across the lane at `node`. `spline` is the CAISplineBlock. The call behind it (AILaneAfter,
// 0x178B80) was probably meant to move the point off a lane the driver may not use, but it leaves it as it is.
void __stdcall AILaneLerp(int spline, CAILaneView *v, unsigned short node, CVec4 *out, float t)
{
    LanePointAt(v, node, out, t);
    LaneAfter(out, v, node, spline, out);
}

// The game calls CVec4::Normalise (0x11640) and GetWidth out of line in Distance but expands CVec4::Dot: only these
// wrappers may stand under inline_depth(0).
#pragma inline_depth(0)
static __forceinline void DistNormalise(CVec4 &d) { d.Normalise(); }
static __forceinline float DistLaneWidth(CAILaneView *v, unsigned short node) { return v->GetWidth(node); }
#pragma inline_depth()

// FUNCTION: 0x00175930
// How far across the lane `pos` is at `node`: 0 at `margin` metres inside the edge m_a, 1 at `margin` metres inside the edge m_b
// (0.5 where the lane has no width; not limited to 0..1). `extern inline` must stay: it changes the code of 0x178E10.
extern inline __declspec(noinline) float CRoadSeg::Distance(unsigned short node, CVec4 *pos, float margin)
{
    CAILaneView *v = (CAILaneView *)this;
    const CAILaneLink *l = v->m_track->m_points + node;
    float across;                       // must be one result variable, built in two steps
    if (l->m_b != l->m_a) {
        CVec4 edge;
        edge.v = ((const CVec4 *)g_trackDataTables[4])[l->m_a].v;
        CVec4 acrossDir;
        acrossDir.v = _mm_sub_ps(((const CVec4 *)g_trackDataTables[4])[l->m_b].v, edge.v);
        DistNormalise(acrossDir);
        CVec4 rel;
        rel.v = _mm_sub_ps(pos->v, edge.v);
        float dot = rel.Dot(acrossDir);
        across = dot - margin;
        across = across / (DistLaneWidth(v, node) - margin * 2.0f);
    } else
        across = 0.5f;
    return across;
}

// FUNCTION: 0x00175860
// How far along the road `pos` is from `node` to the next node, as a fraction (at most 1, negative before the node).
float CRoadSeg::DistanceTo(unsigned short node, CVec4 *pos)
{
    // Every distance must be read through m_track again, without a local.
    float len;
    if (node > 0)
        len = m_track->m_distances[node].m_atEnd - m_track->m_distances[node - 1].m_atEnd;
    else
        len = m_track->m_distances[node].m_atEnd;
    CVec4 dir;
    GetRoadDirection(node, &dir);
    DistNormalise(dir);                 // 0x175860 calls CVec4::Normalise (0x11640) and GetRoadDirection out of line
    const CAILaneLink *l = m_track->m_points + node;
    __m128 sq = _mm_mul_ps(_mm_sub_ps(pos->v, ((const CVec4 *)g_trackDataTables[4])[l->m_a].v), dir.v);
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
// The nearest lane on side `link` of *node that is not blocked there, passing over the blocked ones; updates *node. 0 if there
// is none.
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
            if ((t->m_nodes[k].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED) { ok = false; break; }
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
// The six nodes for the spline: the one before `node`, `node` itself and the four after it. They go round a loop; on an open
// track they stay inside it. False when the track has fewer than six nodes.
// The looped arm must use the parameter itself, not a copy.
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
// Keeps a car's place on the road (the segment *hp and the node *idxp in it) up to date for its position ctx: searches the whole
// road when it has no segment yet, then walks on from there. *out, if wanted, is how far it is between the node and the next, 0..1
// (`alt`: worked out the simpler way, GetFwdFracByMiddle).
// False when ctx is the zero vector or no road is loaded. The test `idx == -1` is never true: the node is unsigned, so 0xFFFF.
bool UpdateCurrentAILaneSegment(CRoadSegView **hp, unsigned char *flag, float *out, bool alt, unsigned short *idxp, CWorldPos *ctx)
{
    CONV_STACK(hp);
    unsigned short idx = *idxp;
    CRoadSegView *h = *hp;
    const float *c = (const float *)ctx;
    if ((c[0] == 0.0f && c[1] == 0.0f && c[2] == 0.0f) || g_trackDataTables[5] <= 0)
        return false;
    if (h == 0 || idx == -1) {
        FindClosestAILaneSegment(&h, &idx, flag, ctx);
        if (h == 0)
            return false;
        *hp = h;
        *idxp = idx;
        *flag = 0;
    }
    unsigned short found = idx;
    h = WalkLanesToFindPosition(idx, (unsigned)h, &found, ctx);
    *hp = h;
    *idxp = found;
    *flag = 0;
    if (out != 0) {
        if (alt)
            *out = h->GetFwdFracByMiddle(found, ctx);
        else
            *out = h->GetFwdFrac(found, ctx);
    }
    return true;
}
#undef PT
#undef POS

// FUNCTION: 0x00175570 ?WalkLanesToFindPosition@@YIPAUCRoadSegView@@GIPAGPAUCWorldPos@@@Z
// Walks the road from `seg` (passed as `id`) and node *idx towards the node that `ctx` is nearest (at most 0x80
// steps, never reversing the direction it came from), writes that node to *idx and returns its segment.
// The last two arms must assign `cur` directly, without a local for the next node.
CRoadSegView * __fastcall WalkLanesToFindPosition(unsigned short idxHint, unsigned id, unsigned short *idx, CWorldPos *ctx)
{
    CRoadSeg *seg = (CRoadSeg *) id;
    unsigned short node = *idx;
    unsigned short cur = node;
    int from = OUTSIDE_NO_STEP;
    int count = 0;
    unsigned flags;
    for (flags = seg->OutsideFlags(node, ctx); flags; flags = seg->OutsideFlags(node, ctx)) {
        if (0x80 == ++count) {
            break;
        }
        if (flags & OUTSIDE_AHEAD) {
            if (from == OUTSIDE_BEHIND) {
                break;
            }
            CRoadSeg *s = seg->AdvanceNode(&cur, 1);
            if (!s) {
                break;
            }
            from = OUTSIDE_AHEAD;
            node = cur;
            seg = s;
        } else if (flags & OUTSIDE_BEHIND) {
            if (from == OUTSIDE_AHEAD) {
                break;
            }
            CRoadSeg *s = seg->AdvanceNode(&cur, -1);
            if (!s) {
                break;
            }
            from = OUTSIDE_BEHIND;
            node = cur;
            seg = s;
        } else if (flags & OUTSIDE_SIDE0) {
            if (from == OUTSIDE_SIDE1) {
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
            from = OUTSIDE_SIDE0;
            node = cur;
            seg = s;
        } else if (flags & OUTSIDE_SIDE1) {
            if (from == OUTSIDE_SIDE0) {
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
            from = OUTSIDE_SIDE1;
            node = cur;
            seg = s;
        }
    }
    *idx = node;
    return (CRoadSegView *) seg;
}

// FUNCTION: 0x00175a10
// Starts the planner: clears its spline and its behaviour, and it has no lane, node or corner yet. Lanes it should not use
// are only to be avoided (the "soft" flags), and it may use the oncoming ones until
// CB3AICar::Prepare takes that back. Always returns true.
bool CAIPlanner::Prepare()
{
    CAIPathReset(&m_spline, m_driver);
    ((CAIBehaviour *)&m_behaviourState)->Start(m_driver);
    m_targetPoint.v = _mm_setzero_ps();
    m_roadSpeed = 0.0f;
    m_targetOffset.v = _mm_setzero_ps();
    m_driftCorner = 0;
    m_takeDrifting = 0;
    m_seg = 0;
    m_forceTarget = true;
    m_targetAcross = 0.0f;
    m_carAlong = 0.0f;
    *(unsigned short *)&m_node = 0xFFFF;
    m_lane = 0xFF;
    ResetLanes();
    m_restrictedAllowed = 0;
    m_294 = 0;
    m_295 = 0;
    m_unusedCornerNode = 0;
    m_cornerSearchNode = 0;
    m_wideApex = 0;
    m_cornerRadius = 0.0f;
    m_unusedCornerSpeed = 0.0f;
    m_cornerAngle = 0.0f;
    m_oncomingWait = 0.0f;
    m_oncomingTimeLeft = 0.0f;
    m_driftCornerRadius = 0.0f;
    m_oncomingAllowed = 1;
    m_1f2 = 1;
    m_restrictedSoft = 1;
    m_oncomingSoft = 1;
    m_293 = 1;
    m_exitDir.v = _mm_setzero_ps();
    return true;
}

// CRoadSeg::DistanceAtNode as RoadSpanBetween expands it. The low distance and the result must be one variable, and
// the track must be read through `s` in each expansion.
static __forceinline float SegDistanceAt(CRoadSeg *s, float t)
{
    int n = s->m_track->m_count;
    const CRoadDistance *d = s->m_track->m_distances;
    unsigned short k = (unsigned short)(unsigned)t;
    if (k > n)
        k = (unsigned short)n;
    int i = k;
    int im1 = i - 1;
    float r = (im1 >= 0) ? d[im1].m_atEnd : 0.0f;
    if (i < n)
        r = r + (d[i].m_atEnd - r) * (t - (float)i);
    return r;
}

// FUNCTION: 0x00174be0
// The distance along the track from node b to node a (both with a fraction); on a loop a full lap is added when b is past a.
// No volatile reads here: they would change the code of its caller 0x178E10.
float __stdcall RoadSpanBetween(CRoadSeg *seg, float a, float b)
{
    CONV_STACK(seg);
    float count = (float)seg->m_track->m_count;
    float r = SegDistanceAt(seg, a) - SegDistanceAt(seg, b);
    if (seg->m_track->m_loops && b > a)
        r += seg->DistanceAtNode(count);
    return r;
}

// FUNCTION: 0x00176150 ?UpdateRoadSpeed@CAIPlanner@@QAEXXZ
// Sets the speed for the road ahead (m_roadSpeed, m/s): as many m/s as the corner's radius has metres (2 % more when it is taken
// drifting), and until the car is in the corner some more for each metre to its start; without a corner the driver's own target
// speed. Never more than that.
void CAIPlanner::UpdateRoadSpeed()
{
    if (m_cornerKind == CORNER_REAL && m_cornerRadius > 0.0f) {
        // each arm must read m_cornerRadius itself
        float inCorner;
        if (m_takeDrifting)
            inCorner = m_cornerRadius * krBrakeMargin;
        else
            inCorner = m_cornerRadius;
        if (m_cornerStage == CORNERSTAGE_START) {
            CRoadSeg *seg = m_seg;
            float span = seg->Span((unsigned short)m_cornerStartNode, (unsigned short)m_node);
            CCarEntity *car = m_driver->progress.car;
            CVec4 pos = car->m_matrix->row[3];
            float toStart = span - seg->DistanceAlongLink(&pos, (unsigned short)m_node);
            m_roadSpeed = g_aiTuning.m_distToBrakeSpeedFactor * toStart + inCorner;
        } else
            m_roadSpeed = inCorner;
    } else
        m_roadSpeed = m_driver->progress.Driver().m_targetSpeed;
    m_roadSpeed = MinF(m_roadSpeed, m_driver->progress.Driver().m_targetSpeed);
}

#pragma inline_depth(0)             // the game tail-jumps to CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x001769e0
// Sets the target point and node from the stage of the corner. In a real corner the point is the edge position worked out for
// that stage; otherwise it is the point at that node as far across as the car is now. For a corner's end it also keeps the
// direction of the road there (m_exitDir).
// The copies must go through _mm_store_ps: with `m_targetPoint.v = ...` the node is read before the store.
void CAIPlanner::ApplyLaneChoice()
{
    if (m_cornerKind == CORNER_REAL) {
        switch (m_cornerStage) {
        case CORNERSTAGE_END:
            _mm_store_ps(&m_targetPoint.x, m_cornerExit.v);
            m_targetNode = m_cornerEndNode;
            if (m_edgeSegs[2] != -1) {
                g_roadSegs[(unsigned char)m_edgeSegs[2]].GetRoadDirection(m_edgeNodes[2], &m_exitDir);
                m_exitDir.Normalise();
            } else {
                m_exitDir.v = _mm_setzero_ps();
            }
            break;
        case CORNERSTAGE_APEX:
            _mm_store_ps(&m_targetPoint.x, m_cornerApex.v);
            m_targetNode = m_cornerApexNode;
            break;
        case CORNERSTAGE_START:
            _mm_store_ps(&m_targetPoint.x, m_cornerStart.v);
            m_targetNode = m_cornerStartNode;
            break;
        }
    } else {
        switch (m_cornerStage) {
        case CORNERSTAGE_END: {
            unsigned short n = m_cornerEndNode;
            m_targetNode = n;
            SetAheadPoint(n, &m_targetPoint);
            break;
        }
        case CORNERSTAGE_APEX: {
            unsigned short n = m_cornerApexNode;
            m_targetNode = n;
            SetAheadPoint(n, &m_targetPoint);
            break;
        }
        case CORNERSTAGE_START: {
            unsigned short n = m_cornerStartNode;
            m_targetNode = n;
            SetAheadPoint(n, &m_targetPoint);
            break;
        }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x00174af0
// How far in metres `pos` is past `node` along the road, at most the distance to the next node.
// Measured at right angles to the line across the lane, or along the road's direction where the lane has no width.
float CRoadSeg::DistanceAlongLink(CVec4 *pos, unsigned short node)
{
    // m_track->m_distances must be read at every use, without a local, as in DistanceTo 0x175860.
    float len;
    if (node > 0)
        len = m_track->m_distances[node].m_atEnd - m_track->m_distances[node - 1].m_atEnd;
    else
        len = m_track->m_distances[node].m_atEnd;
    CVec4 diff;
    diff.v = _mm_sub_ps(pos->v, ((const CVec4 *)g_trackDataTables[4])[((const CAILaneLink *)m_track->m_points)[node].m_a].v);
    CVec4 forward;
    if (!AILaneForward((CAILaneView *)this, node, &forward))
        GetRoadDirection(node, &forward);
    DistNormalise(forward);             // the game calls CVec4::Normalise (0x11640) out of line here
    __m128 sq = _mm_mul_ps(diff.v, forward.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 sum3 = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    sum3 = _mm_add_ss(sum3, zwxy);
    float d;
    _mm_store_ss(&d, sum3);
    return MinF(d, len);
}

// FUNCTION: 0x00174cf0
// Finds the road segment and node nearest to the position ctx (its first three floats must not be all zero): the four road
// points at a node and the next are averaged and compared by squared distance. *out gets the segment, *idx the node, *flag 0;
// *out is null / *idx 0xFFFF when nothing is found.
void FindClosestAILaneSegment(CRoadSegView **out, unsigned short *idx, unsigned char *flag, CWorldPos *ctx)
{
    *out = 0;
    *idx = 0xFFFF;
    const float *xyz = (const float *)ctx;
    if (g_trackDataTables[5] != 0 && (xyz[0] != 0.0f || xyz[1] != 0.0f || xyz[2] != 0.0f)) {
        float best = 3.402823466e+38f;
        for (int s = 0; s < g_trackDataTables[5]; s++) {
            CRoadSeg *seg = &g_roadSegs[s];
            for (int i = 0; i < seg->m_track->m_count; i++) {
                const CAILaneLink *e = (const CAILaneLink *)seg->m_track->m_points + i;
                const CVec4 *pts = (const CVec4 *)g_trackDataTables[4];
                float quarter = 0.25f;
                CVec4 sum = Vec4Add(Vec4Add(Vec4Add(pts[e[0].m_a], pts[e[0].m_b]), pts[e[1].m_a]), pts[e[1].m_b]);
                CVec4 diff;
                diff.v = _mm_sub_ps(_mm_mul_ps(sum.v, _mm_load1_ps(&quarter)), ((const CVec4 *)ctx)->v);
                float distSq = diff.Dot(diff);
                if (distSq < best) {
                    best = distSq;
                    *out = (CRoadSegView *)seg;
                    *idx = (unsigned short)i;
                    *flag = 0;
                }
            }
        }
    }
}

// RoadAdvanceNode's body (0x174F70), expanded in line by WalkDrivableLanesToFindPosition's forward step.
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

// FUNCTION: 0x001756e0 ?WalkDrivableLanesToFindPosition@@YIPAUCRoadSeg@@HPAU1@PAGPAUCWorldPos@@@Z
// As WalkLanesToFindPosition (0x175570), but it never changes to a lane that is blocked: starts at node *idx of `start`, goes towards the node
// nearest the position ctx (at most 0x80 steps, never reversing), writes the node to *idx and returns the lane reached.
// OutsideFlags must be called with `node`, not `cur`.
CRoadSeg * __fastcall WalkDrivableLanesToFindPosition(int unused, CRoadSeg *start, unsigned short *idx, CWorldPos *ctx)
{
    CRoadSeg *seg = start;
    unsigned short node = *idx;
    int from = OUTSIDE_NO_STEP;
    int count = 0;
    unsigned short cur = node;
    unsigned flags = seg->OutsideFlags(node, ctx);
    while (flags) {
        if (++count == 0x80)
            break;
        if (flags & OUTSIDE_AHEAD) {
            if (from == OUTSIDE_BEHIND)
                break;
            CRoadSeg *s = RoadAdvanceNodeInl(1, &cur, seg);
            if (!s)
                break;
            node = cur;
            seg = s;
            from = OUTSIDE_AHEAD;
        } else if (flags & OUTSIDE_BEHIND) {
            if (from == OUTSIDE_AHEAD)
                break;
            CRoadSeg *s = RoadAdvanceNode(&cur, -1, seg);
            if (!s)
                break;
            node = cur;
            seg = s;
            from = OUTSIDE_BEHIND;
        } else if (flags & OUTSIDE_SIDE0) {
            if (from == OUTSIDE_SIDE1)
                break;
            CRoadSeg *s = seg->StepLink(0, &cur);
            if (!s)
                break;
            node = cur;
            seg = s;
            from = OUTSIDE_SIDE0;
        } else if (flags & OUTSIDE_SIDE1) {
            if (from == OUTSIDE_SIDE0)
                break;
            CRoadSeg *s = seg->StepLink(1, &cur);
            if (!s)
                break;
            node = cur;
            seg = s;
            from = OUTSIDE_SIDE1;
        }
        flags = seg->OutsideFlags(node, ctx);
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
        if ((t->m_nodes[from].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED)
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
// Whether a car could change from lane `seg` to lane `target` at each of the `count` nodes from `node` on: going sideways on
// side 0, or else on side 1, `target` is reached without crossing a blocked lane. False where an open track ends.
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

// The planner of a spline block's driver.
#define PLANNER_OF(block) (&((CAISplineBlock *)(block))->m_racer->progress.Planner())

// FUNCTION: 0x00178b80
// Has no effect for its only caller, which passes the same vector as `at` and `out`. If the point `at` lies beside the lane at
// `node`, it goes from lane to lane on that side as long as the driver may use them, but does nothing with the result; else
// it copies *at to *out. `spline` is the CAISplineBlock.
void __stdcall AILaneAfter(CVec4 *at, CAILaneView *v, unsigned short node, int spline, CVec4 *out)
{
    CRoadSeg *seg = (CRoadSeg *)v;
    unsigned f = seg->OutsideFlags(node, (CWorldPos *)at);
    int side;
    if (f & OUTSIDE_SIDE0) {
        side = 0;
    } else if (f & OUTSIDE_SIDE1) {
        side = 1;
    } else {
        *out = *at;
        return;
    }
    CRoadNode *nd = &seg->m_track->m_nodes[node];
    unsigned char id = nd->m_seg[side];
    unsigned short n = nd->m_next[side];
    CONV_EXPOSE(n);                     // keeps n on the stack, as in the game
    unsigned use;
    if (!SegNodeClear(id, n))
        use = LANEUSE_FORBIDDEN;
    else
        use = RoadLaneState(PLANNER_OF(spline), &g_roadSegs[id], n);
    while (!(use & LANEUSE_FORBIDDEN)) {
        unsigned char ahead = nd->m_seg[side];      // must be read once, in front of the test
        if (use & LANEUSE_AVOID)
            nd = &g_roadSegs[ahead].m_track->m_nodes[n];
        else
            nd = &g_roadSegs[ahead].m_track->m_nodes[nd->m_next[side]];
        id = nd->m_seg[side];
        n = nd->m_next[side];
        if (!SegNodeClearInline(id, n))
            use = LANEUSE_FORBIDDEN;
        else
            use = RoadLaneState(PLANNER_OF(spline), &g_roadSegs[id], n);
    }
}

// FUNCTION: 0x001788a0
// *out = the direction to steer in, a unit vector; returns how many seconds away the point it leads to is (at 1 m/s or less,
// how many metres). In a powerslide on the way out of a corner it is the direction of the road at the corner's end, and the time
// is kept between 0.1 and 0.5. Otherwise it is mostly the spline's direction, drawn a little towards the spline's point.
// `out->v = ..` and the two steps at the end must stay as they are.
float CAISplineBlock::Direction(CVec4 *out)
{
    if (m_racer->progress.Planner().m_cornerKind == CORNER_REAL && m_racer->progress.Planner().m_cornerStage == CORNERSTAGE_END) {
        int slide = m_racer->progress.car->m_powerslide;
        if ((slide == POWERSLIDE_RIGHT || slide == POWERSLIDE_LEFT) && m_racer->progress.Planner().m_edgeSegs[2] != -1) {
            out->v = m_racer->progress.Planner().m_exitDir.v;
            CVec4 d = Vec4Sub(m_racer->progress.Planner().m_cornerExit, m_racer->Position());
            float speed = m_racer->progress.car->m_speed;
            float len;
            if (speed > 1.0f)
                len = out->Dot(d) / speed;
            else
                len = out->Dot(d);
            return ClampF(len, 0.1f, 0.5f);
        }
    }
    CVec4 b;
    if (m_diverted) {
        b.v = m_divertedPoint.v;
        out->v = m_divertedDir.v;
    } else {
        b.v = m_point.v;
        out->v = m_direction.v;
    }
    CVec4 d = Vec4Sub(b, m_racer->Position());
    float speed = m_racer->progress.car->m_speed;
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

// FUNCTION: 0x001792f0 ?AISplineEval@@YGXPAUCAISplineBlock@@PBHPAUCAILaneView@@PBMPAUCVec4@@444@Z
// Evaluates the spline (a cubic B-spline, which passes near its points, not through them) of the six nodes `nodes`, each point
// lying lanes[i] of the way across the lane, at the car's share of the way from its node to the next. Out, each only if wanted: the
// direction where the car is, one node further on and two nodes further on, and the point one node further on.
// At the last three nodes of an open track the directions ahead would be copied from the one before; that never happens, because
// GetSplineIndices keeps nodes[1] at least five from the end.
void __stdcall AISplineEval(CAISplineBlock *s, const int *nodes, CAILaneView *seg, const float *lanes,
                            CVec4 *dirHere, CVec4 *dirNext, CVec4 *dirAfter, CVec4 *pointNext)
{
    CONV_STACK(seg);
    // The six control points.
    CVec4 *pts = s->m_second ? s->m_pts2 : s->m_pts;
    for (int i = 0; i < 6; i++)
        AILaneLerp((int)s, seg, (unsigned short)nodes[i], &pts[i], lanes[i]);
    // The powers of the car's share of the way, which both the point and the directions are made of.
    CVec4 powers;               // t^3, t^2, t
    // ONLY-MATCHING: the vector, the `* one` and the conditions with two equal arms make the compiler choose the same registers.
    float one = 1.0f;
    powers.z = ClampF(s->m_racer->progress.Planner().m_carAlong, 0.0f, 1.0f) * one;
    powers.y = (int)pointNext > 0 ? powers.GetZ() * powers.GetZ() : powers.GetZ() * powers.GetZ();
    powers.x = (int)pointNext > 0 ? powers.GetY() * powers.GetZ() : powers.GetY() * powers.GetZ();
    float along = powers.z, alongSq = powers.y, alongCubed = powers.x;
    if (pointNext) {
        CVec4 weights = Vec4Add(Vec4Add(Vec4Add(g_splineBasis[0] * alongCubed, g_splineBasis[1] * alongSq),
                                        g_splineBasis[2] * along), g_splineBasis[3] * 1.0f);
        CVec4 sum = Vec4Add(Vec4Add(Vec4Add(pts[1] * weights.x, pts[2] * weights.y), pts[3] * weights.z), pts[4] * weights.w);
        pointNext->v = sum.v;
    }
    // The directions: the same four weights, laid over the control points one node further on each time.
    CVec4 slope = Vec4Add(Vec4Add(Vec4Add(g_splineBasis[4] * alongCubed, g_splineBasis[5] * alongSq),
                                  g_splineBasis[6] * along), g_splineBasis[7] * 1.0f);
    float slopeX = slope.x, slopeY = slope.y, slopeZ = slope.z;
    if (dirHere) {
        CVec4 sum = Vec4Add(Vec4Add(Vec4Add(pts[0] * slopeX, pts[1] * slopeY), pts[2] * slopeZ), pts[3] * slope.w);
        dirHere->v = sum.v;
    }
    if (dirNext) {
        CVec4 sum = Vec4Add(Vec4Add(Vec4Add(pts[1] * slopeX, pts[2] * slopeY), pts[3] * slopeZ), pts[4] * slope.w);
        dirNext->v = sum.v;
    }
    if (dirAfter) {
        CVec4 sum = Vec4Add(Vec4Add(Vec4Add(pts[2] * slopeX, pts[3] * slopeY), pts[4] * slopeZ), pts[5] * slope.w);
        dirAfter->v = sum.v;
    }
    // The end of an open track.
    CRoadTrack *track = ((CRoadSeg *)seg)->m_track;
    if (!track->m_loops) {
        int count = track->m_count;
        int node = nodes[1];
        if (node == count - 3) {
            if (dirAfter) {
                if (dirNext) {
                    dirAfter->v = dirNext->v;
                    return;
                }
                if (dirHere)
                    dirAfter->v = dirHere->v;
            }
        } else if (node == count - 2 || node == count - 1) {
            if (dirAfter && dirHere)
                dirAfter->v = dirHere->v;
            if (dirNext && dirHere)
                dirNext->v = dirHere->v;
        }
    }
}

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
    return g_roadSegs[slot].GetLaneUseFlags(from, a, to);
none:
    return LANEUSE_FORBIDDEN;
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
// The point for the start or the end of a corner, near the edge `side` of the road (ERoadEdge). Goes from `node` lane by
// lane to that side while the driver may use the next 8 nodes, and reports the lane and node reached. It looks one lane ahead, so
// it stops one short of the outermost lane that may be used (probably the original's mistake). The point itself is
// the edge of the planner's own lane, moved inwards by up to the car's width: the wider the corner, the further.
void CAIPlanner::CalculateNearEdgePosition(unsigned short node, int side, CVec4 *out, unsigned char *outSeg, unsigned short *outNode)
{
    CONV_STACK_THIS();
    int lane = 1;
    // m_seg, the point pairs and the point table must be read again at each use, without locals.
    unsigned startPt;
    if (side == ROADEDGE_SIDE0) {
        startPt = ((const CAILaneLink *)m_seg->m_track->m_points)[node].m_a;
        lane = 0;
    } else {
        startPt = ((const CAILaneLink *)m_seg->m_track->m_points)[node].m_b;
    }
    // Walk sideways as far as the driver may go.
    unsigned short rnode = node;
    // MATCH_VOLATILE: the only form found (ONLY-MATCHING); the game reads m_seg once more here
    CRoadSeg *rseg = *(CRoadSeg *MATCH_VOLATILE *)&m_seg;
    unsigned char rid = rseg->m_id;
    unsigned short first = rseg->m_track->m_nodes[node].m_next[lane];
    int flags = RoadLaneCheck(this, rseg->m_track->m_nodes[node].m_seg[lane], first, first + 8);
    while (!(flags & LANEUSE_FORBIDDEN)) {
        CRoadTrack *track = rseg->m_track;
        unsigned char nid = track->m_nodes[rnode].m_seg[lane];
        unsigned short nextNode = track->m_nodes[rnode].m_next[lane];
        CRoadSeg *nseg = &g_roadSegs[nid];
        unsigned short beyond = nseg->m_track->m_nodes[nextNode].m_next[lane];
        flags = NearLaneCheck(nseg->m_track->m_nodes[nextNode].m_seg[lane], this, beyond, beyond + 8);
        if (flags & LANEUSE_FORBIDDEN)
            break;
        rid = nid;
        rnode = nextNode;
        rseg = nseg;
    }
    *outSeg = rid;
    *outNode = rnode;
    // The way inwards from that edge; a node where the lane has no width takes its neighbour's.
#define EDGES ((const CAILaneLink *)rseg->m_track->m_points)
    short ptB = EDGES[rnode].m_b;
    short ptA = EDGES[rnode].m_a;
    if (ptB == ptA) {
        if (rnode > 0)
            rnode--;
        else
            rnode++;
        ptB = EDGES[rnode].m_b;
        ptA = EDGES[rnode].m_a;
    }
#undef EDGES
    float share = ClampF(m_cornerRadius / g_aiTuning.m_cornerRadiusGiveMaxOffsetPos, 0.0f, 1.0f);
#define ROAD_POINTS ((const CVec4 *)g_trackDataTables[4])
    CVec4 inwards;
    if (side == ROADEDGE_SIDE0)
        inwards.v = _mm_sub_ps(ROAD_POINTS[ptB].v, ROAD_POINTS[ptA].v);
    else
        inwards.v = _mm_sub_ps(ROAD_POINTS[ptA].v, ROAD_POINTS[ptB].v);
    CVec4 offset;
    if (IsNearZero(inwards)) {
        offset.v = _mm_setzero_ps();
    } else {
        NormaliseOutOfLine(inwards);
        float metres = m_driver->progress.carWidth * share;
        offset.v = _mm_mul_ps(inwards.v, _mm_load1_ps(&metres));
    }
    out->v = _mm_add_ps(offset.v, ROAD_POINTS[startPt].v);
#undef ROAD_POINTS
}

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
// Lays the spline through the six nodes round the car, all as far across the lane as the target point is, and takes from it the
// directions at the car and two nodes ahead, the vectors across them to the left (m_firstLeft and m_lastLeft)
// and the point one node ahead.
// In a corner with a wide apex, while heading for the apex or the end, it lays a second spline that crosses the lane evenly from
// the point of the stage before (start or apex) to the target point. Then m_diverted is set and m_divertedDir and
// m_divertedPoint are the way to follow; otherwise m_direction and m_point are, copied from the first spline.
void CAISplineBlock::CalculateSplineVectors()
{
    int idx[6];
    float lanes[6];
    CRoadTrack *track = m_racer->progress.Planner().m_seg->m_track;
    if (!track->GetSplineIndices(m_racer->progress.Planner().m_node, idx))
        return;
    CVec4 *lastDir = &m_lastDir;
    CVec4 *firstDir = &m_firstDir;
    CVec4 *firstLeft = &m_firstLeft;
    CVec4 *lastLeft = &m_lastLeft;
    CVec4 *splinePoint = &m_splinePoint;
    CVec4 *direction = &m_direction;
    CVec4 *point = &m_point;
    CVec4 *divertedDir = &m_divertedDir;
    float lane = m_racer->progress.Planner().m_targetAcross;
    m_second = false;
    lanes[0] = lane; lanes[1] = lane; lanes[2] = lane; lanes[3] = lane; lanes[4] = lane; lanes[5] = lane;
    AISplineEval(this, idx, (CAILaneView *)m_racer->progress.Planner().m_seg, lanes, firstDir, 0, lastDir, splinePoint);
    NormaliseInline(firstDir);
    NormaliseInline(lastDir);
    _mm_store_ps((float *)firstLeft, Vec4Cross(g_vecUp, *firstDir).v);
    NormaliseInline(firstLeft);
    {
        // Through a copy: lastDir must be read before g_vecUp here.
        CVec4 last;
        last.v = lastDir->v;
        _mm_store_ps((float *)lastLeft, Vec4Cross(g_vecUp, last).v);
    }
    NormaliseInline(lastLeft);
    // The second spline, for a corner with a wide apex.
    CRacer *racer = m_racer;
    if (racer->progress.Planner().m_cornerKind == CORNER_REAL && racer->progress.Planner().m_wideApex) {
        if (racer->progress.Planner().m_cornerStage == CORNERSTAGE_APEX) {
            CRoadSeg *seg = racer->progress.Planner().m_seg;
            unsigned short fromNode = racer->progress.Planner().m_cornerStartNode;
            float from = (float)fromNode;
            float span = RoadSpanBetween(seg, (float)(unsigned short)racer->progress.Planner().m_cornerApexNode, from);
            float fromAcross = seg->Distance(fromNode, &racer->progress.Planner().m_cornerStart, 0.0f);
            float inv = 1.0f / span;
            for (int i = 0; i < 6; i++) {
                float share = RoadSpanBetween(seg, (float)idx[i], from) * inv;      // 0 at the start, 1 at the apex
                lanes[i] = (1.0f - share) * fromAcross + m_racer->progress.Planner().m_targetAcross * share;
            }
            m_second = true;
            AISplineEval(this, idx, (CAILaneView *)m_racer->progress.Planner().m_seg, lanes, 0, 0, divertedDir, &m_divertedPoint);
            divertedDir->Normalise();
            m_diverted = true;
        } else if (racer->progress.Planner().m_cornerStage == CORNERSTAGE_END) {    // the same from the apex to the end
            CRoadSeg *seg = racer->progress.Planner().m_seg;
            unsigned short fromNode = racer->progress.Planner().m_cornerApexNode;
            float from = (float)fromNode;
            int endNode = (unsigned short)racer->progress.Planner().m_cornerEndNode;
            float span = RoadSpanBetween(seg, (float)endNode, from);
            float fromAcross = seg->Distance(fromNode, &racer->progress.Planner().m_cornerApex, 0.0f);
            float inv = 1.0f / span;
            for (int i = 0; i < 6; i++) {
                float share = RoadSpanBetween(seg, (float)idx[i], from) * inv;
                lanes[i] = (1.0f - share) * fromAcross + m_racer->progress.Planner().m_targetAcross * share;
            }
            m_second = true;
            AISplineEval(this, idx, (CAILaneView *)m_racer->progress.Planner().m_seg, lanes, 0, 0, divertedDir, &m_divertedPoint);
            divertedDir->Normalise();
            m_diverted = true;
        } else {
            m_diverted = false;
        }
    } else {
        m_diverted = false;
    }
    if (!m_diverted) {
        point->v = splinePoint->v;
        direction->v = splinePoint[-4].v;       // this is *lastDir; writing it so gives other registers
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

// The node `count` nodes on from `node` (back, if negative) on the segment's track: wrapped on a loop, else held at the ends.
static __forceinline unsigned short StepNode(CRoadSeg *seg, unsigned short node, short count)
{
    if (count == 0)
        return node;
    int n = node + count;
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
    return g_roadSegs[slot].GetLaneUseFlags(from, a, to);
none:
    return LANEUSE_FORBIDDEN;
}

// FUNCTION: 0x00177B90 ?CalculateEdgePosition@CAIPlanner@@QAEXGGHPAUCVec4@@PAEPAG@Z
// The point for the apex of a corner, near the edge `side` of the road (ERoadEdge).
// 1. If the driver must not use the planner's lane at the apex: the first lane it may use, on that side, else on the other.
// 2. From there outwards, lane by lane, to the last lane the driver may use and can change to all the way from the start to the
//    apex (at most 20 nodes, RoadLinkReaches). Lanes to be avoided are passed over.
// 3. The point is that lane's edge moved inwards by the car's width (by nothing if the walk ended on a lane to be avoided), by
//    the width again if m_wideApex is set, and by a tuned distance if the corner is taken drifting.
// *outSeg and *outNode get the lane and node chosen (0xFF / 0xFFFF for the planner's own).
void CAIPlanner::CalculateEdgePosition(unsigned short apexNode, unsigned short startNode, int side, CVec4 *out,
                                       unsigned char *outSeg, unsigned short *outNode)
{
    *outSeg = 0xFF;
    *outNode = 0xFFFF;
    unsigned short cur = apexNode;
    CRoadSeg *curSeg = m_seg;
    unsigned lane, other;
    if (side == ROADEDGE_SIDE0) {
        lane = 0;
        other = 1;
    } else {
        lane = 1;
        other = 0;
    }
    // MATCH_VOLATILE: the game reads m_seg again here, as 0x1778C0 does
    unsigned cnt = Min(StepNode(*(CRoadSeg *MATCH_VOLATILE *)&m_seg, apexNode, (short)-(short)startNode), 0x14);
    CRoadSeg *edgeSeg = curSeg;
    if (curSeg->GetLaneUseFlags(apexNode, this, apexNode + 8) & LANEUSE_FORBIDDEN) {
        // step 1: the first free lane on side `lane`, else, from the planner's lane again, on the other side
        if (curSeg->GetLaneUseFlags(apexNode, this, apexNode + 8) != 0) {
            unsigned nextNode;
            do {
                unsigned char ns = curSeg->m_track->m_nodes[cur].m_seg[lane];
                nextNode = curSeg->m_track->m_nodes[cur].m_next[lane];
                if (!SegNodeClearInline(ns, nextNode))
                    break;
                cur = nextNode;
                curSeg = &g_roadSegs[ns];
                *outSeg = ns;
                *outNode = nextNode;
            } while (curSeg->GetLaneUseFlags(nextNode, this, nextNode + 8) != 0);
        }
        edgeSeg = curSeg;
        if (curSeg->GetLaneUseFlags(cur, this, cur + 8) != 0) {
            curSeg = m_seg;
            cur = apexNode;
            unsigned nextNode;
            do {
                unsigned char ns = curSeg->m_track->m_nodes[cur].m_seg[other];
                nextNode = curSeg->m_track->m_nodes[cur].m_next[other];
                if (!SegNodeClearInline(ns, nextNode))
                    break;
                cur = nextNode;
                curSeg = &g_roadSegs[ns];
                *outSeg = ns;
                *outNode = nextNode;
            } while (curSeg->GetLaneUseFlags(nextNode, this, nextNode + 8) != 0);
            edgeSeg = curSeg;
        }
    }
    // step 2: outwards on side `lane`; walkSeg is the lane reached, curSeg the one chosen
    float dist;
    {
        curSeg = edgeSeg;
        CRoadSeg *walkSeg = curSeg;
        unsigned short node = cur;
        unsigned first = walkSeg->m_track->m_nodes[node].m_next[lane];
        int use = RoadLaneCheck(this, walkSeg->m_track->m_nodes[node].m_seg[lane], first, (unsigned short)(first + 8));
        while (!(use & LANEUSE_FORBIDDEN)) {
            unsigned char ns = walkSeg->m_track->m_nodes[node].m_seg[lane];
            if (use & LANEUSE_AVOID) {
                node = walkSeg->m_track->m_nodes[node].m_next[lane];
                walkSeg = &g_roadSegs[ns];
            } else {
                if (!RoadLinkReaches(m_seg, &g_roadSegs[ns], startNode, (unsigned short)cnt))
                    break;
                cur = walkSeg->m_track->m_nodes[node].m_next[lane];
                *outSeg = ns;
                *outNode = cur;
                node = walkSeg->m_track->m_nodes[node].m_next[lane];
                curSeg = &g_roadSegs[ns];
                walkSeg = &g_roadSegs[ns];
            }
            use = EdgeLaneCheck(this, walkSeg->m_track->m_nodes[node].m_seg[lane], walkSeg->m_track->m_nodes[node].m_next[lane],
                              walkSeg->m_track->m_nodes[node].m_next[lane] + 8);
        }
        if (walkSeg == curSeg)
            dist = m_driver->progress.carWidth;
        else
            dist = 0.0f;
    }
    // step 3
    if (m_wideApex)
        dist = m_driver->progress.carWidth + dist;
    if (m_takeDrifting)
        dist = g_aiTuning.m_farAwayFromTrueApexMove + dist;
#define PP ((const CAILaneLink *)curSeg->m_track->m_points)
    if (PP[cur].m_b == PP[cur].m_a) {
        if (cur > 0)
            cur--;
        else
            cur++;
    }
#define P ((const CVec4 *)g_trackDataTables[4])
    if (side == ROADEDGE_SIDE0)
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
