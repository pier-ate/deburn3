// Harness driver for src/frontend/screens/C_vt_003AC054.cpp.
#include "frontend/fescreen.h"
#include "frontend/menuflow.h"
#define FE_STANDIN_PLAY
#define FE_STANDIN_MENUACCEPT
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
volatile float g_timeNow;

void C_vt_003AC054::Slot1() { g_feClob1(); }
C_vt_003AC054 g_screen;
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
}
