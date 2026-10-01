// Harness driver for src/assets/assets_008.cpp: call sites shaped like the originals.
#include "assets/vehicledb.h"
#include "../common/pin.h"

// 19 other callers use the out-of-line cdecl copy; taking its address keeps it (and cdecl).
PIN_FUNC(FindVehicleIndex);

CVehicleDb *g_vehicleDb;                            // 0x004D1FE8
const CgsID g_vehicleIds[kNumVehicleIds] = { 1 };   // 0x0039D870
volatile int g_sink;
void CheckVehicleDb();
CVehicle *FindVehicle(int index);

extern "C" __declspec(dllexport) void HarnessEntry(CgsID id, int i)
{
    CheckVehicleDb();                   // 0x1619b: plain call during game-object init
    g_sink = FindVehicleIndex(id);      // push hi; push lo; call; add esp,8
    if (FindVehicleIndex(id + 1) < 0)
        g_sink = 2;
    g_sink = (int)FindVehicle(i);       // 0x1e305: push; call; add esp,4
}
