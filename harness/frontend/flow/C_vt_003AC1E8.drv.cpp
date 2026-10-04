// Harness driver for src/frontend/flow/C_vt_003AC1E8.cpp.
#include "frontend/p17_fe.h"
#include "frontend/loadscreen.h"
#include "common/conv.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[16];

CRaceObj g_race;
bool g_feFlag_55927D;
int g_fe_463AF0;
CFrontEndRequest g_frontEndRequest;
void *volatile g_escape[] = { &g_race, &g_frontEndRequest };

// 0x17310: this=EAX, returns al.
bool CRaceObj::IsShowingReplay() { g_sink[0] = (int)this; g_clob(); return g_sink[1] != 0; }
// 0x76010: this=ESI.
bool C_vt_003ABE6C::Activate()
{
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[2] = (int)this;
    g_clob();
    g_sink[3] += (int)this;
    return true;
}

C_vt_003AC1E8 g_state210;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b)
{
    CState *s = &g_state210;
    s->OnMessage(msg, 0, b, 0);
}
