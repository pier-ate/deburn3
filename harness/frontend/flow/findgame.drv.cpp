// Harness driver for src/frontend/flow/findgame.cpp (0x6F0E0 OnMessage).
#include "frontend/flow.h"
#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"
#include "frontend/screenviews.h"
#include "frontend/online/gamebrowser.h"
#include "frontend/online/onlinefe.h"
#include "common/conv.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[16];

void *volatile g_flowEscape180[] = { &g_screenMgr, &g_menuFlow, &g_eventRequest };

// 0xA9590: this and both arguments on the stack (ret 0xC); holds an 8-aligned frame.
bool CB3OnlineOptimatchMenuPage::Activate(int mode, void *filter)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    CONV_STACK(filter);
    g_sink[8] = mode + (int)filter;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}
// 0xAB320: this and filter on the stack (ret 8).
bool CB3OnlineOptimatchOptionsPage::Prepare(const SLobbyFilter *filter)
{
    CONV_STACK_THIS();
    CONV_STACK(filter);
    g_sink[9] = (int)filter;
    g_clob();
    return true;
}
void CB3OnlineOptimatchOptionsPage::Update() { g_clob(); }
void CB3OnlineOptimatchOptionsPage::Release() {}
CB3OnlineOptimatchOptionsPage g_dummy0B8;

CB3OnlineOptimatchState g_state808;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int a, int b)
{
    CState *s = &g_state808;
    s->OnMessage(msg, 0, a, b);
}
// SetState stand-in shared with the other flow states.
#include "training.state.cpp"
