// CVehicle: the driving simulation of a car: suspension, tyres, gearbox, drag and crash steps
// (src/vehicle/playercarphysics.cpp, 0x117240-0x120800). The same object as CPlayerCar (vehicle/playercar.h) and
// CCarEntity (vehicle/carentity.h); the members they share are in vehicle/carfields.h.
#ifndef VEHICLE_VEHICLESIM_H
#define VEHICLE_VEHICLESIM_H

#include "core/inobject.h"
#include "core/defs.h"
#include "core/matrix.h"
#include "physics/vehicletuning.h"
#include "world/worldstream.h"
#include "vehicle/carentity.h"

struct CB3EffectsManager;               // fx/effectsmanager.h
struct SFxLighting;                       // fx/effectsmanager.h

// A car as the driving simulation sees it. The members up to +0x1580 are CCarEntity's.
struct CVehicle : public CCarEntity
{
    // From here on: the local player's car only (table 0x3B1160, 0x4AD0 bytes).
    CRacer       *m_playerRacer;            // +0x1580 the same racer as m_racer
    char          pad1584[0x1590 - 0x1584];
    CMatrix       m_wallQuads[42];          // +0x1590 the CB3WrongWayWall (world/entitymgr.cpp): walls near the car
    CMatrix       m_wallTris[42];           // +0x2010
    char          pad2A90[0x3A50 - 0x2A90];
    int           m_numWallQuads;           // +0x3A50
    int           m_numWallVerts;           // +0x3A54
    int           m_numWallTris;            // +0x3A58
    char          pad3A5C[0x3A69 - 0x3A5C];
    bool          m_nearWalls;              // +0x3A69 the end of the CB3WrongWayWall
    char          pad3A6A[0x3A70 - 0x3A6A];
    float         m_3A70;                   // +0x3A70 written, never read
    float         m_lastExplosionTime;              // +0x3A74 g_worldTime of the last explosion this player's wreck set off, -1 = none
    float         m_aftertouchRoll;         // +0x3A78 how far aftertouch has rolled the wreck since a crash ramp, degrees, at most 17
    int           m_3A7C;                   // +0x3A7C written, never read
    char          m_savedSimState[0x1040];  // +0x3A80 the damage state from before the crash (a CCarSimState)
    char          m_4AC0;                   // +0x4AC0 written, never read
    char          m_boostStartJolt;         // +0x4AC1 the pad has shaken for this boost start
    char          m_mayCrash;               // +0x4AC2 the player may crash the car on purpose; never set
    char          m_aftertouchAllowed;      // +0x4AC3 always set
    char          m_autoBoost;              // +0x4AC4 boosts without the button
    char          m_aftertouched;           // +0x4AC5 the player has steered the wreck in this crash
    char          m_crashbreakerReady;      // +0x4AC6 the B button blows the wreck up
    char          m_slowMotion;             // +0x4AC7 the game runs slowly for this player's crash
    char          m_4AC8;                   // +0x4AC8 written, never read
    char          pad4AC9[3];
    int           m_startStream;            // +0x4ACC m_streamIndex at the start

    float GetSpeed() const;                 // 0x00059840 (this=EAX, result in XMM0; src/hud/speedo.cpp)
    // 0x00118E10 (this=ECX; virtual, no direct callers): the car of a racer who has retired no longer hits other cars.
    void NoHitsWhenRetired();
    // 0x00118E30 (this=ECX, two stack arguments, ret 8; virtual): saves the damage state, then StartCrashing (0x11FC60).
    void StartCrashingPlayer(int crasher, int crashInfo);
    // 0x0011A470 (this=ECX; virtual slot 1 of the loose props): the prop's body is free again.
    void FreeProp();
    // 0x00104C70 (this=ECX; virtual slot 1 of the cars): gives the tuning record back to the bank.
    void ReleaseTuning();
    // 0x0011A330 (this=ECX, one stack argument, ret 4; virtual slot 0 of the loose props, vehicle/propphysics.cpp): air drag, then the
    // step of the rigid body (0x109560); the w parts of the matrix rows are kept. dtBits = the frame time, as its bits.
    void UpdateProp(int dtBits);
    // (0x00109560 is CVehicleBaseView::Integrate, below.)
    // 0x00120470 (this=ECX, velocity vector in EAX): sets the velocity, and each wheel's spin to match it.
    void SetVelocityRatios(const CVec4 &v);
    // 0x0011FC10 (this=EAX): after the car has been moved: finds the ground around it again and lets the wheels settle.
    void Refresh();
    // 0x00117730 (this=EAX): sets up a local player's car: ConstructVehiclePhysics, then the fields of its own.
    void SetUpLocalCar();
    // 0x0011F800 (this=EAX): damps the car's roll in the air (its spin about the forward axis) by m_inAirCorkscrewDamping.
    void DampAirRoll();

    // 0x00119C00 (this=ECX; virtual): leaves the crashed state: puts back the damage that the car had before the crash, the speed of
    // the game and the pitch of the sounds.
    void StopCrashingPlayer();
    // 0x00119C90 (this=EAX): allows the Crashbreaker (+0x4AC6) and shows the award for it, with a sound.
    void ActivateCrashBreaker();
    // 0x001203A0 (this=EBX): sets how hard the car is to turn while it is driven (the heavy cars have values of their own).
    void SetDrivingInertia();
    // 0x00109190 (this=EAX, a=XMM0, b=XMM1, c on the stack, ret 4): the inverse inertia about the left, up and forward axes.
    void SetInertia(float a, float b, float c);
    // 0x0011C720 (this=EAX): copies the speed, gear, rpm and drive flags into the definition and part state.
    void CopyDriveState();
    // 0x001204C0 (this=EAX, forwardSpeed=XMM0; holds an aligned frame): the car straight ahead at that speed, its wheels and gear too.
    void SetForwardSpeed(float forwardSpeed);
    // 0x00109BB0 (this=EAX; holds an aligned frame): the inverse inertia of a crashed car, from its box
    // (+0x1D0 / +0x1E0) and mass (+0x1F0), via SetInertia.
    void SetRealisticMomentsOfInertia();

    void AddSurfaceDrag(int type);             // 0x001202A0 (this=EAX, type=ECX): adds speed-scaled drag (by surface type 12..20) to m_force
    bool ResetOnTrack(bool atSpeed, int leader);       // 0x0011F890 (this=EDI, two stack arguments, ret 8)
    void StopCrashing();                     // 0x0011FE90 (this=ECX; virtual slot 3; clobbers EBP)
    void SetVelocity(const CVec4 &v);       // 0x000FFC80 (v=EAX, this=ESI)
    void CacheWorldTriangles(int frames);           // 0x0011BC60 (frames=EAX, this=ESI): also as far as the car goes in so many frames
    void CollideWheels();                     // 0x001239C0 (this on the stack, ret 4)
    // 0x00123790 (this=ESI, four stack arguments, ret 0x10): nearest contact triangle under a wheel.
    bool CastWheelRay(const CVec4 *top, const CVec4 *bot, int *idx, float *dist);
    void UpdateSuspension(float dt);             // 0x00123FD0 (this and dt on the stack, ret 8)
    void CrashStep(float dt);               // 0x00123000 (this=ECX, dt on the stack, ret 4; slot 0 of CB3VehiclePhysics): wreck step
    void SuspensionStep(float dt);          // UpdateSuspension's body (forceinline, src/vehicle/playercarphysics.cpp)
    void StartCrashing(int crasher, int crashInfo);   // 0x0011FC60 (this=ECX, ret 8)
    // 0x001177B0 (this=ECX, one stack argument, ret 4; virtual slot 6): ties the car to its racer and clears the player's own state.
    bool InitRacerSlot(void *racer);
    bool InitRacerSlotBase(void *racer);          // 0x001049A0 (this=ECX, ret 4; virtual slot 6, the base InitRacerSlot: returns true in AL)

    // 0x0011A490 (this=ECX; virtual slot 4 of the loose props): contacts of the prop with the world; gathers the
    // triangles near it again when it has left the sphere for which they were gathered.
    void CollidePropWithWorld();
    void IntegrateStep(float dt);           // 0x00109560's body (forceinline, src/vehicle/rigidbody.cpp): see CVehicleBaseView
    // 0x00117F90 (this=ECX; virtual slot 9 of the local player's car): pad -> controls, packed input; then the 0x11ECF0 all cars share.
    void GetDrivingControls();
    void DoCrashBreaker(int arg);              // 0x00119D60 (this=ECX, one stack argument, ret 4; virtual slot 8 of the local player's car)
    int  DoDrivingWorldCollision();                     // 0x0011AEF0 (this=ECX)
    void CollideHingedPartWithWorld(int part);             // 0x00126D40 (this=ESI, part on the stack, ret 4; carbody.cpp)
    void UpdateWheelStates();                     // 0x0011FFA0 (this=ESI)
    bool BindModel(const void *a, const void *b);     // 0x00122830 (this=ESI, two stack arguments, ret 8, returns true: `mov al,1`; carbody.cpp)

    // The effects of a car (src/fx/effectsmanager.cpp).
    void UpdateEffects(CB3EffectsManager *fx);                     // 0x001803C0 (this=ESI, ret 4)
    void DoVehicleSteam(CB3EffectsManager *fx, float intensity, const SFxLighting *lighting);   // 0x00181610 (this=ECX, ret 0xC)
    void DoVehicleFire(CB3EffectsManager *fx, float intensity);    // 0x00181780 (this=ECX, ret 8)
    void DoRamSmoke(CB3EffectsManager *fx, SFxLighting pts);         // 0x00184BE0 (this=ECX, ret 0xC)
};
typedef char CheckSize_CVehicle[sizeof(CVehicle) == 0x4AD0 ? 1 : -1];

// The base class of all moving bodies: its integration step (slot 0) and its contact step (slot 4). The vehicles
// (tables 0x3B1108 and 0x3B1120) override both and then call these. They must stay virtual. No object of this
// class exists; always call them qualified, `((CVehicleBaseView *)car)->CVehicleBaseView::Integrate(dt)`.
// The bodies are CVehicle::IntegrateStep and CB3CollidingBody::BodyContactStep.
class CVehicleBaseView
{
public:
    virtual void Integrate(float dt);     // 0x00109560, slot 0 (dt on the stack, ret 4; src/vehicle/rigidbody.cpp)
    virtual void CollideWithWorld();             // 0x00109EA0, slot 4 (src/vehicle/playercarphysics.cpp)
};

#define g_frameTime IN_OBJECT(g_world, 0x1c, float *)  // 0x0060EA1C frame time, seconds (also in world/entitymgr.h)

// 0x001AD4A0 (stream and position on the stack, ret 8): the section the position is in, or -1.
int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos);     // src/world/entitymgr.cpp
#define g_worldStreams IN_OBJECT(g_world, 0x12adc8, CWorldStream (*)[])  // 0x007397C8 (stride 0x1CC)

// 0x00104800 (text=EAX): returns the start of the text block after the "%}" marker, and cuts the block at the next "%{".
char *SkipBlockHeader(char *text);

// 0x001176F0 (session=ESI): has every connected player told, five times over, that this player's wreck exploded.
struct CNetSession;
void RegisterLocalPlayerUsedCrashBreaker(CNetSession *session);

extern struct CTuningBank g_tuningBank; // 0x00478A50 the six registered tuning records: physics/vehicletuning.h

// The gearbox (the CGearbox at CVehicle+0x1448, vehicle/gearbox.h) as the gear changes see it.
struct CGearboxGears
{
    char  pad00[0x58];
    float m_shiftTime;                 // +0x58
    int   m_shifting;                 // +0x5C a change is under way
    char  pad60[0x80 - 0x60];
    int   m_index;              // +0x80 the gear
    int   m_count;              // +0x84 number of gears
    void Next();                // 0x0011A7B0 (this=EAX) change up
    void Prev();                // 0x0011A7E0 (this=EAX) change down
};

extern int  g_aiPhysicsMonitorId;            // 0x003EBDC0 (g_latencyOffset+0x8, init -1)
extern bool g_aiPhysicsRegistered;             // 0x004A1D8C (g_netClock+0x8)

// 0x0011ABB0 (a=EAX, b=ECX): true when b is within 0.5 of a in height and within sqrt(0.2) in the ground plane.
bool PointsClose(const CVec4 *b, const CVec4 *a);

// 0x0011BBE0 (item and car on the stack, caller-pop): world-mesh callback of the player car.
struct CMeshItem;
class CB3CollidingBody;
bool PlayerContactCallback(CMeshItem *item, CB3CollidingBody *car);

// 0x00122500 (car=ESI).
void ConstructVehiclePhysics(CVehicle *car);

// 0x00125E20 (car=ESI, caller-pop; traffic/wreckparts.cpp): the wheels of a wreck that still steers.
void UpdateCrashSteering(CVehicle *car);

// 0x0011A810 (bank and car on the stack, ret 8): finds or registers the tuning record of the car's model.
CVehicleTuning * __stdcall AcquireTuning(CTuningBank *bank, CVehicle *car);
// 0x00132D10 (record=EAX, car=EBX) and 0x00134710 (car=EAX, record=ECX): callees of AcquireTuning.
void RegisterTuning(CVehicleTuning *record, CVehicle *car);
void CopyTuning(CVehicleTuning *record, CVehicle *car);   // record=ECX, car=EAX

// A box that is turned and moved, as the box against box test (0x1084E0) makes it.
struct COrientedBox
{
    CVec4 m_corner[2];                  // +0x00 the largest and the smallest corner before the turn
    CVec4 m_axis[3];                    // +0x20
    CVec4 m_centre;                     // +0x50
    CVec4 m_half;                       // +0x60 half its size along each axis
};
// 0x00107E90 (box=EAX, axis=ECX, two float out-pointers on the stack, caller-pop): projects a box onto an axis (min, max).
void ProjectBox(const COrientedBox *box, const CVec4 *axis, float *lo, float *hi);
// 0x00107FD0 (axis=ESI, boxes a and b and the overlap out-pointer on the stack, caller-pop): true if the projections are
// separated on the axis, else stores the overlap length and returns false.
bool IsSeparatingAxis(const CVec4 *axis, const COrientedBox *a, const COrientedBox *b, float *overlap);

// 0x001084E0 (matrix copy=EAX, b=EDX, c=ECX, three stack arguments, caller-pop, returns AL): box-box test
// (src/vehicle/rigidbody.cpp).
bool BoxVsBox(const void *b, int c, const CMatrix *a, const void *s1, CVec4 *pt, CVec4 *dir);
// 0x00108EF0 (a=EAX, pt=ESI, dir=EDI, five stack arguments, caller-pop): runs the box test on M*A and transforms
// the optional point and direction results by the matrix p4.
bool BodiesTouch(const void *b, const CMatrix *m, int c, const CMatrix *p4, const CMatrix *a, const void *s1, CVec4 *pt, CVec4 *dir);


// 0x0011D460 (car and dt on the stack, ret 8).
void __stdcall ApplyDrivingForces(CVehicle *car, float dt);
// 0x0011C7C0 (car and dt on the stack, ret 8; playercarphysics.cpp): the low-speed bicycle tyre model, called from ApplyDrivingForces.
void __stdcall CPlayerCar_TyreBicycle(CVehicle *car, float dt);
// 0x00126520 (car, part and dt on the stack, ret 0xC; traffic/wreckparts.cpp).
void __stdcall UpdateHingedPart(CVehicle *car, int part, float dt);
// 0x0018DA00 (racer=ESI; vehiclemodel.cpp).
void UpdateWobble(CRacer *racer);
extern float g_propAnchorPad;         // 0x003EBF5C (.data, 0.5)
extern int   g_raceCarPhysicsMonitorId;                  // 0x003EBF60 (.data, init -1)

// 0x00108240 (box=ECX, out6=EDX, res and in on the stack, caller-pop, returns res): moves the centre to the face,
// edge or corner of the box that looks away from the direction `in`, and writes the (lo, hi) pairs to out6.
CVec4 *SnapToBoxFace(const COrientedBox *box, float *out6, CVec4 *res, const CVec4 *in);

#endif
