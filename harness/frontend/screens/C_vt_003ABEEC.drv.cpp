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
// 0x863F0 is the real body in src/frontend/screens/C_vt_003ABEEC.cpp; its callees and data:
#include "net/netsession_min.h"
#include "audio/soundmgr.h"
static void (*volatile g_e63Clob)();
static volatile int g_e63Sink[8];
CPromptButtons g_promptButtons[16];             // 0x003EBC98
int            g_buttonTextIds[10];             // 0x003EBC5C
int            g_fe_5A3740;                     // 0x005A3740
float          g_audioTime;                     // 0x004AE200
// g_netSession (0x00572980) has virtual members: raw storage.
extern "C" { char g_netSessionStorage[0x1000]; }
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
// 0xCBE40: this=ECX, flag=AL, five stack arguments, ret 0x14.
void C_vt_003AB5A0::SetPromptTexts(int prompt, const unsigned short *text, const unsigned short *button1,
                                   const unsigned short *button2, int style, bool flag)
{
    CONV_STACK(prompt); CONV_STACK(text); CONV_STACK(button1); CONV_STACK(button2); CONV_STACK(style);
    g_e63Sink[0] = (int)this;
    g_e63Sink[1] = prompt + (int)text + (int)button1 + (int)button2 + style;
    g_e63Sink[2] = flag;
    g_e63Clob();
}
// 0x141440: this=EAX, calls out.
void CSfxPlayer::Func_141440() { g_e63Sink[3] = m_enabled; g_e63Clob(); }
// 0x17370 (this=ECX, leaf).
bool CRaceObj::Is370() { return (int)current == g_e63Sink[4]; }
// 0x104720: this=EAX, calls out.
int CNetComms::CycleVoiceMode() { g_e63Sink[5] = (int)this; g_e63Clob(); return g_e63Sink[6]; }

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
