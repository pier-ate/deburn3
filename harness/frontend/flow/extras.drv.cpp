// Harness driver for src/frontend/flow/extras.cpp.
#include "frontend/flow.h"
#include "frontend/flowscreens.h"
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
static volatile int g_sink[8];

// 0x813B0: this on the stack, ret 4.
bool __stdcall PrepareExtrasPage(CExtrasList *list) { CONV_STACK(list); W4A_NEEDS_ALIGNED(); g_clob(); g_sink[0] = ((CB3MyBurnoutRewardsPage *)list)->m_cursor; return true; }
// 0x82350: this=EAX, no stack arguments.
bool CB3MyBurnoutRewardsTrophiesPage::Show() { g_sink[1] = m_group; g_clob(); return true; }
// 0x80BD0: this on the stack, ret 4.
bool CB3MyBurnoutRewardsCarPage::Show() { CONV_STACK_THIS(); g_clob(); g_sink[3] = (int)this; return true; }
// 0x81090: this and mode on the stack, ret 8.
bool CB3MyBurnoutRewardsHeadlinesPage::Show(int mode) { CONV_STACK_THIS(); CONV_STACK(mode); W4A_NEEDS_ALIGNED(); g_clob(); g_sink[4] = mode; return true; }
// 0x782F0: this and two flags on the stack, movie in EAX, ret 0xC.
bool CB3MoviePage::Play(int movie, int a, bool b)
{
    CONV_STACK_THIS(); CONV_STACK(a); CONV_STACK(b);
    g_sink[5] = movie;
    g_clob();
    g_sink[6] = a + b;
    return true;
}

CB3MyBurnoutRewardsState g_state318;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state318;
    s->OnMessage(msg, 0, b, c);
}
