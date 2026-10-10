// Harness driver for src/frontend/flow/C_vt_003AC180.cpp (0x6F0E0 OnMessage).
#include "frontend/flow.h"
#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"
#include "frontend/p23_fe.h"
#include "frontend/p417_fe.h"
#include "frontend/online/onlinefe.h"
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

CgsID g_tourTrack;
int g_fe_463B00, g_fe_463B70, g_fe_463B74;void *volatile g_flowEscape180[] = { &g_screenMgr, &g_menuFlow, &g_tourTrack, &g_fe_463B00, &g_fe_463B70,
                                     &g_fe_463B74 };

// 0xA9590: this and both arguments on the stack (ret 0xC); holds an 8-aligned frame.
bool CLobbyScreenView::Activate(int mode, void *filter)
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
bool C_vt_003AC0B8::Func_AB320(const SLobbyFilter *filter)
{
    CONV_STACK_THIS();
    CONV_STACK(filter);
    g_sink[9] = (int)filter;
    g_clob();
    return true;
}
void C_vt_003AC0B8::Slot0() { g_clob(); }
void C_vt_003AC0B8::Slot1() {}
C_vt_003AC0B8 g_dummy0B8;

C_vt_003AC180 g_state808;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int a, int b)
{
    CState *s = &g_state808;
    s->OnMessage(msg, 0, a, b);
}
// SetState stand-in shared with the other flow states.
#include "flow_013.state.cpp"
