// Harness driver for src/frontend/online/C_vt_003ABDFC.cpp.
#include "frontend/online/onlinescreens.h"
#include "net/netsession_min.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
bool g_fe_5A375A;
extern "C" char g_menuFlowStorage[0x970];         // g_menuFlow (m_state630.m_80/m_82 were g_fe_567820/2, esc132)
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
#define ONL_LIST_NEXT
#define ONL_WIDGETMGR
#define ONL_POLL
#define ONL_CCC90
#define ONL_PROMPTTEXTS
#define ONL_LOBBY
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

void COnlineScreen3ABDFC::Slot1() {}    // 0x20CD0, the shared empty function
COnlineScreen3ABDFC g_screen4BC0;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen4BC0;
    s->Slot0();
}
