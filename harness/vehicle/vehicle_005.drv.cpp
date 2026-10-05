// Harness driver for src/vehicle/vehicle_005.cpp. Call sites shaped like the originals (0x10F370).
#include "common/pin.h"
#include "game/racers.h"
#include "render/graphicsmgr.h"
#include "vehicle/playercar.h"
#include "world/worldstream.h"

CRaceState g_raceState;                     // 0x0073A184
CWorldStream g_worldStreams[4];             // 0x007397C8
CGraphicsManager g_graphicsManager;         // 0x004D6170
volatile int g_sink;

// Virtual slots 6, 7, 9 have no direct callers: pin them.
void *volatile harness_escape[] = { &g_raceState, &g_worldStreams, &g_graphicsManager };

extern "C" __declspec(dllexport) void HarnessEntry(CPlayerCar *car, const CMatrix *m, CMatrix *out, int n)
{
    if (n > 5) {
        car->CPlayerCar::SetInput(0);
        car->CPlayerCar::Slot7();
        car->CPlayerCar::Slot9();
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

// 0x10F370 is slot 0 of C_vt_003B1138 (no direct callers): keep its declared thiscall.
typedef void (CPlayerCar::*PFN_10F370)(int);
PIN_METHOD(CPlayerCar, Func_10F370, PFN_10F370);
