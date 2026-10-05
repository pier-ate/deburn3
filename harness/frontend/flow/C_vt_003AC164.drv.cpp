// Harness driver for src/frontend/flow/C_vt_003AC164.cpp.
#include "frontend/flow_p15.h"
#include "common/conv.h"
#include "w4a_align.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003ABE04.h"
#include "frontend/online/screens_C_vt_003AC0F0.h"
#include "frontend/online/screens_C_vt_003AC08C.h"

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

// 0x977D0: persona=EAX, this and mode on the stack (ret 8).
bool COnlineScreen3ABE04::Activate(const unsigned short *persona, int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_sink[3] = (int)persona;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}
// 0xADFE0: all on the stack (ret 8).
void __stdcall OnlineListOpenOn(void *list, void *settings)
{
    CONV_STACK(list);
    CONV_STACK(settings);
    g_sink[4] = (int)list + (int)settings;
    W4A_NEEDS_ALIGNED();
    g_clob();
}
// 0xA4900: all on the stack (ret 0xC).
void __stdcall OnlineListOpen(C_vt_003AC08C *screen, int a, int b)
{
    CONV_STACK(screen);
    CONV_STACK(a);
    CONV_STACK(b);
    g_sink[5] = (int)screen + a + b;
    g_clob();
}
// 0xADD60 / 0xADEE0: this=EAX.
void COnlineScreen3AC0F0::Func_ADD60() { g_sink[6] = (int)this; g_clob(); }
void COnlineScreen3AC0F0::ResumeFromState3() { g_sink[7] = (int)this; g_clob(); }

void COnlineScreen3ABDFC::Slot0() {}
void COnlineScreen3ABDFC::Slot1() {}

void C_vt_003AC164::OnMessage(int, int, int, int) {}
C_vt_003AC164 g_state5B0;

void __stdcall FlowState164_6EA50(int result, C_vt_003AC164 *state);
void __stdcall FlowState164_6EBA0(int result, C_vt_003AC164 *state);
void FlowState164_6EAC0(int result, C_vt_003AC164 *state);
void FlowState164_6E950(int result, C_vt_003AC164 *state);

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
    case 4: FlowState164_6EAC0(b, s); break;
    case 5: FlowState164_6E950(b, s); break;
    }
}
#include "flow_013.state.cpp"
