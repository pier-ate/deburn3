// Traffic junction (world_008, 0x19B890-0x19C640). A junction owns up to four lanes. Each lane has
// a path (index into g_trafficPaths) and a window [minParam, maxParam] of path parameters in which
// its cars are controlled. Names are placeholders.
#ifndef WORLD_TRAFFICJUNCTION_H
#define WORLD_TRAFFICJUNCTION_H

#include "world/trafficlight.h"

struct CJunctionLaneSet
{
    int path[4];                        // +0x00 per lane: index into g_trafficPaths
    char m_pad10[0x18 - 0x10];
    int minParam[4];                    // +0x18 per lane
    int maxParam[4];                    // +0x28 per lane
};

class CTrafficJunction
{
public:
    CJunctionLaneSet *m_lanes;            // +0x00
    char           m_pad04[0x10 - 0x04];
    unsigned char  m_queued[4];         // +0x10 per lane: car held at the line, 0xFF = none
    unsigned char  m_state;             // +0x14
    unsigned char  m_15;                // +0x15 lane 2 candidate car
    unsigned char  m_16;                // +0x16 lane 3 candidate car
    unsigned char  m_17;                // +0x17
    unsigned char  m_18;                // +0x18
    char           m_pad19[0x1C - 0x19];
    bool           m_1C;                // +0x1C

    void UpdateLane(int lane, bool flag);               // 0x0019C3B0 (this on the stack, lane=EBX, flag=ECX, ret 4)
    unsigned char NextCar(int lane, bool flag);         // 0x0019C2D0 (this=EAX, ret 8)
    CTrafficCar *FirstCar(int lane);                    // 0x0019C250 (this=EAX, lane=ESI)
    bool LaneClear(int lane);                           // 0x0019C1F0 (this=EAX, lane=ECX)
};

bool JunctionAllClear(int lane, CTrafficJunction *j);   // 0x0019C4A0 (lane=EAX, j=ECX; lane -1 = every lane)

#endif
