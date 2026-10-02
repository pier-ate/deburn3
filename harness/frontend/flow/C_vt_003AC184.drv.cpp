// Harness driver for src/frontend/flow/C_vt_003AC184.cpp.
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

int g_fe_55B5BC, g_fe_55B5C0, g_fe_55B638, g_fe_55B63C, g_fe_55B640;

// 0x83500 stand-in: screen=EBX (kept, never written), no stack arguments, plain ret.
static void (*volatile g_clob83500)();
static volatile int g_sink83500[4];
void ActivateScreen_003ABED4(C_vt_003ABED4 *screen)
{
    int *p = (int *)screen;
    g_sink83500[0] = 1;
    g_clob83500();
    g_sink83500[2] = p[1];
    for (int i = 0, n = g_sink83500[1]; i < n; i++) {     // ESI/EDI are taken by the loop
        g_clob83500();
        g_sink83500[3] = p[i] + n;
    }
    p[3] = 0;
}

C_vt_003AC184 g_state3E0;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state3E0;
    s->OnMessage(msg, 0, b, c);
}
