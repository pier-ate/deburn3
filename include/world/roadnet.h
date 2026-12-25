// Road / traffic network (wave 1, world_013). Nodes are 0x118-byte records at 0x006137E4;
// junctions list the nodes (and the point on each node's spline) that meet there. Names are
// placeholders.
#ifndef WORLD_ROADNET_H
#define WORLD_ROADNET_H

struct CDistanceTable;

// What CRoadNode::m_links points to.
struct CNodeLinks
{
    int           *path;                // +0x00 per link: index into g_trafficPaths, 0xFF = none
    int           *point;               // +0x04 per point: its position along the road (world_013)
    int            numLinks;            // +0x08
    char           m_pad0C;
    unsigned char  m_flags;             // +0x0D bit n selects pair n of g_trafficSystem.m_data
};


// ---- added by p136_world ----
// One scheduled event of a node's per-link schedule (0x20 bytes; 0x1A5C70, 0x1A6A30).
struct CLinkEvent
{
    int           key[2];               // +0x00
    int           m_08;                 // +0x08
    int           m_0C;                 // +0x0C
    float         param;                // +0x10 path parameter
    float         time;                 // +0x14 fires once the clock reaches this
    unsigned char type;                 // +0x18 (4 = special; also indexes CRoadNode::m_times)
    unsigned char arg[3];               // +0x19
    char          m_pad1C[4];
};

// What CRoadNode::m_30[link] points to.
struct CLinkSchedule
{
    CLinkEvent    *events;              // +0x00
    float          t;                   // +0x04
    unsigned char  numReady;            // +0x08 events the per-frame step may fire
    unsigned char  numAll;              // +0x09 events in total
};

// A byte ring buffer (p246_world, 0x1A5910): capacity bytes at data, count live, head = next to pop, tail = next to push.
struct CLinkRing
{
    unsigned char *data;                // +0x00
    int            count;               // +0x04
    int            capacity;            // +0x08
    int            head;                // +0x0C
    int            tail;                // +0x10
};

struct CRoadNode                        // 0x118 bytes (the traffic node; was also world/trafficnode.h CTrafficNode)
{
    int             m_00[4];            // +0x00
    float          *m_times[4];         // +0x10 per lane group: 11 floats
    CDistanceTable *m_tables[4];        // +0x20 per lane group
    int             m_30[4];            // +0x30
    CNodeLinks     *m_links;            // +0x40
    CLinkRing       m_ring[4];          // +0x44 per link: due-slot ring (p246_world)
    unsigned char   m_pad94[0x9C - 0x94];   // +0x94 the four 2-byte ring buffers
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
    CDistanceTable *NextTable(bool minus, int base, unsigned char offset, unsigned char *outCursor);  // 0x1A6860 (this=ESI)
    void StepLinks(int a, int b);                                   // 0x1A5FE0 (this on the stack, ret 0xC)
    // 0x1A6070 (this=EDI, link=EBX, pos=EAX, point=EDX, four stack arguments, ret 0x10): spawns the traffic of one link. A member (m63x):
    // with a free (link, node, ..) function its caller StepLaneSpan 0x1A3470 had EBX and EDI exchanged (52).
    void RunLink(int link, int pos, int point, int side, int racers, int count, bool mode);
    void StepLink(int link, int a, unsigned short b, float c);               // 0x1A5910 (not decompiled; this=EAX, ret 0x10)
    void UpdateLinks(bool all, int a, unsigned short b, float c, bool flag);   // 0x1A5880 (this=ESI, all=AL, ret 0x10)
    // 0x1A6680 (p136_world; not decompiled): this=EDI, four stack arguments (ret 0x10); returns the offset (AL).
    int PickOffset(unsigned char *dir, int v, int point, float *pos);
    void RefreshTimes(float t, bool onlyDue);                       // 0x1A5790 (p136_world; this=EDI, ret 8)
    bool Init(const CNodeLinks *links);                             // 0x1A5680 (this=EAX, links=EDX)
    void AssignLinkCars(int link);                                  // 0x1A68D0 (this=EDI, link=ESI)
    // 0x1A6A30 (p136_world): fire every remaining event of the link's schedule; this and link on the stack, ret 8.
    // A member (esc565): as a free (node, link) function the m_110 store's SIB came out [node+link].
    void __stdcall FlushLink(int link);
};
typedef char CheckSize_CRoadNode[sizeof(CRoadNode) == 0x118 ? 1 : -1];
#include "core/inobject.h"
#define g_roadNodes IN_OBJECT(g_world, 0x4de4, CRoadNode (*)[])  // 0x006137E4

enum { kMaxJunctionLinks = 24 };
enum { LINK_NODE, LINK_POINT };

struct CJunction
{
    char          m_pad00[6];
    unsigned char links[2][kMaxJunctionLinks];      // +0x06 [LINK_NODE][i], +0x1E [LINK_POINT][i]
    char          m_pad36[0x48 - 0x36];
    unsigned char numLinks;                         // +0x48
};

class CRoadNetwork
{
public:
    // The link with the largest position <= pos (0x19E5B0) / smallest position > pos (0x19E640).
    // `this` is unused: LTCG drops it and keeps the callee pop (ret 0x10).
    CRoadNode *FindLinkAtOrBefore(const CJunction *junction, int pos, int *outPoint, int *outPos);
    CRoadNode *FindLinkAfter(const CJunction *junction, int pos, int *outPoint, int *outPos);
};

#endif
