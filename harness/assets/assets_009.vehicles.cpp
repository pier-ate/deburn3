// Stand-in: assets_008 (the real FindVehicleIndex 0x157720, a plain function since f40a; 0x157850
// expands its own VehicleIdIndex inline) plus the globals the lookups use.
#include "../../src/assets/assets_008.cpp"
#include "../common/pin.h"

CVehicleDb *g_vehicleDb;                            // 0x004D1FE8
const CgsID g_vehicleIds[kNumVehicleIds] = { 1 };   // 0x0039D870
PIN_FUNC(FindVehicleIndex);
