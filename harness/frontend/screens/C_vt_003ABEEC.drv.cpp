// Harness driver for src/frontend/screens/C_vt_003ABEEC.cpp.
#define SS_GLOBALS
#define SS_POLL
#define SS_PLAY
#include "screen_standins.h"
#include "game/racers.h"
#include "frontend/online/screens_C_vt_003ABF34.h"

// The pad answer's handlers (not yet decompiled).
COnlinePlayerInput g_onlinePlayers[4];
signed char g_onlineActivePlayer;
void *volatile g_eecEsc[] = { &g_onlinePlayers, &g_onlineActivePlayer };
// 0x86800 / 0x86910: this on the stack, ret 4.
void C_vt_003ABEEC::Func_86800() { CONV_STACK_THIS(); g_ssSink[8] = (int)this; g_ssClob(); }
void C_vt_003ABEEC::Func_86910() { CONV_STACK_THIS(); g_ssSink[9] = (int)this; g_ssClob(); }
// 0x86A20: this=ESI (used twice after the opaque call).
void C_vt_003ABEEC::Func_86A20()
{
    g_ssClob();
    g_ssSink[13] = (int)this;
    g_ssClob2();
    g_ssSink[14] += (int)this;
}
// 0x863F0: this(screen)=ECX read first, player=EAX.
void Func_863F0(COnlinePlayerInput *player, C_vt_003ABEEC *screen)
{
    g_ssSink[12] = (int)player;
    g_ssSink[10] = g_ssSink[11] << (int)screen;
    g_ssClob();
}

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
