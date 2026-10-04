// Harness driver for src/frontend/online/C_vt_003AC094.cpp.
#include "frontend/online/screens_C_vt_003AC094.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#include "common/conv.h"
CTextBank *g_textBank;
// g_fe_56F230: defined in src/frontend/online/C_vt_003AC094.cpp (tools/datadefs.py)
static void (*volatile g_acClob)();
static volatile int g_acSink[8];
void *volatile g_acEscape[] = { &g_textBank, &g_fe_56F230 };

// 0xAEE30: this=EAX, index=ECX, dst and flag on the stack (ret 8); clobbers everything.
void COnlineScreen3AC094::Func_AEE30(int index, UTF16 *dst, int flag)
{
    CONV_STACK(dst);
    CONV_STACK(flag);
    g_acSink[0] = (int)this;
    g_acSink[1] = index;
    g_acClob();
    g_acSink[2] = (int)dst + flag;
}
void COnlineScreen3AC094::Slot0() {}
void COnlineScreen3AC094::Slot1() {}
COnlineScreen3AC094 g_screenList;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_screenList.UpdateList();
}
