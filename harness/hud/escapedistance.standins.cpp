// Stand-in callees for src/hud/escapedistance.cpp (shared definitions in hud_standins.h).
#define HUD_OWN_LAPDISTANCE
#define HUD_OWN_FTOL2                       // escapedistance.ftol2.nogl.cpp
#include "hud_standins.h"
#include "../score/lapdistance.standins.h"  // the real body (this=ECX, ECX kept, XMM0-3 clobbered)
