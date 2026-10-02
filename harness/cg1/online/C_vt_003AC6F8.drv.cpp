// Harness driver for src/cg1/online/C_vt_003AC6F8.cpp (the lobby client's small slots).
#include <string.h>
#include "cg1/lobbyclient.h"
#include "common/pin.h"

static void (*volatile g_lib)(int);
static volatile int g_libSink;

// EA's online library and the CRT: cdecl outside LTCG (pinned, clobbering scratch registers).
extern "C" {
int  TagFieldSetNumber(char *buf, int size, const char *tag, int value) { g_lib(9); buf[size] = *tag; return value; }
int  TagFieldSetString(char *buf, int size, const char *tag, const char *value) { g_lib(10); buf[size] = *tag; return *value; }
int  LobbyApiSend(LobbyApiRefT *lobby, int command, const char *record, LobbyCallbackT cb, void *user) { g_lib(12); return (int)lobby + command + *record + (int)cb + (int)user; }
const char *TagFieldFind(const char *record, const char *tag) { g_lib(13); return record + *tag; }
int  TagFieldGetNumber(const char *field, int defval) { g_lib(14); return *field + defval; }
void LobbyApiDestroySession(void *session) { g_lib((int)session + 15); }
void LobbyApiLogout(LobbyApiRefT *lobby, int flags) { g_lib((int)lobby + flags); }
void LobbyApiSetPlayInfo(char *info, const char *record) { g_lib(16); *info = *record; }
void LobbyApiCancel(void *request) { g_lib((int)request + 17); }
int  _stricmp(const char *a, const char *b) { g_lib(18); return *a - *b; }
}
PIN_FUNC(TagFieldSetNumber);
PIN_FUNC(TagFieldSetString);
PIN_FUNC(LobbyApiSend);
PIN_FUNC(TagFieldFind);
PIN_FUNC(TagFieldGetNumber);
PIN_FUNC(LobbyApiDestroySession);
PIN_FUNC(LobbyApiLogout);
PIN_FUNC(LobbyApiSetPlayInfo);
PIN_FUNC(LobbyApiCancel);
PIN_FUNC(_stricmp);

// Callbacks and hooks the library calls (address taken in the game).
PIN_FUNC(DirtyMemFree);
PIN_FUNC(DirtyMemAlloc);
PIN_FUNC(LobbyPlayCallback);
PIN_FUNC(LobbyCountCallback);
PIN_FUNC(LobbyEntryIsBuddy);
PIN_FUNC(LobbyCompareEntries);

void *(*g_onlineAlloc)(int size, int flags);
void  (*g_onlineFree)(void *mem);
char *g_lobbyRecord;
char  g_lobbyPlayInfo[0x100];
int   g_lobbyMsgCount;
char  g_lobbyMsgs[10][0x80];
void *volatile harness_escape_lobby[] = {&g_onlineAlloc, &g_onlineFree, &g_lobbyRecord, g_lobbyPlayInfo,
    &g_lobbyMsgCount, g_lobbyMsgs};

void LobbyIgnoreCallback(LobbyApiRefT *, int, void *) {}
void LobbyOnlineCallback(LobbyApiRefT *lobby, int event, void *user) { g_lib(event + 30); }
void LobbyGameCallback(LobbyApiRefT *lobby, int event, void *user) { g_lib(event + 21); }

// 0x1BCA20: code=ECX; touches only EAX/ECX (callers keep EDX live across it).
static volatile int g_errBase;
int LobbyTranslateError(int code) { return g_errBase >> code; }

// The slots this TU doesn't define.
#define LOBBY_V(n) void CLobbyClient::Vfn##n() { g_lib(100 + 1##n - 100); }
LOBBY_V(01) LOBBY_V(02) LOBBY_V(04) LOBBY_V(05) LOBBY_V(07) LOBBY_V(08) LOBBY_V(10) LOBBY_V(11)
LOBBY_V(12) LOBBY_V(13) LOBBY_V(14) LOBBY_V(15) LOBBY_V(16) LOBBY_V(17) LOBBY_V(18) LOBBY_V(19)
LOBBY_V(28) LOBBY_V(37) LOBBY_V(38) LOBBY_V(39) LOBBY_V(42) LOBBY_V(43) LOBBY_V(44) LOBBY_V(45)
LOBBY_V(46) LOBBY_V(47) LOBBY_V(48) LOBBY_V(50)
int CLobbyClient::GetRequestStatus() { g_lib(3); return m_error ? m_error : m_busy; }

CLobbyClient g_lobbyClient;

extern "C" __declspec(dllexport) int HarnessEntry(CLobbyClient *c, char *buf, char **text, int *size, int a, int b)
{
    int r = 0;
    c->Reset(0);
    r += c->GetGameCount(a);
    r += c->Logout();
    r += c->AbortRequest();
    r += c->GetErrorText(buf);
    r += c->GetRequestStatus2(a, b);
    if (c->IsLoggedIn()) r++;
    r += c->GetUserId();
    c->StartGame();
    if (c->IsGameRanked()) r++;
    c->ClearGameRanked();
    if (c->PopMessage(text, size, a)) r++;
    r += c->GetHostPlayerId();
    r += c->GetOwnPlayerId();
    c->FindUserByMail(buf);
    c->FindUserByName(buf);
    if (c->SetPresenceCallback(a, b)) r++;
    r += (int)c->GetGameList();
    c->QueryOnline(buf, a, b);
    r += (int)c->GetRoom(a);
    if (c->IsGameOwner()) r++;
    if (c->SetBuddyCallback(a, b)) r++;
    r += (int)c->GetRoomInfo();
    if (c->IsConnected()) r++;
    g_lobbyClient.CancelRequest();
    r += g_lobbyClient.GetFreeSlots();
    return r;
}
