// Stand-in callees for src/hud/hud_004.cpp (shared definitions in hud_standins.h).
#define HUD_OWN_LAPDISTANCE
#define HUD_OWN_FTOL2                       // hud_004.ftol2.nogl.cpp
#include "hud_standins.h"
#include "../score/lapdistance.standins.h"  // the real body (this=ECX, ECX kept, XMM0-3 clobbered)
