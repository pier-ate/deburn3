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

const float krQueueReach = 0.8f;                                        // a car begins to stop for the light when its speed (m/s) is above this share of the metres left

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
#include "game/b3game.h"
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
#include "vehicle/poolcar.h"
#include "core/startvalue.h"

// The file's own constants, in the game's order.
const float krLaneStepUp     = 0.08f;                                  // from here to krRoadEdgeB the names are guesses; krFormationShare is 12 % (CalcFormationSpeedChange)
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
const float krFormationShare      = 0.12f;
const float krRoadWidth      = 3.5f;
const float krRoadWidthScale = 1.5f;
const float krRoadLength     = 15.0f;
const float krRoadWidthB     = 3.5f;
extern const float g_k3A5A58 = 0.28f;                                   // 0x003A5A58 the largest lane offset as a share of the segment's width; all files read this one
#define krRoadSlope g_k3A5A58
const float krRoadEdgeD      = 0.15f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants512(float r) { return r * krLaneStepUp + r * krLaneStepDown + r * krLaneSpreadUp + r * krLaneSpreadDown + r * krLaneShare + r * krLaneHalf + r * krLaneGap + r * krLaneShareLow + r * krRoadWide + r * krRoadNarrow + r * krRoadSpeedLow + r * krRoadSpeedHigh + r * krRoadNear + r * krRoadFar + r * krRoadLanes + r * krRoadLanePair + r * krRoadEdgeA + r * krRoadEdgeB + r * krFormationShare + r * krRoadWidth + r * krRoadWidthScale + r * krRoadLength + r * krRoadWidthB + r * krRoadSlope + r * krRoadEdgeD; }

// FUNCTION: 0x0019e6d0
// Switches the light: green -> amber -> red -> green, leaving out phases with no time set. On green the queued cars
// drive on, else the cars that come up to the line are stopped. (Without an amber time green stays, for the time of red.)
void CTrafficLight::Update(float now)
{
    float elapsed = now - m_phaseStart;
    switch (m_phase) {
    case LIGHTPHASE_GREEN:
        ReleaseCars();
        if (elapsed >= m_phaseLength) {
            if (m_timing->phaseTime[LIGHTTIME_AMBER] > 0.0f) {
                m_phase = LIGHTPHASE_AMBER;
                m_phaseLength = m_timing->phaseTime[LIGHTTIME_AMBER];
                m_phaseStart = now;
            } else if (m_timing->phaseTime[LIGHTTIME_RED] > 0.0f) {
                m_phase = LIGHTPHASE_GREEN;
                m_phaseLength = m_timing->phaseTime[LIGHTTIME_RED];
                m_phaseStart = now;
            }
        }
        break;
    case LIGHTPHASE_AMBER:
        g_trafficLights.QueueCars(this);
        if (elapsed >= m_phaseLength) {
            if (m_timing->phaseTime[LIGHTTIME_RED] > 0.0f) {
                m_phase = LIGHTPHASE_RED;
                m_phaseLength = m_timing->phaseTime[LIGHTTIME_RED];
                m_phaseStart = now;
            } else if (m_timing->phaseTime[LIGHTTIME_GREEN] > 0.0f) {
                m_phase = LIGHTPHASE_GREEN;
                m_phaseLength = m_timing->phaseTime[LIGHTTIME_GREEN];
                m_phaseStart = now;
            }
        }
        break;
    case LIGHTPHASE_RED:
        g_trafficLights.QueueCars(this);
        if (elapsed >= m_phaseLength) {
            if (m_timing->phaseTime[LIGHTTIME_GREEN] > 0.0f) {
                m_phase = LIGHTPHASE_GREEN;
                m_phaseLength = m_timing->phaseTime[LIGHTTIME_GREEN];
                m_phaseStart = now;
            } else if (m_timing->phaseTime[LIGHTTIME_AMBER] > 0.0f) {
                m_phase = LIGHTPHASE_AMBER;
                m_phaseLength = m_timing->phaseTime[LIGHTTIME_AMBER];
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
// While the light is not green: on each lane, keep the queued car's distance to the line up
// to date, or find the first car before the line that has to brake for it now and queue it. The lane byte must stay read twice.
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
            float d = path->curve.DistanceAt((float)light->m_lanes->stopParam[i]) - path->curve.DistanceAt(at);
            if (d < 0.0f) {
                d = 0.0f;
            }
            if (TRAFFICCAR_STOPPING == car->mode) {
                car->stopDistance = d;
            }
            continue;
        }
        unsigned char *cars = g_laneCars;
        int approach = light->m_lanes->stopParam[i];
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
            float to = (float)light->m_lanes->approachParam[i];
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
    c->m_leavingVehicle = 0xFF;
    c->flow = 0.0f;
    c->exitSide = 0;
    c->lanesToExit = 0;
    c->sidePathA = 0xFF;
    c->sidePathB = 0xFF;
    c->sidePointA = 0xFFFF;
    c->sidePointB = 0xFFFF;
}

extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)
extern float g_breakerRandScale;                     // 0x0054F46C (fx/fxtypes.h)

static __forceinline float UnitSignOf(float x)
{
    union { float f; unsigned int u; } s;
    s.f = x;
    s.u = (s.u & 0xbf800000) | 0x3f800000;
    return s.f;
}
CSlotCar *__stdcall InduceTrafficVehicleCrash(CCarMgr *mgr, CRacer *other, CRacer *racer, int zero);   // 0x111750 (gamemodes/offlinemodes.h)

// ONLY-MATCHING: UpdateSpeed calls Length / Dot at some places and inlines them at the others.
#pragma inline_depth(0)
static __forceinline float LengthCall(const CVec4 &v) { return v.Length(); }
static __forceinline float DotCall(const CVec4 &a, const CVec4 &b) { return a.Dot(b); }
#pragma inline_depth()

// The traffic car `by` crashes, without touching anything, because the crashed car `racer` lies close in front of it.
static __forceinline void CrashBehindWreck(CRacer *racer, CB3TrafficVehicle *by) { InduceTrafficVehicleCrash(&g_carMgr, (CRacer *)by, racer, 1); }
bool __stdcall CarCheckLane(CTrafficCar *car, int type, unsigned char *side, unsigned char *exits, const CLaneEntry *entry);

// ONLY-MATCHING: Advance has aligned locals, so it must call these two functions through wrappers.
static __forceinline void CallUpdateLaneLink(CPathLanes *path, CTrafficCar *car)
{
    UpdateLaneLink(path, 3, car);
}
static __forceinline void CallAttach(CTrafficRoute *route, CTrafficPath *path, bool special, bool scripted)
{
    route->Attach(path, special, scripted);
}
float TrafficCarJitter(const CTrafficCar *car);
float CalcFormationSpeedChange(CTrafficCar *car);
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
// of `b`'s rows (normalised); then up = forward x ref and the first row = up x forward, each normalised. `ref` and the first row
// point to the left.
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
// car's frame (g_trafficFrames[index]) is rebuilt with GetFrame, and its lanePos is the place in it shifted sideways by the clamped
// m_lateral. On a crossing, unless a turn is pending, it looks for a turn (not for the special types, TRAFFICFLAG_SPECIAL) and
// re-attaches the route. Returns false when the car is inactive or ran off the end of the path.
bool CTrafficCar::Advance(bool scripted)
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
        mode = TRAFFICCAR_OFF;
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
        if (!(driver->m_flags & TRAFFICFLAG_SPECIAL))
            CallUpdateLaneLink((CPathLanes *)p, this);
        CallAttach((CTrafficRoute *)this, p, (driver->m_flags >> 2) & 1, scripted);
    }
    return true;
}

// FUNCTION: 0x0019f3b0 ?SettleOnLane@CTrafficCar@@QAE_NXZ
// Marks the lane cells up to the car as its own. If another car owns its cell: when it is ahead, the cells behind this one are taken
// from it; when their order in the lane's list is wrong, one of the two is taken out and put in again.
bool CTrafficCar::SettleOnLane()
{
    int i = pathParam;
    unsigned char *lane = g_laneCars;
    CTrafficPath *p = GetTrafficPath(path);
    int count = p->curve.m_table->count;
    if (i >= count) {
        i = count - 1;
    }
    unsigned char cellOwner = lane[i + p->laneBase];
    if (cellOwner == index) {
        return true;
    }
    if (TRAFFICCAR_NONE == cellOwner) {
        for (; i >= 0; i--) {
            if (lane[i + p->laneBase] != TRAFFICCAR_NONE) {
                break;
            }
            lane[i + p->laneBase] = index;
        }
        return true;
    }
    CTrafficCar *occ = &g_trafficCars[cellOwner];
    bool listedAhead = false;           // the owner stands in front of this car in the lane's list
    unsigned char ahead = index;
    if (ahead != TRAFFICCAR_NONE) {
        do {
            CTrafficCar *car = &g_trafficCars[ahead];
            if (ahead == cellOwner) {
                listedAhead = true;
            }
            ahead = car->carInFront;
        } while (TRAFFICCAR_NONE != ahead);
    }
    if (listedAhead) {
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
// The car's speed for this frame. Crashed traffic cars and crashing racers in front frighten it, and when it comes too
// close at more than 10 m/s it crashes too (speedChange = the change of speed, speedMps = the speed in
// m/s, laneSpeed = the lane's speed in mph). It keeps its distance to the car in front on the lane (`carInFront`!) and to the vehicle
// m_leavingVehicle, and otherwise does what `mode` says: stop at stopDistance, or drive slower (55%) or faster (145%) than the lane.
// `count`: the crashed traffic cars, below the racers. In timed sections and in scripted traffic it is not frightened, but it can crash.
void CTrafficCar::UpdateSpeed(int count, bool timedSections, bool scripted)
{
    if (mode == TRAFFICCAR_OFF)
        return;
    CB3TrafficVehicle *drv = &g_trafficDrivers[driverIndex];
    // Trains only keep to the speed of their path.
    if ((drv->m_flags & TRAFFICFLAG_SPECIAL) && drv->m_type != TRAFFICTYPE_TRAM) {
        speedChange = laneSpeed * krMphToMps - speedMps;
        speedMps = speedChange + speedMps;
        speedMps = MaxF(speedMps, 0.0f);
        return;
    }
    CTrafficFrame *fr = &g_trafficFrames[index];
    if (mode != TRAFFICCAR_STOPPING && mode != TRAFFICCAR_SLOWER && mode != TRAFFICCAR_FASTER) {
        mode = TRAFFICCAR_DRIVING;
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
    // Wrecks in front of it.
    if (!(drv->m_flags & (TRAFFICFLAG_CRASHED | TRAFFICFLAG_SPECIAL))) {
        for (int i = 0; i < count; i++) {
            CPoolCar *c = (CPoolCar *)g_crashedTraffic[i];
            d.v = _mm_sub_ps(c->m_ownDef.m.row[3].v, fr->m.row[3].v);
            dist = d.Length();
            along = d.Dot(fr->m.row[2]);
            if (dist < reach && along > 0.0f) {
                float gap = dist - (c->m_ownDef.model->boxMax.z + frontZ + 2.0f);
                gap = MaxF(gap, 0.0f);
                if (speedMps > gap * 0.5f && (mode == TRAFFICCAR_DRIVING || stopDistance < 0.5f)) {
                    if (!(timedSections || scripted)) {
                        // ONLY-MATCHING, here and at `lat`: both arms of these tests do the same.
                        if ((int)drv > 0)
                            mode = TRAFFICCAR_FRIGHTENED;
                        else
                            mode = TRAFFICCAR_FRIGHTENED;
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
                        CrashBehindWreck((CRacer *)c, drv);
                        break;
                    }
                }
            }
        }
        if (!(drv->m_flags & TRAFFICFLAG_CRASHED)) {
            count = g_raceState.numRacers;      // the parameter must stay used again
            for (int i = 0; i < count; i++) {
                CRacer *r = g_raceState.racers[i];
                if (r && r->progress.crashing) {
                    d.v = _mm_sub_ps(r->Position().v, fr->m.row[3].v);
                    dist = LengthCall(d);
                    along = d.Dot(fr->m.row[2]);
                    if (dist < reach && along > 0.0f) {
                        float gap = dist - (r->Definition().model->boxMax.z + frontZ + 2.0f);
                        gap = MaxF(gap, 0.0f);
                        if (speedMps > gap * 0.5f && (mode == TRAFFICCAR_DRIVING || stopDistance < 0.5f)) {
                            if (!(timedSections || scripted)) {
                                mode = TRAFFICCAR_FRIGHTENED;
                                panicSpeedChange = TrafficCarJitter(this);
                            }
                            float lat = DotCall(d, fr->m.row[0]);
                            if (lat > -latLimit && lat < latLimit && Abs(d.y) < 2.0f && speedMps > 10.0f) {
                                CrashBehindWreck((CRacer *)g_slotCars[i].car, drv);
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    CTrafficFrame *frame = fr;              // the copy must stay
    CB3TrafficVehicle *&lead = drv;         // must stay the same variable; from the m_leavingVehicle tests on it is the vehicle ahead
    // The car in front.
    if (carInFront != TRAFFICCAR_NONE && !(lead->m_flags & TRAFFICFLAG_SPECIAL)) {
        CTrafficCar *inFront = &g_trafficCars[carInFront];
        d.v = _mm_sub_ps(g_trafficFrames[carInFront].m.row[3].v, frame->m.row[3].v);
        float gap = inFront->rearZ - frontZ + d.Length() - 2.5f;
        gapAhead = gap;                         // both stores must stay
        gapAhead = MaxF(gap, 0.0f);
        gap = gapAhead;
        if (gap < followDistance) {
            float want = gap / followDistance;
            want *= inFront->speedMps;
            want = MaxF(MaxF(want, gap * 0.8f), 0.0f);
            if (speedMps > want && (stopDistance < 0.0f || gapAhead < stopDistance)) {
                stopDistance = gapAhead;
                mode = TRAFFICCAR_HELD_UP;
                speedChange = (want - speedMps) * 0.153846160f;
            }
        }
    }
    // The vehicle that turned off in front of it (m_leavingVehicle): forgotten once it is out of the way, else kept at a distance.
    if (m_leavingVehicle != TRAFFICCAR_NONE && !(lead->m_flags & TRAFFICFLAG_SPECIAL)) {
        lead = &g_trafficDrivers[m_leavingVehicle];
        if (g_trafficTimedSections) {
            if (!lead->m_route || TrafficCarGap((const CTrafficCar *)lead->m_route, this) > 15.0f)
                m_leavingVehicle = TRAFFICCAR_NONE;
        } else {
            if (((CTrafficAxle *)lead)[1].m_path != path) {
                d.v = _mm_sub_ps(((CTrafficAxle *)lead)[1].m_pos.v, frame->m.row[3].v);
                float lat = DotCall(d, frame->m.row[0]);
                if (lat < -3.5f || lat > krRoadWidth)
                    m_leavingVehicle = TRAFFICCAR_NONE;
            }
            if (lead->m_placeFlags & 1)
                m_leavingVehicle = 0;            // vehicle 0, not TRAFFICCAR_NONE: probably a mistake of the original
        }
    }
    if (m_leavingVehicle != TRAFFICCAR_NONE && !(lead->m_flags & TRAFFICFLAG_SPECIAL)) {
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
                mode = TRAFFICCAR_GIVING_WAY;
                speedChange = (want - speedMps) * 0.153846160f;
            }
        }
    }
    switch (mode) {
    case TRAFFICCAR_STOPPING:
        speedChange = stopDistance * 0.8f - speedMps;
        speedChange = MinF(speedChange, 0.0f);
        break;
    case TRAFFICCAR_HELD_UP:
    case TRAFFICCAR_GIVING_WAY:
        break;
    case TRAFFICCAR_FRIGHTENED:
        speedChange = panicSpeedChange;
        break;
    case TRAFFICCAR_SLOWER: {
        float mps = laneSpeed * krMphToMps;
        speedChange = (mps * 0.55f - speedMps) * 0.153846160f;
        break;
    }
    case TRAFFICCAR_FASTER: {
        float mps = laneSpeed * krMphToMps;
        float missing = mps * 1.45f - speedMps;
        if (!(m_flags & CARFLAG_PENDING_LINK))
            speedChange = missing * 0.153846160f;
        else
            speedChange = missing * 0.285714298f;   // 2/7 (0x3B1E30)
        break;
    }
    default:
        speedChange = laneSpeed * krMphToMps - speedMps;
        if (!g_trafficTimedSections && gapTableSlot != 0xFF && gapTable != 0)
            speedChange = CalcFormationSpeedChange(this) + speedChange;
        speedChange = ClampF(speedChange, -0.1f, 0.08f);
        break;
    }
    speedMps = speedChange + speedMps;
    speedMps = MaxF(speedMps, 0.0f);
}

// The change of speed per frame (m/s) of a frightened driver, picked once at random: mostly -0.15 or +0.12.
// FUNCTION: 0x0019fec0
float TrafficCarJitter(const CTrafficCar *car)
{
    if (car->panicSpeedChange < -0.1f || car->panicSpeedChange > kTenth)
        return car->panicSpeedChange;
    unsigned random = g_trafficRandom.Int();
    float change = (float)random * g_breakerRandScale * 5.0f - 2.0f;
    return ClampF(change, krLaneSpreadDown, krFormationShare);      // must stay the named constants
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

    CVec4 leftEdge = Lerp(ed[2], ed[4], TmGetZ(tv));
    CVec4 rightEdge = Lerp(ed[3], ed[5], TmGetZ(tv));
    {
        CVec4 pt[4];
        pt[0] = Lerp(ed[0], ed[1], TmGetX(lat));
        pt[1] = Lerp(ed[2], ed[3], TmGetX(lat));
        pt[2] = Lerp(ed[4], ed[5], TmGetX(lat));
        pt[3] = Lerp(ed[6], ed[7], TmGetX(lat));

        CVec4 toLeft = Vec4Sub(leftEdge, rightEdge);
        toLeft.Normalise();

        CMatrix posM, tanM;
        TmSplineBasis(&pt[0], &pt[1], &pt[2], &pt[3], &posM, &tanM);
        BuildRouteFrameAt(&tv, &posM, &tanM, &out->m, &toLeft);
    }
}

// FUNCTION: 0x001a03f0 ?Place@CTrafficRoute@@QAE_NPAUCTrafficPath@@MMH@Z
// Puts the car on the lane of `path` at path parameter `param` (lateral offset `offset`) and links it into
// the lane's car list, ordered by path parameter: `carInFront` is the next car further along the path, `carFollowing` the one before
// it. A `mode` above 2 becomes TRAFFICCAR_STOPPING. The neighbours must stay reached through GetTrafficCar, and `mode` must stay the
// last parameter.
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
// Removes the car from its lane: the neighbours' links, the path's first car and every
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
// Finds a point of the lane table where this lane joins another path to the right or left, searching from up to three points ahead
// back to the car's position; *link receives that path, *linkParam the point on it and *ownParam the point on this lane. `turning`: a
// turn instead of a change to the lane beside it (ELaneLink). Must stay: table->count and table->lanePoints read again at each use,
// and `other` and `there` read in each arm.
bool CTrafficRoute::FindLink(CTrafficPath **link, float *linkParam, float *ownParam, unsigned char toLeft, bool turning)
{
    CTrafficPath *path = GetTrafficPath(m_path);
    unsigned cur = (unsigned) m_pathParam;
    // How far ahead it looks: one point for a turn, or when it has more than one lane to cross; else three.
    unsigned end = turning ? cur + 1 : (m_lanesToExit > 1 ? cur + 1 : cur + 3);
    CDistanceTable *table = path->curve.m_table;
    int count = table->count;
    unsigned short last = (unsigned short) end;
    if (last >= table->count) {
        last = (unsigned short) table->count;
        last--;
    }
    int side;
    if (toLeft) {
        side = turning ? LANELINK_TURN_LEFT : LANELINK_LANE_LEFT;
    } else {
        side = turning ? LANELINK_TURN_RIGHT : LANELINK_LANE_RIGHT;
    }
    for (int i = last; i >= (unsigned short) cur; i--) {
        CLanePoint *point = &table->lanePoints[i];
        bool isLast = i >= count - 1;
        int index = (unsigned short) i;
        if (index >= count) {
            continue;
        } else if (index < 0 || 0xFF == table->lanePoints[index].link[side]) {
            continue;
        }
        if (turning) {
            unsigned char other = point->link[side];
            if (other == 0xFF) {
                continue;
            }
            // A turn arrives one point before the one it is linked to; if that is the path's first point, the car leaves this
            // lane one point later instead.
            unsigned short there = point->offset[side];
            *link = &g_trafficPaths[other];
            if (there == 0) {
                *linkParam = 0.0f;
                *ownParam = (float) i + 1.0f;
            } else {
                *linkParam = (float) there - 1.0f;
                *ownParam = (float) i;
            }
            return true;
        }
        unsigned char other = point->link[side];
        if (other == 0xFF) {
            continue;
        }
        unsigned short there = point->offset[side];
        *link = &g_trafficPaths[other];
        // At the last point the lane ends, so the car changes over earlier: at the point after its own, at most 4 back from the
        // end, and as many points earlier on the other lane. (On the last point itself i - cur - 1 is -1, which gives 4 too.)
        if (isLast) {
            unsigned short back = (i - cur - 1);
            if (back > 4) {
                back = 4;
            }
            *ownParam = (i - back);
            if (there > back)
                *linkParam = (float)(there - back);
            else
                *linkParam = 0.0f;
            return true;
        }
        *ownParam = (float) i;
        *linkParam = (float) there;
        return true;
    }
    return false;
}

// FUNCTION: 0x001a0940
void CTrafficCar::Reset()
{
    ResetCarFields(this);
}

// When the car passes a road node: picks the offset and the gaps to other cars for the way ahead and takes over that link's speed
// (in free traffic without a table with a random change of up to 15%). `special`: a type that keeps to its path (TRAFFICFLAG_SPECIAL);
// that one and a car of scripted traffic pick no new way.
// CJunction is the same record as CTrafficPath, seen as the list of the path's road nodes.
// FUNCTION: 0x001a09f0
void CTrafficRoute::Attach(CTrafficPath *path, bool special, bool scripted)
{
    CONV_STACK(path);
    const CJunction *junction = (const CJunction *) path;
    CTrafficCar *r;
    r = (CTrafficCar *) this;
    if (r->m_flags & ROUTEFLAG_PENDING) {
        return;
    }
    for (int i = 0; i < junction->numLinks; ++i) {
        CRoadNode *node = &g_roadNodes[junction->links[LINK_NODE][i]];
        if (node->m_links->point[junction->links[LINK_POINT][i]] != (int) r->pathParam) {
            continue;
        }
        if (!special && !scripted) {
            int offset = node->PickOffset(&r->exitSide, r->type, junction->links[LINK_POINT][i], &r->flow);
            r->lanesToExit = offset;
            r->gapTable = node->NextTable(*(bool *) &r->exitSide, junction->links[LINK_POINT][i], offset, &r->gapTableSlot);
        }
        bool minus = r->exitSide != 0;
        int pt = junction->links[LINK_POINT][i];
        int off = r->lanesToExit;
        const int k = minus ? pt - off : pt + off;
        r->laneSpeed = *(float *) node->m_speeds[k];
        CLaneLimits *table = r->gapTable;
        if (0 == table && !g_trafficTimedSections) {
            if (!g_trafficScripted) {
                const float random = g_trafficRandom.Float() - 0.5f;
                float scaled = (random + random) * r->laneSpeed;
                r->laneSpeed += scaled * 0.15f;
            }
        }
        return;
    }
}

// FUNCTION: 0x001a0b00
// If a turn starts 4 + `offset` points in front of the car, asks CarCheckLane whether to take it and marks the car.
void UpdateLaneLink(CPathLanes *path, int offset, CTrafficCar *car)
{
    if (car->m_flags & CARFLAG_PENDING_LINK)
        return;
    for (int i = 0; i < path->numLanes; i++) {
        const CLaneEntry *entry = &g_laneEntries[path->lane[i]];
        if (entry->info->key == (int)car->pathParam + 4 + offset) {
            if (CarCheckLane(car, car->type, &car->exitSide, &car->lanesToExit, entry))
                car->m_flags |= CARFLAG_PENDING_LINK;
            else
                car->m_flags &= ~CARFLAG_PENDING_LINK;
            return;
        }
    }
}

// FUNCTION: 0x001a0b70
// The change of speed that keeps the gaps of the car's gap table; none when the table has no gap for the lane (< 0).
// - The closest car on its lane counts when it is too near and this car is farther off its lane speed than that one: 15 % of what the gap is
//   off, if that is more than 12 % of the gap wanted.
// - Else the cars beside it on the two neighbouring lanes: 15 % of what the gap is off. With one on both sides the second
//   takes the place of the first.
// The result is divided by the number of cars that counted, also when only the last of them gave it (so with a car on both sides
// it is halved), and kept within +-12 % of the car's laneSpeed (mph).
float CalcFormationSpeedChange(CTrafficCar *car)
{
    CTrafficPath *path = GetTrafficPath(car->path);
    CLaneLimits *lim = car->gapTable;
    float *limit = &lim->limit[car->gapTableSlot];
    if (0.0f > *limit) {
        return 0.0f;
    }
    int count = 0;
    float result = 0.0f;
    unsigned char done = false;
    CTraffic traffic;
    CTrafficCar *nearest = traffic.NearestNeighbour(path, car);
    if (nearest) {
        float dist = path->curve.DistanceBetween(nearest->pathParam, car->pathParam);
        float own = *limit;
        if (own > Abs(dist)) {
            float offLaneSpeed = Abs(car->speedMps - car->laneSpeed * krMphToMps);
            if (offLaneSpeed > Abs(nearest->speedMps - nearest->laneSpeed * krMphToMps)) {
                count = 1;
                float wantedGap;
                CLaneLimits *otherTable = nearest->gapTable;
                if (!otherTable || (0xFF == nearest->gapTableSlot)) {
                    wantedGap = own;
                } else {
                    wantedGap = (otherTable->limit[nearest->gapTableSlot] + own) * 0.5f;
                }
                float over = Abs(dist) - wantedGap;
                if (Abs(over) > wantedGap * krFormationShare) {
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
    // On a new path point: the lanes beside it there (A to the left, B to the right).
    if (car->m_flags & 1) {
        int i = (int) car->pathParam;
        const CLanePoint *row = path->curve.m_table->lanePoints + i;
        car->sidePathA = row->link[LANELINK_LANE_LEFT];
        car->sidePathB = row->link[LANELINK_LANE_RIGHT];
        car->sidePointA = row->offset[LANELINK_LANE_LEFT];
        car->sidePointB = row->offset[LANELINK_LANE_RIGHT];
    }
    if (!done) {
        {
            int k = 0;
            while (k < 2) {
                float sideLimit;
                int other;
                unsigned char lane;
                if (k == 0) {
                    sideLimit = car->gapTable->sideLimitA[car->gapTableSlot];
                    other = car->sidePointA;
                    lane = car->sidePathA;
                } else {
                    sideLimit = car->gapTable->sideLimitB[car->gapTableSlot];
                    other = car->sidePointB;
                    lane = car->sidePathB;
                }
                CTrafficPath *sidePath = GetTrafficPath(lane);
                if (sideLimit >= 0.0f) {
                    if (sidePath) {
                        if (other != 0xFFFF) {
                            float param = car->pathParam - Floor(car->pathParam) + other;
                            CTrafficCar *sideCar = sidePath->CarNear(param);
                            if (sideCar) {
                                float sideDist = path->curve.DistanceBetween(sideCar->pathParam, param);    // measured on the car's own path
                                if (car->gapTable->sideRange > Abs(sideDist)) {
                                    count++;
                                    float wantedGap;
                                    CLaneLimits *otherTable = sideCar->gapTable;
                                    if (otherTable && (0xFF != sideCar->gapTableSlot)) {
                                        if (!k) {
                                            wantedGap = ((otherTable->sideLimitB)[sideCar->gapTableSlot] + sideLimit) * 0.5f;
                                        } else {
                                            wantedGap = ((otherTable->sideLimitA)[sideCar->gapTableSlot] + sideLimit) * 0.5f;
                                        }
                                    } else {
                                        wantedGap = sideLimit;
                                    }
                                    float gap = Abs(sideDist);
                                    float &over = gap;      // ONLY-MATCHING: the reference
                                    over -= wantedGap;
                                    result = UnitSignOf(sideDist) * over * 0.150000006f;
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
    float most = car->laneSpeed * krFormationShare;
    float least = 0.0f - most;
    return ClampF(result / count, least, most);
}

// FUNCTION: 0x001a0f50
// The gap in metres between the rear of `self` and the front of `other` behind it, less an extra length when `self` is a truck, a bus or
// a big rig.
float TrafficCarGap(const CTrafficCar *self, const CTrafficCar *other)
{
    CVec4 d;
    d.v = _mm_sub_ps(g_trafficFrames[self->index].m.row[3].v, g_trafficFrames[other->index].m.row[3].v);
    float gap = self->rearZ - other->frontZ + d.Length();
    if (gap < 0.0f)
        gap = 0.0f;
    unsigned char type = self->type;
    if (type == TRAFFICTYPE_TRUCK || type == TRAFFICTYPE_BUS)
        gap -= 1.5f;
    else if (type == TRAFFICTYPE_BIG_RIG)
        gap -= krRoadWidth;
    return gap;
}
