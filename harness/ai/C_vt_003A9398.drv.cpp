// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/ai/C_vt_003A9398.cpp.
// p557: the OnMessage draft (0x168380) is visible; its callees (CChaseState::Setup, the blend Start, ArmTimer,
// the audio calls, CPlayerFlow helpers other than Func_167CE0) stay unresolved.
#include "race/playerflow.h"
#include "ai/C_vt_003A9398.h"

void Flow_PickSubState(CPlayerFlow *flow);

// 0x167CE0 CPlayerFlow::Func_167CE0: the real body (C_vt_003A9398.race.cpp).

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
