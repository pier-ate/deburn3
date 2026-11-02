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

bool CAILaneView::Right0(unsigned short i, CVec4 *out)
{
    CONV_STACK(out);
    unsigned idx = i;
    const CAILaneLink *l = m_links->m_links + idx;
    CVec4 d = Vec4Sub(((const CVec4 *)g_pickupState[4])[l[0].m_a], ((const CVec4 *)g_pickupState[4])[l[1].m_a]);
    CVec4 r = Vec4Cross(d, g_vecUp);
    *out = r;
    return true;
}

bool CAILaneView::Right1(unsigned short i, CVec4 *out)
{
    CONV_STACK(out);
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

// 0x173E40: this=EAX, three stack args, ret 0xC; aligned frame.
unsigned CAILaneView::SideFlags(CVec4 *pos, unsigned short node, float thr)
{
    // esc362: the game's opening (the link row read through this at entry, an aligned CVec4 local whose address
    // escapes, a call, then pos/thr read); the old one-sum form had this on the stack (ret 0x10).
    CONV_STACK(pos); CONV_STACK(node); CONV_STACK(thr);
    CVec4 v;
    CAILaneLink l = m_links->m_links[node];
    v.x = (float)l.m_a;
    v.y = (float)l.m_b;
    v.z = 0.0f;
    v.w = 0.0f;
    g_vRoad = &v;
    g_fpRoad();
    if (v.x * pos->x > thr)
        return 1;
    return g_sinkRoad;      // `return m_00` (this live across the call): still ECX, 0x170B30 397 -> 437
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
// esc362: pinned so it stays a real __fastcall (seg=EDX); unpinned, LTCG gave seg ESI.
PIN_FUNC(KeyLookupSeg);
