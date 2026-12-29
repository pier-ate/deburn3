// Stand-in callees for src/hud/hudcomponent.cpp (shared definitions in hud_standins.h, without the
// base-class methods this TU defines).
#define HUD_REAL_WIDGET_BASE
#define HUD_STRICMP_NOGL    // esc690: _stricmp in hudcomponent.stricmp.nogl.cpp (esc539 / esc689 rule 1)
#define HUD_ANCHORPOS_SRC_SHAPE
#include "hud_standins.h"
