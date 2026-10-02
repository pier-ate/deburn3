// The EA lobby client's own file (config/tu_split.csv tu 534, 0x1B8DE0-0x1BD0A0, .CRT$XCU segment
// 507; vtable 0x3AC6F8, include/cg1/lobbyclient.h). Wave 4 decompiled the memory hooks, the small
// virtual slots and the callbacks; the request/response machinery (0x1B8DE0-0x1B9050,
// 0x1B9230-0x1BA9xx, 0x1BC090-0x1BC710, the error switch 0x1BCA20) is not attempted yet.
#include <stdlib.h>
#include <string.h>
#include "cg1/lobbyclient.h"
#include "cg1/netconn.h"

// Fields of CLobbyClient that include/cg1/lobbyclient.h still hides in its padding (r1_cg1).
#define LOBBY_AT(obj, T, off) (*(T *)((char *)(obj) + (off)))
#define LB_INGAME(o)       LOBBY_AT(o, bool, 0x21)
#define LB_PLUGPOLLS(o)    LOBBY_AT(o, int, 0x1c)
#define LB_LOGGEDIN(o)     LOBBY_AT(o, bool, 0x22)
#define LB_2C(o)           LOBBY_AT(o, int, 0x2c)
#define LB_25(o)           LOBBY_AT(o, bool, 0x25)
#define LB_28(o)           LOBBY_AT(o, int, 0x28)
#define LB_HOSTPOLLS(o)    LOBBY_AT(o, int, 0x34)
#define LB_ROOMCOUNT(o)    LOBBY_AT(o, int, 0x164)
typedef void (*LobbyHookT)(int, int);
#define LB_PLAYERSCB(o)    LOBBY_AT(o, LobbyHookT, 0x3d4)
#define LB_PLAYERSARG(o)   LOBBY_AT(o, int, 0x3d8)
#define LB_LEAVECB(o)      LOBBY_AT(o, LobbyHookT, 0x3dc)
#define LB_LEAVEARG(o)     LOBBY_AT(o, int, 0x3e0)
#define LB_4B0(o)          LOBBY_AT(o, void *, 0x4b0)
#define LB_PLUGFLAG(o)     LOBBY_AT(o, bool, 0x4cf)

// FUNCTION: 0x001b9050 _DirtyMemFree
extern "C" void DirtyMemFree(void *mem)
{
    if (mem)
        g_onlineFree(mem);
}

// FUNCTION: 0x001b9070 _DirtyMemAlloc
extern "C" void *DirtyMemAlloc(int size)
{
    return g_onlineAlloc(size, 0);
}

// FUNCTION: 0x001b8ef0
// Reads nine comma-separated integers.
void LobbyParseInts(int *out, const char *str)
{
    for (int i = 0; i < 9; i++) {
        char token[0x84];
        strcpy(token, str);
        strtok(token, ",");
        out[i] = atol(token);
        str += strlen(token) + 1;
    }
}

// FUNCTION: 0x001b9090
void CLobbyClient::Reset(int unused)
{
    m_lobby = 0;
    m_session = 0;
    m_resultCount = 0;
    m_3e4 = 0;
    m_request = 0;
    m_3ec = 0;
    m_3f0 = 0;
    m_490[0] = -1;
    m_490[1] = -1;
    m_490[2] = -1;
    m_490[3] = -1;
    m_language = "en";
    m_168 = false;
    m_webHttp = 0;
    g_lobbyRecord = 0;
}

// FUNCTION: 0x001b9210
// Remembers the play record the server sends on 'play'.
void LobbyPlayCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    if (ev->m_type == 'play')
        LobbyApiSetPlayInfo(g_lobbyPlayInfo, ev->m_record);
}

// FUNCTION: 0x001b9740
// Slot 5: closes the lobby connection and everything hanging off it.
void CLobbyClient::Vfn05()
{
    CloseRankQuery();
    if (g_lobbyRecord) {
        g_onlineFree(g_lobbyRecord);
        g_lobbyRecord = 0;
    }
    if (LB_4B0(this)) {
        LobbyFree4B0(LB_4B0(this));
        LB_4B0(this) = 0;
    }
    if (m_3e4) {
        LobbyApiRemove(m_lobby, 0, m_3e4);
        m_3e4 = 0;
    }
    if (m_request) {
        LobbyApiRemove(m_lobby, 5, m_request);
        m_request = 0;
    }
    if (m_3ec) {
        LobbyApiRemove(m_lobby, 4, m_3ec);
        m_3ec = 0;
    }
    if (m_3f0) {
        LobbyApiRemove(m_lobby, 1, m_3f0);
        m_3f0 = 0;
    }
    if (m_490[0] > -1) {
        LobbyApiCancelId(m_lobby, m_490[0]);
        m_490[0] = -1;
    }
    if (m_490[1] > -1) {
        LobbyApiCancelId(m_lobby, m_490[1]);
        m_490[1] = -1;
    }
    if (m_490[2] > -1) {
        LobbyApiCancelId(m_lobby, m_490[2]);
        m_490[2] = -1;
    }
    if (m_490[3] > -1) {
        LobbyApiCancelId(m_lobby, m_490[3]);
        m_490[3] = -1;
    }
    if (m_lobby) {
        LobbyApiDestroy(m_lobby);
        m_lobby = 0;
    }
    m_loggedIn = false;
}

// FUNCTION: 0x001b9890
int CLobbyClient::GetGameCount(int unused)
{
    return 0;
}

// FUNCTION: 0x001b9970
// Asks the server to drop us from the current game.
int CLobbyClient::SendGameLeave()
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_game->m_name);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "FORCE", "1");
    LobbyApiSend(m_lobby, 'glea', g_lobbyRecord, LobbyGameCallback, this);
    return LOBBYREQ_DONE;
}

// FUNCTION: 0x001b99d0
int CLobbyClient::GetRequestStatus()
{
    if (m_error)
        return LOBBYREQ_PENDING;
    if (m_aborted) {
        m_busy = false;
        m_aborted = false;
        return LOBBYREQ_DONE;
    }
    if (m_failed)
        return LOBBYREQ_FAILED;
    return m_busy ? LOBBYREQ_PENDING : LOBBYREQ_DONE;
}

// FUNCTION: 0x001b9a10
// Polls the network cable: after more than ten polls without it the client logs out.
bool CLobbyClient::PollPlugState()
{
    if (!NetConnStatus('plug', 0, 0)) {
        LB_PLUGPOLLS(this)++;
    } else {
        LB_PLUGPOLLS(this) = 0;
        LB_PLUGFLAG(this) = true;
    }
    if (LB_PLUGPOLLS(this) > 10) {
        if (m_pad23)
            Logout();
        LB_PLUGFLAG(this) = false;
        return true;
    }
    return false;
}

// FUNCTION: 0x001b9fe0
// While the game has no owner, counts polls and gives up on it after 1000.
bool CLobbyClient::CheckHostPresent()
{
    if (m_game->m_owner[0]) {
        LB_HOSTPOLLS(this) = 0;
        return true;
    }
    if (++LB_HOSTPOLLS(this) >= 1000) {
        SendGameLeave();
        m_connected = false;
        LB_INGAME(this) = false;
        m_userId = -1;
        m_game = 0;
        LB_25(this) = false;
        LB_28(this) = 0;
        LB_HOSTPOLLS(this) = 0;
        m_gameName[0] = 0;
        LB_LEAVECB(this)(1, LB_LEAVEARG(this));
    }
    return false;
}

// FUNCTION: 0x001ba0e0
bool CLobbyClient::NotifyPlayersChanged()
{
    if (PlayersChanged()) {
        LB_PLAYERSCB(this)(-1, LB_PLAYERSARG(this));
        return true;
    }
    return false;
}

// FUNCTION: 0x001ba4b0
// Reply to a room query: the ROOM field, or the translated error.
void LobbyRoomCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    if (ev->m_error == 0) {
        CLobbyClient *client = (CLobbyClient *)user;
        LB_ROOMCOUNT(client) = TagFieldGetNumber(TagFieldFind(ev->m_record, "ROOM"), -1);
        client->m_aborted = true;
        return;
    }
    int status = LobbyTranslateError(ev->m_error);
    CLobbyClient *client = (CLobbyClient *)user;
    client->m_failed = true;
    client->m_busy = false;
    client->m_resultCount = status;
}

// FUNCTION: 0x001ba780
// The buddy server's host name and port, from the lobby's connection info.
void CLobbyClient::GetBuddyServer(char *host, int size, int *port)
{
    const char *info = (const char *)LobbyApiGetInfo(m_lobby, 'conf');
    TagFieldGetString(TagFieldFind(info, "BUDDY_SERVER"), host, size, "");
    *port = TagFieldGetNumber(TagFieldFind(info, "BUDDY_PORT"), -1);
}

// FUNCTION: 0x001baa40
int CLobbyClient::Logout()
{
    LobbyApiDestroySession(m_session);
    m_session = 0;
    LobbyApiLogout(m_lobby, 0);
    m_loggedIn = false;
    return GetRequestStatus();
}

// FUNCTION: 0x001bace0
void LobbyCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    if (ev->m_error == 0) {
        ((CLobbyClient *)user)->m_aborted = true;
        return;
    }
    int status = LobbyTranslateError(ev->m_error);
    CLobbyClient *client = (CLobbyClient *)user;
    client->m_failed = true;
    client->m_busy = false;
    client->m_resultCount = status;
}

// FUNCTION: 0x001bad10
// Reply to a game join: remembers the game name.
void LobbyJoinCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    if (ev->m_error == 0) {
        CLobbyClient *client = (CLobbyClient *)user;
        client->m_connected = true;
        LB_25(client) = false;
        LB_2C(client) = 0;
        TagFieldGetString(TagFieldFind(ev->m_record, "NAME"), client->m_gameName, 0x20, "");
        return;
    }
    int status = LobbyTranslateError(ev->m_error);
    CLobbyClient *client = (CLobbyClient *)user;
    client->m_failed = true;
    client->m_busy = false;
    client->m_resultCount = status;
}

// FUNCTION: 0x001baf10
void LobbyGameCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    int error = ev->m_error;
    CLobbyClient *client = (CLobbyClient *)user;
    if (error == 0 || error == 'join' || error == 'ugam') {
        client->m_connected = false;
        LB_INGAME(client) = false;
        client->m_userId = -1;
        client->m_game = 0;
        LB_25(client) = false;
        LB_2C(client) = 0;
        client->m_gameName[0] = 0;
        client->m_aborted = true;
        return;
    }
    int status = LobbyTranslateError(error);
    client->m_failed = true;
    client->m_busy = false;
    client->m_resultCount = status;
}

// FUNCTION: 0x001bb020
void CLobbyClient::CancelRequest()
{
    if (m_request)
        LobbyApiCancel(m_request);
}

// FUNCTION: 0x001bb310
// Reply to a count request: the COUNT field, or the translated error.
void LobbyCountCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    if (ev->m_error == 0) {
        CLobbyClient *client = (CLobbyClient *)user;
        client->m_47c = TagFieldGetNumber(TagFieldFind(ev->m_record, "COUNT"), 0);
        client->m_aborted = true;
        return;
    }
    CLobbyClient *client = (CLobbyClient *)user;
    client->m_47c = 0;
    int status = LobbyTranslateError(ev->m_error);
    client->m_failed = true;
    client->m_busy = false;
    client->m_resultCount = status;
}

// FUNCTION: 0x001bb690
// Slot 16: refreshes the list and reads its size.
void CLobbyClient::Vfn16()
{
    LobbyListUpdate(m_3f0);
    LobbyListCount(m_3f0);
}

// FUNCTION: 0x001bb910
int CLobbyClient::AbortRequest()
{
    m_failed = false;
    m_busy = false;
    m_aborted = true;
    return m_resultCount;
}

// FUNCTION: 0x001bb920
void CLobbyClient::StartGame()
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_gameName);
    LobbyApiSend(m_lobby, 'gsta', g_lobbyRecord, LobbyIgnoreCallback, this);
}

// FUNCTION: 0x001bb970
bool CLobbyClient::IsGameRanked()
{
    return (m_game->m_sysFlags >> 19) & 1;
}

// FUNCTION: 0x001bb980
void CLobbyClient::ClearGameRanked()
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_gameName);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "SYSFLAGS", m_game->m_sysFlags & ~0x80000);
    LobbyApiSend(m_lobby, LOBBYCMD_GAMESET, g_lobbyRecord, LobbyCallback, this);
}

// FUNCTION: 0x001bbae0
bool CLobbyClient::PopMessage(char **text, int *size, int unused)
{
    if (!g_lobbyMsgCount)
        return false;
    *text = g_lobbyMsgs[g_lobbyMsgCount];
    g_lobbyMsgCount--;
    *size = 0x80;
    return true;
}

// FUNCTION: 0x001bbb20
int LobbyEntryIsBuddy(void *ctx, void *list, const int *entry)
{
    return entry[2] & 8;
}

// FUNCTION: 0x001bbb30
int CLobbyClient::GetErrorText(char *out)
{
    strcpy(out, m_errorText);
    return 2;
}

// FUNCTION: 0x001bbb60
int CLobbyClient::GetRequestStatus2(int a, int b)
{
    return GetRequestStatus();
}

// FUNCTION: 0x001bbb70
int CLobbyClient::GetHostPlayerId()
{
    for (int i = 0; i < m_game->m_numPlayers; i++) {
        if (_stricmp(m_game->m_owner, m_game->m_players[i].m_name) == 0)
            return m_game->m_players[i].m_id;
    }
    return -1;
}

// FUNCTION: 0x001bbbe0
int CLobbyClient::GetOwnPlayerId()
{
    for (int i = 0; i < m_game->m_numPlayers; i++) {
        if (_stricmp(m_userName, m_game->m_players[i].m_name) == 0)
            return m_game->m_players[i].m_id;
    }
    return 0;
}

// FUNCTION: 0x001bbc40
void CLobbyClient::FindUserByMail(const char *mail)
{
    if (m_lobby) {
        char *record = g_lobbyRecord;
        *record = 0;
        TagFieldSetString(record, LOBBY_RECORD_SIZE, "MAIL", mail);
        m_busy = true;
        m_aborted = false;
        m_failed = false;
        m_resultReady = false;
        m_resultCount = 0;
        LobbyApiSend(m_lobby, 'lost', g_lobbyRecord, LobbyCallback, this);
    }
}

// FUNCTION: 0x001bbca0
void CLobbyClient::FindUserByName(const char *name)
{
    if (m_lobby) {
        char *record = g_lobbyRecord;
        *record = 0;
        TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", name);
        m_busy = true;
        m_aborted = false;
        m_failed = false;
        m_resultReady = false;
        m_resultCount = 0;
        LobbyApiSend(m_lobby, 'lost', g_lobbyRecord, LobbyCallback, this);
    }
}

// FUNCTION: 0x001bbd00
bool CLobbyClient::SetPresenceCallback(int a, int b)
{
    m_presenceCb[0] = a;
    m_presenceCb[1] = b;
    return true;
}

// FUNCTION: 0x001bbd20
void CLobbyClient::QueryOnline(const char *persona, int a, int b)
{
    if (m_lobby) {
        m_onlineArgs[0] = a;
        m_onlineArgs[1] = b;
        char *record = g_lobbyRecord;
        *record = 0;
        TagFieldSetString(record, LOBBY_RECORD_SIZE, "PERS", persona);
        LobbyApiSend(m_lobby, 'onln', g_lobbyRecord, LobbyOnlineCallback, this);
        m_busy = true;
        m_aborted = false;
        m_failed = false;
        m_resultReady = false;
        m_resultCount = 0;
    }
}

// FUNCTION: 0x001bc380
void *CLobbyClient::GetRoom(int index)
{
    return m_rooms[index];
}

// FUNCTION: 0x001bc7c0
void *CLobbyClient::GetGameList()
{
    return m_gameList;
}

// FUNCTION: 0x001bc7d0
bool CLobbyClient::IsGameOwner()
{
    return _stricmp(m_game->m_owner, m_userName) == 0;
}

// FUNCTION: 0x001bc7f0
bool CLobbyClient::IsConnected()
{
    return m_connected;
}

// FUNCTION: 0x001bc800
int CLobbyClient::GetUserId()
{
    return m_userId;
}

// FUNCTION: 0x001bc810
bool CLobbyClient::IsLoggedIn()
{
    return m_loggedIn;
}

// FUNCTION: 0x001bc8c0
bool CLobbyClient::SetBuddyCallback(int a, int b)
{
    m_buddyCb[0] = a;
    m_buddyCb[1] = b;
    return true;
}

// FUNCTION: 0x001bc8e0
int LobbyCompareEntries(void *ctx, void *list, const char *a, const char *b)
{
    return _stricmp(a + 8, b + 8);
}

// FUNCTION: 0x001bc9f0
void *CLobbyClient::GetRoomInfo()
{
    return m_room + 0x1c;
}

// FUNCTION: 0x001bca00
int CLobbyClient::GetFreeSlots()
{
    if (m_connected && m_game)
        return m_game->m_maxPlayers - m_game->m_numPlayers;
    return 0;
}
