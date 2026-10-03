// Traffic road node (r1_world; world/trafficmodels, 0x19EBA0-0x1A6B40). The 0x118-byte records at
// 0x006137E4 (world/roadnet.h's CRoadNode is a second, partial view of them). A node owns up to
// four lane groups: per group a float table, a distance table and a cursor. Names are placeholders.
#ifndef WORLD_TRAFFICNODE_H
#define WORLD_TRAFFICNODE_H

#include "world/trafficnet.h"
#include "world/distancetable.h"
#include "core/matrix.h"
#include "traffic/trafficcar.h"

// What CTrafficNode::m_links points to.
struct CNodeLinks
{
    int           *path;                // +0x00 per link: index into g_trafficPaths, 0xFF = none
    int           *point;               // +0x04 per link: point on that path
    int            numLinks;            // +0x08
    char           m_pad0C;
    unsigned char  m_flags;             // +0x0D bit n selects pair n of g_trafficWorld.m_data
};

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

struct CTrafficNode
{
    int             m_00[4];            // +0x00
    float          *m_times[4];         // +0x10 per lane group: 11 floats
    CDistanceTable *m_tables[4];        // +0x20 per lane group
    int             m_30[4];            // +0x30
    CNodeLinks     *m_links;            // +0x40
    char            m_pad44[0x9C - 0x44];
    int             m_9c[4][7];         // +0x9C
    unsigned char   m_cursor[4];        // +0x10C
    unsigned char   m_110[4];           // +0x110
    unsigned char   m_scripted;         // +0x114
    char            m_pad115[3];

    void Clear();                                                   // 0x1A5D70 (this=ESI)
    unsigned __int64 GetTypeInfo();                                 // 0x1A5F40 (this=EAX)
    float RandomTime(int group, int slot, float add);               // 0x1A5DC0 (this=EDX, ret 0xC)
    int PickSlot(int group, float scale);                           // 0x1A6590
    bool CanUse(int link, int side, int point);                     // 0x1A6610 (this=EDX, point=ECX, ret 8)
    CDistanceTable *NextTable(int base, unsigned char offset, bool minus, unsigned char *outCursor);  // 0x1A6860 (this=ESI)
    void StepLinks(int a, int b);                                   // 0x1A5FE0 (this on the stack, ret 0xC)
    void StepLink(int link, int a, int b, float c);                 // 0x1A5910 (not decompiled; this=EAX, ret 0x10)
    void UpdateLinks(bool all, int a, int b, float c, bool flag);   // 0x1A5880 (this=ESI, all=AL, ret 0x10)
};

// 0x001A6070 (not decompiled, 0x51D bytes): link=EBX, pos=EAX, point=EDX, node=EDI, four stack arguments (ret 0x10).
void __stdcall RunLink(int link, CTrafficNode *node, int pos, int point, int s0, int s1, int s2, int s3);

// 0x001A5C70 (not decompiled): node on the stack (ret 4), link=EBX, t=XMM0.
void __stdcall AdvanceLink(CTrafficNode *node, int link, float t);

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
