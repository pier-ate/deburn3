// CPlayerCar: a car in the race, whether driven by a local player, the AI or a network player, and the input it
// is driven by (CPlayerInput). CVehicle (vehiclesim.h), CCarEntity (carentity.h) and SCarBody
// (physics/cardamage.h) are other views of the same object. Many members are named by offset.
#ifndef VEHICLE_PLAYERCAR_H
#define VEHICLE_PLAYERCAR_H

#include "core/matrix.h"
#include "vehicle/vehiclesim.h"         // CVehicle (SetVelocityRatios)

struct CRacerAI;

// The racer record the car points at (+0x13F4): only two flags.
struct CPlayerRacer
{
    char pad000[0x1171];
    bool m_retired;                    // +0x1171
    char pad1172[0x19A8 - 0x1172];
    bool m_active;                    // +0x19A8
    char pad19A9[0x19BC - 0x19A9];
    signed char m_slot;             // +0x19BC (racer slot index)
};

// The record at CPlayerCar+0x1550 (0x1AA1+ bytes): the input / replay state of the car.
struct CPlayerInput
{
    char          pad0000[0x18FD];
    unsigned char m_hornFlash;           // +0x18FD
    char          pad18FE[0x19C0 - 0x18FE];
    CMatrix       m_netMatrix;           // +0x19C0
    CVec4         m_netVelocity;           // +0x1A00 velocity
    CVec4         m_netSpin;           // +0x1A10
    unsigned char m_netPedals;           // +0x1A20 low 5 bits throttle, high 3 bits
    signed char   m_netSteer;           // +0x1A21 steering
    unsigned char m_netButtons;           // +0x1A22 bits 0-2 gear (7 = reverse), 0x08, 0x10 flags
    bool          m_shortUpdate;           // +0x1A23
    char          m_netCrashed;           // +0x1A24
    bool          m_netGoodStart;           // +0x1A25
    bool          m_netBoostStart;           // +0x1A26
    char          pad1A27[1];
    int           m_netPowerslide;           // +0x1A28
    char          pad1A2C[0x1A30 - 0x1A2C];
    CVec4         m_posStep;           // +0x1A30
    bool          m_smoothCorrection;           // +0x1A40
    char          pad1A41[0x1A50 - 0x1A41];
    CMatrix       m_rotStep;           // +0x1A50
    int           m_correctionSteps;           // +0x1A90
    bool          m_fullUpdate;           // +0x1A94
    bool          m_hasUpdate;           // +0x1A95
    char          pad1A96[2];
    CRacerAI     *m_1A98;           // +0x1A98
    char          pad1A9C[4];
    bool          m_localPhysics;           // +0x1AA0
};

// Per-wheel record, 0xC0 bytes, array at CPlayerCar+0x870.
struct CPlayerWheel
{
    char  pad00[0x0C];
    float m_0C;                     // +0x0C speed ratio
    int   m_10;                     // +0x10
    int   m_14;                     // +0x14
    char  pad18[0x28 - 0x18];
    int   m_28;                     // +0x28
    char  pad2C[0x60 - 0x2C];
    unsigned short m_60;            // +0x60
    char  pad62[1];
    char  m_63;                     // +0x63
    char  pad64[0xC0 - 0x64];
};

// The slot-5 virtual of the racer at g_raceState.racerPool[0] (0x73A1D0): its position.
struct CRacerPosSource
{
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual const CVec4 *GetPos(CVec4 *buf);        // slot 5
};

// The car's data: a non-polymorphic aligned base placed after the vptr (+0x10).
struct CCarFields
{
    CMatrix       m_world;          // +0x10
    char          pad050[0xB0 - 0x50];
    float         m_velocityX;             // +0xB0
    float         m_velocityY;             // +0xB4
    float         m_velocityZ;             // +0xB8
    float         m_BC;             // +0xBC
    CVec4         m_direction;             // +0xC0
    CVec4         m_angVelocity;             // +0xD0
    CVec4         m_angMomentum;             // +0xE0
    CVec4         m_impulse;        // +0xF0
    CVec4         m_angImpulse;     // +0x100
    CVec4         m_force;          // +0x110
    CVec4         m_torque;         // +0x120
    CVec4         m_pushOut;            // +0x130
    char          pad140[0x198 - 0x140];
    int           m_contactKind;            // +0x198
    char          pad19C[0x204 - 0x19C];
    CMatrix      *m_matrix;         // +0x204
    char          pad208[0x20E - 0x208];
    bool          m_atRest;            // +0x20E
    char          pad20F[1];
    char          m_crashed;            // +0x210
    char          m_211;            // +0x211
    char          m_touching;            // +0x212
    char          pad213[0x217 - 0x213];
    char          m_streamIndex;            // +0x217
    char          pad218[0x870 - 0x218];
    CPlayerWheel  m_wheels[4];      // +0x870
    char          padB70[0x1160 - 0xB70];
    unsigned short m_surface;          // +0x1160
    char          pad1162[0x1169 - 0x1162];
    signed char   m_numWheels;      // +0x1169
    char          pad116A[0x1353 - 0x116A];
    unsigned char m_flags1353;      // +0x1353
    char          pad1354[0x13BC - 0x1354];
    float         m_accelMultiplier;           // +0x13BC
    char          pad13C0[0x13F4 - 0x13C0];
    CPlayerRacer *m_racer;          // +0x13F4
    char          pad13F8[0x13FC - 0x13F8];
    unsigned char m_buttons;           // +0x13FC
    char          pad13FD[3];
    float         m_throttle;           // +0x1400
    float         m_brake;           // +0x1404
    float         m_steer;           // +0x1408
    char          pad140C[0x1414 - 0x140C];
    float         m_pedal;           // +0x1414
    char          pad1418[0x1446 - 0x1418];
    bool          m_boostStart;           // +0x1446
    char          pad1447[0x144C - 0x1447];
    float         m_144C[4];        // +0x144C
    char          pad145C[0x1468 - 0x145C];
    float         m_finalDrive;           // +0x1468
    char          pad146C[0x149C - 0x146C];
    float         m_engineSpeed;           // +0x149C
    char          pad14A0[0x14C8 - 0x14A0];
    int           m_gear;           // +0x14C8
    char          pad14CC[0x1524 - 0x14CC];
    int           m_powerslide;           // +0x1524
    char          m_1528;           // +0x1528
    char          pad1529[0x1550 - 0x1529];
    CPlayerInput *m_input;          // +0x1550
    bool          m_1554;           // +0x1554


    void ZeroForces()
    {
        m_impulse = CVec4(_mm_setzero_ps());
        m_angImpulse = CVec4(_mm_setzero_ps());
        m_force = CVec4(_mm_setzero_ps());
        m_torque = CVec4(_mm_setzero_ps());
        m_pushOut = CVec4(_mm_setzero_ps());
    }
};

// A car in the race.
class CPlayerCar : public CCarFields
{
public:
    // The virtual functions have no bodies under these names. A car's table is one of those in vehicle/cartables.h
    // (local player 0x3B1160, AI 0x3B1240, network player 0x3B1138), which also holds the AI's and the network
    // players' versions (CAICarSlots, CNetworkCarSlots).
    virtual void V0();
    virtual void V1();
    virtual void V2();
    virtual void V3();
    virtual void V4();
    virtual void V5();
    virtual bool SetInput(CPlayerInput *in);        // slot 6
    virtual void SetUpCollisionBools();                           // slot 7
    virtual void V8();
    virtual void GetDrivingControls();                           // slot 9
    void UnpackControls();                             // the body of CNetworkCarSlots::Controls (networkcarphysics.cpp, inline)

    CVec4 VelocityAt(const CVec4 *p) const;     // 0x1066A0 (this=ECX, return slot=EAX, p on the stack, ret 4): m_velocityX + m_angVelocity x (p - position)

    // The same as CCarFields::ZeroForces. Must stay a second version, with plain __m128 stores: callers that make a
    // virtual call right after it need this one (0x10F8A0).
    void ZeroForcesV()
    {
        m_impulse.v = _mm_setzero_ps();
        m_angImpulse.v = _mm_setzero_ps();
        m_force.v = _mm_setzero_ps();
        m_torque.v = _mm_setzero_ps();
        m_pushOut.v = _mm_setzero_ps();
    }

    void UpdateNetworkCar(int arg);          // the body of CNetworkCarSlots::Update (networkcarphysics.cpp, inline)
    void UpdateDetailLevel();                 // 0x105BD0 (this=ESI)
    // 0x11BE50 is CCarSlot9Base::StepPhysics (below): the car base's own slot 0.
    void Brake(float v);          // 0x104CA0 (this=ECX, v on the stack, ret 4)
    void FollowSpeed();                 // 0x105150 (this=ECX)
    void GetRacingDrivingControls();                 // 0x105340 (this=EDI)
    static void __stdcall GetPreRaceDrivingControls(CPlayerCar *car);     // 0x104E20 (ret 4)
    // 0x11F890: defined as CVehicle::ResetOnTrack (src/vehicle/playercarrumble.cpp).
    bool ResetOnTrack(bool a, int b) { return ((CVehicle *)this)->ResetOnTrack(a, b); }
    void AdvanceSteps(int a, int b);     // 0x11C490 (this=EDI, two stack arguments, ret 8; src/vehicle/playercarrumble.cpp)
    // 0x10F200 (stdcall, car/arg/out on the stack): restores the car after a reset, stepping toward the saved matrix.
    static bool __stdcall PredictCorrection(CPlayerCar *car, int arg, CMatrix *out);
    // 0x1204C0 (this=EAX, t=XMM0; holds an aligned frame): CVehicle::SetForwardSpeed (playercarrumble.cpp).
    void Func_1204C0(float t) { ((CVehicle *)this)->SetForwardSpeed(t); }
    void EnterFullPhysics();                 // 0x106290 (this=EAX): racer-driver reset, then the matrix/force clear
    void LeaveFullPhysics();                 // 0x106150 (this=EAX; aicarphysics.cpp): car reset (timer/slot, forces, wheel flags)
    void SetSpeedAlongRoad();                 // 0x105AA0 (this=ESI; aicarphysics.cpp): re-aims the velocity along the car, re-selects the gear
    void UpdatePlayerPlace();                 // 0x106370 (this=ESI; aicarphysics.cpp): follow-racer state and ahead/behind blend
    void ApplyNetMotion();                  // 0x10EE20 (this=ESI)
    void PlaceAt(const CMatrix *m);  // 0x10EEF0 (m=EAX, this=ESI)
    void ApplyNetFlags();                  // 0x10EF80
    bool WeWantToDoPhysics();                  // 0x10EFB0 (this=ESI)
    void StepCorrection();                  // 0x10F080 (this=EAX)
    static bool __stdcall PrepareCorrection(CPlayerCar *car, CMatrix *out);   // 0x10F100
    void StopPhysics();                  // 0x10F7E0
    void StartPhysics();                  // 0x10F8A0

    // 0x11A8F0 is CCarSlot9Base::PrepareCar (below): the car base's own slot 6.
    // 0x11ECF0 is CCarSlot9Base::GetDrivingControls (below).
    // 0x120470 (v=EAX, this=ECX): CVehicle::SetVelocityRatios (vehiclesim.h, src/vehicle/playercarrumble.cpp)
    // on the same car object.
    void SetVelocityRatios(const CVec4 &v) { ((CVehicle *)this)->SetVelocityRatios(v); }
};

// The versions of slots 0, 6 and 9 that belong to the base class of all cars. The cars' own versions (tables
// 0x3B1138, 0x3B1160, 0x3B1240) override them and then call them. They must stay virtual. No object of this class
// exists; always call them qualified: ((CCarSlot9Base *)this)->CCarSlot9Base::GetDrivingControls().
class CCarSlot9Base : public CPlayerCar
{
public:
    virtual void GetDrivingControls();               // 0x11ECF0 (src/vehicle/playercarrumble.cpp): the drive-force step
    // Slot 0: called by 0x104A90, 0x117870 and at 0x10F65D.
    virtual void StepPhysics(int arg);  // 0x11BE50 (src/vehicle/playercarrumble.cpp)
    // Slot 6: called by 0x1049A0 and 0x10EDF0; returns true.
    virtual bool PrepareCar(CPlayerInput *in);     // 0x11A8F0 (src/vehicle/playercarrumble.cpp)
};

void RemoveRollMomentum(CPlayerCar *car);                                    // 0x106630 (car=EAX; src/vehicle/rigidbody.cpp): removes the component of m_angMomentum along the matrix row 2
// 0x104840: sets reset flag 4 and clears the motion block at +0x160. Must stay here in the header, `noinline` and
// with the unused first parameter (0x10F770, 0x18E6B0). Its address annotation is in src/vehicle/aicarphysics.cpp.
#include <string.h>
#include "vehicle/vtcar.h"
inline __declspec(noinline) void __fastcall ClearContactState(int, CPlayerCar *car)
{
    CB3CollidingBody *v = (CB3CollidingBody *)car;
    car->m_flags1353 |= 4;
    car->m_touching = 0;
    memset(&v->m_contactPoint, 0, 0x60);
    v->m_contactPoint.v = _mm_setzero_ps();
    v->m_contactNormal.v = _mm_setzero_ps();
    v->m_contactSurface = 0;
    v->m_hitStrength = 0.0f;
    v->m_contactKind = 0;
}
struct SMat4 { CVec4 r[4]; };                   // as in src/net/networkplayer.cpp
struct SMatHolder;
void SetMasterMatrix(SMatHolder *h, const SMat4 *src);   // 0xFFBF0 (src=ECX, h=EDX); the car is a matrix holder
void StepTransformBetween(int n, CMatrix *dst, const CMatrix *a, CVec4 *out, const CMatrix *src);   // 0xFFDD0 (src=EDI, dst=ESI, rest on the stack)

#endif
