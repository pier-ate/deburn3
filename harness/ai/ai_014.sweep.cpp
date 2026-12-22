// Callees of AIAddSweptBox (0x16D420): KeyNodeFlags / Point stand-ins, real bodies of the small matched road helpers
// (copied from ai_016.cpp, which can't be included: it redefines the driver's stand-ins).
#include "ai/airoad.h"
#include "common/conv.h"
#include "common/align.h"
#include "common/pin.h"
#include "common/leafclob.h"

extern int g_pickupState[10];
extern CRoadSeg g_roadSegs[];
extern CVec4 g_vecUp;
static void (*volatile g_fpSweep)();
static volatile int g_sinkSweep;
static volatile int g_sinkSweep2;
CVec4 *volatile g_vsinkSweep;

bool CRoadTrack::ClearAhead(unsigned short from, unsigned short count)
{
    unsigned short node = from;             // h10a: stepped through a pointer as in src/ai/ai_016.cpp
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

// 0x174050: node=ECX, this=EDX, ctx on the stack (ret 4); aligned frame in the original.
// An LTCG-custom member (esc293): the pinned __fastcall sink homes node=ECX, this=EDX on entry.
static void __fastcall KeyNodeFlagsRegs(unsigned short node, CRoadSeg *seg) { g_sinkSweep = node + (int)seg; }
PIN_FUNC(KeyNodeFlagsRegs);
unsigned CRoadSeg::KeyNodeFlags(unsigned short node, CKeyCtx *ctx)
{
    CONV_STACK(ctx);
    ALIGN_NEED();
    KeyNodeFlagsRegs(node, this);
    g_sinkSweep = (int)ctx;
    g_fpSweep();
    return g_sinkSweep;
}

// 0x174740: node in EAX, this and out on the stack, ret 8; aligned frame.
void CRoadSeg::Point(unsigned short node, CVec4 *out)
{
    CONV_STACK_THIS(); CONV_STACK(out);
    ALIGN_NEED();
    // esc346: the game's body is a leaf writing XMM0-2/EAX/ECX/EDX (tools/xmmclobber.py); AIAddSweptBox keeps a
    // float in XMM4 across it, which the opaque g_fpSweep() call forbade
    // esc366: ECX/EDX clobbered before node is read: 0x16D420 1741 -> 1734, but node still arrives in ECX (the game
    // EAX): AIAddSweptBox decides it (our caller puts &out in EAX); a node-first compare alone changed nothing
    g_sinkSweep2 = (int)node / g_sinkSweep;   // t10: idiv wants the dividend in EAX: node arrives in EAX
    CLOB_ECX(); CLOB_EDX();
    CVec4 keep;
    g_vsinkSweep = &keep;
    CLOB_XMM0(); CLOB_XMM1(); CLOB_XMM2();
    out->x = 1.0f;
    out->v = _mm_setzero_ps();
}

void CRoadSeg::Func1746F0(unsigned short node, CVec4 *out)
{
    CONV_STACK(node);
    CVec4 v;
    Point(node, &v);
    *out = Vec4Cross(g_vecUp, v);
}

float CAILaneView::SegLength(unsigned short i)
{
    const CAILaneLink *l = m_links->m_links + i;
    const CVec4 *pts = (const CVec4 *)g_pickupState[4];
    CVec4 d = Vec4Sub(pts[l->m_a], pts[l->m_b]);
    d.y = 0.0f;
    return d.Length();
}
