// A block of a track's data, loaded by 0x18B250 (pointer at loader+0x574) and fixed up
// by CTrackData::Relocate (0x158DE0, this in ECX). After relocation the loader copies the four
// table pointers to globals 0x73A164-0x73A174.
#ifndef CAMERA_TRACKDATA_H
#define CAMERA_TRACKDATA_H

struct CTrackEntry                      // 16 bytes; three pointers relative to the entry
{
    char *a;                            // +0x0
    char *b;                            // +0x4
    char *c;                            // +0x8
    int   pad0C;
};

struct CTrackData
{
    int          pad00;
    int          numEntries;            // +0x04
    int          numSplits;             // +0x08 (CRaceState::numSplits)
    int          numLaneSteps;          // +0x0C entries of table1C (SLaneStepEntry, src/ai/aiplanner.cpp)
    int          numSpeedEntries;                  // +0x10 the AI's speed entries behind the header (CAIProfileRoad, src/ai/b3aidriver.cpp)
    CTrackEntry *entries;               // +0x14 (relative to the block, like the next three)
    char        *table18;               // +0x18
    char        *table1C;               // +0x1C
    char        *table20;               // +0x20 the points of the road (CVec4)

    void Relocate();
};

#endif
