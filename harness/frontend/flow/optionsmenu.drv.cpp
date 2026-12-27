// Harness driver for src/frontend/flow/optionsmenu.cpp.
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "common/conv.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

// 0x85170 stand-in: screen=EAX (copied to ESI), plain ret; calls out.
static void (*volatile g_clob85170)();
static volatile int g_sink85170[4];
bool CB3MyBurnoutSettingsPage::Activate()
{
    short *p = (short *)this;
    p[2] = 0;
    p[3] = 4;
    g_clob85170();
    g_sink85170[0] = p[4];
    g_clob85170();
    g_sink85170[1] = p[5];
    for (int i = 0, n = g_sink85170[2]; i < n; i++) {   // reuses ESI
        g_clob85170();
        g_sink85170[3] = i + n;
    }
    return true;
}

CB3MyBurnoutSettingsState g_state3C8;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state3C8;
    s->OnMessage(msg, 0, b, c);
}
