// How far along a lane each of its points lies, to turn a place on the lane (a point number with a fraction, the "parameter")
// into metres and back. Used by the traffic.
//
// A table holds `count` 8-byte entries; entry k is the distance covered at parameter k + 1 (the
// distance at parameter 0 is 0). Owners hold a pointer to the table as their first member: the
// traffic paths, 0x4C bytes each, at 0x0060EC2C (inside the world object at 0x0060EA00).
#ifndef WORLD_DISTANCETABLE_H
#define WORLD_DISTANCETABLE_H

// The table's entry for one point of the lane, in metres from its start.
struct CDistanceEntry
{
    float distance;                     // +0 cumulative distance at parameter (index + 1)
    float width;                         // +4 probably the lane's width there (a car dodges by at most 28% of it, CTrafficCar::Advance)
};

struct CVec4;

// Per point of a traffic path: the two lane-edge vertices (indices into the path's points) that
// bound the lane there (read by the traffic axles).
struct CPathEdge
{
    unsigned short left;
    unsigned short right;
};

// The ways off a lane at one of its points (index into CLanePoint's arrays).
enum ELaneLink
{
    LANELINK_TURN_LEFT  = 0,            // a turn into another path
    LANELINK_TURN_RIGHT = 1,
    LANELINK_LANE_LEFT  = 2,            // the lane beside this one
    LANELINK_LANE_RIGHT = 3
};

// Per point of a traffic path: for each ELaneLink the path that it leads to and the point of that path where it arrives.
struct CLanePoint
{
    unsigned short offset[4];           // +0x00 the point
    char           m_pad08[4];
    unsigned char  link[4];             // +0x0C index into g_trafficPaths, 0xFF = none
    char           m_pad10[2];
};
typedef char CheckSize_CLanePoint[sizeof(CLanePoint) == 0x12 ? 1 : -1];

// The table of one lane.
struct CDistanceTable
{
    CPathEdge      *edges;              // +0x00 one per point
    CDistanceEntry *entries;            // +0x04
    CLanePoint     *lanePoints;         // +0x08 one per point
    CVec4          *points;             // +0x0C lane-edge vertices
    int             count;              // +0x10
};

// The owner of a table: the conversions between parameter and distance.
struct CDistancePath
{
    CDistanceTable *m_table;            // +0x00

    // Distance at parameter t (linear between entries, clamped to the last one).
    float DistanceAt(float t) const
    {
        int count = m_table->count;
        const CDistanceEntry *entries = m_table->entries;
        int i = (int)t;
        if (i > count)
            i = count;
        int prev = i - 1;
        float d = (prev >= 0) ? entries[prev].distance : 0.0f;
        if (i < count)
            d = (entries[i].distance - d) * (t - (float)i) + d;
        return d;
    }

    float ParamAt(float distance) const;                    // 0x0019E160 (this EAX, XMM0)
    float DistanceBetween(float a, float b) const;          // 0x0019E210 (this EAX, a XMM2, b stack)
};

#endif
