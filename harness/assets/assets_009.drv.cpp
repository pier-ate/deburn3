// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/assets/assets_009.cpp: call sites shaped like the originals.
#include "assets/vehicledb.h"

volatile int g_sink;
CVehicleClass *FindVehicleClass(int index);

struct CRaceCar { char pad[0x495]; char car; };

extern "C" __declspec(dllexport) void HarnessEntry(CRaceCar *c, int other)
{
    // 0x1e3a9: push (char)car; call; push other; mov edi,eax; call; add esp,8
    CVehicleClass *a = FindVehicleClass(c->car);
    CVehicleClass *b = FindVehicleClass(other);
    g_sink = a == b;
}
