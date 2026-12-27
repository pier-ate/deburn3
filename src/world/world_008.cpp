// Traffic junctions without lights: which traffic car may go next. Lanes 0 and 1 have the right of way; cars on lanes 2 and 3
// wait at the line until the way is clear or they have waited too long.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/conv.h"
#include "world/trafficjunction.h"
#include "world/trafficnode.h"

// The file's own constants, in the game's order. Here krWreckStayTime is the longest wait of the car on lane 2, krOffTrackTime
// that of the car on lane 3, and krUnseenTime the least time the other lanes are held.
const float krStoppedSpeed  = 0.1f;
const float krWreckStayTime = 19.0f;
const float krOffTrackTime  = 12.0f;
const float krUnseenTime    = 3.0f;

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

static __forceinline bool LaneIsClear(const CJunctionLaneSetFull *l, int lane)
{
    int maxP = l->maxParam[lane];
    unsigned char c = g_laneCars[g_trafficPaths[l->path[lane]].laneBase + l->minParam[lane]];
    if (c == TRAFFICCAR_NONE)
        return true;
    int p = (int)GetTrafficCar(c)->pathParam;
    return p > maxP;
}


// The lane-clear test for lanes beyond the first two: every lane's cars past its limit block the junction.
static __forceinline bool LanesBeyondClear(CTrafficJunction *j, const CJunctionLaneSetFull *l)
{
    int n = l->count;
    if (!j->m_1C)
        n++;
    for (int i = 0; i < n; i++) {
        if (i == 1 && !j->m_1C)
            continue;
        int pathIndex = l->path[i];
        int base = (i > 3) ? 0 : l->maxParam[i] + 1;
        int limit = l->limit[i];
        unsigned char c = g_laneCars[g_trafficPaths[pathIndex].laneBase + base];
        if (c != TRAFFICCAR_NONE && (int)GetTrafficCar(c)->pathParam <= limit)
            return false;
    }
    return true;
}

static __forceinline void ReleaseQueued(CTrafficJunction *j, int lane)
{
    if (j->m_queued[lane] != TRAFFICCAR_NONE) {
        CTrafficCar *car = &g_trafficCars[j->m_queued[lane]];
        if (car->mode == TRAFFICCAR_STOPPING) {
            car->mode = TRAFFICCAR_DRIVING;
            car->stopDistance = -1.0f;
        }
        j->m_queued[lane] = TRAFFICCAR_NONE;
    }
}

// Lanes 0 and 1 (the second only when m_1C) are blocked.
static __forceinline bool FrontBlocked(CTrafficJunction *j, const CJunctionLaneSetFull *l)
{
    return !(LaneIsClear(l, 0) && (!j->m_1C || LaneIsClear(l, 1)));
}

// FUNCTION: 0x0019b890
// State 0: lanes 0 and 1 drive, the first car of lane 2 and of lane 3 waits; when the junction is clear or it has stood for too
// long, it goes. State 1: the car from lane 2 crosses while lanes 0 and 1 are held. State 2: the car from lane 3 crosses while
// lanes 0 to 2 are held. Back to state 0 once the crossing car is through.
// `dt` must stay declared once for both cases.
void CTrafficJunction::Update(bool flag, float now)
{
    CTrafficCar *car;
    float dt;
    switch (m_state) {
    case 0: {
        ReleaseQueued(this, 0);
        if (m_1C)
            ReleaseQueued(this, 1);
        UpdateLane(2, flag);
        UpdateLane(3, flag);
        unsigned char c = m_15;
        if (c != TRAFFICCAR_NONE) {
            car = GetTrafficCar(c);
            if (car->m_2C < krStoppedSpeed) {
                if (!m_19) {
                    m_04 = now;
                    m_19 = 1;
                // ONLY-MATCHING: both arms of ?: do the same.
                } else if ((car ? now - m_04 : now - m_04) > krWreckStayTime) {
                    m_17 = c;
                    m_15 = TRAFFICCAR_NONE;
                    m_19 = 0;
                    m_1B = 1;
                    m_state = 1;
                    m_0C = now;
                    return;
                }
            }
            if (JunctionAllClear(this, 0)) {
                m_17 = c;
                m_15 = TRAFFICCAR_NONE;
                m_19 = 0;
                m_state = 1;
                m_1B = 1;
                m_0C = now;
                return;
            }
        }
        if (m_16 == TRAFFICCAR_NONE)
            return;
        car = GetTrafficCar(m_16);
        if (!(car->m_2C < krStoppedSpeed))
            return;
        if (!m_1A) {
            m_08 = now;
            m_1A = 1;
        } else if (now - m_08 > krOffTrackTime)
            goto lane3go;
        if (!JunctionAllClear(this, 0))
            return;
        {
            const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)m_lanes;
            if (!LaneIsClear(l, 2))
                return;
            if (!LanesBeyondClear(this, l))
                return;
        }
    lane3go:
        m_17 = m_16;
        m_16 = TRAFFICCAR_NONE;
        m_1A = 0;
        m_state = 2;
        m_1B = 1;
        m_0C = now;
        return;
    }
    case 1: {
        StepLane(0);
        StepLane(1);
        ReleaseQueued(this, 2);
        const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)m_lanes;
        dt = now - m_0C;
        bool a = FrontBlocked(this, l);
        CTrafficCar *fc = FirstCar(2);
        bool b = (!fc || !(fc->m_flags & CARFLAG_PENDING_LINK)) && LaneIsClear(l, 2) && LanesBeyondClear(this, l);
        if (((dt > krUnseenTime && a) || b)) {
            if (JunctionAllClear(this, -1)) {
                m_17 = TRAFFICCAR_NONE;
                m_1B = 0;
                m_state = 0;
                return;
            }
            StepLane(2);
        }
        return;
    }
    case 2: {
        if (m_18 == TRAFFICCAR_NONE) {
            CTrafficCar *fc = FirstCar(0);
            if (fc && (fc->m_flags & CARFLAG_PENDING_LINK))
                m_18 = NextCar(0, flag);
        }
        if (m_18 != TRAFFICCAR_NONE) {
            CTrafficCar *c = GetTrafficCar(m_16);
            if (c->m_flags & CARFLAG_PENDING_LINK) {
                // ONLY-MATCHING: both arms do the same.
                if (flag) {
                    if (c->m_4C == 0) {
                        c->mode = TRAFFICCAR_DRIVING;
                        c->stopDistance = -1.0f;
                    } else
                        m_18 = TRAFFICCAR_NONE;
                } else {
                    if (c->m_4C == 0) {
                        c->mode = TRAFFICCAR_DRIVING;
                        c->stopDistance = -1.0f;
                    } else
                        m_18 = TRAFFICCAR_NONE;
                }
            }
        }
        StepLane(0);
        StepLane(1);
        StepLane(2);
        ReleaseQueued(this, 3);
        const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)m_lanes;
        dt = now - m_0C;
        bool a = FrontBlocked(this, l);
        CTrafficCar *fc = FirstCar(3);
        bool b = (!fc || !(fc->m_flags & CARFLAG_PENDING_LINK)) && LaneIsClear(l, 3) && LanesBeyondClear(this, l);
        if (((dt > krUnseenTime && a) || b)) {
            if (JunctionAllClear(this, -1)) {
                m_18 = TRAFFICCAR_NONE;
                m_17 = TRAFFICCAR_NONE;
                m_1B = 0;
                m_state = 0;
                return;
            }
            StepLane(2);
        }
        return;
    }
    }
}

// FUNCTION: 0x0019bf30
// Steps one lane: releases or updates the car queued at the line, else picks the next car that
// has passed the lane's window start and queues it (mode 2, stop distance = distance to maxParam).
void CTrafficJunction::StepLane(int lane)
{
    if (lane == 1 && !m_1C)
        return;
    const CJunctionLaneSet *l = m_lanes;
    int pathIdx = l->path[lane];
    int minP = l->minParam[lane];
    int maxP = l->maxParam[lane];
    CTrafficPath *path = &g_trafficPaths[pathIdx];
    if (m_queued[lane] != TRAFFICCAR_NONE) {
        CTrafficCar *held = &g_trafficCars[m_queued[lane]];
        if (held->path != pathIdx) {
            if (held->mode == TRAFFICCAR_STOPPING) {
                held->mode = TRAFFICCAR_DRIVING;
                held->stopDistance = -1.0f;
            }
            m_queued[lane] = TRAFFICCAR_NONE;
            return;
        }
        float d = path->curve.DistanceBetween((float)maxP, held->pathParam);
        if (d < 0.0f)
            d = 0.0f;
        if (held->mode == TRAFFICCAR_STOPPING)
            held->stopDistance = d;
        return;
    }
    unsigned char c = g_laneCars[path->laneBase + maxP];
    CTrafficCar *car;
    if (c != TRAFFICCAR_NONE)
        car = GetTrafficCar(GetTrafficCar(c)->ahead);
    else
        car = GetTrafficCar(path->firstCar);
    if (!car)
        return;
    unsigned char owner = car->m_49;
    if (owner == m_17)
        car = GetTrafficCar(GetTrafficCar(m_17)->ahead);
    else if (owner == m_18)
        car = GetTrafficCar(GetTrafficCar(m_18)->ahead);
    if (!car)
        return;
    float from = (float)maxP;
    do {
        float at = car->pathParam;
        float dStop = path->curve.DistanceAt(from) - path->curve.DistanceAt(at);
        float to = (float)minP;
        float dPast = path->curve.DistanceAt(car->pathParam) - path->curve.DistanceAt(to);
        if (dStop > 0.0f && dPast > 0.0f) {
            car->mode = TRAFFICCAR_STOPPING;
            car->stopDistance = dStop;
            m_queued[lane] = car->m_49;
            return;
        }
        car = GetTrafficCar(car->ahead);
    } while (car);
}

// FUNCTION: 0x0019c1f0
// No car between the lane's two marks (lane 1 only counts when the junction has it).
bool CTrafficJunction::LaneClear(int lane)
{
    if (lane == 1 && !m_1C)
        return true;
    const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)m_lanes;
    int maxP = l->maxParam[lane];
    unsigned char c = g_laneCars[g_trafficPaths[l->path[lane]].laneBase + l->minParam[lane]];
    if (c == TRAFFICCAR_NONE)
        return true;
    int p = (int)GetTrafficCar(c)->pathParam;
    return p > maxP;
}

// FUNCTION: 0x0019c250
// The first car at or behind the lane's line that is past its start mark, or 0.
// GetTrafficCar must stay called in each arm.
CTrafficCar *CTrafficJunction::FirstCar(int lane)
{
    if (LaneClear(lane)) {
        return 0;
    }
    CTrafficPath *path = (m_lanes->path[lane] + g_trafficPaths);
    int minP = m_lanes->minParam[lane];
    unsigned char c = g_laneCars[path->laneBase + (m_lanes->maxParam[lane])];
    CTrafficCar *car;
    if (c != TRAFFICCAR_NONE)
        car = GetTrafficCar(GetTrafficCar(c)->ahead);
    else
        car = GetTrafficCar(path->firstCar);
    if (car && (int) car->pathParam >= minP)
        return car;
    return 0;
}

// FUNCTION: 0x0019c2d0
// The first car between the lane's marks that is about to take a link (on lane 3 it is given one if it has none) and whose m_4C is
// set / not set as `flag` asks. Both `goto next` must stay, not one joined test.
unsigned char CTrafficJunction::NextCar(int lane, bool flag)
{
    CTrafficCar *car = FirstCar(lane);
    if (!car)
        return TRAFFICCAR_NONE;
    const CJunctionLaneSet *l = m_lanes;
    int lo = l->minParam[lane];
    int hi = l->maxParam[lane];
    int p = (int)car->pathParam;
    while (p <= hi) {
        if (p < lo)
            break;
        if (!(car->m_flags & CARFLAG_PENDING_LINK)) {
            if (lane != 3)
                goto next;
            int i = 0;
            do {
                UpdateLaneLink((CPathLanes *)GetTrafficPath(car->path), i, car);
                if (car->m_flags & CARFLAG_PENDING_LINK)
                    break;
                i++;
            } while (i < 8);
            if (!(car->m_flags & CARFLAG_PENDING_LINK))
                goto next;
        }
        if (flag) {
            if (car->m_4C)
                return car->m_49;
        } else {
            if (!car->m_4C)
                return car->m_49;
        }
    next:
        if (car->ahead == TRAFFICCAR_NONE)
            break;
        car = &g_trafficCars[car->ahead];
        if (!car)
            break;
        p = (int)car->pathParam;
    }
    return TRAFFICCAR_NONE;
}

// FUNCTION: 0x0019c3b0
// Makes the next car of lane 2 or 3 stop at the line; with no such car, lets the one held there drive on.
void CTrafficJunction::UpdateLane(int lane, bool flag)
{
    CONV_STACK_THIS();
    int stop = m_lanes->maxParam[lane];
    CTrafficPath *path = &g_trafficPaths[m_lanes->path[lane]];
    CTrafficCar *car = 0;
    if (lane == 3) {
        unsigned char c = m_16;
        if (c == TRAFFICCAR_NONE) {
            c = NextCar(3, flag);
            m_16 = c;
            if (c == m_17) {
                m_16 = TRAFFICCAR_NONE;
                c = TRAFFICCAR_NONE;
            }
        }
        car = GetTrafficCar(c);
    } else if (lane == 2) {
        unsigned char c = m_15;
        if (c == TRAFFICCAR_NONE) {
            c = NextCar(2, flag);
            m_15 = c;
            if (c == m_17) {
                m_15 = TRAFFICCAR_NONE;
                c = TRAFFICCAR_NONE;
            }
        }
        car = GetTrafficCar(c);
    }
    if (car) {
        float d = path->curve.DistanceBetween((float)stop, car->pathParam);
        car->mode = TRAFFICCAR_STOPPING;
        car->stopDistance = d;
        m_queued[lane] = car->m_49;
        return;
    }
    if (lane == 1 && !m_1C)
        return;
    if (m_queued[lane] != TRAFFICCAR_NONE) {
        CTrafficCar *car = &g_trafficCars[m_queued[lane]];
        if (car->mode == TRAFFICCAR_STOPPING) {
            car->mode = TRAFFICCAR_DRIVING;
            car->stopDistance = -1.0f;
        }
        m_queued[lane] = TRAFFICCAR_NONE;
    }
}

// LaneClear's test without the lane-1 check: the lane's first car is past maxParam (or there is none).
static __forceinline bool LaneCarPast(CTrafficJunction *j, int lane)
{
    const CJunctionLaneSetFull *l = (const CJunctionLaneSetFull *)j->m_lanes;
    int maxP = l->maxParam[lane];
    unsigned char c = g_laneCars[g_trafficPaths[l->path[lane]].laneBase + l->minParam[lane]];
    if (c == TRAFFICCAR_NONE)
        return true;
    int p = (int)GetTrafficCar(c)->pathParam;
    return p > maxP;
}

// FUNCTION: 0x0019c4a0
// True when no traffic car is still in the way of a junction movement: the entry lane's cars must be past, and every lane checked in the lane set must be empty at its crossing point.
bool JunctionAllClear(CTrafficJunction *junction, int lane)
{
    if (lane == 0) {
        if (!LaneCarPast(junction, 0) || (junction->m_1C && !LaneCarPast(junction, 1)))
            return false;
    } else if (lane == 2) {
        if (!LaneCarPast(junction, 2))
            return false;
    } else if (lane == 3) {
        if (!LaneCarPast(junction, 3))
            return false;
    }
    bool hasSecondEntry = junction->m_1C;
    const CJunctionLaneSetFull *laneSet = (const CJunctionLaneSetFull *)junction->m_lanes;
    int laneCount = laneSet->count;
    if (!hasSecondEntry)
        laneCount++;
    for (int i = 0; i < laneCount; i++) {
        if (i == 1 && !hasSecondEntry)
            continue;
        int pathIndex = laneSet->path[i];
        int slotOffset = (i > 3) ? 0 : laneSet->maxParam[i] + 1;
        int paramLimit = laneSet->limit[i];
        unsigned char carId = g_laneCars[g_trafficPaths[pathIndex].laneBase + slotOffset];
        if (carId != TRAFFICCAR_NONE && (int)GetTrafficCar(carId)->pathParam <= paramLimit)
            return false;
    }
    return true;
}
