// The database of the World Tour's events (Data/PrgData.bin, loaded by CB3Game::LoadStep 0x15F10). It has nothing to do with
// vehicles: "vehicle" in the names here means an event, a race, a series or a crash junction. (The cars are listed in
// assets/idlist.h and simulated by the other CVehicle, vehicle/vehiclesim.h.) Events are named by 64-bit IDs (CgsID) such as
// "1G0000USC3V1", which ends in the track. Group 1 holds the crash events.
#ifndef ASSETS_VEHICLEDB_H
#define ASSETS_VEHICLEDB_H

#include "core/inobject.h"
#include "core/defs.h"                // CgsID

// The first race of an event (CSeriesStage in track/series.h).
struct CVehicleInfo
{
    char  pad00[8];
    CgsID id;                           // +0x08 the event's id
};

// One event.
struct CVehicle                         // 0x40 bytes
{
    char          pad00[0x10];
    CgsID         m_carToWin;           // +0x10 0 = this event wins no car (probably the car's id; only tested against 0)
    char          pad18[0x30 - 0x18];
    int           kind;                 // +0x30 2 = a series for points (the same record as series.h's CSeriesInfo)
    CVehicleInfo *info;                 // +0x34
    char          pad38[0x40 - 0x38];
    void SetForwardSpeed(float t);          // 0x1204C0 (this=EAX, t=XMM0; src/vehicle/playercarrumble.cpp; the game-mode AI code reaches it through this view)
};                                      // (this one function belongs to a car)

// A list of events within a group.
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
    kNumCrashEventIds = 100,
};

#define g_vehicleDb IN_OBJECT(g_game, 0x2ae48, CVehicleDb **)  // 0x004D1FE8
extern const CgsID g_crashEventIds[kNumCrashEventIds];    // 0x0039D870 (index = save/unlock slot)

// The id search: the index of id in g_crashEventIds, -1 = unknown. FindVehicle 0x157760 and
// FindVehicleClass 0x157850 expand it; everything else calls FindCrashEventIndex.
inline int CrashEventIndexOf(CgsID id)
{
    for (int i = 0; i < kNumCrashEventIds; i++)
        if (g_crashEventIds[i] == id)
            return i;
    return -1;
}

// 0x00157720 (cdecl; src/assets/vehiclelist.cpp). Must stay a plain function next to CrashEventIndexOf, which
// does the same: its callers rely on the registers it leaves alone.
int FindCrashEventIndex(CgsID id);

// 0x157940 (src/assets/vehiclelist.cpp, `inline` there): whether g_crashEventIds[entry] belongs
// to a region (entry=EAX, region on the stack, char result).
char IsInRegion(int entry, int region);

// The text id of a crash event's name (index into g_crashEventIds; -1 = unknown). Written out inline
// by its users (0xCB257, 0x73AE0, online/crashrankings).
inline int VehicleNameText(int index)
{
    if (index >= 0)
        return index + 0x549;
    return 0x47B;
}

#endif
