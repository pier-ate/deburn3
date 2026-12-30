// Stand-ins for 0xA76D0 / 0xA7A00 (online/lobbyroom): the lobby list library, the lobby enumeration
// callbacks, the buddy AskFriend call and a few widget calls.
#include "frontend/online/lobbyroom.h"
#include "frontend/online/lobbypage.h"
#include "frontend/widgetmgr.h"
#include "cg1/lobbyclient.h"
#include "cg1/buddyclient.h"
#include "common/pin.h"
#include "core/conv.h"
static void (*volatile g_l76Clob)();
static volatile int g_l76Sink[16];
static const void *volatile g_l76Esc;
void *volatile g_l76Escape[] = { &g_frontEndShared.m_selected };
extern "C" {
int  LobbyListUpdate(void *list) { g_l76Esc = list; g_l76Clob(); return g_l76Sink[0]; }
int  LobbyListCount(void *list) { g_l76Esc = list; g_l76Clob(); return g_l76Sink[1]; }
}
PIN_FUNC(LobbyListUpdate);
PIN_FUNC(LobbyListCount);
// 0x1BB5B0 (this=ECX, ret 0x10) and 0x1BB4B0 (slot 17, ret 0xC): enumerate through the callback.
int CLobbyClient::ForAllPlayersInLobby(int first, int last, LobbyPlayerListCb cb, void *ctx)
{
    g_l76Sink[10] = (int)this;
    CONV_STACK(first); CONV_STACK(last); CONV_STACK(cb); CONV_STACK(ctx);
    g_l76Esc = (void *)cb; g_l76Esc = ctx;
    g_l76Sink[2] = first + last + (int)this;
    g_l76Clob();
    return g_l76Sink[3];
}
typedef int (CLobbyClient::*PFN_L76ListPlayers)(int, int, LobbyPlayerListCb, void *);
PIN_METHOD(CLobbyClient, ForAllPlayersInLobby, PFN_L76ListPlayers);
int CLobbyClient::GetPlayerInLobby(int index, PlayerListCb cb, void *ctx)
{
    g_l76Sink[11] = (int)this;
    CONV_STACK(index); CONV_STACK(cb); CONV_STACK(ctx);
    g_l76Esc = (void *)cb; g_l76Esc = ctx;
    g_l76Sink[4] = index + (int)this;
    g_l76Clob();
    return g_l76Sink[5];
}
// 0x1BE5E0 CBuddyClient::AskFriend: the real body over a stubbed library call.
extern "C" int BuddyApiAskFriend(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u)
{ g_l76Esc = n; g_l76Esc = u; g_l76Sink[6] = (int)r + (int)cb; g_l76Clob(); return g_l76Sink[6]; }
PIN_FUNC(BuddyApiAskFriend);
void BuddyAskFriendCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_l76Clob(); g_l76Sink[7] = error; }
int CBuddyClient::AskFriend(const char *name, BuddyDoneT done, void *user)
{
    m_askDone = done;
    m_askUser = user;
    return BuddyTranslateError(BuddyApiAskFriend(m_ref, name, BuddyAskFriendCallback, this));
}
// 0xD0120 CB3OnScreenKeyboardComponent::SetAllowableCharacters: this=ECX, value=EAX, tail-called; calls out.
void CB3OnScreenKeyboardComponent::SetAllowableCharacters(int value) { g_l76Sink[8] = value; g_l76Sink[9] = (int)this; g_l76Clob(); }
// 0xD5AD0 CB3PromptsComponent::Release: this=ECX and kept; the real body is a loop that clobbers EAX/EDX.
void CB3PromptsComponent::Release()
{
    g_l76Sink[12] = 1 << (int)this;
    g_l76Sink[13] = g_l76Sink[14] / g_l76Sink[15];
}
