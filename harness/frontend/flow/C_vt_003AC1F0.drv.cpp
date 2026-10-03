// Harness driver for src/frontend/flow/C_vt_003AC1F0.cpp.
#include "frontend/flow.h"
#include "vehicle/netsnapshot.h"
#include "common/conv.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[8];
int g_gameSubMode;

// 0x73CE0: this=ECX (copied to EDI), flag=AL, three stack args (ret 0xC).
void C_vt_003ABEBC::Start(bool flag, int a, int b, int c)
{
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    g_sink[0] = flag;
    int t = (int)this + g_sink[6];
    int i = g_sink[7] + a + b + c;
    int j = g_sink[8];
    g_clob();
    g_sink[2] = i;
    g_sink[3] = j;
    g_sink[9] = t;
    g_clob();
    g_sink[4] = i;
    g_sink[10] = j;
    g_sink[11] = t;
}

// 0x8C920: this=ESI, mode=EAX.
void C_vt_003ABF1C::Start(int mode)
{
    *(int *)((char *)this + 0x20) = mode;
    g_clob();
    g_sink[3] = (int)this;
}

void C_vt_003AC1F0::OnMessage(int msg, int a, int b, int c) { g_clob(); }   // elsewhere in the TU
C_vt_003AC1F0 g_state;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_state.Finish();
}
