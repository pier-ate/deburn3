// Harness driver for src/frontend/flow/drivermenu.cpp.
#include "frontend/flow.h"
#include "common/conv.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

// 0x7BE00 stand-in: this on the stack, ret 4.
static void (*volatile g_clob7BE00)();
static volatile int g_sink7BE00;
bool CB3MyBurnoutPage::Activate()
{
    CONV_STACK_THIS();
    g_clob7BE00();
    g_sink7BE00 = m_selection;
    return true;
}

CB3MyBurnoutState g_state138;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state138;
    s->OnMessage(msg, 0, b, c);
}
