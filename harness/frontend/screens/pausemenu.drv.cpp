// Harness driver for src/frontend/screens/pausemenu.cpp.
#define SS_GLOBALS
#define SS_POLL
#define SS_PLAY
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define OWN_g_netComms            // (b6x) config/inobject_keep.txt
#include "screen_standins.h"
#include "game/eventrequest.h"
#include "score/crashmessage.h"
#include "game/racers.h"
#include "frontend/online/lobbypage.h"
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
void *volatile g_eecEsc[] = { &g_pads, &g_padOfPlayer1 };
// 0x863F0 is the real body in src/frontend/screens/pausemenu.cpp; its callees and data:
#include "net/netsession.h"
#include "audio/soundmgr.h"
static void (*volatile g_e63Clob)();
static volatile int g_e63Sink[8];
CPromptButtons g_promptButtons[16];             // 0x003EBC98
int            g_buttonTextIds[10];             // 0x003EBC5C
// esc329: re-escaped g_frontEndShared.m_inGameMenu (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_eecEsc5[] = { &g_launchHostId, &g_frontEndShared.m_inGameMenu };  // written elsewhere in the game
// g_netSession (0x00572980) has virtual members: raw storage.
extern "C" { char g_netSessionStorage[0x1000]; }
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
// 0xCBE40: this=ECX, flag=AL, five stack arguments, ret 0x14.
bool CB3MessageBoxComponent::SetPromptTexts(int prompt, const unsigned short *text, const unsigned short *button1,
                                   const unsigned short *button2, int style, bool flag)
{
    CONV_STACK(prompt); CONV_STACK(text); CONV_STACK(button1); CONV_STACK(button2); CONV_STACK(style);
    g_e63Sink[2] = flag;
    ((CSsPinned *)this)->Touch();       // this=ECX as the game's thiscall
    g_e63Sink[1] = prompt + (int)text + (int)button1 + (int)button2 + style;
    return true;        // esc618: the game ends `mov al,1`
}
// 0x141440: this=EAX, calls out.
void CSfxPlayer::PlaySelect() { g_e63Sink[3] = m_inGame; g_e63Clob(); }
// 0x17370 (this=ECX, leaf).
bool CB3Game::IsInSeries() { return (int)current == g_e63Sink[4]; }
// 0x104720: this=EAX, calls out.
int CNetComms::CycleVoiceMode() { g_e63Sink[5] = (int)this; g_e63Clob(); return g_e63Sink[6]; }

// 0xCCC90 (this=ECX)
void CB3MessageBoxComponent::DoRelease() { ((CSsPinned *)this)->Touch(); g_ssSink[5] = 1; }
// 0x18E050: this=EAX, reason on the stack, ret 4.
void CRacer::Retire(int reason)
{
    CONV_STACK(reason);
    g_ssSink[6] = (int)this;
    g_ssClob();
    g_ssSink[7] = reason;
}
void *volatile g_raceStateEsc = &g_raceState;
CB3PausePage g_screen;
// 0x86B50: this is pushed by Update's tail (0x86D53).
static __declspec(noinline) void Call86B50(CB3PausePage *s) { s->UpdateEndSessionPrompt(0); }
// 0x85F70 Activate: this=EBX, two stack args; called from a plain helper (callers 0x2A5D0, 0x67670, 0x6B5B0).
static volatile bool g_eecFlagA, g_eecFlagB;
static __declspec(noinline) void CallActivate() { g_screen.Activate(g_eecFlagA, g_eecFlagB); }
// esc312: re-escaped g_frontEndShared.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_eecEsc4[] = { &g_game.splitScreenStage, &g_textBank, &g_frontEndShared.m_strings.m_next };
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
    BuildVoiceRow(&g_screen);
    ToggleOnlinePresence(&g_screen);
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    Call86D90Aligned();
    s->Update();
    s->Release();
    Call86B50(&g_screen);
    CallActivate();
}
// IsInSeries has many callers in the game (thiscall, this=ECX): its address escapes so LTCG keeps that convention.
bool (CB3Game::*volatile g_eecIs370)() = &CB3Game::IsInSeries;
#include "vehicle/snapshotbuffer.h"
void *volatile g_eecEsc2[] = { &g_session };

// ---- 0x86D90 / 0x86E70's callees ----
// 0xF1DB0 CB3VSelectComponent::Release: this=ECX.
void CB3VSelectComponent::Release() { ((CSsPinned *)this)->Touch(); g_ssSink[20] = 1; }
CNetComms g_netComms;
void *volatile g_eecEsc3[] = { &g_netComms, &g_buddyClient };
static void *volatile g_eecCrt[8];
// EA's voice module and buddy API (non-LTCG, cdecl; pointer arguments escape).
extern "C" int VoipLocal(VoipRefT *v) { g_eecCrt[0] = v; g_ssClob(); return g_ssSink[21]; }
extern "C" void BuddyApiPresenceDiff(BuddyApiRefT *ref, const char *password, const char *locale)
{ g_eecCrt[1] = ref; g_eecCrt[2] = (void *)password; g_eecCrt[3] = (void *)locale; g_ssClob(); }
extern "C" void BuddyApiPresence(BuddyApiRefT *ref, int state, int info, void *user, int flags)
{ g_eecCrt[1] = ref; g_eecCrt[4] = user; g_ssSink[22] = state + info + flags; g_ssClob(); }
PIN_FUNC(VoipLocal);
PIN_FUNC(BuddyApiPresenceDiff);
PIN_FUNC(BuddyApiPresence);
