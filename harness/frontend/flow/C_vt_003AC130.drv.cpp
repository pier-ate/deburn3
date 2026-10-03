// Harness driver for src/frontend/flow/C_vt_003AC130.cpp.
#include "frontend/flow.h"
#include "frontend/online/screens_online_004.h"
#include "track/series.h"
#include "common/conv.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" int __cdecl _purecall() { return 0; }
int g_seriesTable[0x80];

static void (*volatile g_clob)();
static volatile int g_sink[4];

// 0xA6EE0: this=EAX, calls out.
void COnlineScreen3ABDF4::Open()
{
    g_sink[3] = (int)this;
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[0] = 1;
}
void COnlineScreen3ABDF4::Slot0() { g_clob(); }
void COnlineScreen3ABDF4::Slot1() {}
COnlineScreen3ABDF4 g_screenBDF4;

// 0x6EF70: result=EAX, state=ECX; calls out.
void FlowState130_Mode0Result(int result, C_vt_003AC130 *state)
{
    g_sink[1] = result;
    g_sink[2] = *((int *)state + 8);
    W4A_NEEDS_ALIGNED();
    g_clob();
}

C_vt_003AC130 g_state928;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state928;
    s->OnMessage(msg, 0, b, c);
}
// SetState/FindState stand-ins shared with flow_013.
#include "flow_013.state.cpp"
