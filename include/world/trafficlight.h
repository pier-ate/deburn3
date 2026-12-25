// Traffic lights (wave 1, world_013, 0x19E6D0-0x19EB98). The world object holds an array of
// 0x18-byte lights at +0x117CC (count byte at +0x363AF), updated by 0x1A2683 each frame. Each light
// holds up to 4 queued traffic cars (indices into g_trafficCars, 0xFF = empty). Names are
// placeholders, including the meaning of the three phases.
#ifndef WORLD_TRAFFICLIGHT_H
#define WORLD_TRAFFICLIGHT_H

#include "core/inobject.h"
#include "world/distancetable.h"

struct CTrafficFrame;

// CTrafficCar::m_flags
enum { CARFLAG_PENDING_LINK = 4, CARFLAG_FREE = 8 };

// 0x0063DCB0: traffic cars (lane records), 0x50 bytes each. Reset by 0x1A0940. traffic/trafficcar.h's
// CTrafficRoute is a second view of the same record (TODO(merge)).
struct CTrafficCar
{
    float         m_00;                 // +0x00
    float         m_04;                 // +0x04
    float         m_08;                 // +0x08 5
    float         m_0C;                 // +0x0C -5
    float         stopDistance;         // +0x10 distance to the stop line, -1 when not stopping
    float         m_14;                 // +0x14 5
    float         m_18;                 // +0x18
    float         m_1C;                 // +0x1C
    float         m_20;                 // +0x20
    float         m_24;                 // +0x24
    float         m_lateral;            // +0x28 lateral offset from the lane centre (dodging)
    float         m_2C;                 // +0x2C
    float         pathParam;            // +0x30
    float         m_34;                 // +0x34
    int           m_38;                 // +0x38
    unsigned short m_3C;                // +0x3C
    unsigned short m_3E;                // +0x3E
    unsigned char m_owner;              // +0x40 vehicle that claimed this car's lane slot, 0xFF = none
    unsigned char path;                 // +0x41 index into g_paths
    unsigned char m_42;                 // +0x42
    unsigned char m_43;                 // +0x43
    unsigned char behind;               // +0x44 previous car on the lane, 0xFF = none
    unsigned char ahead;                // +0x45 next car on the lane, 0xFF = none
    unsigned char mode;                 // +0x46 1 = driving, 2 = stopping at a light
    unsigned char m_47;                 // +0x47
    unsigned char m_48;                 // +0x48
    unsigned char m_49;                 // +0x49 index of this car (g_trafficFrames)
    unsigned char m_4A;                 // +0x4A
    unsigned char m_flags;              // +0x4B (CARFLAG_*)
    unsigned char m_4C;                 // +0x4C
    unsigned char m_4D;                 // +0x4D
    char          m_pad4E[2];

    void Reset();                       // 0x001A0940 (this=EAX)
    bool SettleOnLane();                // 0x0019F3B0 (this=ECX, recursive): claims this car's g_laneCars slots, evicting or yielding to the car already there
    void Unlink();                      // 0x001A06F0 (this on the stack, ret 4): drops this car from the lights' queues
    void UpdateSpeed(int numFlow, bool skipA, bool skipB);   // 0x0019F560 (this=EDI, three stack arguments, ret 0xC)
    bool Advance(bool flags);           // 0x0019F1C0 (this=EAX, flags on the stack, ret 4); bool: 0x1A2537 `xor edx,edx; mov dl`
    void UpdateFrame();              // 0x0019FF80 (this=ECX): GetFrame(pathParam, &g_trafficFrames[m_49])
    void GetFrame(float t, CTrafficFrame *out);     // 0x0019FFA0 (this=ECX, ret 8; not decompiled)
};
#define g_trafficCars IN_OBJECT(g_world, 0x2f2b0, CTrafficCar (*)[])  // 0x0063DCB0

enum { TRAFFICCAR_DRIVING = 1, TRAFFICCAR_STOPPING = 2, TRAFFICCAR_NONE = 0xFF };

// esc678: __forceinline (no out-of-line copy in the game; the whole-program link called one twice from
// 0x19BF30, a harness MATCH).
__forceinline CTrafficCar *GetTrafficCar(unsigned char index)
{
    if (index == TRAFFICCAR_NONE)
        return 0;
    return &g_trafficCars[index];
}

// 0x0060EC2C: traffic paths, 0x4C bytes each (also passed to CDistancePath::ParamAt by
// 0x1A5CEE and friends).
struct CTrafficPath
{
    CDistancePath  curve;               // +0x00
    unsigned short laneBase;            // +0x04 first entry in g_laneCars
    char           m_pad06[0x46 - 0x06];
    unsigned char  firstCar;            // +0x46 car nearest the end, 0xFF = none
    unsigned char  m_47;                // +0x47 a path index (the axles switch to it on a hit; world_009)
    char           m_pad48[0x4C - 0x48];

    CTrafficCar *CarNear(float param);  // 0x0019E2A0 (this EAX, param on the stack)
};

class CTraffic
{
public:
    // The neighbour (behind or ahead) closest to `car` along `path`. `this` is unused (ret 8).
    CTrafficCar *NearestNeighbour(const CTrafficPath *path, const CTrafficCar *car);  // 0x0019E430
};
#define g_trafficPaths IN_OBJECT(g_world, 0x22c, CTrafficPath (*)[])  // 0x0060EC2C

inline CTrafficPath *GetTrafficPath(unsigned char index)
{
    if (index == 0xFF)
        return 0;
    return &g_trafficPaths[index];
}
#define g_laneCars IN_OBJECT(g_world, 0x3b17c, unsigned char **)  // 0x00649B7C: car at each path point, 0xFF = none

// Lanes controlled by one light.
struct CLightLanes
{
    int          *stopParam;            // +0x00 per lane: path parameter of the stop line
    int          *approachParam;        // +0x04 per lane
    int           m_08;
    int          *path;                 // +0x0C per lane: index into g_paths
    char          m_pad10[5];
    unsigned char numLanes;             // +0x15
};

struct CLightTiming
{
    int   m_00;
    float phaseTime[3];                 // +0x04, +0x08, +0x0C
};

class CTrafficLight                     // 0x18 bytes
{
public:
    void Update(float now);             // 0x0019E6D0 (this ESI, now on the stack)
    void ReleaseCars();                 // 0x0019E800 (this EDX)

    CLightLanes   *m_lanes;             // +0x00
    CLightTiming  *m_timing;            // +0x04
    float          m_phaseStart;        // +0x08
    float          m_phaseLength;       // +0x0C
    unsigned char  m_queued[4];         // +0x10 per lane: car waiting at the line, 0xFF = none
    unsigned char  m_phase;             // +0x14 0, 1, 2
    char           m_pad15[3];
};

class CTrafficLights
{
public:
    // `this` is unused (ret 4, light pushed by 0x19E6FC/0x19E748).
    void QueueCars(CTrafficLight *light);   // 0x0019E860
};
extern CTrafficLights g_trafficLights;

#endif
