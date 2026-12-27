// Stand-in callees for src/hud/crashtimer.cpp (shared definitions in hud_standins.h).
#include "hud_standins.h"
#define HUD_FONTTEXT_GAMEBODY           // esc297: SetupFontText 0x1C1B20 keeps to XMM0-3 (0x4FA10's 1.0 in XMM4)
#include "hud_text_standins.h"
#include "../audio/sfxplayer.standins.h"
