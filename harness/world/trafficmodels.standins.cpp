// Stand-ins for the callees of src/world/trafficmodels.cpp that are not decompiled (r1_world).
#include "core/consts/randomconsts.h"
#include "world/trafficnode.h"
#include "world/roadnet.h"
#include "core/conv.h"
#include "common/leafclob.h"
#include "core/random.h"

static void (*volatile g_fp2)();
static volatile int g_s2;
static volatile float g_sf2;
static void (*volatile g_fpii)(int, int);
static volatile int g_cnt;
static volatile int g_sh1, g_sh2, g_s3;

// p569: SpawnOnLink 0x1A2B20 is now harness-visible in src/world/trafficmodels.cpp; its callees' stand-ins follow.
#include "game/gameobj.h"
#include "vehicle/entitytable.h"
// 0x1A7210: this=ECX, two stack arguments, ret 8.
// Shaped like the real body (src/auto/b3_traffic_traffic_003.cpp): no calls, this kept in a register,
// the vehicle type stored as a signed char and only bit 0 of the flags read.
bool CB3TrafficVehicle::Setup(int type, unsigned char a2)
{
    m_route = 0;
    m_link = 0;
    m_leader = 0;
    m_trailer = 0;
    m_type = (signed char)type;
    m_flags = 1;
    if (m_type > 5 && m_type < 11)
        m_flags = 5;
    if (a2 & 1) {
        if (g_s3)
            return false;
        m_flags |= 8;
    }
    return true;
}
// 0x15510 (matched in src/game/gameobj.cpp): this=EAX.
int CRandomGen::Next()
{
    m_a = (m_a << 16) + (m_a >> 16);
    m_a += m_b;
    m_b += m_a;
    return m_a;
}
// 0x111620 (matched in src/vehicle/entitytable.cpp): this=ESI, car=ECX.
// Shaped like the real body: car only read before the calls, this used before and after them.
void CEntityTable::AddCrashedCar(CCrashCar *car)
{
    int n = *(int *)((char *)this + 0x1CB70);
    g_s2 = (int)car + n;
    g_fp2();
    g_s3 = (int)this;
    *(int *)((char *)this + 0x1CB70) += 1;
}
#if 0
// 0x1A2B20: this and thirteen arguments, all on the stack (ret 0x38).
CB3TrafficVehicle *CB3TrafficSystem::SpawnOnLink(int type, int key0, int key1, int mask, int e2, int e3, CTrafficPath *path, float pathParam,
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
    return (CB3TrafficVehicle *)g_s2;
}
#endif

// 0x19E160 (world/distancepath): this=EAX, distance=XMM0, result XMM0.
// f39c: the real body (copied from src/world/distancepath.cpp) instead of a clobber stand-in. It is a read-only
// leaf (writes XMM0-2/ECX/EDX/EAX, no memory), which is what lets RunLink 0x1A6070 keep the random state in ESI
// across the call (the stand-in stored to g_s2 / g_sf2); older stand-in history: esc346 (XMM clobbers), esc505
// (EAX counted down: FlushLink 0x1A6A30 reloads the path from its slot).
float CDistancePath::ParamAt(float distance) const
{
    const CDistanceTable *table = m_table;
    int count = table->count;
    const CDistanceEntry *entries = table->entries;
    float frac = distance / entries[count - 1].distance;
    int i = (int)(frac * count);
    float d = (i > 0) ? entries[i - 1].distance : entries[i].distance;

    if (d > distance) {
        if (i > 0) {
            const CDistanceEntry *p = &entries[i - 1];
            do {
                if (distance > d)
                    break;
                i--;
                p--;
                d = p->distance;
            } while (i > 0);
        }
    } else {
        if (i < count) {
            const CDistanceEntry *p = &entries[i - 1];
            do {
                if (d >= distance)
                    break;
                i++;
                p++;
                d = p->distance;
            } while (i < count);
        }
    }

    if (i > 0) {
        i--;
        float span = table->entries[i].distance - table->entries[i - 1].distance;
        return (span - (d - distance)) / span + (float)i;
    }
    return 0.0f;
}

// 0x1A6070 RunLink: real body in src/world/trafficmodels.cpp since esc43 (the stand-in is gone).

// 0x19E640 (world/trafficcars): this dropped, ret 0x10.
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

void (*volatile g_glowAdd)(CGlowPool *, const RwV3d *, const CVec4 *, float, float, float);
// 0x42B00 (glowsprites.cpp): this=ECX, pos=EDX, four on the stack, ret 0x10; hands both vectors on.
void CGlowPool::Add(const RwV3d &pos, const CVec4 &dir, float a, float b, float c)
{
    CONV_STACK(dir);
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    g_glowAdd(this, &pos, &dir, a, b, c);
}

// 0x187BE0: a=EAX, b=ECX, owner/pos/vel/size on the stack (ret 0x10); the real body (src/physics/corona.cpp).
// h3d: the earlier stand-in stored a and b, so DrawLightGlow 0x1A55D0's vectors escaped (25 -> MATCH).
void __stdcall FxGlowStreak(const CVec4 *a, const CVec4 *b, SFxGlowOwner *owner, const RwV3d *pos, const CVec4 *vel, float size)
{
    float d = b->Dot(*a);
    if (d > 0.0f) {
        CVec4 dir = *vel * d;
        owner->pool.Add(*pos, dir, 400.0f, size, 0.5f);
    }
}

// p136_world
// 0x48760 (render/hudboostbar.cpp): this in EAX, result on x87. (esc258: the game's leaf body as a noinline
// stand-in, identical code to 0x48760, made PickOffset 0x1A6680 168 -> 265 then; w24a: the real leaf body now
// changes no function in this TU (0 changed, 0 lost), so the stand-in is faithful.)
extern inline __declspec(noinline) float CRandom::Float()
{
    return (float)Int() * krRandomIntToUnit;
}
