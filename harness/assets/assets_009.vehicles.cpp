// Stand-in: assets_008 (FindVehicleIndex is `inline` there; LTCG inlines it into 0x157850 too)
// plus the globals the lookups use.
#include "../../src/assets/assets_008.cpp"
#include "../common/pin.h"

CVehicleDb *g_vehicleDb;                            // 0x004D1FE8
const CgsID g_vehicleIds[kNumVehicleIds] = { 1 };   // 0x0039D870
PIN_FUNC(FindVehicleIndex);
