// Harness driver for src/frontend/online/online_003.cpp.
#include "frontend/online/onlinescreens.h"
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
bool g_fe_57BD1C;
unsigned char g_fe_57C390;
#define ONL_WIDGETMGR
#define ONL_WIDGETS
#define ONL_SHOW_C6690
#define ONL_SETUP_F0EA0
#define ONL_LOBBY
#define ONL_BUDDY
#define ONL_LEAVEGAME
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

void COnlineScreen3ABDFC::Slot0() { g_onlSink[24] = m_state; }
void COnlineScreen3ABDFC::Slot1() {}
COnlineScreen3ABDFC g_screen4BC0;

extern "C" __declspec(dllexport) bool HarnessEntry()
{
    if (g_screen4BC0.Activate())
        g_onlSink[25] = 1;
    return true;
}
