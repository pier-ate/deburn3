// CCarFields: the data every car has, from +0x10 up to the part that depends on who drives it (+0x1550). CCarEntity
// (vehicle/carentity.h) with CVehicle (vehicle/vehiclesim.h), and CPlayerCar (vehicle/playercar.h), are this block behind a
// table pointer. The table pointer cannot be in the same class: the 16-aligned members would move.
// CCarView (traffic/carview.h) is another view of the same object.
#ifndef VEHICLE_CARFIELDS_H
#define VEHICLE_CARFIELDS_H

#include "core/defs.h"
#include "core/matrix.h"
#include "core/mat3.h"
#include "vehicle/gearbox.h"
#include "vehicle/driverkind.h"

struct CContactList;                    // vehicle/collidingbody.h
struct CHull;                           // vehicle/collisionhull.h
struct CVehicleTuning;                  // physics/vehicletuning.h
struct SCarDefinition;                  // physics/cardamage.h
struct SCarDamage;                      // physics/cardamage.h
struct CRacer;                          // game/racers.h
struct CCarControls;                    // vehicle/carcontrols.h

// CCarFields::m_powerslide.
enum EPowerslide
{
    POWERSLIDE_NONE  = 0,
    POWERSLIDE_LEFT  = 1,
    POWERSLIDE_RIGHT = 2,
    POWERSLIDE_WALL  = 3,               // the car scrapes along a wall
    POWERSLIDE_OFF   = 4                // an AI car that does not drift
};

// The table pointer of a car, for the classes that do not declare the virtual functions.
struct CCarVtbl
{
    void *m_vtbl;                       // +0x00
    char  pad04[0x10 - 4];
};

// One wheel (0xC0 bytes, six from car+0x820; the first two are the front wheels, only trucks have more than four).
struct CWheelRec
{
    CVec4          m_pos;               // +0x00
    CVec4          m_contactPoint;      // +0x10
    CVec4          m_contactNormal;     // +0x20
    CVec4          m_lastPos;           // +0x30
    CVec4          m_lastContactPoint;  // +0x40
    float          m_radius;            // +0x50
    float          m_driveTorque;       // +0x54
    float          m_spinAngle;         // +0x58
    float          m_spinRate;          // +0x5C rad/s: speed / m_radius while the wheel rolls
    float          m_lastRideHeight;    // +0x60 m_rideHeight of the step before
    float          m_rideHeight;        // +0x64
    float          m_68;                // +0x68 no reader found
    float          m_scaleY;            // +0x6C of the wheel's model: its size up and forwards
    float          m_scaleX;            // +0x70 ... and along its axle
    float          m_restHeight;        // +0x74 of its mount: the highest place that m_rideHeight can have
    int            m_skidState;         // +0x78 EWheelSkid
    char           pad7C[4];
    char           m_skidTrail[0x10];   // +0x80 with the next two a CSkidTrail (render/skids.h): the skid mark that the wheel lays
    int            m_skid;              // +0x90 CSkidTrail::skid
    float          m_skidTime;          // +0x94 CSkidTrail::time
    char           pad98[8];
    unsigned char  m_smoke, m_dust, m_dirt, m_A3;       // +0xA0 how much of each the wheel throws up; m_A3 is never used
    // +0xA4 the part of a puff carried over to the next frame: smoke, dust, dirt and the ground's fourth kind
    char           m_fxFrac0, m_fxFrac1, m_fxFrac2, m_fxFrac3;
    char           padA8[8];
    unsigned short m_surface;           // +0xB0 surface type in the low byte
    unsigned char  m_bump;              // +0xB2 it was pushed up by more than 0.12 m in this step
    unsigned char  m_onGround;          // +0xB3
    unsigned char  m_landed;            // +0xB4 its spring was pressed to the end in this step
    char           padB5[0xC0 - 0xB5];
    void AddTorque(float t) { m_driveTorque = t + m_driveTorque; }
    // 0x00121C90 (this=EDX): all zero except the up vector (0,1,0) at +0x20 and -1 at +0x94.
    void Reset();
};
typedef char CheckSize_CWheelRec[sizeof(CWheelRec) == 0xC0 ? 1 : -1];

// The body of a part that hangs on its hinge (a door, the bonnet): 0xC0 bytes, six from car+0xCE0, one per part
// (UpdateHingedPart 0x126520).
struct CInertiaView
{
    CMat3    m_local;                   // +0x00 inverse inertia along the part's own axes
    CMat3    m_world;                   // +0x30 the same along the car's axes
    CVec4    m_lastVelocity;            // +0x60 of the part's centre, in car space, the step before
    CVec4    m_torque;                  // +0x70
    CVec4    m_angImpulse;              // +0x80
    CVec4    m_angMomentum;             // +0x90
    CVec4    m_angVelocity;             // +0xA0
    float    m_hingeAngle;              // +0xB0 degrees; its limit is SCarPartModel::hingeLimit
    float    m_mass;                    // +0xB4 260 for every part
    CMat3   *m_basis;                   // +0xB8 the part's matrix, a CMatrix in SCarDamage::partBase
    int      m_BC;                      // +0xBC no reader found
    // 0x00121EB0 (this=EAX, a=XMM0, b=XMM1, c on the stack, ret 4).
    void Init(float a, float b, float c);
    // 0x00122090 (this=EAX, point=EDX, impulse on the stack, ret 4): adds the angular impulse of a push at a point.
    void AddTorqueAt(const CVec4 &point, const CVec4 &impulse);
    CMatrix *&Matrix() { return *(CMatrix **)&m_basis; }
};
typedef char CheckSize_CInertiaView[sizeof(CInertiaView) == 0xC0 ? 1 : -1];

// CWheelRec::m_skidState.
enum EWheelSkid
{
    WHEEL_ROLLS = 0,
    WHEEL_SPINS = 1,                    // at the start, with the brake held
    WHEEL_SLIPS = 2,                    // turns faster than the car moves, at low speed or in reverse
    WHEEL_SKIDS = 3,                    // the same at speed, or braked or driven hard in a drift
    WHEEL_DRIFTS = 4,                   // moves sideways
    WHEEL_WRECKED = 5,                  // of a crashed car that no longer steers: it slides over the ground
    WHEEL_REPLAY = 6                    // a slam shakes the drawn car (CRaceProgress::atReplayPlace)
};

// m_buttons of a car.
enum ECarButton
{
    CARBUTTON_SHIFT_UP     = 1,         // B; during a crash: sets off the crashbreaker
    CARBUTTON_SHIFT_DOWN   = 2,         // X
    CARBUTTON_BOOST        = 4,         // A; during a crash: slow motion
    CARBUTTON_HORN         = 8,         // the left stick pressed
    CARBUTTON_SHIFT_DOWN_2 = 0x10       // X again
};

// CRigidBodyFields::m_contactKind: what of the world the body touched last.
enum EContactKind
{
    CONTACTKIND_NONE   = 0,
    CONTACTKIND_WALL   = 1,             // for a body whose hull is tested (CollideWithWorld: wrecks, loose parts) also the ground
    CONTACTKIND_GROUND = 2
};

// CRigidBodyFields::m_hullKind: what the body collides with.
enum EHullKind
{
    HULLKIND_NONE = 0,                  // no hull yet
    HULLKIND_BOX  = 1,                  // a box: loose parts and props
    HULLKIND_CAR  = 2                   // the car's own hull
};

struct CNoCarVtbl {};
// The data of every rigid body: a car, a prop knocked loose or a part that came off a car (vehicle/looseobjects.h). CBefore is
// what lies in front of it: CCarVtbl, or nothing (CCarFields) for a class with virtual functions, whose table pointer the
// compiler puts there. A template and not two bases of CVehicle, because pointers to the member functions of a class with
// two bases take 8 bytes, and the cars' tables (vehicle/cartables.h) hold 4.
template <class CBefore>
struct CRigidBodyFields : public CBefore
{
    CMat3         m_invInertiaBody; // +0x10 inverse inertia along the car's own axes
    CMat3         m_invInertia;     // +0x40 the same along the world's axes
    CMatrix       m_invMatrix;      // +0x70 inverse of the world matrix
    float         m_velocityX;             // +0xB0
    float         m_velocityY;             // +0xB4
    float         m_velocityZ;             // +0xB8
    float         m_speed;          // +0xBC length of the velocity, m/s
    CVec4         m_direction;             // +0xC0 the velocity's direction
    CVec4         m_angVelocity;             // +0xD0
    CVec4         m_angMomentum;             // +0xE0
    // Summed up over a frame: Integrate multiplies the first two by the time step, the impulses change the momentum at once.
    CVec4         m_force;        // +0xF0
    CVec4         m_torque;     // +0x100
    CVec4         m_impulse;          // +0x110
    CVec4         m_angImpulse;         // +0x120
    CVec4         m_pushOut;            // +0x130 moves the body out of what it is in, at the end of the step
    CVec4         m_contactAxis;    // +0x140 the direction of the push, with m_fixedAxis
    CVec4         m_carContactPoint;            // +0x150 where another racer's car last touched it
    // The last contact with the world, up to m_contactEnds (CCrashState in vehicle/crashdirector.h).
    CVec4         m_contactPoint;   // +0x160
    CVec4         m_contactNormal;  // +0x170
    CVec4         m_contactPush;    // +0x180 written, only copied
    unsigned short m_contactSurface;        // +0x190 surface type in the low byte
    char          pad192[2];
    float         m_hitStrength;    // +0x194 the size of the impulse, 0 when the two were moving apart
    int           m_contactKind;            // +0x198 EContactKind
    char          pad19C[0x1A0 - 0x19C];
    CVec4         m_contactEnds[2]; // +0x1A0 the two ends of the touching area
    float         m_boundCentreX, m_boundCentreY, m_boundCentreZ;  // +0x1C0 always zero
    float         m_boundRadius;    // +0x1CC
    CVec4         m_boxMax;         // +0x1D0
    CVec4         m_boxMin;         // +0x1E0
    float         m_mass;           // +0x1F0
    float         m_comHeight;      // +0x1F4 height of the centre of mass
    float         m_restitution;    // +0x1F8
    float         m_1FC;            // +0x1FC set to -0.75, no reader found
    CContactList *m_contacts;       // +0x200 the world's triangles near the body
    CMatrix      *m_matrix;         // +0x204 (row 3 = position)
    CHull        *m_hull;           // +0x208
    char          m_hullKind;      // +0x20C EHullKind
    unsigned char m_debugSlot;      // +0x20D which list of the debug display (CDebugDisplay) has its triangles, always 0
    bool          m_atRest;            // +0x20E it has come to a stop: its physics rests
    char          m_20F;            // +0x20F only cleared
    char          m_crashed;           // +0x210
    char          m_touchingCar;            // +0x211 it touched another body in this step
    char          m_touching;            // +0x212 it touches the world
    char          m_pushedBack;     // +0x213 ... and moved into it, so that it got an impulse
    char          m_fixedAxis;      // +0x214 the last contact had to use m_contactAxis (SetupPairFromBody, vehicle/hullcollision.cpp)
    char          m_driverKind;     // +0x215 DRIVERKIND_ (vehicle/driverkind.h)
    char          m_streamSection;  // +0x216 section of the track the body is in, -1 = none that is loaded
    char          m_streamIndex;            // +0x217 index of the world streamer this body uses
    char          m_racerIndex;     // +0x218 of the wreck, prop or part: the racer that crashed it, -1 = none
    char          pad219[0x220 - 0x219];

    // Velocity and speed as one vector: the members are four floats, because some functions must see them so.
    CVec4       &Velocity() { return *(CVec4 *)&m_velocityX; }
    const CVec4 &Velocity() const { return *(const CVec4 *)&m_velocityX; }
    const CMatrix &Matrix() const { return *m_matrix; }     // must be used in 0x115130

    void ZeroForces()
    {
        m_force = CVec4(_mm_setzero_ps());
        m_torque = CVec4(_mm_setzero_ps());
        m_impulse = CVec4(_mm_setzero_ps());
        m_angImpulse = CVec4(_mm_setzero_ps());
        m_pushOut = CVec4(_mm_setzero_ps());
    }
};
typedef char CheckSize_CRigidBodyFields[sizeof(CRigidBodyFields<CCarVtbl>) == 0x220 ? 1 : -1];

// A car's own hull (0x600 bytes): the head of a CHull (vehicle/collisionhull.h) and the arrays it points to, with room for 40
// triangles and 22 vertices. 0x122C20 copies it member by member.
struct CCarHull
{
    struct Hdr { void *arr[5]; int a, b; } m_hdr;   // +0x00 five pointers to the arrays below, two counters
    struct E3 { char a, b, c; } m_a[40];            // +0x1C
    char  pad94[0xA0 - 0x94];
    struct E16 { int a, b, c, d; } m_b[40];         // +0xA0
    CVec4 m_c[22];                      // +0x320
    short m_d[60];                      // +0x480
    struct E12 { float x, y, z; } m_e[22];          // +0x4F8
};
typedef char CheckSize_CCarHull[sizeof(CCarHull) == 0x600 ? 1 : -1];

// The data that a driven car and the wreck of a traffic car (vehicle/poolcar.h) share.
template <class CBefore>
struct CBodyFieldsAfter : public CRigidBodyFields<CBefore>
{
    CCarHull   m_hullStorage;    // +0x220 the car's own hull; m_hull points here
    CWheelRec     m_wheels[6];      // +0x820
    float         m_attachHeightFront;  // +0xCA0 suspension of the front wheels
    float         m_dampingFront;       // +0xCA4
    float         m_stiffnessFront;     // +0xCA8
    float         m_travelFront;        // +0xCAC
    float         m_attachHeightRear;   // +0xCB0 suspension of the rear wheels
    float         m_dampingRear;        // +0xCB4
    float         m_stiffnessRear;      // +0xCB8
    float         m_travelRear;         // +0xCBC
    SCarDefinition *m_def;          // +0xCC0
    SCarDamage   *m_damage;         // +0xCC4
    CMatrix      *m_wheelMounts[6]; // +0xCC8
    CInertiaView  m_partBodies[6];  // +0xCE0
    unsigned short m_surface;          // +0x1160 what is under the car, at most 30 m below, else under its first wheel; type in the low byte
    char          pad1162[2];
    float         m_steerAngle;     // +0x1164 of the front wheels, degrees
    char          m_inAir;          // +0x1168
    signed char   m_numWheels;      // +0x1169
    char          m_numWheelsCopy;  // +0x116A always set with m_numWheels; written, never read
    char          m_crashSteering;           // +0x116B 1 = a wreck that still steers, into another car (UpdateCrashingTraffic 0x10D490)
    float         m_crashStartHeight;           // +0x116C height at which its crash began, 9999 = not crashed
    char          m_1170[0x40];     // +0x1170 written, never read
    char          m_scrapeEmitter[0x20];     // +0x11B0 a CScrapeEmitter: the mark that the body scrapes into the ground
    CMatrix       m_hullFaces[6];   // +0x11D0 triangles of a ramp that only this car meets: three corners and the normal
    char          m_rampFacesOn;   // +0x1350 the first four are in use (ApplyRamp 0x125490)
    char          m_crashRampFacesOn;     // +0x1351 all six are (ApplyCrashRamp, traffic/wreckparts.cpp)
    char          m_wheelsCollided; // +0x1352 always 1
    unsigned char m_collisionOff;      // +0x1353 bits: 1 | 4 no contact with the world, 2 no hits with cars, 4 left out of the
                                       // tests of pairs, 8 / 0x10 walls / traffic do not crash it
    signed char   m_settleFrames;   // +0x1354 steps for which the wreck has been nearly still: after some of them it is at rest
    char          pad1355[0x1360 - 0x1355];
};
typedef char CheckSize_CBodyFieldsAfter[sizeof(CBodyFieldsAfter<CCarVtbl>) == 0x1360 ? 1 : -1];

// The data of a car that somebody drives: the part above and the driving.
template <class CBefore>
struct CCarFieldsAfter : public CBodyFieldsAfter<CBefore>
{
    // Copied from the car's tuning record by CopyTuning (0x134710); see physics/vehicletuning.h.
    float         m_dragCoef;               // +0x1360
    float         m_downforceCoef;          // +0x1364
    float         m_rollBrakeForceHeight;   // +0x1368
    float         m_rollAccelForceHeight;   // +0x136C
    float         m_rollSteerForceHeight;   // +0x1370
    float         m_rollDriftForceHeight;   // +0x1374
    float         m_steerMinAngle;          // +0x1378
    float         m_steerMaxAngle;          // +0x137C
    float         m_steerMinVelocity;       // +0x1380
    float         m_steerMaxVelocity;       // +0x1384
    float         m_steerResponse;          // +0x1388
    float         m_brakingFactor;          // +0x138C
    float         m_driftSlideMax;          // +0x1390
    float         m_driftSlideMin;          // +0x1394
    float         m_driftTurnMomentumSlow;  // +0x1398
    float         m_driftTurnMomentumFast;  // +0x139C
    float         m_driftAutoDriftDelay;    // +0x13A0
    float         m_driftTurnRate;          // +0x13A4
    float         m_wallCollisionPenalty;   // +0x13A8
    float         m_lsdmSpeedLimit;         // +0x13AC
    float         m_lsdmSteeringAngle;      // +0x13B0
    float         m_lsdmTorque1;            // +0x13B4
    float         m_lsdmTorque2;            // +0x13B8
    float         m_accelMultiplier;           // +0x13BC
    float         m_steerDragCoef;          // +0x13C0
    float         m_driftMinDriftSpeed;     // +0x13C4
    float         m_driftMaxSpeedPressure;  // +0x13C8
    float         m_engineBrakingFactor;    // +0x13CC
    float         m_cosMaxDriftAngle;       // +0x13D0
    float         m_maxSpeedInBoost;        // +0x13D4
    float         m_inAirCorkscrewDamping;  // +0x13D8
    float         m_sinMinDriftAngleInAir;  // +0x13DC
    float         m_hitSteerAwayTime;       // +0x13E0
    float         m_hitTotalOutOfControlTime;   // +0x13E4
    float         m_hitSteeringMaxAngle;    // +0x13E8
    float         m_hitSteeringMaxVelocity; // +0x13EC
    float         m_hitSteeringDragCoef;    // +0x13F0
    CRacer       *m_racer;          // +0x13F4
    CVehicleTuning *m_tuning;       // +0x13F8 registered tuning record, released by 0x104C70
    // The controls: a CCarControls (vehicle/carcontrols.h).
    unsigned char m_buttons;           // +0x13FC CARBUTTON_ bits
    char          pad13FD[3];
    float         m_throttle;           // +0x1400
    float         m_brake;           // +0x1404
    float         m_steer;           // +0x1408
    float         m_stickY;           // +0x140C CCarControls::stickY
    int           m_packedCamera;   // +0x1410 CCarControls::packedCamera: during a crash the camera's rotation (PackQuat), for aftertouch
    float         m_pedal;           // +0x1414
    int           m_1418;           // +0x1418 written, never read
    float         m_lastThrottle;   // +0x141C
    float         m_lastBrake;      // +0x1420
    float         m_lastSteer;      // +0x1424
    float         m_1428;           // +0x1428 written, never read
    float         m_slideTime;      // +0x142C
    float         m_lastDriftPushShare; // +0x1430
    float         m_1434;           // +0x1434 set and negated, never read for anything else
    float         m_fullSteerTime;  // +0x1438
    float         m_airTime;        // +0x143C
    float         m_driftPushShare;     // +0x1440 in a powerslide: the share of the fixed drift push in each wheel's sideways force; the
                                    //         rest is the tyre's own. m_driftSlideMax otherwise
    bool          m_boosting;       // +0x1444
    char          m_wasInAir;       // +0x1445 m_inAir of the step before
    bool          m_boostStart;           // +0x1446 the start of the race was timed well: it starts with a boost
    char          pad1447;
    CGearbox      m_gearbox;        // +0x1448
    char          pad14DC[0x14E0 - 0x14DC];
    CMatrix       m_steerMatrix;    // +0x14E0 the front wheels' axes
    float         m_driveForce;     // +0x1520
    int           m_powerslide;           // +0x1524 EPowerslide
    char          m_goodStart;      // +0x1528 revving at the line
    char          m_wheelspin;      // +0x1529 the wheels spin at the start
    char          m_startStageA;    // +0x152A for m_boostStart: the wheels still spun half a second before the start,
    char          m_startStageB;    // +0x152B ... and then the throttle was let go (to be pressed again)
    float         m_invincibleTime; // +0x152C seconds after a crash for which traffic does not crash it; below 0 = over
    float         m_crashTime;          // +0x1530 seconds since the crash began (only a crashed car of a local player counts it)
    float         m_crashResistance;    // +0x1534 scales the impact that counts as a crash
    float         m_trafficInvulnerableTime;       // +0x1538 world time at which m_trafficInvulnerable was set
    char          m_steerAwaySide;  // +0x153C 1 = steers to the right
    char          m_noSteerDrag;           // +0x153D would switch off the drag of steering (m_steerDragCoef); never set
    char          m_behindPlayer;   // +0x153E an AI's car behind the player it is compared with: scraping along a wall slows it less
    char          m_trafficInvulnerable;           // +0x153F traffic cannot crash it for a while
    char          m_usedRamp;           // +0x1540 touched a surface of type 0x26
    char          pad1541[0x1550 - 0x1541];

    // The controls, m_buttons to m_1418, as one object (vehicle/carcontrols.h).
    struct CCarControls &Controls() { return *(struct CCarControls *)&m_buttons; }
};
typedef CCarFieldsAfter<CNoCarVtbl> CCarFields;
typedef char CheckSize_CCarFieldsVtbl[sizeof(CCarFieldsAfter<CCarVtbl>) == 0x1550 ? 1 : -1];
typedef char CheckSize_CCarFields[sizeof(CCarFields) == 0x1540 ? 1 : -1];

#endif
