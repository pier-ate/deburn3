// Harness driver for src/frontend/flow/flow_004.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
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
extern "C" char g_viewSlotStorage[0x100];
char g_viewSlotStorage[0x100];
#pragma comment(linker, "/alternatename:?g_viewSlot4CFAD0_@@3VCViewSlot@@A=_g_viewSlotStorage")
extern "C" char g_widgetMgrStorage[0x10000];
char g_widgetMgrStorage[0x10000];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" char g_eventRequestStorage[0x400];
char g_eventRequestStorage[0x400];
#pragma comment(linker, "/alternatename:?g_eventRequest@@3VCEventRequest@@A=_g_eventRequestStorage")

CB3Game g_game;
CSnapSession *g_session;
struct SProfileRecord;
SProfileRecord *g_profile;
// h10c: storage for the globals of 0x66C40 (undefined, they all shared one address: 34 -> 24).
char g_eventDb4D1FE8_[4], g_fe44CFC0_[4], g_fe550886_[4], g_fe5501F4_[4], g_sfx411BE4_[4], g_sfx411C15_[4];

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
C_vt_003AC13C g_state1A8;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b)
{
    CState *s = &g_state1E0;
    s->OnMessage(msg, 0, b, 0);
    CState *t = &g_state1A8;            // 0x66C40 (p563)
    t->OnMessage(msg, 0, b, 0);
}
