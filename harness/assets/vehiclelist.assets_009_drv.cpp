// The driver of assets_009.cpp before the merge (q22x): call sites of FindVehicleClass 0x157850.
#include "assets/vehicledb.h"

static volatile int g_sink009;
CVehicleClass *FindVehicleClass(int index);

struct CRaceCarSlot { char pad[0x495]; char car; };

extern "C" __declspec(dllexport) void HarnessEntry_assets_009(CRaceCarSlot *c, int other)
{
    // 0x1e3a9: push (char)car; call; push other; mov edi,eax; call; add esp,8
    CVehicleClass *a = FindVehicleClass(c->car);
    CVehicleClass *b = FindVehicleClass(other);
    g_sink009 = a == b;
}
