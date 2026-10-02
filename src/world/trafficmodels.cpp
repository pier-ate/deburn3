// Traffic manager (config/tu_split.csv tu 513, 0x19EBA0-0x1A6B40): lane records (CTrafficCar),
// the CTrafficWorld queues and bitmaps, and the spawn/route logic. Headers H1-H5 as world_013.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "world/trafficnet.h"
#include "core/conv.h"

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

// FUNCTION: 0x001a30b0
unsigned char CTrafficWorld::RandomLane()
{
    m_seedA = (m_seedA << 16) + (m_seedA >> 16) + m_seedB;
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

// FUNCTION: 0x001a3970 (NONMATCHING caller regs: the 0x111680 stand-in cannot take car in EBX and mgr in EAX only; the rest of the body matches)
void CTrafficWorld::ReleaseCar(CTrafficDriver *car, bool restart)
{
    if (g_trafficFrozen2 == 0)
        QueuePending(car);
    else
        QueueRemoved(car);
    if ((!(car->m_174 & 4) || car->m_type == 8) && !(car->m_174 & 2) && restart)
        RestartDriver(&g_driverMgr, car);
    car->m_10c = 0;
    car->m_trailer = 0;
    ClearSlotBit(m_freeDrivers, car->m_index);
    car->m_174 &= ~1;
}

// FUNCTION: 0x001a3a80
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
