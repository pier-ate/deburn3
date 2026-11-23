// Vehicle class lookup (config/tu_split.csv tu 427, 0x157850-0x157940).
#include "assets/vehicledb.h"

// The id search FindVehicle (assets_008.cpp) expands too; the same definition as there until it
// moves to assets/vehicledb.h (f40a merge item). FindVehicleIndex 0x157720 is the plain function.
inline int VehicleIdIndex(CgsID id)
{
    for (int i = 0; i < kNumVehicleIds; i++)
        if (g_vehicleIds[i] == id)
            return i;
    return -1;
}

// FUNCTION: 0x00157850
CVehicleClass *FindVehicleClass(int index)
{
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            for (int v = 0; v < cls->numVehicles; v++) {
                CgsID id = cls->vehicles[v].info->id;
                if (VehicleIdIndex(id) == index)
                    return cls;
            }
        }
    }
    return 0;
}
