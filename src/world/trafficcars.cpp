// Traffic cars on their lanes: traffic lights and their queues, the spline that turns a path position into a car's frame, the
// speed control, and the links between the cars of a lane.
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
#include "world/roadnet.h"
#include "world/trafficlight.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include "world/trafficnet.h"
#include "core/conv.h"
#include "world/trafficnode.h"
#include <string.h>
#include <mmintrin.h>
#include "render/graphicsmgr.h"
#include "gamemodes/memorytable.h"
#include "game/gameobj.h"
#include "hud/racestate.h"
#include "vehicle/entitytable.h"
#include "physics/corona.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "traffic/trafficcar.h"
#include "core/matrix.h"
#include "core/maths.h"
#include "assets/idlist.h"
#include "frontend/screenload.h"
#include "app/racetask.h"
#include "game/locks.h"
#include "physics/vehiclestats.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "game/eventrequest.h"
#include "assets/events.h"
#include "assets/trackregion.h"
#include "core/vec4.h"
#include "world/trafficaxle.h"
#include "world/worldstream.h"
#include "cg1/intersection.h"
#include "render/water.h"
#include <stdlib.h>
#include "core/vec4init.h"
#include "world/trafficjunction.h"
#include "core/startvalue.h"

// The file's own constants, in the game's order.
const float krLaneStepUp     = 0.08f;                                  // the names from here on are guesses: no reader is known in this file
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
extern const float g_k3A5A58 = 0.28f;                                   // 0x003A5A58 the largest lane offset as a share of the segment's width; all files read this one
#define krRoadSlope g_k3A5A58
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
    int count = light->m_lanes->numLanes;   // the local must stay
    return count;
}

// FUNCTION: 0x0019e860
// While the light is not in phase 0: on each lane, keep the queued car's distance to the line up
// to date, or find the first car approaching the line that can still stop and queue it. The lane byte must stay read twice.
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
            car = GetTrafficCar(GetTrafficCar(cars[base + approach])->carFollowing);
        else
            car = GetTrafficCar(path->firstCar);
        while (car) {
            float from = approach;
            float at = car->pathParam;
            float d = path->curve.DistanceAt(from) - path->curve.DistanceAt(at);
            float to = (float)light->m_lanes->stopParam[i];
            float past = path->curve.DistanceAt(car->pathParam) - path->curve.DistanceAt(to);
            if (d > 0.0f && past > 0.0f) {
                if (car->speedMps > d * krQueueReach) {
                    if (car->mode != TRAFFICCAR_DRIVING) {
                        if (d < car->stopDistance) {
                            car->mode = TRAFFICCAR_STOPPING;
                            car->stopDistance = d;
                            light->m_queued[i] = car->index;
                        }
                    } else {
                        car->mode = TRAFFICCAR_STOPPING;
                        car->stopDistance = d;
                        light->m_queued[i] = car->index;
                    }
                    break;
                }
            }
            car = GetTrafficCar(car->carFollowing);
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Route frame spline (0x19EBA0 / 0x19FFA0)

// 0x00417390: the two 4x4 coefficient tables of the cubic spline used by GetFrame (rows: t^3, t^2, t, 1 weights
// for position; then the same for the derivative). Row r, column c weights point c.
// The game has two identical copies: this one, and g_splineBasis (0x00415BA0, include/ai/aispline.h), which AISplineEval
// 0x1792F0 reads. The vectors must stay made by a constructor; that decides where the table lies in memory.
CVec4F g_splineBasisFrame[8] = {
    CVec4F(-1.0f / 6.0f, 0.5f, -0.5f, 1.0f / 6.0f),
    CVec4F(0.5f, -1.0f, 0.5f, 0.0f),
    CVec4F(-0.5f, 0.0f, 0.5f, 0.0f),
    CVec4F(1.0f / 6.0f, 2.0f / 3.0f, 1.0f / 6.0f, 0.0f),
    CVec4F(0.0f, 0.0f, 0.0f, 0.0f),
    CVec4F(-0.5f, 1.5f, -1.5f, 0.5f),
    CVec4F(1.0f, -2.0f, 1.0f, 0.0f),
    CVec4F(-0.5f, 0.0f, 0.5f, 0.0f),
};

// The body of CTrafficCar::Reset, also expanded inline by CB3TrafficSystem::ResetAll (0x1A10E0).
static __forceinline void ResetCarFields(CTrafficCar *c)
{
    unsigned char flags = c->m_flags & 0xE2;
    c->mode = 0;
    c->gapTable = 0;
    c->gapTableSlot = 0xFF;
    c->path = 0xFF;
    c->carInFront = 0xFF;
    c->carFollowing = 0xFF;
    c->speedMps = 0.0f;
    c->laneSpeed = 0.0f;
    c->gapAhead = 0.0f;
    c->pathParam = 0.0f;
    c->laneOffset = 0.0f;
    c->stepLength = 0.0f;
    c->panicSpeedChange = 0.0f;
    c->frontZ = 5.0f;
    c->rearZ = -5.0f;
    c->m_flags = flags;
    c->driverIndex = 0xFF;
    c->m_lateral = 0.0f;
    c->stopDistance = -1.0f;
    c->followDistance = 5.0f;
    c->type = 0;
    c->speedChange = 0.0f;
    c->m_owner = 0xFF;
    c->flow = 0.0f;
    c->exitSide = 0;
    c->exitOffset = 0;
    c->sidePathA = 0xFF;
    c->sidePathB = 0xFF;
    c->sidePointA = 0xFFFF;
    c->sidePointB = 0xFFFF;
}

extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)
extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)

// The tables of a lane, which a car's gapTable points to: limits indexed by the car's gapTableSlot.
struct CLaneLimits
{
    float *limit;                       // +0x00 gap limit
    float *behind;                      // +0x04 limit toward the car behind
    float *ahead;                       // +0x08 limit toward the car ahead
    float  tolerance;                   // +0x0C
};

static __forceinline float UnitSignOf(float x)
{
    union { float f; unsigned int u; } s;
    s.f = x;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    return s.f;
}
CSlotCar *__stdcall InduceTrafficVehicleCrash(CCarMgr *mgr, CRacer *other, CRacer *racer, int zero);   // 0x111750 (gamemodes/offlinemodes.h)

namespace {
struct SCarBodyView { char m_pad0[0xE88]; float halfLength; };                              // body +0xE88
struct SFlowCarView { char m_pad0[0x1390]; CVec4 pos; SCarBodyView *body; };                    // racer +0x1390 / +0x13A0
struct SRacerView   { char m_pad0[0x40]; CVec4 pos; SCarBodyView *body; char m_pad54[0x18FA - 0x54]; unsigned char active; };
}

// ONLY-MATCHING: UpdateSpeed calls Length / Dot at some places and inlines them at the others.
#pragma inline_depth(0)
static __forceinline float LengthCall(const CVec4 &v) { return v.Length(); }
static __forceinline float DotCall(const CVec4 &a, const CVec4 &b) { return a.Dot(b); }
#pragma inline_depth()

// Has the car manager brake for a racer in front of this driver's car.
static __forceinline void BrakeForRacer(CRacer *racer, CB3TrafficVehicle *by) { InduceTrafficVehicleCrash(&g_carMgr, (CRacer *)by, racer, 1); }
bool __stdcall CarCheckLane(CTrafficCar *car, int type, unsigned char *side, unsigned char *exits, const CLaneEntry *entry);

// One point of a traffic path's lane table (0x12 bytes, CDistanceTable::lanePoints): per side (0..3) the
// offset into the next path and which path it leads to.
struct CLanePoint
{
    unsigned short offset[4];           // +0x00
    char           m_pad08[4];
    unsigned char  link[4];             // +0x0C index into g_trafficPaths, 0xFF = none
    char           m_pad10[2];
};

// The lane record as 0x1A09F0 reads it (CTrafficRoute's declared view stops at +0x4C).
struct CRouteView
{
    float           m_laneSpeed;               // +0x00
    char            m_pad04[0x24 - 4];
    float           m_flow;             // +0x24 (CTrafficCar::flow)
    char            m_pad28[0x30 - 0x28];
    float           m_pathParam;               // +0x30 path parameter
    char            m_pad34[4];
    CDistanceTable *m_gapTable;               // +0x38
    char            m_pad3C[0x47 - 0x3C];
    unsigned char   m_gapTableSlot;               // +0x47
    unsigned char   m_exitOffset;               // +0x48
    char            m_pad49[2];
    unsigned char   m_flags;            // +0x4B
    bool            m_exitSide;               // +0x4C direction (read as a byte, passed on as a bool)
    unsigned char   m_type;               // +0x4D
};

// ONLY-MATCHING: Advance has aligned locals, so it must call these two functions through wrappers.
static __forceinline void CallUpdateLaneLink(CPathLanes *path, CTrafficCar *car)
{
    UpdateLaneLink(path, 3, car);
}
static __forceinline void CallAttach(CTrafficRoute *route, CTrafficPath *path, bool scripted, bool flags)
{
    route->Attach(path, scripted, flags);
}
float TrafficCarJitter(const CTrafficCar *car);
float TrafficCarLaneOffset(CTrafficCar *car);
float TrafficCarGap(const CTrafficCar *self, const CTrafficCar *other);

// FUNCTION: 0x0019eba0
// Blends four control points with the spline basis table: position matrix = rows 0-3, tangent matrix = rows 4-7 of g_splineBasisFrame.
void SplineBasis(const CVec4 *ctrl0, const CVec4 *ctrl1, const CVec4 *ctrl2, const CVec4 *ctrl3, CMatrix *posOut, CMatrix *tangentOut)
{
    CONV_STACK(ctrl3);
    CONV_STACK(posOut);
#define SPLINE_ROW(dst, r) {     CVec4 w3 = *ctrl3 * g_splineBasisFrame[r].w;     CVec4 w2 = *ctrl2 * g_splineBasisFrame[r].z;     CVec4 w1 = *ctrl1 * g_splineBasisFrame[r].y;     CVec4 w0 = *ctrl0 * g_splineBasisFrame[r].x;    (dst).v = _mm_add_ps(_mm_add_ps(_mm_add_ps(w0.v, w1.v), w2.v), w3.v); }
    SPLINE_ROW(posOut->row[0], 0);
    SPLINE_ROW(posOut->row[1], 1);
    SPLINE_ROW(posOut->row[2], 2);
    SPLINE_ROW(posOut->row[3], 3);
    SPLINE_ROW(tangentOut->row[0], 4);
    SPLINE_ROW(tangentOut->row[1], 5);
    SPLINE_ROW(tangentOut->row[2], 6);
    SPLINE_ROW(tangentOut->row[3], 7);
#undef SPLINE_ROW
}

#pragma inline_depth(0)             // ONLY-MATCHING: CVec4::Normalise (0x11640) must be called here, not inlined
// FUNCTION: 0x0019f030
// Builds a route frame: the position row is the weighted sum of `a`'s rows, the forward row the weighted sum
// of `b`'s rows (normalised); then up = forward x ref and right = up x forward, each normalised.
// The pragmas inside must stay: they keep the Normalise calls out of line while the vector maths is inlined.
void BuildRouteFrame(const CVec4 *w, const CMatrix *a, const CMatrix *b, CMatrix *out, const CVec4 *ref)
{
#pragma inline_depth()
    out->row[3] = Vec4Add(Vec4Add(Vec4Add(a->row[0] * w->x, a->row[1] * w->y), a->row[2] * w->z), a->row[3] * w->w);
    out->row[2] = Vec4Add(Vec4Add(Vec4Add(b->row[0] * w->x, b->row[1] * w->y), b->row[2] * w->z), b->row[3] * w->w);
#pragma inline_depth(0)
    out->row[2].Normalise();
    CVec4 *up = &out->row[1];       // must stay taken before the cross product
#pragma inline_depth()
    *up = Vec4Cross(out->row[2], *ref);
#pragma inline_depth(0)
    up->Normalise();
#pragma inline_depth()
    out->row[0] = Vec4Cross(out->row[1], out->row[2]);
#pragma inline_depth(0)
    out->row[0].Normalise();
}
#pragma inline_depth()

// FUNCTION: 0x0019f1c0 ?Advance@CTrafficCar@@QAE_N_N@Z
// Moves a lane car along its path by speed * frame time. Bit 0 of m_flags is set when it crosses a path point; the
// car's frame (g_trafficFrames[index]) is rebuilt with GetFrame and shifted sideways by the clamped lane offset
// m_lateral. On a crossing it re-links the lane (unless the driver is scripted) and re-attaches the route.
// Returns false when the car is inactive or ran off the end of the path.
bool CTrafficCar::Advance(bool flags)
{
    m_flags &= 0xFE;
    if (!mode)
        return false;
    CTrafficFrame *frame = &g_trafficFrames[index];
    CTrafficPath *p = (path == 0xFF) ? 0 : &g_trafficPaths[path];
    int numPoints = p->curve.m_table->count;
    float step = speedMps * g_frameTime;
    float newParam = step / stepLength + pathParam;
    int segment = (int)pathParam;
    pathParam = newParam;
    if (newParam > (float)numPoints) {
        mode = 0;
        return false;
    }
    float frac = newParam - (float)segment;
    while (segment < numPoints && frac >= 1.0f) {
        float prevLen = stepLength;
        m_flags |= 1;
        segment++;
        CDistanceEntry *e = &p->curve.m_table->entries[segment];
        float len = e->distance - e[-1].distance;
        stepLength = len;
        if (len > 0.0f) {
            // Must stay two statements: the multiply comes before the divide.
            frac = (frac - 1.0f) * prevLen;
            frac /= len;
        }
        pathParam = (float)segment + frac;
    }
    GetFrame(pathParam, frame);
    frame->lanePos = frame->m.row[3];
    if (m_lateral != 0.0f) {
        float maxOffset = p->curve.m_table->entries[segment].width * kPoint28;
        float offset = ClampF(0.0f - m_lateral, 0.0f - maxOffset, maxOffset);
        frame->lanePos += frame->m.row[0] * offset;
    }
    CB3TrafficVehicle *driver = &g_trafficDrivers[driverIndex];
    if ((m_flags & 1) && !(m_flags & 4)) {
        if (!(driver->m_flags & 4))
            CallUpdateLaneLink((CPathLanes *)p, this);
        CallAttach((CTrafficRoute *)this, p, (driver->m_flags >> 2) & 1, flags);
    }
    return true;
}

// FUNCTION: 0x0019f3b0 ?SettleOnLane@CTrafficCar@@QAE_NXZ
// Marks the lane cells up to the car as its own. If another car owns its cell and their order in the lane's list is wrong,
// one of the two is taken out and put in again.
bool CTrafficCar::SettleOnLane()
{
    int i = pathParam;
    unsigned char *lane = g_laneCars;
    CTrafficPath *p = GetTrafficPath(path);
    int count = p->curve.m_table->count;
    if (i >= count) {
        i = count - 1;
    }
    unsigned char c = lane[i + p->laneBase];
    if (c == index) {
        return true;
    }
    if (TRAFFICCAR_NONE == c) {
        for (; i >= 0; i--) {
            if (lane[i + p->laneBase] != TRAFFICCAR_NONE) {
                break;
            }
            lane[i + p->laneBase] = index;
        }
        return true;
    }
    CTrafficCar *occ = &g_trafficCars[c];
    bool found = false;
    unsigned char k = index;
    if (k != TRAFFICCAR_NONE) {
        do {
            CTrafficCar *x = &g_trafficCars[k];
            if (k == c) {
                found = true;
            }
            k = x->carInFront;
        } while (TRAFFICCAR_NONE != k);
    }
    if (found) {
        if (pathParam > occ->pathParam) {
            float speed = occ->speedMps;
            ((CTrafficRoute *) occ)->Clear();
            SettleOnLane();
            ((CTrafficRoute *) occ)->Place(GetTrafficPath(occ->path), occ->pathParam, occ->laneOffset, occ->mode);
            occ->speedMps = speed;
            return true;
        }
        for (; i >= 0; --i) {
            if (lane[i + p->laneBase] != occ->index) {
                break;
            }
            lane[i + p->laneBase] = index;
        }
    } else if (pathParam < occ->pathParam) {
        float speed = speedMps;
        ((CTrafficRoute *) this)->Clear();
        ((CTrafficRoute *) this)->Place(p, pathParam, laneOffset, mode);
        speedMps = speed;
    }
    return true;
}

// FUNCTION: 0x0019f560
// The car's speed for this frame. It brakes for wrecks and racers in front (speedChange = the change of speed, speedMps = the speed in
// m/s, laneSpeed = the lane's speed in mph), keeps its distance to the car in front on the lane (`carInFront`!) and to the vehicle
// m_owner, and otherwise does what `mode` says: 2 stop at stopDistance, 6 and 7 drive at 55% / 145% of the lane's speed.
void CTrafficCar::UpdateSpeed(int numFlow, bool skipA, bool skipB)
{
    if (mode == 0)
        return;
    CB3TrafficVehicle *drv = &g_trafficDrivers[driverIndex];
    if ((drv->m_flags & 4) && drv->m_type != 8) {
        speedChange = laneSpeed * krMphToMps - speedMps;
        speedMps = speedChange + speedMps;
        speedMps = MaxF(speedMps, 0.0f);
        return;
    }
    CTrafficFrame *fr = &g_trafficFrames[index];
    if (mode != 2 && mode != 6 && mode != 7) {
        mode = 1;
        stopDistance = -1.0f;
    }
    float reach, latLimit, dist, along;
    CVec4 d;
    if (g_trafficScripted) {
        reach = 30.0f;
        latLimit = 4.0f;
    } else {
        reach = 35.0f;
        latLimit = 10.0f;
    }
    if (!(drv->m_flags & 6)) {
        for (int i = 0; i < numFlow; i++) {
            SFlowCarView *c = (SFlowCarView *)g_flowCars[i];
            d.v = _mm_sub_ps(c->pos.v, fr->m.row[3].v);
            dist = d.Length();
            along = d.Dot(fr->m.row[2]);
            if (dist < reach && along > 0.0f) {
                float gap = dist - (c->body->halfLength + frontZ + 2.0f);
                gap = MaxF(gap, 0.0f);
                if (speedMps > gap * 0.5f && (mode == 1 || stopDistance < 0.5f)) {
                    if (!(skipA || skipB)) {
                        // ONLY-MATCHING, here and at `lat`: both arms of these tests do the same.
                        if ((int)drv > 0)
                            mode = 4;
                        else
                            mode = 4;
                        if ((int)c > 0)
                            panicSpeedChange = TrafficCarJitter(this);
                        else
                            panicSpeedChange = TrafficCarJitter(this);
                    }
                    float lat;
                    if ((int)drv > 0)
                        lat = DotCall(d, fr->m.row[0]);
                    else
                        lat = DotCall(d, fr->m.row[0]);
                    if (lat > -latLimit && lat < latLimit && Abs(d.y) < 2.0f && speedMps > 10.0f) {
                        BrakeForRacer((CRacer *)c, drv);
                        break;
                    }
                }
            }
        }
        if (!(drv->m_flags & 2)) {
            numFlow = g_raceState.numRacers;    // the parameter must stay used again
            for (int i = 0; i < numFlow; i++) {
                SRacerView *r = (SRacerView *)g_raceState.racers[i];
                if (r && r->active) {
                    d.v = _mm_sub_ps(r->pos.v, fr->m.row[3].v);
                    dist = LengthCall(d);
                    along = d.Dot(fr->m.row[2]);
                    if (dist < reach && along > 0.0f) {
                        float gap = dist - (r->body->halfLength + frontZ + 2.0f);
                        gap = MaxF(gap, 0.0f);
                        if (speedMps > gap * 0.5f && (mode == 1 || stopDistance < 0.5f)) {
                            if (!(skipA || skipB)) {
                                mode = 4;
                                panicSpeedChange = TrafficCarJitter(this);
                            }
                            float lat = DotCall(d, fr->m.row[0]);
                            if (lat > -latLimit && lat < latLimit && Abs(d.y) < 2.0f && speedMps > 10.0f) {
                                BrakeForRacer((CRacer *)g_slotCars[i].car, drv);
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    CTrafficFrame *frame = fr;              // the copy must stay
    CB3TrafficVehicle *&lead = drv;         // must stay the same variable; from the m_owner tests on it is the vehicle ahead
    if (carInFront != TRAFFICCAR_NONE && !(lead->m_flags & 4)) {
        CTrafficCar *k = &g_trafficCars[carInFront];
        d.v = _mm_sub_ps(g_trafficFrames[carInFront].m.row[3].v, frame->m.row[3].v);
        float gap = k->rearZ - frontZ + d.Length() - 2.5f;
        gapAhead = gap;                         // both stores must stay
        gapAhead = MaxF(gap, 0.0f);
        gap = gapAhead;
        if (gap < followDistance) {
            float want = gap / followDistance;
            want *= k->speedMps;
            want = MaxF(MaxF(want, gap * 0.8f), 0.0f);
            if (speedMps > want && (stopDistance < 0.0f || gapAhead < stopDistance)) {
                stopDistance = gapAhead;
                mode = 3;
                speedChange = (want - speedMps) * 0.153846160f;
            }
        }
    }
    if (m_owner != TRAFFICCAR_NONE && !(lead->m_flags & 4)) {
        lead = &g_trafficDrivers[m_owner];
        if (g_trafficTimedSections) {
            if (!lead->m_route || TrafficCarGap((const CTrafficCar *)lead->m_route, this) > 15.0f)
                m_owner = TRAFFICCAR_NONE;
        } else {
            if (((CTrafficAxle *)lead)[1].m_path != path) {
                d.v = _mm_sub_ps(((CTrafficAxle *)lead)[1].m_pos.v, frame->m.row[3].v);
                float lat = DotCall(d, frame->m.row[0]);
                if (lat < -3.5f || lat > krRoadWidth)
                    m_owner = TRAFFICCAR_NONE;
            }
            if (lead->m_placeFlags & 1)
                m_owner = 0;
        }
    }
    if (m_owner != TRAFFICCAR_NONE && !(lead->m_flags & 4)) {
        float gap;
        if (g_trafficTimedSections) {
            gap = TrafficCarGap((const CTrafficCar *)lead->m_route, this);
        } else {
            d.v = _mm_sub_ps(((CTrafficAxle *)lead)[1].m_pos.v, frame->m.row[3].v);
            gap = LengthCall(d) - 2.5f;
        }
        gap = MaxF(gap, 0.0f);
        if (gap < followDistance) {
            float share = gap / followDistance;
            float want = MaxF(MaxF(share * lead->m_speed, gap * 0.8f), 0.0f);
            if (speedMps > want && (stopDistance < 0.0f || stopDistance > gap)) {
                stopDistance = gap;
                mode = 5;
                speedChange = (want - speedMps) * 0.153846160f;
            }
        }
    }
    switch (mode) {
    case 2:
        speedChange = stopDistance * 0.8f - speedMps;
        speedChange = MinF(speedChange, 0.0f);
        break;
    case 3:
    case 5:
        break;
    case 4:
        speedChange = panicSpeedChange;
        break;
    case 6: {
        float mps = laneSpeed * krMphToMps;
        speedChange = (mps * 0.55f - speedMps) * 0.153846160f;
        break;
    }
    case 7: {
        float mps = laneSpeed * krMphToMps;
        float f = mps * 1.45f - speedMps;
        if (!(m_flags & CARFLAG_PENDING_LINK))
            speedChange = f * 0.153846160f;
        else
            speedChange = f * 0.285714298f;   // 2/7 (0x3B1E30)
        break;
    }
    default:
        speedChange = laneSpeed * krMphToMps - speedMps;
        if (!g_trafficTimedSections && gapTableSlot != 0xFF && gapTable != 0)
            speedChange = TrafficCarLaneOffset(this) + speedChange;
        speedChange = ClampF(speedChange, -0.1f, 0.08f);
        break;
    }
    speedMps = speedChange + speedMps;
    speedMps = MaxF(speedMps, 0.0f);
}

// FUNCTION: 0x0019fec0
float TrafficCarJitter(const CTrafficCar *car)
{
    if (car->panicSpeedChange < -0.1f || car->panicSpeedChange > kTenth)
        return car->panicSpeedChange;
    unsigned u = g_trafficRandom.Int();
    float r = (float)u * g_breakerRandScale * 5.0f - 2.0f;
    return ClampF(r, krLaneSpreadDown, krRoadEdgeC);      // must stay the named constants
}

// ---------------------------------------------------------------------------------------------
// CTrafficCar (lane record)

#pragma inline_depth(0)             // ONLY-MATCHING: UpdateFrame must call GetFrame, not inline it
// FUNCTION: 0x0019ff80
void CTrafficCar::UpdateFrame()
{
    GetFrame(pathParam, &g_trafficFrames[index]);
}

void BuildRouteFrame(const CVec4 *w, const CMatrix *a, const CMatrix *b, CMatrix *out, const CVec4 *ref);

// ONLY-MATCHING: GetFrame must call these functions through the wrappers here.
static __forceinline void BuildRouteFrameAt(const CVec4 *w, const CMatrix *a, const CMatrix *b, CMatrix *out,
                                            const CVec4 *ref)
{
    BuildRouteFrame(w, a, b, out, ref);
}

static __forceinline float TmGetX(const CVec4 &v) { return v.GetX(); }
static __forceinline float TmGetZ(const CVec4 &v) { return v.GetZ(); }
static __forceinline void TmSplineBasis(const CVec4 *a, const CVec4 *b, const CVec4 *c, const CVec4 *d, CMatrix *p,
                                        CMatrix *q)
{
    SplineBasis(a, b, c, d, p, q);
}
#pragma inline_depth()

// FUNCTION: 0x0019ffa0
// Frame of the route at parameter t, shifted sideways by laneOffset: samples the lane-edge vertices of the four
// path points around t, blends them across the lane, fits the cubic spline and builds the frame from it.
__declspec(noinline) void CTrafficCar::GetFrame(float t, CTrafficFrame *out)
{
    CONV_STACK(t);
    CONV_STACK(out);
    CTrafficPath *p = (path == 0xFF) ? 0 : &g_trafficPaths[path];
    CDistanceTable *tab = p->curve.m_table;
    CVec4 lat;
    lat.x = laneOffset;
    int count = tab->count;
    int i = (int)t;
    if (i >= count - 1) {
        i = count - 2;
        t = (float)(count - 1);
    }
    const CVec4 *points = tab->points;
    const CPathEdge *edges = tab->edges;
    CVec4 tv;                           // {t^3, t^2, t, 1}
    tv.w = 1.0f;
    t -= (float)i;
    // Each power must stay read back through the accessors.
    tv.z = t;
    tv.y = tv.GetZ() * tv.GetZ();
    tv.x = tv.GetY() * tv.GetZ();

    CVec4 ed[8];                       // left and right edge of the four points
    for (int k = 0; k < 4; k++) {
        int idx = i + k - 1;
        idx = Clamp(idx, 0, count - 1);
        ed[2 * k] = points[edges[idx].left];
        ed[2 * k + 1] = points[edges[idx].right];
    }

    CVec4 ahead = Lerp(ed[2], ed[4], TmGetZ(tv));
    CVec4 behind = Lerp(ed[3], ed[5], TmGetZ(tv));
    {
        CVec4 pt[4];
        pt[0] = Lerp(ed[0], ed[1], TmGetX(lat));
        pt[1] = Lerp(ed[2], ed[3], TmGetX(lat));
        pt[2] = Lerp(ed[4], ed[5], TmGetX(lat));
        pt[3] = Lerp(ed[6], ed[7], TmGetX(lat));

        CVec4 dir = Vec4Sub(ahead, behind);
        dir.Normalise();

        CMatrix posM, tanM;
        TmSplineBasis(&pt[0], &pt[1], &pt[2], &pt[3], &posM, &tanM);
        BuildRouteFrameAt(&tv, &posM, &tanM, &out->m, &dir);
    }
}

// FUNCTION: 0x001a03f0 ?Place@CTrafficRoute@@QAE_NPAUCTrafficPath@@MMH@Z
// Puts the car on the lane of `path` at path parameter `param` (lateral offset `offset`) and links it into
// the lane's car list, ordered by path parameter: `carInFront` is the next car further along the path, `carFollowing` the one before
// it. The neighbours must stay reached through GetTrafficCar, and `mode` must stay the last parameter.
bool CTrafficRoute::Place(CTrafficPath *path, float param, float offset, int mode)
{
    CONV_STACK(path);
    unsigned char *laneCars = g_laneCars;
    CTrafficCar *self = (CTrafficCar *)this;
    int idx = (int)param;
    self->mode = (unsigned char)Min(mode, 2);
    self->pathParam = param;
    self->laneOffset = ClampF(offset, 0.2f, 0.8f);
    self->path = path->ownIndex;
    self->m_flags |= 0x10;
    if (idx > 0) {
        CDistanceEntry *e = &path->curve.m_table->entries[idx];
        self->stepLength = e->distance - e[-1].distance;
    } else {
        self->stepLength = path->curve.m_table->entries[idx].distance;
    }
    self->speedMps = self->laneSpeed * krMphToMps;
    unsigned char c = laneCars[path->laneBase + idx];
    if (c != 0xFF) {
        CTrafficCar *other = &g_trafficCars[c];
        if (other->pathParam >= self->pathParam) {
            unsigned char next = other->carFollowing;
            self->carFollowing = next;
            if (next != 0xFF)
                GetTrafficCar(next)->carInFront = self->index;
            self->carInFront = other->index;
            other->carFollowing = self->index;
            for (int j = idx; j >= 0; j--) {
                unsigned char *slot = &laneCars[path->laneBase + j];
                if (*slot != other->index)
                    break;
                *slot = self->index;
            }
            return true;
        }
        while (self->pathParam > other->pathParam) {
            if (other->carInFront == 0xFF)
                goto noCar;
            other = &g_trafficCars[other->carInFront];
        }
        unsigned char next = other->carFollowing;
        if (next != 0xFF) {
            CTrafficCar *n = GetTrafficCar(next);
            self->carFollowing = next;
            n->carInFront = self->index;
        } else {
            self->carFollowing = 0xFF;
        }
        self->carInFront = other->index;
        other->carFollowing = self->index;
        return true;
    }
noCar:
    unsigned char first = path->firstCar;
    int j = idx;
    if (first != 0xFF) {
        CTrafficCar *f = GetTrafficCar(first);
        self->carFollowing = first;
        f->carInFront = self->index;
    }
    path->firstCar = self->index;
    for (; j >= 0; j--) {
        if (laneCars[path->laneBase + j] != 0xFF)
            break;
        laneCars[path->laneBase + j] = self->index;
    }
    return true;
}

// FUNCTION: 0x001a0600
// Removes the car from its lane: the neighbours' links, the path's nearest-car slot and every
// g_laneCars entry it occupies.
bool CTrafficRoute::Clear()
{
    CTrafficCar *self = (CTrafficCar *)this;
    unsigned char *laneCars = g_laneCars;
    CTrafficPath *path = GetTrafficPath(m_path);
    if (self->carFollowing != 0xFF)
        GetTrafficCar(self->carFollowing)->carInFront = self->carInFront;
    if (self->carInFront != 0xFF)
        GetTrafficCar(self->carInFront)->carFollowing = self->carFollowing;
    else
        path->firstCar = self->carFollowing;
    int count = path->curve.m_table->count;
    int start = (int)m_pathParam;
    if (start >= count)
        start = count - 1;
    for (int i = start; i >= 0; i--) {
        if (laneCars[path->laneBase + i] != self->index)
            break;
        if (self->carInFront != 0xFF)
            laneCars[path->laneBase + i] = self->carInFront;
        else
            laneCars[path->laneBase + i] = 0xFF;
    }
    int j = path->curve.m_table->count - 1;
    if (laneCars[path->laneBase + j] == self->index)
        laneCars[path->laneBase + j] = 0xFF;
    for (j--; j >= 0; j--) {
        if (laneCars[path->laneBase + j] == self->index)
            laneCars[path->laneBase + j] = laneCars[path->laneBase + j + 1];
    }
    self->carInFront = 0xFF;
    self->carFollowing = 0xFF;
    self->panicSpeedChange = 0.0f;
    return true;
}

// FUNCTION: 0x001a06f0
// Takes the car out of the queue of any traffic light.
void CTrafficCar::Unlink()
{
    CONV_STACK_THIS();
    for (int i = 0; i < g_trafficSystem.m_data->numLights; i++) {
        CTrafficLight *light = &g_trafficSystem.m_lights[i];
        for (int lane = 0; lane < light->m_lanes->numLanes; lane++) {
            if (light->m_queued[lane] == index) {
                light->m_queued[lane] = 0xFF;
                return;
            }
        }
    }
}

// FUNCTION: 0x001a0750
// Finds the first point (searching down from the car's position) of the lane table where this lane joins
// another path; *link receives that path, *dist and *pos the offset into it and the point's position. Must stay:
// table->count and table->lanePoints read again at each use, and `l` and `w` read in each arm.
bool CTrafficRoute::FindLink(CTrafficPath **link, float *dist, float *pos, unsigned char lane, bool keep)
{
    CTrafficPath *path = GetTrafficPath(m_path);
    unsigned cur = (unsigned) m_pathParam;
    unsigned end = keep ? cur + 1 : (m_exitOffset > 1 ? cur + 1 : cur + 3);
    CDistanceTable *table = path->curve.m_table;
    int count = table->count;
    unsigned short last = (unsigned short) end;
    if (last >= table->count) {
        last = (unsigned short) table->count;
        last--;
    }
    int side;
    if (lane) {
        side = keep ? 0 : 2;
    } else {
        side = keep ? 1 : 3;
    }
    for (int i = last; i >= (unsigned short) cur; i--) {
        CLanePoint *p = &((CLanePoint *) table->lanePoints)[i];
        bool isLast = i >= count - 1;
        int idx = (unsigned short) i;
        if (idx >= count) {
            continue;
        } else if (idx < 0 || 0xFF == ((CLanePoint *) table->lanePoints)[idx].link[side]) {
            continue;
        }
        if (keep) {
            unsigned char l = p->link[side];
            if (l == 0xFF) {
                continue;
            }
            unsigned short w = p->offset[side];
            *link = &g_trafficPaths[l];
            if (w == 0) {
                *dist = 0.0f;
                *pos = (float) i + 1.0f;
            } else {
                *dist = (float) w - 1.0f;
                *pos = (float) i;
            }
            return true;
        }
        unsigned char l = p->link[side];
        if (l == 0xFF) {
            continue;
        }
        unsigned short w = p->offset[side];
        *link = &g_trafficPaths[l];
        if (isLast) {
            unsigned short back = (i - cur - 1);
            if (back > 4) {
                back = 4;
            }
            *pos = (i - back);
            if (w > back)
                *dist = (float)(w - back);
            else
                *dist = 0.0f;
            return true;
        }
        *pos = (float) i;
        *dist = (float) w;
        return true;
    }
    return false;
}

// FUNCTION: 0x001a0940
void CTrafficCar::Reset()
{
    ResetCarFields(this);
}

// When the car passes a road node: picks the offset and the distance table for the way ahead and takes over that link's speed
// (in free traffic without a table with a random change of up to 15%).
// `path` is really the junction the route attaches to (its links list nodes and the points along them).
// FUNCTION: 0x001a09f0
void CTrafficRoute::Attach(CTrafficPath *path, bool scripted, bool flags)
{
    CONV_STACK(path);
    const CJunction *junction = (const CJunction *) path;
    CRouteView *r;
    r = (CRouteView *) this;
    if (r->m_flags & ROUTEFLAG_PENDING) {
        return;
    }
    for (int i = 0; i < junction->numLinks; ++i) {
        CRoadNode *node = &g_roadNodes[junction->links[LINK_NODE][i]];
        if (node->m_links->point[junction->links[LINK_POINT][i]] != (int) r->m_pathParam) {
            continue;
        }
        if (!scripted && !flags) {
            int offset = node->PickOffset((unsigned char *) & r->m_exitSide, r->m_type, junction->links[LINK_POINT][i], &r->m_flow);
            r->m_exitOffset = offset;
            r->m_gapTable = node->NextTable(r->m_exitSide, junction->links[LINK_POINT][i], offset, &r->m_gapTableSlot);
        }
        bool minus = r->m_exitSide != 0;
        int pt = junction->links[LINK_POINT][i];
        int off = r->m_exitOffset;
        const int k = minus ? pt - off : pt + off;
        r->m_laneSpeed = *(float *) node->m_speeds[k];
        CDistanceTable *table = r->m_gapTable;
        if (0 == table && !g_trafficTimedSections) {
            if (!g_trafficScripted) {
                const float j = g_trafficRandom.Float() - 0.5f;
                float scaled = (j + j) * r->m_laneSpeed;
                r->m_laneSpeed += scaled * 0.15f;
            }
        }
        return;
    }
}

// FUNCTION: 0x001a0b00
// If a lane change starts just in front of the car, asks CarCheckLane whether to take it and marks the car.
void UpdateLaneLink(CPathLanes *path, int offset, CTrafficCar *car)
{
    if (car->m_flags & CARFLAG_PENDING_LINK)
        return;
    for (int i = 0; i < path->numLanes; i++) {
        const CLaneEntry *entry = &g_laneEntries[path->lane[i]];
        if (entry->info->key == (int)car->pathParam + 4 + offset) {
            if (CarCheckLane(car, car->type, &car->exitSide, &car->exitOffset, entry))
                car->m_flags |= CARFLAG_PENDING_LINK;
            else
                car->m_flags &= ~CARFLAG_PENDING_LINK;
            return;
        }
    }
}

// FUNCTION: 0x001a0b70
// Steering offset toward the closest slower car on this car's lane (and, unless one was found on the lane itself,
// on its two neighbouring lanes), averaged over the cars found and clamped to +-12% of the car's laneSpeed.
float TrafficCarLaneOffset(CTrafficCar *car)
{
    CTrafficPath *path = GetTrafficPath(car->path);
    CLaneLimits *lim = (CLaneLimits *) car->gapTable;
    float *limit = &lim->limit[car->gapTableSlot];
    if (0.0f > *limit) {
        return 0.0f;
    }
    int count = 0;
    float result = 0.0f;
    unsigned char done = false;
    CTraffic traffic;
    CTrafficCar *n = traffic.NearestNeighbour(path, car);
    if (n) {
        float dist = path->curve.DistanceBetween(n->pathParam, car->pathParam);
        float own = *limit;
        if (own > Abs(dist)) {
            float va = Abs(car->speedMps - car->laneSpeed * krMphToMps);
            if (va > Abs(n->speedMps - n->laneSpeed * krMphToMps)) {
                count = 1;
                float m;
                CLaneLimits *nl = (CLaneLimits *) n->gapTable;
                if (!nl || (0xFF == n->gapTableSlot)) {
                    m = own;
                } else {
                    m = (nl->limit[n->gapTableSlot] + own) * 0.5f;
                }
                float over = Abs(dist) - m;
                if (Abs(over) > m * krRoadEdgeC) {
                    result = UnitSignOf(dist) * over * 0.150000006f;
                    done = true;
                } else {
                    result = 0.0f;
                }
            } else {
                result = 0.0f;
            }
        }
    }
    if (car->m_flags & 1) {
        int i = (int) car->pathParam;
        const CLanePoint *row = (const CLanePoint *) path->curve.m_table->lanePoints + i;
        car->sidePathA = row->link[2];
        car->sidePathB = row->link[3];
        car->sidePointA = row->offset[2];
        car->sidePointB = row->offset[3];
    }
    if (!done) {
        {
            int k = 0;
            while (k < 2) {
                float lim2;
                int other;
                unsigned char lane;
                if (k == 0) {
                    lim2 = ((CLaneLimits *) car->gapTable)->behind[car->gapTableSlot];
                    other = car->sidePointA;
                    lane = car->sidePathA;
                } else {
                    lim2 = ((CLaneLimits *) car->gapTable)->ahead[car->gapTableSlot];
                    other = car->sidePointB;
                    lane = car->sidePathB;
                }
                CTrafficPath *p2 = GetTrafficPath(lane);
                if (lim2 >= 0.0f) {
                    if (p2) {
                        if (other != 0xFFFF) {
                            float param = car->pathParam - Floor(car->pathParam) + other;
                            CTrafficCar *n2 = p2->CarNear(param);
                            if (n2) {
                                float d2 = path->curve.DistanceBetween(n2->pathParam, param);
                                if (((CLaneLimits *) car->gapTable)->tolerance > Abs(d2)) {
                                    count++;
                                    float m2;
                                    CLaneLimits *nl = (CLaneLimits *) n2->gapTable;
                                    if (nl && (0xFF != n2->gapTableSlot)) {
                                        if (!k) {
                                            m2 = ((nl->ahead)[n2->gapTableSlot] + lim2) * 0.5f;
                                        } else {
                                            m2 = ((nl->behind)[n2->gapTableSlot] + lim2) * 0.5f;
                                        }
                                    } else {
                                        m2 = lim2;
                                    }
                                    float gap = Abs(d2);
                                    float &over = gap;      // ONLY-MATCHING: the reference
                                    over -= m2;
                                    result = UnitSignOf(d2) * over * 0.150000006f;
                                }
                            }
                        }
                    }
                }
                k++;
            }
        }
    }
    if (count == 0) {
        return 0.0f;
    }
    float hi = car->laneSpeed * krRoadEdgeC;
    float lo = 0.0f - hi;
    return ClampF(result / count, lo, hi);
}

// FUNCTION: 0x001a0f50
// The gap in metres between two cars, less an extra length for the types 3 to 5 (probably the ones with a trailer).
float TrafficCarGap(const CTrafficCar *self, const CTrafficCar *other)
{
    CVec4 d;
    d.v = _mm_sub_ps(g_trafficFrames[self->index].m.row[3].v, g_trafficFrames[other->index].m.row[3].v);
    float gap = self->rearZ - other->frontZ + d.Length();
    if (gap < 0.0f)
        gap = 0.0f;
    unsigned char type = self->type;
    if (type == 3 || type == 5)
        gap -= 1.5f;
    else if (type == 4)
        gap -= krRoadWidth;
    return gap;
}
