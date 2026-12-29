// The drivers of the traffic (src/traffic/trafficvehicle.cpp).
//
// A traffic vehicle (CB3TrafficVehicle) drives along a lane record (CTrafficRoute, the 0x50-byte
// traffic car at 0x0063DCB0 that world/trafficlight.h calls CTrafficCar) and reacts to the racers
// around it (CTrafficRacer, 0x70-byte records passed in by the traffic manager).
#ifndef TRAFFIC_TRAFFICCAR_H
#define TRAFFIC_TRAFFICCAR_H

#include "core/inobject.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "world/trafficlight.h"
#include "core/random.h"
#include "physics/cardamage.h"

struct CTrafficFrame;

// The lane/route record a traffic driver follows (+0x114 of the driver). The same
// record as world/trafficlight.h's CTrafficCar (g_trafficCars, 0x0063DCB0).
struct CTrafficRoute
{
    char          m_pad00[0x28];
    float         m_lateral;            // +0x28 how far it has moved over from its place on the lane (dodging), positive: to the right
    float         m_speed;              // +0x2C
    float         m_pathParam;                 // +0x30 path parameter: the number of the path's point it has passed, plus the share of the
                                               //       way to the next one. It counts points, not metres
    char          m_pad34[0x40 - 0x34];
    unsigned char m_owner;              // +0x40 the vehicle that has turned off in front of it and that it gives way to, 0xFF = none
    unsigned char m_path;               // +0x41
    char          m_pad42[0x45 - 0x42];
    unsigned char m_carFollowing;                 // +0x45 the car that FOLLOWS on the lane, 0xFF = none
    unsigned char m_state;              // +0x46 TRAFFICCAR_DRIVING .. (CTrafficCar::mode)
    char          m_pad47;
    unsigned char m_lanesToExit;         // +0x48 how many lanes it still has to move over (CRoadNode::PickOffset; 1 also for a turn), 0 = it stays on its lane
    unsigned char m_index;                 // +0x49 index of this car (g_trafficFrames)
    char          m_pad4A;
    unsigned char m_flags;              // +0x4B CARFLAG_* (world/trafficlight.h); 4: it takes a turn at the end of its lane
    unsigned char m_exitSide;                 // +0x4C where it turns: 1 = to the left, 0 = to the right

    // 0x1A0750: this in EAX, five stack arguments, ret 0x14.
    bool FindLink(CTrafficPath **link, float *linkParam, float *ownParam, unsigned char toLeft, bool turning);
    // 0x1A03F0 (src/world/trafficmodels.cpp): this=ESI, mode=EAX, three stack arguments (ret 0xC). `mode` must
    // stay the last parameter, for SettleOnLane 0x19F3B0.
    bool Place(CTrafficPath *path, float param, float offset, int mode);
    // 0x1A09F0: this=EBX, three stack arguments (ret 0xC).
    void Attach(CTrafficPath *path, bool special, bool scripted);   // scripted must stay a bool
    // 0x19FFA0: the lane frame at path parameter t (this in ECX, ret 8), CTrafficCar::GetFrame.
    void GetFrame(float t, CTrafficFrame *out) { ((CTrafficCar *)this)->GetFrame(t, out); }
    // Unlink (0x1A06F0) is CTrafficCar::Unlink (world/trafficlight.h, src/world/trafficmodels.cpp).
    bool Clear();                       // 0x1A0600 (this=EAX): unlinks the car from its lane; returns true
};

enum { ROUTEFLAG_PENDING = 4 };

// The lane record of traffic car i.
inline CTrafficRoute *TrafficRoute(unsigned char i)
{
    return (CTrafficRoute *)&g_trafficCars[i];
}

// 0x00642C10: one frame per traffic car (indexed by CTrafficRoute::m_index), 0x50 bytes.
struct __declspec(align(16)) CTrafficFrame
{
    CMatrix m;                          // +0x00 left, up, at, pos
    CVec4   lanePos;                       // +0x40
};
#define g_trafficFrames IN_OBJECT(g_world, 0x34210, CTrafficFrame (*)[])  // 0x00642C10

// The racers as the traffic sees them (0x70 bytes each, passed to 0x1A6B40).
struct __declspec(align(16)) CTrafficRacer
{
    char          m_pad00[0x30];
    CVec4         pos;                  // +0x30
    CVec4         velocity;             // +0x40 of its car
    CVec4         rangePos;             // +0x50 the position that decides which traffic is in range of the racer
    char          m_pad60[0x68 - 0x60];
    unsigned char active;               // +0x68 a player on this console; only near these does the traffic really drive
    unsigned char hornOn;                 // +0x69 only ever set for such a player
    char          m_pad6A[0x70 - 0x6A];
};

enum { TRAFFIC_MAX_RACERS = 6, TRAFFIC_MAX_CARS = 254 };

// Per racer, the distance to each traffic car (rows of 254 floats, indexed by the car's m_index).
#define g_trafficRacerDist IN_OBJECT(g_world, 0x39234, float (*)[][TRAFFIC_MAX_CARS])  // 0x00647C34
extern unsigned char g_trafficHornCycle;                // 0x00499D20 (0-4)
extern const float g_trafficDodgeSharpness[];                // 0x003A5EA4 (by CB3TrafficVehicle::m_type) values for m_dodgeSharpness
#define g_trafficTimedSections IN_OBJECT(g_world, 0x3b197, unsigned char *)  // 0x00649B97 CB3TrafficSystem::m_timedSections
#define g_trafficScripted IN_OBJECT(g_world, 0x3b198, unsigned char *)  // 0x00649B98 CB3TrafficSystem::m_scripted
#define g_trafficRandom IN_OBJECT(g_world, 0x3b128, CRandom *)  // 0x00649B28

struct CB3TrafficVehicle;

// CB3TrafficVehicle::m_type, named after the messages for a takedown into one (CAwardTracker::Credit, score/combo.cpp). What 0, 6
// and 10 are is not known.
enum ETrafficType
{
    TRAFFICTYPE_CAR      = 1,
    TRAFFICTYPE_VAN      = 2,
    TRAFFICTYPE_TRUCK    = 3,
    TRAFFICTYPE_BIG_RIG  = 4,
    TRAFFICTYPE_BUS      = 5,
    TRAFFICTYPE_L_TRAIN  = 7,
    TRAFFICTYPE_TRAM     = 8,
    TRAFFICTYPE_MONORAIL = 9,
    TRAFFICTYPE_TRAILER  = 11
};

// CB3TrafficVehicle::m_flags.
enum ETrafficFlag
{
    TRAFFICFLAG_USED     = 1,
    TRAFFICFLAG_CRASHED  = 2,
    TRAFFICFLAG_SPECIAL  = 4,           // the types 6 to 10: keeps to its path and gives way to nothing
    TRAFFICFLAG_SCRIPTED = 8            // it is g_trafficScriptDriver
};

// CB3TrafficVehicle::m_hornState and m_blink.
enum { HORN_IDLE = 0, HORN_DONE = 1, HORN_ON = 2 };
enum { BLINK_LEFT = 1, BLINK_RIGHT = 4 };

// The traffic update (traffic/trafficvehicle) lists, per racer, up to 8 traffic cars within 16 m.
#define g_nearTraffic IN_OBJECT(g_world, 0x3b08e, unsigned char (*)[TRAFFIC_MAX_RACERS][8])  // 0x00649A8E (CB3TrafficVehicle::m_index)
#define g_numNearTraffic IN_OBJECT(g_world, 0x3b13c, unsigned char (*)[TRAFFIC_MAX_RACERS])  // 0x00649B3C
extern float         g_nearTrafficMargin;                   // 0x003F73C0 (2.0) how close a near miss is, metres

// A traffic driver: where its car is on the lane, whether it dodges, brakes, honks or changes lanes. The manager of them
// all is CB3TrafficSystem g_trafficSystem (0x006137E0, world/trafficnet.h).
struct __declspec(align(16)) CB3TrafficVehicle
{
    char           m_axles[0x60];       // +0x000 two CTrafficAxle (world/trafficaxle.h): front and rear
    CVec4          m_lanePos;                // +0x060
    CMatrix        m_matrix;            // +0x070 (at +0x90, pos +0xA0)
    SCarPartModel *m_body;              // +0x0B0 its model, which has the box (boxMax and boxMin)
    float          m_rollSin;                // +0x0B4
    float          m_rollCos;                // +0x0B8 (1)
    float          m_pitchSin;                // +0x0BC
    float          m_pitchCos;                // +0x0C0 (1)
    float          m_speed;             // +0x0C4
    unsigned char  m_lights;            // +0x0C8 CARLIGHT_* (as SCarDefinition::lights)
    unsigned char  m_colour;                // +0x0C9
    signed char    m_streamSection;     // +0x0CA the track section under the car, -1 = none is loaded there (0x1A4710)
    unsigned char  m_visible;           // +0x0CB its sphere is in the view
    float          m_light[9];             // +0x0CC the light at its place (a SLight); constants by Setup (0x1A7210)
    float          m_racerAhead[TRAFFIC_MAX_RACERS];   // +0x0F0 how far ahead of it each racer is (m), negative = behind it
    CB3TrafficVehicle *m_next;             // +0x108 the next in the list it waits in (free, pending or removed)
    CB3TrafficVehicle *m_leader;           // +0x10C the vehicle that tows this one, or 0
    CB3TrafficVehicle *m_trailer;          // +0x110 towed vehicle (removed with this one)
    CTrafficRoute *m_route;             // +0x114
    CTrafficPath  *m_link;              // +0x118 the path being joined
    float          m_linkParam;          // +0x11C the point (path parameter) of m_link at which it joins, -1 = none
    float          m_wheelRadius;               // +0x120
    float          m_dodgeSharpness;         // +0x124 how sharply it moves over (1 as a rule, up to 4). It steers at a point
                                        //        ahead that comes nearer as this grows (Drive)
    float          m_wheelAngle;               // +0x128
    float          m_12c;               // +0x12C no reader found
    float          m_steerAngle;        // +0x130 of the front wheels: its sine
    float          m_rearHitch;               // +0x134
    float          m_frontHitch;               // +0x138
    float          m_13c;               // +0x13C no reader found
    float          m_blinkTime;         // +0x140 (-1 = off)
    float          m_hornTime;          // +0x144 (-1 = off)
    float          m_brakeTime;         // +0x148 (-1 = off)
    float          m_rearAxle;               // +0x14C
    float          m_frontAxle;               // +0x150
    float          m_rollGain;               // +0x154
    float          m_pitchGain;               // +0x158
    float          m_maxLean;               // +0x15C
    float          m_leaveParam;               // +0x160 the point (path parameter) of its own lane at which it leaves for m_link
    float          m_nextScan;          // +0x164 g_worldTime of the next racer scan
    float          m_mass;              // +0x168 kg (CVehicleSprings::mass of its model)
    int            m_slot;               // +0x16C its CEntitySlot in the entity table (vehicle/entitytable.h), as a number
    signed char    m_hornRacer;         // +0x170 racer honked at, -1 = none
    unsigned char  m_payload;           // +0x171 which of the model's loads it carries (SCarPartModel::payloads)
    unsigned char  m_hornState;         // +0x172 0 idle, 1 done, 2 honking
    signed char    m_type;              // +0x173 ETrafficType
    unsigned char  m_flags;               // +0x174 1: in use, 2: it has crashed, 4: special, the types 6 to 10, 8: g_trafficScriptDriver
    unsigned char  m_blink;             // +0x175 indicator flags (1 left, 4 right)
    unsigned char  m_modelIndex;               // +0x176
    unsigned char  m_index;             // +0x177 index into g_trafficRacerDist rows
    unsigned char  m_hornCycle;         // +0x178
    unsigned char  m_hornStep;          // +0x179
    unsigned char  m_placeFlags;               // +0x17A flags (1: removed / needs placing, 2: the camera is inside it)
    unsigned char  m_racersInRange;               // +0x17B one bit per player within 250 m; no reader found

    void Reset();                       // 0x1A8C90 (this=EDX)
    void TryLink();                     // 0x1A8E80 (this=EAX)
    void UpdateLink();                  // 0x1A8EE0 (this=EAX)
    void EnterLink(CTrafficPath *link, float linkParam);   // 0x1A9040 (this=ECX, link=EAX)
    void DoTrafficBehaviour(CTrafficRacer *racers, int count);         // 0x1A9170 (this=EAX)
    bool ApplyNiceSameWayBehaviour(CTrafficRacer *racers, int i, float dist);    // 0x1A9360 (this=ECX)
    bool ApplyNiceOncomingBehaviour(CTrafficRacer *racers, int i, float dist);   // 0x1A9600 (this=ESI, dist=XMM0)
    void StartHorn(int i);
    void Drive();                       // 0x1A7910 (traffic/trafficvehicle; this=EDI)
    void Remove();                      // 0x1A75A0 (this=ECX; recursive through m_trailer)
    void ReleaseRoute();                // 0x1A8C30 (this=ESI)
    bool Setup(int type, unsigned char a2);      // 0x1A7210 (traffic/trafficvehicle; this=ECX, ret 8): initialises a freshly popped driver for a vehicle type
    void InitalisePosition();           // 0x1A7600 (traffic/trafficvehicle; this=ESI; the original's name and spelling, from the PS2 version)
    void InitaliseTrailerPosition();    // 0x1A8220 (this=EAX)
    void Update(CTrafficRacer *racers, int count);   // 0x1A6B40 (traffic/trafficvehicle; this=EAX, racers and count pushed, ret 8)
    void UpdateTrailerPosition();       // 0x1A8640 (traffic/trafficvehicle; this=EDI; PS2 CB3TrafficVehicle::UpdateTrailerPosition)
};
#define g_trafficDrivers IN_OBJECT(g_world, 0x175b0, CB3TrafficVehicle (*)[])  // 0x00625FB0 (0x180 bytes each, by m_index)

// 0x0002C140 (track/neartrafficdebug): debug draw of racer 0's box and its near traffic.
void DrawNearTrafficBounds();

#endif
