// Traffic lights, and the lane record of a traffic car, which most of the traffic code works on. The traffic system holds an
// array of 0x18-byte lights at +0x117CC (count byte at +0x363AF), updated by 0x1A2683 each frame. Each light
// holds up to 4 queued traffic cars (indices into g_trafficCars, 0xFF = empty). Phase 0 is green, 1 amber, 2 red (the colours of
// the lamps in RenderTraffic, src/world/trafficdraw.cpp).
#ifndef WORLD_TRAFFICLIGHT_H
#define WORLD_TRAFFICLIGHT_H

#include "core/inobject.h"
#include "world/distancetable.h"

struct CTrafficFrame;

// The gaps that the cars of a lane keep: `count` sets of them, of which each car has one (gapTableSlot). CRoadNode::NextTable
// deals them out in turn.
struct CLaneLimits
{
    float *limit;                       // +0x00 gap to the nearest car on its own lane, in front or behind
    float *sideLimitA;                      // +0x04 gap to a car on the lane to its left (CTrafficCar::sidePathA)
    float *sideLimitB;                       // +0x08 gap to a car on the lane to its right (sidePathB)
    float  sideRange;                   // +0x0C a car on a neighbouring lane counts only when it is nearer than this
    int    count;                       // +0x10
};

// CTrafficCar::m_flags
enum
{
    CARFLAG_PASSED_POINT = 1,           // it has passed a point of its lane in this frame (Advance)
    CARFLAG_PENDING_LINK = 4,           // it is going to turn off
    CARFLAG_USED         = 8,           // the record is out of the pool
    CARFLAG_PLACED       = 0x10         // set by Place; no reader is known
};

// A traffic car as a place on a lane: which path, how far along it, how fast, and its neighbours on the lane. 0x50 bytes each at
// 0x0063DCB0. Its body and its behaviour are CB3TrafficVehicle (traffic/trafficcar.h), whose m_route it is.
struct CTrafficCar
{
    float         laneSpeed;                 // +0x00 mph, the speed of its lane
    float         gapAhead;                 // +0x04 metres to the car in front
    float         frontZ;                 // +0x08 5: where the car ends in front,
    float         rearZ;                 // +0x0C -5 and behind
    float         stopDistance;         // +0x10 distance to the stop line, -1 when not stopping
    float         followDistance;                 // +0x14 5: nearer than this to the car in front it goes slower
    float         speedChange;                 // +0x18 of this frame, m/s
    float         panicSpeedChange;                 // +0x1C the same while it is frightened (mode 4)
    float         stepLength;                 // +0x20 metres between the two path points around it
    float         flow;                 // +0x24 vehicles of its type per minute on its way (from CRoadNode::m_flows, split at each exit)
    float         m_lateral;            // +0x28 how far it has moved over from its place on the lane (dodging), positive: to the right
    float         speedMps;                 // +0x2C
    float         pathParam;            // +0x30 the number of the path's point it has passed, plus the share of the way to the next one. It
                                        //       counts points, not metres
    float         laneOffset;                 // +0x34 its place across the lane, 0 (left edge) to 1; Place keeps it within 0.2 to 0.8
    CLaneLimits  *gapTable;                 // +0x38 the gaps to other cars that it keeps, or 0
    unsigned short sidePointA;                // +0x3C the point beside it on the lane to its left (0xFFFF = none)
    unsigned short sidePointB;                // +0x3E and to its right
    unsigned char m_leavingVehicle;              // +0x40 the vehicle that has turned off in front of it and that it gives way to, 0xFF = none
    unsigned char path;                 // +0x41 index into g_trafficPaths
    unsigned char sidePathA;                 // +0x42 the lane to its left,
    unsigned char sidePathB;                 // +0x43 to its right; 0xFF = none
    unsigned char carInFront;               // +0x44 the car in FRONT on the lane (further along it), 0xFF = none
    unsigned char carFollowing;                // +0x45 the car that FOLLOWS on the lane, 0xFF = none
    unsigned char mode;                 // +0x46 1 driving, 2 stopping at a line, 3 held up by the car in front, 4 frightened
                                        //       by a racer or a wreck, 5 held up by m_leavingVehicle, 6 slower, 7 faster than the lane
    unsigned char gapTableSlot;                 // +0x47
    unsigned char lanesToExit;                 // +0x48 how many lanes it still has to move over (CRoadNode::PickOffset; 1 also for a turn), 0 = it stays on its lane
    unsigned char index;                 // +0x49 index of this car (g_trafficFrames)
    unsigned char driverIndex;                 // +0x4A
    unsigned char m_flags;              // +0x4B (CARFLAG_*)
    unsigned char exitSide;                 // +0x4C where it turns: 1 = to the left, 0 = to the right (FindLink; seen in the tracks' data)
    unsigned char type;                 // +0x4D
    char          m_pad4E[2];

    void Reset();                       // 0x001A0940 (this=EAX)
    bool SettleOnLane();                // 0x0019F3B0 (this=ECX, recursive): claims this car's g_laneCars slots, evicting or yielding to the car already there
    void LeaveLightQueues();                      // 0x001A06F0 (this on the stack, ret 4): drops this car from the lights' queues
    void UpdateSpeed(int count, bool timedSections, bool scripted);   // 0x0019F560 (this=EDI, three stack arguments, ret 0xC)
    bool Advance(bool scripted);        // 0x0019F1C0 (this=EAX, scripted on the stack, ret 4); scripted must stay a bool
    void UpdateFrame();              // 0x0019FF80 (this=ECX): GetFrame(pathParam, &g_trafficFrames[index])
    void GetFrame(float t, CTrafficFrame *out);     // 0x0019FFA0 (this=ECX, ret 8): the lane frame at path parameter t
    // 0x1A0750: this in EAX, five stack arguments, ret 0x14.
    bool FindLink(struct CTrafficPath **link, float *linkParam, float *ownParam, unsigned char toLeft, bool turning);
    // 0x1A03F0: this=ESI, mode=EAX, three stack arguments (ret 0xC). `mode` must stay the last parameter, for SettleOnLane 0x19F3B0.
    bool Place(struct CTrafficPath *path, float param, float offset, int mode);
    // 0x1A09F0: this=EBX, three stack arguments (ret 0xC).
    void PassRoadNode(struct CTrafficPath *path, bool special, bool scripted);   // scripted must stay a bool
    bool LeaveLane();                   // 0x1A0600 (this=EAX): unlinks the car from its lane; returns true
};
#define g_trafficCars IN_OBJECT(g_world, 0x2f2b0, CTrafficCar (*)[])  // 0x0063DCB0

enum { TRAFFICCAR_DRIVING = 1, TRAFFICCAR_STOPPING = 2, TRAFFICCAR_NONE = 0xFF };
// The other values of CTrafficCar::mode (0 = the record is not in use).
enum
{
    TRAFFICCAR_OFF        = 0,
    TRAFFICCAR_HELD_UP    = 3,          // by the car in front
    TRAFFICCAR_FRIGHTENED = 4,          // by a racer or a wreck
    TRAFFICCAR_GIVING_WAY = 5,          // to m_leavingVehicle
    TRAFFICCAR_SLOWER     = 6,          // than its lane
    TRAFFICCAR_FASTER     = 7
};

// Must stay __forceinline, for 0x19BF30.
__forceinline CTrafficCar *GetTrafficCar(unsigned char index)
{
    if (index == TRAFFICCAR_NONE)
        return 0;
    return &g_trafficCars[index];
}

// A lane the traffic drives along: 0x4C bytes each at 0x0060EC2C.
struct CTrafficPath
{
    CDistancePath  curve;               // +0x00
    unsigned short laneBase;            // +0x04 first entry in g_laneCars
    unsigned char  nodes[24];           // +0x06 the road nodes that start cars on it (index into CB3TrafficSystem::m_nodes)
    unsigned char  nodeLinks[24];       // +0x1E and which link of each node it is
    unsigned char  lanes[16];           // +0x36 the turns that begin on it: index into g_laneEntries (world/trafficnode.h)
    unsigned char  firstCar;           // +0x46 car nearest the end, 0xFF = none
    unsigned char  ownIndex;                // +0x47 this path's own index in g_trafficPaths
    unsigned char  numNodes;            // +0x48
    unsigned char  numLanes;            // +0x49
    char           m_pad4A[0x4C - 0x4A];

    CTrafficCar *CarNear(float param);  // 0x0019E2A0 (this EAX, param on the stack)
};

// Only the owner of the function below.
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
#define g_laneCars IN_OBJECT(g_world, 0x3b17c, unsigned char **)  // 0x00649B7C: per path point the car at it or the next one ahead of it, 0xFF = none

// Lanes controlled by one light.
struct CLightLanes
{
    int          *approachParam;            // +0x00 per lane: path parameter where the way up to the line begins
    int          *stopParam;        // +0x04 per lane: path parameter of the stop line (QueueCars measures the distance to it)
    int           m_08;                 // +0x08 never used
    int          *path;                 // +0x0C per lane: index into g_trafficPaths
    unsigned char glows[4];             // +0x10 its lamps: index into CB3TrafficSystem's glow points
    unsigned char numGlows;             // +0x14
    unsigned char numLanes;             // +0x15
};

// How long each phase of a light lasts.
struct CLightTiming
{
    int   firstRedTime;                         // +0x00 really a float: seconds of the red phase that the light begins with when these times are set
    float phaseTime[3];                 // +0x04 red, +0x08 green, +0x0C amber: seconds, 0 = the light leaves the phase out
};

// CTrafficLight::m_phase.
enum ELightPhase
{
    LIGHTPHASE_GREEN = 0,
    LIGHTPHASE_AMBER = 1,
    LIGHTPHASE_RED   = 2
};
// CLightTiming::phaseTime has them in another order.
enum ELightTime
{
    LIGHTTIME_RED   = 0,
    LIGHTTIME_GREEN = 1,
    LIGHTTIME_AMBER = 2
};

// A set of lights at a junction.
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
    unsigned char  m_phase;             // +0x14 ELightPhase
    char           m_pad15[3];
};

// Only the owner of the function below.
class CTrafficLights
{
public:
    // `this` is unused (ret 4, light pushed by 0x19E6FC/0x19E748).
    void QueueCars(CTrafficLight *light);   // 0x0019E860
};
extern CTrafficLights g_trafficLights;

#endif
