// CInput menu queries for 0x931B0 / 0x938C0: the real bodies (matching callees in game_001/input/menuinput).
#include "game/raceobj.h"
#include "../../../src/input/menuinput.cpp"     // GetPads, MenuRight, MenuPressed12/13
static void (*volatile g_inClobC)();
static volatile int g_inSinkC;
bool CPad::IsComboHeld() { g_inClobC(); return g_inSinkC != 0; }
