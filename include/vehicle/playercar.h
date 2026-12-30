// CPlayerCar: a car in the race, whether driven by a local player, the AI or a network player, and the input it
// is driven by (CPlayerInput). CVehicle (vehiclesim.h) and CCarEntity (carentity.h) are other views of the same object.
#ifndef VEHICLE_PLAYERCAR_H
#define VEHICLE_PLAYERCAR_H

#include "core/matrix.h"
#include "vehicle/vehiclesim.h"         // CVehicle (SetVelocityRatios)

struct CRacerAI;

// What the network sends about the car of a player on another console. It is a second view of that player's racer (CB3NetworkCar,
// vehicle/vehiclemodel.h; the members up to +0x19C0 are CRacer's), which the car reads through CPlayerCar::m_input. The first
// members, up to m_netPowerslide, are the state received last.
struct CPlayerInput
{
    char          pad0000[0x18FD];
    unsigned char m_hornOn;           // +0x18FD it sounds the horn (CRaceProgress::hornOn)
    char          pad18FE[0x19C0 - 0x18FE];
    CMatrix       m_netMatrix;           // +0x19C0 where the car is
    CVec4         m_netVelocity;           // +0x1A00
    CVec4         m_netSpin;           // +0x1A10 its angular velocity
    unsigned char m_netPedals;           // +0x1A20 low 5 bits throttle, high 3 bits brake
    signed char   m_netSteer;           // +0x1A21 steering
    unsigned char m_netButtons;           // +0x1A22 bits 0-2 gear (7 = reverse), 0x08 boost, 0x10 horn
    bool          m_timedUpdate;           // +0x1A23 a state has arrived that waited for its time (as complete as the other)
    char          m_netCrashed;           // +0x1A24 it has crashed on the player's own console
    bool          m_netGoodStart;           // +0x1A25 its m_goodStart
    bool          m_netBoostStart;           // +0x1A26 its m_boostStart
    char          pad1A27[1];
    int           m_netPowerslide;           // +0x1A28 EPowerslide
    char          pad1A2C[0x1A30 - 0x1A2C];
    CVec4         m_posStep;           // +0x1A30 one of the ten steps (StepCorrection) that move the car to the received place
    bool          m_smoothCorrection;           // +0x1A40 it goes there in steps; false: it is too far away and jumps
    char          pad1A41[0x1A50 - 0x1A41];
    CMatrix       m_rotStep;           // +0x1A50 the turn of one step
    int           m_correctionSteps;           // +0x1A90 how many steps are still to come
    bool          m_predictUpdate;           // +0x1A94 a state has arrived that is used at once, run on by its age
    bool          m_hasUpdate;           // +0x1A95 at least one state has arrived in this race
    char          m_stampsBehind[2];           // +0x1A96 a word: how many frames old the received state is (PredictCorrection)
    CRacerAI     *m_player;           // +0x1A98 the player's connection: a CNetPlayer (net/netsession.h), in spite of the type; `disabled` is its m_dropped
    char          pad1A9C[4];
    bool          m_localPhysics;           // +0x1AA0 the car is near enough for its physics to run here (WeWantToDoPhysics 0x10EFB0)
};

// The slot-5 virtual of the racer at g_raceState.racerPool[0] (0x73A1D0): its position.
struct CRacerPosSource
{
    virtual void Prepare();
    virtual void Update();
    virtual void Release();
    virtual void StartCrashing();
    virtual void StopCrashing();
    virtual const CVec4 *GetPos(CVec4 *buf);        // slot 5
};

// A car in the race. The members up to +0x1550 are CCarFields' (vehicle/carfields.h).
class CPlayerCar : public CCarFields
{
public:
    // Only of a network player's car (an AI's and a local player's have other members here: CCarEntity).
    CPlayerInput *m_input;          // +0x1550 what the network sends about it
    bool          m_removed;           // +0x1554 taken out of the world, far below it, at the end of a crash, until a state says that it is no longer crashed

    // The virtual functions have no bodies under these names. A car's table is one of those in vehicle/cartables.h
    // (local player 0x3B1160, AI 0x3B1240, network player 0x3B1138), which also holds the AI's and the network
    // players' versions (CAICarSlots, CNetworkCarSlots).
    virtual void Update();
    virtual void Release();
    virtual void StartCrashing();
    virtual void StopCrashing();
    virtual void PreStep();
    virtual void IsOutsideStream();
    virtual bool SetInput(CPlayerInput *in);        // slot 6
    virtual void SetUpCollisionBools();                           // slot 7
    virtual void DoCrashBreaker();
    virtual void GetDrivingControls();                           // slot 9
    void UnpackControls();                             // the body of CNetworkCarSlots::Controls (networkcarphysics.cpp, inline)

    CVec4 VelocityAt(const CVec4 *p) const;     // 0x1066A0 (this=ECX, return slot=EAX, p on the stack, ret 4): m_velocityX + m_angVelocity x (p - position)

    // The same as CCarFields::ZeroForces. Must stay a second version, with plain __m128 stores: callers that make a
    // virtual call right after it need this one (0x10F8A0).
    void ZeroForcesV()
    {
        m_force.v = _mm_setzero_ps();
        m_torque.v = _mm_setzero_ps();
        m_impulse.v = _mm_setzero_ps();
        m_angImpulse.v = _mm_setzero_ps();
        m_pushOut.v = _mm_setzero_ps();
    }

    void UpdateNetworkCar(int dtBits);       // dtBits: the frame time, a float passed as an int, here and below. The body of CNetworkCarSlots::Update (networkcarphysics.cpp, inline)
    void UpdateDetailLevel();                 // 0x105BD0 (this=ESI)
    // 0x11BE50 is CCarSlot9Base::StepPhysics (below): the car base's own slot 0.
    void Brake(float v);          // 0x104CA0 (this=ECX, v on the stack, ret 4)
    void FollowSpeed();                 // 0x105150 (this=ECX)
    void GetRacingDrivingControls();                 // 0x105340 (this=EDI)
    static void __stdcall GetPreRaceDrivingControls(CPlayerCar *car);     // 0x104E20 (ret 4)
    // 0x11F890: defined as CVehicle::ResetOnTrack (src/vehicle/playercarphysics.cpp).
    bool ResetOnTrack(bool a, int b) { return ((CVehicle *)this)->ResetOnTrack(a, b); }
    void AdvanceSteps(int dtBits, int steps);     // 0x11C490 (this=EDI, two stack arguments, ret 8; src/vehicle/playercarphysics.cpp)
    // 0x10F200 (stdcall, all on the stack): prepares the steps towards the received place, run on by its age.
    static bool __stdcall PredictCorrection(CPlayerCar *car, int dtBits, CMatrix *out);
    // 0x1204C0 (this=EAX, speed=XMM0; holds an aligned frame): defined as CVehicle::SetForwardSpeed (playercarphysics.cpp).
    void SetForwardSpeed(float speed) { ((CVehicle *)this)->SetForwardSpeed(speed); }
    void EnterFullPhysics();                 // 0x106290 (this=EAX): comes near a player: placed on the road, full physics
    void LeaveFullPhysics();                 // 0x106150 (this=EAX; aicarphysics.cpp): too far from the players: forces and contacts cleared
    void SetSpeedAlongVelocity();                 // 0x105AA0 (this=ESI; aicarphysics.cpp): takes the driver's speed, the way it moves
    void UpdatePlayerPlace();                 // 0x106370 (this=ESI; aicarphysics.cpp): ahead of or behind which player, and how far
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
    // 0x120470 (v=EAX, this=ECX): CVehicle::SetVelocityRatios (vehiclesim.h, src/vehicle/playercarphysics.cpp)
    // on the same car object.
    void SetVelocityRatios(const CVec4 &v) { ((CVehicle *)this)->SetVelocityRatios(v); }
};

// The versions of slots 0, 6 and 9 that belong to the base class of all cars. The cars' own versions (tables
// 0x3B1138, 0x3B1160, 0x3B1240) override them and then call them. They must stay virtual. No object of this class
// exists; always call them qualified: ((CCarSlot9Base *)this)->CCarSlot9Base::GetDrivingControls().
class CCarSlot9Base : public CPlayerCar
{
public:
    virtual void GetDrivingControls();               // 0x11ECF0 (src/vehicle/playercarphysics.cpp): the drive-force step
    // Slot 0: called by 0x104A90, 0x117870 and at 0x10F65D.
    virtual void StepPhysics(int dtBits);  // 0x11BE50 (src/vehicle/playercarphysics.cpp)
    // Slot 6: called by 0x1049A0 and 0x10EDF0; returns true.
    virtual bool PrepareCar(CPlayerInput *in);     // 0x11A8F0 (src/vehicle/playercarphysics.cpp)
};

void RemoveRollMomentum(CPlayerCar *car);                                    // 0x106630 (car=EAX; src/vehicle/rigidbody.cpp): removes the component of m_angMomentum along the matrix row 2
// 0x104840: leaves the car out of the world contacts (bit 4 of m_collisionOff) and clears its last contact,
// +0x160. Must stay here in the header, `noinline` and with the unused first parameter (0x10F770, 0x18E6B0).
// Its address annotation is in src/vehicle/aicarphysics.cpp.
#include <string.h>
#include "vehicle/collidingbody.h"
inline __declspec(noinline) void __fastcall ClearContactState(int, CPlayerCar *car)
{
    CB3CollidingBody *v = (CB3CollidingBody *)car;
    car->m_collisionOff |= 4;
    car->m_touching = 0;
    memset(&v->m_contactPoint, 0, 0x60);
    v->m_contactPoint.v = _mm_setzero_ps();
    v->m_contactNormal.v = _mm_setzero_ps();
    v->m_contactSurface = 0;
    v->m_hitStrength = 0.0f;
    v->m_contactKind = CONTACTKIND_NONE;
}
struct SMat4 { CVec4 r[4]; };                   // as in src/net/networkplayer.cpp
struct SMatHolder;
void SetMasterMatrix(SMatHolder *h, const SMat4 *src);   // 0xFFBF0 (src=ECX, h=EDX); the car is a matrix holder
void StepTransformBetween(int n, CMatrix *dst, const CMatrix *a, CVec4 *out, const CMatrix *src);   // 0xFFDD0 (src=EDI, dst=ESI, rest on the stack)

#endif
