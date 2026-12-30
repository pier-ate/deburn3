// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/online/messagereply.cpp.
#include "frontend/online/messagereply.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_WIDGETMGR
#define ONL_POLL
#define ONL_CCC90
#define ONL_CDDD0
#define ONL_PROMPTTEXTS
#define ONL_ALIGNED_CALLEE
// esc96: CCC90 not W, SetPromptTexts W (the game's alignment classes). State3 0xB03B0 then saves EDI around Poll
// only and does not pad; Update 0xAF960 still counts 4 NEED callees (State0/State1/State4/PollPrompt) and realigns.
#define ONL_FAITHFUL_W
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"
#include "common/align.h"
#include "common/pin.h"
#include "frontend/menuflow.h"
#include "cg1/buddyclient.h"
#include "frontend/buddydisplay.h"

// g_menuFlow and g_buddyClient are members of bigger objects in the game: raw storage.
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_buddyClientStorage[0x124];
char g_buddyClientStorage[0x124];
#pragma comment(linker, "/alternatename:?g_buddyClient@@3VCBuddyClient@@A=_g_buddyClientStorage")
void *volatile g_abe14Escape[] = { g_menuFlowStorage, g_buddyClientStorage };

// Buddy library (EA, non-LTCG cdecl): pointer arguments escape.
static const void *volatile g_budEsc;
extern "C" {
int BuddyApiMute(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u)
{ g_budEsc = n; g_budEsc = u; g_onlSink[19] = (int)r + (int)cb; g_onlClob(); return g_onlSink[19]; }
int BuddyApiSendText(BuddyApiRefT *r, const char *n, const char *t, BuddyRequestCallbackT cb, void *u)
{ g_budEsc = n; g_budEsc = t; g_budEsc = u; g_onlSink[20] = (int)r + (int)cb; g_onlClob(); return g_onlSink[20]; }
void BuddyRosterFreeMsgs(BuddyRosterT *e, int m) { g_budEsc = e; g_onlSink[21] = m; g_onlClob(); }
BuddyRosterT *BuddyApiFind(BuddyApiRefT *r, const char *n) { g_budEsc = n; g_onlSink[22] = (int)r; g_onlClob(); return (BuddyRosterT *)g_budEsc; }
}
PIN_FUNC(BuddyApiMute);
PIN_FUNC(BuddyApiSendText);
PIN_FUNC(BuddyRosterFreeMsgs);
PIN_FUNC(BuddyApiFind);
// online/buddyclient 0x1BE3A0: error code (EAX) -> game error; a leaf that only touches EAX.
int BuddyTranslateError(int code)
{
    switch (code) {
    case 0:   return 0;
    case -1:  return 1;
    case -2:  return 2;
    case -3:  return 3;
    case -4:  return 4;
    case -5:  return 5;
    case -10: return 6;
    case -11: return 7;
    default:  return 0x12;
    }
}
void BuddySendCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_onlClob(); g_onlSink[23] = error; }
void BuddyMuteCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_onlClob(); g_onlSink[24] = error; }
// 0xBC490 CB3BuddyDisplayComponent::GetSelectedName: this=ECX, out on the stack, ret 4.
static char *volatile g_bc490Out;
bool CB3BuddyDisplayComponent::GetSelectedName(char *out)
{
    CONV_STACK(out);
    g_onlSink[25] = (int)this;
    g_bc490Out = out;
    out[0] = 0;
    g_onlClob();
    return true;
}

// 0xB03B0 State3 is a real function now (src). Its old pad (push ecx) came from a W CCC90 stand-in (esc96).
void CB3OnlineReadMailMenuPage::Release() {}    // 0x20CD0, the shared empty function
CB3OnlineReadMailMenuPage g_screen6DF4;
void (*volatile g_onlPinCb)(bool, void *);
void (*volatile g_onlPinCb2)(bool, int, int, void *);       // address taken by 0xB0270

// CloseKeyboard is called by a flow state (0x6CBA3) whose frame is aligned.
static void AlignedCaller1()
{
    ONL_ALIGNED_FRAME();
    g_screen6DF4.CloseKeyboard();
}
static void AlignedCaller2(int n)
{
    ONL_ALIGNED_FRAME();
    g_onlSink[6] = n;
    g_screen6DF4.CloseKeyboard();
    g_onlPinCb(n != 0, 0);
}
// 0xAF9E0 is called by a flow state (0x6CB71) with an unaligned frame (this=EBX stays direct).
// 0xAF7B0 is called by the flow state 0x6C920 (push 0x560184).
static __declspec(noinline) bool CallActivate() { return g_screen6DF4.Activate(); }
static __declspec(noinline) void CallSendEnteredText() { g_screen6DF4.SendEnteredText(); }
static __declspec(noinline) void AlignedEntry(int n)
{
    ONL_ALIGNED_FRAME();
    CScreen *s = &g_screen6DF4;
    s->Update();
    if (n == 1)
        AlignedCaller1();
    else
        AlignedCaller2(n);
    // 0xB0270 takes the callback's address in aligned mode (R7c).
    ALIGN_TAKE(g_onlPinCb = &MailBanBuddyCallback);
    ALIGN_TAKE(g_onlPinCb2 = &SentMailCallback);
}
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    AlignedEntry(n);
    CallSendEnteredText();
    g_onlSink[0] = CallActivate();
}
