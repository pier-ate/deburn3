// Stand-in definitions for globals owned by other TUs. Kept out of the driver's TU so the
// compiler cannot see the definitions (the final link sees them as externals).
#include "game/raceobj.h"

CPadDevice g_padDevices[kNumPads];      // 0x004AE2A4
bool       g_noFrontEndReturn;
void *g_feCurrentScreen;
volatile float g_timeNow;               // 0x004AE200
float g_timeStep;

// g_timeNow is a data-blob global in the final link (never visible to the compiler): escape it.
void *volatile harness_escape_g005[] = { (void *)&g_timeNow };
