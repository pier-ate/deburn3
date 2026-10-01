// Vehicle class lookup (config/tu_split.csv tu 427, 0x157850-0x157940).
#include "assets/vehicledb.h"

// FUNCTION: 0x00157850
CVehicleClass *FindVehicleClass(int index)
{
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            for (int v = 0; v < cls->numVehicles; v++) {
                CgsID id = cls->vehicles[v].info->id;
                if (FindVehicleIndex(id) == index)
                    return cls;
            }
        }
    }
    return 0;
}
