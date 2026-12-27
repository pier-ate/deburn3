// esc518: the real body of 0x165140 FlowProjectCars (src/race/crashcamera.cpp, MATCH there) for the
// CB3BehaviourAftermath harness (esc510: a callee's matched real body instead of a stand-in). The stand-in
// was given path in EAX by LTCG; the game keeps the __fastcall EDX.
#include "core/conv.h"
#include "core/rdataconst.h"            // g_k3A7F34
#include "core/matrix.h"

// Local views (copied from crashcamera.cpp).
struct CFlowXformV
{
    char  pad00[0x30];
    CVec4 m_pos;                        // +0x30 the car's position (matrix row 3)
};
struct CFlowCarV
{
    char  pad00[0xBC];
    float m_speed;                      // +0xBC
    char  padC0[0x204 - 0xC0];
    CFlowXformV  *m_xf;                 // +0x204
    char  pad208[0x215 - 0x208];
    char          m_kind;               // +0x215
    char  pad216[0x2428 - 0x216];
    bool  m_isTrailer;                       // +0x2428
};
struct CFlowEntryV
{
    char       pad00[0x40];
    CFlowCarV *m_car;                   // +0x40
    char       pad44[0x50 - 0x44];
    float      m_closeness;                    // +0x50
    float      m_passTime;                    // +0x54
    float      m_pathAlong;                    // +0x58
    float      m_pathDist;                    // +0x5C
    char       pad60[9];
    bool       m_dead;                    // +0x69
    bool       m_awarded;                    // +0x6A
    char       pad6B[5];
};
struct CFlowRecordV
{
    char         pad000[0x2E0];
    CFlowEntryV  m_entries[30];         // +0x2E0
    char         pad1000[8];
    float        m_weights[10];         // +0x1008
    int          m_numEntries;          // +0x1030
    char         pad1034[0x1040 - 0x1034];
    float        m_sinceAward;                // +0x1040
};
struct CFlowPathNodeV
{
    CVec4 m_pos;                        // +0x00
    char  pad10[0x10];
    float m_len;                        // +0x20 segment length
    char  pad24[0x0C];
};
struct CFlowPathV
{
    CFlowPathNodeV m_nodes[50];
    float          m_totalLen;          // +0x960
    int            m_count;             // +0x964
};

// 0x165140 (path=EDX, rec/lo/hi on the stack, ret 0xC).
void __fastcall FlowProjectCars(int unused, CFlowPathV *path, CFlowRecordV *rec, float *lo, float *hi)
{
    CONV_STACK(rec);
    CONV_STACK(lo);
    CONV_STACK(hi);
    float minAlong = 3.402823466e+38f;
    float maxAlong = 0.0f;
    for (int i = 0; i < rec->m_numEntries; i++) {
        CFlowEntryV *e = &rec->m_entries[i];
        if (e->m_dead)
            continue;
        CVec4 p;
        p.v = e->m_car->m_xf->m_pos.v;
        float run = 0.0f;
        float bestAlong = 3.402823466e+38f;
        float bestDist = 3.402823466e+38f;
        for (int n = 0; n < path->m_count - 1; n++) {
            const CFlowPathNodeV *seg = &path->m_nodes[n];
            CVec4 d = Vec4Sub(seg[1].m_pos, seg->m_pos);
            CVec4 w = Vec4Sub(p, seg->m_pos);
            d.Normalise();
            float t = ClampF(d.Dot(w), 0.0f, seg->m_len);
            CVec4 proj = d * t;
            CVec4 q = Vec4Sub(w, proj);
            float dist = q.Length();
            if (proj.y - w.y > g_k3A7F34)
                dist += g_k3A7F34;
            if (dist < bestDist) {
                bestDist = dist;
                bestAlong = t + run;
            }
            run += seg->m_len;
        }
        e->m_pathDist = bestDist;
        e->m_pathAlong = bestAlong;
        if (bestAlong < minAlong)
            minAlong = bestAlong;
        if (maxAlong < bestAlong)
            maxAlong = bestAlong;
    }
    *lo = minAlong;
    *hi = maxAlong;
}
