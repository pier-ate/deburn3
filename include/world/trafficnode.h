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


// 0x001A6070 (not decompiled, 0x51D bytes): link=EBX, pos=EAX, point=EDX, node=EDI, four stack arguments (ret 0x10).
void __stdcall RunLink(int link, CRoadNode *node, int pos, int point, int s0, int s1, int s2, int s3);

// 0x001A5C70 (not decompiled): node on the stack (ret 4), link=EBX, t=XMM0.
void __stdcall AdvanceLink(CRoadNode *node, int link, float t);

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
void AddDriverToBatch(CTrafficDriver *driver, int id, CDriverBatch *batch);

#endif
