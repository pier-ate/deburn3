// Harness driver for src/frontend/online/online_001.cpp.
#include "frontend/online/onlinescreens.h"
#include "frontend/widgetmgr.h"
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
#define ONL_WIDGETS
#define ONL_SETUP_F0EA0
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")

void COnlineScreen3AC084::Slot0() { g_onlSink[20] = m_list.pos; }
void COnlineScreen3AC084::Slot1() {}
COnlineScreen3AC084 g_screen9500;
CgsID g_onlVehicle[2];

// 0x6F4B9: this in EAX, the vehicle id pushed, then `mov al,1; ret`.
extern "C" __declspec(dllexport) bool HarnessEntry(int n)
{
    g_screen9500.Activate(g_onlVehicle[n]);
    return true;
}
