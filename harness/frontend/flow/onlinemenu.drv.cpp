// Harness driver for src/frontend/flow/onlinemenu.cpp.
#include "frontend/onlineflowscreens.h"
#include "common/conv.h"
#include "common/pin.h"
#include "frontend/online/onlinefe.h"
#include "core/textbank.h"
#include "w4a_align.h"
#include "frontend/screenmgr.h"
#include "frontend/online/reportplayer.h"
#include "frontend/online/playerlist.h"
#include "frontend/online/lobbylist.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

void *volatile g_flowEscape[] = { &g_screenMgr, &g_menuFlow };

static void (*volatile g_clob)();
static volatile int g_sink[16];

// 0xA6140: this on the stack (ret 4).
bool CB3OnlineMenuPage::Activate()
{
    CONV_STACK_THIS();
    g_sink[1] = (int)this;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}

// 0xAB850: this=EAX.
bool OnlineFriendsActivate(void *screen)
{
    g_sink[2] = (int)screen;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}

// 0x977D0: persona=EAX, this and mode on the stack (ret 8).
bool CB3OnlineFeedbackPage::Activate(const unsigned short *persona, int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_sink[3] = (int)persona;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}
// 0xADFE0: all on the stack (ret 8).
bool __stdcall OnlineListOpenOn(void *list, const char *settings)
{
    CONV_STACK(list);
    CONV_STACK(settings);
    g_sink[4] = (int)list + (int)settings;
    W4A_NEEDS_ALIGNED();
    g_clob();
    return true;
}
// 0xA4900: all on the stack (ret 0xC).
bool CB3OnlineLobbySelectPage::Activate(int a, bool b)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    g_sink[5] = (int)this + a + b;
    g_clob();
    return true;
}
// 0xADD60 / 0xADEE0: this=EAX.
void CB3OnlinePlayersMenuPage::OnKeyboardDone() { g_sink[6] = (int)this; g_clob(); }
void CB3OnlinePlayersMenuPage::OnKeyboardCancel() { g_sink[7] = (int)this; g_clob(); }

void CB3OnlineMenuPage::Update() {}
void CB3OnlineMenuPage::Release() {}

// p346: OnMessage (0x6E730) callees.
int g_language;
const char *const g_onlineLocales[8] = { 0 };
extern "C" char g_buddyClientStorage[0x124];
char g_buddyClientStorage[0x124];
#pragma comment(linker, "/alternatename:?g_buddyClient@@3VCBuddyClient@@A=_g_buddyClientStorage")
void *volatile g_flow164Escape[] = { g_buddyClientStorage, &g_textBank };
#include "../../../src/cg1/string/unicode.cpp"
#include "common/utf8tables.h"
static void *volatile g_bdEsc[8];
// EA's non-LTCG buddy API (cdecl, pointer arguments escape).
extern "C" void BuddyApiPresenceDiff(BuddyApiRefT *ref, const char *password, const char *locale)
{ g_bdEsc[2] = ref; g_bdEsc[3] = (void *)password; g_bdEsc[4] = (void *)locale; g_clob(); }
extern "C" void BuddyApiPresence(BuddyApiRefT *ref, int state, int info, void *user, int flags)
{ g_bdEsc[2] = ref; g_bdEsc[5] = user; g_sink[14] = state + info + flags; g_clob(); }
PIN_FUNC(BuddyApiPresenceDiff);
PIN_FUNC(BuddyApiPresence);
// 0x1BDA40 CBuddyClient::SetStatusTexts: user=EAX, this=ECX, password and locale on the stack (ret 8).
struct CPin164 { void Touch(); };
void CPin164::Touch() { g_sink[15] = (int)this; g_clob(); }
typedef void (CPin164::*PFN_Touch164)();
PFN_Touch164 volatile g_pinTouch164 = &CPin164::Touch;
void CBuddyClient::SetStatusTexts(const char *user, const char *password, const char *locale)
{
    CONV_STACK(password);
    CONV_STACK(locale);
    g_sink[9] = (int)user;
    ((CPin164 *)this)->Touch();
    g_sink[8] = (int)password + (int)locale;
}

CB3OnlineMenuState g_state5B0;

void __stdcall OnlineMenuLobbiesResult(int result, CB3OnlineMenuState *state);
void __stdcall OnlineMenuReportResult(int result, CB3OnlineMenuState *state);
void OnlineMenuPlayersResult(int result, CB3OnlineMenuState *state);
void OnlineMenuResult(int result, CB3OnlineMenuState *state);

static __declspec(noinline) void ExtraCallerA(int b)
{
    g_sink[10] = b;
    OnlineFriendsActivate((void *)&g_sink[b]);
    g_sink[11] = b + 1;
    reinterpret_cast<CB3OnlineMenuPage *>(&g_screenMgr.m_onlineMenu)->Activate();
}
static __declspec(noinline) void ExtraCallerB(int b)
{
    g_sink[12] = b;
    reinterpret_cast<CB3OnlineMenuPage *>(&g_screenMgr.m_onlineMenu)->Activate();
    OnlineFriendsActivate((void *)&g_sink[b + 1]);
    g_sink[13] = b;
}

extern "C" __declspec(dllexport) void HarnessEntry(int sel, int b)
{
    CB3OnlineMenuState *s = &g_state5B0;
    switch (sel) {
    case 0: OnlineMenuLobbiesResult(b, s); break;
    case 1: OnlineMenuReportResult(b, s); break;
    case 2: ExtraCallerA(b); break;
    case 3: ExtraCallerB(b); break;
    case 4: OnlineMenuPlayersResult(b, s); break;
    case 5: OnlineMenuResult(b, s); break;
    default: s->CB3OnlineMenuState::OnMessage(sel - 10, 0, b, 0); break;     // virtual: no direct callers
    }
}
#include "training.state.cpp"
