// Harness driver for src/frontend/widgets/C_vt_003AC1B0.cpp (menu-flow state, OnMessage).
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/online/onlinefe.h"
#include "net/netsession_min.h"
#include "common/conv.h"
#include "../flow/w4a_align.h"
#include <xtl.h>
#include "common/pin.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
extern "C" int __cdecl _purecall() { return 0; }

bool g_fe_567820, g_fe_567822;
void *volatile g_flowEscape[] = { &g_netSession, &g_screenMgr, &g_menuFlow, &g_fe_567820, &g_fe_567822 };

static void (*volatile g_clob)();
static volatile int g_sink[16];

// 0x75DB0: this and titleId on the stack, prompt=EAX, messageId=EBX (ret 8); calls out.
bool C_vt_003ABDE4::Show(int titleId, int messageId, int prompt)
{
    CONV_STACK(titleId);
    CONV_STACK_THIS();
    int x = g_sink[10], y = g_sink[11];
    g_sink[0] = prompt;
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[1] = messageId;
    g_sink[13] = x;
    g_sink[14] = y;
    g_clob();
    g_sink[2] = messageId;
    g_sink[12] = x;
    g_sink[15] = y;
    g_clob();
    g_sink[3] = x;
    g_sink[4] = y;
    return true;
}

// 0xFC9F0: this=EDI (kept), calls out.
void CNetSession::Func_FC9F0()
{
    char *p = (char *)this;
    g_clob();
    for (int i = 0; i < 4; i++) {
        g_clob();
        g_sink[3] += p[i];
    }
    g_sink[4] = p[5];
}

// 0x1CFF88 XLaunchNewImageA: __stdcall, ret 8 (non-LTCG library code).
static void *volatile g_launchPtr[2];
DWORD WINAPI XLaunchNewImageA(LPCSTR path, PLAUNCH_DATA data)
{
    g_launchPtr[0] = (void *)path;
    g_launchPtr[1] = data;
    ((char *)data)[0] = ((char *)data)[1];
    g_clob();
    return 0;
}
PIN_FUNC(XLaunchNewImageA);

C_vt_003AC1B0 g_state948;
// SetState/FindState stand-ins shared with flow_013.
#include "../flow/flow_013.state.cpp"

extern "C" __declspec(dllexport) void HarnessEntry(CState *s, int msg, int a, int b, int c)
{
    s->OnMessage(msg, a, b, c);
}
