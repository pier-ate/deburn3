// Harness driver for src/ai/C_vt_003A9D4C.cpp. The target is virtual (thiscall, ret 0x10), so the
// call shape doesn't matter; the vtable needs the class constructed somewhere.
#include "cg1/statemachine.h"

class C_vt_003A9D4C : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    CgsID m_next;
};

C_vt_003A9D4C g_state;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int ctx, int a, int b)
{
    CState *s = &g_state;
    s->OnMessage(msg, ctx, a, b);
}
