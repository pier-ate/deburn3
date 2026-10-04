// Stand-ins for the callees of src/world/trafficmodels.cpp that are not decompiled (r1_world).
#include "world/trafficnode.h"
#include "world/roadnet.h"
#include "core/conv.h"
#include "core/random.h"

static void (*volatile g_fp2)();
static volatile int g_s2;
static volatile float g_sf2;
static void (*volatile g_fpii)(int, int);
static volatile int g_cnt;
static volatile int g_sh1, g_sh2, g_s3;
CRoadNode g_roadNodes[64];

// 0x1A5910: this=EAX, four stack arguments (ret 0x10).
void CRoadNode::StepLink(int link, int a, int b, float c)
{
    CONV_STACK(link);
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    g_s2 = (int)this;
    g_fp2();
    g_s2 = link + a + b + (int)c;
}

// 0x1A5C70: link=EBX, t=XMM0, this on the stack (ret 4). Shaped after the Ghidra body.
struct CNodeStep
{
    char          m_pad[8];
    unsigned char count;                // +0x08 (byte)
};
void __stdcall AdvanceLink(CRoadNode *node, int link, float t)
{
    CONV_STACK(node);
    CRoadNode *const self = node;
    int *grp = (int *)self->m_30[link];
    if (grp != 0 && self->m_110[link] < ((unsigned char *)grp)[8]) {
        unsigned char idx = self->m_110[link];
        float *e = (float *)((char *)*(void **)grp + idx * 0x20);
        if (e[5] <= t) {
            g_s2 = (int)e;
            g_fp2();
            g_sf2 = e[0] + e[1] + (float)grp[1];
            g_s3 = (int)e;
            g_s2 = (int)grp;
            g_fp2();
            g_s2 = (int)e[6] + grp[2] + (int)e + link;
            g_s3 = (int)grp + (int)e;
            g_fp2();
            g_s2 = (int)e + grp[3] + (int)grp + link;
            g_s3 = (int)e + (int)grp + link;
            g_fp2();
            g_s3 = (int)e + (int)grp + link;
        }
    }
}

// 0x1A6070: link=EBX, pos=EAX, point=EDX, node=EDI, four stack arguments (ret 0x10).
void __stdcall RunLink(int link, CRoadNode *node, int pos, int point, int s0, int s1, int s2, int s3)
{
    CONV_STACK(s0);
    CONV_STACK(s1);
    CONV_STACK(s2);
    CONV_STACK(s3);
    g_s2 = g_sh1 << g_sh2;
    g_s3 = pos - point;
    g_s2 += point;
    g_sh1 = s0 + s1 + s2 + s3;
    for (int i = 0; i < g_cnt; i++) {
        g_fpii(link, (int)node);
        g_fpii((int)node, link);
        g_fpii(link + i, (int)node);
    }
}

// 0x19E640 (world_013): this dropped, ret 0x10.
CRoadNode *CRoadNetwork::FindLinkAfter(const CJunction *junction, int pos, int *outPoint, int *outPos)
{
    *outPoint = -1;
    int best = -1;
    int bestPos = 16000;
    for (int i = 0; i < junction->numLinks; i++) {
        int point = junction->links[LINK_POINT][i];
        int node = junction->links[LINK_NODE][i];
        int p = g_roadNodes[node].m_links->point[point];
        if (p > pos && p < bestPos) {
            best = node;
            bestPos = p;
            *outPoint = point;
        }
    }
    *outPos = bestPos;
    if (best < 0)
        return 0;
    return &g_roadNodes[best];
}

// p84_world
#include "physics/corona.h"
float g_breakerRandScale = 1.0f / 4294967296.0f;
SFxGlowOwner g_fxGlowOwner;

// 0x187BE0 (real: src/physics/corona.cpp): a=EAX, b=ECX, owner/pos/vel/size on the stack (ret 0x10).
void __stdcall FxGlowStreak(const CVec4 *a, const CVec4 *b, SFxGlowOwner *owner, const RwV3d *pos, const CVec4 *vel, float size)
{
    CONV_STACK(owner);
    CONV_STACK(pos);
    CONV_STACK(vel);
    CONV_STACK(size);
    g_s2 = (int)a;
    g_s3 = (int)b;
    g_fp2();
    g_s2 = (int)owner + (int)pos + (int)vel + (int)size;
}
