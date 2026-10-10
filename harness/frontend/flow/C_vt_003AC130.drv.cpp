// Harness driver for src/frontend/flow/C_vt_003AC130.cpp.
#include "frontend/flow.h"
#include "frontend/online/screens_online_004.h"
#include "track/series.h"
#include "common/conv.h"
#include "w4a_align.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003ABE04.h"
#include "frontend/flow_p15.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" int __cdecl _purecall() { return 0; }
int g_seriesTable[0x80];

static void (*volatile g_clob)();
static volatile int g_sink[16];

// 0xA6EE0: this=EAX, calls out.
bool COnlineScreen3ABDF4::Open()
{
    g_sink[3] = (int)this;
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[0] = 1;
    return true;
}
void COnlineScreen3ABDF4::Slot0() { g_clob(); }
void COnlineScreen3ABDF4::Slot1() {}
COnlineScreen3ABDF4 g_screenBDF4;

// Callees of 0x6EF70 (the result handler, now in src).
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
void *volatile g_flowEscape130[] = { &g_screenMgr, &g_menuFlow };
// 0xA7D50: this=EAX. 0xA7F50: this=EAX. 0xA7FA0: this=ESI.
void COnlineScreen3ABDF4::Func_A7D50() { g_sink[4] = m_scroll; g_clob(); }
void COnlineScreen3ABDF4::RestoreState() { g_sink[5] = m_state; g_clob(); }
void COnlineScreen3ABDF4::LeaveState() { g_sink[6] = (int)this; g_clob(); g_sink[7] = (int)this; }
// 0x977D0: persona=EAX, this and mode on the stack (ret 8); holds an 8-aligned frame.
bool COnlineScreen3ABE04::Activate(const unsigned short *persona, int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_sink[8] = (int)persona;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}
// 0xADFE0: both on the stack (ret 8).
bool __stdcall OnlineListOpenOn(void *list, const char *settings)
{
    CONV_STACK(list);
    CONV_STACK(settings);
    g_sink[9] = (int)list + (int)settings;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}

C_vt_003AC130 g_state928;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state928;
    s->OnMessage(msg, 0, b, c);
}
// SetState/FindState stand-ins shared with flow_013.
#include "flow_013.state.cpp"
