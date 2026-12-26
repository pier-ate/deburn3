// World streaming / traffic TU (config/tu_split.csv tu 512, 0x19E2A0-0x19EBA0, .CRT$XCU
// segment 493; header blocks H1 H2 H3 H4 H5).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"

const float krQueueReach = 0.8f;                                        // a car stops for the light when its speed is above this share of the way left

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
#include "core/consts/oldnames.h"
#include "world/roadnet.h"
#include "world/trafficlight.h"

// The file's own constants, in the game's order (row 512 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krLaneStepUp     = 0.08f;                                   // the names from here on are guesses: no reader is known in this file
const float krLaneStepDown   = -0.1f;
const float krLaneSpreadUp   = 0.12f;
const float krLaneSpreadDown = -0.15f;
const float krLaneShare      = 0.8f;
const float krLaneHalf       = 0.5f;
const float krLaneGap        = 2.5f;
const float krLaneShareLow   = 0.45f;
const float krRoadWide       = 6.5f;
const float krRoadNarrow     = 3.5f;
const float krRoadSpeedLow   = 10.0f;
const float krRoadSpeedHigh  = 35.0f;
const float krRoadNear       = 10.0f;
const float krRoadFar        = 30.0f;
const float krRoadLanes      = 4.0f;
const float krRoadLanePair   = 2.0f;
const float krRoadEdgeA      = 0.15f;
const float krRoadEdgeB      = 0.12f;
const float krRoadEdgeC      = 0.12f;
const float krRoadWidth      = 3.5f;
const float krRoadWidthScale = 1.5f;
const float krRoadLength     = 15.0f;
const float krRoadWidthB     = 3.5f;
const float krRoadSlope      = 0.28f;
const float krRoadEdgeD      = 0.15f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants512(float r) { return r * krLaneStepUp + r * krLaneStepDown + r * krLaneSpreadUp + r * krLaneSpreadDown + r * krLaneShare + r * krLaneHalf + r * krLaneGap + r * krLaneShareLow + r * krRoadWide + r * krRoadNarrow + r * krRoadSpeedLow + r * krRoadSpeedHigh + r * krRoadNear + r * krRoadFar + r * krRoadLanes + r * krRoadLanePair + r * krRoadEdgeA + r * krRoadEdgeB + r * krRoadEdgeC + r * krRoadWidth + r * krRoadWidthScale + r * krRoadLength + r * krRoadWidthB + r * krRoadSlope + r * krRoadEdgeD; }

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
                if (car->m_2C > d * krQueueReach) {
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
