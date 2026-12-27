// Stand-in callees for src/hud/timer.cpp (shared definitions in hud_standins.h).
#include "hud_standins.h"
#define HUD_FONTTEXT_GAMEBODY
#define HUD_SNPRINTF_NOGL               // esc689: _snprintf in timer.snprintf.nogl.cpp (0x5A640 6 -> MATCH)
#include "hud_text_standins.h"
