// CB3TrafficVehicle: one car or truck in the traffic. Set-up and removal, the drive along its lane, trailers, changing to
// a joining lane, brake lights, indicators and horn, and moving out of the way of the racers (from 0x1A6B40).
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/inobject.h"
#include "traffic/trafficcar.h"
#include "physics/cardamage.h"
#include "world/trafficnet.h"           // CB3TrafficSystem (g_trafficSystem), CTrafficCar
#include "world/entitymgr.h"
#include <string.h>

// The file's own constants, in the original's order. Keep their names: they decide where some of them are stored.
#include "core/startvalue.h"
const float krUpdateRangeSq    = 62500.0f;
const float krOncomingRange    = 60.0f;
const float krDodgeKeepRange   = 20.0f;
const float krRacerPassedRange = 25.0f;
const float krDodgeRange       = 40.0f;
const float krDodgeSide        = 10.0f;
const float krFullLateral      = 1.0f;
const float krMinWheelRadius   = 0.1f;
const float krLateralFineStep  = 0.01f;
const float krLateralStep      = 0.03f;
const float krDodgePush        = 10.0f;
const float krBrakeSlope       = 0.1f;
const float krLeanLimit        = -0.05f;
const float krLeanStep         = 0.1f;
const float krRemoveRangeSq    = 75625.0f;
const float krCarSoundRange    = 100.0f;
const float krCarNearRange     = 16.0f;
const float krBlinkPeriod      = 0.6f;
const float krHornLength       = 3.0f;
const float krScanInterval     = 0.4f;
const float krSlowScanInterval = 0.8f;
const float krDodgeLateral     = 1.5f;
const float krFullBrake        = 1.0f;
const float krDodgeTimeNear    = 3.0f;
const float krDodgeTimeFar     = 2.0f;
const float krAxleSpeed        = 0.2f;

const float krHornTimes[25] = { 0.0f, 0.5f, 1.5f, 2.25f, StartValue(3.0f), 0.0f, 0.75f, 1.25f, 2.0f, 3.0f, 0.5f, 1.25f, 1.75f, 2.25f, 3.0f, 0.75f, 1.5f, 2.0f, 2.75f, 3.0f, 0.0f, 1.0f, 2.0f, 2.75f, 3.0f }; // 0x0041A440 the times of the horn's five patterns; the start-up function fills it from number 4 (0x0041A450) on

// The original file has these constants too, but where it reads them is not known. This function only keeps them.
inline float UnplacedConstants517(float r) { return r * krDodgeRange + r * krFullLateral + r * krMinWheelRadius + r * krBrakeSlope + r * krLeanLimit + r * krLeanStep + r * krFullBrake; }

// Both calls of ReleaseCar must go through this helper, or ReleaseCar (0x1A3970) and RemoveTrafficVehicle (0x111680) change.
static __forceinline void VehicleReleaseCar(CB3TrafficVehicle *v) { g_trafficSystem.ReleaseCar(v, true); }

#include "world/trafficaxle.h"
#include "core/conv.h"
#include <math.h>
#include "game/racers.h"                // g_raceState.numRacers / racers (0x73A19C / 0x73A1A8)

#include "core/maths.h"

#define g_frameTime IN_OBJECT(g_world, 0x1c, float *)  // 0x0060EA1C

// The body of CTrafficCar::Reset (src/world/trafficmodels.cpp), expanded where Update removes a vehicle. The flags must
// be read first and stored after rearZ.
static __forceinline void ResetRouteFields(CTrafficCar *c)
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

// Update must call UpdateLink through this wrapper, or CTrafficRoute::Attach (0x1A09F0) changes.
static __forceinline void TrafficUpdateLink(CB3TrafficVehicle *v)
{
    v->UpdateLink();
}

// The trailer removal and the -0.06 / -0.03 brake test must each be written as two cases that do the same.
// FUNCTION: 0x001a6b40 ?Update@CB3TrafficVehicle@@QAEXPAUCTrafficRacer@@H@Z
// Per frame, per traffic vehicle: works out which racers are
// close (m_racersInRange bit per racer, the g_trafficSystem near lists), removes a vehicle that ran off the end of its
// lane, then updates its link, places/reacts/drives it and runs the brake, indicator and horn timers.
void CB3TrafficVehicle::Update(CTrafficRacer *racers, int count)
{
    bool nearAny = false;
    m_lights = 0xD;
    for (int i = 0; i < count; i++) {
        if (!racers[i].active)
            continue;
        CVec4 d = Vec4Sub(m_matrix.row[3], racers[i].rangePos);
        d.y = 0.0f;
        float d2 = LengthSq(d);
        if (0 != (((d2 < krRemoveRangeSq) || (m_flags & TRAFFICFLAG_SPECIAL)) && (!(m_flags & TRAFFICFLAG_CRASHED)))) {
            nearAny = true;
            if ((d2 < krUpdateRangeSq) || (m_flags & TRAFFICFLAG_SPECIAL)) {
                m_racersInRange |= (1 << i);
            } else {
                m_racersInRange &= (~(1 << i));
            }
            g_trafficSystem.m_racerFlag[i][g_trafficSystem.m_numInRange[i]++] = m_index;
        } else {
            m_racersInRange &= (~(1 << i));
        }
    }
    {
        int i = 0;
        while (i < count) {
            CVec4 d = Vec4Sub(m_matrix.row[3], racers[i].pos);
            d.y = 0.0f;
            float dist = d.Length();
            g_trafficSystem.m_racerDist[i][m_index] = dist;
            if (nearAny) {
                if ((dist < krCarSoundRange) || (m_flags & TRAFFICFLAG_SPECIAL)) {
                    if (!(m_flags & TRAFFICFLAG_CRASHED)) {
                        if (dist < krCarNearRange) {
                            if (g_trafficSystem.m_numNearCars[i] < 8) {
                                g_trafficSystem.m_nearCarIds[i][g_trafficSystem.m_numNearCars[i]++] = m_index;
                            }
                        }
                        if (0x19 > g_trafficSystem.m_numAiNearCars[i]) {
                            g_trafficSystem.m_aiNearCarIds[i][g_trafficSystem.m_numAiNearCars[i]++] = m_index;
                        }
                    }
                }
            }
            i++;
        }
    }
    // `route` is the car's entry in the traffic flow (CTrafficCar), which knows its lane, its place on it and its speed.
    CTrafficCar *route = (CTrafficCar *)m_route;
    if (!route)
        return;
    int param = (int)route->pathParam;  // must stand before the mode test
    if (route->mode) {
        CTrafficPath *path = GetTrafficPath(route->path);
        if (param >= path->curve.m_table->count - 1 && !m_link) {
            Remove();
            return;
        }
        m_speed = route->speedMps;
        TrafficUpdateLink(this);
        if (nearAny) {
            if (m_placeFlags & 1) {
                m_placeFlags &= 0xFE;
                InitalisePosition();
            }
            if (!(m_flags & TRAFFICFLAG_SPECIAL) && !g_trafficTimedSections)
                DoTrafficBehaviour(racers, count);
            Drive();
            // The brake lights (0x10 in m_lights, half a second from the last braking), then the indicators (0x20 and 0x40,
            // until the change of lane is done) and the horn (2, flashing in the rhythm of krHornTimes).
            route = (CTrafficCar *)m_route;
            if (0.0f >= route->speedChange) {
                if (0.5f > m_speed)
                    m_brakeTime = 0.0f;
                if (route->mode == TRAFFICCAR_DRIVING) {
                    if (-0.06f > route->speedChange)
                        m_brakeTime = 0.0f;
                } else {
                    if (-0.03f > route->speedChange)
                        m_brakeTime = 0.0f;
                }
            }
            if (m_brakeTime >= 0.0f) {
                float brake = m_brakeTime + g_frameTime;
                m_brakeTime = brake;
                if (0.5f > brake)
                    m_lights |= 0x10;
                else
                    m_brakeTime = -1.0f;
            }
            if (m_blinkTime >= 0.0f) {
                float t6 = m_blinkTime * 1.6666666f;
                float phase = (m_blinkTime - (((int)t6) * krBlinkPeriod)) * 1.6666666f;
                float &blinkTime = m_blinkTime;     // must be stepped through a reference
                blinkTime += g_frameTime;
                if (0.5f > phase) {
                    if (m_blink & BLINK_RIGHT)
                        m_lights |= 0x20;
                    if (m_blink & BLINK_LEFT)
                        m_lights |= 0x40;
                } else if (m_trailer) {
                    if (!route->exitOffset && ((CTrafficAxle *)m_trailer)[1].m_path == route->path) {
                        m_blink = 0;
                        m_blinkTime = -1.0f;
                    }
                } else {
                    if (!route->exitOffset && ((CTrafficAxle *)this)[1].m_path == route->path) {
                        m_blink = 0;
                        m_blinkTime = -1.0f;
                    }
                }
            }
            if (m_hornState != HORN_ON)
                return;
            if (krHornLength > m_hornTime) {
                float t = m_hornTime;
                t += g_frameTime;
                m_hornTime = t;
                if (m_racerAhead[m_hornRacer] > 0.0f) {
                    if (t > krHornTimes[m_hornCycle * 5 + m_hornStep])
                        m_hornStep++;
                    if (m_hornStep % 2 == 0)
                        m_lights |= 2;
                }
            } else {
                m_hornState = HORN_DONE;
                m_hornTime = -1.0f;
            }
        } else {                        // no racer near: just carry it along with the flow
            m_placeFlags |= 1;
            m_matrix = g_trafficFrames[m_route->m_index].m;
            m_matrix.row[3] = Vec4Add(m_matrix.row[3], m_matrix.row[1] * m_wheelRadius);
        }
    } else {                            // the flow has given the car up: free its entry, its trailer and the car
        m_placeFlags |= 1;
        route->Unlink();
        m_route->Clear();
        CTrafficCar *r = (CTrafficCar *)m_route;                // CB3TrafficSystem::FreeRoute, expanded
        ResetRouteFields(r);
        r->carInFront = g_trafficSystem.m_routeCursor->index;
        g_trafficSystem.m_routeCursor = r;
        ClearSlotBit(g_trafficSystem.m_usedRoutes, r->index);
        r->m_flags &= ~CARFLAG_USED;
        m_route = 0;
        if (m_link) {
            m_link = 0;
            m_linkDist = -1.0f;
        }
        if (g_trafficTimedSections) {
            if (m_trailer)
                m_trailer->Remove();
        } else if (m_trailer && !(m_flags & TRAFFICFLAG_CRASHED)) {
            m_trailer->Remove();
        }
        VehicleReleaseCar(this);
        m_flags = 0;
    }
}
extern const float g_trafficTypeLean[];                 // 0x003A5E74 (by CB3TrafficVehicle::m_type; -> +0x15C)
#include "physics/vehiclestats.h"       // g_vehicleStats 0x00479560
#define g_trafficModelTab IN_OBJECT(g_vehicleStats, 0x88, const int (*)[])  // 0x004795E8 (0xB0 bytes per vehicle, indexed by m_modelIndex): CVehicleStats::m_springs, which starts with the mass
#define g_trafficScriptLock IN_OBJECT(g_world, 0x3b199, unsigned char *)  // 0x00649B99
#define g_trafficScriptDriver IN_OBJECT(g_world, 0x12b268, CB3TrafficVehicle **)  // 0x00739C68

// ==== data this file owns ====
extern const float g_trafficTypeLean[12] = {             // 0x003A5E74
    0.2f, 0.03f, 0.01f, 0.01f, 0.01f, 0.005f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f, 0.1f,
};

// FUNCTION: 0x001a7210 ?Setup@CB3TrafficVehicle@@QAE_NHE@Z
// Initialises a new vehicle for its type (flags & 1: scripted, of which there can be only one): the places of its axles
// and tow points from the model, how far it can lean, and its start values. The axles must be reset by the
// member function Reset.
bool CB3TrafficVehicle::Setup(int type, unsigned char flags)
{
    CTrafficAxle *axles = (CTrafficAxle *)this;
    m_linkDist = -1.0f;
    m_route = 0;
    m_link = 0;
    axles[0].Reset();
    axles[1].Reset();
    SCarPartModel *body = m_body;
    m_leader = 0;
    m_trailer = 0;
    m_rearAxle = 0.0f;
    m_frontAxle = 0.0f;
    if (body) {
        float radius = body->wheelScale;
        m_wheelRadius = radius;
        if (radius < 0.1f)
            m_wheelRadius = 0.1f;
        CVec4 point;
#define POINT(kind) (body->pointLists[kind]->pos)
        if (body->pointCounts[CAR_POINTS_FRONT_AXLE] > 0) { point = POINT(CAR_POINTS_FRONT_AXLE); m_frontAxle = point.z; }
        if (body->pointCounts[CAR_POINTS_REAR_AXLE] > 0) { point = POINT(CAR_POINTS_REAR_AXLE); m_rearAxle = point.z; }
        if (body->pointCounts[CAR_POINTS_FRONT_HITCH] > 0) { point = POINT(CAR_POINTS_FRONT_HITCH); m_frontHitch = point.z * -1.0f; }
        if (body->pointCounts[CAR_POINTS_REAR_HITCH] > 0) { point = POINT(CAR_POINTS_REAR_HITCH); m_rearHitch = point.z; }
#undef POINT
    }
    if (m_rearAxle == 0.0f && m_frontAxle == 0.0f)
        m_rearAxle = -0.5f;
    m_hornState = HORN_IDLE;
    m_hornRacer = -1;
    m_steerAngle = 0.0f;
    m_rollSin = 0.0f;
    m_rollCos = 1.0f;
    m_pitchSin = 0.0f;
    m_pitchCos = 1.0f;
    if (body) {
        m_pitchGain = krAxleSpeed / body->boxMax.x;
        m_rollGain = krAxleSpeed / body->boxMax.z;
    } else {
        m_pitchGain = 0.2f;
        m_rollGain = 0.2f;
    }
    m_type = (signed char)type;
    m_maxLean = g_trafficTypeLean[m_type];
    m_nextScan = 0.0f;
    m_dodgeTime = 1.0f;
    for (int i = 0; i < TRAFFIC_MAX_RACERS; i++)
        m_racerAhead[i] = 0.0f;
    m_flags = TRAFFICFLAG_USED;
    if (m_type > 5 && m_type < 11)      // the trains (ETrafficType)
        m_flags = TRAFFICFLAG_USED | TRAFFICFLAG_SPECIAL;
    m_light[0] = 0.3125f;
    m_light[1] = 0.247825757f;
    m_light[2] = -0.0931382477f;
    m_light[3] = 0.15f;
    m_light[4] = 0.146874994f;
    m_light[5] = -0.0851906464f;
    m_light[6] = -0.0785328001f;
    m_light[7] = -0.118749999f;
    m_light[8] = 0.065624997f;
    *(int *)&m_mass = g_trafficModelTab[m_modelIndex * 0x2C];
    if (flags & 1) {
        if (g_trafficScriptLock)
            return false;
        m_flags |= TRAFFICFLAG_SCRIPTED;
        g_trafficScriptDriver = this;
    }
    return true;
}

// FUNCTION: 0x001a75a0
// Takes the vehicle (and its trailer) out of the traffic.
void CB3TrafficVehicle::Remove()
{
    m_placeFlags |= 1;
    ReleaseRoute();
    if (g_trafficTimedSections) {
        if (m_trailer)
            m_trailer->Remove();
    } else if (m_trailer && !(m_flags & TRAFFICFLAG_CRASHED)) {
        m_trailer->Remove();
    }
    VehicleReleaseCar(this);
    m_flags = 0;
}

// FUNCTION: 0x001a7600 ?InitalisePosition@CB3TrafficVehicle@@QAEXXZ
// Places the vehicle on its lane and attaches both axles to the road. The name is the original's (from the PS2 build).
void CB3TrafficVehicle::InitalisePosition()
{
    CTrafficAxle *ax = (CTrafficAxle *)this;
    m_pitchSin = m_rollSin = 0.0f;                 // these five must be set in this order
    m_rollCos = 1.0f;
    m_steerAngle = 0.0f;
    m_pitchCos = 1.0f;
    CTrafficFrame *fr = &g_trafficFrames[m_route->m_index];
    m_matrix = fr->m;
    m_matrix.row[3] = Vec4Add(m_matrix.row[3], m_matrix.row[1] * m_wheelRadius);
    m_lanePos = m_matrix.row[3];
    {
        CVec4 t = Vec4Sub(m_lanePos, m_matrix.row[2] * 1.5f);
        ax[0].m_pos.x = t.x; ax[0].m_pos.y = t.y; ax[0].m_pos.z = t.z;
    }
    m_matrix.row[3] = Vec4Sub(ax[0].m_pos, m_matrix.row[2] * m_frontAxle);
    {
        CVec4 t = Vec4Add(m_matrix.row[3], m_matrix.row[2] * m_rearAxle);
        ax[1].m_pos.x = t.x; ax[1].m_pos.y = t.y; ax[1].m_pos.z = t.z;
    }
    ax[0].Attach(this);
    ax[1].Attach(this);
    CVec4 *at = &m_matrix.row[2];
    *at = Vec4Sub(ax[0].m_pos, ax[1].m_pos);
    if (!((at->x != 0.0f || at->y != 0.0f || at->z != 0.0f) && at->NormaliseLength() != 0.0f))
        *at = fr->m.row[2];
    m_matrix.row[3] = Vec4Sub(ax[0].m_pos, *at * m_frontAxle);
    m_matrix.row[1] = Vec4Add(ax[0].m_dir, ax[1].m_dir);
    if (m_matrix.row[1].NormaliseLength() == 0.0f)
        m_matrix.row[1].y = 1.0f;
    m_matrix.row[0] = Vec4Cross(m_matrix.row[1], m_matrix.row[2]);
    if (m_matrix.row[0].NormaliseLength() == 0.0f)
        m_matrix.row[0].x = 1.0f;
    m_matrix.row[1] = Vec4Cross(m_matrix.row[2], m_matrix.row[0]);
    if (m_matrix.row[1].NormaliseLength() == 0.0f)
        m_matrix.row[1].y = 1.0f;
    if (m_trailer)
        m_trailer->InitaliseTrailerPosition();
}

// The vehicle's forward axis from its two axles (z = 1 if they are in one place); DriveAxleAt also sets its position,
// m_frontAxle behind axle 0.
static __forceinline void DriveAxleDir(CB3TrafficVehicle *d)
{
    CTrafficAxle *ax = (CTrafficAxle *)d;
    d->m_matrix.row[2] = Vec4Sub(ax[0].m_pos, ax[1].m_pos);
    if (IsNearZero(d->m_matrix.row[2]) || d->m_matrix.row[2].NormaliseLength() == 0.0f)
        d->m_matrix.row[2].z = 1.0f;
}
static __forceinline void DriveAxleAt(CB3TrafficVehicle *d)
{
    CTrafficAxle *ax = (CTrafficAxle *)d;
    DriveAxleDir(d);
    d->m_matrix.row[3] = Vec4Sub(ax[0].m_pos, d->m_matrix.row[2] * d->m_frontAxle);
}

// FUNCTION: 0x001a7910 ?Drive@CB3TrafficVehicle@@QAEXXZ
// One driving step along the lane: moves axle 0 toward the lane's target, then rebuilds the vehicle's matrix from the two
// axles, rolls the wheels and eases the two lean values (m_pitchSin from braking, m_rollSin from turning).
// Must not lose or gain a named value from `route` to `dodge`: their number decides the order of a later product.
// g_frameTime must be read at each use.
void CB3TrafficVehicle::Drive()
{
    CTrafficAxle *ax = (CTrafficAxle *)this;
    CVec4 old;
    const CVec4 &from = ax[0].m_pos;
    old = from;
    // The named values from here to `dodge` count, see above.
    CTrafficRoute *route = m_route;
    int frame = route->m_index;
    CTrafficFrame *fr = &g_trafficFrames[frame];
    m_lanePos = fr->lanePos;
    float height = m_wheelRadius;
    m_lanePos = Vec4Add(m_lanePos, m_matrix.row[1] * height);
    CVec4 d0 = Vec4Sub(m_lanePos, old);
    float dist = d0.Length();
    float lateral = m_route->m_lateral;
    float right = d0.Dot(fr->m.row[0]);
    float side = lateral * right;
    float f = d0.Dot(fr->m.row[2]);
    float g;
    if (0.0f > f) {
        d0 = fr->m.row[2] * (0.0f - f);
        float over = f - 1.0f;
        float slow = over * 0.1f;
        float push = f * 2.0f;
        g = slow + push;
    } else {
        float over = f - 1.0f;
        g = over * 0.1f;
    }
    const float &speed = m_speed;       // must be a reference
    float pace = speed + g;
    float step = pace * g_frameTime;
    if (step > dist)
        step = dist;
    if (0.0f > step)
        step = 0.0f;
    float dodge = m_dodgeTime * 2.0f;
    float k = side > 0.0f ? 2.0f : 1.0f / dodge;
    {
    CVec4 delta;
    if (g_frameTime * 225.0f > speed * step)
        delta = Vec4Add(d0, fr->m.row[2] * (k * g_frameTime * 2250.0f));
    else
        delta = Vec4Add(d0, fr->m.row[2] * (speed * k * step * krDodgePush));
    if (IsNearZero(delta) || delta.NormaliseLength() == 0.0f)
        delta.z = 1.0f;
    CVec4 cr = Vec4Cross(delta, m_matrix.row[2]);
    float s;
    if (cr.y > 0.0f)
        s = cr.Length();
    else
        s = 0.0f - cr.Length();
    float diff = s - m_steerAngle;
    if (m_steerAngle > 0.0f) {
        if (diff > krLateralFineStep)
            s = m_steerAngle + krLateralFineStep;
        if (-krLateralStep > diff)
            s = m_steerAngle - krLateralStep;
    } else {
        if (diff > krLateralStep)
            s = m_steerAngle + krLateralStep;
        if (-krLateralFineStep > diff)
            s = m_steerAngle - krLateralFineStep;
    }
    m_steerAngle = s;
    float c = Sqrt(1.0f - s * s);
    delta.x = m_matrix.row[2].x * c - s * m_matrix.row[2].z;
    delta.z = m_matrix.row[2].x * s + c * m_matrix.row[2].z;
    float back = m_rearAxle;
    delta = Vec4Add(old, delta * step);
    // Axle 0 must be stored through `this`, not `ax`: the compiler then knows that these stores leave row 2 alone.
    ((CTrafficAxle *)this)->m_pos.x = delta.x;
    ((CTrafficAxle *)this)->m_pos.y = delta.y;
    ((CTrafficAxle *)this)->m_pos.z = delta.z;
    delta = Vec4Add(m_matrix.row[3], CVec4(_mm_mul_ps(m_matrix.row[2].v, _mm_load1_ps(&back))));
    ax[1].m_pos.x = delta.x; ax[1].m_pos.y = delta.y; ax[1].m_pos.z = delta.z;
    }
    if (m_type == TRAFFICTYPE_TRAM || m_type == TRAFFICTYPE_MONORAIL) {
        ax[0].Follow(&m_lanePos);
        CVec4 tmp;
        tmp = ax[0].m_pos;
        ax[1].Follow(&tmp);
    }
    DriveAxleAt(this);
    if (!ax[0].Advance())
        ax[0].m_dir = fr->m.row[1];
    if (!ax[1].Advance())
        ax[1].m_dir = ax[0].m_dir;
    DriveAxleDir(this);
    float rd = m_matrix.row[2].Dot(m_matrix.row[0]);
    m_matrix.row[3] = Vec4Sub(ax[0].m_pos, m_matrix.row[2] * m_frontAxle);
    m_matrix.row[1] = Vec4Add(ax[0].m_dir, ax[1].m_dir);
    if (m_matrix.row[1].NormaliseLength() == 0.0f)
        m_matrix.row[1].y = 1.0f;
    m_matrix.row[0] = Vec4Cross(m_matrix.row[1], m_matrix.row[2]);
    if (m_matrix.row[0].NormaliseLength() == 0.0f)
        m_matrix.row[0].x = 1.0f;
    m_matrix.row[1] = Vec4Cross(m_matrix.row[2], m_matrix.row[0]);
    if (m_matrix.row[1].NormaliseLength() == 0.0f)
        m_matrix.row[1].y = 1.0f;
    if (m_body->numWheels > 0) {
        m_wheelAngle = step / m_wheelRadius + m_wheelAngle;
        if (m_wheelAngle > 628.31854f)
            m_wheelAngle -= 628.31854f;
        else if (-628.31854f > m_wheelAngle)
            m_wheelAngle += 628.31854f;
    }
    if (!(m_flags & TRAFFICFLAG_SPECIAL)) {
        m_pitchSin *= 0.95f;
        float sway = ((CTrafficCar *)m_route)->speedChange * m_pitchGain * -0.05f;
        m_pitchSin = sway + m_pitchSin;
        m_pitchSin = ClampF(m_pitchSin, 0.0f - m_maxLean, m_maxLean);
        m_pitchCos = Sqrt(1.0f - m_pitchSin * m_pitchSin);
        m_rollSin *= 0.9f;
        m_rollSin = m_rollGain * rd * m_speed * m_speed * 0.1f + m_rollSin;
        m_rollSin = ClampF(m_rollSin, 0.0f - m_maxLean, m_maxLean);
        m_rollCos = Sqrt(1.0f - m_rollSin * m_rollSin);
    }
}

// FUNCTION: 0x001a8220 ?InitaliseTrailerPosition@CB3TrafficVehicle@@QAEXXZ
// Places this vehicle and every one towed behind it: copies the lead's state,
// derives the trailer's two axles from the lead's matrix and refreshes the racer distance lists.
// `prod` must be a copy that is scaled in a second statement.
void CB3TrafficVehicle::InitaliseTrailerPosition()
{
    CB3TrafficVehicle *t = this;
    do {
        CB3TrafficVehicle *p = t->m_leader;
        if (!p)
            return;
        CTrafficAxle *ax = (CTrafficAxle *)t;
        t->m_placeFlags = p->m_placeFlags;
        t->m_blink = p->m_blink;
        t->m_racersInRange = p->m_racersInRange;
        t->m_speed = p->m_speed;
        t->m_matrix = p->m_matrix;
        CVec4 at;
        at = p->m_matrix.row[2];
        CVec4 prod = at;
        prod = prod * t->m_leader->m_rearHitch;
        CVec4 base = Vec4Add(p->m_matrix.row[3], prod);
        t->m_matrix.row[2] = at;
        t->m_matrix.row[3] = Vec4Add(base, t->m_matrix.row[2] * t->m_frontHitch);
        if ((t->m_flags & TRAFFICFLAG_SPECIAL) && t->m_leader && (t->m_type == TRAFFICTYPE_TRAM || t->m_type == TRAFFICTYPE_MONORAIL)) {
            CVec4 v = Vec4Add(t->m_matrix.row[3], t->m_matrix.row[2] * t->m_frontAxle);
            ax[0].m_pos.x = v.x; ax[0].m_pos.y = v.y; ax[0].m_pos.z = v.z;
            ax[0].Attach(t);
        }
        {
            CVec4 v = Vec4Add(t->m_matrix.row[3], t->m_matrix.row[2] * t->m_rearAxle);
            CVec4 *pos = &ax[1].m_pos;
            pos->x = v.x; pos->y = v.y; pos->z = v.z;
        }
        ax[1].Attach(t);
        t->m_matrix.row[2] = Vec4Sub(base, ax[1].m_pos);
        if (t->m_matrix.row[2].NormaliseLength() == 0.0f)
            t->m_matrix.row[2].z = 1.0f;
        t->m_matrix.row[3] = Vec4Add(base, t->m_matrix.row[2] * t->m_frontHitch);
        t->m_matrix.row[1] = Vec4Add(p->m_matrix.row[1], ax[1].m_dir);
        if (t->m_matrix.row[1].NormaliseLength() == 0.0f)
            t->m_matrix.row[1].y = 1.0f;
        t->m_matrix.row[0] = Vec4Cross(t->m_matrix.row[1], t->m_matrix.row[2]);
        if (t->m_matrix.row[0].NormaliseLength() == 0.0f)
            t->m_matrix.row[0].x = 1.0f;
        t->m_matrix.row[1] = Vec4Cross(t->m_matrix.row[2], t->m_matrix.row[0]);
        if (t->m_matrix.row[1].NormaliseLength() == 0.0f)
            t->m_matrix.row[1].y = 1.0f;
        int numRacers = g_raceState.numRacers;
        for (int r = 0; r < numRacers; r++) {
            CVec4 d = Vec4Sub(t->m_matrix.row[3], g_raceState.racers[r]->Position());
            d.y = 0.0f;
            float dist = d.Length();
            CB3TrafficSystem &w = g_trafficSystem;
            w.m_racerDist[r][t->m_index] = dist;
            if (dist < 16.0f)
                w.m_nearCarIds[r][w.m_numNearCars[r]++] = t->m_index;      // g_nearTraffic / g_numNearTraffic
            if (dist < 100.0f)
                w.m_aiNearCarIds[r][w.m_numAiNearCars[r]++] = t->m_index;      // g_aiNearCarIds / g_aiNearCarCount
            w.m_racerFlag[r][w.m_numInRange[r]++] = t->m_index;
        }
        t = t->m_trailer;
    } while (t);
}

// FUNCTION: 0x001a8640 ?UpdateTrailerPosition@CB3TrafficVehicle@@QAEXXZ
// Per frame: re-places a towed vehicle behind the vehicle it follows (m_leader): the hitch point
// is the lead's position plus its forward row * m_rearHitch; the axles follow it, the matrix is rebuilt from them, the
// wheel roll angle advances and the racer distance lists are refreshed. If the lead is not being driven (m_placeFlags & 1),
// its matrix is just copied. (sic) For a tram and a monorail axle 1 is advanced twice and axle 0 never.
// m must be taken before the five copies, and must not replace m_matrix where that is written.
void CB3TrafficVehicle::UpdateTrailerPosition()
{
    CTrafficAxle *ax = (CTrafficAxle *)this;
    bool follow;
    if (!(m_flags & TRAFFICFLAG_SPECIAL))
        follow = false;
    else if (!m_leader)
        follow = false;
    else if (m_type == TRAFFICTYPE_TRAM || m_type == TRAFFICTYPE_MONORAIL)
        follow = true;
    else
        follow = false;
    CB3TrafficVehicle *p = m_leader;
    CMatrix *m = &m_matrix;
    m_placeFlags = p->m_placeFlags;
    m_blink = p->m_blink;
    m_racersInRange = p->m_racersInRange;
    m_speed = p->m_speed;
    m_lights = p->m_lights;
    if (!(m_placeFlags & 1)) {
        CVec4 *at = &m->row[2];
        CVec4 old, tgt;
        old = ax[1].m_pos;
        tgt = p->m_matrix.row[2] * p->m_rearHitch;
        tgt = Vec4Add(p->m_matrix.row[3], tgt);
        *at = Vec4Sub(tgt, old);
        if (at->NormaliseLength() == 0.0f)
            *at = p->m_matrix.row[2];
        m->row[3] = Vec4Add(tgt, *at * m_frontHitch);
        {
            CVec4 t = Vec4Add(m->row[3], *at * m_rearAxle);
            CVec4 &p1 = ax[1].m_pos;
            p1.x = t.x; p1.y = t.y; p1.z = t.z;
        }
        if (!ax[1].Advance())
            ax[1].m_dir = p->m_matrix.row[1];
        if (follow) {
            ax[0].m_pos.x = tgt.x; ax[0].m_pos.y = tgt.y; ax[0].m_pos.z = tgt.z;
            if (!ax[1].Advance())
                ax[0].m_dir = p->m_matrix.row[1];
            ax[0].Follow(&tgt);
            CVec4 mid;
            mid = ax[0].m_pos;
            ax[1].Follow(&mid);
        }
        m_matrix.row[2] = Vec4Sub(tgt, ax[1].m_pos);
        if (m_matrix.row[2].NormaliseLength() == 0.0f)
            m_matrix.row[2].z = 1.0f;
        m_matrix.row[3] = Vec4Add(tgt, m_matrix.row[2] * m_frontHitch);
        m_matrix.row[1] = Vec4Add(p->m_matrix.row[1], ax[1].m_dir);
        if (m_matrix.row[1].NormaliseLength() == 0.0f)
            m_matrix.row[1].y = 1.0f;
        m_matrix.row[0] = Vec4Cross(m_matrix.row[1], m_matrix.row[2]);
        if (m_matrix.row[0].NormaliseLength() == 0.0f)
            m_matrix.row[0].x = 1.0f;
        m_matrix.row[1] = Vec4Cross(m_matrix.row[2], m_matrix.row[0]);
        if (m_matrix.row[1].NormaliseLength() == 0.0f)
            m_matrix.row[1].y = 1.0f;
        float moved = Vec4Sub(ax[1].m_pos, old).Length();
        if (m_body->numWheels > 0) {
            m_wheelAngle += moved / m_wheelRadius;
            if (m_wheelAngle > 628.318542f)
                m_wheelAngle -= 628.318542f;
            else if (-628.318542f > m_wheelAngle)
                m_wheelAngle += 628.318542f;
        }
    } else {
        m_matrix = p->m_matrix;
        unsigned char drv = ax[1].m_driver;
        ax[1] = ((CTrafficAxle *)m_leader)[1];
        ax[1].m_driver = drv;
    }
    int numRacers = g_raceState.numRacers;
    if (!(m_flags & TRAFFICFLAG_CRASHED)) {
        for (int r = 0; r < numRacers; r++) {
            CVec4 d = Vec4Sub(m_matrix.row[3], g_raceState.racers[r]->Position());
            d.y = 0.0f;
            float dist = d.Length();
            CB3TrafficSystem &w = g_trafficSystem;
            w.m_racerDist[r][m_index] = dist;
            // The lists hold 8 near cars and 25 cars for the AI. InitaliseTrailerPosition does not check that.
            if (dist < 16.0f && w.m_numNearCars[r] < 8)
                w.m_nearCarIds[r][w.m_numNearCars[r]++] = m_index;         // g_nearTraffic / g_numNearTraffic
            if (dist < 100.0f && w.m_numAiNearCars[r] < 25)
                w.m_aiNearCarIds[r][w.m_numAiNearCars[r]++] = m_index;         // g_aiNearCarIds / g_aiNearCarCount
            w.m_racerFlag[r][w.m_numInRange[r]++] = m_index;
        }
        if (follow) {
            m->row[2] = -m->row[2];
            m->row[0] = -m->row[0];
        }
    }
}

// FUNCTION: 0x001a8c30
// Takes the vehicle off its lane and gives its lane car back.
void CB3TrafficVehicle::ReleaseRoute()
{
    if (m_route) {
        ((CTrafficCar *)m_route)->Unlink();
        m_route->Clear();
        g_trafficSystem.FreeRoute((CTrafficCar *)m_route);
        m_route = 0;
    }
    if (m_link) {
        m_link = 0;
        m_linkDist = -1.0f;
    }
}

// ==== data this file owns ====
extern const float g_trafficDodgeTime[14] = {            // 0x003A5EA4
    1.0f, 4.0f, 3.0f, 1.5f, 1.5f, 1.5f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.5f, 3.0f, 0.5f,
};
unsigned char g_trafficHornCycle;                        // 0x00499D20
// ==== end of data ====

// FUNCTION: 0x001a8c90
// Clears a vehicle; called from the traffic set-up loops (0x1A1100, 0x1A1813, 0x1A1E73). The memset undoes the four
// matrix rows set before it, in the original too. `zero` must be made at the top, and m_placeFlags read right after the memset.
void CB3TrafficVehicle::Reset()
{
    __m128 zero = _mm_setzero_ps();
    m_matrix.row[0] = g_vecX;
    m_matrix.row[1] = g_vecY;
    m_matrix.row[2] = g_vecZ;
    m_matrix.row[3] = g_vecOrigin;
    m_route = 0;
    m_link = 0;
    m_speed = 0.0f;
    m_linkDist = -1.0f;
    memset(&m_matrix, 0, 0x80);
    unsigned char f = m_placeFlags;
    m_lights = 0;
    m_blink = 0;
    m_racersInRange = 0;
    m_index = 0;
    m_hornState = HORN_IDLE;
    m_slot = 0;
    m_type = 0;
    m_colour = 0;
    m_leader = 0;
    m_trailer = 0;
    m_body = 0;
    m_next = 0;
    m_flags = 0;
    m_pitchSin = 0.0f;
    m_pitchCos = 1.0f;
    m_rollSin = 0.0f;
    m_rollCos = 1.0f;
    m_wheelAngle = 0.0f;
    m_12c = 0.0f;
    m_steerAngle = 0.0f;
    m_wheelRadius = 0.0f;
    m_dodgeTime = 1.0f;
    m_13c = 0.0f;
    m_hornRacer = -1;
    for (int t = 0; t < 3; t++)
        (&m_blinkTime)[t] = -1.0f;
    m_rearAxle = 0.0f;
    m_frontAxle = 0.0f;
    m_rollGain = 0.0f;
    m_pitchGain = 0.0f;
    m_maxLean = 0.0f;
    m_mass = 0.0f;
    m_pos = 0.0f;
    m_nextScan = 0.0f;
    m_rearHitch = 0.0f;
    m_frontHitch = 0.0f;
    m_placeFlags = f | 1;
    m_lanePos.v = zero;
    for (int i = 0; i < TRAFFIC_MAX_RACERS; i++)
        m_racerAhead[i] = 0.0f;
    m_modelIndex = 0;
    m_payload = 0;
    m_hornStep = 0;
    m_hornCycle = 0;
    g_trafficHornCycle = 0;
}

// FUNCTION: 0x001a8e80
// Looks for the next link; when it finds one and the route asked for
// it, clears the request.
void CB3TrafficVehicle::TryLink()
{
    bool pending = (m_route->m_flags >> 2) & 1;
    if (m_route->FindLink(&m_link, &m_linkDist, &m_pos, m_route->m_exitSide, pending) && pending) {
        m_route->m_exitOffset = 0;
        m_route->m_flags &= ~ROUTEFLAG_PENDING;
    }
}

// FUNCTION: 0x001a8ee0
// While joining a path: slow down behind the car already on it, or
// switch over once past the join point. Otherwise looks for the next link and sets the indicators.
void CB3TrafficVehicle::UpdateLink()
{
    CTrafficPath *link = m_link;
    if (link) {
        CTrafficRoute *route = m_route;
        if (route->m_pathParam >= m_pos) {
            EnterLink(link, m_linkDist);
            if (m_route->m_state == TRAFFICCAR_SLOWER || m_route->m_state == TRAFFICCAR_FASTER)
                m_route->m_state = TRAFFICCAR_DRIVING;
        } else {
            unsigned char laneCarId = g_laneCars[link->laneBase + (unsigned short)m_linkDist];
            CTrafficCar *carAhead;
            if (laneCarId != TRAFFICCAR_NONE)
                carAhead = GetTrafficCar(GetTrafficCar(laneCarId)->carFollowing);
            else
                carAhead = GetTrafficCar(link->firstCar);
            if (!carAhead)
                return;
            float gap = m_linkDist - carAhead->pathParam;
            if (gap < 3.0f) {
                if (m_pos - route->m_pathParam > gap)
                    route->m_state = TRAFFICCAR_SLOWER;
                else
                    route->m_state = TRAFFICCAR_FASTER;
            }
        }
    } else if (m_route->m_exitOffset > 0) {
        TryLink();
        if (m_link && m_route->m_exitOffset > 0)
            m_route->m_exitOffset--;
        if (!g_trafficScripted) {
            if (m_route->m_exitSide)
                m_blink |= BLINK_RIGHT;
            else
                m_blink |= BLINK_LEFT;
            if (m_blinkTime < 0.0f)
                m_blinkTime = 0.0f;
        }
    }
}

// FUNCTION: 0x001a9040
// Moves the vehicle onto `link` at parameter `dist`, with a random lateral offset.
void CB3TrafficVehicle::EnterLink(CTrafficPath *link, float dist)
{
    float offset = (float)((int)(g_trafficRandom.Int() % 1000) - 500) * 0.0002f + 0.5f;
    unsigned char ahead = m_route->m_carFollowing;
    if (ahead != TRAFFICCAR_NONE) {
        CTrafficRoute *car = TrafficRoute(ahead);
        if (car->m_owner == TRAFFICCAR_NONE) {
            if (m_trailer && !g_trafficTimedSections)
                car->m_owner = m_trailer->m_index;
            else
                car->m_owner = m_index;
        }
    }
    m_route->Clear();
    m_route->Place(link, dist, offset, 1);
    m_route->GetFrame(m_route->m_pathParam, &g_trafficFrames[m_route->m_index]);
    bool scripted = (m_flags >> 2) & 1;
    m_route->Attach(link, scripted, false);
    m_link = 0;
    m_linkDist = 0.0f;
    m_route->m_flags &= ~ROUTEFLAG_PENDING;
}
// ==== end of data ====

// Starts honking at racer i (one horn pattern of five, handed out in turn). Must be __forceinline.
__forceinline void CB3TrafficVehicle::StartHorn(int i)
{
    if (m_hornState == HORN_IDLE) {
        m_hornCycle = g_trafficHornCycle;
        m_hornState = HORN_ON;
        m_hornTime = 0.0f;
        m_hornStep = 0;
        g_trafficHornCycle = (g_trafficHornCycle + 1) % 5;
    }
    m_hornRacer = (signed char)i;
}

// FUNCTION: 0x001a9170
// How far ahead (or behind) each racer is, and a look at the racers within 60 m: the vehicle moves over for one that comes
// from behind or towards it, if it drives itself faster than 2 m/s. It looks every frame, but not again for 0.4 or 0.8
// seconds once it has moved over. `rel` must be declared and set in two statements, here and in the two functions below.
void CB3TrafficVehicle::DoTrafficBehaviour(CTrafficRacer *racers, int count)
{
    float now = g_worldTime;
    bool reacted = false;

    for (int i = 0; i < count; i++) {
        CVec4 rel;
        rel = Vec4Sub(racers[i].pos, m_matrix.row[3]);
        m_racerAhead[i] = rel.Dot(m_matrix.row[2]);
    }

    if (now > m_nextScan) {
        m_route->m_lateral = 0.0f;
        m_dodgeTime = 1.0f;
        m_nextScan = now;
        if (m_speed > 2.0f) {
            for (int i = 0; i < count; i++) {
                float dist = g_trafficRacerDist[i][m_index];
                if (dist >= 0.0f && dist < krOncomingRange) {
                    float dot = m_matrix.row[2].Dot(racers[i].velocity);
                    if (dot > 0.0f) {
                        if (ApplyNiceSameWayBehaviour(racers, i, dist)) {
                            m_nextScan = now + krScanInterval;
                            reacted = true;
                        }
                    } else if (ApplyNiceOncomingBehaviour(racers, i, dist)) {
                        m_nextScan = now + krSlowScanInterval;
                        reacted = true;
                    }
                }
            }
            if (reacted)
                return;
        }
        if (m_hornState == HORN_DONE) {
            m_hornState = HORN_IDLE;
            m_hornRacer = -1;
        }
    }
}

// FUNCTION: 0x001a9360
// A racer that drives the same way: move over, away from its side. racers[i] must be read at each use.
bool CB3TrafficVehicle::ApplyNiceSameWayBehaviour(CTrafficRacer *racers, int i, float dist)
{
    CTrafficFrame *frame = &g_trafficFrames[m_route->m_index];

    if (racers[i].hornOn) {
        if (dist < 40.0f && !(m_racerAhead[i] > 0.0f && dist >= krRacerPassedRange)) {
            CVec4 rel;
            rel = Vec4Sub(racers[i].pos, frame->m.row[3]);
            float side = rel.Dot(frame->m.row[0]);
            if (side > -krDodgeSide && side < krDodgeSide) {
                m_dodgeTime = MaxF(krDodgeTimeNear, m_dodgeTime);
                if (side > 0.0f)
                    m_route->m_lateral += krDodgeLateral;
                else
                    m_route->m_lateral -= krDodgeLateral;
                return true;
            }
        }
        return false;
    }

    if (dist < krRacerPassedRange && m_racerAhead[i] < 0.0f) {
        if (dist >= 10.0f)
            return false;
    }
    CVec4 rel;
    rel = Vec4Sub(racers[i].pos, frame->m.row[3]);
    float side = rel.Dot(frame->m.row[0]);
    if ((side > -6.0f && side < -1.0f) || (side > 1.0f && side < 6.0f)) {
        m_dodgeTime = MaxF(krDodgeTimeFar, m_dodgeTime);
        if (side > 0.0f)
            m_route->m_lateral += 1.0f;
        else
            m_route->m_lateral -= 1.0f;
        if (m_racerAhead[i] > 10.0f)
            StartHorn(i);
        return true;
    }
    return false;
}

// FUNCTION: 0x001a9600
// A racer that comes towards the vehicle: swerve if it is beside the lane, seen from where the vehicle will be when they
// meet. The failed tests must jump to the one `return dodged` at the end.
bool CB3TrafficVehicle::ApplyNiceOncomingBehaviour(CTrafficRacer *racers, int i, float dist)
{
    CTrafficFrame *frame = &g_trafficFrames[m_route->m_index];
    bool dodged = false;
    bool behind = true;

    if (m_racerAhead[i] < 0.0f) {
        if (dist >= krDodgeKeepRange)
            return false;
        behind = false;
    }

    const CVec4 *racerPos = &racers[i].pos;
    if (behind) {
        float side = Vec4Sub(*racerPos, frame->m.row[3]).Dot(frame->m.row[0]);
        if (!(side > -20.0f && side < 20.0f))
            goto done;
        CMatrix ahead;   // GetFrame writes only the matrix part of a frame
        m_route->GetFrame(m_route->m_pathParam + m_racerAhead[i] * 0.16666667f, (CTrafficFrame *)&ahead);
        CVec4 d = Vec4Sub(*racerPos, ahead.row[3]);
        float side2 = d.Dot(ahead.row[0]);
        if (!((side2 > -6.0f && side2 < -1.0f) || (side2 > 1.0f && side2 < 6.0f)))
            goto done;
        if (side2 > 0.0f)
            m_route->m_lateral += 1.5f;
        else
            m_route->m_lateral -= 1.5f;
        m_dodgeTime = MaxF(g_trafficDodgeTime[m_type], m_dodgeTime);
    } else {
        float side = Vec4Sub(*racerPos, frame->m.row[3]).Dot(frame->m.row[0]);
        if (!((side > -6.0f && side < -1.0f) || (side > 1.0f && side < 6.0f)))
            goto done;
        if (side > 0.0f)
            m_route->m_lateral += 1.5f;
        else
            m_route->m_lateral -= 1.5f;
        m_dodgeTime = MaxF(g_trafficDodgeTime[m_type], m_dodgeTime);
    }

    dodged = true;
    if (m_racerAhead[i] > 0.0f)
        StartHorn(i);
done:
    return dodged;
}
