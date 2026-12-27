// Harness driver for src/race/waitcamerastate.cpp. The target is virtual (thiscall, ret 0x10), so the
// call shape doesn't matter; the vtable needs the class constructed somewhere.
#include "cg1/statemachine.h"

#include "race/flowstates.h"

CB3PlayerCameraStateInactive g_state;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int ctx, int a, int b)
{
    CState *s = &g_state;
    s->OnMessage(msg, ctx, a, b);
}
