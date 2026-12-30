// Where a position lies on the road network: along and beside the lane quads, the nearest one, their width, their side
// vectors and whether the nodes ahead are drivable. Names are ours.
#define OWN_g_trackDataTables
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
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
#include "audio/sound3d.h"
#include <math.h>

// The same object as CRoadSeg and CRoadSegView, a road segment. Here only its table of edge points is read (CAILaneLink, two
// point numbers for each node).
struct CRoadSegNodes
{
    char             pad00[4];
    CRoadTrackNodes       *m_index;           // +0x04
};

// 2D cross product on the road plane (x, z of the CVec4 points).
static __forceinline float RoadCross(const CVec2 &a, const CVec2 &b)
{
    return a.y * b.x - b.y * a.x;
}

// `s` plus the cross product of a and b, added term by term.
static __forceinline float RoadCrossAdd(float s, const CVec2 &a, const CVec2 &b)
{
    return s - b.y * a.x + a.y * b.x;
}

// CRoadTrack::ClearAhead (0x173C60) as AILaneTotalWidth expands it in place.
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
static __forceinline bool SegNodeClearInline(unsigned char slot, unsigned short node)
{
    if (slot == 0xFF)
        return false;
    return ClearAheadInline(g_roadSegs[slot].m_track, node, 1);
}

// Dot(*a - b, n) over xyz into float `r`; a macro because inline_depth(0) (below) stops CVec4::Dot and Vec4Sub from
// being expanded.
#define SIDE_DOT(r, a, b, n)     {         __m128 sq_ = _mm_mul_ps(_mm_sub_ps((a)->v, (b).v), (n).v);         __m128 yzwx_ = _mm_shuffle_ps(sq_, sq_, 0x39);         __m128 sum_ = _mm_add_ss(sq_, yzwx_);         __m128 zwxy_ = _mm_shuffle_ps(yzwx_, yzwx_, 0x39);         sum_ = _mm_add_ss(sum_, zwxy_);         _mm_store_ss(&(r), sum_);     }
#include "core/startvalue.h"
bool AILaneForward(CAILaneView *v, unsigned short i, CVec4 *out);
bool AILaneBackward(unsigned short i, CAILaneView *v, CVec4 *out);

// FUNCTION: 0x00173790 ?GetFwdFrac@CRoadSegView@@QAEMGPAUCWorldPos@@@Z
// How far along the road `ctx` is between node `idx` and the next, 0..1. The road between the two has four corners, its left and right edge at
// this node and at the next. The result is the t of the point leftHere + s*u + t*v + s*t*g (u = rightHere - leftHere, v = leftNext -
// leftHere, g = leftHere - rightHere - leftNext + rightNext), found with a quadratic equation. Where the road narrows to a point at a
// node it is a triangle, and a ratio of cross products does. Where it widens from a point (at this node) the result runs the wrong way,
// 1 at the first node and 0 at the second: probably a mistake of the original.
// All arms must use the same four locals a, b, c, d (their meaning differs per arm) and RoadCrossAdd for the sum.
float CRoadSegView::GetFwdFrac(unsigned short idx, CWorldPos *ctx)
{
    const CAILaneLink *links = (const CAILaneLink *)((CRoadSegNodes *)this)->m_index->m_idx + idx;
    const CVec4 *pts = (const CVec4 *)g_trackDataTables[4];
    unsigned short ptLeftHere = links[0].m_a, ptRightHere = links[0].m_b, ptLeftNext = links[1].m_a, ptRightNext = links[1].m_b;
    CVec2 leftHere, rightHere, leftNext, rightNext, pos;
    leftHere.x = pts[ptLeftHere].x; leftHere.y = pts[ptLeftHere].z;
    rightHere.x = pts[ptRightHere].x; rightHere.y = pts[ptRightHere].z;
    leftNext.x = pts[ptLeftNext].x; leftNext.y = pts[ptLeftNext].z;
    rightNext.x = pts[ptRightNext].x; rightNext.y = pts[ptRightNext].z;
    pos.x = ((const CVec4 *)ctx)->x; pos.y = ((const CVec4 *)ctx)->z;
    CVec2 a, b, c, d;
    if (ptLeftNext == ptRightNext) {
        a = pos - leftHere;             // p
        b = rightHere - leftHere;       // the long edge
        c = leftNext - leftHere;        // the side
        return RoadCross(a, b) / RoadCross(c, b);
    } else if (ptLeftHere == ptRightHere) {
        a = pos - leftNext;
        b = rightNext - leftNext;
        c = leftHere - leftNext;
        return RoadCross(a, b) / RoadCross(c, b);
    } else {
        a = leftHere - rightHere - leftNext + rightNext;    // g
        b = pos - leftHere;             // p
        c = rightHere - leftHere;       // u
        d = leftNext - leftHere;        // v
        float coefA = RoadCross(a, d);
        float coefB = RoadCrossAdd(RoadCross(b, a), c, d);
        float coefC = RoadCross(b, c);
        float disc = coefB * coefB - coefC * coefA * 4.0f;
        float root = Sqrt(disc);
        if (Abs(coefA) < kHundredth)
            return 0.0f - coefC / coefB;
        return (root - coefB) / (coefA * 2.0f);
    }
}

// FUNCTION: 0x00173ae0 ?GetFwdFracByMiddle@CRoadSegView@@QAEMGPAUCWorldPos@@@Z
// As GetFwdFrac, but simpler: the distance of `ctx` from the middle of the road at the first node, divided by the distance between the
// middles at the two nodes, held to 0..1 (0 when they coincide).
float CRoadSegView::GetFwdFracByMiddle(unsigned short idx, CWorldPos *ctx)
{
    const CAILaneLink *e = (const CAILaneLink *)((CRoadSegNodes *)this)->m_index->m_idx + idx;
    const CVec4 *pts = (const CVec4 *)g_trackDataTables[4];
    CVec4 nextMiddle = Vec4Add(pts[e[1].m_b], pts[e[1].m_a]) * 0.5f;
    CVec4 middleHere = Vec4Add(pts[e[0].m_b], pts[e[0].m_a]) * 0.5f;
    CVec4 d;
    d.v = _mm_sub_ps(nextMiddle.v, middleHere.v);
    float len = d.Length();
    if (IsNearZero(len))
        return 0.0f;
    CVec4 off;
    off.v = _mm_sub_ps(((const CVec4 *)ctx)->v, middleHere.v);
    float t = off.Length() / len;
    return ClampF(t, 0.0f, 1.0f);
}

// FUNCTION: 0x00173c40
// Whether the `count` nodes from `start` on segment `slot` can be driven on (0xFF = no segment: false).
bool RoadRangeClear(unsigned char slot, unsigned short count, unsigned short start)
{
    CONV_STACK(start);
    if (slot == 0xFF)
        return false;
    return g_roadSegs[slot].m_track->ClearAhead(start, count);
}

// FUNCTION: 0x00173c60
// True if none of the `count` nodes from `from` is blocked (NODEKIND_BLOCKED). A track that does not loop is clear past its end.
bool CRoadTrack::ClearAhead(unsigned short from, unsigned short count)
{
    while (count != 0) {
        count--;
        if ((m_nodes[from].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED)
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

// FUNCTION: 0x00173cb0
// Walks every segment (g_trackDataTables[5] of them) that does not start on a blocked node, and every node of
// its track: the middle of the lane between it and the next node (the mean of the four corner points) is compared
// with `pos` by squared distance. The best segment/node are written to the outputs (*outFlag = 0 with them).
// `side` is never read (0x176290 passes the planner's +0x290 for it).
void FindClosestDriveableAILaneSegment(CRoadSeg **outSeg, unsigned short *outNode, unsigned char *outFlag, const CVec4 *pos,
                                       signed char side)
{
    *outSeg = 0;
    *outNode = 0xFFFF;
    const float *c = (const float *)pos;
    if (g_trackDataTables[5] != 0 && (c[0] != 0.0f || c[1] != 0.0f || c[2] != 0.0f)) {
        float best = 3.402823466e+38f;
        for (int s = 0; s < g_trackDataTables[5]; s++) {
            CRoadSeg *seg = &g_roadSegs[s];
            if ((seg->m_track->m_nodes[0].m_flags & NODEKIND_MASK) == NODEKIND_BLOCKED)
                continue;
            for (int i = 0; i < seg->m_track->m_count; i++) {
                const CAILaneLink *e = (const CAILaneLink *)seg->m_track->m_points + i;
                const CVec4 *pts = (const CVec4 *)g_trackDataTables[4];
                float quarter = 0.25f;
                CVec4 sum = Vec4Add(Vec4Add(Vec4Add(pts[e[0].m_a], pts[e[0].m_b]), pts[e[1].m_a]), pts[e[1].m_b]);
                CVec4 d;
                d.v = _mm_sub_ps(_mm_mul_ps(sum.v, _mm_load1_ps(&quarter)), pos->v);
                float dist = d.Dot(d);
                if (best > dist) {
                    *outSeg = seg;
                    *outNode = (unsigned short)i;
                    *outFlag = 0;
                    best = dist;
                }
            }
        }
    }
}

#pragma inline_depth(0)             // the game calls CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x00173e40
// Which of the four edges of the lane's stretch from `node` to the next the position `pos` is on the outer side of
// (further out than `thr` metres; a negative one also counts a strip inside the edge), as EOutside flags. Caller 0x170b30.
unsigned CAILaneView::SideFlags(CVec4 *pos, unsigned short node, float thr)
{
    CONV_STACK(node);
    const CAILaneLink *l = m_track->m_points + node;
    unsigned flags = 0;
    unsigned short b0 = l[0].m_b;
    unsigned short a1 = l[1].m_a;
    CVec4 outwards;
    if (AILaneForward(this, (unsigned short)(node + 1), &outwards)) {
        outwards.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_trackDataTables[4])[a1], outwards)
        if (d > thr)
            flags = OUTSIDE_AHEAD;
    }
    if (OutwardLeft(node, &outwards)) {
        outwards.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_trackDataTables[4])[a1], outwards)
        if (d > thr)
            flags |= OUTSIDE_SIDE0;
    }
    if (OutwardRight(node, &outwards)) {
        outwards.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_trackDataTables[4])[b0], outwards)
        if (d > thr)
            flags |= OUTSIDE_SIDE1;
    }
    if (AILaneBackward(node, this, &outwards)) {
        outwards.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_trackDataTables[4])[b0], outwards)
        if (d > thr)
            flags |= OUTSIDE_BEHIND;
    }
    return flags;
}
#pragma inline_depth()

// FUNCTION: 0x00174050
// Classifies the node `node` of the segment against the position `ctx` (a CVec4): returns EOutside flags, which say
// where to go on looking: forwards or backwards along the nodes, or into the lane on side 0 / 1. Each bit is the
// outer side of an edge of the stretch (its flat outward vector against the offset from its start point).
unsigned CRoadSeg::OutsideFlags(unsigned short node, CWorldPos *ctx)
{
    // The point table holds one index pair per node: this node's (left0, right0) and the next node's (left1, right1).
    unsigned flags = 0;
    const unsigned short *indices = (const unsigned short *)m_track->m_points + 2 * node;
    CVec4 backEdge;
    CVec4 rightEdgeNormal;
    CVec4 leftEdgeNormal;
    CVec4 offset;
    unsigned short left0 = indices[0], left1 = indices[2], right0 = indices[1], right1 = indices[3];
#define POS (*(const CVec4 *)ctx)
#define PT(i) (((const CVec4 *)g_trackDataTables[4])[i])
    if (left1 != right1) {
        leftEdgeNormal = -Vec4Cross(Vec4Sub(PT(right1), PT(left1)), g_vecUp);
        offset = Vec4Sub(POS, PT(left1));
        if (offset.Dot(leftEdgeNormal) > 0.0f) {
            flags = OUTSIDE_AHEAD;
        }
    }
    {
        leftEdgeNormal = -Vec4Cross(Vec4Sub(PT(left1), PT(left0)), g_vecUp);
        if (Vec4Sub(POS, PT(left0)).Dot(leftEdgeNormal) > 0.0f) {
            flags = OUTSIDE_SIDE0 | flags;
        }
    }
    {
        rightEdgeNormal = Vec4Cross(Vec4Sub(PT(right1), PT(right0)), g_vecUp);
        offset = Vec4Sub(POS, PT(right0));
        if (offset.Dot(rightEdgeNormal) > 0.0f) {
            flags |= OUTSIDE_SIDE1;
        }
    }
    if (right0 != left0) {
        backEdge = Vec4Sub(PT(right0), PT(left0));
        if (Vec4Sub(POS, PT(left0)).Dot(Vec4Cross(backEdge, g_vecUp)) > 0.0f) {
            flags |= OUTSIDE_BEHIND;
        }
    }
    return flags;
}

// FUNCTION: 0x001742f0
// The width of the drivable road at a node (every caller passes the same node as `from` and `to`), height ignored: goes
// sideways on both sides lane by lane while the lane is not blocked and measures between the two outermost edge points.
// Must stay: the track read through the segment at each use, and `id` before `node`.
float __stdcall AILaneTotalWidth(unsigned short from, CRoadSeg *lane, unsigned short to)
{
    CONV_STACK(to);
    CRoadSeg *s = lane;
    int n = to - from;
    unsigned short a = ((const CAILaneLink *)s->m_track->m_points)[from + n].m_a;
    unsigned short b = ((const CAILaneLink *)s->m_track->m_points)[from + n].m_b;
    unsigned char id = s->m_track->m_nodes[from].m_seg[0];
    unsigned short node = s->m_track->m_nodes[from].m_next[0];
    while (SegNodeClearInline(id, node)) {
        CRoadSeg *w = &g_roadSegs[id];
        a = ((const CAILaneLink *)w->m_track->m_points)[node + n].m_a;
        id = w->m_track->m_nodes[node].m_seg[0];
        node = w->m_track->m_nodes[node].m_next[0];
    }
    id = s->m_track->m_nodes[from].m_seg[1];
    node = s->m_track->m_nodes[from].m_next[1];
    while (SegNodeClearInline(id, node)) {
        CRoadSeg *w = &g_roadSegs[id];
        b = ((const CAILaneLink *)w->m_track->m_points)[node + n].m_b;
        id = w->m_track->m_nodes[node].m_seg[1];
        node = w->m_track->m_nodes[node].m_next[1];
    }
    const CVec4 *tbl = (const CVec4 *)g_trackDataTables[4];
    CVec4 d = Vec4Sub(tbl[a], tbl[b]);
    d.y = 0.0f;
    return d.Length();
}

// FUNCTION: 0x001744f0
// The way forwards at right angles to a lane link's cross edge: (left - right) x up. A link whose two points are the same uses the next
// one and returns false. Must stay: the links and the point table read again at each use, and the vector stored in each branch.
bool AILaneForward(CAILaneView *lane, unsigned short i, CVec4 *out)
{
    unsigned leftPoint = lane->m_track->m_points[i].m_a, rightPoint = lane->m_track->m_points[i].m_b;
    if (leftPoint == rightPoint) {
        __m128 across = _mm_sub_ps(((const CVec4 *)g_trackDataTables[4])[lane->m_track->m_points[i + 1].m_a].v,
                              ((const CVec4 *)g_trackDataTables[4])[lane->m_track->m_points[i + 1].m_b].v);
        __m128 acrossYzx = _mm_shuffle_ps(across, across, 0xC9);
        __m128 upZxy = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
        __m128 acrossZxy = _mm_shuffle_ps(acrossYzx, acrossYzx, 0xC9);
        __m128 upYzx = _mm_shuffle_ps(upZxy, upZxy, 0xD2);
        out->v = _mm_sub_ps(_mm_mul_ps(acrossYzx, upZxy), _mm_mul_ps(acrossZxy, upYzx));
        return false;
    }
    __m128 across = _mm_sub_ps(((const CVec4 *)g_trackDataTables[4])[leftPoint].v, ((const CVec4 *)g_trackDataTables[4])[rightPoint].v);
    __m128 acrossYzx = _mm_shuffle_ps(across, across, 0xC9);
    __m128 upZxy = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
    __m128 acrossZxy = _mm_shuffle_ps(acrossYzx, acrossYzx, 0xC9);
    __m128 upYzx = _mm_shuffle_ps(upZxy, upZxy, 0xD2);
    out->v = _mm_sub_ps(_mm_mul_ps(acrossYzx, upZxy), _mm_mul_ps(acrossZxy, upYzx));
    return true;
}

// FUNCTION: 0x00174580
// The opposite vector of AILaneForward: (right - left) x up, backwards.
bool AILaneBackward(unsigned short i, CAILaneView *lane, CVec4 *out)
{
    unsigned leftPoint = lane->m_track->m_points[i].m_a, rightPoint = lane->m_track->m_points[i].m_b;
    if (leftPoint == rightPoint) {
        __m128 across = _mm_sub_ps(((const CVec4 *)g_trackDataTables[4])[lane->m_track->m_points[i + 1].m_b].v,
                              ((const CVec4 *)g_trackDataTables[4])[lane->m_track->m_points[i + 1].m_a].v);
        __m128 acrossYzx = _mm_shuffle_ps(across, across, 0xC9);
        __m128 upZxy = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
        __m128 acrossZxy = _mm_shuffle_ps(acrossYzx, acrossYzx, 0xC9);
        __m128 upYzx = _mm_shuffle_ps(upZxy, upZxy, 0xD2);
        out->v = _mm_sub_ps(_mm_mul_ps(acrossYzx, upZxy), _mm_mul_ps(acrossZxy, upYzx));
        return false;
    }
    __m128 across = _mm_sub_ps(((const CVec4 *)g_trackDataTables[4])[rightPoint].v, ((const CVec4 *)g_trackDataTables[4])[leftPoint].v);
    __m128 acrossYzx = _mm_shuffle_ps(across, across, 0xC9);
    __m128 upZxy = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
    __m128 acrossZxy = _mm_shuffle_ps(acrossYzx, acrossYzx, 0xC9);
    __m128 upYzx = _mm_shuffle_ps(upZxy, upZxy, 0xD2);
    out->v = _mm_sub_ps(_mm_mul_ps(acrossYzx, upZxy), _mm_mul_ps(acrossZxy, upYzx));
    return true;
}

// FUNCTION: 0x00174610 ?OutwardLeft@CAILaneView@@
// The outward vector of the lane's edge on the side of the points m_a, from link i to i + 1.
bool CAILaneView::OutwardLeft(unsigned short i, CVec4 *out)
{
    unsigned idx = i;
    const CAILaneLink *l = m_track->m_points + idx;
    CVec4 d = Vec4Sub(((const CVec4 *)g_trackDataTables[4])[l[0].m_a], ((const CVec4 *)g_trackDataTables[4])[l[1].m_a]);
    CVec4 r = Vec4Cross(d, g_vecUp);
    *out = r;
    return true;
}

// FUNCTION: 0x00174680 ?OutwardRight@CAILaneView@@
// The same for the edge on the side of the points m_b.
bool CAILaneView::OutwardRight(unsigned short i, CVec4 *out)
{
    unsigned idx = i;
    const CAILaneLink *l = m_track->m_points + idx;
    CVec4 d = Vec4Sub(((const CVec4 *)g_trackDataTables[4])[l[1].m_b], ((const CVec4 *)g_trackDataTables[4])[l[0].m_b]);
    CVec4 r = Vec4Cross(d, g_vecUp);
    *out = r;
    return true;
}
