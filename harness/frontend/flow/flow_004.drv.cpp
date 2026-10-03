// Harness driver for src/frontend/flow/flow_004.cpp.
#include "frontend/flow.h"
#include "gamemodes/modec.h"
#include "vehicle/netsnapshot.h"
#include "common/conv.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

CRaceObj g_race;
CSnapSession *g_session;

static void (*volatile g_clob)();
// 0x73AE0 stand-in: this on the stack, ret 4.
bool C_vt_003AC00C::Activate()
{
    CONV_STACK_THIS();
    g_clob();
    return true;
}
void CModeIface::Slot06() { g_clob(); }

C_vt_003AC110 g_state1E0;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b)
{
    CState *s = &g_state1E0;
    s->OnMessage(msg, 0, b, 0);
}
