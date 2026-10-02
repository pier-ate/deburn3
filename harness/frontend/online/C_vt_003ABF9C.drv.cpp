// Harness driver for src/frontend/online/C_vt_003ABF9C.cpp.
#include "frontend/online/screens_C_vt_003ABF9C.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
#define ONL_WIDGETMGR
#define ONL_PROMPTTEXTS
#define ONL_LOBBY
#define ONL_CCC90
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

void COnlineScreen3ABF9C::Slot0() {}
void COnlineScreen3ABF9C::Slot1() {}
COnlineScreen3ABF9C g_screen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_screen.ShowResultPrompt(0);
    g_screen.ShowResultPrompt(1);
}
