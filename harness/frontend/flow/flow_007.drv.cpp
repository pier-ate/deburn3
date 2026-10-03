// Harness driver for src/frontend/flow/flow_007.cpp.
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/raceobj.h"
#include "common/conv.h"

static void (*volatile g_clob)();
static volatile int g_sink[8];

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

CRaceObj g_race;
void *volatile g_flowEscape[] = { &g_race, &g_screenMgr, &g_menuFlow };

// 0x7B730 C_vt_003ABE24::Activate: this on the stack, ret 4.
bool C_vt_003ABE24::Activate()
{
    CONV_STACK_THIS();
    g_clob();
    g_sink[0] = (int)this;
    return true;
}

C_vt_003AC104 g_state2B0;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state2B0;
    s->OnMessage(msg, 0, b, c);
}
