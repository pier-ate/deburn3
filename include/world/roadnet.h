// The road network the traffic appears on. A node is a piece of road (0x118-byte records at 0x006137E4) and decides when
// traffic cars start on its lanes; each traffic path lists the nodes that lie along it.
#ifndef WORLD_ROADNET_H
#define WORLD_ROADNET_H

struct CLaneLimits;                     // world/trafficlight.h

// CNodeLinks::m_specialFlags. Either bit makes the node CRoadNode::m_alwaysFree.
enum ENodeSpecial
{
    NODESPECIAL_FREE    = 1,            // nothing but that
    NODESPECIAL_VEHICLE = 2             // the node starts one special vehicle; m_flags says which (ENodeVehicle)
};

// CNodeLinks::m_flags: the special vehicle of the node. The first and the last start vehicles of type 6 and 10, of which only the
// numbers are known (ETrafficType in traffic/trafficcar.h has no name for them either).
enum ENodeVehicle
{
    NODEVEHICLE_TYPE_6   = 1,
    NODEVEHICLE_L_TRAIN  = 2,
    NODEVEHICLE_TRAM     = 4,
    NODEVEHICLE_MONORAIL = 8,
    NODEVEHICLE_TYPE_10  = 0x10
};

// What CRoadNode::m_links points to.
struct CNodeLinks
{
    int           *path;                // +0x00 per link: index into g_trafficPaths, 0xFF = none
    int           *point;               // +0x04 per link: the point of that path at which the node lies
    int            numLinks;            // +0x08
    char           m_specialFlags;             // +0x0C flags: ENodeSpecial
    unsigned char  m_flags;             // +0x0D flags: ENodeVehicle; bit n selects CTrafficData::fixedKeys[n]
};


// One scheduled event of a node's per-link schedule (0x20 bytes; 0x1A5C70, 0x1A6A30).
struct CLinkEvent
{
    int           key[2];               // +0x00 the vehicle's id
    int           trailerIdLo;                 // +0x08 and that of its trailer
    int           trailerIdHi;                 // +0x0C
    float         distance;                // +0x10 distance along the path (StartWholeSchedule)
    float         time;                 // +0x14 fires once the clock reaches this
    unsigned char type;                 // +0x18 kind of vehicle (4 tows a trailer; also indexes CRoadNode::m_flows)
    unsigned char arg[3];               // +0x19 its colour, its trailer's colour, and the spawnFlags of CB3TrafficSystem::SpawnOnLink
    char          m_pad1C[4];
};

// What CRoadNode::m_schedules[link] points to.
struct CLinkSchedule
{
    CLinkEvent    *events;              // +0x00
    float          t;                   // +0x04 distance along the path at which StartScheduled starts them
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
    int             m_speeds[4];            // +0x00 per link: pointer to its speed, a float in mph
    float          *m_flows[4];         // +0x10 per link: vehicles per minute for each type (rates, not times: RandomTime divides a minute by them)
    CLaneLimits    *m_tables[4];        // +0x20 per link: the gaps that its cars keep
    int             m_schedules[4];            // +0x30 per link: CLinkSchedule *, the planned traffic, or 0
    CNodeLinks     *m_links;            // +0x40
    CLinkRing       m_ring[4];          // +0x44 per link: the kinds of vehicle that wait for a free place to start (two at most)
    unsigned char   m_pad94[0x9C - 0x94];   // +0x94 not padding: the four 2-byte buffers of m_ring
    int             m_nextTimes[4][7];         // +0x9C per link and kind: when the next one is due (floats)
    unsigned char   m_cursor[4];        // +0x10C per link: the set of gaps that the next car gets
    unsigned char   m_nextEvent[4];           // +0x110 per link: the next event of its schedule
    unsigned char   m_alwaysFree;         // +0x114 from CNodeLinks::m_specialFlags; not the same as g_trafficScripted. Such a node starts free
                                        // traffic even with timed sections, also at point 0 of a lane in the other player's
                                        // stretch, and its cars stay on their lane
    char            m_pad115[3];

    void Clear();                                                   // 0x1A5D70 (this=ESI)
    unsigned __int64 SpecialVehicleId();                                 // 0x1A5F40 (this=EAX)
    float RandomTime(int link, int kind, float add);                // 0x1A5DC0 (this=EDX, ret 0xC)
    int PickKind(int link, float rateSum);                          // 0x1A6590
    bool CanUse(int link, int side, int point);                     // 0x1A6610 (this=EDX, point=ECX, ret 8)
    CLaneLimits *NextTable(bool minus, int base, unsigned char offset, unsigned char *outCursor);  // 0x1A6860 (this=ESI)
    void FillLinks(int markers, int numMarkers);                              // 0x1A5FE0 (this on the stack, ret 0xC)
    // 0x1A6070 (this=EDI, link=EBX, pos=EAX, point=EDX, four stack arguments, ret 0x10): spawns the traffic of one link.
    // Must stay a member, not a free function, for its caller StepLaneSpan 0x1A3470.
    void FillLink(int link, int pos, int point, int side, int markers, int numMarkers, bool mode);
    void StartDueCars(int link, int side, unsigned short offset, float now);     // 0x1A5910 (this=EAX, ret 0x10)
    void UpdateLinks(bool scripted, int side, unsigned short offset, float now, bool timedSections);   // 0x1A5880 (this=ESI, scripted=AL, ret 0x10)
    // 0x1A6680: this=EDI, four stack arguments (ret 0x10); returns how many lanes aside (AL).
    int PickOffset(unsigned char *dir, int type, int link, float *flow);
    void RefreshTimes(float t, bool onlyDue);                       // 0x1A5790 (this=EDI, ret 8)
    bool Init(const CNodeLinks *links);                             // 0x1A5680 (this=EAX, links=EDX)
    void AssignLinkCars(int link);                                  // 0x1A68D0 (this=EDI, link=ESI)
    // 0x1A6A30: fire every remaining event of the link's schedule; this and link on the stack, ret 8.
    // Must stay a member, not a free function.
    void __stdcall StartWholeSchedule(int link);
};
typedef char CheckSize_CRoadNode[sizeof(CRoadNode) == 0x118 ? 1 : -1];
#include "core/inobject.h"
#define g_roadNodes IN_OBJECT(g_world, 0x4de4, CRoadNode (*)[])  // 0x006137E4

struct CTrafficPath;                    // world/trafficlight.h: `nodes`, `nodeLinks` and `numNodes` are the list of its road nodes

// The search for a path's road node.
class CRoadNetwork
{
public:
    // The node with the largest position <= pos (0x19E5B0) / smallest position > pos (0x19E640), 0 = none; outLink is which of
    // the node's links the path is, outPos the position. `this` is unused (ret 0x10).
    CRoadNode *FindLinkAtOrBefore(const CTrafficPath *path, int pos, int *outLink, int *outPos);
    CRoadNode *FindLinkAfter(const CTrafficPath *path, int pos, int *outLink, int *outPos);
};

#endif
