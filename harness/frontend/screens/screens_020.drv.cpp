// Harness driver for src/frontend/screens/screens_020.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_E9DA0
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/felobby.h"
#include "frontend/flowscreens.h"
#include "frontend/C_vt_003AB568.h"

#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[8])  // 0x00559F8C

// 0xCAE70 C_vt_003AB568::Init: this=EDX, mode=EAX, region=ECX, index on the stack, ret 4.
static void __fastcall InitSink(int a, int b) { g_ssSink[7] = a + b; g_ssClob2(); }
PIN_FUNC(InitSink);
bool C_vt_003AB568::Init(int mode, int region, int index)
{
    CONV_STACK(index);
    SS_NEED();
    g_ssSink[6] = mode;
    InitSink(region, (int)this);
    g_ssSink[8] = index;
    return true;
}
// 0xEA640 C_vt_003AB520::Release (virtual slot 1, called directly): this=ECX.
void C_vt_003AB520::Release() { ((CSsPinned *)this)->Touch(); }
void C_vt_003AB520::Slot0(int arg) { g_ssSink[9] = arg; }

static CDetailView g_detail;
static volatile int g_inA, g_inB;
void *volatile g_p20Escape[] = { g_fe_559F8C, &g_detail };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ALIGN_PROVIDER();               // the caller (0x69210) has an `and esp,-8` frame
    OpenDetail(&g_detail, g_inA, g_inB);
}
