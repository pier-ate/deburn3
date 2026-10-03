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
void CTrafficNode::StepLink(int link, int a, int b, float c)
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
void __stdcall AdvanceLink(CTrafficNode *node, int link, float t)
{
    CONV_STACK(node);
    CTrafficNode *const self = node;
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
void __stdcall RunLink(int link, CTrafficNode *node, int pos, int point, int s0, int s1, int s2, int s3)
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

// 0x1A1000: car=ECX, v=EDX, p48=EDI, p4c=EBX, entry on the stack (ret 4). Shaped after the Ghidra body.
bool __stdcall CarCheckLane(CTrafficCar *car, int v, unsigned char *p4c, unsigned char *p48, const CLaneEntry *entry)
{
    g_trafficRandom.a = (g_trafficRandom.a << 16) + (g_trafficRandom.a >> 16);
    g_trafficRandom.a += g_trafficRandom.b;
    g_trafficRandom.b += g_trafficRandom.a;
    float r = (float)(unsigned)g_trafficRandom.a * kRandScale;
    const int *tbl = *(const int **)entry;
    float p0 = (float)tbl[v - 1] * 0.01f;
    if (r < p0) {
        car->m_24 *= p0;
        *p48 = 0;
        return false;
    }
    float p1 = (float)tbl[v + 5] * 0.01f;
    if (r < p1 + p0) {
        car->m_24 *= p1;
        *p48 = 1;
        *p4c = 1;
        return true;
    }
    car->m_24 = (float)tbl[v + 11] * 0.01f * car->m_24;
    *p48 = 1;
    *p4c = 0;
    return true;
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
        int p = g_roadNodes[node].spline->pointPos[point];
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
