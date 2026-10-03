// Front-end car-select screen TU (config/tu_split.csv tu 189, 0x73CE0-0x74750; headers
// H1 H2 H3 H5 H4 H6). Placeholder names.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/vehiclepick.h"
#include "frontend/randomunlock.h"

// FUNCTION: 0x00074640
// The vehicle the screen has picked; entry 0 of the random list is "any unlocked vehicle".
CgsID GetPickedVehicle(const SVehiclePick *picker)
{
    if (picker->m_random) {
        if (picker->m_index == 0)
            return PickRandomUnlocked();
        return g_vehicleIds[picker->m_index - 1];
    }
    return g_vehicleIds[picker->m_index];
}
