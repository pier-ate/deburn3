// Harness driver for src/frontend/online/signin.cpp.
#include "frontend/online/signin.h"
#include "../fe_standins.h"
#include "online_globals.h"
#include "cg1/netconn.h"
#include "cg1/xnetlink.h"
#include "frontend/online/connecting.h"
#include "frontend/online/lobbypage.h"
#define ONL_ALIGNED_CALLEE
#define ONL_WIDGETMGR
#define ONL_CCC90
#define ONL_PROMPTTEXTS
#define ONL_LOBBY
#define ONL_POLL
#define ONL_SETUP_E2D80
#define ONL_SETTEXT_CAD00
// esc97: the game's classes. CCC90 is not W, SetPromptTexts and SetText 0xCAD00 are (CAD00's callers 0x74750 and
// 0x81320 pad for it). ShowAccountList is NEED through CAD00, so UpdateSessionStart pads for B3340 as in the game.
#define ONL_FAITHFUL_W
#define ONL_SETTEXT_ALIGN
#include "online_standins.h"

#include <xtl.h>
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
int g_language;
// g_textBank escapes too: 0xB34F0 reloads it after each store into the screen (the game's code takes its address).
void *volatile g_b34Esc[] = { &g_netSession, &g_frontEndShared, &g_textBank };
// 0xB3340 is decompiled now (src).
// 0x1B9480 CLobbyClient::Prepare: this=ECX, six stack arguments, ret 0x18; calls out.
bool CLobbyClient::Prepare(int port, void (*cbA)(void *), void *userA, void (*cbB)(void *),
                               void *userB, int language)
{
    CONV_STACK(port); CONV_STACK(cbA); CONV_STACK(userA); CONV_STACK(cbB); CONV_STACK(userB); CONV_STACK(language);
    ((COnlPinned *)this)->Touch();
    g_onlSink[1] = port + language;
    g_onlEsc3[0] = (void *)cbA; g_onlEsc3[1] = userA; g_onlEsc3[2] = (void *)cbB; g_onlEsc3[3] = userB;
    g_onlClob();
    return g_onlSink[1] != 0;
}
// 0xFC5D0 CNetSession::Prepare: this=EAX, a on the stack, ret 4; returns AL.
bool CNetSession::Prepare(int a)
{
    CONV_STACK(a);
    int n = m_numPlayers;
    bool act = m_active;
    g_onlClob();
    return act && a == n;
}
void NetSessionLobbyCallbackA(void *session) { g_onlSink[26] = (int)session; g_onlClob(); }
void NetSessionLobbyCallbackB(void *session) { g_onlSink[27] = (int)session; g_onlClob(); }
// Non-LTCG library stand-ins: pointers escape, scratch registers clobbered.
static void *volatile g_b34Ptr[4];
// 0x1CFF88 XLaunchNewImageA: __stdcall, ret 8.
DWORD WINAPI XLaunchNewImageA(LPCSTR path, PLAUNCH_DATA data)
{
    g_b34Ptr[0] = (void *)path; g_b34Ptr[1] = data; ((char *)data)[0] = ((char *)data)[1];
    g_onlClob();
    return 0;
}
PIN_FUNC(XLaunchNewImageA);
// 0x31AAD1 (XONLINE): __stdcall, ret 4.
extern "C" int __stdcall XOnlineTitleUpdate(int arg) { g_onlSink[2] = arg; g_onlClob(); return 0; }
PIN_FUNC(XOnlineTitleUpdate);
// 0x210CC0: cdecl, two arguments.
void SessionHelper_210CC0(int seq, int arg) { g_onlSink[3] = seq + arg; g_onlClob(); }
PIN_FUNC(SessionHelper_210CC0);
// 0x63B00: fade=EAX, result=ECX, flag=DL.
void FeStartScreenBack(CFrontEndShared *fade, int result, bool flag)
{
    // shaped like the real body (0x63B00 writes result and the flag byte into the fade, tests result < 3)
    char *self = (char *)fade;
    *(int *)(self + 0x1E8) = result;
    self[0x19FF] = flag;
    *(int *)(self + 0x1E4) = 4;
    *(int *)(self + 0x1DC) = g_onlSink[4];
    if (result < 3)
        *(int *)(self + 0x1EC) = g_onlSink[5];
    g_onlClob();
}
// Non-LTCG Live user helpers (cdecl): pointers escape, scratch registers clobbered.
int XlUserGetState(XlUserRefT *r) { g_b34Ptr[3] = r; g_onlClob(); return g_onlSink[6]; }
int XlUserGetError(XlUserRefT *r, int s) { g_b34Ptr[3] = r; g_onlClob(); return s + g_onlSink[7]; }
int XlUserGetMessage(XlUserRefT *r, int s) { g_b34Ptr[3] = r; g_onlClob(); return s + g_onlSink[8]; }
int XlUserMessageIndex(XlUserRefT *r, int v) { g_b34Ptr[3] = r; g_onlClob(); return v + g_onlSink[9]; }
PIN_FUNC(XlUserGetState);
PIN_FUNC(XlUserGetError);
PIN_FUNC(XlUserGetMessage);
PIN_FUNC(XlUserMessageIndex);
// 0x3EB0D0: the message table (filled by a dynamic initialiser, or LTCG folds it).
struct SOnlineMessage { int textId; int prompt; };
extern SOnlineMessage g_onlineMessages[];
static int InitMessages() { for (int i = 0; i < 16; i++) { g_onlineMessages[i].textId = 3 + i; g_onlineMessages[i].prompt = (i * 5) & 9; } return 0; }
static int g_onlineMsgInit = InitMessages();
// 0xB4350: this=EDI (0xB3C40 and 0xB34F0 are decompiled in src).
// 0xB4350 is decompiled now (src); its callees:
// 0xB4100 polls the pads (returns the character in EAX); 0xB3840 is tail-called.
extern "C" char g_xnetLinkStorage[0x100];
char g_xnetLinkStorage[0x100];
#pragma comment(linker, "/alternatename:?g_xnetLink@@3VCXNetLink@@A=_g_xnetLinkStorage")
void *volatile g_b34XEsc[] = { &g_xnetLink };
// 0x1B6750 CXNetLink::SendPassCode: this and passcode on the stack, ret 8.
bool CXNetLink::SendPassCode(const char *passcode)
{
    CONV_STACK_THIS();
    CONV_STACK(passcode);
    g_onlClob();
    g_onlSink[15] = (int)passcode + (int)this;
    return true;
}
// 0x1B6640 CXNetLink::SelectUser: this and gamertag on the stack, ret 8.
int CXNetLink::SelectUser(const char *gamertag)
{
    CONV_STACK_THIS();
    CONV_STACK(gamertag);
    g_onlClob();
    g_onlSink[16] = (int)gamertag + (int)this;
    return g_onlSink[16];
}
// 0xD5AD0 CB3PromptsComponent::Release (slot 1): this=ECX (kept).
// The real body is a leaf that never writes ECX, and the game pushes ECX after the call (0xB4350). esc84: a
// leaf stand-in using `this` as a shift count keeps this=ECX and ECX unclobbered (a plain leaf went to this=EAX).
void CB3PromptsComponent::Release() { g_onlSink[17] <<= (int)this; g_onlSink[18] = *(short *)((char *)this + 8); *((char *)this + 0xA) = 0; }
typedef void (CB3PromptsComponent::*PFN_B34Rel)();
PFN_B34Rel volatile g_b34PinRel = &CB3PromptsComponent::Release;
void CB3OnlineSignInPage::Release() {}
CB3OnlineSignInPage g_screen;

// The prompt callee holds an aligned local, so LTCG keeps the stack aligned in its callers; it needs
// two or more aligned callers (wave3-frontend-2 rule 4).
int AlignedCaller(unsigned kind)
{
    ONL_ALIGNED_FRAME();
    OnlineAskLeaveForDashboard();
    return OnlineMessageGroup(kind);
}
int AlignedCaller2(unsigned kind)
{
    ONL_ALIGNED_FRAME();
    FeSetPrompt(2, g_textBank->strings[kind], 0, false);     // another caller of SetPromptTexts
    OnlineAskLeaveForDashboard();
    return kind + 1;
}
// esc30: the aligned frame lives in its own helper (esc29). PollUserState is reached only from Update (0xB32CC,
// `mov ebx,this`), a realigning virtual: an aligned HarnessEntry calling it made it re-home `this`.
static __declspec(noinline) int AlignedHelper(unsigned kind)
{
    ONL_ALIGNED_FRAME();
    g_screen.UpdateSessionStart();
    g_screen.ShowAccountList();
    g_screen.UpdatePasscode();
    return AlignedCaller(kind) + AlignedCaller2(kind);
}
extern "C" __declspec(dllexport) int HarnessEntry(unsigned kind)
{
    CScreen *vs = &g_screen;
    vs->Update();
    g_screen.PollExitPrompt();
    g_screen.Activate();           // 0x6E361 (SignInLoginFailedResult), 0x6E62E
    return AlignedHelper(kind);
}

// ---- 0xB3340's callees ----
static void *volatile g_b34Esc2[4];
void CB3ScrollVSelectComponent::DoRelease() { ((COnlPinned *)this)->Touch(); g_onlSink[18] = 1; }
void CB3VOptionsSelectComponent::Release() { ((COnlPinned *)this)->Touch(); g_onlSink[19] = 1; }
// 0x1B64E0 CXNetLink::UpdateUsers: this=EDI (kept), list on the stack, ret 4.
bool CXNetLink::UpdateUsers(SXlUserList *list)
{
    CONV_STACK(list);
    char *p = (char *)this;
    g_b34Esc2[0] = list;
    g_onlClob();
    for (int i = 0; i < 4; i++) {
        g_onlClob();
        g_onlSink[20] += p[i];
    }
    g_onlSink[21] = p[5];
    return true;
}
// 0x210C80 XlUserSetState: cdecl, non-LTCG.
void XlUserSetState(XlUserRefT *r, int state) { g_b34Esc2[1] = r; g_onlSink[22] = state; g_onlClob(); }
PIN_FUNC(XlUserSetState);
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall B34Utf8Sink(int a, const char *src) { g_onlSink[24] += *src + a; }
PIN_FUNC(B34Utf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_b34Esc2[2] = dst;
    B34Utf8Sink(1, src);
    g_onlClob();
    g_onlSink[24] += size;
}

// 0x17BB0 CInput::GetPads: the real body (input/menuinput); p389_fron for 0xB34F0.
#include <string.h>
void CInput::GetPads(CPad *out[kNumPads], char player)
{
    if (player < 0) {
        for (char i = 0; i < kNumPads; i++)
            out[i] = &pads[i];
        return;
    }
    if (padAssigned[player]) {
        memset(out, 0, sizeof(CPad *) * kNumPads);
        out[padOfPlayer[player]] = &pads[padOfPlayer[player]];
        return;
    }
    for (char i = 0; i < kNumPads; i++)
        out[i] = &pads[i];
    for (char p = 0; p < kNumPlayers; p++) {
        if (padAssigned[p])
            out[padOfPlayer[p]] = 0;
    }
}
