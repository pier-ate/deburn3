// Harness driver for src/frontend/online/C_vt_003AC084.cpp.
#include "frontend/online/onlinescreens.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_LIST_NEXT
#include "online_standins.h"

void COnlineScreen3AC084::Slot1() {}    // 0x20CD0, the shared empty function
COnlineScreen3AC084 g_screen6E20;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen6E20;
    s->Slot0();
}
