// Harness driver for src/frontend/screens/waitforbutton.cpp.
#include "frontend/fescreen.h"
#define FE_STANDIN_MENUACCEPT
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"

void C_vt_003ABE94::Release() {}          // 0x20CD0, the shared empty function
C_vt_003ABE94 g_pressStart;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreenI12 *s = &g_pressStart;
    s->Update();
}
