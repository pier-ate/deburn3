// Harness driver for src/frontend/flow/C_vt_003AC12C.cpp.
#include "frontend/flow.h"
#include "frontend/online/onlinefe.h"
#include "audio/soundmgr.h"
#include "common/conv.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

CRaceObj g_race;
float    g_timeStep;
bool     g_fe_5A375A;
float    g_audioTime;
volatile float g_timeNow;
void *volatile g_escState[] = { &g_race, &g_fe_5A375A, &g_audioTime, g_screenMgrStorage };

static void (*volatile g_clob)();
static volatile int g_sink[8];

// 0x67B40: c in EAX, caller pops; clobbers like a call.
__declspec(noinline) void Func_67B40(int c) { g_sink[0] = c; g_clob(); }
// 0x77DC0: the screen manager on the stack (ret 4).
void __stdcall Func_77DC0(CScreenMgr *mgr) { CONV_STACK(mgr); g_sink[1] = (int)mgr; g_clob(); }

C_vt_003AC12C g_state0C0;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state0C0;
    s->OnMessage(msg, 0, b, c);
}
