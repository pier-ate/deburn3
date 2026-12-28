// The career data, Data/PrgData.bin, as it is right after loading: its pointers are still offsets from the load address.
// Turned into pointers once by CRelocSet::Relocate(base) (0x159710, called from 0x1617E on the object at
// g_game+0x2E204). Afterwards everything uses the same block through assets/vehicledb.h, which has the meaning of the fields.
// (Nothing to do with cameras.)
#ifndef CAMERA_RELOCDATA_H
#define CAMERA_RELOCDATA_H

// A challenge: a race, a crash event or a series of races (CChallengeInfo). `data` are its stages.
struct CRelocLeaf                       // 0x40 bytes
{
    char  pad00[0x34];
    char *data;                         // +0x34
    char  pad38[0x40 - 0x38];
};

// A group of challenges that open one after the other (CChallengeGroup).
struct CRelocItem                       // 0x18 bytes
{
    char        pad00[0x10];
    CRelocLeaf *leaves;                 // +0x10
    int         numLeaves;              // +0x14
};

// The groups of one kind of event (CChallengeSet).
struct CRelocGroup                      // 8 bytes
{
    CRelocItem *items;                  // +0x0
    int         numItems;               // +0x4

    void Relocate(char *base);          // 0x1596B0 (this=EBX, base=EDI)
};

// The head of the file (CB3ProgressionDataStruct). What `extra` points to is unknown.
struct CRelocSet
{
    int          pad00;
    CRelocGroup *groups;                // +0x4
    int          numGroups;             // +0x8
    char        *extra;                 // +0xC

    void Relocate(char *base);          // 0x159710 (this=ESI, base=EAX)
};

#endif
