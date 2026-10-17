// World streaming / traffic TU (config/tu_split.csv tu 512, 0x19E2A0-0x19EBA0, .CRT$XCU
// segment 493; header blocks H1 H2 H3 H4 H5).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "world/roadnet.h"
#include "world/trafficlight.h"

// FUNCTION: 0x0019e2a0
// The car at (or just past) path parameter `param`, preferring the one ahead when it is closer.
// Caller 0x1A0E02.
CTrafficCar *CTrafficPath::CarNear(float param)
{
    unsigned char index = g_laneCars[laneBase + (unsigned short)param];
    if (index == TRAFFICCAR_NONE)
        return GetTrafficCar(firstCar);
    CTrafficCar *car = &g_trafficCars[index];
    if (car->ahead != TRAFFICCAR_NONE) {
        CTrafficCar *next = &g_trafficCars[car->ahead];
        float toCar = curve.DistanceAt(car->pathParam) - curve.DistanceAt(param);
        float toNext = curve.DistanceAt(param) - curve.DistanceAt(next->pathParam);
        if (toNext > toCar)
            return car;
        return next;
    }
    return car;
}

// FUNCTION: 0x0019e430  (NONMATCHING: register allocation only (ahead car in ESI vs EDI, curve table in EBX vs ECX); blocks and instruction order match; tried: ahead computed later (167), local curve copy/ref (50), nearest=ahead single return (57); suspect: DistanceAt inline allocation; best score 50)
// Caller 0x1A0BC3.
CTrafficCar *CTraffic::NearestNeighbour(const CTrafficPath *path, const CTrafficCar *car)
{
    if (car->behind == TRAFFICCAR_NONE)
        return GetTrafficCar(car->ahead);
    CTrafficCar *nearest = &g_trafficCars[car->behind];
    if (car->ahead != TRAFFICCAR_NONE) {
        CTrafficCar *ahead = &g_trafficCars[car->ahead];
        const CDistancePath &curve = path->curve;
        float toBehind = curve.DistanceAt(nearest->pathParam) - curve.DistanceAt(car->pathParam);
        float toAhead = curve.DistanceAt(car->pathParam) - curve.DistanceAt(ahead->pathParam);
        if (toAhead > toBehind)
            return nearest;
        return ahead;
    }
    return nearest;
}

// FUNCTION: 0x0019e5b0
// Caller 0x1A353E.
CRoadNode *CRoadNetwork::FindLinkAtOrBefore(const CJunction *junction, int pos, int *outPoint, int *outPos)
{
    *outPoint = -1;
    int best = -1;
    int bestPos = -1;
    for (int i = 0; i < junction->numLinks; i++) {
        int point = junction->links[LINK_POINT][i];
        int node = junction->links[LINK_NODE][i];
        int p = g_roadNodes[node].m_links->point[point];
        if (p <= pos && p > bestPos) {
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

// FUNCTION: 0x0019e640
// Callers 0x1A3551, 0x1A35EE, 0x1A6023, 0x1A6920.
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

// FUNCTION: 0x0019e6d0
// Phase timer: 0 -> 1 -> 2 -> 0, skipping phases with no time set.
void CTrafficLight::Update(float now)
{
    float elapsed = now - m_phaseStart;
    switch (m_phase) {
    case 0:
        ReleaseCars();
        if (elapsed >= m_phaseLength) {
            if (m_timing->phaseTime[2] > 0.0f) {
                m_phase = 1;
                m_phaseLength = m_timing->phaseTime[2];
                m_phaseStart = now;
            } else if (m_timing->phaseTime[0] > 0.0f) {
                m_phase = 0;
                m_phaseLength = m_timing->phaseTime[0];
                m_phaseStart = now;
            }
        }
        break;
    case 1:
        g_trafficLights.QueueCars(this);
        if (elapsed >= m_phaseLength) {
            if (m_timing->phaseTime[0] > 0.0f) {
                m_phase = 2;
                m_phaseLength = m_timing->phaseTime[0];
                m_phaseStart = now;
            } else if (m_timing->phaseTime[1] > 0.0f) {
                m_phase = 0;
                m_phaseLength = m_timing->phaseTime[1];
                m_phaseStart = now;
            }
        }
        break;
    case 2:
        g_trafficLights.QueueCars(this);
        if (elapsed >= m_phaseLength) {
            if (m_timing->phaseTime[1] > 0.0f) {
                m_phase = 0;
                m_phaseLength = m_timing->phaseTime[1];
                m_phaseStart = now;
            } else if (m_timing->phaseTime[2] > 0.0f) {
                m_phase = 1;
                m_phaseLength = m_timing->phaseTime[2];
                m_phaseStart = now;
            }
        }
        break;
    }
}

// FUNCTION: 0x0019e800
// Let every queued car drive on.
void CTrafficLight::ReleaseCars()
{
    for (int i = 0; i < m_lanes->numLanes; i++) {
        if (m_queued[i] != 0xFF) {
            CTrafficCar *car = &g_trafficCars[m_queued[i]];
            if (car->mode == TRAFFICCAR_STOPPING) {
                car->mode = TRAFFICCAR_DRIVING;
                car->stopDistance = -1.0f;
            }
            m_queued[i] = 0xFF;
        }
    }
}

// FUNCTION: 0x0019e860  (NONMATCHING: same blocks and order, but the int conversion of stopAt is hoisted out of the car loop, which costs a register and shifts the allocation; esc135: the lane car's `ahead` read through GetTrafficCar(last)->ahead, as the game computes the car pointer (290 -> 281))
// While the light is not in phase 0: on each lane, keep the queued car's distance to the line up
// to date, or find the first car approaching the line that can still stop and queue it.
void CTrafficLights::QueueCars(CTrafficLight *light)
{
    for (int i = 0; i < light->m_lanes->numLanes; i++) {
        int pathIndex = light->m_lanes->path[i];
        CTrafficPath *path = &g_trafficPaths[pathIndex];
        if (light->m_queued[i] != TRAFFICCAR_NONE) {
            CTrafficCar *car = &g_trafficCars[light->m_queued[i]];
            if (car->path != pathIndex) {
                if (car->mode == TRAFFICCAR_STOPPING) {
                    car->mode = TRAFFICCAR_DRIVING;
                    car->stopDistance = -1.0f;
                }
                light->m_queued[i] = TRAFFICCAR_NONE;
            } else {
                float d = path->curve.DistanceAt((float)light->m_lanes->approachParam[i])
                        - path->curve.DistanceAt(car->pathParam);
                if (d < 0.0f)
                    d = 0.0f;
                if (car->mode == TRAFFICCAR_STOPPING)
                    car->stopDistance = d;
            }
        } else {
            int approach = light->m_lanes->approachParam[i];
            unsigned char last = g_laneCars[path->laneBase + approach];
            unsigned char first = (last != TRAFFICCAR_NONE) ? GetTrafficCar(last)->ahead : path->firstCar;
            float stopAt = (float)light->m_lanes->stopParam[i];
            float from = (float)approach;
            for (CTrafficCar *car = GetTrafficCar(first); car; car = GetTrafficCar(car->ahead)) {
                float d = path->curve.DistanceAt(from) - path->curve.DistanceAt(car->pathParam);
                float past = path->curve.DistanceAt(car->pathParam) - path->curve.DistanceAt(stopAt);
                if (d > 0.0f && past > 0.0f && car->m_2C > d * 0.8f) {
                    if (car->mode == TRAFFICCAR_DRIVING) {
                        car->mode = TRAFFICCAR_STOPPING;
                        car->stopDistance = d;
                        light->m_queued[i] = car->m_49;
                    } else if (d < car->stopDistance) {
                        car->mode = TRAFFICCAR_STOPPING;
                        car->stopDistance = d;
                        light->m_queued[i] = car->m_49;
                    }
                    break;
                }
            }
        }
    }
}
