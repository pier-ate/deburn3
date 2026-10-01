// Per-track data block (provisional), loaded by 0x18B250 (pointer at loader+0x574) and fixed up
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
    char         pad08[0x14 - 0x08];
    CTrackEntry *entries;               // +0x14 (relative to the block, like the next three)
    char        *table18;               // +0x18
    char        *table1C;               // +0x1C
    char        *table20;               // +0x20

    void Relocate();
};

#endif
