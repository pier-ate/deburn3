// Harness driver for src/frontend/flow/C_vt_003AC114.cpp.
#include "frontend/flow.h"
#include "frontend/screenext.h"
#include "common/conv.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

int      g_fe_55AB64;
CRaceObj g_race;

// 0x7E960 stand-in: screen on the stack, ret 4; calls out.
static void (*volatile g_clob7E960)();
static volatile int g_sink7E960[4];
void __stdcall ActivateScreen_003ABE5C(C_vt_003ABE5C *screen)
{
    CONV_STACK(screen);
    g_clob7E960();
    g_sink7E960[0] = (int)screen;
}

C_vt_003AC114 g_state338;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state338;
    s->OnMessage(msg, 0, b, c);
}
