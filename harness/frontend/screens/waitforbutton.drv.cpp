// Harness driver for src/frontend/screens/waitforbutton.cpp.
#include "frontend/fescreen.h"
#define FE_STANDIN_MENUACCEPT
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"

void CWaitForButtonPage::Release() {}          // 0x20CD0, the shared empty function
CWaitForButtonPage g_pressStart;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreenPlain *s = &g_pressStart;
    s->Update();
}
