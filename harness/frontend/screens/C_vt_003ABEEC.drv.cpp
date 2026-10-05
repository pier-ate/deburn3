// Harness driver for src/frontend/screens/C_vt_003ABEEC.cpp.
#define SS_GLOBALS
#define SS_POLL
#define SS_PLAY
#define SS_F0EA0
#include "screen_standins.h"
#include "game/racers.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "net/netvoice.h"
#include "frontend/online/onlinefe.h"

// The pad answer's handlers (not yet decompiled).
COnlinePlayerInput g_onlinePlayers[4];
signed char g_onlineActivePlayer;
void *volatile g_eecEsc[] = { &g_onlinePlayers, &g_onlineActivePlayer };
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
    Func_86D90(&g_screen);
    Func_86E70(&g_screen);
    s->Slot0();
    s->Slot1();
    Call86B50(&g_screen);
}
#include "vehicle/netsnapshot.h"
CSnapSession *g_session;
void *volatile g_eecEsc2[] = { &g_session };

// ---- 0x86D90 / 0x86E70's callees ----
// 0xF1DB0 C_vt_003AB558::Release: this=ECX.
void C_vt_003AB558::Release() { ((CSsPinned *)this)->Touch(); g_ssSink[20] = 1; }
CNetComms g_netComms;
CBuddyClient g_buddyClient;
void *volatile g_eecEsc3[] = { &g_netComms, &g_buddyClient };
static void *volatile g_eecCrt[8];
// EA's voice module and buddy API (non-LTCG, cdecl; pointer arguments escape).
extern "C" int VoipLocal(VoipRefT *v) { g_eecCrt[0] = v; g_ssClob(); return g_ssSink[21]; }
extern "C" void BuddyApiLogin(BuddyApiRefT *ref, const char *password, const char *locale)
{ g_eecCrt[1] = ref; g_eecCrt[2] = (void *)password; g_eecCrt[3] = (void *)locale; g_ssClob(); }
extern "C" void BuddyApiPresence(BuddyApiRefT *ref, int state, int info, void *user, int flags)
{ g_eecCrt[1] = ref; g_eecCrt[4] = user; g_ssSink[22] = state + info + flags; g_ssClob(); }
PIN_FUNC(VoipLocal);
PIN_FUNC(BuddyApiLogin);
PIN_FUNC(BuddyApiPresence);
