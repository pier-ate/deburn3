// Vehicle database checks and lookups (config/tu_split.csv tu 426, 0x157680-0x157850).
#include "assets/vehicledb.h"

// FUNCTION: 0x00157680
// Start-up consistency check of the player-vehicle group (group 1). The results only fed
// asserts, which are compiled out of the retail build; the loops remain.
void CheckVehicleDb()
{
    CVehicleGroup *groups = g_vehicleDb->groups;
    for (int i = 0; i < kNumVehicleIds; i++) {
        int n = i;
        for (int c = 0; c < groups[1].numClasses; c++) {
            if (n < groups[1].classes[c].numVehicles)
                break;
            n -= groups[1].classes[c].numVehicles;
        }
    }
    CVehicleGroup *g1 = &groups[1];
    for (int c = 0; c < g1->numClasses; c++) {
        CVehicleClass *cls = &g1->classes[c];
        for (int v = 0; v < cls->numVehicles; v++) {
            CgsID id = cls->vehicles[v].info->id;
            for (const CgsID *p = g_vehicleIds; (int)p < (int)(g_vehicleIds + kNumVehicleIds); p++)
                if (*p == id)
                    break;
        }
    }
}

// The id search. FindVehicle below and FindVehicleClass (assets_009.cpp, which carries the same
// definition until it moves to assets/vehicledb.h) expand it; everything else calls FindVehicleIndex.
inline int VehicleIdIndex(CgsID id)
{
    for (int i = 0; i < kNumVehicleIds; i++)
        if (g_vehicleIds[i] == id)
            return i;
    return -1;
}

// FUNCTION: 0x00157720
// A plain function in the game, not the out-of-line copy of an inline: its callers know which
// registers it leaves alone (0xE1CA0 keeps XMM0 across the call; f40a). The two lookups that
// expand the search use VehicleIdIndex. The loop is written out here: `return VehicleIdIndex(id)`
// is expanded only in a small harness program, the whole-program link calls it (inliner budget).
int FindVehicleIndex(CgsID id)
{
    for (int i = 0; i < kNumVehicleIds; i++)
        if (g_vehicleIds[i] == id)
            return i;
    return -1;
}

// FUNCTION: 0x00157760
CVehicle *FindVehicle(int index)
{
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            for (int v = 0; v < cls->numVehicles; v++) {
                CVehicle *veh = &cls->vehicles[v];
                CgsID id = veh->info->id;
                if (VehicleIdIndex(id) == index)
                    return veh;
            }
        }
    }
    return 0;
}
