// Which side of the road is free ahead: scores of the key nodes and lane segments (0x173790-0x1746F0; names are ours).
// Part of ai_016.cpp until q22x (row 472 of config/xcu/row_functions.csv).
#define OWN_g_pickupState            // (b6x) config/inobject_keep.txt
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
#include "world/worldenv.h"
#include "camera/cameratuning.h"
#include "vehicle/netsnapshot.h"
#include "game/raceobj.h"
#include "core/vec2.h"
#include "core/assign.h"
#include "ai/aispline.h"
#include "ai/aicar.h"
#include "audio/sound3d.h"
#include <math.h>

// An entry of a track's point list: two indices into the road point table.
struct SRoadPtPair { unsigned short m_a, m_b; };

// The key table behind a CKeyHandle (+0x04): word pairs (the two points of a segment) indexing the point array.
struct CKeySegPoints { unsigned short m_a, m_b; };
struct CKeyHandleView
{
    char             pad00[4];
    CKeyIndex       *m_index;           // +0x04
};

// 2D cross product on the road plane (x, z of the CVec4 points).
static __forceinline float KeyCross(const CVec2 &a, const CVec2 &b)
{
    return a.y * b.x - b.y * a.x;
}

// `s` plus the cross product of a and b, added term by term.
static __forceinline float KeyCrossAdd(float s, const CVec2 &a, const CVec2 &b)
{
    return s - b.y * a.x + a.y * b.x;
}

// CRoadTrack::ClearAhead (0x173C60) expanded in place: AILanePoint, AILaneLength and UpdateCurrentSegment's
// lane hop inline it (the copy in ai_014.cpp serves that TU).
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
static __forceinline bool SegNodeClearInline(unsigned char slot, unsigned short node)
{
    if (slot == 0xFF)
        return false;
    return ClearAheadInline(g_roadSegs[slot].m_track, node, 1);
}

// Dot(*a - b, n) over xyz into float `r`, spelled out because inline_depth(0) (below) stops CVec4::Dot /
// Vec4Sub inlining (and __forceinline does not override it).
#define SIDE_DOT(r, a, b, n)     {         __m128 sq_ = _mm_mul_ps(_mm_sub_ps((a)->v, (b).v), (n).v);         __m128 yzwx_ = _mm_shuffle_ps(sq_, sq_, 0x39);         __m128 sum_ = _mm_add_ss(sq_, yzwx_);         __m128 zwxy_ = _mm_shuffle_ps(yzwx_, yzwx_, 0x39);         sum_ = _mm_add_ss(sum_, zwxy_);         _mm_store_ss(&(r), sum_);     }
#include "core/startvalue.h"
bool AILaneRight2(CAILaneView *v, unsigned short i, CVec4 *out);
bool AILaneRight3(unsigned short i, CAILaneView *v, CVec4 *out);

// FUNCTION: 0x00173790 ?Score@CKeyHandle@@QAEMGPAUCKeyCtx@@@Z (MATCH h8a, was 342: an if / else-if / else chain (the
// merged ratio tail then sits in arm 1 with arm 2 jumping back: 157), the four differences in the SAME four function-scope
// CVec2 a, b, c, d in every arm (the game's slots -8, -0x10, -0x18, -0x20 are shared by position, not by meaning: 109), in
// the order g, p, u, v, and the middle coefficient summed term by term through a const-reference helper (0). With the
// terms spelled out on the locals 109, `KeyCross(b, a) + KeyCross(c, d)` 147)
// Where `ctx` lies across the quad of the key's two segments (corners A, B of the first segment, C, D of
// the second), as a 0..1 parameter along A->B: the inverse bilinear solve for the quad A + s*u + t*v +
// s*t*g (u = B-A, v = C-A, g = A-B-C+D). Segments with a repeated end point are triangles and give the
// ratio of the cross products against the long edge instead.
float CKeyHandle::Score(unsigned short idx, CKeyCtx *ctx)
{
    const CKeySegPoints *e = (const CKeySegPoints *)((CKeyHandleView *)this)->m_index->m_idx + idx;
    const CVec4 *pts = (const CVec4 *)g_pickupState[4];
    unsigned short ia = e[0].m_a, ib = e[0].m_b, ic = e[1].m_a, id = e[1].m_b;
    CVec2 A, B, C, D, pos;
    A.x = pts[ia].x; A.y = pts[ia].z;
    B.x = pts[ib].x; B.y = pts[ib].z;
    C.x = pts[ic].x; C.y = pts[ic].z;
    D.x = pts[id].x; D.y = pts[id].z;
    pos.x = ((const CVec4 *)ctx)->x; pos.y = ((const CVec4 *)ctx)->z;
    CVec2 a, b, c, d;
    if (ic == id) {
        a = pos - A;                    // p
        b = B - A;                      // the long edge
        c = C - A;                      // the side
        return KeyCross(a, b) / KeyCross(c, b);
    } else if (ia == ib) {
        a = pos - C;
        b = D - C;
        c = A - C;
        return KeyCross(a, b) / KeyCross(c, b);
    } else {
        a = A - B - C + D;              // g
        b = pos - A;                    // p
        c = B - A;                      // u
        d = C - A;                      // v
        float qa = KeyCross(a, d);
        float qb = KeyCrossAdd(KeyCross(b, a), c, d);
        float qc = KeyCross(b, c);
        float disc = qb * qb - qc * qa * 4.0f;
        float root = Sqrt(disc);
        if (Abs(qa) < g_k3A7ED8)
            return 0.0f - qc / qb;
        return (root - qb) / (qa * 2.0f);
    }
}

// FUNCTION: 0x00173ae0 ?ScoreAlt@CKeyHandle@@QAEMGPAUCKeyCtx@@@Z (MATCH esc371: each mid-point is `Vec4Add(b, a) * 0.5f` through the header CVec4::operator*(float) (its `float t = s; _mm_load1_ps(&t)` copy stores the splat after the add, once per call); the old forceinline KeyMid helper splatting its by-value float param scored 80)
// How far along the line through the key's two segment mid-points `ctx` is: the distance from the first mid-point
// to the position, over the mid-point separation, clamped to [0, 1] (0 when the mid-points coincide).
float CKeyHandle::ScoreAlt(unsigned short idx, CKeyCtx *ctx)
{
    const CKeySegPoints *e = (const CKeySegPoints *)((CKeyHandleView *)this)->m_index->m_idx + idx;
    const CVec4 *pts = (const CVec4 *)g_pickupState[4];
    CVec4 hi = Vec4Add(pts[e[1].m_b], pts[e[1].m_a]) * 0.5f;
    CVec4 lo = Vec4Add(pts[e[0].m_b], pts[e[0].m_a]) * 0.5f;
    CVec4 d;
    d.v = _mm_sub_ps(hi.v, lo.v);
    float len = d.Length();
    if (IsNearZero(len))
        return 0.0f;
    CVec4 off;
    off.v = _mm_sub_ps(((const CVec4 *)ctx)->v, lo.v);
    float t = off.Length() / len;
    return ClampF(t, 0.0f, 1.0f);
}

// FUNCTION: 0x00173c40
// j1a: the node is an unsigned short, not airoad.h's int: 0x176951 pushes the caller's EDI as loaded (`mov di,[..]`).
bool RoadRangeClear(unsigned char slot, unsigned short count, unsigned short start)
{
    CONV_STACK(start);
    if (slot == 0xFF)
        return false;
    return g_roadSegs[slot].m_track->ClearAhead(start, count);
}

// FUNCTION: 0x00173c60
bool CRoadTrack::ClearAhead(unsigned short from, unsigned short count)
{
    // m60x: plain again. h10a stepped the node through a pointer, which made this function a memory writer for its callers. That made RoadLaneCheck
    // 0x1785C0 a writer too, and 0x176AF0 shows that it is none in the game. The two direct callers read their fields again by ClearAheadSeen.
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

// FUNCTION: 0x00173cb0
// Walks every segment (g_pickupState[5] of them) that does not start on a kind-5 node, and every node of
// its track: the centre of the four points of the lane edge starting there, scaled by 0.25, is compared
// with `pos` by squared distance. The best segment/node are written to the outputs (*outFlag = 0 with them).
// `side` is never read (m60x: PS2 signature; 0x176290 passes the planner's +0x290 for it).
void FindClosestDriveableAILaneSegment(CRoadSeg **outSeg, unsigned short *outNode, unsigned char *outFlag, const CVec4 *pos,
                                       signed char side)
{
    *outSeg = 0;
    *outNode = 0xFFFF;
    const float *c = (const float *)pos;
    if (g_pickupState[5] != 0 && (c[0] != 0.0f || c[1] != 0.0f || c[2] != 0.0f)) {
        float best = 3.402823466e+38f;
        for (int s = 0; s < g_pickupState[5]; s++) {
            CRoadSeg *seg = &g_roadSegs[s];
            if ((seg->m_track->m_nodes[0].m_flags & 7) == 5)
                continue;
            for (int i = 0; i < seg->m_track->m_count; i++) {
                const CKeySegPoints *e = (const CKeySegPoints *)seg->m_track->m_points + i;
                const CVec4 *pts = (const CVec4 *)g_pickupState[4];
                float q = 0.25f;
                CVec4 sum = Vec4Add(Vec4Add(Vec4Add(pts[e[0].m_a], pts[e[0].m_b]), pts[e[1].m_a]), pts[e[1].m_b]);
                CVec4 d;
                d.v = _mm_sub_ps(_mm_mul_ps(sum.v, _mm_load1_ps(&q)), pos->v);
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
// esc149: MATCH once 0x174610/0x174680 became CAILaneView members (Right0/Right1): a member call sets `this`
// (ECX) up last, the game's `mov eax,ebx; mov ecx,esi`.
// Which of the four lane edges around link `node` of the view the position `pos` is on the outer side of
// (further than `thr` along the edge's normalised right vector): 4 = next link's start edge, 1 / 2 = this link's
// start / end edges, 8 = the end edge's mirror. Caller 0x170b30.
unsigned CAILaneView::SideFlags(CVec4 *pos, unsigned short node, float thr)
{
    CONV_STACK(node);
    const CAILaneLink *l = m_links->m_links + node;
    unsigned flags = 0;
    unsigned short b0 = l[0].m_b;
    unsigned short a1 = l[1].m_a;
    CVec4 right;
    if (AILaneRight2(this, (unsigned short)(node + 1), &right)) {
        right.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_pickupState[4])[a1], right)
        if (d > thr)
            flags = 4;
    }
    if (Right0(node, &right)) {
        right.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_pickupState[4])[a1], right)
        if (d > thr)
            flags |= 1;
    }
    if (Right1(node, &right)) {
        right.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_pickupState[4])[b0], right)
        if (d > thr)
            flags |= 2;
    }
    if (AILaneRight3(node, this, &right)) {
        right.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_pickupState[4])[b0], right)
        if (d > thr)
            flags |= 8;
    }
    return flags;
}
#pragma inline_depth()

// FUNCTION: 0x00174050 (matched; esc293: a CRoadSeg member, unpinned, so LTCG homes node=ECX, this=EDX; `flags` declared first puts it in EAX and ctx in EBX; the four CVec4 temporaries are declared up front, the negation applies to the Cross result in one expression)
// Classifies the key node `node` of `seg` against the position `ctx` (a CVec4): returns a mask: 4 = continue
// forwards along the node list, 8 = backwards, 1 / 2 = leave the segment through link 0 / 1. Each bit is the
// side of a lane edge (the edge's flat right vector against the offset from its start point) the position is on.
unsigned CRoadSeg::KeyNodeFlags(unsigned short node, CKeyCtx *ctx)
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
#define PT(i) (((const CVec4 *)g_pickupState[4])[i])
    if (left1 != right1) {
        leftEdgeNormal = -Vec4Cross(Vec4Sub(PT(right1), PT(left1)), g_vecUp);
        offset = Vec4Sub(POS, PT(left1));
        if (offset.Dot(leftEdgeNormal) > 0.0f) {
            flags = 4;
        }
    }
    {
        leftEdgeNormal = -Vec4Cross(Vec4Sub(PT(left1), PT(left0)), g_vecUp);
        if (Vec4Sub(POS, PT(left0)).Dot(leftEdgeNormal) > 0.0f) {
            flags = 1 | flags;
        }
    }
    {
        rightEdgeNormal = Vec4Cross(Vec4Sub(PT(right1), PT(right0)), g_vecUp);
        offset = Vec4Sub(POS, PT(right0));
        if (offset.Dot(rightEdgeNormal) > 0.0f) {
            flags |= 2;
        }
    }
    if (right0 != left0) {
        backEdge = Vec4Sub(PT(right0), PT(left0));
        if (Vec4Sub(POS, PT(left0)).Dot(Vec4Cross(backEdge, g_vecUp)) > 0.0f) {
            flags |= 8;
        }
    }
    return flags;
}

// CRoadTrack::ClearAhead (0x173C60) is expanded in place by AILaneLength too: ClearAheadInline above.

// FUNCTION: 0x001742f0 (MATCH h1a, 178 -> 0)
// h1a / n1x: top-tested walks with the inlined bool helper as their test (no dead asm: that made this function a memory
// writer for its caller 0x16D420), a segment walker with the track read through it at each use, id read before node.
// (Attempts before h1a, for the record: f43c: AILanePoint 0x175390's lever (the walker is the segment: `w = &g_roadSegs[id]` after the ClearAhead test, track read through it) does not transfer: both walks as whiles with a walker local, one shared or one each, or the second on `s` itself 189, both as for(;;) with the id / next read at the top 216; w49ah: still 178; the game's first walk keeps n in EBX, nodes in EDI, count in ESI, id*8 in EDX and has no register left for the track (re-read at the m_count test: rematerialised under pressure), ours spills n and keeps the track in ESI; `b` declared before `a` 184 (the game's slot order is a above b, node lowest, n dword at +0x1c); logic and the two expanded ClearAhead walks right, `to` on the stack and from=EAX; the game keeps (a, b, node) as word spills with the node/seg state in EDX/ECX/EDI and the point lookups ordered differently, ours uses ESI/EDI/EBX homes with the first walk's id in AL; tried: ClearAhead call (out of line, conv wrong), forceinline copy, unsigned vs unsigned short a/b, CONV_STACK(to), g_roadSegs[id].m_track-> at every use (worse); permuter candidate; esc171: the game's two walks are top-tested (`cmp dl,0xff; je` alone at the head, id/next loaded in front and at the latch, next in a dword stack slot); done-flag forms give the unrotated shape but merge the id load into the head too: 189 -> 198 (done-flag around this while), 196 (plus &g_roadSegs[id] after ClearAhead), 244 (a nodes-pointer walk); kept the while form; esc413: esc164's do { if (id == 0xFF) break; .. } while (id != 0xFF) on both walks 178 -> 198 (ours enters with a jmp to the bottom test); the game keeps node in a DWORD slot [esp+0xc] (word store at entry, movzx dword stores at the latch) and re-reads g_roadSegs[id].m_track at the inlined ClearAhead's m_count test (`mov eax,[edx+0x60ea30]`, edx = id*8 kept), so ClearAhead may be inlined on &g_roadSegs[id] rather than on a track local; f13b: that form tested (`ClearAheadInline(g_roadSegs[id].m_track, node, 1)` with `tr` read after it) together with node read before id at both walk entries (the game's entry order): 181, the track is still CSE'd into ESI and the walks stay rotated; the game's first walk has n in EBX (so the track gets no register and is re-read) while its second walk keeps the track in EBX and reloads n from [esp+0x1c])
// Horizontal length of the lane between its start and end node: the two road points are taken from
// the end node, then replaced by those reached by following link 0 (start point) and link 1 (end
// point) of the start node through successive segments while the node reached is clear.
// from=EAX, lane and to on the stack (ret 8), result XMM0.
float __stdcall AILaneLength(unsigned short from, CAISegHolder *lane, unsigned short to)
{
    CONV_STACK(to);
    CRoadSeg *s = (CRoadSeg *)lane;
    int n = to - from;
    unsigned short a = ((const SRoadPtPair *)s->m_track->m_points)[from + n].m_a;   // esc210: no pp local (189 -> 178)
    unsigned short b = ((const SRoadPtPair *)s->m_track->m_points)[from + n].m_b;
    unsigned char id = s->m_track->m_nodes[from].m_seg[0];
    unsigned short node = s->m_track->m_nodes[from].m_next[0];
    while (SegNodeClearInline(id, node)) {
        CRoadSeg *w = &g_roadSegs[id];
        a = ((const SRoadPtPair *)w->m_track->m_points)[node + n].m_a;
        id = w->m_track->m_nodes[node].m_seg[0];
        node = w->m_track->m_nodes[node].m_next[0];
    }
    id = s->m_track->m_nodes[from].m_seg[1];
    node = s->m_track->m_nodes[from].m_next[1];
    while (SegNodeClearInline(id, node)) {
        CRoadSeg *w = &g_roadSegs[id];
        b = ((const SRoadPtPair *)w->m_track->m_points)[node + n].m_b;
        id = w->m_track->m_nodes[node].m_seg[1];
        node = w->m_track->m_nodes[node].m_next[1];
    }
    const CVec4 *tbl = (const CVec4 *)g_pickupState[4];
    CVec4 d = Vec4Sub(tbl[a], tbl[b]);
    d.y = 0.0f;
    return d.Length();
}

// FUNCTION: 0x001744f0
// The right-hand vector of a lane link (a flat link has equal ends, so the next link is used).
// mvploop86: the game's v=ESI, out=EDI (callee-saved, frameless leaf) appear only when every use re-reads
// v->m_links->m_links[...] and g_pickupState[4] (no shared `l`/`pts` locals) and each branch ends in its own
// cross-product store; with shared locals v went to ECX and out to the stack.
bool AILaneRight2(CAILaneView *v, unsigned short i, CVec4 *out)
{
    unsigned a = v->m_links->m_links[i].m_a, b = v->m_links->m_links[i].m_b;
    if (a == b) {
        __m128 d = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[v->m_links->m_links[i + 1].m_a].v,
                              ((const CVec4 *)g_pickupState[4])[v->m_links->m_links[i + 1].m_b].v);
        __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
        __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
        __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
        __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
        out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
        return false;
    }
    __m128 d = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[a].v, ((const CVec4 *)g_pickupState[4])[b].v);
    __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
    __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return true;
}

// FUNCTION: 0x00174580
// (m31: the harness reports MATCH (v=ESI, out=EDI as in 0x1744F0); the old NONMATCHING note was stale)
bool AILaneRight3(unsigned short i, CAILaneView *v, CVec4 *out)
{
    unsigned a = v->m_links->m_links[i].m_a, b = v->m_links->m_links[i].m_b;
    if (a == b) {
        __m128 d = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[v->m_links->m_links[i + 1].m_b].v,
                              ((const CVec4 *)g_pickupState[4])[v->m_links->m_links[i + 1].m_a].v);
        __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
        __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
        __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
        __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
        out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
        return false;
    }
    __m128 d = _mm_sub_ps(((const CVec4 *)g_pickupState[4])[b].v, ((const CVec4 *)g_pickupState[4])[a].v);
    __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
    __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return true;
}

// FUNCTION: 0x00174610 ?Right0@CAILaneView@@
bool CAILaneView::Right0(unsigned short i, CVec4 *out)
{
    unsigned idx = i;
    const CAILaneLink *l = m_links->m_links + idx;
    CVec4 d = Vec4Sub(((const CVec4 *)g_pickupState[4])[l[0].m_a], ((const CVec4 *)g_pickupState[4])[l[1].m_a]);
    CVec4 r = Vec4Cross(d, g_vecUp);
    *out = r;
    return true;
}

// FUNCTION: 0x00174680 ?Right1@CAILaneView@@
bool CAILaneView::Right1(unsigned short i, CVec4 *out)
{
    unsigned idx = i;
    const CAILaneLink *l = m_links->m_links + idx;
    CVec4 d = Vec4Sub(((const CVec4 *)g_pickupState[4])[l[1].m_b], ((const CVec4 *)g_pickupState[4])[l[0].m_b]);
    CVec4 r = Vec4Cross(d, g_vecUp);
    *out = r;
    return true;
}
