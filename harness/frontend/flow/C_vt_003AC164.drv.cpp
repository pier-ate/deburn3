// Harness driver for src/frontend/flow/C_vt_003AC164.cpp.
#include "frontend/flow_p15.h"
#include "common/conv.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

void *volatile g_flowEscape[] = { &g_screenMgr, &g_menuFlow };

static void (*volatile g_clob)();
static volatile int g_sink[16];

// 0xA6140: this on the stack (ret 4).
bool COnlineScreen3ABDFC::Activate()
{
    CONV_STACK_THIS();
    g_sink[1] = (int)this;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}

// 0xAB850: this=EAX.
bool OnlineFriendsActivate(void *screen)
{
    g_sink[2] = (int)screen;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}

void COnlineScreen3ABDFC::Slot0() {}
void COnlineScreen3ABDFC::Slot1() {}

void C_vt_003AC164::OnMessage(int, int, int, int) {}
C_vt_003AC164 g_state5B0;

void __stdcall FlowState164_6EA50(int result, C_vt_003AC164 *state);
void __stdcall FlowState164_6EBA0(int result, C_vt_003AC164 *state);

static __declspec(noinline) void ExtraCallerA(int b)
{
    g_sink[10] = b;
    OnlineFriendsActivate((void *)&g_sink[b]);
    g_sink[11] = b + 1;
    reinterpret_cast<COnlineScreen3ABDFC *>(&g_screenMgr.m_s4BC0)->Activate();
}
static __declspec(noinline) void ExtraCallerB(int b)
{
    g_sink[12] = b;
    reinterpret_cast<COnlineScreen3ABDFC *>(&g_screenMgr.m_s4BC0)->Activate();
    OnlineFriendsActivate((void *)&g_sink[b + 1]);
    g_sink[13] = b;
}

extern "C" __declspec(dllexport) void HarnessEntry(int sel, int b)
{
    C_vt_003AC164 *s = &g_state5B0;
    switch (sel) {
    case 0: FlowState164_6EA50(b, s); break;
    case 1: FlowState164_6EBA0(b, s); break;
    case 2: ExtraCallerA(b); break;
    case 3: ExtraCallerB(b); break;
    }
}
#include "flow_013.state.cpp"
