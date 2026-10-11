// p449_mix stand-ins for src/score/score.cpp: the Crash Breaker callees of ProgressReplayHook 0x198390.
#include "common/conv.h"
#include "game/racers.h"
#include "fx/fxtypes.h"

static void (*volatile g_fp449)();
static volatile int g_s449, g_in449a, g_in449b;

CBreakerState g_breakerState;           // 0x739C60
bool g_fe_5A3759;                       // 0x5A3759

// 0x17DB20: state=ESI, slot on the stack, ret 4.
int __stdcall BreakerSlotShare(CBreakerState *state, int slot)
{
    CONV_STACK(slot);
    g_fp449();
    g_s449 = slot;
    g_s449 += state->m_04;
    state->m_08 = g_s449;
    return g_s449;
}

// 0x17DBE0: this=ECX, slot=EAX.
int CBreakerState::AwardTotal(int slot)
{
    g_s449 = slot << (int)this;
    g_fp449();
    return g_s449;
}

// 0x17DC40 (a=AL, b=CL, state=EDX) and 0x17DCA0 (a=EAX, mode=ECX, b=EDX): the real bodies.
__declspec(noinline) int BreakerKind(unsigned char a, unsigned char b, const CBreakerState *state)
{
    if (a & 1)
        return 4;
    if (state->m_4fa) {
        if (b & 1)
            return 4;
        if ((a & 4) && (b & 4))
            return 6;
        if ((a & 2) && (b & 2))
            return 5;
        return 9;
    }
    if (a & 4)
        return 6;
    return (a & 2) == 2 ? 5 : 9;
}
__declspec(noinline) int BreakerScale(int a, int mode, int b)
{
    int r = a + b;
    switch (mode) {
    case 4:
        r = (int)((float)r * 4.0f);
        break;
    case 2:
        r = (int)((float)r * 2.0f);
        break;
    case -2:
        r = (int)((float)r * 0.5f);
        break;
    }
    if (g_breakerState.m_override != -1)
        r = g_breakerState.m_override;
    return r;
}

// 0x17DEB0: slot=EAX, state=EBX; returns AL.
unsigned char BreakerPlayedCount(CBreakerState *state, int slot)
{
    int a = g_in449a;
    int b = g_in449b;
    g_s449 = slot;
    g_fp449();
    g_s449 = state->m_04 + a;
    g_s449 += state->m_08 + b;
    g_s449 += a;
    g_s449 += b;
    g_s449 += a ^ b;
    return (unsigned char)g_s449;
}
