// Traffic manager (config/tu_split.csv tu 513, 0x19EBA0-0x1A6B40): lane records (CTrafficCar),
// the CTrafficWorld queues and bitmaps, and the spawn/route logic. Headers H1-H5 as world_013.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "world/trafficnet.h"
#include "core/conv.h"
#include "world/trafficnode.h"
#include "world/roadnet.h"
#include <string.h>

// ---------------------------------------------------------------------------------------------
// CTrafficCar (lane record)

// FUNCTION: 0x0019ff80
void CTrafficCar::UpdateFrame()
{
    GetFrame(pathParam, &g_trafficFrames[m_49]);
}

// FUNCTION: 0x001a0940 (NONMATCHING flags byte: original loads, ands and stores 0x4B separately in BL instead of one RMW; tried: bitfields, &= 0xE2, flags = flags & 0xE2)
void CTrafficCar::Reset()
{
    m_47 = 0xFF;
    path = 0xFF;
    behind = 0xFF;
    ahead = 0xFF;
    m_4A = 0xFF;
    m_owner = 0xFF;
    m_42 = 0xFF;
    m_43 = 0xFF;
    m_0C = -5.0f;
    m_flags &= 0xE2;
    mode = 0;
    m_38 = 0;
    m_2C = 0.0f;
    m_00 = 0.0f;
    m_04 = 0.0f;
    pathParam = 0.0f;
    m_34 = 0.0f;
    m_20 = 0.0f;
    m_1C = 0.0f;
    m_08 = 5.0f;
    m_lateral = 0.0f;
    stopDistance = -1.0f;
    m_14 = 5.0f;
    m_4D = 0;
    m_18 = 0.0f;
    m_24 = 0.0f;
    m_4C = 0;
    m_48 = 0;
    m_3C = 0xFFFF;
    m_3E = 0xFFFF;
}

// FUNCTION: 0x001a0600 (NONMATCHING this arrives in ECX instead of EAX so every register differs; g_laneCars hoisted to EBP at entry in orig; tried: CTrafficRoute vs CTrafficCar field views, peeled last-slot loop, call result used/unused)
// Removes the car from its lane: the neighbours' links, the path's nearest-car slot and every
// g_laneCars entry it occupies.
bool CTrafficRoute::Clear()
{
    CTrafficCar *self = (CTrafficCar *)this;
    CTrafficPath *path = GetTrafficPath(m_path);
    if (m_45 != 0xFF)
        g_trafficCars[self->ahead].behind = self->behind;
    if (self->behind != 0xFF)
        g_trafficCars[self->behind].ahead = self->ahead;
    else
        path->firstCar = self->ahead;
    int count = path->curve.m_table->count;
    int i = (int)m_30;
    if (i >= count)
        i = count - 1;
    for (; i >= 0; i--) {
        unsigned char *slot = &g_laneCars[path->laneBase + i];
        if (*slot != self->m_49)
            break;
        if (self->behind != 0xFF)
            *slot = self->behind;
        else
            *slot = 0xFF;
    }
    count = path->curve.m_table->count;
    int j = count - 1;
    unsigned char *last = &g_laneCars[path->laneBase + j];
    if (*last == self->m_49)
        *last = 0xFF;
    for (j--; j >= 0; j--) {
        unsigned char *slot = &g_laneCars[path->laneBase + j];
        if (*slot == self->m_49)
            *slot = slot[1];
    }
    self->behind = 0xFF;
    self->ahead = 0xFF;
    self->m_1C = 0.0f;
    return true;
}

// FUNCTION: 0x001a06f0
void CTrafficCar::Unlink()
{
    CONV_STACK_THIS();
    for (int i = 0; i < g_trafficWorld.m_data->numLights; i++) {
        CTrafficLight *light = &g_trafficWorld.m_lights[i];
        for (int lane = 0; lane < light->m_lanes->numLanes; lane++) {
            if (light->m_queued[lane] == m_49) {
                light->m_queued[lane] = 0xFF;
                return;
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------
// CTrafficWorld

// FUNCTION: 0x001a3ea0 (NONMATCHING near-miss, every loop/store sequence identical: ours pushes ebx/ebp/esi at entry where the game pushes only esi first and ebx/ebp lazily, and zeroes m_removedRing through an LEA ESI base where the game stores [eax+off] directly; tried: memset vs dword loop for the ring (loop gives ECX zero, the game uses an EDX zero), laneMask loop as i<N vs the n/i double IV (double IV matches the game))
void CTrafficWorld::Init()
{
    m_seedB = 0x02B9D6F8;
    m_seedA = (int)0xFD462907;
    m_363A0 = 0.0f;
    m_363A4 = 0;
    m_363A6 = 0;
    for (int i = 0; i < 2; i++) {
        m_363A9[i] = 0;
        m_363A7[i] = 0;
    }
    m_pendingHead = (CTrafficDriver *)m_drivers[0];
    m_363AB = 0;
    m_numPending = 0;
    m_numNodes = 0;
    m_363AE = 0;
    m_numLights = 0;
    m_363B0 = 0;
    m_363B1 = 0;
    m_363BC = 1;
    for (int i = 0; i < 254; i++) {
        CTrafficDriver *d = (CTrafficDriver *)m_drivers[i];
        if (i < 253) {
            d->m_108 = (int)(d + 1);
        } else {
            d->m_108 = 0;
            m_pendingTail = d;
        }
    }
    m_removedHead = 0;
    m_removedTail = 0;
    memset(m_removedRing, 0, sizeof(m_removedRing));
    m_routeCursor = (CTrafficCar *)m_cars[0];
    m_pad36398 = 0;
    m_removedRingPos = 0;
    for (int i = 0; i < 254; i++) {
        if (i < 253)
            ((CTrafficCar *)m_cars[i])->behind = (unsigned char)(i + 1);
    }
    for (int i = 0; i < 8; i++)
        m_freeDrivers[i] = 0;
    for (int i = 0; i < 8; i++)
        m_freeRoutes[i] = 0;
    for (int i = 0; i < 8; i++)
        m_36320[i] = 0;
    for (int r = 0; r < 6; r++) {
        m_36350[r] = 0;
        m_36356[r] = 0;
        m_3635C[r] = 0;
        for (int i = 0; i < 254; i++) {
            m_racerDist[r][i] = 0.0f;
            m_racerFlag[r][i] = 0;
        }
        memset(m_36218[r], 0, sizeof(m_36218[r]));
        memset(m_362AE[r], 0, sizeof(m_362AE[r]));
    }
    m_laneMask = g_trafficLaneMask;
    m_36340 = 0;
    for (int n = 0x3E80, i = 0; n; n--, i++)
        m_laneMask[i] = 0xFF;
    memset(g_edgeBits, 0, 4000);
}

// FUNCTION: 0x001a30b0
unsigned char CTrafficWorld::RandomLane()
{
    m_seedA = (m_seedA << 16) + (m_seedA >> 16);
    m_seedA += m_seedB;
    m_seedB += m_seedA;
    unsigned char r = (unsigned)m_seedA % 3;
    switch (r) {
    case 0:
        return m_laneChoice[0];
    case 1:
        return m_laneChoice[1];
    }
    return m_laneChoice[2];
}

// FUNCTION: 0x001a38f0 (NONMATCHING null case should be an in-line ret before the pushes (jne/ret); mine jumps to the shared epilogue; tried: early return, if-body, else-return)
void CTrafficWorld::PopPending()
{
    CTrafficDriver *d = m_pendingHead;
    if (d != 0) {
        m_pendingHead = (CTrafficDriver *)d->m_108;
        d->m_108 = 0;
        SetSlotBit(m_freeDrivers, d->m_index);
        m_numPending++;
        d->m_174 |= 1;
        if (m_pendingHead == 0)
            m_pendingTail = 0;
    }
}

// FUNCTION: 0x001a3a10 (NONMATCHING same early ret layout as PopPending; Reset call is a stand-in)
void CTrafficWorld::AdvanceRouteCursor()
{
    if (m_routeCursor != 0) {
        m_routeCursor = GetTrafficCar(m_routeCursor->behind);
        CTrafficCar *c = m_routeCursor;      // placeholder: the call returns the cursor's old route
        c->Reset();
        SetSlotBit(m_freeRoutes, c->m_49);
        c->m_flags |= CARFLAG_FREE;
    }
}

// FUNCTION: 0x001a4150 (NONMATCHING bit test: original loads the byte first into AL and tests with TEST AL,DL / SETNE; mine folds the load into AND DL,[mem] + NEG/SBB; tried: 8 shapes of char/int mask)
bool CTrafficWorld::TestEdgeBit(int side, unsigned short index)
{
    CONV_STACK(side);
    CONV_STACK(index);
    if (m_hasEdgeBits == 0)
        return false;
    unsigned char bits = g_edgeBits[index >> 2];
    int bit = (index % 4) * 2 + (side == 0);
    return (bits & (unsigned char)(1 << bit)) != 0;
}

// FUNCTION: 0x001a3970
void CTrafficWorld::ReleaseCar(CTrafficDriver *car, bool restart)
{
    if (g_trafficFrozen2)
        QueueRemoved(car);
    else
        QueuePending(car);
    if ((!(car->m_174 & 4) || car->m_type == 8) && !(car->m_174 & 2) && restart)
        RestartDriver(&g_driverMgr, car);
    car->m_10c = 0;
    car->m_trailer = 0;
    ClearSlotBit(m_freeDrivers, car->m_index);
    car->m_174 &= ~1;
}

// FUNCTION: 0x001a3a80 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
void CTrafficWorld::FreeRoute(CTrafficCar *route)
{
    route->Reset();
    route->behind = m_routeCursor->m_49;
    m_routeCursor = route;
    ClearSlotBit(m_freeRoutes, route->m_49);
    route->m_flags &= ~CARFLAG_FREE;
}

// FUNCTION: 0x001a41a0
void CTrafficWorld::QueuePending(CTrafficDriver *d)
{
    if (m_pendingHead == 0) {
        m_pendingHead = d;
        m_pendingTail = d;
        d->m_108 = 0;
    } else {
        m_pendingTail->m_108 = (int)d;
        d->m_108 = 0;
        m_pendingTail = d;
    }
    m_numPending--;
}

// FUNCTION: 0x001a41f0
void CTrafficWorld::QueueRemoved(CTrafficDriver *d)
{
    if (m_removedHead == 0) {
        m_removedHead = d;
        m_removedTail = d;
        d->m_108 = 0;
    } else {
        m_removedTail->m_108 = (int)d;
        d->m_108 = 0;
        m_removedTail = d;
    }
    m_removedRing[m_removedRingPos] = 0x78;
    if (++m_removedRingPos >= 0x20)
        m_removedRingPos = 0;
}

// FUNCTION: 0x001a46b0
int CompareByFloat4(const void *a, const void *b)
{
    float x = ((const float *)a)[1];
    float y = ((const float *)b)[1];
    if (y > x)
        return -1;
    return 1;
}

// FUNCTION: 0x001a46d0
int CompareByKeyByte9(const void *a, const void *b)
{
    char x = ((const char *)a)[9];
    char y = ((const char *)b)[9];
    return (x >= y) ? 1 : -1;
}

// ---------------------------------------------------------------------------------------------
// r1_world additions

// 0x004D2408 (pairs) / 0x004D2A08: lookup of a lane value by a two-word key.
extern CRoadNetwork g_roadNet;               // 0x006137E0's network view (this is dropped by FindLinkAfter)
extern unsigned char g_trafficFrozenFlag;    // 0x00752D80
extern const float kTrafficFixedStep;        // 0x003B1770
extern int g_laneKeys[128][2];
extern int g_laneValues[128];

// FUNCTION: 0x001a2860
void CTrafficWorld::SetLaneByKey(int keyA, int keyB, int slot)
{
    CONV_STACK_THIS();
    CONV_STACK(keyA);
    CONV_STACK(keyB);
    CONV_STACK(slot);
    for (int i = 0; i < 128; i++) {
        if (keyA == g_laneKeys[i][0] && keyB == g_laneKeys[i][1]) {
            ((int *)this)[0x34420 / 4 + slot] = g_laneValues[i];
            return;
        }
    }
}

// FUNCTION: 0x001a5f40
unsigned __int64 CRoadNode::GetTypeInfo()
{
    const unsigned __int64 *t = (const unsigned __int64 *)g_trafficWorld.m_data;
    unsigned char f = m_links->m_flags;
    if (f & 1)
        return t[0];
    if (f & 2)
        return t[1];
    if (f & 4)
        return t[2];
    if (f & 8)
        return t[3];
    if (f & 0x10)
        return t[4];
    return 0;
}

// FUNCTION: 0x001a5f90
unsigned char CSpawnWeights::Pick()
{
    int sum = 0;
    unsigned r = g_trafficRandom.Int() % 100;
    unsigned char i = 0;
    do {
        sum += weight[i];
        if ((int)r <= sum)
            return i;
        i++;
    } while (i < 8);
    return i;
}

// FUNCTION: 0x001a5d70
void CRoadNode::Clear()
{
    for (int i = 0; i < 4; i++) {
        m_00[i] = 0;
        m_times[i] = 0;
        m_tables[i] = 0;
        m_110[i] = 0;
        m_30[i] = 0;
        for (int j = 0; j < 7; j++)
            m_9c[i][j] = 0;
    }
    m_links = 0;
}

// FUNCTION: 0x001a4420
// Found by tools/permuter.py: the dst->row alias (tmp2/tmp0) is what makes the row stores use the folded
// [ecx+eax+0x7D0] addressing before the dst lea, as the original does.
void AddDriverToBatch(CTrafficDriver *driver, int id, CDriverBatch *batch)
{
    CVec4 t;
    t.v = driver->m_matrix.row[0].v;
    CMatrix3 *dst = &batch->matrices[batch->count];
    CMatrix3 *tmp2 = dst;
    CVec4 *tmp0 = tmp2->row;
    dst->row[0].v = t.v;
    t.v = driver->m_matrix.row[1].v;
    dst->row[1].v = t.v;
    t.v = driver->m_matrix.row[2].v;
    tmp0[2].v = t.v;
    batch->ids[batch->count] = id;
    batch->count++;
}

// FUNCTION: 0x001a6610
bool CRoadNode::CanUse(int link, int side, int point)
{
    int index = m_links->path[link];        // an int table: the 0xFF test is a full-width compare
    CTrafficPath *path = (index == 0xFF) ? 0 : &g_trafficPaths[index];
    if (point >= path->curve.m_table->count)
        return false;
    if (point == 0 && m_scripted)
        return true;
    if (g_trafficWorld.TestEdgeBit(side, (unsigned short)(path->laneBase + point)))
        return false;
    return true;
}

// FUNCTION: 0x001a6860
CDistanceTable *CRoadNode::NextTable(int base, unsigned char offset, bool minus, unsigned char *outCursor)
{
    int i = minus ? base - offset : base + offset;
    if (m_tables[i]->count <= 0) {
        *outCursor = 0xFF;
        return 0;
    }
    *outCursor = m_cursor[i];
    m_cursor[i]++;
    m_cursor[i] = m_cursor[i] % m_tables[i]->count;
    if (m_tables[i] == 0)
        *outCursor = 0xFF;
    return m_tables[i];
}

// FUNCTION: 0x001a0b00
void UpdateLaneLink(CPathLanes *path, int offset, CTrafficCar *car)
{
    if (car->m_flags & CARFLAG_PENDING_LINK)
        return;
    for (int i = 0; i < path->numLanes; i++) {
        const CLaneEntry *entry = &g_laneEntries[path->lane[i]];
        if (entry->info->key == (int)car->pathParam + 4 + offset) {
            if (CarCheckLane(car, car->m_4D, &car->m_4C, &car->m_48, entry))
                car->m_flags |= CARFLAG_PENDING_LINK;
            else
                car->m_flags &= ~CARFLAG_PENDING_LINK;
            return;
        }
    }
}

// FUNCTION: 0x001a5dc0
float CRoadNode::RandomTime(int group, int slot, float add)
{
    unsigned u = g_trafficRandom.Int();
    float base = 60.0f / m_times[group][slot];
    float r = (float)u * kRandScale - 0.5f;
    float jitter = (r + r) * base;          // a separate statement stops the compiler factoring base out
    return jitter * 0.3f + base + add;
}

// FUNCTION: 0x001a6590
int CRoadNode::PickSlot(int group, float scale)
{
    unsigned r = g_trafficRandom.Int();
    float limit = (float)r * kRandScale * scale;
    float sum = 0.0f;
    for (int i = 0; i < 6; i++) {
        if (i == 11)
            continue;
        sum += m_times[group][i];
        if (sum > limit)
            return i;
    }
    return 1;
}

// FUNCTION: 0x001a5fe0
void CRoadNode::StepLinks(int a, int b)
{
    CONV_STACK_THIS();
    for (int k = 0; k < m_links->numLinks; k++) {
        int index = m_links->path[k];
        CTrafficPath *path = (index == 0xFF) ? 0 : &g_trafficPaths[index];
        int pos = m_links->point[k];
        int outPoint, outPos;
        if (!g_roadNet.FindLinkAfter((const CJunction *)path, pos, &outPoint, &outPos))
            outPos = path->curve.m_table->count - 1;
        RunLink(k, this, pos, outPos, 0, a, b, 0);
    }
}

// FUNCTION: 0x001a5880
// Found by tools/permuter.py: the frozen-flag step is an if/else that repeats the whole AdvanceLink call. A
// ternary argument evaluates the branch first and pushes `this` after the join; the original pushes it before.
void CRoadNode::UpdateLinks(bool all, int a, int b, float c, bool flag)
{
    if (all) {
        for (int i = 0; i < m_links->numLinks; i++) {
            if (g_trafficFrozenFlag) {
                AdvanceLink(this, i, kTrafficFixedStep);
            } else {
                AdvanceLink(this, i, c);
            }
        }
    } else if (m_scripted || !flag) {
        for (int i = 0; i < m_links->numLinks; i++) {
            StepLink(i, a, b, c);
        }
    }
}

// ---------------------------------------------------------------------------------------------
// p84_world

#include "physics/corona.h"
extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)

extern SFxGlowOwner g_fxGlowOwner;                      // 0x005A9A00 (the corona effects object)

// FUNCTION: 0x001a4490
int FindDriverInBatch(const float *pos, CDriverBatch *batch)
{
    int i = 0;
    if (batch->count > 0) {
        float x = pos[0];
        float z = pos[2];
        do {
            const CMatrix3 *m = &batch->matrices[i];
            CVec4 r;
            r.v = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(m->row[0].v, _mm_load1_ps(&x)),
                                        _mm_mul_ps(m->row[1].v, _mm_load1_ps(&z))), m->row[2].v);
            if (!(r.x < 0.0f) && !(r.y < 0.0f) && !(r.z < 0.0f) && !(r.w < 0.0f))
                return batch->ids[i];
            i++;
        } while (i < batch->count);
    }
    return -1;
}

// FUNCTION: 0x001a55d0 (NONMATCHING same instructions, but XMM/GPR homes and the scheduling of the stack-arg loads differ (orig loads origin after the -1 splat, vel in ECX/size in EAX); tried: t reuse for size, Vec4Add/Sub helpers, operator*, pos-first order, separate size local)
void CGlowModelRef::Streak(int i, const CVec4 *origin, const CVec4 *vel, const CTrafficRacer *racer)
{
    float t = -1.0f;
    const CGlowPoint *pt = &model->points[i];
    CVec4 up;
    up.v = _mm_mul_ps(pt->up.v, _mm_load1_ps(&t));
    CVec4 pos;
    pos.v = _mm_add_ps(pt->pos.v, origin->v);
    CVec4 diff;
    diff.v = _mm_sub_ps(pos.v, racer->pos.v);
    t = diff.NormaliseLength() * 0.004f + 1.5f;
    FxGlowStreak(&diff, &up, &g_fxGlowOwner, (const RwV3d *)&pos, vel, t);
}

// FUNCTION: 0x001a0f50
float TrafficCarGap(const CTrafficCar *self, const CTrafficCar *other)
{
    CVec4 d;
    d.v = _mm_sub_ps(g_trafficFrames[self->m_49].m.row[3].v, g_trafficFrames[other->m_49].m.row[3].v);
    float gap = self->m_0C - other->m_08 + d.Length();
    if (gap < 0.0f)
        gap = 0.0f;
    unsigned char type = self->m_4D;
    if (type == 3 || type == 5)
        gap -= 1.5f;
    else if (type == 4)
        gap -= 3.5f;
    return gap;
}

// FUNCTION: 0x001a33b0
bool CTrafficWorld::StepLaneChoice(int value, int idx)
{
    struct SSeg { int m_00, lo, hi, m_0C, m_10, m_14; };
    struct SSegData { char m_pad[0xA4]; SSeg *segs; int numSegs; };
    unsigned char &cur = ((unsigned char *)this)[0x363A7 + idx];
    SSegData *d = (SSegData *)m_data;
    unsigned char b = cur;
    SSeg *s = &d->segs[b];
    if (b == d->numSegs - 1 && value == 0) {
        cur = 0;
        return true;
    }
    if (b == 0 && value == d->segs[d->numSegs - 1].hi) {
        cur = (unsigned char)(d->numSegs - 1);
        return true;
    }
    if (value > s->hi) {
        cur = b + 1;
        return true;
    }
    if (value < s->lo) {
        cur = b - 1;
        return true;
    }
    return false;
}

// FUNCTION: 0x0019f3b0 (NONMATCHING near-miss: Clear call is this=ECX in our src vs EAX in orig (unmatched callee); g_laneCars index added as (laneBase+i)+lane where orig does (lane+laneBase)+i; i computed after the path lookup (orig before, with the lane spill first); push order of Place args; tried: lane local vs global, dec-before-store, do-while ancestor walk, row local, (lane+laneBase)[i])
bool CTrafficCar::SettleOnLane()
{
    CTrafficPath *p = GetTrafficPath(path);
    unsigned char *lane = g_laneCars;
    int i = (int)pathParam;
    int count = p->curve.m_table->count;
    if (i >= count)
        i = count - 1;
    unsigned char c = (lane + p->laneBase)[i];
    if (c == m_49)
        return true;
    if (c == TRAFFICCAR_NONE) {
        for (; i >= 0; i--) {
            unsigned char *slot = &(lane + p->laneBase)[i];
            if (*slot != TRAFFICCAR_NONE)
                break;
            *slot = m_49;
        }
        return true;
    }
    CTrafficCar *occ = &g_trafficCars[c];
    bool found = false;
    unsigned char k = m_49;
    if (k != TRAFFICCAR_NONE) {
        do {
            CTrafficCar *x = &g_trafficCars[k];
            if (k == c)
                found = true;
            k = x->behind;
        } while (k != TRAFFICCAR_NONE);
    }
    if (found) {
        if (pathParam > occ->pathParam) {
            float speed = occ->m_2C;
            ((CTrafficRoute *)occ)->Clear();
            SettleOnLane();
            ((CTrafficRoute *)occ)->Place(occ->mode, GetTrafficPath(occ->path), occ->pathParam, occ->m_34);
            occ->m_2C = speed;
            return true;
        }
        for (; i >= 0; i--) {
            unsigned char *slot = &(lane + p->laneBase)[i];
            if (*slot != occ->m_49)
                break;
            *slot = m_49;
        }
    } else if (occ->pathParam > pathParam) {
        float speed = m_2C;
        ((CTrafficRoute *)this)->Clear();
        ((CTrafficRoute *)this)->Place(mode, p, pathParam, m_34);
        m_2C = speed;
    }
    return true;
}

// FUNCTION: 0x0019fec0
float TrafficCarJitter(const CTrafficCar *car)
{
    if (car->m_1C < -0.1f || car->m_1C > 0.1f)
        return car->m_1C;
    unsigned u = g_trafficRandom.Int();
    float r = (float)u * g_breakerRandScale * 5.0f - 2.0f;
    return ClampF(r, -0.15f, 0.12f);
}

// FUNCTION: 0x001a1000 CarCheckLane (NONMATCHING same ops; orig keeps p0 in XMM0 (copied to XMM2) and the 0.01 constant in XMM1, ours p0 in XMM1 and the constant in XMM2; tried: *= vs a = a * p, p0 + p1 order, const float local, if/else chain)
bool __stdcall CarCheckLane(CTrafficCar *car, int v, unsigned char *p4c, unsigned char *p48, const CLaneEntry *entry)
{
    float r = (float)g_trafficRandom.Int() * g_breakerRandScale;
    const int *tbl = *(const int **)entry;
    float p0 = (float)tbl[v - 1] * 0.01f;
    if (r < p0) {
        car->m_24 = car->m_24 * p0;
        *p48 = 0;
        return false;
    }
    float p1 = (float)tbl[v + 5] * 0.01f;
    if (r < p1 + p0) {
        car->m_24 = car->m_24 * p1;
        *p48 = 1;
        *p4c = 1;
        return true;
    }
    car->m_24 = (float)tbl[v + 11] * 0.01f * car->m_24;
    *p48 = 1;
    *p4c = 0;
    return true;
}

// ---------------------------------------------------------------------------------------------
// p136_world

static __forceinline CTrafficPath *LinkPath(int index)
{
    return (index == 0xFF) ? 0 : &g_trafficPaths[index];
}

// FUNCTION: 0x001a2770 (NONMATCHING one dead `add eax,ebx` (entry pointer) left before the call, +2 bytes; everything else identical; tried: entry ref, key locals, int-indexed keys, while loop)
void CTrafficWorld::SetLanesFromData()
{
#define DATA ((CTrafficDataEx *)m_data)
    int slot = 0;
    for (; slot < ((signed char *)this)[0x34450] - DATA->numFixed; slot++)
        SetLaneByKey(DATA->tables[0].entries[slot].keyA, DATA->tables[0].entries[slot].keyB, slot);
    if (DATA->numFixed) {
        if (DATA->fixedMask & 1) {
            SetLaneByKey(DATA->fixedKeys[0][0], DATA->fixedKeys[0][1], slot);
            slot++;
        }
        if (DATA->fixedMask & 2) {
            SetLaneByKey(DATA->fixedKeys[1][0], DATA->fixedKeys[1][1], slot);
            slot++;
        }
        if (DATA->fixedMask & 4) {
            SetLaneByKey(DATA->fixedKeys[2][0], DATA->fixedKeys[2][1], slot);
            slot++;
        }
        if (DATA->fixedMask & 8) {
            SetLaneByKey(DATA->fixedKeys[3][0], DATA->fixedKeys[3][1], slot);
            slot++;
        }
        if (DATA->fixedMask & 0x10)
            SetLaneByKey(DATA->fixedKeys[4][0], DATA->fixedKeys[4][1], slot);
    }
#undef DATA
}

// FUNCTION: 0x001a5790 (NONMATCHING this lands on the stack (ret 0xC, EBP) instead of EDI, loop IVs/spills allocated differently; tried: flat float index, base IV, pointer walk, early return, do-while with copied t/zero)
void CRoadNode::RefreshTimes(float t, bool onlyDue)
{
    if (m_scripted || !g_trafficFrozen) {
        for (int g = 0; g < m_links->numLinks; g++) {
            for (int slot = 1; slot < 7; slot++) {
                if (m_times[g][slot] > 0.0f) {
                    float *cell = &((float *)this)[0x27 + g * 7 + slot];
                    if (slot < 6) {
                        if (onlyDue) {
                            if (t >= *cell)
                                *cell = RandomTime(g, slot, t);
                        } else {
                            *cell = RandomTime(g, slot, t);
                        }
                    } else {
                        *cell = t;
                    }
                }
            }
        }
    }
}

// FUNCTION: 0x001a5c70
void __stdcall AdvanceLink(CRoadNode *node, int link, float t)
{
    CLinkSchedule *sch = (CLinkSchedule *)node->m_30[link];
    if (sch && node->m_110[link] < sch->numReady) {
        CLinkEvent *ev = &sch->events[node->m_110[link]];
        if (ev->time <= t) {
            int mask = (ev->type != 4) - 1 & 0xB;
            float nodeValue = *(float *)node->m_00[link];
            int index = node->m_links->path[link];
            float p = LinkPath(index)->curve.ParamAt(sch->t);
            g_trafficWorld.SpawnOnLink(ev->type, ev->key[0], ev->key[1], mask, ev->m_08, ev->m_0C, LinkPath(index), p,
                                       nodeValue, node->m_times[link][ev->type], ev->arg[0], ev->arg[1], ev->arg[2]);
            node->m_110[link]++;
        }
    }
}

// FUNCTION: 0x001a6a30 (NONMATCHING node/link arrive in EDX/ECX and the loop schedule differs (orig spills the mask early, type in EDI, path/ParamAt arg order); tried: int/uchar type locals, mask/type order, do-while, ParamAt hoisted)
void __stdcall FlushLink(CRoadNode *node, int link)
{
    CLinkSchedule *sch = (CLinkSchedule *)node->m_30[link];
    if (sch) {
        int index = node->m_links->path[link];
        CTrafficPath *path = LinkPath(index);
        float nodeValue = *(float *)node->m_00[link];
        for (int i = 0; i < sch->numAll; i++) {
            CLinkEvent *ev = &sch->events[i];
            int mask = (ev->type != 4) - 1 & 0xB;
            g_trafficWorld.SpawnOnLink(ev->type, ev->key[0], ev->key[1], mask, ev->m_08, ev->m_0C, path,
                                       path->curve.ParamAt(ev->param), nodeValue, node->m_times[link][ev->type],
                                       ev->arg[0], ev->arg[1], ev->arg[2]);
        }
        node->m_110[link] = sch->numAll;
    }
}

// FUNCTION: 0x001a5e30
CSpawnEntry *PickSpawnEntry(int kind)
{
    CTrafficDataEx *d = (CTrafficDataEx *)g_trafficWorld.m_data;
    CSpawnEntry *list;
    int count;
    int modulus;
    volatile int unset;                            // read uninitialised by the default case, as in the game
    switch (kind) {
    case 1:
        list = d->tables[0].entries; count = d->tables[0].count; modulus = d->tables[0].modulus;
        break;
    case 2:
        list = d->tables[1].entries; count = d->tables[1].count; modulus = d->tables[1].modulus;
        break;
    case 5:
        list = d->tables[2].entries; count = d->tables[2].count; modulus = d->tables[2].modulus;
        break;
    case 3:
        list = d->tables[3].entries; count = d->tables[3].count; modulus = d->tables[3].modulus;
        break;
    case 4:
        list = d->tables[4].entries; count = d->tables[4].count; modulus = d->tables[4].modulus;
        break;
    case 11:
        list = d->tables[5].entries; count = d->tables[5].count; modulus = d->tables[5].modulus;
        break;
    default:
        list = (CSpawnEntry *)unset; count = unset; modulus = unset;
        break;
    }
    if (count == 1)
        return list;
    int r = (int)(g_trafficRandom.Int() % (unsigned)modulus);
    int sum = 0;
    for (int i = 0; i < count; i++) {
        sum += list[i].weight;
        if (r <= sum)
            return &list[i];
    }
    return 0;
}

// One point of a traffic path's lane table (0x12 bytes, CDistanceTable::m_08): per side (0..3) the
// offset into the next path and which path it leads to.
struct CLanePoint
{
    unsigned short offset[4];           // +0x00
    char           m_pad08[4];
    unsigned char  link[4];             // +0x0C index into g_trafficPaths, 0xFF = none
    char           m_pad10[2];
};
typedef char CheckSize_CLanePoint[sizeof(CLanePoint) == 0x12 ? 1 : -1];

// FUNCTION: 0x001a0750 (NONMATCHING instruction stream equivalent, same shape (walking pointer p, separate points[idx] check), but register homes/spills differ: orig count=EBX, points=EBP, p=ESI, side=EDI, isLast kept in AL, frame is push ecx; mine spills count/isLast/cur (sub esp,8) and keeps side in EBP; tried: ptr-walk vs indexed, HasLaneLink helper (setne materialised), inline check, cur as ushort)
// Finds the first point (searching down from the car's position) of the lane table where this lane joins
// another path; *link receives that path, *dist and *pos the offset into it and the point's position.
bool CTrafficRoute::FindLink(CTrafficPath **link, float *dist, float *pos, unsigned char lane, bool keep)
{
    CTrafficPath *path = GetTrafficPath(m_path);
    unsigned cur = (unsigned)m_30;
    int end = keep ? cur + 1 : (m_48 > 1 ? cur + 1 : cur + 3);
    CDistanceTable *table = path->curve.m_table;
    int count = table->count;
    unsigned short last = (unsigned short)end;
    if (last >= count)
        last = (unsigned short)(count - 1);
    int side;
    if (lane)
        side = keep ? 0 : 2;
    else
        side = keep ? 1 : 3;
    CLanePoint *points = (CLanePoint *)table->m_08;
    CLanePoint *p = &points[last];
    for (int i = last; i >= (unsigned short)cur; i--, p--) {
        bool isLast = i >= count - 1;
        int idx = (unsigned short)i;
        if (idx >= count || idx < 0 || points[idx].link[side] == 0xFF)
            continue;
        unsigned char l = p->link[side];
        unsigned short w = p->offset[side];
        if (keep) {
            if (l == 0xFF)
                continue;
            *link = &g_trafficPaths[l];
            if (w == 0) {
                *dist = 0.0f;
                *pos = (float)i + 1.0f;
            } else {
                *dist = (float)w - 1.0f;
                *pos = (float)i;
            }
            return true;
        }
        if (l == 0xFF)
            continue;
        *link = &g_trafficPaths[l];
        if (!isLast) {
            *pos = (float)i;
            *dist = (float)w;
            return true;
        }
        unsigned short back = (unsigned short)(i - cur - 1);
        if (back > 4)
            back = 4;
        *pos = (float)(i - back);
        if (w > back)
            *dist = (float)(w - back);
        else
            *dist = 0.0f;
        return true;
    }
    return false;
}

// FUNCTION: 0x001a03f0 (NONMATCHING body shape right (Min out of line, ClampF inlined into the dead arg slots, same branches) but register homes differ: orig laneCars=EBX, path=EBP, idx=EDI; mine idx=EBX, laneCars=EBP, path=EDI plus a 0xFF constant in DL and a spill of laneCars; tried: inline_depth(0)+forceinline ClampF, hand-asm clamp, idx-before-laneCars, no CONV_STACK(path), path copy local, selfIdx local, ahead locals)
// Puts the car on the lane of `path` at path parameter `param` (lateral offset `offset`) and links it into
// the lane's car list, ordered by path parameter.
bool CTrafficRoute::Place(int mode, CTrafficPath *path, float param, float offset)
{
    CONV_STACK(path);
    unsigned char *laneCars = g_laneCars;
    CTrafficCar *self = (CTrafficCar *)this;
    int idx = (int)param;
    self->mode = (unsigned char)Min(mode, 2);
    self->pathParam = param;
    self->m_34 = ClampF(offset, 0.2f, 0.8f);
    self->path = path->m_47;
    self->m_flags |= 0x10;
    CDistanceEntry *entries = path->curve.m_table->entries;
    CDistanceEntry *entry = &entries[idx];
    if (idx > 0)
        self->m_20 = entry->distance - entry[-1].distance;
    else
        self->m_20 = entry->distance;
    self->m_2C = self->m_00 * 0.44704f;
    unsigned char c = laneCars[path->laneBase + idx];
    if (c != 0xFF) {
        CTrafficCar *other = &g_trafficCars[c];
        if (other->pathParam >= self->pathParam) {
            unsigned char next = other->ahead;
            self->ahead = next;
            if (next != 0xFF)
                g_trafficCars[next].behind = self->m_49;
            self->behind = other->m_49;
            other->ahead = self->m_49;
            for (int j = idx; j >= 0; j--) {
                unsigned char *slot = &laneCars[path->laneBase + j];
                if (*slot != other->m_49)
                    break;
                *slot = self->m_49;
            }
            return true;
        }
        while (self->pathParam > other->pathParam) {
            if (other->behind == 0xFF)
                goto noCar;
            other = &g_trafficCars[other->behind];
        }
        unsigned char next = other->ahead;
        if (next != 0xFF) {
            self->ahead = next;
            g_trafficCars[next].behind = self->m_49;
        } else {
            self->ahead = 0xFF;
        }
        self->behind = other->m_49;
        other->ahead = self->m_49;
        return true;
    }
noCar:
    if (path->firstCar != 0xFF) {
        self->ahead = path->firstCar;
        g_trafficCars[path->firstCar].behind = self->m_49;
    }
    path->firstCar = self->m_49;
    for (int j = idx; j >= 0; j--) {
        unsigned char *slot = &laneCars[path->laneBase + j];
        if (*slot != 0xFF)
            break;
        *slot = self->m_49;
    }
    return true;
}


// ---------------------------------------------------------------------------------------------
// Per-frame update of the traffic world's road sections (called from CB3World::Prepare, 0x1AA5C1).

// What the world's m_data (+0x00) points to for the section table (the level's traffic description).
struct CTrafficSection                  // 0x18 bytes
{
    int            m_00;
    int            lo;                  // +0x04 first value (a racer's section key) in the section
    int            hi;                  // +0x08 last value in the section
    char           m_pad0C[4];
    unsigned char *nodes;               // +0x10 indices into the world's nodes
    unsigned char  numLinks;            // +0x14
    unsigned char  numNodes;            // +0x15
    char           m_pad16[2];
};
struct CTrafficSections
{
    char              m_pad00[0xA4];
    CTrafficSection  *sections;         // +0xA4
    int               numSections;      // +0xA8 (read as a dword by the loop, as a byte by the neighbours)
};
// One 6-byte lane point of a section's list (read by 0x1A3470).
struct CLaneSpan
{
    short a, b;                         // +0x00, +0x02
    unsigned char path;                 // +0x04
    unsigned char kind;                 // +0x05
};

// The world as 0x1A28B0 reads it: the node array at +0x04 (0x118 bytes each) and the per-racer section state.
struct CTrafficWorldView
{
    CTrafficSections *m_data;           // +0x00
    CRoadNode         m_nodes[1];       // +0x04
    char              m_pad11C[0x363A7 - 0x11C];
    unsigned char     m_section[2];     // +0x363A7 per local racer: the section it is in
    unsigned char     m_spansLeft[2];   // +0x363A9 per local racer: spans still to step
    char              m_pad363AB[2];
    unsigned char     m_numNodes;       // +0x363AD
    char              m_pad363AE[0x363B7 - 0x363AE];
    unsigned char     m_stepMode;       // +0x363B7
    unsigned char     m_flushMode;      // +0x363B8
    char              m_pad363B9[0x363BB - 0x363B9];
    unsigned char     m_active;         // +0x363BB
};

// 0x1A3470 (not decompiled): span in EAX, then four stack arguments (ret 0x10).
void __stdcall StepLaneSpan(const CLaneSpan *span, CTrafficWorldView *world, int a, int b, int racer);

// A local racer's object: slot 6 gives the key matched against the sections' [lo, hi].
struct CRacerSlot6
{
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual int GetSectionKey();
};
extern int g_numLocalRacers;            // 0x0073A1C0
extern char g_racers[];                 // 0x0073A1D0 (0x27E0 bytes each)

// FUNCTION: 0x001a28b0 (NONMATCHING structure right (the three branches, section search, RefreshTimes/StepLinks/FlushLink loops, 3-section StepLaneSpan loop) but frame is 0x10 vs 0x14 and register homes differ: orig keeps the racer pointer in a stack slot and the section list/iterator in [esp+0x18..0x20], mine spills the iterator to [esp+0x14] and re-loads EDI; callees RefreshTimes (0x1A5790, wrong convention: orig this=EDI, ret 8) and StepLaneSpan stand-in add noise; tried: sec local vs list[0] iterator, int vs byte section count)
void __stdcall UpdateTrafficSections(CTrafficWorldView *world, int a, int b)
{
    if (!world->m_active)
        return;
    if (world->m_flushMode) {
        for (int i = 0; i < world->m_numNodes; i++) {
            CRoadNode *node = &world->m_nodes[i];
            for (int link = 0; link < node->m_links->numLinks; link++)
                FlushLink(node, link);
        }
        return;
    }
    if (world->m_stepMode) {
        for (int i = 0; i < world->m_numNodes; i++)
            world->m_nodes[i].StepLinks(a, b);
        return;
    }
    char *racer = g_racers;
    for (int r = 0; r < g_numLocalRacers; r++, racer += 0x27E0) {
        int key = ((CRacerSlot6 *)racer)->GetSectionKey();
        CTrafficSection *list[3];
        int count = world->m_data->numSections;
        int k = 0;
        if (count > 0) {
            list[0] = world->m_data->sections;
            for (; k < count; k++, list[0]++) {
                if (key > list[0]->hi || key < list[0]->lo)
                    continue;
                world->m_section[r] = (unsigned char)k;
                break;
            }
        }
        CTrafficSection *sec = list[0];
        for (unsigned char n = 0; n < sec->numNodes; n++)
            world->m_nodes[sec->nodes[n]].RefreshTimes(0.0f, false);
        unsigned char cur = world->m_section[r];
        unsigned char prev, prev2;
        if (cur == 0) {
            prev = (unsigned char)world->m_data->numSections - 1;
            prev2 = (unsigned char)world->m_data->numSections - 2;
        } else if (cur == 1) {
            prev = cur - 1;
            prev2 = (unsigned char)world->m_data->numSections - 1;
        } else {
            prev = cur - 1;
            prev2 = cur - 2;
        }
        list[1] = &world->m_data->sections[prev];
        list[2] = &world->m_data->sections[prev2];
        for (int m = 0; m < 3; m++) {
            CTrafficSection *s = list[m];
            world->m_spansLeft[r] = s->numLinks;
            if (s->numLinks > 0) {
                do {
                    StepLaneSpan(&((CLaneSpan *)s->m_00)[world->m_spansLeft[r] - 1], world, a, b, r);
                } while (--world->m_spansLeft[r] > 0);
            }
        }
    }
}

// The inlined copy of TestEdgeBit (0x1A4150) in UpdateRacerSection.
static __forceinline bool EdgeBitSet(const CTrafficWorld *tw, int side, unsigned short index)
{
    if (tw->m_hasEdgeBits == 0)
        return false;
    unsigned char bits = g_edgeBits[index >> 2];
    int bit = (index % 4) * 2 + (side == 0);
    return (bits & (unsigned char)(1 << bit)) != 0;
}

// FUNCTION: 0x001a3110 (NONMATCHING structure/branches/callees equivalent (StepLaneChoice, node loops, UpdateLinks, span loop, inlined edge-bit test), but homes differ: the game keeps world in EBP and the section in EDI, ours world=EDI and section=EBP; frame is push ecx + 4-byte local in the game vs sub esp,0xc; RefreshTimes (0x1A5790) is a NONMATCHING callee with the wrong convention (game: this=EDI); tried: key as ushort vs int (int right), CONV_STACK(world), ternary vs if/else for the span position (if/else right), hand-inlined EdgeBitSet vs call, sec declared early)
// 0x1A1... caller: CB3TrafficSystem::Update (0x1A26EC), per local racer idx: key = the racer's section key (ECX), t on the stack.
// Steps the racer's section when StepLaneChoice says it moved, otherwise works through the current section's lane spans.
void __stdcall UpdateRacerSection(int key, CTrafficWorldView *world, float t, int idx)
{
    CONV_STACK(world);
    CTrafficWorld *tw = (CTrafficWorld *)world;
    unsigned char prev = world->m_section[idx];
    CTrafficSection *sec;
    if (tw->StepLaneChoice(key, idx)) {
        CTrafficSections *data = world->m_data;
        if (prev != data->numSections - 1 && prev != 0)
            tw->m_363BC = prev < world->m_section[idx];
        else if (world->m_section[idx] == 0 || world->m_section[idx] == 1)
            tw->m_363BC = 1;
        else
            tw->m_363BC = 0;
        sec = &data->sections[world->m_section[idx]];
        world->m_spansLeft[idx] = sec->numLinks;
        for (unsigned char n = 0; n < sec->numNodes; n++) {
            CRoadNode *node = &world->m_nodes[sec->nodes[n]];
            if (!(node->m_links->m_pad0C & 2))
                node->RefreshTimes(t, true);
        }
        return;
    }
    sec = &world->m_data->sections[world->m_section[idx]];
    unsigned char *left = &world->m_spansLeft[idx];
    if (*left > 0) {
        StepLaneSpan(&((const CLaneSpan *)sec->m_00)[*left - 1], world, 0, 0, idx);
        --*left;
        return;
    }
    for (unsigned char n = 0; n < sec->numNodes; n++) {
        CRoadNode *node = &world->m_nodes[sec->nodes[n]];
        node->UpdateLinks(world->m_flushMode != 0, *(int *)&t, (*(unsigned short **)sec->m_pad0C)[n], t, world->m_stepMode != 0);
    }
    // Traffic cars that would be left ahead of the racer's span: remove them (unless scripted).
    for (int i = 0; i < sec->numLinks; i++) {
        const CLaneSpan *span = &((const CLaneSpan *)sec->m_00)[i];
        if (span->b < span->a)
            continue;
        CTrafficPath *path = &g_trafficPaths[span->path];
        int p;
        if (span->kind)
            p = span->a;
        else
            p = span->b;
        unsigned short laneBase = path->laneBase;
        unsigned char slot = tw->m_laneMask[laneBase + p];
        if (slot == 0xFF)
            continue;
        CTrafficCar *car = (CTrafficCar *)tw->m_cars[slot];
        unsigned short point = (unsigned short)((unsigned)car->pathParam + laneBase);
        if (EdgeBitSet(tw, idx, point))
            continue;
        if ((int)car->pathParam >= p + 4)
            continue;
        CTrafficDriver *drv = (CTrafficDriver *)tw->m_drivers[car->m_4A];
        if (!(drv->m_174 & 4))
            drv->Remove();
    }
}


// The lane record as 0x1A09F0 reads it (CTrafficRoute's declared view stops at +0x4C).
struct CRouteView
{
    float           m_00;               // +0x00
    char            m_pad04[0x24 - 4];
    float           m_24;               // +0x24
    char            m_pad28[0x30 - 0x28];
    float           m_30;               // +0x30 path parameter
    char            m_pad34[4];
    CDistanceTable *m_38;               // +0x38
    char            m_pad3C[0x47 - 0x3C];
    unsigned char   m_47;               // +0x47
    unsigned char   m_48;               // +0x48
    char            m_pad49[2];
    unsigned char   m_flags;            // +0x4B
    bool            m_4c;               // +0x4C direction (read as a byte, passed on as a bool)
    unsigned char   m_4d;               // +0x4D
};

// FUNCTION: 0x001a09f0 (NONMATCHING only the call set-up after PickOffset differs: orig loads m_4c into EDX/junction into EAX, ours the reverse; PickOffset stand-in cannot be given this=EDI (takes ESI); tried: points reloaded vs local, offset local, bool m_4c view, CONV_STACK(path), found block inside the for)
// `path` is really the junction the route attaches to (its links list nodes and the points along them).
void CTrafficRoute::Attach(CTrafficPath *path, bool scripted, int flags)
{
    CONV_STACK(path);
    CRouteView *r = (CRouteView *)this;
    const CJunction *junction = (const CJunction *)path;
    if (r->m_flags & ROUTEFLAG_PENDING)
        return;
    for (int i = 0; i < junction->numLinks; i++) {
        CRoadNode *node = &g_roadNodes[junction->links[LINK_NODE][i]];
        if (node->m_links->point[junction->links[LINK_POINT][i]] != (int)r->m_30)
            continue;
        if (!scripted && !(char)flags) {
            unsigned char offset = node->PickOffset((unsigned char *)&r->m_4c, r->m_4d, junction->links[LINK_POINT][i], &r->m_24);
            r->m_48 = offset;
            r->m_38 = node->NextTable(junction->links[LINK_POINT][i], offset, r->m_4c, &r->m_47);
        }
        int k = r->m_4c ? junction->links[LINK_POINT][i] - r->m_48 : junction->links[LINK_POINT][i] + r->m_48;
        CDistanceTable *table = r->m_38;
        r->m_00 = *(float *)node->m_00[k];
        if (table == 0 && !g_trafficFrozen && !g_trafficNoBlink) {
            float j = g_trafficRandom.Float() - 0.5f;
            float scaled = (j + j) * r->m_00;
            r->m_00 = scaled * 0.15f + r->m_00;
        }
        return;
    }
}

// FUNCTION: 0x001a5680 (NONMATCHING this/links arrive in ECX/ESI instead of EAX->EDI/EDX because the RefreshTimes callee (0x1a5790, itself NONMATCHING: this on the stack, ret 0xC) has the wrong convention here; the body itself is the same shape; tried: nested loop vs flat zeroing, cast views)
bool CRoadNode::Init(const CNodeLinks *links)
{
    for (int g = 0; g < 4; g++)
        for (int s = 0; s < 7; s++)
            m_9c[g][s] = 0;
    m_links = (CNodeLinks *)links;
    m_scripted = (*(const unsigned char *)&links->m_pad0C & 3) != 0;
    ((int *)this)[0x94 / 4] = 0;
    ((int *)this)[0x98 / 4] = 0;
    for (int i = 0; i < links->numLinks; i++) {
        int *e = &((int *)this)[0x48 / 4 + i * 5];
        e[0] = 0;
        e[2] = 0;
        e[3] = 0;
        m_cursor[i] = 0;
    }
    if (!g_trafficNoBlink)
        RefreshTimes(0.0f, false);
    return true;
}

static __forceinline CDistanceTable *TakeTable(CRoadNode *node, int link, CTrafficCar *car)
{
    if (node->m_tables[link]->count <= 0)
        return 0;
    car->m_47 = node->m_cursor[link];
    unsigned char next = node->m_cursor[link] + 1;
    node->m_cursor[link] = next;
    node->m_cursor[link] = next % node->m_tables[link]->count;
    return node->m_tables[link];
}

// FUNCTION: 0x001a68d0 (NONMATCHING only the cursor update: orig keeps cursor in DL, stores cursor+1 then reloads the table for the idiv and reloads the table again for m_38 after the null test, and indexes [esi+edi] (mine [edi+esi]); everything else identical; tried: if/else swap, TakeTable helper, ++ then %=, next local, ternary reload)
// Assigns the node's link (and its distance table) to every car queued on the path of `link`, up to the
// node's position. Custom convention: node=EDI, link=ESI (every caller is visible).
void AssignLinkCars(CRoadNode *node, int link)
{
    unsigned char *laneCars = g_laneCars;
    CTrafficPath *path = LinkPath(node->m_links->path[link]);
    node->m_cursor[link] = 0;
    int pos = node->m_links->point[link];
    int outPoint, outPos;
    if (!g_roadNet.FindLinkAfter((const CJunction *)path, pos, &outPoint, &outPos))
        outPos = path->curve.m_table->count - 1;
    int limit = outPos;
    unsigned char c = laneCars[path->laneBase + pos];
    CTrafficCar *car = GetTrafficCar(c);
    if (car) {
        float limitF = (float)limit;
        do {
            if (limitF < car->pathParam)
                break;
            if (car->m_48 == 0) {
                CDistanceTable *table = TakeTable(node, link, car);
                if (table == 0)
                    car->m_47 = 0xFF;
                car->m_38 = (int)table;
            } else {
                car->m_47 = 0xFF;
                car->m_38 = 0;
            }
            unsigned short idx = (unsigned short)(int)car->pathParam;
            unsigned char n = laneCars[idx + path->laneBase + 1];
            if (n == 0xFF || n == c)
                break;
            c = n;
            car = &g_trafficCars[n];
        } while (car);
    }
}

#include "core/matrix.h"
#include "core/maths.h"

// FUNCTION: 0x001a4540 (NONMATCHING same instructions; orig loads the 1.0 constant first (XMM1) and computes t=1-cos before the negation, then the scheduling/XMM homes of the later 1-diag terms follow; mine loads 1.0 into XMM0 after the negation; tried: -axis+1 in one expression, split neg/add/mul, t before/after the vector copy, += with set1)
// Rotation by `radians` about an axis-aligned unit axis (the cross terms of a general axis rotation are
// dropped, so `axis` must have a single non-zero component). Returned by value (hidden slot in EAX).
CMatrix AxisAlignedRotation(const CVec4 &axis, float radians)
{
    CVec4 sc;
    sc.x = Sin(radians);
    sc.y = Cos(radians);
    CVec4 v = sc;
    float t = 1.0f - v.y;
    CVec4 diag = -axis;
    diag = diag + 1.0f;
    diag = diag * t;
    CVec4 ns = axis * v.x;

    CMatrix r;
    r.row[0].x = 1.0f - diag.x;
    r.row[0].y = ns.z;
    r.row[0].z = -ns.y;
    r.row[1].x = -ns.z;
    r.row[1].y = 1.0f - diag.y;
    r.row[1].z = ns.x;
    r.row[2].x = ns.y;
    r.row[2].y = -ns.x;
    r.row[2].z = 1.0f - diag.z;
    r.row[3].v = _mm_setzero_ps();
    return r;
}

#pragma inline_depth(0)             // the game calls CVec4::Normalise (0x11640) out of line here
// FUNCTION: 0x0019f030 (NONMATCHING convention matches (w=EAX, a=EDX, b=ECX, out=ESI, ref on the stack) and Normalise is out of line, but the open-coded operator*(float) terms schedule differently: orig loads the three matrix rows up front and reuses one float slot, mine hoists all four w components; with the real header inlines (no inline_depth(0)) the multiply part matches but Normalise is then inlined; tried: Vec4Add/operator* inlines, single reused t, per-term row locals, row-load-first)
// Builds a route frame: the position row is the weighted sum of `a`'s rows, the forward row the weighted sum
// of `b`'s rows (normalised); then up = forward x ref and right = up x forward, each normalised.
// The header inlines (operator*(float), Vec4Add, Vec4Cross) are written out because inline_depth(0) is in force.
void BuildRouteFrame(const CVec4 *w, const CMatrix *a, const CMatrix *b, CMatrix *out, const CVec4 *ref)
{
    __m128 pv3 = a->row[3].v;
    float pt3 = w->w;
    __m128 p3 = _mm_mul_ps(pv3, _mm_load1_ps(&pt3));
    __m128 pv2 = a->row[2].v;
    float pt2 = w->z;
    __m128 p2 = _mm_mul_ps(pv2, _mm_load1_ps(&pt2));
    __m128 pv1 = a->row[1].v;
    float pt1 = w->y;
    __m128 p1 = _mm_mul_ps(pv1, _mm_load1_ps(&pt1));
    __m128 pv0 = a->row[0].v;
    float pt0 = w->x;
    __m128 p0 = _mm_mul_ps(pv0, _mm_load1_ps(&pt0));
    out->row[3].v = _mm_add_ps(_mm_add_ps(_mm_add_ps(p0, p1), p2), p3);

    __m128 qv3 = b->row[3].v;
    float qt3 = w->w;
    __m128 q3 = _mm_mul_ps(qv3, _mm_load1_ps(&qt3));
    __m128 qv2 = b->row[2].v;
    float qt2 = w->z;
    __m128 q2 = _mm_mul_ps(qv2, _mm_load1_ps(&qt2));
    __m128 qv1 = b->row[1].v;
    float qt1 = w->y;
    __m128 q1 = _mm_mul_ps(qv1, _mm_load1_ps(&qt1));
    __m128 qv0 = b->row[0].v;
    float qt0 = w->x;
    __m128 q0 = _mm_mul_ps(qv0, _mm_load1_ps(&qt0));
    out->row[2].v = _mm_add_ps(_mm_add_ps(_mm_add_ps(q0, q1), q2), q3);

    out->row[2].Normalise();

    __m128 a1 = _mm_shuffle_ps(out->row[2].v, out->row[2].v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(ref->v, ref->v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    out->row[1].v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    out->row[1].Normalise();

    __m128 c1 = _mm_shuffle_ps(out->row[1].v, out->row[1].v, 0xC9);
    __m128 d1 = _mm_shuffle_ps(out->row[2].v, out->row[2].v, 0xD2);
    __m128 c2 = _mm_shuffle_ps(c1, c1, 0xC9);
    __m128 d2 = _mm_shuffle_ps(d1, d1, 0xD2);
    out->row[0].v = _mm_sub_ps(_mm_mul_ps(c1, d1), _mm_mul_ps(c2, d2));
    out->row[0].Normalise();
}
#pragma inline_depth()

// ---------------------------------------------------------------------------------------------
// p185_world: traffic model loading

#include <string.h>
#include "assets/idlist.h"
#include "frontend/screenload.h"
#include "app/racetask.h"

extern int g_btvLoadMark;               // 0x003F7644 (-1 until the first load step)
extern int g_btvSizeA;                  // 0x003FA4EC buffer size used when g_localOwnerId == 2
extern int g_btvSizeB;                  // 0x003FA02C otherwise
void FixupLoadedModel(void *buffer);    // 0x000310F0 (buffer=ESI)

// The load state kept in the tail of g_trafficWorld (the world object is 0x37xxx bytes).
struct CTrafficLoadView
{
    char          m_pad0000[0x34390];
    CgsID         vehicleIds[12];       // +0x34390 vehicles whose .btv model is loaded, one after the other
    void         *buffers[24];          // +0x343F0 destination per vehicle
    signed char   count;                // +0x34450
    char          m_pad34451[0x374F0 - 0x34451];
    bool          done;                 // +0x374F0 set by the load queue when the file is in
    signed char   cur;                  // +0x374F1 vehicle being loaded
    char          m_pad374F2[2];
    int           handle;               // +0x374F4 queue handle of the pending load
    int           m_374F8;
    int           state;                // +0x374FC 1/0x18 = restart, 2 = start next, 3 = wait, 0x17 = finished
};

// FUNCTION: 0x001a4260 (NONMATCHING 6 lines: the game stores done=false (lea eax,[+0x374f0]; mov [eax],bl) before the g_localOwnerId cmp/cmov that picks the size; ours schedules the cmp/cmov first; everything else identical; tried: size inline in the Load arg, if/else size, flag-pointer local, buf local, done store after strcat)
bool CTrafficWorld::UpdateModelLoad()
{
    CONV_STACK_THIS();
    CTrafficLoadView *w = (CTrafficLoadView *)this;
    if (g_btvLoadMark == -1)
        g_btvLoadMark = 0;
    switch (w->state) {
    case 1:
    case 0x18:
        w->cur = 0;
        w->done = false;
        w->handle = 0;
        w->state = 2;
    case 2:
        if (w->cur >= w->count) {
            w->state = 0x17;
            return true;
        } else {
            int index = g_vehicleList.IndexOf(w->vehicleIds[w->cur]);
            char path[0x28];
            g_vehicleList.GetVehiclePath(path, *(CgsID *)g_laneKeys[index]);
            strcat(path, ".btv");
            w->done = false;
            int size = (g_localOwnerId == 2) ? g_btvSizeA : g_btvSizeB;
            w->handle = g_loadQueue.Load(path, &w->done, w->buffers[w->cur], size);
            w->state = 3;
            return false;
        }
    case 3:
        if (w->done) {
            if (w->handle)
                FixupLoadedModel(w->buffers[w->cur]);
            w->handle = 0;
            w->cur++;
            if (w->cur == w->count) {
                w->state = 0x17;
                return true;
            }
            w->state = 2;
        }
        return false;
    }
    return true;
}

// FUNCTION: 0x001a6680 (NONMATCHING this arrives in EAX (copied to EDI) instead of EDI direct, so +0x26 bytes; the game lays the spread loop out after the `*pos = t` fall-through (jb to the loop) where ours puts `*pos = t` last, and keeps r/t/a/b in other stack slots; the x87 compares and loop body are otherwise the same; tried: rnd*r > t operand order, k != count return, OR-chain / spread flag / goto layouts)
// Picks how many points away from `point` a car moves: with the chance given by the node's times it
// stays on the current point's time, otherwise it spreads the remainder over the neighbouring
// points (below and above) and picks one, giving back its direction in *dir and the time left in *pos.
unsigned char CRoadNode::PickOffset(unsigned char *dir, int v, int point, float *pos)
{
    float r = *pos;
    float t = m_times[point][v];
    int k = 0;
    if (m_links->numLinks != 1 && !m_scripted && t < *pos && g_trafficRandom.Float() * r > t) {
        r -= t;
        for (k = 1; k < m_links->numLinks; k++) {
            float a = (point - k >= 0) ? m_times[point - k][v] : 0.0f;
            float b = (point + k < m_links->numLinks) ? m_times[point + k][v] : 0.0f;
            float s = b + a;
            if (s > 0.0f) {
                if (g_trafficRandom.Float() * r <= s) {
                    if (a <= 0.0f) {
                        *dir = 0;
                        *pos = b;
                    } else if (b <= 0.0f) {
                        *dir = 1;
                        *pos = a;
                    } else if (g_trafficRandom.Float() * s > a) {
                        *dir = 0;
                        *pos = b;
                    } else {
                        *dir = 1;
                        *pos = a;
                    }
                    break;
                }
                r -= s;
            }
        }
    } else {
        *pos = t;
    }
    if (k != m_links->numLinks)
        return (unsigned char)k;
    return 0;
}
