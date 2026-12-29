// The road as the AI and the race positions use it: a block of the event's data. CB3GameData::Prepare (0x18B250) loads it, has
// CTrackData::Relocate (0x158DE0) turn its offsets into pointers and copies those to the world object, where g_trackDataTables
// (0x73A164, world/eventdata.h) and SEntityLayout's members from m_trackData on name them.
#ifndef CAMERA_TRACKDATA_H
#define CAMERA_TRACKDATA_H

// A road segment as loaded: CRoadTrack in ai/airoad.h. Its points, their distances and its nodes.
struct CTrackEntry                      // 16 bytes; three pointers, in the file relative to the entry
{
    char *points;                            // +0x0
    char *distances;                            // +0x4
    char *nodes;                            // +0x8
    int   pad0C;
};

// A checkpoint of the AI drivers, which keep to a time from each one to the next (CB3AIDriver::GenerateProfile).
struct CTrackCheckpoint                 // 16 bytes
{
    float          distance;            // +0x0 from the checkpoint before, metres; 0 = no wanted speed
    float          timeA;               // +0x4 two times for that way, seconds: a driver's record says for each part of the race
    float          timeB;               // +0x8 how far to go from timeB to timeA
    unsigned short slice;               // +0xC where it is: CRaceProgress::slice (0x1711B0)
    char           pad0E[2];
};

// The head of the block. There is one, of the event that is loaded, held by CB3GameData.
struct CTrackData
{
    int          pad00;
    int          numEntries;            // +0x04
    int          numSplits;             // +0x08 (CRaceState::numSplits)
    int          numCorners;          // +0x0C entries of corners (SCornerEntry, src/ai/aiplanner.cpp)
    unsigned     numCheckpoints;        // +0x10 entries of checkpoints
    CTrackEntry *entries;               // +0x14 the road segments (in the file relative to the block, like the next three)
    char        *splits;               // +0x18 the splits (CSplit, game/racers.h)
    char        *corners;               // +0x1C
    char        *roadPoints;               // +0x20 the points of the road (CVec4)
    CTrackCheckpoint checkpoints[1];    // +0x24 as many as numCheckpoints says

    void Relocate();
};

#endif
