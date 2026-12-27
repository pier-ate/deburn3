// CVehicle: the driving simulation of a car: suspension, tyres, gearbox, drag and crash steps
// (src/vehicle/playercarrumble.cpp, 0x117240-0x120800). The same object as CPlayerCar (vehicle/playercar.h) and
// CCarEntity (vehicle/carentity.h). Many members are named by offset.
#ifndef VEHICLE_VEHICLESIM_H
#define VEHICLE_VEHICLESIM_H

#include "core/inobject.h"
#include "core/defs.h"
#include "core/matrix.h"
#include "physics/vehicletuning.h"
#include "world/worldstream.h"

// The racer's record: only the flag at +0x1171 is touched here.
struct CRacerFlags
{
    char pad000[0x1171];
    bool m_retired;                // +0x1171
};

// Per-wheel state, 0xC0 bytes, array at CVehicle+0x870.
struct CWheelState
{
    float m_00;                 // +0x00
    char  pad04[8];
    float m_0C;                 // +0x0C = vehicle speed / m_00
    char  pad10[0xC0 - 0x10];
};

// A car as the driving simulation sees it.
struct CVehicle
{
    char          pad000[0xBC];
    float         m_speed;                  // +0xBC
    char          pad0C0[0x204 - 0xC0];
    CMatrix      *m_matrix;                 // +0x204 (row 3 = position)
    char          pad208[0x216 - 0x208];
    char          m_streamSection;                    // +0x216
    char          m_streamIndex;                    // +0x217 index of the world streamer this car uses
    char          pad218[0x220 - 0x218];
    int           m_220;                      // +0x220
    float         m_endTime;                    // +0x224 (-1 = none)
    char          pad228[0x870 - 0x228];
    CWheelState   m_wheels[4];              // +0x870
    char          padB70[0xCC4 - 0xB70];
    void         *m_partState;              // +0xCC4
    char          padCC8[0x1169 - 0xCC8];
    char          m_numWheels;              // +0x1169
    char          pad116A[0x1353 - 0x116A];
    unsigned char m_flags1353;              // +0x1353
    char          pad1354[0x13F4 - 0x1354];
    CRacerFlags  *m_racer;                  // +0x13F4
    CVehicleTuning *m_tuning;               // +0x13F8 (registered tuning record, released by 0x104C70)
    char          pad13FC[0x3A80 - 0x13FC];  // the object is larger than this view
    char          m_savedSimState[1];                // +0x3A80 sub-object passed to 0x118E60

    // 0x00118E10 (this=ECX; virtual, no direct callers).
    void MarkRacerFlag();
    // 0x00118E30 (this=ECX, two stack arguments, ret 8; virtual): runs 0x118E60 then 0x11FC60.
    void StartCrashingPlayer(int a, int b);
    // 0x0011A470 (this=ECX; virtual).
    void ClearTarget();
    // 0x00104C70 (this=ECX; virtual).
    void ReleaseTuning();
    // 0x0011A330 (this=ECX, one stack argument, ret 4; virtual slot 0 of C_vt_003B1120; playercarrumble.cpp): applies the drag impulses, runs 0x109560, restores the matrix w lanes.
    void UpdateProp(int a);
    // (0x00109560 is CVehicleBaseView::Integrate, below.)
    // 0x00120470 (this=ECX, velocity vector in EAX): sets the velocity, then each wheel's ratio.
    void SetVelocityRatios(const CVec4 &v);
    // 0x0011FC10 (this=EAX).
    void Refresh();
    // 0x00117730 (this=EAX): resets the network/replay state after ConstructVehiclePhysics.
    void ResetNetState();
    // 0x0011F800 (this=EAX): removes the velocity component along the matrix's third row, scaled by +0x13D8.
    void ClipVelocity();

    // 0x00119C00 (this=ECX; virtual): leaves the crashed state: resets the part states and the audio gain.
    void StopCrashingPlayer();
    // 0x00119C90 (this=EAX): marks the player car state (+0x4AC6) and updates the replay/crash timer in its racer.
    void ActivateCrashBreaker();
    // 0x001203A0 (this=EBX): picks the suspension tuning by the racer's car id (the heavy cars get their own).
    void SetDrivingInertia();
    // 0x00109190 (this=EAX, a=XMM0, b=XMM1, c on the stack, ret 4): sets a three-value tuning triple.
    void SetInertia(float a, float b, float c);
    // 0x0011C720 (this=EAX): copies the speed, gear, rpm and drive flags into the definition and part state.
    void CopyDriveState();
    // 0x001204C0 (this=EAX, t=XMM0; holds an aligned frame): velocity along the matrix's up row, wheel ratios, gearbox select.
    void SetForwardSpeed(float t);
    // 0x00109BB0 (this=EAX; holds an aligned frame): the tensor from the box half-sizes (+0x1D0/+0x1E0, mass +0x1F0), via SetInertia.
    void SetRealisticMomentsOfInertia();

    void DoPhysicalEffects(int type);             // 0x001202A0 (this=EAX, type=ECX): adds speed-scaled drag (by surface type 12..20) to the impulse sum
    bool ResetOnTrack(bool a, int b);        // 0x0011F890 (this=EDI, two stack arguments, ret 8)
    void StopCrashing();                     // 0x0011FE90 (this=ECX; virtual slot 3; clobbers EBP)
    void SetVelocity(const CVec4 &v);       // 0x000FFC80 (v=EAX, this=ESI)
    void CacheWorldTriangles(int a);                // 0x0011BC60 (a=EAX, this=ESI)
    void CollideWheels();                     // 0x001239C0 (this on the stack, ret 4)
    // 0x00123790 (this=ESI, four stack arguments, ret 0x10): nearest contact triangle under a wheel.
    bool CastWheelRay(const CVec4 *top, const CVec4 *bot, int *idx, float *dist);
    void UpdateSuspension(float dt);             // 0x00123FD0 (this and dt on the stack, ret 8)
    void CrashStep(float dt);               // 0x00123000 (this=ECX, dt on the stack, ret 4; slot 0 of CB3VehiclePhysics): wreck step
    void SuspensionStep(float dt);          // UpdateSuspension's body (forceinline, src/vehicle/playercarrumble.cpp)
    void StartCrashing(int a, int b);         // 0x0011FC60 (this=ECX, ret 8)
    // 0x001177B0 (this=ECX, one stack argument, ret 4; virtual slot 6): resets the racer slot state.
    bool InitRacerSlot(void *racer);
    bool InitRacerSlotBase(void *racer);          // 0x001049A0 (this=ECX, ret 4; virtual slot 6, the base InitRacerSlot: returns true in AL)

    // 0x0011A490 (this=ECX; virtual slot 4 of C_vt_003B1120): re-collects the contact triangles when the car left its anchor radius.
    void CollidePropWithWorld();
    void IntegrateStep(float dt);           // 0x00109560's body (forceinline, src/vehicle/rigidbody.cpp): see CVehicleBaseView
    // 0x00117F90 (this=ECX; virtual slot 9 of C_vt_003B1160): player car input update (pad -> controls, rumble, packed input), then Func_11ECF0.
    void GetDrivingControls();
    void DoCrashBreaker(int arg);              // 0x00119D60 (this=ECX, one stack argument, ret 4; virtual slot 8 of C_vt_003B1160)
    int  DoDrivingWorldCollision();                     // 0x0011AEF0 (this=ECX)
    void CollideHingedPartWithWorld(int part);             // 0x00126D40 (this=ESI, part on the stack, ret 4; carbody.cpp)
    void UpdateWheelStates();                     // 0x0011FFA0 (this=ESI)
    bool BindModel(const void *a, const void *b);     // 0x00122830 (this=ESI, two stack arguments, ret 8, returns true: `mov al,1`; carbody.cpp)
};

// The base class of all moving bodies: its integration step (slot 0) and its contact step (slot 4). The vehicles
// (tables 0x3B1108 and 0x3B1120) override both and then call these. They must stay virtual. No object of this
// class exists; always call them qualified, `((CVehicleBaseView *)car)->CVehicleBaseView::Integrate(dt)`.
// The bodies are CVehicle::IntegrateStep and CB3CollidingBody::BodyContactStep.
class CVehicleBaseView
{
public:
    virtual void Integrate(float dt);     // 0x00109560, slot 0 (dt on the stack, ret 4; src/vehicle/rigidbody.cpp)
    virtual void CollideWithWorld();             // 0x00109EA0, slot 4 (src/vehicle/playercarrumble.cpp)
};

#define g_frameTime IN_OBJECT(g_world, 0x1c, float *)  // 0x0060EA1C frame time, seconds (also in debug/entitymgr.h)

// 0x001AD4A0 (stream and position on the stack, ret 8): the section the position is in, or -1.
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos);     // src/debug/entitymgr.cpp
#define g_worldStreams IN_OBJECT(g_world, 0x12adc8, CWorldStream (*)[])  // 0x007397C8 (stride 0x1CC)

// 0x00104800 (text=EAX): returns the start of the text block after the "%}" marker line.
char *SkipBlockHeader(char *text);

// 0x001176F0 (session=ESI): puts every connected player's car into state 5.
struct CNetSession;
void ResetPeerStates(CNetSession *session);

// 0x00118E60 (partState=EDI, sub-object=ESI, no stack arguments; saves EBX).
void Func_118E60(void *partState, void *sub);

extern struct CTuningBank g_tuningBank; // 0x00478A50 the six registered tuning records: physics/vehicletuning.h

// A scroll position in a short list (the object at CVehicle+0x1448): index at +0x80, count at +0x84.
struct CListCursor
{
    char  pad00[0x58];
    float m_shiftTime;                 // +0x58 repeat delay
    int   m_shifting;                 // +0x5C changed flag
    char  pad60[0x80 - 0x60];
    int   m_index;              // +0x80
    int   m_count;              // +0x84
    void Next();                // 0x0011A7B0 (this=EAX)
    void Prev();                // 0x0011A7E0 (this=EAX)
};

extern int  g_netStampLead8;            // 0x003EBDC0 (g_netStampLead+0x8, init -1)
extern bool g_netClockFlag;             // 0x004A1D8C (g_netClock+0x8)

// 0x0011ABB0 (a=EAX, b=ECX): true when b is within 0.5 of a in height and within sqrt(0.2) in the ground plane.
bool PointsClose(const CVec4 *b, const CVec4 *a);

// 0x0011BBE0 (item and car on the stack, caller-pop): world-mesh callback of the player car.
struct CMeshItem;
struct CB3CollidingBody;
bool PlayerContactCallback(CMeshItem *item, CB3CollidingBody *car);

// 0x00122500 (car=ESI).
void ConstructVehiclePhysics(CVehicle *car);

// 0x00125E20 (car=ESI, caller-pop; traffic/carbody.cpp): the crash step's wheel friction forces.
void UpdateCrashSteering(CVehicle *car);

// 0x0011A810 (bank and car on the stack, ret 8): finds or registers the tuning record for the car's racer.
CVehicleTuning * __stdcall AcquireTuning(CTuningBank *bank, CVehicle *car);
// 0x00132D10 (record=EAX, car=EBX) and 0x00134710 (car=EAX, record=ECX): callees of AcquireTuning.
void RegisterTuning(CVehicleTuning *record, CVehicle *car);
void CopyTuning(CVehicleTuning *record, CVehicle *car);   // record=ECX, car=EAX

// 0x00107E90 (matrix=EAX, axis=ECX, two float out-pointers on the stack, caller-pop): projects a box onto an axis (min, max).
void ProjectBox(const CMatrix *box, const CVec4 *axis, float *lo, float *hi);
// 0x00107FD0 (axis=ESI, boxes a and b and the overlap out-pointer on the stack, caller-pop): true if the projections are
// separated on the axis, else stores the overlap length and returns false.
bool IsSeparatingAxis(const CVec4 *axis, const CMatrix *a, const CMatrix *b, float *overlap);

// 0x001084E0 (matrix copy=EAX, b=EDX, c=ECX, three stack arguments, caller-pop, returns AL): box-box test
// (src/vehicle/rigidbody.cpp).
bool BoxVsBox(const void *b, int c, const CMatrix *a, const void *s1, CVec4 *pt, CVec4 *dir);
// 0x00108EF0 (a=EAX, pt=ESI, dir=EDI, five stack arguments, caller-pop): runs the box test on M*A and transforms
// the optional point and direction results by the matrix p4.
bool BodiesTouch(const void *b, const CMatrix *m, int c, const CMatrix *p4, const CMatrix *a, const void *s1, CVec4 *pt, CVec4 *dir);


// 0x0011D460 (car and dt on the stack, ret 8).
void __stdcall ApplyDrivingForces(CVehicle *car, float dt);
// 0x0011C7C0 (car and dt on the stack, ret 8; playercarrumble.cpp): the low-speed bicycle tyre model, called from ApplyDrivingForces.
void __stdcall CPlayerCar_TyreBicycle(CVehicle *car, float dt);
// 0x00126520 (car, part and dt on the stack, ret 0xC; carbody.cpp).
void __stdcall UpdateHingedPart(CVehicle *car, int part, float dt);
// 0x0018DA00 (racer=ESI; vehiclemodel.cpp).
void UpdateWobble(void *racer);
extern float g_rumbleAnchorPad;         // 0x003EBF5C (.data, 0.5)
extern int   g_3EBF60;                  // 0x003EBF60 (.data, init -1)

// A box with a basis/position matrix at +0x20 and the three half-extents at +0x60 (0x00108240's `this`).
struct CBoxLimits
{
    char    pad00[0x20];
    CMatrix m_frame;                    // +0x20 (rows 0-2 axes, row 3 centre)
    float   m_limit[3];                 // +0x60
};
// 0x00108240 (box=ECX, out6=EDX, res and in on the stack, caller-pop, returns res): pushes the centre out along each
// axis whose projection of `in` is beyond +-0.001, and writes the (lo, hi) pairs to out6.
CVec4 *SnapToBoxFace(const CBoxLimits *box, float *out6, CVec4 *res, const CVec4 *in);

#endif
