// The cars of the other players in an online race (0x10EDF0-0x10F8D0): takes over what the network sends about them
// (m_input), moves them smoothly to where they should be, and runs their physics while they are near.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include <string.h>
#include "core/maths.h"
#include "render/graphicsmgr.h"
#include "vehicle/playercar.h"
#include "core/conv.h"
#include "world/worldstream.h"

// WorldSectionAt (0x001AD4A0) and g_worldStreams: vehicle/vehiclesim.h (via playercar.h).
#include "game/racers.h"
#include "audio/sound3d.h"
#include "vehicle/cartables.h"
#include "vehicle/vehiclesim.h"
#include "traffic/carview.h"
#include <stddef.h>

// The file's own constants, in the original's order: 140 m and 125 m, squared.
const float krNearLeaveRangeSq = 19600.0f;
const float krNearEnterRangeSq = 15625.0f;

// The gravity that 0x109560, 0x109EA0 and 0x126520 read. It must be defined in this file, which does not read it.
#include "core/vec4init.h"
extern CVec4F g_gravity4;
CVec4F g_gravity4(0.0f, -20.0f, 0.0f, 0.0f);            // 0x0040A8A0

struct CEntityTable;
struct CRacerTimer { float timeLeft; char pad04[0x3C - 0x04]; };   // as in hud/countdownwidget.h
#define g_racerTimers IN_OBJECT(g_world, 0x3c418, CRacerTimer (*)[])  // 0x0064AE18
#define g_crashActionDirector IN_OBJECT(g_world, 0x3c2e8, CB3CrashActionDirector *)  // 0x0064ACE8 (gamemodes/offlinemodes.h)
void __stdcall ClearCrashingBodies(CEntityTable *table, int index);     // 0x00114D10 (entitytable.cpp)

typedef char CheckOff_PlayerInput[offsetof(CPlayerInput, m_netPowerslide) == 0x1A28 && offsetof(CPlayerInput, m_netCrashed) == 0x1A24
                                  && offsetof(CPlayerInput, m_posStep) == 0x1A30 ? 1 : -1];
typedef char CheckOff_CarFields[offsetof(CCarFields, m_crashed) + 0x10 == 0x210 && offsetof(CCarFields, m_touchingCar) + 0x10 == 0x211 ? 1 : -1];

// 0x73A1D0: the first racer (virtual slot 5 returns its position).
#define g_racerFirst ((CRacerPosSource *)&g_raceState.racerPool[0])

// FUNCTION: 0x0010edf0
bool CNetworkCarSlots::SetInput(CPlayerInput *in)
{
    CPlayerCar *car = (CPlayerCar *)this;
    car->m_input = in;
    ((CCarSlot9Base *)this)->CCarSlot9Base::PrepareCar(in);     // 0x11A8F0: the base's slot 6
    car->m_streamIndex = 0;
    car->m_buttons = 0;
    car->m_removed = false;
    return true;
}

// FUNCTION: 0x0010ee20
// Takes over the received velocity, spin and gear; the engine speed follows from the rear wheels.
void CPlayerCar::ApplyNetMotion()
{
    SetVelocityRatios(m_input->m_netVelocity);
    m_angVelocity = m_input->m_netSpin;
    unsigned char gear = m_input->m_netButtons & 7;
    m_gearbox.m_gear = (gear == 7) ? -1 : gear;
    float spinRate = MaxF(m_wheels[2].m_spinRate, m_wheels[3].m_spinRate);
    m_gearbox.m_engineSpeed = (&m_gearbox.m_ratioNeutral)[m_gearbox.m_gear] * m_gearbox.m_final * spinRate;
    if (m_input->m_netBoostStart && m_gearbox.m_gear == 1)
        m_gearbox.m_engineSpeed *= 0.25f;
}

// FUNCTION: 0x0010eef0
// Puts the car at `mat`, with its springs at rest (each at the height it has now) and no forces on it.
void CPlayerCar::PlaceAt(const CMatrix *mat)
{
    CMatrix m;
    m.row[0] = mat->row[0];
    m.row[1] = mat->row[1];
    m.row[2] = mat->row[2];
    m.row[3] = mat->row[3];
    SetMasterMatrix((SMatHolder *)this, (const SMat4 *)&m);
    for (int i = 0; i < m_numWheels; i++)
        m_wheels[i].m_lastRideHeight = m_wheels[i].m_rideHeight;
    ZeroForces();
}

// FUNCTION: 0x0010ef80
void CPlayerCar::ApplyNetFlags()
{
    if (m_input->m_netGoodStart)
        m_goodStart = 1;
    m_boostStart = m_input->m_netBoostStart != 0;
}

// FUNCTION: 0x0010efb0
// Whether the car's physics should run: it is within 125 m of the first racer (140 m once it runs), in the loaded part of
// the world, a state of it has arrived, and nothing has switched it off. `mat` must be read after the first call.
bool CPlayerCar::WeWantToDoPhysics()
{
    if (0 > WorldSectionAt(&g_worldStreams[0], &m_matrix->row[3])) {
        return false;
    }
    if (m_removed) {
        return false;
    }
    CMatrix *mat = m_matrix;
    register CVec4 buf;
    float distSq = LengthSq(Vec4Sub(*g_racerFirst->GetPos(&buf), mat->row[3]));
    if (m_input->m_localPhysics) {
        if (krNearLeaveRangeSq < distSq) {
            return false;
        }
    }
    if (!m_input->m_localPhysics) {
        if (distSq > krNearEnterRangeSq) {
            return false;
        }
    }
    if (m_input->m_player->disabled) {
        return false;
    }
    if (m_input->m_hasUpdate) {
        return true;
    }
    return false;
}

// FUNCTION: 0x0010f080
// One of the ten small steps that move the car from where it is to where it should be.
void CPlayerCar::StepCorrection()
{
    if (m_input->m_localPhysics) {
        CMatrix *m = m_matrix;
        CVec4 pos;
        pos = m->row[3];
        CMatrix r;
        r = *m * m_input->m_rotStep;
        CVec4 newPos = Vec4Add(pos, m_input->m_posStep);
        m->row[0] = r.row[0];
        m->row[1] = r.row[1];
        m->row[2] = r.row[2];
        m->row[3] = newPos;
    }
    m_input->m_correctionSteps--;
}

// FUNCTION: 0x0010f100
// Prepares the ten steps towards the received place, which goes to *out. False if one step would be longer than 5 m along any
// axis (the place is more than 50 m away): then the car has to jump there.
bool __stdcall CPlayerCar::PrepareCorrection(CPlayerCar *car, CMatrix *out)
{
    CONV_STACK(car);
    CONV_STACK(out);
    CVec4 aligned;                      // not used, but must be here
    car->m_input->m_correctionSteps = 10;
    CPlayerInput *in = car->m_input;
    StepTransformBetween(in->m_correctionSteps, &in->m_rotStep, &in->m_netMatrix, &in->m_posStep, car->m_matrix);
    in = car->m_input;
    const CVec4 *v = &in->m_posStep;
    bool ok = true;
    if (!(Abs(v->x) <= 5.0f) || !(Abs(v->y) <= 5.0f) || !(Abs(v->z) <= 5.0f))
        ok = false;
    *out = car->m_input->m_netMatrix;
    return ok;
}

// PredictCorrection must call Min, not expand it: this wrapper with inline_depth(0) does that.
#pragma inline_depth(0)
static __forceinline int MinOutOfLine(int a, int b) { return Min(a, b); }
#pragma inline_depth()

// FUNCTION: 0x0010f200
// The same for a car that is driving: the received place is old by some frames, so the physics first runs on from it for
// up to 8 steps. Puts the car back where it was if the ten steps will do. `dtBits` here and below is the frame time, a float
// whose bits are passed on as an int.
bool __stdcall CPlayerCar::PredictCorrection(CPlayerCar *car, int dtBits, CMatrix *out)
{
    CONV_STACK(car);
    CONV_STACK(dtBits);
    CONV_STACK(out);
    CMatrix saved;
    saved.row[0].v = car->m_matrix->row[0].v;
    saved.row[1].v = car->m_matrix->row[1].v;
    saved.row[2].v = car->m_matrix->row[2].v;
    saved.row[3].v = car->m_matrix->row[3].v;
    car->PlaceAt(&car->m_input->m_netMatrix);
    if (car->WeWantToDoPhysics()) {
        CPlayerInput *in = car->m_input;
        car->AdvanceSteps(dtBits, MinOutOfLine(*(unsigned short *)& in->m_stampsBehind[0] - 1, 8));
    }
    const CMatrix *cur = car->m_matrix;
    out->row[0].v = cur->row[0].v;
    out->row[1].v = cur->row[1].v;
    out->row[2].v = cur->row[2].v;
    out->row[3].v = cur->row[3].v;
    car->m_input->m_correctionSteps = 10;
    StepTransformBetween(car->m_input->m_correctionSteps, &car->m_input->m_rotStep, car->m_matrix, &car->m_input->m_posStep, &saved);
    const CVec4 &d = car->m_input->m_posStep;
    if (!(Abs(d.x) <= 5.0f))
        return false;
    if (!(Abs(d.y) <= 5.0f))
        return false;
    if (!(Abs(d.z) <= 5.0f))
        return false;
    car->PlaceAt(&saved);
    return true;
}

// Update must call CSlotCar::StartRaceCarCrashing through this wrapper, or StartRaceCarCrashing changes.
static __forceinline void CallSlotCarStep(CPlayerCar *car, int slot)
{
    ((CSlotCar *)car)->StartRaceCarCrashing(&g_crashActionDirector, 0, slot, 0);
}

// Per-frame update of a network car. Both flags say that a state of the car has arrived, and both states are complete:
// m_predictUpdate one that is used as soon as it comes in, so the car has to be run on by its age (PredictCorrection);
// m_timedUpdate one that waited until its time had come. m_netCrashed is whether the car has crashed on its own machine,
// m_crashed whether it has crashed here. m_localPhysics is set while its physics runs here.
__forceinline void CPlayerCar::UpdateNetworkCar(int dtBits)
{
    SetUpCollisionBools();
    if (!m_racer->progress.active) {
        return;
    }
    m_atRest = *(char *) & m_input->m_player->disabled != 0;
    CMatrix tmp;
    CPlayerInput *in;
    if (m_input->m_predictUpdate) {
        m_input->m_predictUpdate = false;
        ApplyNetMotion();
        if (m_input->m_netGoodStart) {
            m_goodStart = 1;
        }
        m_boostStart = m_input->m_netBoostStart != 0;
        m_powerslide = m_input->m_netPowerslide;
        if (m_input->m_netCrashed == 0 && m_crashed != 0) {
            int slot = m_racer->progress.slot;
            g_racerTimers[slot].timeLeft = -1.0f;
            ClearCrashingBodies((CEntityTable *) & g_carMgr, slot);
            StopCrashing();
            m_removed = false;
            ApplyNetMotion();
            m_input->m_smoothCorrection = PredictCorrection(this, dtBits, &tmp);
            m_input->m_smoothCorrection = false;
        } else if (m_input->m_netCrashed != 0 && m_crashed == 0) {
            CallSlotCarStep(this, m_racer->progress.slot);
            m_input->m_smoothCorrection = PrepareCorrection(this, &tmp);
            m_input->m_smoothCorrection = false;
        } else if (m_crashed != 0 && m_input->m_netCrashed != 0) {
            m_input->m_smoothCorrection = PrepareCorrection(this, &tmp);
        } else {
            m_input->m_smoothCorrection = PredictCorrection(this, dtBits, &tmp);
        }
        in = m_input;
        if (in->m_smoothCorrection && in->m_localPhysics) {
            StepCorrection();
        } else if (!m_removed) {
            in->m_correctionSteps = 0;
            PlaceAt(&tmp);
        }
    } else if (m_input->m_timedUpdate) {
        m_input->m_timedUpdate = false;
        ApplyNetMotion();
        ApplyNetFlags();
        m_powerslide = m_input->m_netPowerslide;
        m_input->m_smoothCorrection = PrepareCorrection(this, &tmp);
        in = m_input;
        if (in->m_smoothCorrection && in->m_localPhysics) {
            StepCorrection();
        } else if (!m_removed) {
            in->m_correctionSteps = 0;
            PlaceAt(&tmp);
        }
    } else if (m_input->m_correctionSteps > 0) {
        StepCorrection();
    }
    bool isNear = WeWantToDoPhysics();
    in = m_input;
    if (in->m_localPhysics && !isNear) {
        in->m_localPhysics = false;
        StopPhysics();
    } else if (!in->m_localPhysics) {
        if (isNear) {
            PlaceAt(&in->m_netMatrix);
            m_input->m_localPhysics = true;
            StartPhysics();
            if (m_crashed == 0 && m_input->m_netCrashed == 0) {
                float speed = m_speed;
                ResetOnTrack(0, 0);
                SetForwardSpeed(speed);
            } else {
                ((CVehicle *) this)->Refresh();
            }
        }
    }
    if (m_input->m_localPhysics) {
        ((CCarSlot9Base *)this)->CCarSlot9Base::StepPhysics(dtBits);    // 0x11BE50: the base's slot 0
    }
}

// The network car's virtual functions are members of a class without data (vehicle/cartables.h says why); each has its
// body as a CPlayerCar member.
// FUNCTION: 0x0010f370
void CNetworkCarSlots::Update(int dtBits)
{
    ((CPlayerCar *)this)->UpdateNetworkCar(dtBits);
}

// Unpacks the received controls: throttle (5 bits), brake (3 bits), steering, and of m_netButtons boost (8, in a forward gear)
// and the horn (0x10); its lowest three bits are the gear. The steering is turned round while the picture is mirrored.
__forceinline void CPlayerCar::UnpackControls()
{
    CPlayerInput *in = m_input;
    m_pedal = (float)(in->m_netPedals & 0x1F) * 0.032258064f;
    m_brake = (float)(in->m_netPedals >> 5) * 0.14285715f;
    m_steer = (float)in->m_netSteer * 0.007874016f;
    m_buttons = 0;
    if (g_graphicsManager.m_mirrored)
        m_steer = 0.0f - m_steer;
    if ((in->m_netButtons & 8) && m_gearbox.m_gear > 0)
        m_buttons = CARBUTTON_BOOST;
    if (in->m_netButtons & 0x10)
        m_buttons |= CARBUTTON_HORN;
    m_throttle = m_accelMultiplier * m_pedal;
    if (m_throttle > 1.0f)
        m_throttle = 1.0f;
    in->m_hornOn = (m_buttons >> 3) & 1;
    ((CCarSlot9Base *)this)->CCarSlot9Base::GetDrivingControls();     // 0x11ECF0: the base's slot 9
}

// FUNCTION: 0x0010f670
void CNetworkCarSlots::Controls()
{
    ((CPlayerCar *)this)->UnpackControls();
}

// FUNCTION: 0x0010f770
void CNetworkCarSlots::SetUpCollisionBools()
{
    CPlayerCar *car = (CPlayerCar *)this;
    if (!car->m_racer->progress.active) {
        car->m_collisionOff |= 3;
        ClearContactState(0, car);
    }
    if (!car->m_input->m_localPhysics) {
        car->m_collisionOff |= 3;
        ClearContactState(0, car);
    }
    if (car->m_racer->progress.retired)
        car->m_collisionOff |= 2;
}

// FUNCTION: 0x0010f7e0
// When the car's physics stops running here: clears its contacts, velocities and forces and switches its collisions off
// (SetUpCollisionBools, m_localPhysics is already false).
// `velocity` must be declared before m_powerslide is cleared.
void CPlayerCar::StopPhysics()
{
    m_surface = 0;
    m_contactKind = CONTACTKIND_NONE;
    m_touching = 0;
    m_touchingCar = 0;
    for (int i = 0; i < m_numWheels; i++) {
        m_wheels[i].m_onGround = 0;
        m_wheels[i].m_surface = 0;
        m_wheels[i].m_skidState = WHEEL_ROLLS;
    }
    float *velocity = &m_velocityX;     // and the speed behind it
    m_powerslide = POWERSLIDE_NONE;
    m_angVelocity.v = _mm_setzero_ps();
    m_angMomentum.v = _mm_setzero_ps();
    velocity[0] = 0.0f;
    velocity[1] = 0.0f;
    velocity[2] = 0.0f;
    velocity[3] = 0.0f;
    m_direction = m_matrix->row[2];
    ZeroForcesV();
    SetUpCollisionBools();
}

// FUNCTION: 0x0010f8a0
void CPlayerCar::StartPhysics()
{
    ZeroForcesV();
    SetUpCollisionBools();
}

// The network car's virtual functions, written out (vehicle/cartables.h).
extern const SRaceCarTable g_vtNetworkCar = {                                       // 0x003B1138
    CAR_SLOT(CNetworkCarSlots::Update), CAR_SLOT(CVehicle::ReleaseTuning), CAR_SLOT(CVehicle::StartCrashing), CAR_SLOT(CVehicle::StopCrashing),
    CAR_FREE(PlayerCar_GatherCrashContacts), CAR_SLOT(SStreamedBody::IsCarOutsideStream), CAR_SLOT(CNetworkCarSlots::SetInput),
    CAR_SLOT(CNetworkCarSlots::SetUpCollisionBools), CAR_SLOT(CCarView::DoCrashBreaker), CAR_SLOT(CNetworkCarSlots::Controls) };
