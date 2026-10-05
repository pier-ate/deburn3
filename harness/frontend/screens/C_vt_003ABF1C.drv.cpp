// Harness driver for src/frontend/screens/C_vt_003ABF1C.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "common/conv.h"
#include "common/xmmparam.h"

static void (*volatile g_clob)();
static volatile int g_sk[16];
static volatile float g_skf[4];
static CVec2 *volatile g_al;
#define ALIGNED_FRAME() CVec2 al_v(1.0f, 2.0f); g_al = &al_v

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
int          g_feScreenPhase;
CTextBank   *g_textBank;
float        g_fe_572104[9];
void *volatile g_escapeBF1C[] = { &g_feScreenPhase, &g_textBank, g_fe_572104, g_widgetMgrStorage };

// 0x8CDF0 (this=EDI) and 0x8D020 (this on the stack, ret 4).
void C_vt_003ABF1C::Func_8CDF0()
{
    ALIGNED_FRAME();
    int *f = (int *)this;
    int v = g_sk[5];
    g_sk[0] = f[8];
    g_clob();
    g_sk[11] = v;
    g_sk[12] = v + 1;
    g_sk[13] = v + 2;
    g_sk[14] = v + 3;
    g_sk[15] = v + 4;
    g_sk[1] = f[0x6bc / 4];
}
void C_vt_003ABF1C::Func_8D020() { CONV_STACK_THIS(); ALIGNED_FRAME(); g_sk[2] = (int)this; g_clob(); }
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
void C_vt_003AB4C8::Func_EF170(const SMenuHeader *header, float centreX, const SMenuBody *body)
{
    CONV_STACK(body);
    ALIGNED_FRAME();
    g_sk[3] = (int)header;
    g_sk[11] = header->columns;
    g_skf[0] = centreX;
    XmmBusy1();
    g_skf[1] = centreX;
    g_sk[4] = (int)body + (int)this;
    g_clob();
    g_sk[5] = (int)this;
}
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void C_vt_003AB4C8::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    ALIGNED_FRAME();
    g_skf[2] = scale;
    XmmBusy5();
    g_skf[3] = scale;
    g_sk[6] = item + on;
    g_clob();
}

void C_vt_003ABF1C::Slot1() {}
C_vt_003ABF1C g_screen;

static __declspec(noinline) void CallerA(unsigned short count) { ALIGNED_FRAME(); g_screen.ShowMenu(count); g_sk[12] = g_sk[13]; }
static __declspec(noinline) void CallerD(unsigned short count) { ALIGNED_FRAME(); g_screen.ShowMenuTwo(count); g_sk[12] = g_sk[13]; }
static __declspec(noinline) void CallerE(unsigned short count) { ALIGNED_FRAME(); g_screen.ShowMenuThree(count); g_sk[12] = g_sk[13]; }
static __declspec(noinline) void CallerB(CScreen *s) { ALIGNED_FRAME(); s->Slot0(); g_sk[14] = g_sk[15]; }
static __declspec(noinline) void CallerC(CScreen *s) { ALIGNED_FRAME(); s->Slot0(); g_sk[13] = g_sk[14]; }

extern "C" __declspec(dllexport) void HarnessEntry(unsigned short count)
{
    ALIGNED_FRAME();
    CScreen *s = &g_screen;
    CallerB(s);
    CallerC(s);
    s->Slot1();
    CallerA(count);
    CallerD(count);
    CallerE(count);
    g_screen.ShowMenu(count);
}
