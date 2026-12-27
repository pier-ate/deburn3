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
struct CCarMgr;
#define g_carMgr IN_OBJECT(g_world, 0x3c910, CCarMgr *)  // 0x0064B310 (hud/racestate.h; only its address is used here)
struct CRacerTimer { float timeLeft; char pad04[0x3C - 0x04]; };   // as in hud/countdownwidget.h
#define g_racerTimers IN_OBJECT(g_world, 0x3c418, CRacerTimer (*)[])  // 0x0064AE18
#define g_64ACE8 IN_OBJECT(g_world, 0x3c2e8, char (*)[])  // 0x0064ACE8 (gamemodes/offlinemodes.h)
void __stdcall ClearCrashingBodies(CEntityTable *table, int index);     // 0x00114D10 (surfaces.cpp)

typedef char CheckOff_PlayerInput[offsetof(CPlayerInput, m_1A28) == 0x1A28 && offsetof(CPlayerInput, m_1A24) == 0x1A24
                                  && offsetof(CPlayerInput, m_1A30) == 0x1A30 ? 1 : -1];
typedef char CheckOff_CarFields[offsetof(CCarFields, m_210) + 0x10 == 0x210 && offsetof(CCarFields, m_211) + 0x10 == 0x211 ? 1 : -1];
typedef char CheckOff_PlayerRacer[offsetof(CPlayerRacer, m_19BC) == 0x19BC ? 1 : -1];

// 0x73A1D0: the first racer (virtual slot 5 returns its position).
#define g_racerFirst ((CRacerPosSource *)&g_raceState.racerPool[0])

// FUNCTION: 0x0010edf0
bool CNetworkCarSlots::SetInput(CPlayerInput *in)
{
    CPlayerCar *car = (CPlayerCar *)this;
    car->m_input = in;
    ((CCarSlot9Base *)this)->CCarSlot9Base::Func_11A8F0(in);     // 0x11A8F0: the base's slot 6
    car->m_217 = 0;
    car->m_13FC = 0;
    car->m_1554 = false;
    return true;
}

// FUNCTION: 0x0010ee20
// Takes over the received velocity, spin and gear; the engine speed follows from the rear wheels.
void CPlayerCar::ApplyNetMotion()
{
    SetVelocityRatios(m_input->m_1A00);
    m_D0 = m_input->m_1A10;
    unsigned char g = m_input->m_1A22 & 7;
    m_gear = (g == 7) ? -1 : g;
    float f = MaxF(m_wheels[2].m_0C, m_wheels[3].m_0C);
    m_149C = m_144C[m_gear] * m_1468 * f;
    if (m_input->m_1A26 && m_gear == 1)
        m_149C *= 0.25f;
}

// FUNCTION: 0x0010eef0
// Puts the car at `mat`, with its wheels at rest and no forces on it.
void CPlayerCar::PlaceAt(const CMatrix *mat)
{
    CMatrix m;
    m.row[0] = mat->row[0];
    m.row[1] = mat->row[1];
    m.row[2] = mat->row[2];
    m.row[3] = mat->row[3];
    SetMasterMatrix((SMatHolder *)this, (const SMat4 *)&m);
    for (int i = 0; i < m_numWheels; i++)
        m_wheels[i].m_10 = m_wheels[i].m_14;
    ZeroForces();
}

// FUNCTION: 0x0010ef80
void CPlayerCar::ApplyNetFlags()
{
    if (m_input->m_1A25)
        m_1528 = 1;
    m_1446 = m_input->m_1A26 != 0;
}

// FUNCTION: 0x0010efb0
// Whether the car's physics should run: it is within 125 m of the first racer (140 m once it runs), in the loaded part of
// the world, and nothing has switched it off. `mat` must be read after the first call.
bool CPlayerCar::WeWantToDoPhysics()
{
    if (0 > WorldSectionAt(&g_worldStreams[0], &m_matrix->row[3])) {
        return false;
    }
    if (m_1554) {
        return false;
    }
    CMatrix *mat = m_matrix;
    register CVec4 buf;
    float distSq = LengthSq(Vec4Sub(*g_racerFirst->GetPos(&buf), mat->row[3]));
    if (m_input->m_1AA0) {
        if (krNearLeaveRangeSq < distSq) {
            return false;
        }
    }
    if (!m_input->m_1AA0) {
        if (distSq > krNearEnterRangeSq) {
            return false;
        }
    }
    if (m_input->m_1A98->disabled) {
        return false;
    }
    if (m_input->m_1A95) {
        return true;
    }
    return false;
}

// FUNCTION: 0x0010f080
// One of the ten small steps that move the car from where it is to where it should be.
void CPlayerCar::StepCorrection()
{
    if (m_input->m_1AA0) {
        CMatrix *m = m_matrix;
        CVec4 pos;
        pos = m->row[3];
        CMatrix r;
        r = *m * m_input->m_1A50;
        CVec4 newPos = Vec4Add(pos, m_input->m_1A30);
        m->row[0] = r.row[0];
        m->row[1] = r.row[1];
        m->row[2] = r.row[2];
        m->row[3] = newPos;
    }
    m_input->m_1A90--;
}

// FUNCTION: 0x0010f100
// Prepares the ten steps towards the received place, which goes to *out. False if a step would be longer than 5: then the
// car has to jump there.
bool __stdcall CPlayerCar::PrepareCorrection(CPlayerCar *car, CMatrix *out)
{
    CONV_STACK(car);
    CONV_STACK(out);
    CVec4 aligned;                      // not used, but must be here
    car->m_input->m_1A90 = 10;
    CPlayerInput *in = car->m_input;
    Func_FFDD0(in->m_1A90, &in->m_1A50, &in->m_19C0, &in->m_1A30, car->m_matrix);
    in = car->m_input;
    const CVec4 *v = &in->m_1A30;
    bool ok = true;
    if (!(Abs(v->x) <= 5.0f) || !(Abs(v->y) <= 5.0f) || !(Abs(v->z) <= 5.0f))
        ok = false;
    *out = car->m_input->m_19C0;
    return ok;
}

// FUN_10F200 must call Min, not expand it: this wrapper with inline_depth(0) does that.
#pragma inline_depth(0)
static __forceinline int MinOutOfLine(int a, int b) { return Min(a, b); }
#pragma inline_depth()

// FUNCTION: 0x0010f200
// The same for a car that is driving: the received place is old by some frames, so the physics first runs on from it for
// up to 8 steps. Puts the car back where it was if the ten steps will do.
bool __stdcall CPlayerCar::FUN_10F200(CPlayerCar *car, int arg, CMatrix *out)
{
    CONV_STACK(car);
    CONV_STACK(arg);
    CONV_STACK(out);
    CMatrix saved;
    saved.row[0].v = car->m_matrix->row[0].v;
    saved.row[1].v = car->m_matrix->row[1].v;
    saved.row[2].v = car->m_matrix->row[2].v;
    saved.row[3].v = car->m_matrix->row[3].v;
    car->PlaceAt(&car->m_input->m_19C0);
    if (car->WeWantToDoPhysics()) {
        CPlayerInput *tmp0 = car->m_input;
        car->Func_11C490(arg, MinOutOfLine(*(unsigned short *)& tmp0->pad1A96[0] - 1, 8));
    }
    const CMatrix *cur = car->m_matrix;
    out->row[0].v = cur->row[0].v;
    out->row[1].v = cur->row[1].v;
    out->row[2].v = cur->row[2].v;
    out->row[3].v = cur->row[3].v;
    car->m_input->m_1A90 = 10;
    Func_FFDD0(car->m_input->m_1A90, &car->m_input->m_1A50, car->m_matrix, &car->m_input->m_1A30, &saved);
    const CVec4 &d = car->m_input->m_1A30;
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
    ((CSlotCar *)car)->StartRaceCarCrashing(g_64ACE8, 0, slot, 0);
}

// Per-frame update of a network car. m_1A94 says that a full state has arrived, m_1A23 a short one; m_1A24 whether the car
// has crashed on its own machine, m_210 whether it has crashed here. m_1AA0 is set while its physics runs here.
__forceinline void CPlayerCar::Func_10F370(int arg)
{
    Slot7();
    if (!m_racer->m_19A8) {
        return;
    }
    m_20E = *(char *) & m_input->m_1A98->disabled != 0;
    CMatrix tmp;
    CPlayerInput *in;
    if (m_input->m_1A94) {
        m_input->m_1A94 = false;
        ApplyNetMotion();
        if (m_input->m_1A25) {
            m_1528 = 1;
        }
        m_1446 = m_input->m_1A26 != 0;
        m_1524 = m_input->m_1A28;
        if (m_input->m_1A24 == 0 && m_210 != 0) {
            int slot = m_racer->m_19BC;
            g_racerTimers[slot].timeLeft = -1.0f;
            ClearCrashingBodies((CEntityTable *) & g_carMgr, slot);
            V3();
            m_1554 = false;
            ApplyNetMotion();
            m_input->m_1A40 = FUN_10F200(this, arg, &tmp);
            m_input->m_1A40 = false;
        } else if (m_input->m_1A24 != 0 && m_210 == 0) {
            CallSlotCarStep(this, m_racer->m_19BC);
            m_input->m_1A40 = PrepareCorrection(this, &tmp);
            m_input->m_1A40 = false;
        } else if (m_210 != 0 && m_input->m_1A24 != 0) {
            m_input->m_1A40 = PrepareCorrection(this, &tmp);
        } else {
            m_input->m_1A40 = FUN_10F200(this, arg, &tmp);
        }
        in = m_input;
        if (in->m_1A40 && in->m_1AA0) {
            StepCorrection();
        } else if (!m_1554) {
            in->m_1A90 = 0;
            PlaceAt(&tmp);
        }
    } else if (m_input->m_1A23) {
        m_input->m_1A23 = false;
        ApplyNetMotion();
        ApplyNetFlags();
        m_1524 = m_input->m_1A28;
        m_input->m_1A40 = PrepareCorrection(this, &tmp);
        in = m_input;
        if (in->m_1A40 && in->m_1AA0) {
            StepCorrection();
        } else if (!m_1554) {
            in->m_1A90 = 0;
            PlaceAt(&tmp);
        }
    } else if (m_input->m_1A90 > 0) {
        StepCorrection();
    }
    bool isNear = WeWantToDoPhysics();
    in = m_input;
    if (in->m_1AA0 && !isNear) {
        in->m_1AA0 = false;
        StopPhysics();
    } else if (!in->m_1AA0) {
        if (isNear) {
            PlaceAt(&in->m_19C0);
            m_input->m_1AA0 = true;
            StartPhysics();
            if (m_210 == 0 && m_input->m_1A24 == 0) {
                float t = m_BC;
                ResetOnTrack(0, 0);
                Func_1204C0(t);
            } else {
                ((CVehicle *) this)->Refresh();
            }
        }
    }
    if (m_input->m_1AA0) {
        ((CCarSlot9Base *)this)->CCarSlot9Base::StepPhysics(arg);    // 0x11BE50: the base's slot 0
    }
}

// The network car's virtual functions are members of a class without data (vehicle/cartables.h says why); each has its
// body as a CPlayerCar member.
// FUNCTION: 0x0010f370
void CNetworkCarSlots::Update(int arg)
{
    ((CPlayerCar *)this)->Func_10F370(arg);
}

// Unpacks the received controls: throttle (5 bits), brake (3 bits), steering, boost (bit 3 of m_1A22) and the horn
// (probably, bit 4). The steering is turned round while the picture is mirrored (probably, g_graphicsManager +0xC).
__forceinline void CPlayerCar::Func_10F670()
{
    CPlayerInput *in = m_input;
    m_1414 = (float)(in->m_1A20 & 0x1F) * 0.032258064f;
    m_1404 = (float)(in->m_1A20 >> 5) * 0.14285715f;
    m_1408 = (float)in->m_1A21 * 0.007874016f;
    m_13FC = 0;
    if (*((char *)&g_graphicsManager + 0xC))
        m_1408 = 0.0f - m_1408;
    if ((in->m_1A22 & 8) && m_gear > 0)
        m_13FC = 4;
    if (in->m_1A22 & 0x10)
        m_13FC |= 8;
    m_1400 = m_13BC * m_1414;
    if (m_1400 > 1.0f)
        m_1400 = 1.0f;
    in->m_18FD = (m_13FC >> 3) & 1;
    ((CCarSlot9Base *)this)->CCarSlot9Base::Slot9();     // 0x11ECF0: the base's slot 9
}

// FUNCTION: 0x0010f670
void CNetworkCarSlots::Controls()
{
    ((CPlayerCar *)this)->Func_10F670();
}

// FUNCTION: 0x0010f770
void CNetworkCarSlots::ApplyInput()
{
    CPlayerCar *car = (CPlayerCar *)this;
    if (!car->m_racer->m_19A8) {
        car->m_flags1353 |= 3;
        Func_104840(0, car);
    }
    if (!car->m_input->m_1AA0) {
        car->m_flags1353 |= 3;
        Func_104840(0, car);
    }
    if (car->m_racer->m_1171)
        car->m_flags1353 |= 2;
}

// FUNCTION: 0x0010f7e0
// Resets the car's motion state: wheel contact flags, velocities, forces; then the slot-7 update.
// `v` must be declared before m_1524 is cleared.
void CPlayerCar::StopPhysics()
{
    m_1160 = 0;
    m_198 = 0;
    m_212 = 0;
    m_211 = 0;
    for (int i = 0; i < m_numWheels; i++) {
        m_wheels[i].m_63 = 0;
        m_wheels[i].m_60 = 0;
        m_wheels[i].m_28 = 0;
    }
    float *v = &m_B0;
    m_1524 = 0;
    m_D0.v = _mm_setzero_ps();
    m_E0.v = _mm_setzero_ps();
    v[0] = 0.0f;
    v[1] = 0.0f;
    v[2] = 0.0f;
    v[3] = 0.0f;
    m_C0 = m_matrix->row[2];
    ZeroForcesV();
    Slot7();
}

// FUNCTION: 0x0010f8a0
void CPlayerCar::StartPhysics()
{
    ZeroForcesV();
    Slot7();
}

// The network car's virtual functions, written out (vehicle/cartables.h).
extern const SRaceCarTable g_vtNetworkCar = {                                       // 0x003B1138
    CAR_SLOT(CNetworkCarSlots::Update), CAR_SLOT(CVehicle::ReleaseTuning), CAR_SLOT(CVehicle::StartCrashing), CAR_SLOT(CVehicle::StopCrashing),
    CAR_FREE(PlayerCar_GatherCrashContacts), CAR_SLOT(SVehicleFlags::Func_1A98D0), CAR_SLOT(CNetworkCarSlots::SetInput),
    CAR_SLOT(CNetworkCarSlots::ApplyInput), CAR_SLOT(CCarView::Func_120800), CAR_SLOT(CNetworkCarSlots::Controls) };
