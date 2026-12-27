// Harness driver for src/frontend/flow/autosaveoff.cpp.
#include "frontend/flow.h"
#include "frontend/flowscreens.h"
#include "frontend/frontendrequest.h"
#include "gamemodes/savestate.h"
#include "common/conv.h"

static void (*volatile g_clob)();
static volatile int g_sink[8];

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" char g_saveFlowStorage[0x18];
char g_saveFlowStorage[0x18];
#pragma comment(linker, "/alternatename:?g_memCardMaster@@3VCStateMachine@@A=_g_saveFlowStorage")
extern "C" int __cdecl _purecall() { return 0; }

CFrontEndRequest g_frontEndRequest;
void *volatile g_escape[] = { &g_frontEndRequest };

// 0x7AC40 CB3MyBurnoutAutoSavePage::Activate: this on the stack, ret 4.
bool CB3MyBurnoutAutoSavePage::Activate()
{
    CONV_STACK_THIS();
    g_clob();
    g_sink[0] = (int)this;
    return true;
}

// 0x7ADF0 CB3MyBurnoutDevelopmentPage::Activate: this=EAX, calls out.
bool CB3MyBurnoutDevelopmentPage::Activate()
{
    g_sink[1] = (int)this;
    g_clob();
    return true;
}

CB3MyBurnoutAutoSaveState g_state460;
CB3MyBurnoutDevelopmentState g_state3B0;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state460;
    s->OnMessage(msg, 0, b, c);
    s = &g_state3B0;
    s->OnMessage(msg, 0, b, c);
}
