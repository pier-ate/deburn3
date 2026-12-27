// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/online/rankingsmenu.cpp.
#include "frontend/online/onlinescreens.h"
#include "frontend/widgetmgr.h"
#define FE_STANDIN_PLAY
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_LIST_NEXT
#define ONL_LIST_PREV
#define ONL_WIDGETS
#define ONL_SHOW_C6690
#define ONL_SETUP_E2D80
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")

void CB3OnlineRankingsMenuPage::Release() {}    // 0x20CD0, the shared empty function
CB3OnlineRankingsMenuPage g_screen6DBC;

// The flow states call the activation with this on the stack and test AL.
extern "C" __declspec(dllexport) int HarnessEntry(int n)
{
    if (n == 2) {
        CScreen *s = &g_screen6DBC;
        s->Update();
        return 0;
    }
    if (g_screen6DBC.Activate())
        return 4;
    return 7;
}
