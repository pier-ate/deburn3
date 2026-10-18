// Stand-ins and globals for CTrafficCar::UpdateSpeed (0x19F560).
#include "common/conv.h"
#include "world/trafficnet.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "race/flowrecord.h"
#include "traffic/trafficcar.h"
#include "hud/racestate.h"

static void (*volatile g_fp)();
static volatile int g_dsink, g_dsink2;

CB3TrafficVehicle g_trafficDrivers[8];
CFlowCar      *g_flowCars[8];
CRaceState     g_raceState;
CCarMgr        g_carMgr;
CRacerSlotRec  g_slotCars[8];
void *volatile harness_escape_drive[] = { g_trafficDrivers, g_flowCars, &g_raceState, &g_carMgr, g_slotCars };

// 0x111750: racer=EBX, mgr=ESI, other and zero on the stack, ret 8.
CSlotCar *__stdcall Func_111750(CRacer *racer, CCarMgr *mgr, CRacer *other, int zero)
{
    CONV_STACK(other); CONV_STACK(zero);
    g_fp();
    g_dsink = (int)racer;
    g_dsink2 = (int)mgr;
    g_fp();
    g_dsink = (int)racer;
    g_dsink2 = (int)mgr;
    return (CSlotCar *)g_dsink2;
}
