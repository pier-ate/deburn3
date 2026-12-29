// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/online/playerlist.cpp.
#include "core/inobject.h"
#include "frontend/online/playerlist.h"
#include "cg1/fenode.h"
#include "frontend/fedraw.h"
#define FE_STANDIN_PLAY
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_ALIGNED_CALLEE
#define ONL_FAITHFUL_W                  // esc97: the game's classes (CCC90 not W, SetPromptTexts W)
#define ONL_WIDGETS
#define ONL_SETUP_F0EA0
#define ONL_WIDGETMGR
#define ONL_CDDD0
#define ONL_POLL
#define ONL_CCC90
#define ONL_PROMPTTEXTS
#define ONL_FEFREE
#define ONL_REL_AB558
#define ONL_REL_AB4A8
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"
#include "common/align.h"
#include "frontend/onlineflowscreens.h"
#include "render/graphicsmgr.h"

// esc312: re-escaped g_frontEndShared.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_onlEscapeFr[] = { &g_numRecentPlayers, &g_frontEndShared.m_strings.m_next };
// 0xACB90 (LayoutTable) is the real body in src/frontend/online/playerlist.cpp; the globals and
// callbacks it uses:
#define g_sentFriendRequestTexture IN_OBJECT(g_carSlots, 0x600, int *)  // 0x00464618 (g_carSlots+0x600)
CFeUVRect g_iconRects[9];               // 0x005576B0
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
#define g_friendNames IN_OBJECT(g_netSession, 0x9970, char (*)[0x100])  // 0x0057C2F0 the friends' names
void *volatile g_onlEscapeIcon[] = { &g_sentFriendRequestTexture, g_iconRects, g_friendNames, &g_graphicsManager.m_fontSmall };   // esc576: &g_46469C dropped (escprune: 0xACB90 1472 -> 1463)
static volatile int g_onlSinkCell[4];
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_onlSinkCell[0] = 1; g_onlClob(); }   // 0x1C3750
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell) { g_onlSinkCell[1] = 1; g_onlClob(); }       // 0x1C4750
void DrawFeIcon(CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row) { g_onlSinkCell[2] = a + b; g_onlClob(); }       // 0x1C4320
void FeGetIconSize(CVec2 *out, int unused, CFeIconData *data) { g_onlSinkCell[3] = unused; g_onlClob(); }                   // 0x1C4A00
PIN_FUNC(DrawFeCellFitB);
PIN_FUNC(FeGetCellTextSize);
PIN_FUNC(DrawFeIcon);
PIN_FUNC(FeGetIconSize);
// 0xCD7F0: this=ECX, kept; calls out.
bool CB3OnScreenKeyboardComponent::Prepare() { ((COnlPinned *)this)->Touch(); g_onlSink[11] = 1; return true; }
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall Utf8Sink(int a, const char *src) { g_onlSink[12] += *src + a; }
PIN_FUNC(Utf8Sink);
static void *volatile g_utfEsc;
#define UTF8_REAL_XMM_CLOBBER
#include "cg1/string/utf8_real.h"     // esc186: the real leaf body (was Utf8Sink + g_onlClob)
void *volatile g_onlEscapeAC[] = { &g_widgetMgr.m_tableSelect.Raw<void *>(0x14) };

// 0xED140 CB3TableComponent::DoRelease: this=ECX, calls out.
void CB3TableComponent::DoRelease() { ((COnlPinned *)this)->Touch(); g_onlSink[29] = 3; }
// 0xECA20 CB3TableComponent::PrepareSplitBackground: this and four pointers on the stack (ret 0x14), calls out.
bool CB3TableComponent::PrepareSplitBackground(const CVec2 *a, const CVec2 *b, const CVec2 *c, const void *d)
{
    CONV_STACK_THIS(); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c); CONV_STACK(d);
    g_onlSink[0] = (int)a + (int)b + (int)c + (int)d;
    g_onlClob();
    return true;
}
// 0xED6C0 CB3TableComponent::FitToText: this on the stack (ret 4), calls out.
void CB3TableComponent::FitToText() { CONV_STACK_THIS(); ONL_ALIGNED_FRAME(); g_onlSink[1] = (int)m_panel; g_onlClob(); }

// 0x141440 CSfxPlayer::PlaySelect (this=EAX): the real body (src/audio/sfxplayer.cpp).
void CSfxPlayer::PlaySelect()
{
    if (!m_selectStarted) {
        m_selectStarted = true;
        if (m_inGame)
            Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
        else
            Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
    }
}

// 0xAB9C0's callees (not decompiled): state handlers that hold aligned objects.
// (UpdateKeyboard 0xABB90 is now the real body in src.)
extern "C" char g_buddyClientStorage[0x124];
char g_buddyClientStorage[0x124];
#pragma comment(linker, "/alternatename:?g_buddyClient@@3VCBuddyClient@@A=_g_buddyClientStorage")
void *volatile g_budEscape[] = { g_buddyClientStorage };
// Buddy library (EA, non-LTCG cdecl) and CBuddyClient pieces used by PollFriendRequestPrompt.
static const void *volatile g_budEsc;
extern "C" {
BuddyRosterT *BuddyApiFind(BuddyApiRefT *r, const char *n) { g_budEsc = n; g_onlSink[19] = (int)r; g_onlClob(); return (BuddyRosterT *)g_budEsc; }
int BuddyApiMute(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u)
{ g_budEsc = n; g_budEsc = u; g_onlSink[21] = (int)r + (int)cb; g_onlClob(); return g_onlSink[21]; }
void BuddyRosterFreeMsgs(BuddyRosterT *e, int m) { g_budEsc = e; g_onlSink[22] = m; g_onlClob(); }
int BuddyRosterIsAsked(BuddyRosterT *e) { g_budEsc = e; g_onlClob(); return g_onlSink[19]; }
int BuddyRosterIsFriend(BuddyRosterT *e) { g_budEsc = e; g_onlClob(); return g_onlSink[17]; }
int BuddyRosterIsMuted(BuddyRosterT *e) { g_budEsc = e; g_onlClob(); return g_onlSink[18]; }
int BuddyRosterAskedUs(BuddyRosterT *e) { g_budEsc = e; g_onlClob(); return g_onlSink[19] + 1; }
int BuddyRosterPresence(BuddyRosterT *e) { g_budEsc = e; g_onlClob(); return g_onlSink[19] + 2; }     // 0x211460
int BuddyApiAnswerFriend(BuddyApiRefT *r, const char *n, int m, BuddyRequestCallbackT cb, void *u)
{ g_budEsc = n; g_budEsc = u; g_onlSink[19] = (int)r + m + (int)cb; g_onlClob(); return g_onlSink[19]; }
}
int BuddyApiSendText(BuddyApiRefT *r, const char *n, const char *t, BuddyRequestCallbackT cb, void *u)
{ g_budEsc = n; g_budEsc = t; g_budEsc = u; g_onlSink[20] = (int)r + (int)cb; g_onlClob(); return g_onlSink[20]; }
PIN_FUNC(BuddyApiSendText);
PIN_FUNC(BuddyApiFind);
PIN_FUNC(BuddyApiMute);
PIN_FUNC(BuddyRosterFreeMsgs);
void BuddyMuteCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_onlClob(); g_onlSink[25] = error; }
void LobbyBlockMailDone(bool ok, void *user) { g_onlClob(); g_onlSink[24] = ok; }
PIN_FUNC(BuddyRosterIsAsked);
PIN_FUNC(BuddyRosterIsFriend);
PIN_FUNC(BuddyRosterIsMuted);
PIN_FUNC(BuddyRosterAskedUs);
PIN_FUNC(BuddyRosterPresence);
PIN_FUNC(BuddyApiAnswerFriend);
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
void SentMailCallback(bool online, int index, int mode, void *user) { g_onlClob(); g_onlSink[24] = index + mode; }
void (*volatile g_onlPinCb2)(bool, int, int, void *);
void BuddyAskFriendCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_onlClob(); g_onlSink[19] = error; }
// 0x141480 CSfxPlayer::PlayBack (this=EAX).
void CSfxPlayer::PlayBack() { g_onlSink[20] = m_selectStarted; g_onlClob(); }
// 0xFD660 CNetSession::IsGameOwner: this=ESI (kept), calls out.
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
bool CNetSession::IsGameOwner() { g_onlClob(); g_onlSink[16] = m_numPlayers; g_onlSink[15] = m_localPlayerId; return m_onlineStage; }
void CB3OnlinePlayersMenuPage::Release() {}
CB3OnlinePlayersMenuPage g_screenC0F0;


void AlignedCallerA(int n)
{
    ONL_ALIGNED_FRAME();
    g_screenC0F0.PollMailSent();
    g_screenC0F0.PollAddingFriend();
    g_screenC0F0.ShowPlayers();
}
void AlignedCallerB(int n)
{
    ONL_ALIGNED_FRAME();
    g_screenC0F0.PollMailSent();
    g_screenC0F0.PollAddingFriend();
    g_screenC0F0.ShowPlayers();
}
__declspec(noinline) void AlignedRest(int arg)
{
    ONL_ALIGNED_FRAME();
    CB3OnlinePlayersMenuPage *s = &g_screenC0F0;
    s->PollMailSent();
    s->ShowPlayers();
    s->PollAddingFriend();
    s->AddItem(arg, true, 0x4e);
    OnlinePlayersActivate(&g_screenC0F0);      // 0x6E7F6: this=EAX
    g_screenC0F0.OnKeyboardCancel();
    g_screenC0F0.OnKeyboardDone();
    // The lobby code takes the callbacks' addresses in aligned mode (R7c).
    ALIGN_TAKE(g_onlPinCb2 = &SentMailCallback);
    ALIGN_TAKE((g_alignTaken = (void *)&FriendAddedCallback, g_alignTaken = (void *)&FriendRevokedCallback));
}
// The state dispatcher (and so Func_AC170/UpdatePlayerMenu) is not in an aligned chain in the game.
__declspec(noinline) void PlainSlot()
{
    ((CB3OnlinePlayersMenuPage *)&g_screenC0F0)->CB3OnlinePlayersMenuPage::Update();
}
extern "C" __declspec(dllexport) void HarnessEntry(int arg)
{
    AlignedCallerA(arg);
    AlignedCallerB(arg);
    AlignedRest(arg);
    PlainSlot();
}
#include "frontend/online/lobbypage.h"
// p376: callees of UpdatePlayerList / UpdatePlayerMenu.
// 0x1BE5E0 CBuddyClient::AskFriend: the real body (src/cg1/online/buddyclient.cpp) over a stubbed library call.
extern "C" int BuddyApiAskFriend(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u)
{ g_budEsc = n; g_budEsc = u; g_onlSink[26] = (int)r + (int)cb; g_onlClob(); return g_onlSink[26]; }
PIN_FUNC(BuddyApiAskFriend);
int CBuddyClient::AskFriend(const char *name, BuddyDoneT done, void *user)
{
    m_askDone = done;
    m_askUser = user;
    return BuddyTranslateError(BuddyApiAskFriend(m_ref, name, BuddyAskFriendCallback, this));
}
// 0xD0120 CB3OnScreenKeyboardComponent::SetAllowableCharacters: this=ECX, value=EAX, tail-called; calls out.
void CB3OnScreenKeyboardComponent::SetAllowableCharacters(int value) { g_onlSink[27] = value; g_onlSink[28] = (int)this; g_onlClob(); }
