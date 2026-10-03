// Harness driver for src/ai/C_vt_003A9398.cpp.
#include "race/playerflow.h"
#include "common/conv.h"

void Flow_PickSubState(CPlayerFlow *flow);

static void (*volatile g_fp)();
volatile int g_sink;

// 0x167CE0: this in ESI (arrives directly), what on the stack, ret 4.
void CPlayerFlow::Func_167CE0(int what)
{
    CONV_STACK(what);
    g_fp();
    g_sink = m_b70;
    g_sink = m_b80 + what;
}

extern "C" __declspec(dllexport) void HarnessEntry(CPlayerFlow *flow)
{
    Flow_PickSubState(flow);
}
