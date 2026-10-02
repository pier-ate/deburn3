// Harness driver for src/vehicle/vehicle_007.cpp. The only caller is the per-frame debug pass
// 0x13FB0 (esi = app + 0x710; `push esi; call 0x116E30`).
#include "vehicle/debugdisplay.h"
#include "debugdraw_standins.h"

extern "C" __declspec(dllexport) void HarnessEntry(char *app)
{
    CDebugDisplay *d = (CDebugDisplay *)(app + 0x710);
    if (d->showCollisionTris)
        d->DrawCollisionTris();
    if (d->showHulls)
        g_ddFp();
}
