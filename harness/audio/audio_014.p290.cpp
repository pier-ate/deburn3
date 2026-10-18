// p290_audi: stand-ins for the callees of CAudioGame1A90::Func_145F60 (0x145F60).
#include "common/conv.h"
#include "common/pin.h"
#include "audio/audio014.h"
#include "audio/audiogame.h"
#include "game/racers.h"
#include "traffic/trafficcar.h"

static void (*volatile g_p290Fp)();
static volatile int g_p290Sink;

CRaceState g_raceState;
CB3TrafficVehicle g_trafficDrivers[64];
unsigned char g_aiNearCarIds[6][25];
unsigned char g_aiNearCarCount[8];
int g_numLocalRacers;                   // 0x0073A1C0 (owned by another TU)
bool g_hudHidden;                       // 0x0073BACA
void *volatile harness_escape_p290[] = {&g_raceState, g_trafficDrivers, g_aiNearCarIds, g_aiNearCarCount, &g_numLocalRacers, &g_hudHidden};


