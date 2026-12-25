// Stand-in definitions for globals owned by other TUs. Kept out of the driver's TU so the
// compiler cannot see the definitions (the final link sees them as externals).
#include "game/raceobj.h"

void *g_feCurrentScreen;

// g_timeNow is a data-blob global in the final link (never visible to the compiler): escape it.
void *volatile harness_escape_g005[] = { (void *)&g_timeNow };
