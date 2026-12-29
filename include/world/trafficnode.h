// What the traffic system uses to choose which vehicle appears where (the weights by kind of vehicle and by lane), and small
// functions on traffic cars (src/world/trafficcars.cpp, laneexit.cpp) and for drawing them (trafficdraw.cpp). The road nodes
// (0x006137E4) are world/roadnet.h's CRoadNode.
#ifndef WORLD_TRAFFICNODE_H
#define WORLD_TRAFFICNODE_H

#include "core/inobject.h"
#include "world/trafficsystem.h"
#include "world/roadnet.h"
#include "world/distancetable.h"
#include "core/matrix.h"
#include "traffic/trafficcar.h"

// 0x30 bytes: three rows of a CMatrix (left, up, at).
struct CMatrix3
{
    CVec4 row[3];
};

// The outlines of up to nine blocks of the track (0x1A4420), four edges each, with their ids and the count. The names with
// "Driver" and "StreamUnit" are guesses.
struct __declspec(align(16)) CDriverBatch
{
    char     m_pad000[0x7D0];
    CMatrix3 matrices[9];               // +0x7D0
    int      ids[12];                   // +0x980
    int      count;                     // +0x9B0
};


// 0x001A5C70: node on the stack (ret 4), link=EBX, t=XMM0.
void __stdcall StartScheduled(CRoadNode *node, int link, float t);

// 0x1A5E30 (kind=ECX): the spawn entry picked by weight for a vehicle kind (1-5, 11), 0 if none.
CSpawnEntry *PickSpawnEntry(int kind);

// What a lane entry points to.
struct CLaneInfo
{
    int path;                           // +0x00 index into g_trafficPaths
    int key;                            // +0x04 the point on it where the turn begins (UpdateLaneLink)
};

// A lane entry of the 0x00625BAC table (0x1A0B00).
struct CLaneEntry
{
    const int *percents;                // +0x00 18 percentages: [way out][vehicle type - 1] (three ways, six types; CarCheckLane)
    CLaneInfo *info;                    // +0x04
};
#define g_laneEntries IN_OBJECT(g_world, 0x171ac, CLaneEntry (*)[])  // 0x00625BAC

// The lane record of a traffic path (0x4C bytes, g_trafficPaths): the lane entries it uses.
struct CPathLanes
{
    char          m_pad00[0x36];
    unsigned char lane[0x13];           // +0x36
    unsigned char numLanes;             // +0x49
};

// 0x001A1000 (car=ECX, type=EDX, exits=EDI, side=EBX, entry on the stack, ret 4): a random pick over the percentages of a lane entry.
bool __stdcall CarCheckLane(CTrafficCar *car, int type, unsigned char *side, unsigned char *exits, const CLaneEntry *entry);
// 0x001A0B00 (this=ESI car, path=EAX, offset=EDX): set or clear the car's pending-link flag.
void UpdateLaneLink(CPathLanes *path, int offset, CTrafficCar *car);

// 0x001A4420: copy a lighting block's outline into a batch (cdecl, three stack arguments).
struct SStreamBlock;                    // world/worldstream.h
void AddStreamUnitToCache(SStreamBlock *block, int id, CDriverBatch *batch);

// 0x001A4490 (pos=ECX, batch=ESI): id of the first block of the batch that pos (x, z) lies in, else -1.
int FindStreamUnitAt(const float *pos, CDriverBatch *batch);

// The place of a traffic light's lamp (CTrafficData::glowPoints).
struct CGlowPoint
{
    CVec4 pos;                          // the middle one of its three lamps (amber)
    CVec4 facing;                       // the way it shines
};

// 0x001A0F50 (this=ECX, other=EDX): gap between two traffic cars along the road, at least 0; for the
// types 3 and 5 (truck, bus) and 4 (big rig) some metres are then taken off, so it can become negative.
float TrafficCarGap(const CTrafficCar *self, const CTrafficCar *other);

// 0x0019FEC0 (this=EAX): panicSpeedChange when outside +-0.1, else a clamped random value.
float TrafficCarJitter(const CTrafficCar *car);

// 0x001A0B70 (car=ESI, caller-pop): the change of speed that keeps the car's gaps to those on its lane and the lanes beside it.
float CalcFormationSpeedChange(CTrafficCar *car);

#endif
