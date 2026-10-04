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

// 0x1A2B20: this and thirteen arguments, all on the stack (ret 0x38).
void CTrafficWorld::SpawnOnLink(int type, int key0, int key1, int mask, int e2, int e3, CTrafficPath *path, float pathParam,
                                float nodeValue, float timeValue, unsigned char a0, unsigned char a1, unsigned char a2)
{
    CONV_STACK_THIS();
    CONV_STACK(type);
    CONV_STACK(key0);
    CONV_STACK(key1);
    CONV_STACK(mask);
    CONV_STACK(e2);
    CONV_STACK(e3);
    CONV_STACK(path);
    CONV_STACK(pathParam);
    CONV_STACK(nodeValue);
    CONV_STACK(timeValue);
    CONV_STACK(a0);
    CONV_STACK(a1);
    CONV_STACK(a2);
    g_s2 = (int)this;
    g_fp2();
    g_s2 = type + key0 + key1 + mask + e2 + e3 + (int)path + (int)pathParam + (int)nodeValue + (int)timeValue + a0 + a1 + a2;
}

// 0x19E160 (world_011, NONMATCHING there): this=EAX, distance=XMM0, result XMM0.
float CDistancePath::ParamAt(float distance) const
{
    g_s2 = (int)this;
    g_sf2 = distance;
    g_fp2();
    return g_sf2;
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

// p136_world
// 0x1A6680: this=EDI, four stack arguments (ret 0x10), result in AL.
unsigned char CRoadNode::PickOffset(unsigned char *dir, int v, int point, float *pos)
{
    CONV_STACK(dir);
    CONV_STACK(v);
    CONV_STACK(point);
    CONV_STACK(pos);
    int acc = g_s3;
    g_fp2();
    g_s2 = acc;
    g_fp2();
    g_s3 = acc + acc;
    g_sh1 = acc ^ acc;
    g_sh2 = acc + 3;
    g_cnt = acc * 5;
    *dir = (unsigned char)(acc + v + point);
    *pos = (float)acc;
    return (unsigned char)(m_00[0] + m_00[1]);
}

// 0x48760 (render/C_vt_003AB368.cpp): this in EAX, result on x87.
float CRandom::Float()
{
    g_s2 = a;
    g_fp2();
    return (float)(unsigned)g_s2;
}
