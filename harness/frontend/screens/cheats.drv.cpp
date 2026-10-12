// Harness driver for src/frontend/screens/cheats.cpp (0x76740 C_vt_003ABE1C::Slot0), shaped like
// C_vt_003ABE2C's driver (same widget, sound and menu-input callees).
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_F1160
#include "screen_standins.h"

volatile float g_timeNow;
C_vt_003ABE1C g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
}
// The menu input queries (game_001/game_002) as stand-ins: the real bodies give the real conventions.
#include "../../../src/game/game_001.cpp"
#include "../../../src/game/game_002.cpp"
#include "../../../src/app/app_006.cpp"
