// Harness driver for src/frontend/online/C_vt_003ABE14.cpp.
#include "frontend/online/screens_C_vt_003ABE14.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
#define ONL_WIDGETMGR
#define ONL_POLL
#define ONL_CCC90
#define ONL_CDDD0
#define ONL_PROMPTTEXTS
#define ONL_ALIGNED_CALLEE
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"
#include "common/align.h"

// 0xB03B0 State3 is a real function now (src). Its NONMATCHING pad (push ecx) is the alignment mode.
// State handlers not in this case. 0xAFCD0: this=EAX, calls out.
void COnlineScreen3ABE14::State0()
{
    ONL_ALIGNED_FRAME();
    m_pad04[0] = (char)m_state;
    m_state = 1;
    g_onlClob();
}
// 0xAFF30: this on the stack, ret 4.
void COnlineScreen3ABE14::State1() { CONV_STACK_THIS(); ONL_ALIGNED_FRAME(); g_onlSink[1] = m_state; g_onlClob(); }
// 0xB0270: this=EBX (kept), calls out.
void COnlineScreen3ABE14::State4()
{
    ONL_ALIGNED_FRAME();
    char *p = (char *)this;
    int a = g_onlSink[9], b = g_onlSink[10];
    g_onlClob();
    g_onlSink[11] = p[1] + a + b;
    g_onlClob();
    g_onlSink[12] = p[2] + a + b;
}
void COnlineScreen3ABE14::Slot1() {}    // 0x20CD0, the shared empty function
COnlineScreen3ABE14 g_screen6DF4;
void (*volatile g_onlPinCb)(bool, void *);
void (*volatile g_onlPinCb2)(bool, int, int, void *);       // address taken by 0xB0270

// CancelWait is called by a flow state (0x6CBA3) whose frame is aligned.
static void AlignedCaller1()
{
    ONL_ALIGNED_FRAME();
    g_screen6DF4.CancelWait();
}
static void AlignedCaller2(int n)
{
    ONL_ALIGNED_FRAME();
    g_onlSink[6] = n;
    g_screen6DF4.CancelWait();
    g_onlPinCb(n != 0, 0);
}
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    ONL_ALIGNED_FRAME();
    CScreen *s = &g_screen6DF4;
    s->Slot0();
    if (n == 1)
        AlignedCaller1();
    else
        AlignedCaller2(n);
    // 0xB0270 takes the callback's address in aligned mode (R7c).
    ALIGN_TAKE(g_onlPinCb = &OnlineSetLeavePrompt);
    ALIGN_TAKE(g_onlPinCb2 = &OnlineShowPrompt);
}
