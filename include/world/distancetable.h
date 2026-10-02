// Cumulative-distance tables used by world streaming / traffic (wave 1, world_011/world_012).
//
// A table holds `count` 8-byte entries; entry k is the distance covered at parameter k + 1 (the
// distance at parameter 0 is 0). Owners hold a pointer to the table as their first member; the
// traffic callers (0x1A5CEE, 0x1A62AE, 0x1A6AD6) pass records from the 0x4C-byte array at
// 0x0060EC2C (inside the world object at 0x0060EA00). Names are placeholders.
#ifndef WORLD_DISTANCETABLE_H
#define WORLD_DISTANCETABLE_H

struct CDistanceEntry
{
    float distance;                     // +0 cumulative distance at parameter (index + 1)
    float m_04;                         // +4 unknown
};

struct CVec4;

// Per point of a traffic path: the two lane-edge vertices (indices into the path's points) that
// bound the lane there (read by the traffic axles, world_009).
struct CPathEdge
{
    unsigned short left;
    unsigned short right;
};

struct CDistanceTable
{
    CPathEdge      *edges;              // +0x00 one per point (world_009)
    CDistanceEntry *entries;            // +0x04
    int             m_08;
    CVec4          *points;             // +0x0C lane-edge vertices (world_009)
    int             count;              // +0x10
};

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
