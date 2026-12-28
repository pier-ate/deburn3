// Road callees of Func_170B30 (0x170B30): real bodies for the small matched ones (copied from aiplanner.cpp, which
// can't be included: it redefines the driver's stand-ins), a stand-in for SideFlags.
#include "core/inobject.h"
#include "ai/airoad.h"
#include "common/conv.h"
#include "common/align.h"
#include "common/pin.h"

#define g_trackDataTables IN_OBJECT(g_world, 0x12b764, int (*)[10])  // 0x0073A164
#include "core/vec4init.h"
extern CVec4F g_vecUp;
static void (*volatile g_fpRoad)();
static volatile int g_sinkRoad;
static CVec4 *volatile g_vRoad;

bool CRoadTrack::ClearAhead(unsigned short from, unsigned short count)
{
    unsigned short node = from;             // h10a: stepped through a pointer as in src/ai/aiplanner.cpp
    unsigned short *next = &node;
    while (count != 0) {
        count--;
        if ((m_nodes[node].m_flags & 7) == 5)
            return false;
        (*next)++;
        if (node >= m_count) {
            if (!m_loops)
                return true;
            *next = 0;
        }
    }
    return true;
}

// h3s: no CONV_STACK on out here or in src: it made 0x170B30's `dir` escape (231 -> 177 with WalkDrivableLanesToFindPosition's pins gone).
bool CAILaneView::OutwardLeft(unsigned short i, CVec4 *out)
{
    unsigned idx = i;
    const CAILaneLink *l = m_track->m_points + idx;
    CVec4 d = Vec4Sub(((const CVec4 *)g_trackDataTables[4])[l[0].m_a], ((const CVec4 *)g_trackDataTables[4])[l[1].m_a]);
    CVec4 r = Vec4Cross(d, g_vecUp);
    *out = r;
    return true;
}

bool CAILaneView::OutwardRight(unsigned short i, CVec4 *out)
{
    unsigned idx = i;
    const CAILaneLink *l = m_track->m_points + idx;
    CVec4 d = Vec4Sub(((const CVec4 *)g_trackDataTables[4])[l[1].m_b], ((const CVec4 *)g_trackDataTables[4])[l[0].m_b]);
    CVec4 r = Vec4Cross(d, g_vecUp);
    *out = r;
    return true;
}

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
        CRoadTrack *t = seg->m_track;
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

// esc525: the real bodies of 0x1744F0 / 0x174580 / 0x173E40 (copied from src/ai/aiplanner.cpp, all MATCH there).
bool AILaneForward(CAILaneView *v, unsigned short i, CVec4 *out)
{
    unsigned a = v->m_track->m_points[i].m_a, b = v->m_track->m_points[i].m_b;
    if (a == b) {
        __m128 d = _mm_sub_ps(((const CVec4 *)g_trackDataTables[4])[v->m_track->m_points[i + 1].m_a].v,
                              ((const CVec4 *)g_trackDataTables[4])[v->m_track->m_points[i + 1].m_b].v);
        __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
        __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
        __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
        __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
        out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
        return false;
    }
    __m128 d = _mm_sub_ps(((const CVec4 *)g_trackDataTables[4])[a].v, ((const CVec4 *)g_trackDataTables[4])[b].v);
    __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
    __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return true;
}

bool AILaneBackward(unsigned short i, CAILaneView *v, CVec4 *out)
{
    unsigned a = v->m_track->m_points[i].m_a, b = v->m_track->m_points[i].m_b;
    if (a == b) {
        __m128 d = _mm_sub_ps(((const CVec4 *)g_trackDataTables[4])[v->m_track->m_points[i + 1].m_b].v,
                              ((const CVec4 *)g_trackDataTables[4])[v->m_track->m_points[i + 1].m_a].v);
        __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
        __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
        __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
        __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
        out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
        return false;
    }
    __m128 d = _mm_sub_ps(((const CVec4 *)g_trackDataTables[4])[b].v, ((const CVec4 *)g_trackDataTables[4])[a].v);
    __m128 a1 = _mm_shuffle_ps(d, d, 0xC9);
    __m128 b1 = _mm_shuffle_ps(g_vecUp.v, g_vecUp.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    out->v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return true;
}

#define SIDE_DOT(r, a, b, n) { \
    __m128 sq_ = _mm_mul_ps(_mm_sub_ps((a)->v, (b).v), (n).v); \
    __m128 yzwx_ = _mm_shuffle_ps(sq_, sq_, 0x39); \
    __m128 sum_ = _mm_add_ss(sq_, yzwx_); \
    __m128 zwxy_ = _mm_shuffle_ps(yzwx_, yzwx_, 0x39); \
    sum_ = _mm_add_ss(sum_, zwxy_); \
    _mm_store_ss(&(r), sum_); }

// 0x173E40: this=EAX, three stack args, ret 0xC; aligned frame. (esc362's stand-in kept this in ECX.)
#pragma inline_depth(0)
unsigned CAILaneView::SideFlags(CVec4 *pos, unsigned short node, float thr)
{
    CONV_STACK(node);
    const CAILaneLink *l = m_track->m_points + node;
    unsigned flags = 0;
    unsigned short b0 = l[0].m_b;
    unsigned short a1 = l[1].m_a;
    CVec4 right;
    if (AILaneForward(this, (unsigned short)(node + 1), &right)) {
        right.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_trackDataTables[4])[a1], right)
        if (d > thr)
            flags = 4;
    }
    if (OutwardLeft(node, &right)) {
        right.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_trackDataTables[4])[a1], right)
        if (d > thr)
            flags |= 1;
    }
    if (OutwardRight(node, &right)) {
        right.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_trackDataTables[4])[b0], right)
        if (d > thr)
            flags |= 2;
    }
    if (AILaneBackward(node, this, &right)) {
        right.Normalise();
        float d;
        SIDE_DOT(d, pos, ((const CVec4 *)g_trackDataTables[4])[b0], right)
        if (d > thr)
            flags |= 8;
    }
    return flags;
}
#pragma inline_depth()

// 0x174050: the real body (src/ai/aiplanner.cpp): this=EDX, which is what homes WalkDrivableLanesToFindPosition's seg in EDX.
unsigned CRoadSeg::OutsideFlags(unsigned short node, CWorldPos *ctx)
{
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
#undef PT
#undef POS

// 0x175020: opaque.
CRoadSeg *CRoadSeg::StepLink(int link, unsigned short *node)
{
    g_sinkRoad = (int)this + link;
    *node = (unsigned short)g_sinkRoad;
    g_fpRoad();
    return (CRoadSeg *)g_sinkRoad;
}

// RoadAdvanceNode, opaque (the +1 step is expanded inline in the game).
static __declspec(noinline) CRoadSeg *RoadStep(unsigned short *node, signed char delta, CRoadSeg *seg)
{
    g_sinkRoad = (int)seg + delta;
    *node = (unsigned short)g_sinkRoad;
    g_fpRoad();
    return (CRoadSeg *)g_sinkRoad;
}

// 0x1756E0: the real body (h5a). Not pinned: LTCG homes seg in EDX as in the game and drops the unused first
// parameter at the call, where the game sets no ECX (a pinned __fastcall adds `xor ecx,ecx`).
CRoadSeg * __fastcall WalkDrivableLanesToFindPosition(int unused, CRoadSeg *start, unsigned short *idx, CWorldPos *ctx)
{
    CRoadSeg *seg = start;
    unsigned short node = *idx;
    int from = 16;
    int count = 0;
    unsigned short cur = node;
    unsigned flags = seg->OutsideFlags(node, ctx);
    while (flags) {
        if (++count == 0x80)
            break;
        if (flags & 4) {
            if (from == 8)
                break;
            CRoadSeg *s = RoadStep(&cur, 1, seg);
            if (!s)
                break;
            node = cur;
            seg = s;
            from = 4;
        } else if (flags & 8) {
            if (from == 4)
                break;
            CRoadSeg *s = RoadStep(&cur, -1, seg);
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
        flags = seg->OutsideFlags(node, ctx);
    }
    *idx = node;
    return seg;
}
