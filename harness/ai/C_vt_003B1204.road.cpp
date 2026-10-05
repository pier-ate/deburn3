// Road callees of Func_170B30 (0x170B30): real bodies for the small matched ones (copied from ai_016.cpp, which
// can't be included: it redefines the driver's stand-ins), stand-ins for SideFlags / KeyLookupSeg.
#include "ai/airoad.h"
#include "common/conv.h"
#include "common/align.h"

extern int g_pickupState[10];
extern CRoadSeg g_roadSegs[];
extern CVec4 g_vecUp;
static void (*volatile g_fpRoad)();
static volatile int g_sinkRoad;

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

bool __stdcall AILaneRight0(unsigned short i, CAILaneView *v, CVec4 *out)
{
    CONV_STACK(out);
    unsigned idx = i;
    const CAILaneLink *l = v->m_links->m_links + idx;
    CVec4 d = Vec4Sub(((const CVec4 *)g_pickupState[4])[l[0].m_a], ((const CVec4 *)g_pickupState[4])[l[1].m_a]);
    CVec4 r = Vec4Cross(d, g_vecUp);
    *out = r;
    return true;
}

bool __stdcall AILaneRight1(unsigned short i, CAILaneView *v, CVec4 *out)
{
    CONV_STACK(out);
    unsigned idx = i;
    const CAILaneLink *l = v->m_links->m_links + idx;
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

// 0x173E40: this=EAX, three stack args, ret 0xC; aligned frame.
unsigned CAILaneView::SideFlags(CVec4 *pos, unsigned short node, float thr)
{
    CONV_STACK(pos); CONV_STACK(node); CONV_STACK(thr);
    ALIGN_NEED();
    g_sinkRoad = (int)this + (int)pos + node + (int)thr;
    g_fpRoad();
    return g_sinkRoad;
}

// 0x1756E0: seg=EDX, idx and ctx on the stack, ret 8.
CRoadSeg * __fastcall KeyLookupSeg(int unused, CRoadSeg *seg, unsigned short *idx, CKeyCtx *ctx)
{
    CONV_STACK(idx); CONV_STACK(ctx);
    g_sinkRoad = (int)seg + (int)ctx;
    *idx = 3;
    g_fpRoad();
    return seg;
}
