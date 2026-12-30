// A junction without lights, where traffic cars give way to each other. It owns up to four lanes. Each lane has
// a path (index into g_trafficPaths) and a window [minParam, maxParam] of path parameters in which
// its cars are controlled.
#ifndef WORLD_TRAFFICJUNCTION_H
#define WORLD_TRAFFICJUNCTION_H

#include "world/trafficlight.h"

enum { JUNCTIONKIND_SECOND_ENTRY = 4 };     // CJunctionLaneSet::kind: lane 1 is used too. Nothing asks for another kind.

// The lanes of a junction, from the track's data.
struct CJunctionLaneSet                 // 0x58 bytes
{
    int path[6];                        // +0x00 per lane: index into g_trafficPaths
    int minParam[4];                    // +0x18 per lane
    int maxParam[4];                    // +0x28 per lane
    int limit[6];                       // +0x38 per lane: a car between maxParam and this one is still in the junction
    int kind;                           // +0x50 JUNCTIONKIND_
    int count;                          // +0x54 number of lanes
};

// CTrafficJunction::m_state: who may drive.
enum EJunctionState
{
    JUNCTION_MAIN  = 0,                 // the main lanes (0 and 1); lanes 2 and 3 wait
    JUNCTION_LANE2 = 1,                 // a car from lane 2 crosses
    JUNCTION_LANE3 = 2                  // a car from lane 3 crosses
};

// The junction: which cars wait at it and since when.
class CTrafficJunction
{
public:
    CJunctionLaneSet *m_lanes;            // +0x00
    float          m_lane2WaitStart;                // +0x04 time lane 2 started waiting
    float          m_lane3WaitStart;                // +0x08 time lane 3 started waiting
    float          m_lastReleaseTime;                // +0x0C when the crossing car was let go
    unsigned char  m_queued[4];         // +0x10 per lane: car held at the line, 0xFF = none
    unsigned char  m_state;             // +0x14 EJunctionState
    unsigned char  m_lane2Car;                // +0x15 lane 2 candidate car
    unsigned char  m_lane3Car;                // +0x16 lane 3 candidate car
    unsigned char  m_crossingCar;                // +0x17 the car that crosses, 0xFF = none
    unsigned char  m_secondCrossingCar;                // +0x18 a car of lane 0 that turns off meanwhile, 0xFF = none
    unsigned char  m_lane2Waiting;                // +0x19 lane 2 waiting
    unsigned char  m_lane3Waiting;                // +0x1A lane 3 waiting
    unsigned char  m_crossing;                // +0x1B 1 while a car from lane 2 or 3 crosses; nothing reads it
    bool           m_hasSecondEntry;                // +0x1C

    void Update(bool crossingSide, float now);          // 0x0019B890 (this=EDI, crossingSide and now on the stack, ret 8)
    void StepLane(int lane);                            // 0x0019BF30 (this and lane on the stack, ret 8)
    void UpdateLane(int lane, bool side);               // 0x0019C3B0 (this on the stack, lane=EBX, side=ECX, ret 4)
    unsigned char NextCar(int lane, bool side);         // 0x0019C2D0 (this=EAX, ret 8)
    CTrafficCar *FirstCar(int lane);                    // 0x0019C250 (this=EAX, lane=ESI)
    bool LaneClear(int lane);                           // 0x0019C1F0 (this=EAX, lane=ECX)
};

bool JunctionAllClear(CTrafficJunction *j, int lane);   // 0x0019C4A0 (j=ECX, lane=EAX; lane 0 = lanes 0 and 1, -1 = none is asked for waiting cars); lane must stay last

#endif
