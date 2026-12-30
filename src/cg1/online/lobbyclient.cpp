// The game's client of EA's lobby server (CLobbyClient, vtable 0x3AC6F8, include/cg1/lobbyclient.h): logging in, rooms,
// games, chat, news and leaderboards, each a request to the library with a callback for the reply.
#include "core/consts/barrier.h"

const float krTickRange = 4294967300.0f;                                // 2^32: the high half of a 64-bit number as a float

#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "cg1/lobbyclient.h"
#include "eaonline/lobbygame.h"
#include "cg1/netconn.h"
#include "cg1/netclock.h"
#include "core/maths.h"
#include "frontend/online/onlinefe.h"    // SLobbyRequest (Join)
#include "cg1/buddyclient.h"
#include "eaonline/onlinemessage.h"      // LobbySessionMessages 0x36F228
#include "core/conv.h"

// The file's own constants, in the game's order.
extern const char *const g_lobbyLanguages[12] = {        // 0x003A78A4
    "en", "en", "ja", "de", "fr", "es", "it", "ko", "en", "pt", "nl", "sv",
};

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants544(float r) { return r * krTickRange; }


// FUNCTION: 0x001b8de0
// Answers every pending request pair: copies the request's time into the reply, stamps it and
// consumes the request.
void CNetMsgPairTable::Reply(bool enable, float remoteTime, int stamp)
{
    for (int i = 0;; i++) {
        int count = 0;
        for (int j = 0; j < m_session->m_numPlayers; j++) {
            if (m_session->m_players[j])
                count++;
        }
        if (i >= count)
            break;
        SNetMsgPair *pair = &m_pairs[i];
        SNetTimeMsg *request = ((pair->m_in.m_hdr.flags & NETMSG_PENDING) == NETMSG_PENDING) ? &pair->m_in : NULL;
        if (enable && request) {
            if (!(pair->m_out.m_hdr.flags & NETMSG_PENDING)) {
                pair->m_out.m_time = request->m_time;
                pair->m_out.m_remoteTime = remoteTime;
                if (pair->m_out.m_hdr.flags & NETMSG_STALE)
                    pair->m_out.m_hdr.flags &= ~NETMSG_STALE;
                pair->m_out.m_hdr.stamp = stamp;
                pair->m_out.m_hdr.type = NETMSGTYPE_CLOCK;
                pair->m_out.m_hdr.flags |= NETMSG_PENDING;
            }
            request->m_hdr.flags &= ~NETMSG_PENDING;
        }
    }
}

// FUNCTION: 0x001b8e80
// Joins nine integers as "a,b,c,...,".
void __stdcall LobbyFormatInts9(const int *values, char *out)
{
    char token[16];
    out[0] = 0;
    for (int i = 0; i < 9; i++) {
        sprintf(token, "%d,", values[i]);
        strcat(out, token);
    }
}

// FUNCTION: 0x001b8ef0
// Reads nine comma-separated integers.
void LobbyParseInts(int *out, const char *str)
{
    for (int i = 0; i < 9; i++) {
        char token[0x84];
        strcpy(token, str);
        strtok(token, ",");
        out[i] = atoi(token);
        str += strlen(token) + 1;
    }
}

// FUNCTION: 0x001b8f60
void __stdcall LobbyFormatInts3(const int *values, char *out)
{
    char token[16];
    out[0] = 0;
    for (int i = 0; i < 3; i++) {
        sprintf(token, "%d,", values[i]);
        strcat(out, token);
    }
}

// FUNCTION: 0x001b8fd0
// Reads three comma-separated integers, or -1 each from an empty string.
void LobbyParseInts3(int *out, const char *str)
{
    if (*str) {
        for (int i = 0; i < 3; i++) {
            char token[0x84];
            strcpy(token, str);
            strtok(token, ",");
            out[i] = atoi(token);
            str += strlen(token) + 1;
        }
    } else {
        out[0] = -1;
        out[1] = -1;
        out[2] = -1;
    }
}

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

// FUNCTION: 0x001b9090
void CLobbyClient::Construct(int unused)
{
    m_lobby = 0;
    m_session = 0;
    m_lastError = 0;
    m_roomList = 0;
    m_roomGames = 0;
    m_foundGames = 0;
    m_playerList = 0;
    m_handlers[0] = -1;
    m_handlers[1] = -1;
    m_handlers[2] = -1;
    m_handlers[3] = -1;
    m_language = "en";
    m_168 = false;
    m_webHttp = 0;
    g_lobbyRecord = 0;
}

// FUNCTION: 0x001b90f0
// Server pushes: 'kick' carries a REASON, 'news' the buddy server's URL and port. The values are
// parsed and dropped.
void LobbyPushCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    if (ev->m_type == 'kick') {
        char reason[3];
        TagFieldGetString(TagFieldFind(ev->m_record, "REASON"), reason, 3, "");
    } else if (ev->m_type == 'news') {
        char url[0x40];
        int port[2];
        TagFieldGetString(TagFieldFind(ev->m_record, "BUDDY_URL"), url, 0x40, "");
        TagFieldGetString(TagFieldFind(ev->m_record, "BUDDY_PORT"), (char *)port, 8, "");
    }
}

// FUNCTION: 0x001b9180
// 'disc': the connection to the lobby server dropped; resets the client and reports the error.
void LobbyDiscCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    CLobbyClient *client = (CLobbyClient *)user;
    if (ev->m_type == 'disc') {
        client->m_busy = false;
        client->m_requestDone = false;
        client->m_failed = false;
        client->m_inGame = false;
        client->m_gameId = -1;
        client->m_loggedIn = false;
        client->m_game = 0;
        client->m_joinConfirmed = false;
        client->m_missingPolls = 0;
        client->m_joinPolls = 0;
        client->m_noHostPolls = 0;
        client->m_sessionOpen = false;
        client->m_sessionDropped = true;
        int status = LobbyTranslateError(ev->m_error);
        client->m_failed = true;
        client->m_busy = false;
        client->m_lastError = status;
        if (ev->m_error == 'serv' && NetConnStatus('conn', 0, 0) == '-dup') {
            client->m_failed = true;
            client->m_busy = false;
            client->m_lastError = -0x35;
        }
    }
}

// FUNCTION: 0x001b9210
// Remembers the play record the server sends on 'play'.
void LobbyPlayCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    if (ev->m_type == 'play')
        LobbyApiSetPlayInfo(&g_lobbyPlayInfo, ev->m_record);
}

// FUNCTION: 0x001b9230
// A message from another player: its sender 'N', its text 'T' and flags (in m_error).
// 0x8000000: bytes as numbers ("count,b0,b1,.."): queued in g_lobbyMessages, dropped when 8 wait or flag 0x200000 is set.
// 0x20000000: the game's owner kicks us.
// 0x40000000 or none of these: chat, for the chat callback; only when it was meant for a game (0x80) and we are in one, or
// neither. Without 0x40000000 the callback gets what g_lobbyRecord happens to hold, not the text.
void LobbyMsgCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    CLobbyClient *client = (CLobbyClient *)user;
    LobbyEventTrace(lobby, ev);
    char name[0x40];
    char tmp[0x201];
    char text[0x201];
    TagFieldGetString(TagFieldFind(ev->m_record, "N"), name, 0x40, "");
    TagFieldGetString(TagFieldFind(ev->m_record, "T"), text, 0x201, "");
    unsigned int flags = ev->m_error;
    if ((flags & 0x8000000) && !(flags & 0x200000) && g_lobbyMsgCount < 8) {
        strcpy(tmp, text);
        strtok(tmp, ",");
        int n = atoi(tmp);
        const char *rest = text + strlen(tmp) + 1;
        char *out = g_lobbyMessages[g_lobbyMsgCount];
        for (int i = 0; i < n; i++) {
            strcpy(tmp, rest);
            strtok(tmp, ",");
            *out++ = (char)atoi(tmp);
            rest += strlen(tmp) + 1;
        }
        g_lobbyMsgCount++;
        return;
    }
    // The chat callback's type (not the message of buddyclient.h).
    typedef void (*BuddyMsgT)(const char *name, const char *record, int arg);
    if (flags & 0x20000000) {
        client->m_kicked = true;
        return;
    }
    if (flags & 0x40000000) {
        if ((client->m_inGame && (flags & 0x80)) || (!client->m_inGame && !(flags & 0x80))) {
            TagFieldGetString(TagFieldFind(ev->m_record, "T"), g_lobbyRecord, 0x400, "");
            BuddyMsgT cb = (BuddyMsgT)client->m_chatCb[0];
            if (cb)
                cb(name, g_lobbyRecord, client->m_chatCb[1]);
        }
        return;
    }
    if (flags & 0x8000000)
        return;
    if ((client->m_inGame && (flags & 0x80)) || (!client->m_inGame && !(flags & 0x80))) {
        BuddyMsgT cb = (BuddyMsgT)client->m_chatCb[0];
        if (cb)
            cb(name, g_lobbyRecord, client->m_chatCb[1]);
    }
}


// FUNCTION: 0x001b9480 ?Prepare@CLobbyClient@@UAE_NHP6AXPAX@Z010H@Z
// Opens the lobby connection: builds the tagged startup record, creates the library handle, registers
// the push/message/disconnect/play handlers and the four lists (rooms, two of games, players), and resets every piece of
// session state.
bool CLobbyClient::Prepare(int port, void (*cbA)(void *), void *userA, void (*cbB)(void *), void *userB,
                               int language)
{
    char tags[0x100];
    m_language = g_lobbyLanguages[language];
    tags[0] = 0;
    TagFieldSetString(tags, 0x100, "VERS", "FLM/A1");
    TagFieldSetString(tags, 0x100, "SKU", "FLAME");
    TagFieldSetString(tags, 0x100, "SLUS", "SLUS-FLAME");
    TagFieldSetString(tags, 0x100, "LANG", m_language);
    TagFieldSetString(tags, 0x100, "FROM", "");
    TagFieldSetString(tags, 0x100, "MID", LobbyGetMachineId());
    LobbyApiRefT *lobby = m_lobby = LobbyApiCreate(tags, 0, 0);
    g_lobbyMsgCount = 0;
    m_busy = false;
    m_requestDone = false;
    m_handlers[0] = (int)LobbyApiSetHandler(lobby, 0, LobbyPushCallback, this);
    m_handlers[1] = (int)LobbyApiSetHandler(m_lobby, 1, LobbyMsgCallback, this);
    m_handlers[2] = (int)LobbyApiSetHandler(m_lobby, 3, LobbyDiscCallback, this);
    m_handlers[3] = (int)LobbyApiSetHandler(m_lobby, 4, LobbyPlayCallback, this);
    m_roomList = LobbyApiOpenList(m_lobby, 0, 0, 0);
    m_roomGames = LobbyApiOpenList(m_lobby, 5, 0, 0);
    m_foundGames = LobbyApiOpenList(m_lobby, 4, 0, 0);
    m_playerList = LobbyApiOpenList(m_lobby, 1, 0, 0);
    LobbyListSetSort(m_playerList, 0, 0, LobbyCompareEntries);
    LobbyListDirty(m_playerList, 1);
    m_statsTracker = LobbyTrackerCreate(m_lobby, 10);
    m_playersCb = (LobbyListenerT)cbA;
    m_playersArg = (int)userA;
    m_leaveCb = (LobbyListenerT)cbB;
    m_leaveArg = (int)userB;
    m_statsPending = false;
    m_rankQuery = 0;
    m_gameId = -1;
    m_inGame = false;
    m_loggedIn = false;
    m_listedInGame = false;
    m_joinConfirmed = false;
    m_missingPolls = 0;
    m_noHostPolls = 0;
    m_sessionDropped = false;
    m_game = 0;
    m_loginState = 0;
    m_sessionKey[0] = 0;
    m_newsId = 0;
    m_searchCount = -1;
    m_478 = -1;
    m_searchDoneCb = 0;
    m_searchDoneArg = 0;
    for (int i = 0; i < 5; i++)
        m_alternateNames[i][0] = 0;
    m_chatCb[0] = 0;
    m_chatCb[1] = 0;
    m_4a4 = 0;
    m_4a8 = 0;
    for (int i = 0; i < 8; i++)
        m_playerParams[i][0] = 0;
    m_lastPlayerCount = -1;
    m_listedInGame = false;
    m_roomId = -1;
    m_unpluggedPolls = 0;
    m_cablePlugged = true;
    m_sessionOpen = false;
    m_kicked = false;
    g_lobbyRecord = (char *)g_onlineAlloc(0x400, 0);
    return true;
}

// FUNCTION: 0x001b9740
// Slot 5: closes the lobby connection and everything hanging off it.
void CLobbyClient::Release()
{
    CloseRankQuery();
    if (g_lobbyRecord) {
        g_onlineFree(g_lobbyRecord);
        g_lobbyRecord = 0;
    }
    if (m_statsTracker) {
        LobbyTrackerFree(m_statsTracker);
        m_statsTracker = 0;
    }
    if (m_roomList) {
        LobbyApiCloseList(m_lobby, 0, m_roomList);
        m_roomList = 0;
    }
    if (m_roomGames) {
        LobbyApiCloseList(m_lobby, 5, m_roomGames);
        m_roomGames = 0;
    }
    if (m_foundGames) {
        LobbyApiCloseList(m_lobby, 4, m_foundGames);
        m_foundGames = 0;
    }
    if (m_playerList) {
        LobbyApiCloseList(m_lobby, 1, m_playerList);
        m_playerList = 0;
    }
    if (m_handlers[0] > -1) {
        LobbyApiDelHandler(m_lobby, m_handlers[0]);
        m_handlers[0] = -1;
    }
    if (m_handlers[1] > -1) {
        LobbyApiDelHandler(m_lobby, m_handlers[1]);
        m_handlers[1] = -1;
    }
    if (m_handlers[2] > -1) {
        LobbyApiDelHandler(m_lobby, m_handlers[2]);
        m_handlers[2] = -1;
    }
    if (m_handlers[3] > -1) {
        LobbyApiDelHandler(m_lobby, m_handlers[3]);
        m_handlers[3] = -1;
    }
    if (m_lobby) {
        LobbyApiDestroy(m_lobby);
        m_lobby = 0;
    }
    m_loggedIn = false;
}

// FUNCTION: 0x001b9890
int CLobbyClient::GetMemoryRequirements(int unused)
{
    return 0;
}


// FUNCTION: 0x001b98a0
// True when the number of players in the game or the settings of one of them have changed since the last call; keeps a copy of the
// settings.
bool CLobbyClient::PlayersChanged()
{
    int count = 0;
    bool changed = false;
    for (int i = 0; i < 8; i++) {
        if (m_game->m_players[i].m_id) {
            count++;
            if (strcmp(m_game->m_players[i].m_params, m_playerParams[i]) != 0) {
                strncpy(m_playerParams[i], m_game->m_players[i].m_params, 0x24);
                changed = true;
            }
        }
    }
    if ((count != 0 && count != m_lastPlayerCount) || changed) {
        m_lastPlayerCount = count;
        return true;
    }
    return false;
}

// FUNCTION: 0x001b9970
// Asks the server to drop us from the current game.
int CLobbyClient::SendGameLeave()
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_game->m_name);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "FORCE", "1");
    LobbyApiRequest(m_lobby, 'glea', g_lobbyRecord, LobbyGameCallback, this);
    return LOBBYREQ_DONE;
}

// FUNCTION: 0x001b99d0
int CLobbyClient::GetLobbyStatus()
{
    if (m_loginState)
        return LOBBYREQ_PENDING;
    if (m_requestDone) {
        m_busy = false;
        m_requestDone = false;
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
        m_unpluggedPolls++;
    } else {
        m_unpluggedPolls = 0;
        m_cablePlugged = true;
    }
    if (m_unpluggedPolls > 10) {
        if (m_sessionOpen)
            DisconnectFromServer();
        m_cablePlugged = false;
        return true;
    }
    return false;
}

// FUNCTION: 0x001b9a60
// Once the session has dropped: forgets the game, calls the disconnect callback and frees the session.
bool CLobbyClient::HandleSessionDrop()
{
    if (m_sessionDropped) {
        m_sessionDropped = false;
        m_inGame = false;
        m_listedInGame = false;
        m_gameId = -1;
        m_game = 0;
        m_joinConfirmed = false;
        m_missingPolls = 0;
        m_noHostPolls = 0;
        m_room = 0;
        m_gameName[0] = 0;
        if (m_disconnectCb)
            m_disconnectCb(-1, m_disconnectArg);
        if (m_session) {
            LobbyApiDestroySession(m_session);
            m_session = 0;
        }
        return true;
    }
    return false;
}

// FUNCTION: 0x001b9ad0
// Polls the 'self' info: after 200 polls in which the server says that we are in no game, the client leaves the game.
bool CLobbyClient::CheckSelfPresent()
{
    const SLobbyUser *info = (const SLobbyUser *)LobbyApiGetInfo(m_lobby, 'self');
    if (info->m_gameId) {
        m_missingPolls = 0;
        return true;
    }
    if (++m_missingPolls < 200)
        return true;
    m_inGame = false;
    m_listedInGame = false;
    m_game = 0;
    m_joinConfirmed = false;
    m_missingPolls = 0;
    m_noHostPolls = 0;
    m_gameName[0] = 0;
    m_gameId = -1;
    m_leaveCb(1, m_leaveArg);
    return false;
}

// FUNCTION: 0x001b9b40
// Once the game's player list no longer holds our name the client has been dropped from it.
bool CLobbyClient::CheckKicked()
{
    if (m_inGame && m_listedInGame) {
        bool found = false;
        for (int i = 0; i < m_game->m_numPlayers; i++) {
            if (found)
                return false;
            if (_stricmp(m_game->m_players[i].m_name, m_userName) == 0)
                found = true;
        }
        if (!found) {
            m_inGame = false;
            m_listedInGame = false;
            m_gameId = -1;
            m_game = 0;
            m_gameName[0] = 0;
            if (m_kicked)
                m_leaveCb(3, m_leaveArg);
            else
                m_leaveCb(0, m_leaveArg);
            m_kicked = false;
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x001b9c10
// Calls the search's callback once the list of the games found holds as many as the server announced (COUNT).
// LobbyRequestGetId is, here and in the loops below, the length of a list (LobbyListTotal of eaonline/lobbylist.h): both
// functions return the member at +0x18 and are one in the game.
bool CLobbyClient::DispatchListDone()
{
    if (m_searchCount > -1) {
        if (LobbyListChange(m_foundGames, 0) > 0) {
            int id = m_searchCount;
            if (LobbyRequestGetId(m_foundGames) == id) {
                if (m_searchDoneCb) {
                    m_searchDoneCb(id, m_searchDoneArg);
                    m_searchDoneCb = 0;
                    m_searchDoneArg = 0;
                }
                return true;
            }
        }
    }
    return false;
}
void LobbyRoomCallback(LobbyApiRefT *lobby, int event, void *user);
void LobbyCallback(LobbyApiRefT *lobby, int event, void *user);
int LobbyRoomHasFlag8(void *ctx, void *list, const int *entry);

// FUNCTION: 0x001b9c80
// The steps after the log-in (LoginState in m_loginState): waits for our own account. If the server says that we are still in a game,
// asks for that game's room ('gget'), waits until it is in the list of rooms and moves into it. The answer is false when idle,
// else true; its caller doesn't look at it.
bool CLobbyClient::ProcessLoginState()
{
    switch (m_loginState) {
    case LOGIN_IDLE:
        return false;
    case LOGIN_WAIT_SELF_INFO: {
        const SLobbyUser *info = (const SLobbyUser *)LobbyApiGetInfo(m_lobby, 'self');
        if (info->m_id != 0) {
            const char *text = SocketInAddrGetText(info->m_address);
            strcpy(m_addressText, text);
            if (info->m_gameId == 0) {
                m_game = 0;
                m_loginState = LOGIN_IDLE;
                m_requestDone = true;
                return true;
            }
            char *rec = g_lobbyRecord;
            m_loginState = LOGIN_WAIT_LOOKUP;
            m_gameId = info->m_gameId;
            m_joinConfirmed = false;
            m_missingPolls = 0;
            m_noHostPolls = 0;
            *rec = 0;
            TagFieldSetNumber(rec, LOBBY_RECORD_SIZE, "IDENT", info->m_gameId);
            LobbyApiRequest(m_lobby, 'gget', g_lobbyRecord, LobbyRoomCallback, this);
            return true;
        }
        break;
    }
    case LOGIN_WAIT_LOOKUP:
        if (m_failed) {
            m_loginState = LOGIN_IDLE;
            LobbyApiDisconnect(m_lobby, 0);
            m_requestDone = false;
            m_loginState = LOGIN_PICK_ROOM;
            return true;
        }
        if (m_requestDone) {
            m_requestDone = false;
            m_loginState = LOGIN_PICK_ROOM;
            return true;
        }
        break;
    case LOGIN_PICK_ROOM:
        LobbyListSetFilter(m_roomList, 0, 1, LobbyRoomHasFlag8);
        LobbyListUpdate(m_roomList);
        m_room = 0;
        for (int i = 0; i < LobbyListCount(m_roomList); i++) {
            if (m_room)
                break;
            void *entry = LobbyListGet(m_roomList, i);
            if (entry && *(int *)entry == m_roomId) {
                m_room = (char *)entry;
                char *rec = g_lobbyRecord;
                *rec = 0;
                TagFieldSetString(rec, LOBBY_RECORD_SIZE, "NAME", m_room + 0x1c);
                TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "IDENT", *(int *)m_room);
                LobbyApiRequest(m_lobby, LOBBYCMD_MOVE, g_lobbyRecord, LobbyCallback, this);
                m_loginState = LOGIN_WAIT_MOVE;
                m_busy = true;
                m_requestDone = false;
                m_failed = false;
                m_sessionDropped = false;
                m_lastError = 0;
            }
        }
        break;
    case LOGIN_WAIT_MOVE:
        if (m_requestDone) {
            m_joinPolls = 0;
            m_requestDone = false;
            m_loginState = LOGIN_IDLE;
            m_inGame = true;
            return true;
        }
        if (m_failed) {
            LobbyApiDisconnect(m_lobby, 0);
            m_loginState = LOGIN_IDLE;
        }
        break;
    }
    return true;
}

// FUNCTION: 0x001b9ee0
// After we made or joined a game: waits (up to 600 polls, then it disconnects) for the game to appear in the list of our room's
// games and for our name to be among its players.
bool CLobbyClient::CheckJoined()
{
    if (++m_joinPolls > 600) {
        LobbyApiDisconnect(m_lobby, 0);
        return false;
    }
    LobbyListUpdate(m_roomGames);
    if (!m_game) {
        for (int i = 0; i < LobbyRequestGetId(m_roomGames); i++) {
            if (m_game)
                break;
            SLobbyGame *game = (SLobbyGame *)LobbyListGet(m_roomGames, i);
            if (game->m_id == m_gameId)
                m_game = game;
        }
        if (!m_game)
            return false;
    }
    bool found = false;
    for (int i = 0; i < m_game->m_numPlayers; i++) {
        if (found)
            break;
        if (_stricmp(m_game->m_players[i].m_name, m_userName) == 0) {
            found = true;
            m_listedInGame = true;
        }
    }
    if (found) {
        m_missingPolls = 0;
        m_noHostPolls = 0;
        m_requestDone = true;
        m_joinConfirmed = true;
        return true;
    }
    return false;
}

// FUNCTION: 0x001b9fe0
// While the game has no owner, counts polls and gives up on it after 1000.
bool CLobbyClient::CheckHostPresent()
{
    if (m_game->m_owner[0]) {
        m_noHostPolls = 0;
        return true;
    }
    if (++m_noHostPolls >= 1000) {
        SendGameLeave();
        m_inGame = false;
        m_listedInGame = false;
        m_gameId = -1;
        m_game = 0;
        m_joinConfirmed = false;
        m_missingPolls = 0;
        m_noHostPolls = 0;
        m_gameName[0] = 0;
        m_leaveCb(1, m_leaveArg);
    }
    return false;
}

// FUNCTION: 0x001ba050
// Leaves the game once its id (m_gameId) has vanished from the list of our room's games.
bool CLobbyClient::CheckSelfListed()
{
    LobbyListUpdate(m_roomGames);
    for (int i = 0; i < LobbyRequestGetId(m_roomGames); i++) {
        SLobbyGame *game = (SLobbyGame *)LobbyListGet(m_roomGames, i);
        if (game->m_id == m_gameId)
            return true;
    }
    m_inGame = false;
    m_listedInGame = false;
    m_gameId = -1;
    m_game = 0;
    m_joinConfirmed = false;
    m_missingPolls = 0;
    m_noHostPolls = 0;
    m_gameName[0] = 0;
    m_leaveCb(1, m_leaveArg);
    return false;
}

// FUNCTION: 0x001ba0e0
bool CLobbyClient::NotifyPlayersChanged()
{
    if (PlayersChanged()) {
        m_playersCb(-1, m_playersArg);
        return true;
    }
    return false;
}

// FUNCTION: 0x001ba110
// Slot 2: the per-frame poll of the lobby connection.
int CLobbyClient::Update()
{
    if (!m_lobby)
        return LOBBYREQ_DONE;
    LobbyApiUpdate(m_lobby);
    m_sessionStatus = LOGINNEEDS_NOTHING;
    if (m_session) {
        int id = LobbySessionGetState(m_session);
        if (LobbySessionGetResult(m_session, id) == 0) {
            if (id == 3)
                m_sessionStatus = LOGINNEEDS_TERMS;
            else if (id == 4)
                m_sessionStatus = LOGINNEEDS_MAIL_ANSWERS;
        }
    }
    PollPlugState();
    if (HandleSessionDrop()) {
        if (m_statsTracker) {
            LobbyTrackerFree(m_statsTracker);
            m_statsTracker = 0;
        }
        return GetLobbyStatus();
    }
    DispatchListDone();
    ProcessLoginState();
    if (AmIInGame()) {
        if (!m_joinConfirmed) {
            CheckJoined();
        } else if (CheckSelfListed() && !CheckKicked() && CheckSelfPresent()) {
            NotifyPlayersChanged();
            CheckHostPresent();
        }
    }
    if (m_statsPending) {
        int status = LobbyTrackerGetStatus(m_statsTracker, 0);
        if (status > 0) {
            m_requestDone = true;
            m_statsPending = false;
        } else if (status < 0) {
            m_failed = true;
            m_busy = false;
            m_lastError = -1;
            m_statsPending = false;
        }
    }
    return GetLobbyStatus();
}

// FUNCTION: 0x001ba230
// Reply to the 'acct' request: on 'dupl' (the name is taken) the OPTS field lists five other names to choose from.
void LobbyOptsCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    if (ev->m_error == 0) {
        ((CLobbyClient *)user)->m_requestDone = true;
        return;
    }
    if (ev->m_error == 'dupl') {
        TagFieldGetString(TagFieldFind(ev->m_record, "OPTS"), g_lobbyRecord, LOBBY_RECORD_SIZE, "");
        CLobbyClient *client = (CLobbyClient *)user;
        char *token = strtok(g_lobbyRecord, ",");
        for (int i = 0; i < 5; i++) {
            if (token)
                strncpy(client->m_alternateNames[i], token, 0x10);
            else
                _snprintf(client->m_alternateNames[i], 0x10, "unknown%d", i);
            token = strtok(0, ",");
        }
        int status = LobbyTranslateError(ev->m_error);
        client->m_failed = true;
        client->m_busy = false;
        client->m_lastError = status;
        return;
    }
    int status = LobbyTranslateError(ev->m_error);
    CLobbyClient *client = (CLobbyClient *)user;
    client->m_failed = true;
    client->m_busy = false;
    client->m_lastError = status;
}

// FUNCTION: 0x001ba310
// Creates an account: the 'acct' request carrying the sign-up form.
void CLobbyClient::RegisterAccount(const SLobbyAccount *account)
{
    char spam[3];
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", account->m_name);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PASS", account->m_password);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "MAIL", account->m_mail);
    if (account->m_parentMail)
        TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PMAIL", account->m_parentMail);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "BORN", account->m_born);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "GEND", account->m_gender);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "FROM", account->m_from);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "LANG", account->m_lang);
    if (strlen(account->m_name) <= 15)
        TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "DEFPER", 1);
    spam[0] = account->m_contactMe ? 'Y' : 'N';
    spam[1] = account->m_shareInfo ? 'Y' : 'N';
    spam[2] = 0;
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "SPAM", spam);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "ALTS", 5);
    LobbyApiRefT *lobby = m_lobby;
    char *rec = g_lobbyRecord;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    LobbyApiRequest(lobby, 'acct', rec, LobbyOptsCallback, this);
    GetLobbyStatus();
}

// FUNCTION: 0x001ba4b0
// Reply to 'gget' in ProcessLoginState: the game's ROOM field, or the translated error.
void LobbyRoomCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    if (ev->m_error == 0) {
        CLobbyClient *client = (CLobbyClient *)user;
        client->m_roomId = TagFieldGetNumber(TagFieldFind(ev->m_record, "ROOM"), -1);
        client->m_requestDone = true;
        return;
    }
    int status = LobbyTranslateError(ev->m_error);
    CLobbyClient *client = (CLobbyClient *)user;
    client->m_failed = true;
    client->m_busy = false;
    client->m_lastError = status;
}

// How a request to the session ended, and the session's state after a good log-in (src/eaonline/lobbysession.cpp).
enum { SESSIONRESULT_FAILED = 2, SESSIONRESULT_DONE = 3, SESSIONSTATE_SIGNED_IN = 6 };

// FUNCTION: 0x001ba500
// The end of a step of the log-in (sent by LogInToServer or SendSpam). When it is complete: keeps the session key, begins the
// steps of ProcessLoginState and gets the tracker of our results ready.
void LobbyLoginCallback(int session, int state, int status, CLobbyClient *client)
{
    switch (status) {
    case SESSIONRESULT_FAILED: {
        SSessionError error;
        LobbySessionGetInfo(client->m_session, &error);
        client->m_failed = true;
        client->m_busy = false;
        client->m_lastError = LobbyTranslateError(error.m_w[3]);
        return;
    }
    case SESSIONRESULT_DONE:
        client->m_requestDone = true;
        if (LobbySessionGetState((void *)session) == SESSIONSTATE_SIGNED_IN) {
            client->m_requestDone = true;
            client->m_loggedIn = true;
            SSessionError error;
            LobbySessionGetInfo((void *)session, &error);
            TagFieldGetString(TagFieldFind((const char *)error.m_w[4], "LKEY"), client->m_sessionKey, 0x80,
                              "");
            client->m_loginState = CLobbyClient::LOGIN_WAIT_SELF_INFO;
            if (!client->m_statsTracker)
                client->m_statsTracker = LobbyTrackerCreate(client->m_lobby, 10);
            if (!LobbyTrackerGetRows(client->m_statsTracker) || !LobbyTrackerGetStatus(client->m_statsTracker, 0))
                LobbyTrackerReset(client->m_statsTracker);
            LobbyTrackerSetView(client->m_statsTracker, "PS2");
        }
        return;
    }
}

// FUNCTION: 0x001ba620
void CLobbyClient::SendSpam(bool agreed, bool accepted)
{
    char flags[3];
    flags[0] = agreed ? 'Y' : 'N';
    flags[1] = accepted ? 'Y' : 'N';
    flags[2] = 0;
    int id = LobbySessionGetState(m_session);
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "SPAM", flags);
    LobbySessionSend(m_session, id, g_lobbyRecord, LobbyLoginCallback, this);     // LobbyLoginCallback is 0x1BA500
    m_busy = true;
    m_requestDone = false;
}

// Tells the lobby that the player accepts the terms, and waits for it again. The linker expands it into its only caller,
// CB3OnlineLoginToLobbyPage::PollTermsText (0xA5AA0); the place of its text (0x3B1530) says that it belongs here.
extern __forceinline void CLobbyClient::AcceptTerms()
{
    int id = LobbySessionGetState(m_session);
    g_lobbyRecord[0] = 0;
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "TOS", 1);
    LobbySessionSend(m_session, id, g_lobbyRecord, LobbyLoginCallback, this);
    m_busy = true;
    m_requestDone = false;
}

// FUNCTION: 0x001ba6a0
void CLobbyClient::GetTosUrl(char *buf, int size)
{
    char format[0x80];
    const LobbyInfoT *info = LobbyApiGetInfo(m_lobby, 'conf');
    TagFieldGetString(TagFieldFind((const char *)info, "TOSAC_URL"), format, 0x80, "");
    _snprintf(buf, size, format, m_language);
}

// The address of the news page, in our language.
// FUNCTION: 0x001ba710
void CLobbyClient::GetNewsUrl(char *buf, int size)
{
    char format[0x80];
    const LobbyInfoT *info = LobbyApiGetInfo(m_lobby, 'conf');
    TagFieldGetString(TagFieldFind((const char *)info, "NEWS_URL"), format, 0x80, "");
    _snprintf(buf, size, format, m_language);
}

// FUNCTION: 0x001ba780
// The buddy server's host name and port, from the lobby's connection info.
void CLobbyClient::GetBuddyServer(char *host, int size, int *port)
{
    const char *info = (const char *)LobbyApiGetInfo(m_lobby, 'conf');
    TagFieldGetString(TagFieldFind(info, "BUDDY_SERVER"), host, size, "");
    *port = TagFieldGetNumber(TagFieldFind(info, "BUDDY_PORT"), -1);
}

// FUNCTION: 0x001ba7e0
// Slot 10: logs in as `name`. The NAME/PASS/TOS record is built but overwritten before anything is sent: only the
// session request with GTAG goes out.
void CLobbyClient::LogInToServer(const char *name, const char *pass, int unused)
{
    char *record = g_lobbyRecord;
    record[0] = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", name);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PASS", pass);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "TOS", 1);
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    LobbySessionGetResult(m_session, LobbySessionGetState(m_session));
    LobbySessionTransition(m_session, LOBBYSESSION_SIGN_IN, 0, this);
    int id = LobbySessionGetState(m_session);
    record = g_lobbyRecord;
    record[0] = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "GTAG", name);
    LobbySessionSend(m_session, id, g_lobbyRecord, LobbyLoginCallback, this);
    LobbySessionGetResult(m_session, LobbySessionGetState(m_session));
    m_busy = true;
    m_requestDone = false;
    strcpy(m_userName, name);
    strncpy(m_gameName + 0x40, name, 0x20);     // m_loginName
    GetLobbyStatus();
}

void LobbyCallback(LobbyApiRefT *lobby, int event, void *user);

// FUNCTION: 0x001ba900
void LobbySessionCallback(int a, int b, int status, CLobbyClient *client)
{
    if (status == SESSIONRESULT_DONE) {
        LobbyApiRequest(client->m_lobby, 'sele', "MYGAME=1 GAMES=1 ROOMS=1 USERS=1 MESGS=1 STATS=1 RANKS=0",
                     LobbyCallback, client);
        client->m_sessionOpen = true;
        return;
    }
    SSessionError error;
    LobbySessionGetInfo(client->m_session, &error);
    client->m_failed = true;
    client->m_busy = false;
    client->m_lastError = LobbyTranslateError(error.m_w[3]);
    client->m_sessionOpen = false;
}

// FUNCTION: 0x001ba970
// Slot 8: opens a lobby session with the server `name` on `port` (the session's callback is LobbySessionCallback).
int CLobbyClient::ConnectToServer(const char *name, int port)
{
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    m_session = LobbySessionCreate(m_lobby, (const char *)LobbySessionMessages);     // a table of numbers, not a text
    LobbySessionGetResult(m_session, LobbySessionGetState(m_session));
    LobbySessionTransition(m_session, LOBBYSESSION_CONNECT, 0, this);
    int id = LobbySessionGetState(m_session);
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", name);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "PORT", port);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "TIME", 15000);
    LobbySessionSend(m_session, id, g_lobbyRecord, LobbySessionCallback, this);
    return GetLobbyStatus();
}

// FUNCTION: 0x001baa40
int CLobbyClient::DisconnectFromServer()
{
    LobbyApiDestroySession(m_session);
    m_session = 0;
    LobbyApiDisconnect(m_lobby, 0);
    m_loggedIn = false;
    return GetLobbyStatus();
}

// FUNCTION: 0x001baa70
// Reply to 'gcre' (CreateGame): we are in the new game; remembers its id and name.
void LobbyIdentCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    CLobbyClient *client = (CLobbyClient *)user;
    if (ev->m_error == 0) {
        client->m_joinConfirmed = false;
        client->m_joinPolls = 0;
        client->m_inGame = true;
        client->m_gameId = TagFieldGetNumber(TagFieldFind(ev->m_record, "IDENT"), -1);
        TagFieldGetString(TagFieldFind(ev->m_record, "NAME"), client->m_gameName, 0x20, "");
        return;
    }
    int status = LobbyTranslateError(ev->m_error);
    client->m_failed = true;
    client->m_busy = false;
    client->m_lastError = status;
}

// FUNCTION: 0x001baaf0
// Slot 11: makes a new game in our room ('gcre' with NAME/PASS/PARAMS/MINSIZE/MAXSIZE/SYSFLAGS/ROOM); LobbyIdentCallback
// takes the reply.
int CLobbyClient::CreateGame(const SLobbyCreateParams *params)
{
    int values[9];
    char text[0x84];
    memset(values, 0, sizeof values);
    for (int i = 0; i < 8; i++)
        values[i] = params->m_params[i];
    LobbyFormatInts9(values, text);
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", params->m_name);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PASS", params->m_password);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PARAMS", text);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "MINSIZE", 2);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "MAXSIZE", params->m_maxSize);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "SYSFLAGS", 0x40140);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "ROOM", *(int *)m_room);
    strcpy(m_gameName, params->m_name);
    strcpy(m_gameName + 0x20, params->m_password);      // m_gamePassword
    m_gameFlags = (char)params->m_params[3];
    m_playersCb = params->m_playersCb;
    m_playersArg = params->m_playersArg;
    LobbyListenerT leaveCb = params->m_leaveCb;
    char *rec = g_lobbyRecord;
    m_leaveCb = leaveCb;
    LobbyApiRefT *lobby = m_lobby;
    m_leaveArg = params->m_leaveArg;
    m_joinConfirmed = false;
    m_joinPolls = 0;
    m_game = 0;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    LobbyApiRequest(lobby, 'gcre', rec, LobbyIdentCallback, this);
    return GetLobbyStatus();
}

// FUNCTION: 0x001bace0
void LobbyCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    if (ev->m_error == 0) {
        ((CLobbyClient *)user)->m_requestDone = true;
        return;
    }
    int status = LobbyTranslateError(ev->m_error);
    CLobbyClient *client = (CLobbyClient *)user;
    client->m_failed = true;
    client->m_busy = false;
    client->m_lastError = status;
}

// FUNCTION: 0x001bad10
// Reply to a game join: remembers the game name.
void LobbyJoinCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    if (ev->m_error == 0) {
        CLobbyClient *client = (CLobbyClient *)user;
        client->m_inGame = true;
        client->m_joinConfirmed = false;
        client->m_joinPolls = 0;
        TagFieldGetString(TagFieldFind(ev->m_record, "NAME"), client->m_gameName, 0x20, "");
        return;
    }
    int status = LobbyTranslateError(ev->m_error);
    CLobbyClient *client = (CLobbyClient *)user;
    client->m_failed = true;
    client->m_busy = false;
    client->m_lastError = status;
}

// FUNCTION: 0x001bad70
// Joins a game ('gjoi', gameId >= 0), or only sends our USERPARAMS for the game we are in ('gset', gameId < 0).
int CLobbyClient::Join(const SLobbyRequest *request)
{
    int values[3];
    char text[0x24];
    memset(values, 0, sizeof values);
    values[0] = request->carIdLow;
    values[1] = request->carIdHigh;
    values[2] = request->flagsAndColour;
    LobbyFormatInts3(values, text);
    char *record = g_lobbyRecord;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    *record = 0;
    if (request->gameId < 0) {
        TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_gameName);
        TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "USERPARAMS", text);
        LobbyApiRequest(m_lobby, LOBBYCMD_GAMESET, g_lobbyRecord, LobbyCallback, this);
    } else {
        TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", request->name);
        TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PASS", request->password);
        TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "USERPARAMS", text);
        strcpy(m_gameName, request->name);
        strcpy(m_gameName + 0x20, request->password);       // m_gamePassword
        m_gameId = request->gameId;
        m_playersCb = (LobbyListenerT)request->playersCallback;
        m_playersArg = (int)request->userA;
        char *rec = g_lobbyRecord;
        m_leaveCb = (LobbyListenerT)request->eventCallback;
        LobbyApiRefT *lobby = m_lobby;
        m_leaveArg = (int)request->userB;
        m_joinConfirmed = false;
        m_joinPolls = 0;
        m_game = 0;
        LobbyApiRequest(lobby, 'gjoi', rec, LobbyJoinCallback, this);
    }
    for (int i = 0; i < 8; i++)
        m_playerParams[i][0] = 0;
    m_lastPlayerCount = -1;
    m_listedInGame = false;
    return GetLobbyStatus();
}

// FUNCTION: 0x001baf10
void LobbyGameCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    int error = ev->m_error;
    CLobbyClient *client = (CLobbyClient *)user;
    if (error == 0 || error == 'join' || error == 'ugam') {
        client->m_inGame = false;
        client->m_listedInGame = false;
        client->m_gameId = -1;
        client->m_game = 0;
        client->m_joinConfirmed = false;
        client->m_joinPolls = 0;
        client->m_gameName[0] = 0;
        client->m_requestDone = true;
        return;
    }
    int status = LobbyTranslateError(error);
    client->m_failed = true;
    client->m_busy = false;
    client->m_lastError = status;
}

// FUNCTION: 0x001baf70
// Slot 13: deletes the game if we own it, otherwise leaves it with 'glea'.
void CLobbyClient::LeaveCurrentGame()
{
    GetLobbyStatus();
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_game->m_name);
    if (IsGameOwner()) {
        TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "FORCE", "1");
        LobbyApiRequest(m_lobby, LOBBYCMD_GAMEDELETE, g_lobbyRecord, LobbyGameCallback, this);
    } else {
        TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "FORCE_LOCK", "1");
        LobbyApiRequest(m_lobby, LOBBYCMD_GAMELEAVE, g_lobbyRecord, LobbyGameCallback, this);
    }
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    GetLobbyStatus();
}

// FUNCTION: 0x001bb020
// The number of games in our room (not of the search of StartListGames).
// `if (!req) return req;` (returns the null handle itself, not a literal 0) gives the game's `jne L; ret; L: call` layout.
int CLobbyClient::GetNumRoomGames()
{
    int req = (int)m_roomGames;
    if (!req)
        return req;
    return LobbyRequestGetId(m_roomGames);
}

// FUNCTION: 0x001bb040
// Slot 15: reports the games first..first+count-1 of our room to `cb` (not those that
// already list this user's name), stopping when it returns false. `i` must be declared before `end`.
int CLobbyClient::ForAllGames(int first, int count, int unused, LobbyGameListCb cb, void *ctx)
{
    LobbyListUpdate(m_roomGames);
    int i = first;
    int end = first + count;
    for (; i < end; i++) {
        SLobbyGame *entry = (SLobbyGame *)LobbyListGet(m_roomGames, i);
        if (!entry)
            continue;
        bool found = false;
        for (int n = 0; n < entry->m_numPlayers; n++) {
            if (found)
                break;
            if (_stricmp(entry->m_players[n].m_name, m_userName) == 0)
                found = true;
        }
        if (found)
            continue;
        int params[9];
        memset(params, 0, sizeof params);
        LobbyParseInts(params, entry->m_params);
        unsigned sysFlags = entry->m_sysFlags;
        int flags = 0;                          // 1 started, 2 ranked, 4 locked
        if (sysFlags & LOBBYGAME_SYSFLAG_STARTED)
            flags = 1;
        if (sysFlags & 0x10000)
            flags |= 2;
        if (sysFlags & LOBBYGAME_SYSFLAG_LOCKED)
            flags |= 4;
        if (!cb(entry->m_name, entry->m_id, params[0], params[1], params[2], entry->m_numPlayers, entry->m_maxPlayers,
                entry->m_roomId, params[3], params[4], params[5], params[6], params[7], flags, ctx))
            return LOBBYREQ_DONE;
    }
    return GetLobbyStatus();
}

// FUNCTION: 0x001bb1e0
// Slot 46: starts the 'gsea' game search; `cb(count, arg)` is called when it finishes.
int CLobbyClient::StartListGames(int count, int room, bool async, void *cb, int arg)
{
    static int s_listKind = 4;                   // 0x0041A7A4: kind of the list of the games found (m_foundGames), always 4
    m_searchDoneCb = (LobbyListenerT)cb;
    m_searchCount = -1;
    m_searchDoneArg = arg;
    if (m_foundGames) {
        LobbyApiCloseList(m_lobby, s_listKind, m_foundGames);
        m_foundGames = 0;
    }
    s_listKind = 4;
    m_foundGames = LobbyApiOpenList(m_lobby, 4, 0, 0);
    LobbyListClear(m_foundGames);
    LobbyListChange(m_foundGames, 1);
    char *record = g_lobbyRecord;
    record[0] = 0;
    TagFieldSetNumber(record, LOBBY_RECORD_SIZE, "START", 0);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "COUNT", count);
    if (room != -1)
        TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "ROOM", room);
    if (async == 1)
        TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "ASYNC", 1);
    LobbyApiRequest(m_lobby, 'gsea', g_lobbyRecord, LobbyCountCallback, this);
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    return GetLobbyStatus();
}

// FUNCTION: 0x001bb310
// Reply to the search 'gsea': how many games will come (COUNT), or the translated error.
void LobbyCountCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    if (ev->m_error == 0) {
        CLobbyClient *client = (CLobbyClient *)user;
        client->m_searchCount = TagFieldGetNumber(TagFieldFind(ev->m_record, "COUNT"), 0);
        client->m_requestDone = true;
        return;
    }
    CLobbyClient *client = (CLobbyClient *)user;
    client->m_searchCount = 0;
    int status = LobbyTranslateError(ev->m_error);
    client->m_failed = true;
    client->m_busy = false;
    client->m_lastError = status;
}

// FUNCTION: 0x001bb370
// Slot 47: reports every game that the search found to `callback`; stops (with LOBBYREQ_DONE) when it returns false.
int CLobbyClient::ListGames(void *callback, void *user)
{
    LobbyListUpdate(m_foundGames);
    for (int i = 0; i < LobbyRequestGetId(m_foundGames); i++) {
        SLobbyGame *entry = (SLobbyGame *)LobbyListGet(m_foundGames, i);
        if (entry) {
            unsigned sysflags = entry->m_sysFlags;
            int flags = 0;                      // 1 started, 2 ranked, 4 locked
            if (sysflags & LOBBYGAME_SYSFLAG_STARTED)
                flags = 1;
            if (sysflags & 0x10000)
                flags |= 2;
            if (sysflags & LOBBYGAME_SYSFLAG_LOCKED)
                flags |= 4;
            int v[9];
            memset(v, 0, sizeof v);
            LobbyParseInts(v, entry->m_params);
            if (!((ListCallback)callback)(entry->m_name, entry->m_id, v[0], v[1], v[2],
                                          entry->m_numPlayers, entry->m_maxPlayers,
                                          entry->m_roomId, v[3], v[4], v[5], v[6], v[7],
                                          (unsigned char)flags, user))
                return LOBBYREQ_DONE;
        }
    }
    return GetLobbyStatus();
}

// FUNCTION: 0x001bb4b0
// Slot 17 (this=ECX, ret 0xC): reports one player of the room to a callback (not while in a game), then returns the request
// status.
int CLobbyClient::GetPlayerInLobby(int index, PlayerListCb cb, void *ctx)
{
    if (!m_inGame) {
        LobbyListUpdate(m_playerList);
        SLobbyUser *entry = (SLobbyUser *)LobbyListGet(m_playerList, index);
        if (entry) {
            char *name = entry->m_name;
            cb(name, entry->m_id, _stricmp(m_userName, name) == 0, 0, 0, 0, "", 1, ctx);
        }
    }
    return GetLobbyStatus();
}

// FUNCTION: 0x001bb530
// Looks a player up by name in the player list and reads their rank.
bool CLobbyClient::GetPlayerRank(const char *name, int *out)
{
    LobbyListUpdate(m_playerList);
    for (int i = 0; i < LobbyListCount(m_playerList); i++) {
        SLobbyUser *entry = (SLobbyUser *)LobbyListGet(m_playerList, i);
        if (entry && _stricmp(name, entry->m_name) == 0) {
            *out = entry->m_rank;
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x001bb5b0
// Slot 18: reports the players [first, last] of the room to `cb` while not in a game. The `last` it hands on is never true:
// `i` stays below `end`.
int CLobbyClient::ForAllPlayersInLobby(int first, int last, LobbyPlayerListCb cb, void *ctx)
{
    if (!m_inGame) {
        LobbyListUpdate(m_playerList);
        int end = Min(LobbyListCount(m_playerList), last + 1);
        for (int i = first; i < end; i++) {
            const SLobbyUser *entry = (const SLobbyUser *)LobbyListGet(m_playerList, i);
            const char *name = entry->m_name;
            cb(name, entry->m_id, _stricmp(m_userName, name) == 0, 0, 0, 0, "", i == end, ctx);
        }
    }
    return GetLobbyStatus();
}

// FUNCTION: 0x001bb690
// Slot 16: refreshes the list of the room's players and reads its size, which it doesn't return.
void CLobbyClient::GetNumPlayersInLobby()
{
    LobbyListUpdate(m_playerList);
    LobbyListCount(m_playerList);
}

// One player of a game seen from the start of the game: a row of the player table with the table's offset in front (in
// 0x1BB6B0 the row pointer is game + i * 0x64, without the table's 0x1C0).
struct SLobbyGameRow
{
    char     m_pad00[0x1c0];
    int      m_id;                          // +0x1C0
    char     m_name[0x10];                  // +0x1C4
    unsigned m_addr;                        // +0x1D4
    char     m_pad1d8[0x200 - 0x1d8];
    char     m_params[0x24];                // +0x200
    int      m_nextId;                      // +0x224
};

// FUNCTION: 0x001bb6b0
// Slot 19: reports the players of game `id` to `cb` (the callback of ForAllPlayersInLobby). While we are in
// a game that is our own, otherwise the game with that id in either list of games.
// The searches must leave by `break`, and "no game" must return on its own.
void CLobbyClient::ForAllPlayers(int a, int id, int b, int max, PlayerCallback cb, void *ctx)
{
    LobbyPlayerListCb report = (LobbyPlayerListCb)cb;
    if (m_inGame) {
        if (!m_game) {
            GetLobbyStatus();
            return;
        }
        for (int i = 0; i < 8; i++) {
            if (m_game->m_players[i].m_id) {
                SLobbyGameRow *player = (SLobbyGameRow *)((char *)m_game + i * 0x64);
                bool last;
                if (i == 7)
                    last = true;
                else
                    last = player->m_nextId == 0;
                int values[3];
                memset(values, 0, sizeof values);
                LobbyParseInts3(values, player->m_params);
                report(player->m_name, player->m_id, _stricmp(m_userName, player->m_name) == 0,
                       values[0], values[1], values[2], SocketInAddrGetText(player->m_addr), last, ctx);
            }
        }
    } else {
        SLobbyGame *game = 0;
        LobbyListUpdate(m_roomGames);
        for (int i = 0; i < LobbyRequestGetId(m_roomGames); i++) {
            game = (SLobbyGame *)LobbyListGet(m_roomGames, i);
            if (game && *(int *)game == id)
                break;
            game = 0;
        }
        if (!game) {
            for (int i = 0; i < LobbyRequestGetId(m_foundGames); i++) {
                game = (SLobbyGame *)LobbyListGet(m_foundGames, i);
                if (game && *(int *)game == id)
                    break;
                game = 0;
            }
        }
        if (!game) {
            GetLobbyStatus();
            return;
        }
        for (int i = 0; i < 8; i++) {
            if (game->m_players[i].m_id) {
                SLobbyGameRow *player = (SLobbyGameRow *)((char *)game + i * 0x64);
                bool last;
                if (i == 7)
                    last = true;
                else
                    last = player->m_nextId == 0;
                int values[3];
                memset(values, 0, sizeof values);
                LobbyParseInts3(values, player->m_params);
                report(player->m_name, player->m_id, _stricmp(m_userName, player->m_name) == 0,
                       values[0], values[1], values[2], SocketInAddrGetText(player->m_addr), last, ctx);
            }
        }
    }
    GetLobbyStatus();
}

// FUNCTION: 0x001bb910
int CLobbyClient::AbortRequest()
{
    m_failed = false;
    m_busy = false;
    m_requestDone = true;
    return m_lastError;
}

// FUNCTION: 0x001bb920
void CLobbyClient::StartGame()
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_gameName);
    LobbyApiRequest(m_lobby, 'gsta', g_lobbyRecord, (LobbyCallbackT)NullFunction, this);
}

// FUNCTION: 0x001bb970
bool CLobbyClient::HasLaunched()
{
    // bit 19: LOBBYGAME_SYSFLAG_STARTED
    if ((m_game->m_sysFlags >> 19) & 1) {
        return true;
    } else {
        return false;
    }
}

// FUNCTION: 0x001bb980
void CLobbyClient::LaunchComplete()
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_gameName);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "SYSFLAGS", m_game->m_sysFlags & ~LOBBYGAME_SYSFLAG_STARTED);
    LobbyApiRequest(m_lobby, LOBBYCMD_GAMESET, g_lobbyRecord, LobbyCallback, this);
}

// FUNCTION: 0x001bb9f0
// Slot 28: sends `count` bytes as the chat text "count,b0,b1,...,".
void CLobbyClient::SendBytesChat(const char *bytes, int count)
{
    const char *src = bytes;
    char text[0x308];
    char token[11];
    *g_lobbyRecord = 0;
    text[0] = 0;
    sprintf(text, "%d,", count);
    for (int left = count; left > 0; left--, src++) {
        sprintf(token, "%d,", (int)*src);
        strcat(text, token);
    }
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "TEXT", text);
    TagFieldSetFlags(g_lobbyRecord, LOBBY_RECORD_SIZE, "ATTR", 0x8004080);
    LobbyApiRequest(m_lobby, 'mesg', g_lobbyRecord, 0, 0);
}

// FUNCTION: 0x001bbae0
// Hands out the newest queued message (a stack, not a queue). The count must be in a local, the index [count - 1].
bool CLobbyClient::PopMessage(char **text, int *size, int unused)
{
    int count = g_lobbyMsgCount;
    if (count == 0)
        return false;
    *text = g_lobbyMessages[count - 1];
    *size = 0x80;
    g_lobbyMsgCount = count - 1;
    return true;
}

// FUNCTION: 0x001bbb20
int LobbyRoomHasFlag8(void *ctx, void *list, const int *entry)
{
    return entry[2] & 8;
}

// Our own address as text, which ProcessLoginState wrote.
// FUNCTION: 0x001bbb30
int CLobbyClient::GetAddressText(char *out)
{
    strcpy(out, m_addressText);
    return LOBBYREQ_DONE;
}

// FUNCTION: 0x001bbb60
// GetLobbyStatus again; the arguments are not used.
int CLobbyClient::GetLobbyStatusAgain(int a, int b)
{
    return GetLobbyStatus();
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
        m_requestDone = false;
        m_failed = false;
        m_sessionDropped = false;
        m_lastError = 0;
        LobbyApiRequest(m_lobby, 'lost', g_lobbyRecord, LobbyCallback, this);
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
        m_requestDone = false;
        m_failed = false;
        m_sessionDropped = false;
        m_lastError = 0;
        LobbyApiRequest(m_lobby, 'lost', g_lobbyRecord, LobbyCallback, this);
    }
}

// FUNCTION: 0x001bbd00
bool CLobbyClient::RegisterServerDisconnectCallback(int a, int b)
{
    m_disconnectCb = (LobbyListenerT)a;
    m_disconnectArg = b;
    return true;
}

// FUNCTION: 0x001bbd20
void CLobbyClient::GetRoomUserIn(const char *persona, int a, int b)
{
    if (m_lobby) {
        m_onlineCb = (LobbyOnlineHookT)a;
        char *record = g_lobbyRecord;
        m_onlineArg = b;
        *record = 0;
        TagFieldSetString(record, LOBBY_RECORD_SIZE, "PERS", persona);
        LobbyApiRequest(m_lobby, 'onln', g_lobbyRecord, LobbyOnlineCallback, this);
        m_busy = true;
        m_failed = m_requestDone = false;
        m_sessionDropped = false;
        m_lastError = 0;
    }
}

// FUNCTION: 0x001bbd90
// Second stage of the 'onln' lookup (reply of 'gget'): the game's name, its parameters and its flags.
void LobbyOnlineInfoCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    CLobbyClient *client = (CLobbyClient *)user;
    if (ev->m_error == 0) {
        char name[0x24];
        char paramStr[0x84];
        TagFieldGetString(TagFieldFind(ev->m_record, "NAME"), name, 0x24, "");
        TagFieldGetString(TagFieldFind(ev->m_record, "PARAMS"), paramStr, 0x84, "");
        unsigned sysFlags = TagFieldGetNumber(TagFieldFind(ev->m_record, "SYSFLAGS"), 0);
        bool ranked = ((sysFlags >> 16) & 1) != 0;
        int params[9];
        memset(params, 0, sizeof params);
        LobbyParseInts(params, paramStr);
        client->m_requestDone = true;
        if (client->m_onlineCb) {
            client->m_onlineCb(1, name, client->m_onlineRoom, client->m_onlineRI, client->m_onlineGameId, ranked,
                                params[3], client->m_onlineArg);
            client->m_onlineCb = 0;
            client->m_onlineArg = 0;
        }
    } else {
        if (client->m_onlineCb) {
            client->m_onlineCb(0, 0, client->m_onlineRoom, client->m_onlineRI, client->m_onlineGameId, 0, 0, client->m_onlineArg);
            client->m_onlineCb = 0;
            client->m_onlineArg = 0;
        }
        int status = LobbyTranslateError(ev->m_error);
        client->m_failed = true;
        client->m_busy = false;
        client->m_lastError = status;
    }
}

// FUNCTION: 0x001bbf20
// Reply of the 'onln' request: the persona's game id (G), RI and the name of its room (RM); with a game
// id a 'gget' follows.
void LobbyOnlineCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    CLobbyClient *client = (CLobbyClient *)user;
    if (ev->m_error == 0) {
        client->m_onlineGameId = TagFieldGetNumber(TagFieldFind(ev->m_record, "G"), -1);
        if (client->m_onlineGameId >= 0) {
            client->m_onlineRI = (char)TagFieldGetNumber(TagFieldFind(ev->m_record, "RI"), 0);
            TagFieldGetString(TagFieldFind(ev->m_record, "RM"), client->m_onlineRoom, 0x24, "");
            if (client->m_onlineGameId == 0) {
                client->m_requestDone = true;
                if (client->m_onlineCb) {
                    client->m_onlineCb(1, 0, client->m_onlineRoom, client->m_onlineRI, 0, 0, 0, client->m_onlineArg);
                    client->m_onlineCb = 0;
                    client->m_onlineArg = 0;
                }
                return;
            }
            char *record = g_lobbyRecord;
            *record = 0;
            TagFieldSetNumber(record, LOBBY_RECORD_SIZE, "IDENT", client->m_onlineGameId);
            LobbyApiRequest(client->m_lobby, 'gget', g_lobbyRecord, LobbyOnlineInfoCallback, client);
            return;
        }
        client->m_failed = true;
        client->m_busy = false;
        client->m_lastError = LobbyTranslateError('ugam');
    } else {
        if (client->m_onlineCb) {
            client->m_onlineCb(0, 0, 0, -1, -1, 0, 0, client->m_onlineArg);
            client->m_onlineCb = 0;
            client->m_onlineArg = 0;
        }
        int status = LobbyTranslateError(ev->m_error);
        client->m_busy = false;
        client->m_failed = true;
        client->m_lastError = status;
    }
}

// FUNCTION: 0x001bc090
// Slot 37: reports each room with flag 8 to `cb`, stopping when it returns false.
void CLobbyClient::ForAllLobbys(BuddyListCb cb, void *ctx)
{
    LobbyListSetFilter(m_roomList, 0, 1, LobbyRoomHasFlag8);
    LobbyListUpdate(m_roomList);
    for (int i = 0; i < LobbyListCount(m_roomList); i++) {
        SLobbyRoom *room = (SLobbyRoom *)LobbyListGet(m_roomList, i);
        if (room) {
            bool last = i == LobbyListCount(m_roomList) - 1;
            if (!cb(room->m_id, room->m_name, room->m_numPlayers, room->m_limit, last, ctx)) {
                GetLobbyStatus();
                return;
            }
        }
    }
    GetLobbyStatus();
}

// FUNCTION: 0x001bc150
// Slot 38: moves to room `id` of the room list ('move'); fails with 'urom' for an unknown id.
int CLobbyClient::SelectRoom(int id)
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetNumber(record, LOBBY_RECORD_SIZE, "IDENT", id);
    LobbyListSetFilter(m_roomList, 0, 1, LobbyRoomHasFlag8);
    LobbyListUpdate(m_roomList);
    m_room = 0;
    for (int i = 0; i < LobbyListCount(m_roomList); i++) {
        if (m_room)
            break;
        char *entry = (char *)LobbyListGet(m_roomList, i);
        if (entry && *(int *)entry == id) {
            m_room = entry;
            m_roomId = *(int *)entry;
            m_busy = true;
            m_requestDone = false;
            m_failed = false;
            m_sessionDropped = false;
            m_lastError = 0;
            LobbyApiRequest(m_lobby, LOBBYCMD_MOVE, g_lobbyRecord, LobbyCallback, this);
            return GetLobbyStatus();
        }
    }
    m_failed = true;
    m_busy = false;
    m_lastError = LobbyTranslateError('urom');
    return LOBBYREQ_FAILED;
}
void LobbyNewCallback(LobbyApiRefT *lobby, int event, void *user);

// FUNCTION: 0x001bc250
// Slot 39: asks the server for news record `id`; `hook` is called from LobbyNewCallback.
void CLobbyClient::RequestNews(int id, NewsHookT hook, int arg)
{
    if (m_lobby) {
        m_newsCb = (LobbyNewHookT)hook;
        m_newsArg = arg;
        m_newsId = id;
        const char *info = (const char *)LobbyApiGetInfo(m_lobby, 'conf');
        TagFieldGetString(TagFieldFind(info, "NEWS_URL"), g_lobbyRecord, LOBBY_RECORD_SIZE, "");
        char *record = g_lobbyRecord;
        *record = 0;
        TagFieldSetNumber(record, LOBBY_RECORD_SIZE, "NAME", m_newsId);
        record = g_lobbyRecord;
        m_busy = true;
        m_requestDone = false;
        m_failed = false;
        m_sessionDropped = false;
        m_lastError = 0;
        LobbyApiRequest(m_lobby, 'news', record, LobbyNewCallback, this);
    }
}

// FUNCTION: 0x001bc310
// The hook's first param is bool (sete dl; push edx, no zero-extend); the success code is written inline twice.
void LobbyNewCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    CLobbyClient *client = (CLobbyClient *)user;
    if (ev->m_error == client->m_newsId + 'new0') {
        client->m_requestDone = true;
    } else {
        int status = LobbyTranslateError(ev->m_error);
        client->m_failed = true;
        client->m_busy = false;
        client->m_lastError = status;
    }
    if (client->m_newsCb) {
        client->m_newsCb(ev->m_error == client->m_newsId + 'new0', ev->m_record, client->m_newsArg);
        client->m_newsCb = 0;
        client->m_newsArg = 0;
    }
}

// FUNCTION: 0x001bc380
void *CLobbyClient::GetAlternateAccountName(int index)
{
    return m_alternateNames[index];
}

// FUNCTION: 0x001bc3a0
// Slot 42: sends our own three numbers (USERPARAMS) for the game we are in ('gset') and takes over the two callbacks.
void CLobbyClient::SetGameParams(const SLobbyGameParams *params)
{
    int values[3];
    char text[0x24];
    memset(values, 0, sizeof values);
    values[0] = params->m_params[0];
    values[1] = params->m_params[1];
    values[2] = params->m_params[2];
    LobbyFormatInts3(values, text);
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", params->m_name);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "USERPARAMS", text);
    m_playersCb = params->m_playersCb;
    m_playersArg = params->m_playersArg;
    record = g_lobbyRecord;
    m_leaveCb = params->m_leaveCb;
    m_leaveArg = params->m_leaveArg;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    LobbyApiRequest(m_lobby, LOBBYCMD_GAMESET, record, LobbyCallback, this);
    GetLobbyStatus();
}

// FUNCTION: 0x001bc480
// Slot 43: the owner changes the settings of the game ('gset' with ROOM/MAXSIZE/MINSIZE/PARAMS).
int CLobbyClient::ChangeGame(const SLobbyCreateParams *params)
{
    int values[9];
    char text[0x84];
    memset(values, 0, sizeof values);
    for (int i = 0; i < 8; i++)
        values[i] = params->m_params[i];
    LobbyFormatInts9(values, text);
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", params->m_name);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PASS", params->m_password);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "ROOM", *(int *)m_room);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "MAXSIZE", params->m_maxSize);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "MINSIZE", 2);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PARAMS", text);
    strcpy(m_gameName, params->m_name);
    strcpy(m_gameName + 0x20, params->m_password);      // m_gamePassword
    m_playersCb = params->m_playersCb;
    m_playersArg = params->m_playersArg;
    char *rec = g_lobbyRecord;
    m_leaveCb = params->m_leaveCb;
    LobbyApiRefT *lobby = m_lobby;
    m_leaveArg = params->m_leaveArg;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    LobbyApiRequest(lobby, LOBBYCMD_GAMESET, rec, LobbyCallback, this);
    return GetLobbyStatus();
}

// FUNCTION: 0x001bc640
// Slot 44: describes the game we are in: its id and name and our USERPARAMS.
int CLobbyClient::GetGameParams(SLobbyGameParams *out)
{
    const char *own = 0;
    for (int i = 0; i < m_game->m_numPlayers; i++) {
        if (own)
            break;
        if (_stricmp(m_game->m_players[i].m_name, m_userName) == 0)
            own = (const char *)&m_game->m_players[i];
    }
    int params[3];
    LobbyParseInts3(params, own + 0x40);
    out->m_gameId = GetGameID();
    out->m_name = m_game->m_name;
    out->m_password = 0;
    out->m_params[0] = params[0];
    out->m_params[1] = params[1];
    out->m_params[2] = params[2];
    out->m_playersCb = m_playersCb;
    out->m_playersArg = m_playersArg;
    out->m_leaveCb = m_leaveCb;
    out->m_leaveArg = m_leaveArg;
    return GetLobbyStatus();
}

// FUNCTION: 0x001bc710
// Fills in the joined game's description for the screens.
void CLobbyClient::GetGameInfo(SLobbyGameInfo *out)
{
    int parsed[9];
    LobbyParseInts(parsed, m_game->m_params);
    int *info = (int *)out;
    info[0] = (int)m_game->m_name;
    info[1] = (int)(m_gameName + 0x20);         // the password
    info[2] = m_game->m_maxPlayers;
    for (int i = 0; i < 8; i++)
        info[3 + i] = parsed[i];
    info[0xb] = (int)m_playersCb;
    info[0xc] = m_playersArg;
    info[0xd] = (int)m_leaveCb;
    info[0xe] = m_leaveArg;
    GetLobbyStatus();
}

// FUNCTION: 0x001bc7c0
void *CLobbyClient::GetSessionKey()
{
    return m_sessionKey;
}

// FUNCTION: 0x001bc7d0
bool CLobbyClient::IsGameOwner()
{
    if (_stricmp(m_game->m_owner, m_userName) == 0) {
        return true;
    }
    return false;
}

// FUNCTION: 0x001bc7f0
bool CLobbyClient::AmIInGame()
{
    return m_inGame;
}

// FUNCTION: 0x001bc800
int CLobbyClient::GetGameID()
{
    return m_gameId;
}

// FUNCTION: 0x001bc810
bool CLobbyClient::IsLoggedIn()
{
    return m_loggedIn;
}

// FUNCTION: 0x001bc820
// Slot 48: sends a chat line ('mesg'); the attribute word tells whether we are in a game.
bool CLobbyClient::SendChat(const char *text)
{
    if (m_lobby && m_loggedIn) {
        char *record = g_lobbyRecord;
        *record = 0;
        TagFieldSetString(record, LOBBY_RECORD_SIZE, "TEXT", text);
        if (m_inGame)
            TagFieldSetFlags(g_lobbyRecord, LOBBY_RECORD_SIZE, "ATTR", 0x40000088);
        else
            TagFieldSetFlags(g_lobbyRecord, LOBBY_RECORD_SIZE, "ATTR", 0x40000008);
        LobbyApiRequest(m_lobby, 'mesg', g_lobbyRecord, 0, 0);
        return true;
    }
    return false;
}

// FUNCTION: 0x001bc8c0
bool CLobbyClient::RegisterChatMessageCallback(int a, int b)
{
    m_chatCb[0] = a;
    m_chatCb[1] = b;
    return true;
}

// FUNCTION: 0x001bc8e0
int LobbyCompareEntries(void *ctx, void *list, const char *a, const char *b)
{
    return _stricmp(a + 8, b + 8);
}

// FUNCTION: 0x001bc900
// Slot 50: the owner kicks a player (`record` is its name): 'mesg' (PRIV) tells the player when his link failed, then
// 'gset' with KICK.
void CLobbyClient::KickPlayer(const void *record, int reason)
{
    if (m_inGame && IsGameOwner()) {
        const char *who = (const char *)record;
        if (reason == KICKREASON_NO_LINK) {
            char *buf = g_lobbyRecord;
            *buf = 0;
            TagFieldSetString(buf, LOBBY_RECORD_SIZE, "PRIV", who);
            TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "TEXT", who);
            TagFieldSetFlags(g_lobbyRecord, LOBBY_RECORD_SIZE, "ATTR", 0x20014008);
            LobbyApiRequest(m_lobby, 'mesg', g_lobbyRecord, 0, 0);
        }
        char *buf = g_lobbyRecord;
        *buf = 0;
        TagFieldSetString(buf, LOBBY_RECORD_SIZE, "NAME", m_game->m_name);
        TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "KICK", who);
        LobbyApiRequest(m_lobby, LOBBYCMD_GAMESET, g_lobbyRecord, LobbyCallback, this);
    }
    GetLobbyStatus();
}

// FUNCTION: 0x001bc9f0
void *CLobbyClient::GetCurrentLobbyName()
{
    return m_room + 0x1c;
}

// FUNCTION: 0x001bca00
int CLobbyClient::GetFreeSlots()
{
    if (m_inGame && m_game)
        return m_game->m_maxPlayers - m_game->m_numPlayers;
    return 0;
}

// FUNCTION: 0x001bca20
// The server's four-letter error code as the game's error number.
// ONLY-MATCHING: the result must be read back through a reference, for the callers' sake (0x1BAF10, 0x1BC310).
int LobbyTranslateError(int code)
{
    int status = 0;
    switch (code) {
    case 'asta': status = -1049; break;
    case 'ajoi': status = -50; break;
    case 'aght': status = -1048; break;
    case 'aunr': status = -1027; break;
    case 'badc': status = -1025; break;
    case 'auth': status = -1011; break;
    case 'blak': status = -1029; break;
    case 'born': status = -1032; break;
    case 'bogu': status = -1007; break;
    case 'busy': status = -55; break;
    case 'cdev': status = -1045; break;
    case 'canc': status = -1052; break;
    case 'chal': status = -1017; break;
    case 'defp': status = -1004; break;
    case 'dber': status = -1002; break;
    case 'chet': status = -1036; break;
    case 'dete': status = -1009; break;
    case 'down': status = -2; break;
    case 'disa': status = -1018; break;
    case 'dupl': status = -7; break;
    case 'elen': status = -49; break;
    case 'econ': status = -43; break;
    case 'filt': status = -37; break;
    case 'gend': status = -1033; break;
    case 'full': status = -17; break;
    case 'ghst': status = -1046; break;
    case 'iadr': status = -45; break;
    case 'host': status = -27; break;
    case 'gpar': status = -40; break;
    case 'igam': status = -44; break;
    case 'imst': status = -1000; break;
    case 'igno': status = -1016; break;
    case 'inam': status = -48; break;
    case 'inop': status = -1051; break;
    case 'ingm': status = -28; break;
    case 'inps': status = -1044; break;
    case 'ipas': status = -47; break;
    case 'invp': status = -22; break;
    case 'iper': status = -1001; break;
    case 'kick': status = -1010; break;
    case 'join': status = -1040; break;
    case 'itrn': status = -1039; break;
    case 'kikh': status = -1020; break;
    case 'logn': status = -6; break;
    case 'lock': status = -38; break;
    case 'mail': status = -1030; break;
    case 'maut': status = -1005; break;
    case 'many': status = -1035; break;
    case 'maxp': status = -1003; break;
    case 'miss': status = -21; break;
    case 'maxt': status = -1042; break;
    case 'neml': status = -42; break;
    case 'nfnd': status = -52; break;
    case 'new0': status = -1012; break;
    case 'nepl': status = -1047; break;
    case 'ngam': status = -34; break;
    case 'nkik': status = -1028; break;
    case 'nght': status = -54; break;
    case 'nlok': status = -1059; break;
    case 'nown': status = -36; break;
    case 'nmem': status = -1055; break;
    case 'npla': status = -46; break;
    case 'nrom': status = -33; break;
    case 'npri': status = -32; break;
    case 'nspc': status = -51; break;
    case 'over': status = -1024; break;
    case 'onln': status = -1026; break;
    case 'nsrv': status = -1038; break;
    case 'part': status = -1054; break;
    case 'paut': status = -1006; break;
    case 'pass': status = -20; break;
    case 'pmal': status = -1031; break;
    case 'quit': status = -1022; break;
    case 'pset': status = -1013; break;
    case 'rang': status = -26; break;
    case 'raut': status = -41; break;
    case 'rank': status = -1021; break;
    case 'room': status = -35; break;
    case 'self': status = -29; break;
    case 'same': status = -1015; break;
    case 'rsrv': status = -39; break;
    case 'serv': status = -56; break;
    case 'soon': status = -1023; break;
    case 'shar': status = -1061; break;
    case 'spam': status = -1034; break;
    case 'team': status = -1041; break;
    case 'strt': status = -1008; break;
    case 'time': status = -12; break;
    case 'tooy': status = -1037; break;
    case 'tmip': status = -1060; break;
    case 'tosa': status = -1014; break;
    case 'ufmt': status = -1050; break;
    case 'tsta': status = -1043; break;
    case 'ugam': status = -25; break;
    case 'umac': status = -31; break;
    case 'ulst': status = -30; break;
    case 'urom': status = -23; break;
    case 'uust': status = -1056; break;
    case 'uusr': status = -24; break;
    case 'uviw': status = -1053; break;
    case 'xist': status = -53; break;
    case 'wolf': status = -1019; break;
    }
    const int &result = status;
    return result;
}

// ---- Leaderboards (rank queries) ----

// FUNCTION: 0x001bd0a0
bool CLobbyClient::OpenRankQuery(const char *product)
{
    m_rankQuery = RankQueryCreate(m_lobby, 0);
    RankQueryOpen(m_rankQuery, product, LobbyCallback, this);
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    m_busy = true;
    return true;
}

enum { RANK_START_OWN_PLACE = -0x5d };      // instead of a first row: the rows around the player himself

// FUNCTION: 0x001bd0e0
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

// The requests below select a leaderboard by three numbers, one per level of the server's lists: the group (0 around the player,
// 1 from the top, 2 friends), the board and its entry (track or junction). LOBBYREQ_FAILED when there is none, or not sent.

// The rows from `start` on; count -1: as many as the server likes.
// FUNCTION: 0x001bd150
int CLobbyClient::RequestRankRange(int group, int board, int entry, int start, int count)
{
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, group, board, entry) != 0)
        return LOBBYREQ_FAILED;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    if (RankQueryRequest(m_rankQuery, 0, start, count, 0, 0, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// Asks for the rows around the player's own place ("my leaderboard").
// FUNCTION: 0x001bd1d0
int CLobbyClient::RequestRankAroundSelf(int group, int board, int entry, int count)
{
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, group, board, entry) != 0)
        return LOBBYREQ_FAILED;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    m_busy = true;
    if (RankQueryRequest(m_rankQuery, 0, RANK_START_OWN_PLACE, count, 0, 0, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// The rows of the players named (the friends).
// FUNCTION: 0x001bd250
int CLobbyClient::RequestRankUsers(int group, int board, int entry, int start, const void *users,
                                   int numUsers)
{
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, group, board, entry) != 0)
        return LOBBYREQ_FAILED;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    if (RankQueryRequest(m_rankQuery, 0, start, numUsers, users, numUsers, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// FUNCTION: 0x001bd2d0
// The player's own row: an empty name, which the library sends as "$".
int CLobbyClient::RequestRankSelf(int group, int board, int entry)
{
    char self[2];
    self[0] = 0;
    self[1] = 0;
    const char *users = self;
    RankQueryReset(m_rankQuery, 1);
    if (RankQuerySelectBoard(m_rankQuery, group, board, entry) != 0)
        return LOBBYREQ_FAILED;
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    if (RankQueryRequest(m_rankQuery, 0, 0, 1, &users, 1, LobbyCallback, this) != 0)
        return LOBBYREQ_FAILED;
    return GetLobbyStatus();
}

// FUNCTION: 0x001bd370
// One column of a row of the leaderboard as text. LOBBYREQ_DONE, or LOBBYREQ_FAILED when there is no such row or column.
int CLobbyClient::GetRankField(int column, int entry, char *buf, int size)
{
    if (entry >= 0 && entry < RankQueryCount(m_rankQuery))
        return RankQueryGetField(m_rankQuery, column, entry, buf, size) ? LOBBYREQ_DONE : LOBBYREQ_FAILED;
    return LOBBYREQ_FAILED;
}

// FUNCTION: 0x001bd3c0
// The entry flagged as the local user's (flag bit 0), or -1.
int CLobbyClient::FindOwnRankEntry()
{
    for (int i = 0; i < RankQueryCount(m_rankQuery); i++) {
        unsigned flags;
        if (RankQueryGetFlags(m_rankQuery, i, &flags) != 0)
            return -1;
        if (flags & 1)
            return i;
    }
    return -1;
}

// FUNCTION: 0x001bd420
// Builds the ranking record (time, reporter, authority, venue, then name/team/weight per player)
// followed by the race results, and sends it as a 'rank' command.
int CLobbyClient::SubmitRanking(char *record, const char *results, int size)
{
    *record = 0;
    TagFieldSetDate(record, size, "WHEN", g_lobbyPlayInfo.uWhen);
    TagFieldSetString(record, size, "REPT", m_userName);
    TagFieldSetString(record, size, "AUTH", g_lobbyPlayInfo.aAuth);
    TagFieldSetNumber(record, size, "VENUE", 0);
    for (int i = 0; i < g_lobbyPlayInfo.iCount; i++) {
        char tag[32];
        sprintf(tag, "NAME%d", i);
        TagFieldSetString(record, size, tag, g_lobbyPlayInfo.aOpp[i].aName);
        sprintf(tag, "TEAM%d", i);
        TagFieldSetNumber(record, size, tag, i);
        sprintf(tag, "WEIGHT%d", i);
        TagFieldSetNumber(record, size, tag, 0);
    }
    strncat(record, results, size);
    m_busy = true;
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    LobbyApiRequest(m_lobby, LOBBYCMD_RANK, record, LobbyCallback, this);
    return GetLobbyStatus();
}

// FUNCTION: 0x001bd550
// The game's owner deletes it; anyone else leaves.
int CLobbyClient::LeaveGame()
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_game->m_name);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "FORCE", "1");
    if (IsGameOwner())
        LobbyApiRequest(m_lobby, LOBBYCMD_GAMEDELETE, g_lobbyRecord, LobbyGameCallback, this);
    else
        LobbyApiRequest(m_lobby, LOBBYCMD_GAMELEAVE, g_lobbyRecord, LobbyGameCallback, this);
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    m_busy = true;
    return GetLobbyStatus();
}

// FUNCTION: 0x001bd5f0
int CLobbyClient::MoveToLobby()
{
    char *record = g_lobbyRecord;
    *record = 0;
    LobbyApiRequest(m_lobby, LOBBYCMD_MOVE, record, LobbyCallback, this);
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    m_busy = true;
    return GetLobbyStatus();
}

// ---- Player feedback, web texts and locking the game ----

// FUNCTION: 0x001bd630
// persona is reloaded from its stack slot at every use in the game, as if its address escaped
// (debug code, presumably); a volatile parameter reproduces that (MATCH_VOLATILE: plain pointer differs).
void CLobbyClient::ReportPlayer(const char *MATCH_VOLATILE persona, int feedback)
{
    const char *type;
    switch (feedback) {
    case FEEDBACK_HONEST:       type = "honest"; break;
    case FEEDBACK_GOOD_SESSION: type = "goodsession"; break;
    case FEEDBACK_BAD_NAME:     type = "badname"; break;
    case FEEDBACK_LANGUAGE:
    case FEEDBACK_LANGUAGE_VOICE:
                                type = "language"; break;
    case FEEDBACK_CHEATING:     type = "cheating"; break;
    case FEEDBACK_SCREAMING:    type = "screaming"; break;
    case FEEDBACK_HARASSMENT:   type = "harassment"; break;
    default:                    type = persona; break;
    }
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "PERS", persona);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "TYPE", type);
    LobbyApiRequest(m_lobby, LOBBYCMD_REPORT, g_lobbyRecord, 0, 0);
}

// Starts a tag record with its first field. ReportMessage must use this helper.
static __forceinline void TagFieldStartString(char *buf, int size, const char *tag, const char *value)
{
    buf[0] = 0;
    TagFieldSetString(buf, size, tag, value);
}

// A complaint about a message instead of a player. The linker expands it into its only caller, CB3OnlineFeedbackPage::PollPrompt
// (0x97EE0); that its texts stand among this file's (0x3B1390, 0x3B13BC, 0x3B143C) says that it belongs here.
extern __forceinline void CLobbyClient::ReportMessage(const char *persona)
{
    TagFieldStartString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PERS", persona);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "TYPE", "language");
    LobbyApiRequest(m_lobby, LOBBYCMD_REPORT, g_lobbyRecord, 0, 0);
}

// FUNCTION: 0x001bd6f0
// Polls the web text transfer. Returns the text length when complete, 0 while in progress, and a
// negative value on error, on timeout, or when the server sent an HTML page instead of text.
int CLobbyClient::ReceiveWebText()
{
    if (--m_webPollsLeft <= 0)
        return -1;
    ProtoHttpUpdate(m_webHttp);
    if (m_webSize <= 0) {
        m_webSize = ProtoHttpStatus(m_webHttp, HTTPSEL_BODY_SIZE);
        if (m_webSize <= 0)
            return 0;
    }
    if (m_webText == 0) {
        int tmp0 = m_webSize;
        m_webText = (char *)g_onlineAlloc(tmp0 + 1, 0);
    }
    int received = ProtoHttpRecv(m_webHttp, m_webText + m_webReceived, 1, m_webSize - m_webReceived);
    if (received < 0)
        return received;
    m_webReceived += received;
    if (m_webReceived + 1 < m_webSize)
        return 0;
    const char *doctype = "<!DOCTYPE";
    const char *html = "<html>";
    if (_strnicmp(m_webText, doctype, strlen(doctype)) == 0)
        return -1;
    if (_strnicmp(m_webText, html, strlen(html)) == 0)
        return -1;
    m_webText[m_webReceived] = 0;
    return m_webReceived;
}

// FUNCTION: 0x001bd830
void CLobbyClient::FreeWebText()
{
    if (m_webText) {
        g_onlineFree(m_webText);
        m_webText = 0;
    }
    if (m_webHttp) {
        ProtoHttpDestroy(m_webHttp);
        m_webHttp = 0;
    }
}

// FUNCTION: 0x001bd870
int CLobbyClient::UnlockGame()
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_game->m_name);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "SYSFLAGS", m_game->m_sysFlags & ~LOBBYGAME_SYSFLAG_LOCKED);
    LobbyApiRequest(m_lobby, LOBBYCMD_GAMESET, g_lobbyRecord, LobbyCallback, this);
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    m_busy = true;
    return GetLobbyStatus();
}

// FUNCTION: 0x001bd8f0
int CLobbyClient::LockGame()
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_game->m_name);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "SYSFLAGS", m_game->m_sysFlags | LOBBYGAME_SYSFLAG_LOCKED);
    LobbyApiRequest(m_lobby, LOBBYCMD_GAMESET, g_lobbyRecord, LobbyCallback, this);
    m_requestDone = false;
    m_failed = false;
    m_sessionDropped = false;
    m_lastError = 0;
    m_busy = true;
    return GetLobbyStatus();
}

// FUNCTION: 0x001bd970
// The machine address of the player `id` in the lobby's list, or 0.
void *CLobbyClient::GetMachineAddress(int id)
{
    LobbyListUpdate(m_playerList);
    for (int i = 0; i < LobbyListCount(m_playerList); i++) {
        SLobbyUser *user = (SLobbyUser *)LobbyListGet(m_playerList, i);
        if (user && user->m_id == id)
            return user->m_machineAddress;
    }
    return 0;
}

// ==== data this file owns (values and order from the XBE) ====
char g_lobbyMessages[8][0x80];                           // 0x0049F148
char *g_lobbyRecord;                                     // 0x0049F548
LobbyApiGameT g_lobbyPlayInfo;                           // 0x0049F550 (0x4E0 bytes)
int g_lobbyMsgCount;                                     // 0x0049FA30
char g_unknown49FA34[0x20];                              // 0x0049FA34 nothing touches it (the PS2 version has _gEncryptionKeyBuffer of this size)
