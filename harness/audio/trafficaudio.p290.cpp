// p290_audi: stand-ins for the callees of CAmbientSlotsPlace::Update (0x145F60).
#include "core/inobject.h"
#include "common/conv.h"
#include "common/pin.h"
#include "audio/trafficaudio.h"
#include "audio/audiogame.h"
#include "game/racers.h"
#include "traffic/trafficcar.h"

static void (*volatile g_p290Fp)();
static volatile int g_p290Sink;

#define g_aiNearCarIds IN_OBJECT(g_world, 0x3aff8, unsigned char (*)[6][25])  // 0x006499F8
#define g_aiNearCarCount IN_OBJECT(g_world, 0x3b136, unsigned char (*)[8])  // 0x00649B36
#define g_numLocalRacers IN_OBJECT(g_world, 0x12b7c0, int *)  // 0x0073A1C0 (owned by another TU)
#define g_player1Crashing IN_OBJECT(g_world, 0x12d0ca, bool *)  // 0x0073BACA
void *volatile harness_escape_p290[] = {&g_raceState, g_trafficDrivers, g_aiNearCarIds, g_aiNearCarCount, &g_numLocalRacers, &g_player1Crashing};


