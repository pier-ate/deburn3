// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/race/incamerastate.cpp.
// p557: the OnMessage draft (0x168380) is visible; its callees (CChaseState::Setup, the blend Start, StartScreenFlash,
// the audio calls, CB3PlayerCameraManager helpers other than SetActiveBehaviour) stay unresolved.
#include "race/playerflow.h"
#include "race/incamerastate.h"
#include "frontend/fefade.h"
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };

void Flow_PickSubState(CB3PlayerCameraManager *flow);

// 0x167CE0 CB3PlayerCameraManager::SetActiveBehaviour: the real body (incamerastate.race.cpp).

CB3PlayerCameraStateInGame g_flowState;

extern "C" __declspec(dllexport) void HarnessEntry(CB3PlayerCameraManager *flow)
{
    Flow_PickSubState(flow);
}

extern "C" __declspec(dllexport) void HarnessEntryMsg(int msg, int ctx, int a, int b)
{
    CState *s = &g_flowState;
    s->OnMessage(msg, ctx, a, b);
}
