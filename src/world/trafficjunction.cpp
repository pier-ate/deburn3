// Traffic junctions without lights: which traffic car may go next. Lanes 0 and 1 have the right of way; the cars on lanes 2 and 3
// that turn off across the oncoming lanes wait at the line until the way is clear or they have waited too long. The others drive on.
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

// The file's own constants, in the game's order. krLongestWait2 is the longest wait of the car on lane 2, krLongestWait3 that of
// the car on lane 3. After krLeastHold a crossing may end although its lane is not clear yet, if a car waits on a main lane.
const float krStoppedSpeed  = 0.1f;
const float krLongestWait2 = 19.0f;
const float krLongestWait3  = 12.0f;
const float krLeastHold    = 3.0f;

static __forceinline bool LaneIsClear(const CJunctionLaneSet *l, int lane)
{
    int maxP = l->maxParam[lane];
    unsigned char c = g_laneCars[g_trafficPaths[l->path[lane]].laneBase + l->minParam[lane]];
    if (c == TRAFFICCAR_NONE)
        return true;
    int p = (int)GetTrafficCar(c)->pathParam;
    return p > maxP;
}


// No car is still in the junction, that is, on any lane between its line (maxParam) and its limit.
static __forceinline bool LanesBeyondClear(CTrafficJunction *j, const CJunctionLaneSet *l)
{
    int n = l->count;
    if (!j->m_hasSecondEntry)
        n++;
    for (int i = 0; i < n; i++) {
        if (i == 1 && !j->m_hasSecondEntry)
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

// Lanes 0 and 1 (the second only when m_hasSecondEntry) are blocked.
static __forceinline bool FrontBlocked(CTrafficJunction *j, const CJunctionLaneSet *l)
{
    return !(LaneIsClear(l, 0) && (!j->m_hasSecondEntry || LaneIsClear(l, 1)));
}

// FUNCTION: 0x0019b890
// The main lanes 0 and 1 drive, the first car of lane 2 and of lane 3 that turns to `crossingSide` waits; when the junction is clear
// or it has stood for too long, it goes. While the car from lane 2 crosses, lanes 0 and 1 are held; while one from lane 3 does, lanes 0 to 2.
// Once the crossing car is through, the main lanes drive again. `crossingSide`: the exitSide of a turn across the oncoming lanes.
// `dt` must stay declared once for both cases.
void CTrafficJunction::Update(bool crossingSide, float now)
{
    CTrafficCar *car;
    float dt;
    switch (m_state) {
    case JUNCTION_MAIN: {
        ReleaseQueued(this, 0);
        if (m_hasSecondEntry)
            ReleaseQueued(this, 1);
        UpdateLane(2, crossingSide);
        UpdateLane(3, crossingSide);
        unsigned char c = m_lane2Car;
        if (c != TRAFFICCAR_NONE) {
            car = GetTrafficCar(c);
            if (car->speedMps < krStoppedSpeed) {
                if (!m_lane2Waiting) {
                    m_lane2WaitStart = now;
                    m_lane2Waiting = 1;
                // ONLY-MATCHING: both arms of ?: do the same.
                } else if ((car ? now - m_lane2WaitStart : now - m_lane2WaitStart) > krLongestWait2) {
                    m_crossingCar = c;
                    m_lane2Car = TRAFFICCAR_NONE;
                    m_lane2Waiting = 0;
                    m_crossing = 1;
                    m_state = JUNCTION_LANE2;
                    m_lastReleaseTime = now;
                    return;
                }
            }
            if (JunctionAllClear(this, 0)) {
                m_crossingCar = c;
                m_lane2Car = TRAFFICCAR_NONE;
                m_lane2Waiting = 0;
                m_state = JUNCTION_LANE2;
                m_crossing = 1;
                m_lastReleaseTime = now;
                return;
            }
        }
        if (m_lane3Car == TRAFFICCAR_NONE)
            return;
        car = GetTrafficCar(m_lane3Car);
        if (!(car->speedMps < krStoppedSpeed))
            return;
        if (!m_lane3Waiting) {
            m_lane3WaitStart = now;
            m_lane3Waiting = 1;
        } else if (now - m_lane3WaitStart > krLongestWait3)
            goto lane3go;
        if (!JunctionAllClear(this, 0))
            return;
        {
            const CJunctionLaneSet *l = m_lanes;
            if (!LaneIsClear(l, 2))
                return;
            if (!LanesBeyondClear(this, l))
                return;
        }
    lane3go:
        m_crossingCar = m_lane3Car;
        m_lane3Car = TRAFFICCAR_NONE;
        m_lane3Waiting = 0;
        m_state = JUNCTION_LANE3;
        m_crossing = 1;
        m_lastReleaseTime = now;
        return;
    }
    case JUNCTION_LANE2: {
        StepLane(0);
        StepLane(1);
        ReleaseQueued(this, 2);
        const CJunctionLaneSet *l = m_lanes;
        dt = now - m_lastReleaseTime;
        bool blocked = FrontBlocked(this, l);
        CTrafficCar *fc = FirstCar(2);
        bool through = (!fc || !(fc->m_flags & CARFLAG_PENDING_LINK)) && LaneIsClear(l, 2) && LanesBeyondClear(this, l);
        if (((dt > krLeastHold && blocked) || through)) {
            if (JunctionAllClear(this, -1)) {
                m_crossingCar = TRAFFICCAR_NONE;
                m_crossing = 0;
                m_state = JUNCTION_MAIN;
                return;
            }
            StepLane(2);
        }
        return;
    }
    case JUNCTION_LANE3: {
        if (m_secondCrossingCar == TRAFFICCAR_NONE) {
            CTrafficCar *fc = FirstCar(0);
            if (fc && (fc->m_flags & CARFLAG_PENDING_LINK))
                m_secondCrossingCar = NextCar(0, crossingSide);
        }
        if (m_secondCrossingCar != TRAFFICCAR_NONE) {
            // A mistake of the original, probably for m_secondCrossingCar: m_lane3Car is empty in this state (lane3go), so `c` is 0 and
            // the next line reads address 0x4B, which crashes the game.
            CTrafficCar *c = GetTrafficCar(m_lane3Car);
            if (c->m_flags & CARFLAG_PENDING_LINK) {
                // ONLY-MATCHING: both arms do the same.
                if (crossingSide) {
                    if (c->exitSide == 0) {
                        c->mode = TRAFFICCAR_DRIVING;
                        c->stopDistance = -1.0f;
                    } else
                        m_secondCrossingCar = TRAFFICCAR_NONE;
                } else {
                    if (c->exitSide == 0) {
                        c->mode = TRAFFICCAR_DRIVING;
                        c->stopDistance = -1.0f;
                    } else
                        m_secondCrossingCar = TRAFFICCAR_NONE;
                }
            }
        }
        StepLane(0);
        StepLane(1);
        StepLane(2);
        ReleaseQueued(this, 3);
        const CJunctionLaneSet *l = m_lanes;
        dt = now - m_lastReleaseTime;
        bool blocked = FrontBlocked(this, l);
        CTrafficCar *fc = FirstCar(3);
        bool through = (!fc || !(fc->m_flags & CARFLAG_PENDING_LINK)) && LaneIsClear(l, 3) && LanesBeyondClear(this, l);
        if (((dt > krLeastHold && blocked) || through)) {
            if (JunctionAllClear(this, -1)) {
                m_secondCrossingCar = TRAFFICCAR_NONE;
                m_crossingCar = TRAFFICCAR_NONE;
                m_crossing = 0;
                m_state = JUNCTION_MAIN;
                return;
            }
            StepLane(2);
        }
        return;
    }
    }
}

// FUNCTION: 0x0019bf30
// Holds one lane: brings the distance of the car queued at the line up to date (lets it go when it has left the lane), else picks the
// next car that has passed the lane's window start and queues it (mode 2, stop distance = distance to maxParam).
void CTrafficJunction::StepLane(int lane)
{
    if (lane == 1 && !m_hasSecondEntry)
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
        car = GetTrafficCar(GetTrafficCar(c)->carFollowing);
    else
        car = GetTrafficCar(path->firstCar);
    if (!car)
        return;
    unsigned char owner = car->index;
    if (owner == m_crossingCar)
        car = GetTrafficCar(GetTrafficCar(m_crossingCar)->carFollowing);
    else if (owner == m_secondCrossingCar)
        car = GetTrafficCar(GetTrafficCar(m_secondCrossingCar)->carFollowing);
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
            m_queued[lane] = car->index;
            return;
        }
        car = GetTrafficCar(car->carFollowing);
    } while (car);
}

// FUNCTION: 0x0019c1f0
// No car between the lane's two marks (lane 1 only counts when the junction has it).
bool CTrafficJunction::LaneClear(int lane)
{
    if (lane == 1 && !m_hasSecondEntry)
        return true;
    const CJunctionLaneSet *l = m_lanes;
    int maxP = l->maxParam[lane];
    unsigned char c = g_laneCars[g_trafficPaths[l->path[lane]].laneBase + l->minParam[lane]];
    if (c == TRAFFICCAR_NONE)
        return true;
    int p = (int)GetTrafficCar(c)->pathParam;
    return p > maxP;
}

// FUNCTION: 0x0019c250
// The first car behind the lane's line that is past its start mark, or 0. A car on the line's own path point is left out.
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
        car = GetTrafficCar(GetTrafficCar(c)->carFollowing);
    else
        car = GetTrafficCar(path->firstCar);
    if (car && (int) car->pathParam >= minP)
        return car;
    return 0;
}

// FUNCTION: 0x0019c2d0
// The first car between the lane's marks that is about to take a link (on lane 3 it is given one if it has none) and whose exitSide is
// the wanted one. Both `goto next` must stay, not one joined test.
unsigned char CTrafficJunction::NextCar(int lane, bool side)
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
                UpdateLaneLink((CTrafficPath *)GetTrafficPath(car->path), i, car);
                if (car->m_flags & CARFLAG_PENDING_LINK)
                    break;
                i++;
            } while (i < 8);
            if (!(car->m_flags & CARFLAG_PENDING_LINK))
                goto next;
        }
        if (side) {
            if (car->exitSide)
                return car->index;
        } else {
            if (!car->exitSide)
                return car->index;
        }
    next:
        if (car->carFollowing == TRAFFICCAR_NONE)
            break;
        car = &g_trafficCars[car->carFollowing];
        if (!car)
            break;
        p = (int)car->pathParam;
    }
    return TRAFFICCAR_NONE;
}

// FUNCTION: 0x0019c3b0
// Makes the next car of lane 2 or 3 that wants to turn to `side` stop at the line; with no such car, lets the one held there drive on.
void CTrafficJunction::UpdateLane(int lane, bool side)
{
    CONV_STACK_THIS();
    int stop = m_lanes->maxParam[lane];
    CTrafficPath *path = &g_trafficPaths[m_lanes->path[lane]];
    CTrafficCar *car = 0;
    if (lane == 3) {
        unsigned char c = m_lane3Car;
        if (c == TRAFFICCAR_NONE) {
            c = NextCar(3, side);
            m_lane3Car = c;
            if (c == m_crossingCar) {
                m_lane3Car = TRAFFICCAR_NONE;
                c = TRAFFICCAR_NONE;
            }
        }
        car = GetTrafficCar(c);
    } else if (lane == 2) {
        unsigned char c = m_lane2Car;
        if (c == TRAFFICCAR_NONE) {
            c = NextCar(2, side);
            m_lane2Car = c;
            if (c == m_crossingCar) {
                m_lane2Car = TRAFFICCAR_NONE;
                c = TRAFFICCAR_NONE;
            }
        }
        car = GetTrafficCar(c);
    }
    if (car) {
        float d = path->curve.DistanceBetween((float)stop, car->pathParam);
        car->mode = TRAFFICCAR_STOPPING;
        car->stopDistance = d;
        m_queued[lane] = car->index;
        return;
    }
    if (lane == 1 && !m_hasSecondEntry)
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
    const CJunctionLaneSet *l = (const CJunctionLaneSet *)j->m_lanes;
    int maxP = l->maxParam[lane];
    unsigned char c = g_laneCars[g_trafficPaths[l->path[lane]].laneBase + l->minParam[lane]];
    if (c == TRAFFICCAR_NONE)
        return true;
    int p = (int)GetTrafficCar(c)->pathParam;
    return p > maxP;
}

// FUNCTION: 0x0019c4a0
// True when no traffic car is in the way of one that wants to cross: none waits before the line of `lane` (0: lanes 0 and 1;
// -1: not asked), and none on any lane is still in the junction.
bool JunctionAllClear(CTrafficJunction *junction, int lane)
{
    if (lane == 0) {
        if (!LaneCarPast(junction, 0) || (junction->m_hasSecondEntry && !LaneCarPast(junction, 1)))
            return false;
    } else if (lane == 2) {
        if (!LaneCarPast(junction, 2))
            return false;
    } else if (lane == 3) {
        if (!LaneCarPast(junction, 3))
            return false;
    }
    bool hasSecondEntry = junction->m_hasSecondEntry;
    const CJunctionLaneSet *laneSet = (const CJunctionLaneSet *)junction->m_lanes;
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
