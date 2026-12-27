// A loaded data block of groups, items and leaves whose pointers are stored as offsets from the load address.
// Relocated once by CRelocSet::Relocate(base) (0x159710, called from 0x1617E on the object at
// g_game+0x2E204). What the levels mean is unknown.
#ifndef CAMERA_RELOCDATA_H
#define CAMERA_RELOCDATA_H

struct CRelocLeaf                       // 0x40 bytes
{
    char  pad00[0x34];
    char *data;                         // +0x34
    char  pad38[0x40 - 0x38];
};

struct CRelocItem                       // 0x18 bytes
{
    char        pad00[0x10];
    CRelocLeaf *leaves;                 // +0x10
    int         numLeaves;              // +0x14
};

struct CRelocGroup                      // 8 bytes
{
    CRelocItem *items;                  // +0x0
    int         numItems;               // +0x4

    void Relocate(char *base);          // 0x1596B0 (this=EBX, base=EDI)
};

struct CRelocSet
{
    int          pad00;
    CRelocGroup *groups;                // +0x4
    int          numGroups;             // +0x8
    char        *extra;                 // +0xC

    void Relocate(char *base);          // 0x159710 (this=ESI, base=EAX)
};

#endif
