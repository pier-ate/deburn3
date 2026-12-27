// Harness driver for src/frontend/screens/C_vt_003AC054.cpp.
#include "frontend/fescreen.h"
#include "frontend/menuflow.h"
#define FE_STANDIN_MENUACCEPT
#include "../fe_standins.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")

void CB3ChallengeInfoPage::Release() { g_feClob1(); }
CB3ChallengeInfoPage g_screen;
extern "C" __declspec(dllexport) void HarnessEntry_C_vt_003AC054()
{
    CScreen *s = &g_screen;
    s->Update();
}
