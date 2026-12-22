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

// CDistancePath::DistanceAt with the clamp written as one selection (`i` is defined once) instead of the header's
// `if (i > count) i = count;`. Same instructions; NearestNeighbour's register homes need this form (f9a).
static __forceinline float ClampedDistanceAt(const CDistancePath &curve, float t)
{
    int count = curve.m_table->count;
    const CDistanceEntry *entries = curve.m_table->entries;
    int whole = (int)t;
    int i = (whole > count) ? count : whole;
    int prev = i - 1;
    float d = (prev >= 0) ? entries[prev].distance : 0.0f;
    if (i < count)
        d = (entries[i].distance - d) * (t - (float)i) + d;
    return d;
}

// FUNCTION: 0x0019e430
// f9a: MATCH (50 -> 0) with the four distances through ClampedDistanceAt above: with `i` defined once, i / prev
// take ESI / EBX and the table's entries / count stay in ECX / EDX, as the game has them.
// (history, when NONMATCHING: register allocation only (ahead car in ESI vs EDI, curve table in EBX vs ECX); blocks and instruction order match; tried: ahead computed later (167), local curve copy/ref (50), nearest=ahead single return (57); suspect: DistanceAt inline allocation; best score 50; esc671: game ahead=EDI, i=ESI, prev=EBX, entries=ECX (the curve pointer's own register), count=EDX; ours ahead=ESI, i=EDX, prev=EDI, entries=EBX, count=ECX; a 420 s permuter run (432 variants) stayed at 50)
// f9a, on the way: the caller's form does not matter (named float locals, the difference inside the test, negated
// test, curve pointer, path->curve at each use: 50; ternary return 57). The inlinee's form does: `int i = (int)t;`
// ahead of the count / entries locals 41 (ahead=EDI, prev=EBX; i / entries / count still exchanged), entries
// before count 49, no count or entries local 100, a table pointer local 131, entries after the clamp 72, `d` by
// if instead of ?: 104.
// Caller 0x1A0BC3.
CTrafficCar *CTraffic::NearestNeighbour(const CTrafficPath *path, const CTrafficCar *car)
{
    if (car->behind == TRAFFICCAR_NONE)
        return GetTrafficCar(car->ahead);
    CTrafficCar *nearest = &g_trafficCars[car->behind];
    if (car->ahead != TRAFFICCAR_NONE) {
        CTrafficCar *ahead = &g_trafficCars[car->ahead];
        const CDistancePath &curve = path->curve;
        float toBehind = ClampedDistanceAt(curve, nearest->pathParam) - ClampedDistanceAt(curve, car->pathParam);
        float toAhead = ClampedDistanceAt(curve, car->pathParam) - ClampedDistanceAt(curve, ahead->pathParam);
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

static __forceinline int LaneCount(const CTrafficLight *light)
{
    int count = light->m_lanes->numLanes;   // a local of the inline: decides the registers of the loop test
    return count;
}

// FUNCTION: 0x0019e860
// h10c 12 -> 0: the loop bound through the inline LaneCount. Older history (same blocks and order, but the int conversion of stopAt is hoisted out of the car loop, which costs a register and shifts the allocation; esc135: the lane car's `ahead` read through GetTrafficCar(last)->ahead, as the game computes the car pointer (290 -> 281); dds2: the whole body in ddc's form, 47. esc671 (47 holds): the only real rows are the lane-car read, game `movzx eax,[laneBase]; mov esi,[g_laneCars]; add eax,edi; mov al,[eax+esi]`, ours with ESI/EAX exchanged (5-byte `mov eax,[abs]`, which shifts every jump after it); tried: an inline accessor over g_laneCars (49) or over the local (47), an index local with the global (49), `*(laneBase + approach + laneCars)` (47) / `+ g_laneCars` (49), `(laneBase + approach)[laneCars]` (47))
// f9a 47 -> 19: the lane byte read twice (in the test and again for the car; VC merges the loads) 35, the lane base in
// an int local 19; a second block-local copy of the laneCars pointer gave 7 but is a redundant alias of the local
// (not kept). Left at 7 with that copy, 3 rows:
// the game adds in place and keeps the table in ESI (`mov esi,[g_laneCars]; add eax,edi; mov al,[eax+esi]`), ours
// forms the index in ESI (`lea esi,[eax+edi]; mov eax,[g_laneCars]; mov al,[esi+eax]`). No change from: the index
// operand order, `(lane + base)[approach]`, mixed forms for the two reads, unsigned base; worse: an index local
// (35), `base += approach` (35), one read into a local (47), a slot pointer (49), g_laneCars read in the block
// (14), base read before approach (14), the else arm first (26).
// f38m 19 -> 12: the table pointer is a block local read from g_laneCars BEFORE approach and base (no function-level
// local): the lane read matches (table ESI, `add eax,edi`). Left, 12: the loop tail picks numLanes EAX / the i offset
// ECX, the game the reverse. The tail is right (and the lane read wrong, 7) only when a function-level
// `laneCars = g_laneCars` exists and the block copies it: the place of the first g_laneCars reference (before the
// loop or inside) decides the tail. No change (12): ++i, i declared outside, if/else instead of the continues, a
// guarded do-while, `cars` / `car` / `i` declared at function level and assigned in the block; worse: the copy
// after approach or base (14), `numLanes > i` (14), `i <= numLanes - 1` (28), an unsigned char i (154).
// While the light is not in phase 0: on each lane, keep the queued car's distance to the line up
// to date, or find the first car approaching the line that can still stop and queue it.
void CTrafficLights::QueueCars(CTrafficLight *light)
{
    for (int i = 0; i < LaneCount(light); i++) {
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
                continue;
            }
            float at = car->pathParam;
            float d = path->curve.DistanceAt((float)light->m_lanes->approachParam[i]) - path->curve.DistanceAt(at);
            if (d < 0.0f) {
                d = 0.0f;
            }
            if (TRAFFICCAR_STOPPING == car->mode) {
                car->stopDistance = d;
            }
            continue;
        }
        unsigned char *cars = g_laneCars;
        int approach = light->m_lanes->approachParam[i];
        int base = path->laneBase;
        CTrafficCar *car;
        if (cars[base + approach] != TRAFFICCAR_NONE)
            car = GetTrafficCar(GetTrafficCar(cars[base + approach])->ahead);
        else
            car = GetTrafficCar(path->firstCar);
        while (car) {
            float from = approach;
            float at = car->pathParam;
            float d = path->curve.DistanceAt(from) - path->curve.DistanceAt(at);
            float to = (float)light->m_lanes->stopParam[i];
            float past = path->curve.DistanceAt(car->pathParam) - path->curve.DistanceAt(to);
            if (d > 0.0f && past > 0.0f) {
                if (car->m_2C > d * 0.8f) {
                    if (car->mode != TRAFFICCAR_DRIVING) {
                        if (d < car->stopDistance) {
                            car->mode = TRAFFICCAR_STOPPING;
                            car->stopDistance = d;
                            light->m_queued[i] = car->m_49;
                        }
                    } else {
                        car->mode = TRAFFICCAR_STOPPING;
                        car->stopDistance = d;
                        light->m_queued[i] = car->m_49;
                    }
                    break;
                }
            }
            car = GetTrafficCar(car->ahead);
        }
    }
}
