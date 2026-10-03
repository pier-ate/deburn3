// Harness driver for src/frontend/screens/C_vt_003ABEBC.cpp.
#include "frontend/vehiclepick.h"
#include "frontend/randomunlock.h"
#include "assets/vehicledb.h"

const CgsID g_vehicleIds[kNumVehicleIds] = { 1, 2, 3 };    // 0x0039D870

// 0x8D630 PickRandomUnlocked: no arguments, u64 in EDX:EAX (tail-jumped from 0x74640).
static unsigned volatile g_pickSeed;
CgsID PickRandomUnlocked()
{
    CgsID id = g_pickSeed;
    return id;
}

SVehiclePick g_picker;                  // 0x0055C694
CgsID g_out[2];

extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    // 0x69EBE / 0x6B423 / 0x6C4C3: the screen at 0x55C694 in EAX.
    g_out[which] = GetPickedVehicle(&g_picker);
}
