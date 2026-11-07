// Harness driver for src/frontend/screens/C_vt_003ABEEC.cpp.
#define SS_GLOBALS
#define SS_POLL
#define SS_PLAY
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "screen_standins.h"
#include "game/eventrequest.h"
#include "score/scoremessage.h"
#include "game/racers.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "net/netvoice.h"
#include "frontend/online/onlinefe.h"
#include "common/align.h"

// 0xF0EA0 CB3VSelectComponent::Setup: this=ESI, flag=CL, eight stack arguments, ret 0x20. NEED in the game (its
// callers pad for it: alignscan), so 0x86D90 keeps an aligned frame (sub esp,0xc) around it (esc187).
bool CB3VSelectComponent::Setup(float x, float y, float itemH, float gap, CFeListPos *list,
                            CMenuItem *items, bool b1C, float width, bool flag)
{
    ALIGN_NEED();
    CONV_STACK(x); CONV_STACK(y); CONV_STACK(itemH); CONV_STACK(gap);
    CONV_STACK(list); CONV_STACK(items); CONV_STACK(b1C); CONV_STACK(width);
    g_ssSink[26] = 1 << flag;           // first use as a shift count: flag in ECX
    g_ssClob();
    char *p = (char *)this;
    g_ssSink[27] = p[8] + p[9];
    g_ssSink[28] = (int)(x + y + itemH + gap + width) + (int)list + (int)items + b1C;
    return true;
}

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
// esc329: re-escaped g_feFlag_55927E (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_eecEsc5[] = { &g_fe_5A3740, &g_feFlag_55927E };  // written elsewhere in the game
float          g_audioTime;                     // 0x004AE200
// g_netSession (0x00572980) has virtual members: raw storage.
extern "C" { char g_netSessionStorage[0x1000]; }
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
// 0xCBE40: this=ECX, flag=AL, five stack arguments, ret 0x14.
bool C_vt_003AB5A0::SetPromptTexts(int prompt, const unsigned short *text, const unsigned short *button1,
                                   const unsigned short *button2, int style, bool flag)
{
    CONV_STACK(prompt); CONV_STACK(text); CONV_STACK(button1); CONV_STACK(button2); CONV_STACK(style);
    g_e63Sink[2] = flag;
    ((CSsPinned *)this)->Touch();       // this=ECX as the game's thiscall
    g_e63Sink[1] = prompt + (int)text + (int)button1 + (int)button2 + style;
    return true;        // esc618: the game ends `mov al,1`
}
// 0x141440: this=EAX, calls out.
void CSfxPlayer::Func_141440() { g_e63Sink[3] = m_enabled; g_e63Clob(); }
// 0x17370 (this=ECX, leaf).
bool CB3Game::Is370() { return (int)current == g_e63Sink[4]; }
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
// 0x85F70 Activate: this=EBX, two stack args; called from a plain helper (callers 0x2A5D0, 0x67670, 0x6B5B0).
static volatile bool g_eecFlagA, g_eecFlagB;
static __declspec(noinline) void CallActivate() { g_screen.Activate(g_eecFlagA, g_eecFlagB); }
unsigned short *g_feTextHeap;
// esc312: re-escaped g_feTextHeap (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_eecEsc4[] = { &g_game.crashSetup2P, &g_textBank, &g_feTextHeap };
// 0x6FC90 CScreen::MakeCurrent: this and instant on the stack, ret 8.
bool CScreen::MakeCurrent(bool instant)
{
    CONV_STACK_THIS();
    CONV_STACK(instant);
    g_ssClob();
    g_ssSink[14] = instant + (int)this;
    return true;
}
// 0x589E0 FormatInt: value=EAX, dst/fmt on the stack, caller-pop; calls out.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_ssSink[24] = *value;
    g_ssSink[25] = (int)dst;
    g_ssSink[26] = (int)fmt;
    g_ssClob();
}
// 0x86D90's callers (0x85F70 realign16, 0x863F0 realign8) align for it: call it from a provider (esc187).
static __declspec(noinline) void Call86D90Aligned()
{
    ALIGN_PROVIDER();
    Func_86D90(&g_screen);
    Func_86E70(&g_screen);
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    Call86D90Aligned();
    s->Slot0();
    s->Slot1();
    Call86B50(&g_screen);
    CallActivate();
}
// Is370 has many callers in the game (thiscall, this=ECX): its address escapes so LTCG keeps that convention.
bool (CB3Game::*volatile g_eecIs370)() = &CB3Game::Is370;
#include "vehicle/netsnapshot.h"
CSnapSession *g_session;
void *volatile g_eecEsc2[] = { &g_session };

// ---- 0x86D90 / 0x86E70's callees ----
// 0xF1DB0 CB3VSelectComponent::Release: this=ECX.
void CB3VSelectComponent::Release() { ((CSsPinned *)this)->Touch(); g_ssSink[20] = 1; }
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
