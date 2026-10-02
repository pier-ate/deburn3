// Harness driver for src/physics/physics_001.cpp.
#include "core/defs.h"
#include "vehicle/carentity.h"

CgsID g_trafficCarIds[254];             // 0x00647B70
CgsID CarOwnerId(const CCarEntity *car);
volatile CgsID g_sink;

// 0x127137: mov ecx,esi; call (result tested as a 64-bit value)
extern "C" __declspec(dllexport) void HarnessEntry(CCarEntity *car)
{
    CgsID id = CarOwnerId(car);
    if (id != 0)
        g_sink = id;
}
