// Harness driver for src/frontend/online/C_vt_003AC084.cpp.
#include "frontend/online/onlinescreens.h"
#include "frontend/online/screens_C_vt_003ABF84.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_LIST_NEXT
#define ONL_SETTEXT_CAD00
#include "online_standins.h"

void COnlineScreen3AC084::Slot1() {}    // 0x20CD0, the shared empty function
COnlineScreen3AC084 g_screen6E20;
COnlineScreen3ABF84 g_screen9500;
void COnlineScreen3ABF84::Slot1() {}
void COnlineScreen3ABF84::Slot2(int) {}
void COnlineScreen3ABF84::Slot3(int) {}
extern "C" char g_widgetMgrStorage[0x8000];
char g_widgetMgrStorage[0x8000];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
struct COnlinePlayerInput { char pad[0x188]; };
void UpdateOnlineScreen(COnlineScreen3ABF84 *screen, COnlinePlayerInput *player);
COnlinePlayerInput g_onlinePlayers[4];
signed char g_onlineActivePlayer;
float g_onlineTitleWidth;
// 0x8A730: this=EAX, player=EDI (used twice after the opaque call)
volatile int g_sinkP;
void UpdateOnlineScreen(COnlineScreen3ABF84 *screen, COnlinePlayerInput *player)
{
    g_sinkP = (int)screen;
    g_feClob1();
    g_sinkP = (int)player;
    g_feClob2();
    g_sinkP += (int)player;
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen6E20;
    s->Slot0();
    g_screen9500.Slot0();
}
