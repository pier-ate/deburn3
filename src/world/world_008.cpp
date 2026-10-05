// Traffic junction lanes (config/tu_split.csv, 0x19B890-0x19C640, .CRT$XCU segment; header blocks
// H1 H2 H3 H5 H4). Only the small helpers at the end of the TU are decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/conv.h"
#include "world/trafficjunction.h"
#include "world/trafficnode.h"

// FUNCTION: 0x0019c1f0 (NONMATCHING the game loads maxParam first into EDX and keeps it there while esi/edi build the lane index; mine loads it late into ESI/EBX; tried: nested/early-return forms, maxP local first, min/max locals, volatile local, operand swap)
bool CTrafficJunction::LaneClear(int lane)
{
    if (lane != 1 || m_1C) {
        const CJunctionLaneSet *l = m_lanes;
        unsigned char c = g_laneCars[g_trafficPaths[l->path[lane]].laneBase + l->minParam[lane]];
        if (c != TRAFFICCAR_NONE)
            return (int)g_trafficCars[c].pathParam > l->maxParam[lane];
    }
    return true;
}

// FUNCTION: 0x0019c250 (NONMATCHING caller of the unmatched LaneClear: the game keeps this in EDI and lane in ESI and loads minParam before maxParam; mine takes this in ESI/lane ECX; tried: minP/maxP local order, GetTrafficCar form)
CTrafficCar *CTrafficJunction::FirstCar(int lane)
{
    if (LaneClear(lane))
        return 0;
    const CJunctionLaneSet *l = m_lanes;
    CTrafficPath *path = &g_trafficPaths[l->path[lane]];
    int minP = l->minParam[lane];
    int maxP = l->maxParam[lane];
    unsigned char c = g_laneCars[path->laneBase + maxP];
    unsigned char next = (c != TRAFFICCAR_NONE) ? g_trafficCars[c].ahead : path->firstCar;
    CTrafficCar *car = GetTrafficCar(next);
    if (car && (int)car->pathParam >= minP)
        return car;
    return 0;
}

// FUNCTION: 0x0019c2d0 (NONMATCHING the game loads minParam (+0x18) before maxParam and keeps it on the stack; mine loads maxParam first whatever the source order, and the m_4C test comes out as setcc; tried: lo/hi decl order, for(;;) form, no locals, flag if/else)
unsigned char CTrafficJunction::NextCar(int lane, bool flag)
{
    CTrafficCar *car = FirstCar(lane);
    if (!car)
        return TRAFFICCAR_NONE;
    const CJunctionLaneSet *l = m_lanes;
    int hi = l->maxParam[lane];
    int lo = l->minParam[lane];
    int p = (int)car->pathParam;
    if (p <= hi) {
        while (lo <= p) {
            if (!(car->m_flags & CARFLAG_PENDING_LINK) && lane == 3) {
                int i = 0;
                do {
                    UpdateLaneLink((CPathLanes *)GetTrafficPath(car->path), i, car);
                    if (car->m_flags & CARFLAG_PENDING_LINK)
                        break;
                    i++;
                } while (i < 8);
            }
            if (car->m_flags & CARFLAG_PENDING_LINK) {
                if (flag) {
                    if (car->m_4C)
                        return car->m_49;
                } else {
                    if (!car->m_4C)
                        return car->m_49;
                }
            }
            if (car->ahead == TRAFFICCAR_NONE)
                break;
            car = &g_trafficCars[car->ahead];
            if (!car)
                break;
            p = (int)car->pathParam;
            if (p > hi)
                break;
        }
    }
    return TRAFFICCAR_NONE;
}

// FUNCTION: 0x0019c3b0 (NONMATCHING register assignment: game has this in EBP, car in ESI, path in EDI; mine has this in ESI, car in EBP; follows from NextCar/LaneClear mismatch; tried: one form only)
void CTrafficJunction::UpdateLane(int lane, bool flag)
{
    CONV_STACK_THIS();
    const CJunctionLaneSet *l = m_lanes;
    CTrafficPath *path = &g_trafficPaths[l->path[lane]];
    int stop = l->maxParam[lane];
    unsigned char idx;
    if (lane == 3) {
        idx = m_16;
        if (idx == TRAFFICCAR_NONE) {
            idx = NextCar(3, flag);
            m_16 = idx;
            if (idx == m_17) {
                m_16 = TRAFFICCAR_NONE;
                goto release;
            }
            if (idx == TRAFFICCAR_NONE)
                goto release;
        }
        goto attach;
    } else if (lane == 2) {
        idx = m_15;
        if (idx == TRAFFICCAR_NONE) {
            idx = NextCar(2, flag);
            m_15 = idx;
            if (idx == m_17) {
                m_15 = TRAFFICCAR_NONE;
                goto release;
            }
            if (idx == TRAFFICCAR_NONE)
                goto release;
        }
        goto attach;
    }
    goto check;
attach:
    {
        CTrafficCar *car = &g_trafficCars[idx];
        if (car) {
            float d = path->curve.DistanceBetween((float)stop, car->pathParam);
            car->mode = TRAFFICCAR_STOPPING;
            car->stopDistance = d;
            m_queued[lane] = car->m_49;
            return;
        }
    }
check:
    if (lane == 1 && !m_1C)
        return;
release:
    if (m_queued[lane] != TRAFFICCAR_NONE) {
        CTrafficCar *car = &g_trafficCars[m_queued[lane]];
        if (car->mode == TRAFFICCAR_STOPPING) {
            car->mode = TRAFFICCAR_DRIVING;
            car->stopDistance = -1.0f;
        }
        m_queued[lane] = TRAFFICCAR_NONE;
    }
}

// Full view of the lane set (CJunctionLaneSet only declares the first four lanes' arrays).
struct CJunctionLaneSetFull
{
    int path[6];                        // +0x00 per lane: index into g_trafficPaths
    int minParam[4];                    // +0x18
    int maxParam[4];                    // +0x28
    int limit[6];                       // +0x38 per lane: cars past this parameter block the lane
    int m_50;
    int count;                          // +0x54 number of lanes
};

static __forceinline bool LaneIsClear(CTrafficJunction *j, int lane)
{
    const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)j->m_lanes;
    unsigned char c = g_laneCars[g_trafficPaths[l->path[lane]].laneBase + l->minParam[lane]];
    if (c != TRAFFICCAR_NONE)
        return (int)g_trafficCars[c].pathParam > l->maxParam[lane];
    return true;
}

// FUNCTION: 0x0019c4a0 (NONMATCHING same shape but lane/junction arrive in ECX/EDX (orig lane=EAX, this=ECX copied to ESI, m_1C spilled to the stack, g_laneCars in EBP); tried: member vs free fn, helper reading m_lanes each time vs cached, self copy, n/path-first loop forms)
bool JunctionAllClear(int lane, CTrafficJunction *j)
{
    if (lane == 0) {
        if (!LaneIsClear(j, 0))
            return false;
        if (j->m_1C && !LaneIsClear(j, 1))
            return false;
    } else if (lane == 2) {
        if (!LaneIsClear(j, 2))
            return false;
    } else if (lane == 3) {
        if (!LaneIsClear(j, 3))
            return false;
    }
    bool open = j->m_1C;
    const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)j->m_lanes;
    int n = l->count;
    if (!open)
        n++;
    for (int i = 0; i < n; i++) {
        if (i == 1 && !open)
            continue;
        int base = (i > 3) ? 0 : l->maxParam[i] + 1;
        unsigned char c = g_laneCars[g_trafficPaths[l->path[i]].laneBase + base];
        if (c != TRAFFICCAR_NONE && (int)g_trafficCars[c].pathParam <= l->limit[i])
            return false;
    }
    return true;
}
