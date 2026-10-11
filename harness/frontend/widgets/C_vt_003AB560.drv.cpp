// Harness driver for src/frontend/widgets/C_vt_003AB560.cpp.
#include "frontend/C_vt_003AB560.h"
#define FE_W3B_SET
#define FE_SETUPTEXT
#include "frontend/widgets/widget_standins.h"
#include "common/align.h"
#include "common/pin.h"

typedef bool (C_vt_003AB560::*PFN560_BC490)(char *);
PIN_METHOD(C_vt_003AB560, Func_BC490, PFN560_BC490);

C_vt_003AB560 g_w560;
bool g_w560Sink;
volatile int g_w560Buf;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
    C_vt_003AB560 *p = &g_w560;
    char name[16];
    p->Func_BAB00(g_w560Buf);
    w->Slot0(1);
    g_w560Sink = p->Func_BC490(name);
    ALIGN_PROVIDER();
    g_w560Sink = p->Func_BC2F0();
}
