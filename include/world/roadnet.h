// The road network the traffic appears on. A node is a piece of road (0x118-byte records at 0x006137E4) and decides when
// traffic cars start on its lanes; junctions list the nodes (and the point on each node's spline) that meet there.
#ifndef WORLD_ROADNET_H
#define WORLD_ROADNET_H

struct CLaneLimits;                     // world/trafficlight.h

// What CRoadNode::m_links points to.
struct CNodeLinks
{
    int           *path;                // +0x00 per link: index into g_trafficPaths, 0xFF = none
    int           *point;               // +0x04 per point: its position along the road (world/trafficcars)
    int            numLinks;            // +0x08
    char           m_pad0C;
    unsigned char  m_flags;             // +0x0D bit n selects pair n of g_trafficSystem.m_data
};


// One scheduled event of a node's per-link schedule (0x20 bytes; 0x1A5C70, 0x1A6A30).
struct CLinkEvent
{
    int           key[2];               // +0x00
    int           trailerIdLo;                 // +0x08
    int           trailerIdHi;                 // +0x0C
    float         param;                // +0x10 path parameter
    float         time;                 // +0x14 fires once the clock reaches this
    unsigned char type;                 // +0x18 (4 = special; also indexes CRoadNode::m_flows)
    unsigned char arg[3];               // +0x19
    char          m_pad1C[4];
};

// What CRoadNode::m_schedules[link] points to.
struct CLinkSchedule
{
    CLinkEvent    *events;              // +0x00
    float          t;                   // +0x04
    unsigned char  numReady;            // +0x08 events the per-frame step may fire
    unsigned char  numAll;              // +0x09 events in total
};

// A byte ring buffer (used by 0x1A5910): capacity bytes at data, count live, head = next to pop, tail = next to push.
struct CLinkRing
{
    unsigned char *data;                // +0x00
    int            count;               // +0x04
    int            capacity;            // +0x08
    int            head;                // +0x0C
    int            tail;                // +0x10
};

// A piece of road with up to four lanes ("links") on which traffic is started.
struct CRoadNode                        // 0x118 bytes
{
    int             m_speeds[4];            // +0x00
    float          *m_flows[4];         // +0x10 per link: vehicles per minute for each type (rates, not times: RandomTime divides a minute by them)
    CLaneLimits    *m_tables[4];        // +0x20 per link: the gaps that its cars keep
    int             m_schedules[4];            // +0x30
    CNodeLinks     *m_links;            // +0x40
    CLinkRing       m_ring[4];          // +0x44 per link: due-slot ring
    unsigned char   m_pad94[0x9C - 0x94];   // +0x94 the four 2-byte ring buffers
    int             m_nextTimes[4][7];         // +0x9C
    unsigned char   m_cursor[4];        // +0x10C
    unsigned char   m_nextEvent[4];           // +0x110
    unsigned char   m_scripted;         // +0x114
    char            m_pad115[3];

    void Clear();                                                   // 0x1A5D70 (this=ESI)
    unsigned __int64 GetTypeInfo();                                 // 0x1A5F40 (this=EAX)
    float RandomTime(int group, int slot, float add);               // 0x1A5DC0 (this=EDX, ret 0xC)
    int PickSlot(int group, float scale);                           // 0x1A6590
    bool CanUse(int link, int side, int point);                     // 0x1A6610 (this=EDX, point=ECX, ret 8)
    CLaneLimits *NextTable(bool minus, int base, unsigned char offset, unsigned char *outCursor);  // 0x1A6860 (this=ESI)
    void StepLinks(int a, int b);                                   // 0x1A5FE0 (this on the stack, ret 0xC)
    // 0x1A6070 (this=EDI, link=EBX, pos=EAX, point=EDX, four stack arguments, ret 0x10): spawns the traffic of one link.
    // Must stay a member, not a free function, for its caller StepLaneSpan 0x1A3470.
    void RunLink(int link, int pos, int point, int side, int racers, int count, bool mode);
    void StepLink(int link, int a, unsigned short b, float c);               // 0x1A5910 (this=EAX, ret 0x10)
    void UpdateLinks(bool all, int a, unsigned short b, float c, bool flag);   // 0x1A5880 (this=ESI, all=AL, ret 0x10)
    // 0x1A6680: this=EDI, four stack arguments (ret 0x10); returns the offset (AL).
    int PickOffset(unsigned char *dir, int v, int point, float *pos);
    void RefreshTimes(float t, bool onlyDue);                       // 0x1A5790 (this=EDI, ret 8)
    bool Init(const CNodeLinks *links);                             // 0x1A5680 (this=EAX, links=EDX)
    void AssignLinkCars(int link);                                  // 0x1A68D0 (this=EDI, link=ESI)
    // 0x1A6A30: fire every remaining event of the link's schedule; this and link on the stack, ret 8.
    // Must stay a member, not a free function.
    void __stdcall FlushLink(int link);
};
typedef char CheckSize_CRoadNode[sizeof(CRoadNode) == 0x118 ? 1 : -1];
#include "core/inobject.h"
#define g_roadNodes IN_OBJECT(g_world, 0x4de4, CRoadNode (*)[])  // 0x006137E4

enum { kMaxJunctionLinks = 24 };
enum { LINK_NODE, LINK_POINT };

// The road pieces that meet at one junction.
struct CJunction
{
    char          m_pad00[6];
    unsigned char links[2][kMaxJunctionLinks];      // +0x06 [LINK_NODE][i], +0x1E [LINK_POINT][i]
    char          m_pad36[0x48 - 0x36];
    unsigned char numLinks;                         // +0x48
};

// The search for a road piece at a junction.
class CRoadNetwork
{
public:
    // The link with the largest position <= pos (0x19E5B0) / smallest position > pos (0x19E640).
    // `this` is unused (ret 0x10).
    CRoadNode *FindLinkAtOrBefore(const CJunction *junction, int pos, int *outPoint, int *outPos);
    CRoadNode *FindLinkAfter(const CJunction *junction, int pos, int *outPoint, int *outPos);
};

#endif
