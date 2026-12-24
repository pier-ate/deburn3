// Stand-ins and globals for CTrafficCar::UpdateSpeed (0x19F560).
#include "common/conv.h"
#include "world/trafficnet.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "traffic/trafficcar.h"
#include "hud/racestate.h"

static void (*volatile g_fp)();
static volatile int g_dsink, g_dsink2, g_dsink3, g_dsink4, g_dsink5, g_dsink6, g_dsink7;
// w49v: racer arrives on the stack here (ret 0xC) although the body is gamemodes_007.drv.cpp's (SAME there): the cause
// is UpdateSpeed's own aligned CVec4 (esc57: an aligned object strips EBX from every callee); plain sinks and an
// unaligned second caller change nothing. w49y: an esc568 forceinline wrapper at BOTH 0x111750 call sites in src does
// give racer=EBX / ret 8 here (one site alone: no), but UpdateSpeed 0x19F560 goes 505 -> 599 (531 with a noinline
// LengthOf on the racer loop), so src keeps the direct calls (note on the FUNCTION line).

CB3TrafficVehicle g_trafficDrivers[8];
CFlowCar      *g_flowCars[8];
CRaceState     g_raceState;
CCarMgr        g_carMgr;
CRacerSlotRec  g_slotCars[8];
void *volatile harness_escape_drive[] = { g_trafficDrivers, g_flowCars, &g_raceState, &g_carMgr, g_slotCars, &g_trafficFrozen };

// 0x111750: racer=EBX, mgr=ESI, other and zero on the stack, ret 8.
CSlotCar *__stdcall Func_111750(CCarMgr *mgr, CRacer *other, CRacer *racer, int zero)
{
    CONV_STACK(other); CONV_STACK(zero);
    // esc144 shape (gamemodes_007.drv.cpp): the game never writes EBX/ESI (racer/mgr direct) and keeps two
    // values in EBP/EDI across calls.
    int a = g_dsink3;
    int b = g_dsink4;
    g_fp();
    g_dsink = (int)racer;
    g_dsink2 = (int)mgr;
    g_dsink3 = a;
    g_fp();
    g_dsink5 = (int)racer;
    g_dsink6 = (int)mgr;
    g_dsink4 = b + a;
    g_dsink7 = (int)mgr;
    return (CSlotCar *)g_dsink2;
}
