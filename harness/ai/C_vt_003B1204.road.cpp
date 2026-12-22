// Road callees of Func_170B30 (0x170B30): real bodies for the small matched ones (copied from ai_016.cpp, which
// can't be included: it redefines the driver's stand-ins), stand-ins for SideFlags / KeyLookupSeg.
#include "ai/airoad.h"
#include "common/conv.h"
#include "common/align.h"
#include "common/pin.h"

extern int g_pickupState[10];
extern CRoadSeg g_roadSegs[];
extern CVec4 g_vecUp;
static void (*volatile g_fpRoad)();
static volatile int g_sinkRoad;
static CVec4 *volatile g_vRoad;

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

// h3s: no CONV_STACK on out here or in src: it made 0x170B30's `dir` escape (231 -> 177 with KeyLookupSeg's pins gone).
bool CAILaneView::Right0(unsigned short i, CVec4 *out)
{
    unsigned idx = i;
    const CAILaneLink *l = m_links->m_links + idx;
    CVec4 d = Vec4Sub(((const CVec4 *)g_pickupState[4])[l[0].m_a], ((const CVec4 *)g_pickupState[4])[l[1].m_a]);
    CVec4 r = Vec4Cross(d, g_vecUp);
    *out = r;
    return true;
}

bool CAILaneView::Right1(unsigned short i, CVec4 *out)
{
    unsigned idx = i;
    const CAILaneLink *l = m_links->m_links + idx;
    CVec4 d = Vec4Sub(((const CVec4 *)g_pickupState[4])[l[1].m_b], ((const CVec4 *)g_pickupState[4])[l[0].m_b]);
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

// esc525: the real bodies of 0x1744F0 / 0x174580 / 0x173E40 (copied from src/ai/ai_016.cpp, all MATCH there).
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

// 0x1756E0: seg=EDX, idx and ctx on the stack, ret 8.
CRoadSeg * __fastcall KeyLookupSeg(int unused, CRoadSeg *seg, unsigned short *idx, CKeyCtx *ctx)
{
    g_sinkRoad = (int)seg + (int)ctx;
    *idx = 3;
    g_fpRoad();
    return seg;
}
// esc362: pinned so it stays a real __fastcall (seg=EDX); unpinned, LTCG gave seg ESI.
PIN_FUNC(KeyLookupSeg);
