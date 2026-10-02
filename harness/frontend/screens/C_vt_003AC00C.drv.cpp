// Harness driver for src/frontend/screens/C_vt_003AC00C.cpp.
#include "frontend/fescreen.h"
#define FE_STANDIN_MENUACCEPT
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"

void C_vt_003AC00C::Slot1() {}
C_vt_003AC00C g_screen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
}
