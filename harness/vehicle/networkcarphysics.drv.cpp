// Harness driver for src/vehicle/networkcarphysics.cpp. Call sites shaped like the originals (0x10F370).
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "common/pin.h"
#include "game/racers.h"
#include "render/graphicsmgr.h"
#include "vehicle/playercar.h"
#include "vehicle/cartables.h"
#include "world/worldstream.h"

CGraphicsManager g_graphicsManager;         // 0x004D6170
volatile int g_sink;

// Virtual slots 6, 7, 9 have no direct callers: pin them.
void *volatile harness_escape[] = { &g_raceState, &g_worldStreams, &g_graphicsManager };

extern "C" __declspec(dllexport) void HarnessEntry(CPlayerCar *car, const CMatrix *m, CMatrix *out, int n)
{
    if (n > 5) {
        ((CNetworkCarSlots *)car)->SetInput(0);
        ((CNetworkCarSlots *)car)->ApplyInput();
        ((CNetworkCarSlots *)car)->Controls();
    }
    car->FUN_10EF80();
    car->FUN_10EE20();
    car->FUN_10EEF0(m);
    if (car->FUN_10EFB0())
        g_sink = 1;
    car->FUN_10F080();
    g_sink = CPlayerCar::FUN_10F100(car, out);
    g_sink = CPlayerCar::FUN_10F200(car, n, out);
    car->FUN_10F7E0();
    car->FUN_10F8A0();
}

// q30x: slots 0, 6, 7 and 9 of the network car's table g_vtNetworkCar (0x3B1138): no direct callers, their addresses are taken.
#include "vehicle/cartables.h"
typedef void (CNetworkCarSlots::*PFN_10F370)(int);
typedef bool (CNetworkCarSlots::*PFN_10EDF0)(CPlayerInput *);
typedef void (CNetworkCarSlots::*PFN_10F770)();
PIN_METHOD(CNetworkCarSlots, Update, PFN_10F370);
PIN_METHOD(CNetworkCarSlots, SetInput, PFN_10EDF0);
PIN_METHOD(CNetworkCarSlots, ApplyInput, PFN_10F770);
PIN_METHOD(CNetworkCarSlots, Controls, PFN_10F770);
