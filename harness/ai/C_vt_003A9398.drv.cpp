// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/ai/C_vt_003A9398.cpp.
// p557: the OnMessage draft (0x168380) is visible; its callees (CChaseState::Setup, the blend Start, ArmTimer,
// the audio calls, CPlayerFlow helpers other than Func_167CE0) stay unresolved.
#include "race/playerflow.h"
#include "ai/C_vt_003A9398.h"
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

C_vt_003A9398 g_flowState;

extern "C" __declspec(dllexport) void HarnessEntry(CPlayerFlow *flow)
{
    Flow_PickSubState(flow);
}

extern "C" __declspec(dllexport) void HarnessEntryMsg(int msg, int ctx, int a, int b)
{
    CState *s = &g_flowState;
    s->OnMessage(msg, ctx, a, b);
}
