// Harness driver for src/frontend/flow/newsandterms.cpp.
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/online/newsandterms.h"
#include "common/conv.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

// 0xA66A0 stand-in: screen on the stack, ret 4; calls out.
static void (*volatile g_clobA66A0)();
static volatile int g_sinkA66A0[4];
bool CB3OnlineNewsMenuPage::Activate()
{
    CONV_STACK_THIS();
    g_clobA66A0();
    g_sinkA66A0[0] = (int)this;
    return true;
}

CB3OnlineNewsState g_state6C0;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state6C0;
    s->OnMessage(msg, 0, b, c);
}
