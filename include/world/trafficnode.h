// Traffic road node helpers (r1_world; world/trafficmodels, 0x19EBA0-0x1A6B40). The node itself is
// world/roadnet.h's CRoadNode (this header's CRoadNode was a second view of the same 0x118-byte
// records at 0x006137E4; merged in esc4). Names are placeholders.
#ifndef WORLD_TRAFFICNODE_H
#define WORLD_TRAFFICNODE_H

#include "world/trafficnet.h"
#include "world/roadnet.h"
#include "world/distancetable.h"
#include "core/matrix.h"
#include "traffic/trafficcar.h"

// A weight table: eight percentage weights at +8 (spawn mix).
struct CSpawnWeights
{
    int           m_00;
    int           m_04;
    unsigned char weight[8];            // +0x08

    unsigned char Pick();               // 0x1A5F90 (this=ESI)
};

// 0x30 bytes: three rows of a CMatrix (right, up, at).
struct CMatrix3
{
    CVec4 row[3];
};

// A batch of driver orientations (r1_world; 0x1A4420): up to nine matrices, their ids and the count.
struct __declspec(align(16)) CDriverBatch
{
    char     m_pad000[0x7D0];
    CMatrix3 matrices[9];               // +0x7D0
    int      ids[12];                   // +0x980
    int      count;                     // +0x9B0
};


// 0x001A6070 (src/world/trafficmodels.cpp, 0x51D bytes): link=EBX, pos=EAX, point=EDX, node=EDI, four stack
// arguments (side, racers, count, mode; ret 0x10). mode is read as a byte ([ebp+0x14]).
void __stdcall RunLink(int link, CRoadNode *node, int pos, int point, int side, int racers, int count, bool mode);

// 0x001A5C70 (not decompiled): node on the stack (ret 4), link=EBX, t=XMM0.
void __stdcall AdvanceLink(CRoadNode *node, int link, float t);

// ---- added by p136_world ----
// One spawn entry (0x18 bytes) of the level's traffic description; the first table's entries also carry the lane keys.
struct CSpawnEntry
{
    int keyA;                           // +0x00
    int keyB;                           // +0x04
    int m_08;
    int m_0C;
    int weight;                         // +0x10
    int m_14;
};
struct CSpawnTable
{
    CSpawnEntry *entries;               // +0x00
    int          count;                 // +0x04
    int          modulus;               // +0x08
};
// The level's traffic description (what CB3TrafficSystem::m_data points to), as 0x1A2770 and 0x1A5E30 read it.
struct CTrafficDataEx
{
    int           fixedKeys[5][2];      // +0x00
    char          m_pad28[0x54 - 0x28];
    CSpawnTable   tables[6];            // +0x54 kinds 1, 2, 5, 3, 4, 11
    char          m_pad9C[0xB5 - 0x9C];
    unsigned char fixedMask;            // +0xB5 which of fixedKeys are in use
    unsigned char numFixed;             // +0xB6
};
// 0x1A5E30 (kind=ECX): the spawn entry picked by weight for a vehicle kind (1-5, 11), 0 if none.
CSpawnEntry *PickSpawnEntry(int kind);

// 0x1A6A30 (p136_world): fire every remaining event of the node's link schedule (both stack, ret 8).
void __stdcall FlushLink(CRoadNode *node, int link);

// A lane entry of the 0x00625BAC table (0x1A0B00).
struct CLaneInfo
{
    int m_00;
    int key;                            // +0x04
};

struct CLaneEntry
{
    int        m_00;
    CLaneInfo *info;                    // +0x04
};
extern CLaneEntry g_laneEntries[];      // 0x00625BAC

// The lane record of a traffic path (0x4C bytes, g_trafficPaths): the lane entries it uses.
struct CPathLanes
{
    char          m_pad00[0x36];
    unsigned char lane[0x13];           // +0x36
    unsigned char numLanes;             // +0x49
};

// 0x001A1000 (not decompiled): this=ECX, v=EDX, p48=EDI, p4c=EBX, entry on the stack (ret 4).
bool __stdcall CarCheckLane(CTrafficCar *car, int v, unsigned char *p4c, unsigned char *p48, const CLaneEntry *entry);
// 0x001A0B00 (this=ESI car, path=EAX, offset=EDX): set or clear the car's pending-link flag.
void UpdateLaneLink(CPathLanes *path, int offset, CTrafficCar *car);

// 0x001A4420: copy a driver's orientation into a batch (cdecl, three stack arguments).
void AddDriverToBatch(CB3TrafficVehicle *driver, int id, CDriverBatch *batch);

// ---- added by p84_world ----
// 0x001A4490 (pos=ECX, batch=ESI): id of the first matrix of the batch whose four plane tests pass for
// pos (x, z), else -1.
int FindDriverInBatch(const float *pos, CDriverBatch *batch);

// 0x001A55D0 (this=ECX, i=EAX, three stack arguments, ret 0xC): queues a glow streak for the i-th light
// point of a driver model (point + up vector, 0x20 bytes each at +0xAC of the model data).
struct CGlowPoint
{
    CVec4 pos;
    CVec4 up;
};
struct CGlowModel
{
    char        m_pad00[0xAC];
    CGlowPoint *points;                 // +0xAC
};
struct CGlowModelRef
{
    CGlowModel *model;
    void Streak(int i, const CVec4 *origin, const CVec4 *vel, const struct CTrafficRacer *racer);
};

// 0x001A0F50 (this=ECX, other=EDX): gap between two traffic cars along the road, never negative,
// shortened for the car types 3, 4 and 5.
float TrafficCarGap(const CTrafficCar *self, const CTrafficCar *other);

// 0x0019FEC0 (this=EAX): m_1C when outside +-0.1, else a clamped random value.
float TrafficCarJitter(const CTrafficCar *car);

// ---- added by p246_world ----
// 0x001A0B70 (car=ESI, caller-pop): the car's steering offset toward the closest slower car on its lane / neighbouring lanes.
float TrafficCarLaneOffset(CTrafficCar *car);

#endif
