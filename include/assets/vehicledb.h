// The vehicle database built from pveh/vlist.bin (loaded by 0x15F10; class table 0x157300).
// Vehicles are named by 64-bit base-40 IDs (CgsID, see subsystems.md 5.7). Groups hold classes
// (TSPC, TRAF, HEVY, ... ), classes hold vehicles. Placeholder names; only the fields used by the
// lookups in assets_008/assets_009 are known.
#ifndef ASSETS_VEHICLEDB_H
#define ASSETS_VEHICLEDB_H

#include "core/inobject.h"
#include "core/defs.h"                // CgsID

struct CVehicleInfo
{
    char  pad00[8];
    CgsID id;                           // +0x08
};

struct CVehicle                         // 0x40 bytes
{
    char          pad00[0x34];
    CVehicleInfo *info;                 // +0x34
    char          pad38[0x40 - 0x38];
    void Func_1204C0(float t);          // 0x1204C0 (this=EAX, t=XMM0; src/vehicle/playercarrumble.cpp; the game-mode AI code reaches it through this view)
};

struct CVehicleClass                    // 0x18 bytes
{
    char      pad00[0x10];
    CVehicle *vehicles;                 // +0x10
    int       numVehicles;              // +0x14
};

struct CVehicleGroup                    // 8 bytes
{
    CVehicleClass *classes;             // +0x00
    int            numClasses;          // +0x04
};

struct CVehicleDb
{
    int            f00;
    CVehicleGroup *groups;              // +0x04
    int            numGroups;           // +0x08
};

enum
{
    kNumVehicleIds = 100,
};

#define g_vehicleDb IN_OBJECT(g_game, 0x2ae48, CVehicleDb **)  // 0x004D1FE8
extern const CgsID g_vehicleIds[kNumVehicleIds];    // 0x0039D870 (index = save/unlock slot)

// The id search: the index of id in g_vehicleIds, -1 = unknown. FindVehicle 0x157760 and
// FindVehicleClass 0x157850 expand it; everything else calls FindVehicleIndex.
inline int VehicleIdIndex(CgsID id)
{
    for (int i = 0; i < kNumVehicleIds; i++)
        if (g_vehicleIds[i] == id)
            return i;
    return -1;
}

// 0x00157720 (cdecl; src/assets/assets_008.cpp). A plain function, not VehicleIdIndex's out-of-line
// copy: its callers know which registers it leaves alone (f40a).
int FindVehicleIndex(CgsID id);

// 0x157940 (src/assets/assets_010.cpp, `inline` there): whether g_vehicleIds[entry] belongs
// to a region (entry=EAX, region on the stack, char result).
char IsInRegion(int entry, int region);

// The text id of a vehicle's name (index into g_vehicleIds; -1 = unknown). Written out inline
// by its users (0xCB257, 0x73AE0, online_001).
inline int VehicleNameText(int index)
{
    if (index >= 0)
        return index + 0x549;
    return 0x47B;
}

#endif
