// Traffic lights (wave 1, world_013, 0x19E6D0-0x19EB98). The world object holds an array of
// 0x18-byte lights at +0x117CC (count byte at +0x363AF), updated by 0x1A2683 each frame. Each light
// holds up to 4 queued traffic cars (indices into g_trafficCars, 0xFF = empty). Names are
// placeholders, including the meaning of the three phases.
#ifndef WORLD_TRAFFICLIGHT_H
#define WORLD_TRAFFICLIGHT_H

#include "world/distancetable.h"

// 0x0063DCB0: traffic cars, 0x50 bytes each.
struct CTrafficCar
{
    char          m_pad00[0x10];
    float         stopDistance;         // +0x10 distance to the stop line, -1 when not stopping
    char          m_pad14[0x2C - 0x14];
    float         m_2C;                 // +0x2C
    float         pathParam;            // +0x30
    char          m_pad34[0x41 - 0x34];
    unsigned char path;                 // +0x41 index into g_paths
    char          m_pad42[0x44 - 0x42];
    unsigned char behind;               // +0x44 previous car on the lane, 0xFF = none
    unsigned char ahead;                // +0x45 next car on the lane, 0xFF = none
    unsigned char mode;                 // +0x46 1 = driving, 2 = stopping at a light
    char          m_pad47[2];
    unsigned char m_49;                 // +0x49
    char          m_pad4A[0x50 - 0x4A];
};
extern CTrafficCar g_trafficCars[];     // 0x0063DCB0

enum { TRAFFICCAR_DRIVING = 1, TRAFFICCAR_STOPPING = 2, TRAFFICCAR_NONE = 0xFF };

inline CTrafficCar *GetTrafficCar(unsigned char index)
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
extern CTrafficPath    g_trafficPaths[];    // 0x0060EC2C

inline CTrafficPath *GetTrafficPath(unsigned char index)
{
    if (index == 0xFF)
        return 0;
    return &g_trafficPaths[index];
}
extern unsigned char  *g_laneCars;          // 0x00649B7C: car at each path point, 0xFF = none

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
