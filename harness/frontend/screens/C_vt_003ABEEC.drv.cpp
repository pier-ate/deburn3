// Harness driver for src/frontend/screens/C_vt_003ABEEC.cpp.
#define SS_GLOBALS
#define SS_POLL
#define SS_PLAY
#include "screen_standins.h"
#include "game/racers.h"

void C_vt_003ABEEC::Slot0() { g_ssClob(); }
// 0xCCC90 (this=ECX)
void C_vt_003AB5A0::Func_CCC90() { ((CSsPinned *)this)->Touch(); g_ssSink[5] = 1; }
// 0x18E050: this=EAX, reason on the stack, ret 4.
void CRacer::Retire(int reason)
{
    CONV_STACK(reason);
    g_ssSink[6] = (int)this;
    g_ssClob();
    g_ssSink[7] = reason;
}
CRaceState g_raceState;
void *volatile g_raceStateEsc = &g_raceState;
C_vt_003ABEEC g_screen;
// 0x86B50: this is pushed by Slot0's tail (0x86D53).
static __declspec(noinline) void Call86B50(C_vt_003ABEEC *s) { s->Func_86B50(0); }
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
    Call86B50(&g_screen);
}
