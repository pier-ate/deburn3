// Traffic vehicles (placeholder names; traffic_003/004/005, 0x1A6B40-0x1A98C0).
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

struct CTrafficFrame;

// The lane/route record a traffic driver follows (+0x114 of the driver). TODO(merge): the same
// record as world/trafficlight.h's CTrafficCar (g_trafficCars, 0x0063DCB0).
struct CTrafficRoute
{
    char          m_pad00[0x28];
    float         m_lateral;            // +0x28 lateral offset from the lane centre (dodging)
    float         m_speed;              // +0x2C
    float         m_30;                 // +0x30 path parameter
    char          m_pad34[0x40 - 0x34];
    unsigned char m_owner;              // +0x40 vehicle that claimed this car's lane slot, 0xFF = none
    unsigned char m_path;               // +0x41
    char          m_pad42[0x45 - 0x42];
    unsigned char m_45;                 // +0x45 next car on the lane, 0xFF = none
    unsigned char m_state;              // +0x46
    char          m_pad47;
    unsigned char m_48;                 // +0x48 countdown
    unsigned char m_49;                 // +0x49 index of this car (g_trafficFrames)
    char          m_pad4A;
    unsigned char m_flags;              // +0x4B (bit 2: pending link)
    unsigned char m_4c;                 // +0x4C

    // 0x1A0750 (not decompiled): this in EAX, five stack arguments, ret 0x14.
    bool FindLink(CTrafficPath **link, float *dist, float *pos, unsigned char lane, bool keep);
    // 0x1A03F0 (src/world/trafficmodels.cpp): this=ESI, mode=EAX, three stack arguments (ret 0xC). `mode` is
    // declared LAST: SettleOnLane 0x19F3B0 loads it before the pushes of the stack arguments (f39b, R9).
    bool Place(CTrafficPath *path, float param, float offset, int mode);
    // 0x1A09F0 (not decompiled): this=EBX, three stack arguments (ret 0xC).
    void Attach(CTrafficPath *path, bool scripted, bool flags);     // bool: CTrafficCar::Advance hands its bool on whole
    // 0x19FFA0 (not decompiled): the lane frame at path parameter t (this in ECX, ret 8).
    // Defined as CTrafficCar::GetFrame (same record); this view forwards so the final link
    // needs no alias (esc54).
    void GetFrame(float t, CTrafficFrame *out) { ((CTrafficCar *)this)->GetFrame(t, out); }
    // Unlink (0x1A06F0) is CTrafficCar::Unlink (world/trafficlight.h, src/world/trafficmodels.cpp).
    bool Clear();                       // 0x1A0600 (this=EAX): unlinks the car from its lane; returns true
};

enum { ROUTEFLAG_PENDING = 4 };

// The lane record of traffic car i. TODO(merge): CTrafficRoute and world/trafficlight.h's
// CTrafficCar are the same 0x50-byte record; one type should replace both.
inline CTrafficRoute *TrafficRoute(unsigned char i)
{
    return (CTrafficRoute *)&g_trafficCars[i];
}

// 0x00642C10: one frame per traffic car (indexed by CTrafficRoute::m_49), 0x50 bytes.
struct __declspec(align(16)) CTrafficFrame
{
    CMatrix m;                          // +0x00 right, up, at, pos
    CVec4   m_40;                       // +0x40
};
#define g_trafficFrames IN_OBJECT(g_world, 0x34210, CTrafficFrame (*)[])  // 0x00642C10

// The racers as the traffic sees them (0x70 bytes each, passed to 0x1A6B40).
struct __declspec(align(16)) CTrafficRacer
{
    char          m_pad00[0x30];
    CVec4         pos;                  // +0x30
    CVec4         dir;                  // +0x40
    CVec4         m_50;                 // +0x50
    char          m_pad60[0x68 - 0x60];
    unsigned char active;               // +0x68
    unsigned char m_69;                 // +0x69
    char          m_pad6A[0x70 - 0x6A];
};

enum { TRAFFIC_MAX_RACERS = 6, TRAFFIC_MAX_CARS = 254 };

// Per racer, the distance to each traffic car (rows of 254 floats, indexed by the car's m_177).
#define g_trafficRacerDist IN_OBJECT(g_world, 0x39234, float (*)[][TRAFFIC_MAX_CARS])  // 0x00647C34
extern unsigned char g_trafficHornCycle;                // 0x00499D20 (0-4)
extern const float g_trafficDodgeTime[];                // 0x003A5EA4 (by CB3TrafficVehicle::m_type)
#define g_trafficFrozen IN_OBJECT(g_world, 0x3b197, unsigned char *)  // 0x00649B97
#define g_trafficNoBlink IN_OBJECT(g_world, 0x3b198, unsigned char *)  // 0x00649B98
#define g_trafficRandom IN_OBJECT(g_world, 0x3b128, CRandom *)  // 0x00649B28

struct CB3TrafficVehicle;

// The collision body of a car (racer or traffic): only the local box is known (0x2C140).
struct CTrafficBody
{
    char  m_pad000[0xE80];
    CVec4 boxMin;                       // +0xE80 (x and z used)
    CVec4 boxMax;                       // +0xE90
};

// A racer's car as the near-traffic debug draw sees it (g_raceState.racers[0], 0x2C140).
struct CTrafficBoundsView
{
    char          m_pad00[0x10];
    CMatrix       world;                // +0x10
    CTrafficBody *body;                 // +0x50
};

// The traffic update (traffic_003) lists, per racer, up to 8 traffic cars within 4 m.
#define g_nearTraffic IN_OBJECT(g_world, 0x3b08e, unsigned char (*)[TRAFFIC_MAX_RACERS][8])  // 0x00649A8E (CB3TrafficVehicle::m_index)
#define g_numNearTraffic IN_OBJECT(g_world, 0x3b13c, unsigned char (*)[TRAFFIC_MAX_RACERS])  // 0x00649B3C
extern float         g_nearTrafficMargin;                   // 0x003F73C0 (2.0; box inset for the debug draw)

// The traffic manager at 0x006137E0 is CB3TrafficSystem g_trafficSystem (world/trafficnet.h): ReleaseCar
// 0x1A3970 and FreeRoute 0x1A3A80 are its methods (this view was CTrafficNet).

struct __declspec(align(16)) CB3TrafficVehicle
{
    char           m_pad000[0x60];
    CVec4          m_60;                // +0x060
    CMatrix        m_matrix;            // +0x070 (at +0x90, pos +0xA0)
    struct CTrafficBody *m_body;        // +0x0B0 collision body (box at +0xE80; 0x2C140)
    float          m_b4;                // +0x0B4
    float          m_b8;                // +0x0B8 (1)
    float          m_bc;                // +0x0BC
    float          m_c0;                // +0x0C0 (1)
    float          m_speed;             // +0x0C4
    unsigned char  m_c8;                // +0x0C8 effect flags (lights, horn)
    unsigned char  m_c9;                // +0x0C9
    char           m_pad0CA[0xCC - 0xCA];
    float          m_cc[9];             // +0x0CC set to constants by Setup (0x1A7210); members so the m_176 load
                                        // schedules above their stores (esc244, ddc)
    float          m_racerAhead[TRAFFIC_MAX_RACERS];   // +0x0F0 racer offset along m_matrix.at
    int            m_108;               // +0x108
    int            m_10c;               // +0x10C
    CB3TrafficVehicle *m_trailer;          // +0x110 towed vehicle (removed with this one)
    CTrafficRoute *m_route;             // +0x114
    CTrafficPath  *m_link;              // +0x118 the path being joined
    float          m_linkDist;          // +0x11C
    float          m_120;               // +0x120
    float          m_dodgeTime;         // +0x124
    float          m_128;               // +0x128
    float          m_12c;               // +0x12C
    float          m_130;               // +0x130
    float          m_134;               // +0x134
    float          m_138;               // +0x138
    float          m_13c;               // +0x13C
    float          m_blinkTime;         // +0x140 (-1 = off)
    float          m_hornTime;          // +0x144 (-1 = off)
    float          m_brakeTime;         // +0x148 (-1 = off)
    float          m_14c;               // +0x14C
    float          m_150;               // +0x150
    float          m_154;               // +0x154
    float          m_158;               // +0x158
    float          m_15c;               // +0x15C
    float          m_pos;               // +0x160
    float          m_nextScan;          // +0x164 g_worldTime of the next racer scan
    float          m_168;               // +0x168
    int            m_16c;               // +0x16C
    signed char    m_hornRacer;         // +0x170 racer honked at, -1 = none
    unsigned char  m_171;               // +0x171
    unsigned char  m_hornState;         // +0x172 0 idle, 1 done, 2 honking
    signed char    m_type;              // +0x173
    unsigned char  m_174;               // +0x174 flags (2: trailer, 4: scripted)
    unsigned char  m_blink;             // +0x175 indicator flags (1 right, 4 left)
    unsigned char  m_176;               // +0x176
    unsigned char  m_index;             // +0x177 index into g_trafficRacerDist rows
    unsigned char  m_hornCycle;         // +0x178
    unsigned char  m_hornStep;          // +0x179
    unsigned char  m_17a;               // +0x17A flags (1: removed / needs placing)
    unsigned char  m_17b;               // +0x17B one bit per racer in range

    void Reset();                       // 0x1A8C90 (traffic_004; this=EDX)
    void TryLink();                     // 0x1A8E80 (traffic_004; this=EAX)
    void UpdateLink();                  // 0x1A8EE0 (traffic_004; this=EAX)
    void EnterLink(CTrafficPath *link, float dist);   // 0x1A9040 (traffic_004; this=ECX, link=EAX)
    void DoTrafficBehaviour(CTrafficRacer *racers, int count);         // 0x1A9170 (this=EAX)
    bool ApplyNiceSameWayBehaviour(CTrafficRacer *racers, int i, float dist);    // 0x1A9360 (this=ECX)
    bool ApplyNiceOncomingBehaviour(CTrafficRacer *racers, int i, float dist);   // 0x1A9600 (this=ESI, dist=XMM0)
    void StartHorn(int i);
    void Drive();                       // 0x1A7910 (traffic_003; this=EDI; MVP draft only, not decompiled)
    void Remove();                      // 0x1A75A0 (this=ECX; recursive through m_trailer)
    void ReleaseRoute();                // 0x1A8C30 (this=ESI)
    bool Setup(int type, unsigned char a2);      // 0x1A7210 (traffic_003; this=ECX, ret 8): initialises a freshly popped driver for a vehicle type
    void InitalisePosition();           // 0x1A7600 (traffic_003; this=ESI; PS2 CB3TrafficVehicle::InitalisePosition)
    void InitaliseTrailerPosition();    // 0x1A8220 (this=EAX; not decompiled)
    void Update(CTrafficRacer *racers, int count);   // 0x1A6B40 (traffic_003; this=EAX, racers and count pushed, ret 8)
    void UpdateTrailerPosition();       // 0x1A8640 (traffic_003; this=EDI; PS2 CB3TrafficVehicle::UpdateTrailerPosition)
};
#define g_trafficDrivers IN_OBJECT(g_world, 0x175b0, CB3TrafficVehicle (*)[])  // 0x00625FB0 (0x180 bytes each, by m_index)

// 0x0002C140 (track_001): debug draw of racer 0's box and its near traffic.
void DrawNearTrafficBounds();

#endif
