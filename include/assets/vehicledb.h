// The vehicle database built from pveh/vlist.bin (loaded by 0x15F10; class table 0x157300).
// Vehicles are named by 64-bit base-40 IDs (CgsID, see subsystems.md 5.7). Groups hold classes
// (TSPC, TRAF, HEVY, ... ), classes hold vehicles. Placeholder names; only the fields used by the
// lookups in assets_008/assets_009 are known.
#ifndef ASSETS_VEHICLEDB_H
#define ASSETS_VEHICLEDB_H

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

extern CVehicleDb *g_vehicleDb;                     // 0x004D1FE8
extern const CgsID g_vehicleIds[kNumVehicleIds];    // 0x0039D870 (index = save/unlock slot)

int FindVehicleIndex(CgsID id);         // 0x00157720 (cdecl)

#endif
