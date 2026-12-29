// Harness driver for src/cg1/online/lobbyclient.cpp (the lobby client's small slots).
#include <stdio.h>
#include <string.h>
#include "cg1/lobbyclient.h"
#include "eaonline/lobbygame.h"
#include "common/pin.h"
#include "core/conv.h"
#include "cg1/netconn.h"
#include "cg1/netclock.h"

static void (*volatile g_lib)(int);
static volatile int g_libSink;
static const void *volatile g_escape;
#define ESC(p) (g_escape = (const void *)(p))

// EA's online library and the CRT: cdecl outside LTCG (pinned, clobbering scratch registers).
extern "C" {
extern const char LobbySessionMessages[4] = { 1 };      // q27x: the EA SDK's (built without /GL)
int  TagFieldSetNumber(char *buf, int size, const char *tag, int value) { g_lib(9); buf[size] = *tag; return value; }
int  TagFieldSetString(char *buf, int size, const char *tag, const char *value) { g_lib(10); buf[size] = *tag; return *value; }
int  LobbyApiRequest(LobbyApiRefT *lobby, int command, const char *record, LobbyCallbackT cb, void *user) { g_lib(12); return (int)lobby + command + *record + (int)cb + (int)user; }
const char *TagFieldFind(const char *record, const char *tag) { g_lib(13); return record + *tag; }
int  TagFieldGetNumber(const char *field, int defval) { g_lib(14); return *field + defval; }
void LobbyApiDestroySession(void *session) { g_lib((int)session + 15); }
void LobbyApiDisconnect(LobbyApiRefT *lobby, int flags) { g_lib((int)lobby + flags); }
void LobbyApiSetPlayInfo(LobbyApiGameT *info, const char *record) { g_lib(16); *(char *)info = *record; }
void LobbyApiCancel(void *request) { ESC(*(int *)((char *)request + 0x18)); }   // 0x1B35F0 is a leaf getter
int  _stricmp(const char *a, const char *b) { g_lib(18); return *a - *b; }
int  NetConnStatus(int selector, void *buf, int size) { g_lib(selector); return size + (int)buf; }
int  TagFieldGetString(const char *field, char *buf, int size, const char *def) { g_lib(size); buf[size] = *def; return *field; }
LobbyInfoT *LobbyApiGetInfo(LobbyApiRefT *lobby, int tag) { g_lib(tag); return (LobbyInfoT *)lobby; }
void LobbyApiCloseList(LobbyApiRefT *lobby, int kind, void *handle) { g_lib(kind + (int)lobby); g_lib((int)handle); }
void LobbyApiDelHandler(LobbyApiRefT *lobby, int id) { g_lib(id + (int)lobby); }
void LobbyApiDestroy(LobbyApiRefT *lobby) { g_lib((int)lobby + 19); }
void LobbyTrackerFree(void *p) { g_lib((int)p + 20); }
int  LobbyListUpdate(void *list) { g_lib(31); return *(int *)list; }
void *LobbyListGet(void *list, int index) { ESC(list); g_lib(index + 45); return (void *)g_escape; }
int  LobbyListCount(void *list) { g_lib(32); return *(int *)list; }
int  _snprintf(char *buf, size_t n, const char *fmt, ...) { ESC(buf); ESC(fmt); g_lib((int)n); buf[0] = *fmt; return 0; }
int  sprintf(char *buf, const char *fmt, ...) { ESC(buf); ESC(fmt); g_lib(40); buf[0] = *fmt; return 0; }
void LobbySessionGetInfo(void *session, SSessionError *out) { ESC(session); ESC(out); g_lib(41); out->m_w[3] = 7; }
int  LobbySessionGetState(void *session) { ESC(session); g_lib(42); return (int)g_escape; }
int  LobbySessionSend(void *session, int id, const char *record, LobbySessionCallbackT cb, void *user) { ESC(record); ESC(user); g_lib(id + (int)cb); return (int)session; }
int  LobbyListChange(void *list, int advance) { ESC(list); g_lib(advance + 43); return (int)g_escape; }
int  LobbyRequestGetId(void *request) { ESC(request); g_lib(44); return (int)g_escape; }
int  TagFieldSetFlags(char *buf, int size, const char *tag, unsigned value) { g_lib(50); buf[size] = *tag; return value; }
void LobbyListSetFilter(void *list, int a, int b, LobbyListFilterT filter) { ESC(list); g_lib(a + b + (int)filter); }
int atoi(const char *s) { g_lib(33); return *s; }
char *strtok(char *s, const char *d) { g_lib(34); return s + *d; }
char *strncpy(char *d, const char *s, size_t n) { ESC(d); ESC(s); g_lib((int)n); d[0] = *s; return d; }
void LobbyApiUpdate(LobbyApiRefT *lobby) { ESC(lobby); g_lib(70); }
void *LobbySessionCreate(LobbyApiRefT *lobby, const char *name) { ESC(lobby); ESC(name); g_lib(71); return (void *)g_escape; }
int  LobbySessionGetResult(void *session, int id) { ESC(session); g_lib(id + 72); return (int)g_escape; }
void LobbySessionTransition(void *session, int kind, int flags, void *user) { ESC(session); ESC(user); g_lib(kind + flags); }
void *LobbyTrackerCreate(LobbyApiRefT *lobby, int kind) { ESC(lobby); g_lib(kind + 80); return (void *)g_escape; }
int  LobbyTrackerGetRows(void *tracker) { ESC(tracker); g_lib(81); return (int)g_escape; }
void LobbyTrackerReset(void *tracker) { ESC(tracker); g_lib(82); }
void LobbyTrackerSetView(void *tracker, const char *kind) { ESC(tracker); ESC(kind); g_lib(83); }
void *LobbyApiOpenList(LobbyApiRefT *lobby, int kind, int a, int b) { ESC(lobby); g_lib(kind + a + b); return (void *)g_escape; }
void LobbyListClear(void *list) { ESC(list); g_lib(84); }
LobbyApiRefT *LobbyApiCreate(char *tags, int a, int b) { ESC(tags); g_lib(a + b + 90); return (LobbyApiRefT *)g_escape; }
void *LobbyApiSetHandler(LobbyApiRefT *lobby, int kind, LobbyCallbackT cb, void *user) { ESC(lobby); ESC(user); g_lib(kind + (int)cb); return (void *)g_escape; }
void LobbyListSetSort(void *list, int a, int b, int (*cmp)(void *, void *, const char *, const char *)) { ESC(list); g_lib(a + b + (int)cmp); }
void LobbyListDirty(void *list, int mode) { ESC(list); g_lib(mode + 91); }
const char *LobbyGetMachineId() { g_lib(92); return (const char *)g_escape; }
int  LobbyTrackerGetStatus(void *op, int which) { ESC(op); g_lib(which + 73); return (int)g_escape; }
}
const char *SocketInAddrGetText(unsigned a) { g_lib(6); return (const char *)a + g_libSink; }
PIN_FUNC(SocketInAddrGetText);
PIN_FUNC(NetConnStatus);
PIN_FUNC(TagFieldSetFlags);
PIN_FUNC(LobbyListSetFilter);
PIN_FUNC(LobbyPushCallback);
PIN_FUNC(LobbyDiscCallback);
PIN_FUNC(TagFieldGetString);
PIN_FUNC(LobbyApiGetInfo);
PIN_FUNC(LobbyApiCloseList);
PIN_FUNC(LobbyApiDelHandler);
PIN_FUNC(LobbyApiDestroy);
PIN_FUNC(LobbyTrackerFree);
PIN_FUNC(LobbyListUpdate);
PIN_FUNC(LobbyListCount);
PIN_FUNC(LobbyListGet);
PIN_FUNC(atoi);
PIN_FUNC(strtok);
PIN_FUNC(strncpy);
PIN_FUNC(LobbyApiUpdate);
PIN_FUNC(LobbySessionCreate);
PIN_FUNC(LobbySessionGetResult);
PIN_FUNC(LobbySessionTransition);
PIN_FUNC(LobbyTrackerGetStatus);
PIN_FUNC(LobbyTrackerCreate);
PIN_FUNC(LobbyTrackerGetRows);
PIN_FUNC(LobbyTrackerReset);
PIN_FUNC(LobbyTrackerSetView);
PIN_FUNC(LobbyApiOpenList);
PIN_FUNC(LobbyListClear);
PIN_FUNC(LobbyApiCreate);
PIN_FUNC(LobbyApiSetHandler);
PIN_FUNC(LobbyListSetSort);
PIN_FUNC(LobbyListDirty);
PIN_FUNC(LobbyGetMachineId);
PIN_FUNC(LobbyLoginCallback);
PIN_FUNC(LobbyOptsCallback);
PIN_FUNC(TagFieldSetNumber);
PIN_FUNC(TagFieldSetString);
PIN_FUNC(LobbyApiRequest);
PIN_FUNC(TagFieldFind);
PIN_FUNC(TagFieldGetNumber);
PIN_FUNC(LobbyApiDestroySession);
PIN_FUNC(LobbyApiDisconnect);
PIN_FUNC(LobbyApiSetPlayInfo);
PIN_FUNC(LobbyApiCancel);
PIN_FUNC(_stricmp);
void LobbyStateCallback(int a, int b, int status, CLobbyClient *client);
PIN_FUNC(_snprintf);
PIN_FUNC(sprintf);
PIN_FUNC(LobbySessionGetInfo);
PIN_FUNC(LobbySessionGetState);
PIN_FUNC(LobbySessionSend);
PIN_FUNC(LobbyListChange);
PIN_FUNC(LobbyRequestGetId);
PIN_FUNC(LobbyIdentCallback);
PIN_FUNC(LobbyNewCallback);
PIN_FUNC(LobbySessionCallback);
PIN_FUNC(LobbyStateCallback);

// Callbacks and hooks the library calls (address taken in the game).
PIN_FUNC(DirtyMemFree);
PIN_FUNC(DirtyMemAlloc);
PIN_FUNC(LobbyPlayCallback);
static volatile int g_traceSink;
__declspec(noinline) void LobbyEventTrace(LobbyApiRefT *lobby, const SLobbyEvent *ev) { g_traceSink = (int)lobby; }   // 0x20CD0 (empty in the game)
PIN_FUNC(LobbyEventTrace);
PIN_FUNC(LobbyMsgCallback);
PIN_FUNC(LobbyCountCallback);
PIN_FUNC(LobbyRoomCallback);
PIN_FUNC(LobbyJoinCallback);
PIN_FUNC(LobbyOnlineCallback);
PIN_FUNC(LobbyRoomHasFlag8);
PIN_FUNC(LobbyCompareEntries);

// Vtable slots 13, 37, 39, 45 and 48 are address-taken in the game, so they keep thiscall.
typedef void (CLobbyClient::*PFN_Void0)();
typedef void (CLobbyClient::*PFN_ListBuddies)(CLobbyClient::BuddyListCb, void *);
typedef void (CLobbyClient::*PFN_RequestNews)(int, CLobbyClient::NewsHookT, int);
typedef bool (CLobbyClient::*PFN_SendChat)(const char *);
typedef void (CLobbyClient::*PFN_GameInfo)(struct SLobbyGameInfo *);
PIN_METHOD(CLobbyClient, LeaveCurrentGame, PFN_Void0);
typedef bool (CLobbyClient::*PFN_Open)(int, void (*)(void *), void *, void (*)(void *), void *, int);
PIN_METHOD(CLobbyClient, Prepare, PFN_Open);
PIN_METHOD(CLobbyClient, ForAllLobbys, PFN_ListBuddies);
PIN_METHOD(CLobbyClient, RequestNews, PFN_RequestNews);
PIN_METHOD(CLobbyClient, SendChat, PFN_SendChat);
typedef void (CLobbyClient::*PFN_QueryPlayers)(int, int, int, int, CLobbyClient::PlayerCallback, void *);
PIN_METHOD(CLobbyClient, ForAllPlayers, PFN_QueryPlayers);
PIN_METHOD(CLobbyClient, GetGameInfo, PFN_GameInfo);
typedef int (CLobbyClient::*PFN_UpdateState)();
typedef int (CLobbyClient::*PFN_OpenSession)(const char *, int);
typedef int (CLobbyClient::*PFN_ListPlayers)(int, int, LobbyPlayerListCb, void *);
typedef void (CLobbyClient::*PFN_SendBytes)(const char *, int);
typedef int (CLobbyClient::*PFN_SelectRoom)(int);
typedef void (CLobbyClient::*PFN_SetParams)(const SLobbyGameParams *);
typedef int (CLobbyClient::*PFN_GetParams)(SLobbyGameParams *);
typedef void (CLobbyClient::*PFN_Kick)(const void *, int);
PIN_METHOD(CLobbyClient, Update, PFN_UpdateState);
PIN_METHOD(CLobbyClient, ConnectToServer, PFN_OpenSession);
PIN_METHOD(CLobbyClient, ForAllPlayersInLobby, PFN_ListPlayers);
PIN_METHOD(CLobbyClient, SendBytesChat, PFN_SendBytes);
PIN_METHOD(CLobbyClient, SelectRoom, PFN_SelectRoom);
PIN_METHOD(CLobbyClient, SetGameParams, PFN_SetParams);
PIN_METHOD(CLobbyClient, GetGameParams, PFN_GetParams);
PIN_METHOD(CLobbyClient, KickPlayer, PFN_Kick);
typedef void (CLobbyClient::*PFN_Login)(const char *, const char *, int);
typedef int (CLobbyClient::*PFN_StartList)(int, int, bool, void *, int);
typedef int (CLobbyClient::*PFN_ListGames)(void *, void *);
PIN_METHOD(CLobbyClient, LogInToServer, PFN_Login);
PIN_METHOD(CLobbyClient, StartListGames, PFN_StartList);
PIN_METHOD(CLobbyClient, ListGames, PFN_ListGames);
extern const char *const g_lobbyLanguages[];
extern const char *const g_lobbyLanguages[];

void *(*g_onlineAlloc)(int size, int flags);
void  (*g_onlineFree)(void *mem);
extern char *g_lobbyRecord;
extern int g_lobbyMsgCount;
extern char g_lobbyMessages[][0x80];
void *volatile harness_escape_lobby[] = {&g_onlineAlloc, &g_onlineFree, &g_lobbyPlayInfo,
    g_lobbyMessages};

void LobbyStateCallback(int a, int b, int status, CLobbyClient *client) { g_lib(a + b + status + (int)client); }
void NullFunction() {}                  // 0x20CD0 (LobbyIgnoreCallback)

// The slots this TU doesn't define.
#define LOBBY_V(n) void CLobbyClient::Vfn##n() { g_lib(100 + 1##n - 100); }
LOBBY_V(01) LOBBY_V(02) LOBBY_V(04) LOBBY_V(07) LOBBY_V(08) LOBBY_V(10)
LOBBY_V(12) LOBBY_V(13) LOBBY_V(14) LOBBY_V(18) LOBBY_V(19)
LOBBY_V(28) LOBBY_V(37) LOBBY_V(38) LOBBY_V(39) LOBBY_V(42) LOBBY_V(44) LOBBY_V(45)
LOBBY_V(46) LOBBY_V(47) LOBBY_V(48) LOBBY_V(50)

// 0x1BD0E0 (this=ESI), matched in rankrequests.cpp.
bool CLobbyClient::CloseRankQuery()
{
    if (m_rankQuery) {
        if (GetLobbyStatus() != LOBBYREQ_DONE) {
            if (RankQueryStatus(m_rankQuery, RANKSEL_CATEGORIES) == 0
                || RankQueryStatus(m_rankQuery, RANKSEL_LIST) == 0)
                m_requestDone = true;
        }
        if (m_rankQuery) {
            RankQueryDestroy(m_rankQuery);
            m_rankQuery = 0;
        }
    }
    return true;
}
extern "C" {
int  RankQueryStatus(RankQueryT *query, int selector) { g_lib(selector); return (int)query; }
void RankQueryDestroy(RankQueryT *query) { g_lib((int)query); }
}

CLobbyClient g_lobbyClient;
CNetMsgPairTable g_pairTable;
float g_netTime;
struct SLobbyGameInfo { int m[15]; };
static bool BuddyCb(int, const char *, int, int, bool, void *) { g_lib(60); return g_libSink != 0; }
static bool GameCb(const char *, int, int, int, int, int, int, int, int, int, int, int, int, int, void *) { g_lib(62); return g_libSink != 0; }
static void NewsHook(int, const char *, int) {}
static void PlayerCb(const char *, int, bool, int, int, int, const char *, bool, void *) { g_lib(61); }

#include "frontend/online/onlinefe.h"
#include "cg1/buddyclient.h"
typedef int (CLobbyClient::*PFN_JoinX)(const SLobbyRequest *);
PIN_METHOD(CLobbyClient, Join, PFN_JoinX);
static __declspec(noinline) int JoinCaller(CLobbyClient *c, int *size, int a, int b)
{
    SLobbyRequest req;
    memset(&req, 0, sizeof req);
    req.gameId = a; req.carIdLow = b;
    int r = c->Join(&req);
    SLobbyAccount acct;
    memset(&acct, 0, sizeof acct);
    acct.m_name = (const char *)size;
    acct.m_contactMe = a != 0;
    g_lobbyClient.RegisterAccount(&acct);
    SLobbyCreateParams cp;
    memset(&cp, 0, sizeof cp);
    cp.m_maxSize = b;
    r += g_lobbyClient.ChangeGame(&cp);
    r += g_lobbyClient.CreateGame(&cp);
    return r;
}

extern "C" __declspec(dllexport) int HarnessEntry(CLobbyClient *c, char *buf, char **text, int *size, int a, int b)
{
    int r = 0;
    c->Construct(0);
    if (c->Prepare(a, (void (*)(void *))text, buf, (void (*)(void *))size, text, b)) r++;
    r += c->GetMemoryRequirements(a);
    r += c->DisconnectFromServer();
    r += c->AbortRequest();
    r += c->GetAddressText(buf);
    r += c->GetLobbyStatusAgain(a, b);
    if (c->IsLoggedIn()) r++;
    r += c->GetGameID();
    c->StartGame();
    if (c->HasLaunched()) r++;
    c->LaunchComplete();
    if (c->PopMessage(text, size, a)) r++;
    r += c->GetHostPlayerId();
    r += c->GetOwnPlayerId();
    c->FindUserByMail(buf);
    c->FindUserByName(buf);
    if (c->RegisterServerDisconnectCallback(a, b)) r++;
    r += (int)c->GetSessionKey();
    c->GetRoomUserIn(buf, a, b);
    r += (int)c->GetAlternateAccountName(a);
    if (c->IsGameOwner()) r++;
    if (c->RegisterChatMessageCallback(a, b)) r++;
    r += (int)c->GetCurrentLobbyName();
    if (c->AmIInGame()) r++;
    c->Release();
    c->GetNumPlayersInLobby();
    r += c->ForAllGames(a, b, 0, GameCb, buf);
    r += c->GetLobbyStatus();
    if (c->PollPlugState()) r++;
    if (c->CheckHostPresent()) r++;
    if (c->NotifyPlayersChanged()) r++;
    c->GetBuddyServer(buf, a, size);
    LobbyParseInts(size, buf);
    c->GetTosUrl(buf, a);
    c->GetNewsUrl(buf, b);
    LobbyFormatInts9(size, buf);
    LobbyFormatInts3(size, buf);
    if (c->HandleSessionDrop()) r++;
    if (c->CheckSelfPresent()) r++;
    if (c->DispatchListDone()) r++;
    c->SendSpam(buf[1] != 0, buf[0] != 0);
    g_lobbyClient.GetNumRoomGames();
    r += g_lobbyClient.GetFreeSlots();
    g_pairTable.Reply(true, g_netTime, (unsigned short)a);
    LobbyParseInts3(size, buf);
    if (c->CheckKicked()) r++;
    if (c->CheckSelfListed()) r++;
    g_lobbyClient.LeaveCurrentGame();
    if (g_lobbyClient.GetPlayerRank(buf, size)) r++;
    SLobbyGameInfo info;
    g_lobbyClient.GetGameInfo(&info);
    r += info.m[a];
    g_lobbyClient.ForAllLobbys(BuddyCb, c);
    g_lobbyClient.RequestNews(a, NewsHook, b);
    if (g_lobbyClient.SendChat(buf)) r++;
    // r4_cg1: the update poll and the slots it was missing.
    r += g_lobbyClient.Update();
    r += g_lobbyClient.ConnectToServer(buf, a);
    r += g_lobbyClient.ForAllPlayersInLobby(a, b, PlayerCb, c);
    g_lobbyClient.SendBytesChat(buf, a);
    r += g_lobbyClient.SelectRoom(a);
    SLobbyGameParams params;
    params.m_name = buf;
    params.m_params[0] = a;
    params.m_params[1] = b;
    params.m_params[2] = r;
    params.m_playersCb = 0;
    params.m_leaveCb = 0;
    g_lobbyClient.SetGameParams(&params);
    r += g_lobbyClient.GetGameParams(&params);
    r += params.m_gameId;
    g_lobbyClient.KickPlayer(buf, a);
    g_lobbyClient.LogInToServer(buf, buf + 1, 0);
    r += g_lobbyClient.StartListGames(a, b, buf[2] != 0, (void *)NewsHook, r);
    r += g_lobbyClient.ListGames((void *)NewsHook, c);
    r += JoinCaller(c, size, a, b);
    return r;
}
// ---- the driver of online_007.cpp before the merge (tools/filemerge.py) ----
extern const void *volatile g_escape;
BuddyApiRefT *BuddyApiCreate(const char *p, const char *v) { ESC(p); ESC(v); g_lib(1); return (BuddyApiRefT *)g_escape; }
void BuddyApiSetDebug(BuddyApiRefT *r, int l, void (*cb)()) { g_lib((int)r + l + (int)cb); }
int  BuddyApiSetStateCallback(BuddyApiRefT *r, BuddyStateCallbackT cb, void *u) { ESC(u); g_lib((int)r + (int)cb + 2); return 0; }
int  BuddyApiSetMsgCallback(BuddyApiRefT *r, BuddyMsgCallbackT cb, void *u) { ESC(u); g_lib((int)r + (int)cb + 3); return 0; }
int  BuddyApiSetEventCallback(BuddyApiRefT *r, BuddyEventCallbackT cb, void *u) { ESC(u); g_lib((int)r + (int)cb + 4); return 0; }
int  BuddyApiSetRosterCallback(BuddyApiRefT *r, void (*cb)(), void *u) { ESC(u); g_lib((int)r + (int)cb + 5); return 0; }
void BuddyApiSetSort(BuddyApiRefT *r, BuddySortT cmp) { g_lib((int)r + (int)cmp + 6); }
void BuddyApiDisconnect(BuddyApiRefT *r) { g_lib((int)r + 7); }
void BuddyApiFlush(BuddyApiRefT *r) { g_lib((int)r + 8); }
void BuddyApiDestroy(BuddyApiRefT *r) { g_lib((int)r + 9); }
void BuddyApiSetProduct(BuddyApiRefT *r, const char *t, int sku, const char *l) { ESC(t); ESC(l); g_lib((int)r + sku); }
int  BuddyApiConnect(BuddyApiRefT *r, int a, int p, const char *u, const char *path) { ESC(u); ESC(path); g_lib((int)r + a + p); return a; }
BuddyRosterT *BuddyApiGetRoster(BuddyApiRefT *r, int n) { ESC(n); g_lib((int)r + 10); return (BuddyRosterT *)g_escape; }
BuddyRosterT *BuddyApiFind(BuddyApiRefT *r, const char *name) { g_lib((int)r + (int)name); return (BuddyRosterT *)g_escape; }
const char *BuddyRosterName(BuddyRosterT *e) { g_lib((int)e + 11); return (const char *)g_escape; }
int  BuddyRosterState(BuddyRosterT *e) { g_lib((int)e + 12); return (int)g_escape; }
int  BuddyRosterIsMuted(BuddyRosterT *e) { g_lib((int)e + 13); return (int)g_escape + 1; }
void BuddyApiPresenceDiff(BuddyApiRefT *r, const char *pw, const char *l) { ESC(pw); ESC(l); g_lib((int)r + 14); }
void BuddyApiPresence(BuddyApiRefT *r, int s, int i, void *u, int f) { ESC(u); g_lib((int)r + s + i + f); }
PIN_FUNC(BuddyApiCreate);
PIN_FUNC(BuddyApiSetDebug);
PIN_FUNC(BuddyApiSetStateCallback);
PIN_FUNC(BuddyApiSetMsgCallback);
PIN_FUNC(BuddyApiSetEventCallback);
PIN_FUNC(BuddyApiSetRosterCallback);
PIN_FUNC(BuddyApiSetSort);
PIN_FUNC(BuddyApiDisconnect);
PIN_FUNC(BuddyApiFlush);
PIN_FUNC(BuddyApiDestroy);
PIN_FUNC(BuddyApiSetProduct);
PIN_FUNC(BuddyApiConnect);
PIN_FUNC(BuddyApiGetRoster);
PIN_FUNC(BuddyApiFind);
PIN_FUNC(BuddyRosterName);
PIN_FUNC(BuddyRosterState);
PIN_FUNC(BuddyRosterIsMuted);
PIN_FUNC(BuddyApiPresenceDiff);
PIN_FUNC(BuddyApiPresence);
int BuddyCompareEntries(BuddyApiRefT *, void *, const char *a, const char *b) { ASM_OPAQUE(); return (int)a - (int)b; }

// online/buddyclient 0x1BE3A0: EA error code (EAX) -> game error; a leaf that only touches EAX.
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

CBuddyClient g_buddy;           // 0x57C1CC
char  g_persona[0x20];
char  g_account[0x40];
char  g_out[0x20];
int   g_result;
int   g_state;
bool  g_flag;

extern "C" __declspec(dllexport) void HarnessEntry_online_007(int which, const char *a, const char *b, char c)
{
    switch (which) {
    case 0: g_buddy.SetStatusTexts(a, b, g_buddyLocales[c]); break;          // 0x6D93A
    case 1: g_buddy.Create(a, b, g_buddyLocales[c], c); break;          // 0x96477
    case 2: g_buddy.Destroy(); break;                                   // 0xFE609
    case 3: g_result = g_buddy.Connect(g_account, "", (int)a, c); break; // 0x923AA
    case 4: g_result = g_buddy.GetBuddyName((int)a, g_out); break;           // 0xB0BC5
    case 5: if (g_buddy.GetBuddyState((const char *)c, &g_state) == 0) g_result = g_state; break;   // 0x95640
    case 6: if (g_buddy.IsMuted((const char *)c, &g_flag) == 0) g_result = g_flag; break;      // 0x93FA4
    }
}
