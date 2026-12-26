// The EA lobby client's own file (config/tu_split.csv tu 534, 0x1B8DE0-0x1BD0A0, .CRT$XCU segment
// 507; vtable 0x3AC6F8, include/cg1/lobbyclient.h). Wave 4 decompiled the memory hooks, the small
// virtual slots and the callbacks; the request/response machinery (0x1B8DE0-0x1B9050,
// 0x1B9230-0x1BA9xx, 0x1BC090-0x1BC710) is not attempted yet. The error switch 0x1BCA20 is at the end (esc95).
#include "core/consts/barrier.h"

const float krTickRange = 4294967300.0f;                                // 2^32: the high half of a 64-bit number as a float

#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "cg1/lobbyclient.h"
#include "eaonline/lobbyroom.h"
#include "cg1/netconn.h"
#include "cg1/netclock.h"
#include "core/maths.h"
#include "frontend/online/onlinefe.h"    // SLobbyRequest (Join)
#include "cg1/buddyclient.h"

// The file's own constants, in the game's order (row 544 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
extern const char *const g_lobbyLanguages[12] = {        // 0x003A78A4
    "en", "en", "ja", "de", "fr", "es", "it", "ko", "en", "pt", "nl", "sv",
};
// The buddy client's two tables (read by CBuddyClient::Connect 0x1BDBD0, online_007.cpp).
extern const char kBuddyResource[] = "/XBL/BURNOUT-CONSOLE-2005";       // 0x003A78D4
extern const char *const g_buddyLocales[12] = {          // 0x003A78F0
    "en", "en", "ja", "de", "fr", "es", "it", "ko", "en", "pt", "nl", "sv",
};

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants544(float r) { return r * krTickRange; }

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
typedef void (*LobbyNewHookT)(bool, const char *, int);
#define LB_PRESENCECB(o)   LOBBY_AT(o, LobbyHookT, 0x40c)
#define LB_PRESENCEARG(o)  LOBBY_AT(o, int, 0x410)
#define LB_46C(o)          LOBBY_AT(o, int, 0x46c)
#define LB_NEWCB(o)        LOBBY_AT(o, LobbyNewHookT, 0x470)
#define LB_NEWARG(o)       LOBBY_AT(o, int, 0x474)
#define LB_DONECB(o)       LOBBY_AT(o, LobbyHookT, 0x480)
#define LB_DONEARG(o)      LOBBY_AT(o, int, 0x484)
#define LB_23(o)           LOBBY_AT(o, bool, 0x23)
#define LB_4B0(o)          LOBBY_AT(o, void *, 0x4b0)
#define LB_PLUGFLAG(o)     LOBBY_AT(o, bool, 0x4cf)
extern const char g_lobbyRequestData[];     // 0x3830E0
static int s_listKind = 4;                   // 0x41A7A4: kind of the list m_3ec was created with
#define LB_4CE(o)          LOBBY_AT(o, bool, 0x4ce)

// ---- r3_cg1 ----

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
                pair->m_out.m_hdr.type = 1;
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
        client->m_aborted = false;
        client->m_failed = false;
        client->m_connected = false;
        client->m_userId = -1;
        client->m_loggedIn = false;
        client->m_game = 0;
        LB_25(client) = false;
        LB_28(client) = 0;
        LB_2C(client) = 0;
        LB_HOSTPOLLS(client) = 0;
        LB_23(client) = false;
        client->m_resultReady = true;
        int status = LobbyTranslateError(ev->m_error);
        client->m_failed = true;
        client->m_busy = false;
        client->m_resultCount = status;
        if (ev->m_error == 'serv' && NetConnStatus('conn', 0, 0) == '-dup') {
            client->m_failed = true;
            client->m_busy = false;
            client->m_resultCount = -0x35;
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
// Chat/presence message callback: 'N' and 'T' of the reply record; either queues a comma separated list of
// numbers into g_lobbyMessages (flag 0x8000000, at most 8 queued) or hands the text to the buddy callback.
void LobbyMsgCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    CLobbyClient *client = (CLobbyClient *)user;
    LobbyEventTrace(lobby, ev);
    char name[0x40];
    char tmp[0x201];
    char text[0x201];
    TagFieldGetString(TagFieldFind(ev->m_record, "N"), name, 0x40, g_lobbyRequestData);
    TagFieldGetString(TagFieldFind(ev->m_record, "T"), text, 0x201, g_lobbyRequestData);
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
    typedef void (*BuddyMsgT)(const char *name, const char *record, int arg);
    if (flags & 0x20000000) {
        LB_4CE(client) = true;
        return;
    }
    if (flags & 0x40000000) {
        if ((client->m_connected && (flags & 0x80)) || (!client->m_connected && !(flags & 0x80))) {
            TagFieldGetString(TagFieldFind(ev->m_record, "T"), g_lobbyRecord, 0x400, g_lobbyRequestData);
            BuddyMsgT cb = (BuddyMsgT)client->m_buddyCb[0];
            if (cb)
                cb(name, g_lobbyRecord, client->m_buddyCb[1]);
        }
        return;
    }
    if (flags & 0x8000000)
        return;
    if ((client->m_connected && (flags & 0x80)) || (!client->m_connected && !(flags & 0x80))) {
        BuddyMsgT cb = (BuddyMsgT)client->m_buddyCb[0];
        if (cb)
            cb(name, g_lobbyRecord, client->m_buddyCb[1]);
    }
}


// FUNCTION: 0x001b9480 ?Func_1B9480@CLobbyClient@@QAE_NHP6AXPAX@Z010H@Z
// (Matches since escapesweep dropped &g_lobbyMsgCount from the driver's escape array: escaping it moved the first
// SetHandler call's `0,lobby` pushes after the m_lobby/g_lobbyMsgCount stores.)
// Opens the lobby connection: builds the tagged startup record, creates the library handle, registers
// the push/message/disconnect/play handlers and the five lists, and resets every piece of session state.
bool CLobbyClient::Func_1B9480(int port, void (*cbA)(void *), void *userA, void (*cbB)(void *), void *userB,
                               int language)
{
    char tags[0x100];
    m_language = g_lobbyLanguages[language];
    tags[0] = 0;
    TagFieldSetString(tags, 0x100, "VERS", "FLM/A1");
    TagFieldSetString(tags, 0x100, "SKU", "FLAME");
    TagFieldSetString(tags, 0x100, "SLUS", "SLUS-FLAME");
    TagFieldSetString(tags, 0x100, "LANG", m_language);
    TagFieldSetString(tags, 0x100, "FROM", g_lobbyRequestData);
    TagFieldSetString(tags, 0x100, "MID", LobbyGetMachineId());
    LobbyApiRefT *lobby = m_lobby = LobbyApiCreate(tags, 0, 0);
    g_lobbyMsgCount = 0;
    m_busy = false;
    m_aborted = false;
    m_490[0] = (int)LobbyApiSetHandler(lobby, 0, LobbyPushCallback, this);
    m_490[1] = (int)LobbyApiSetHandler(m_lobby, 1, LobbyMsgCallback, this);
    m_490[2] = (int)LobbyApiSetHandler(m_lobby, 3, LobbyDiscCallback, this);
    m_490[3] = (int)LobbyApiSetHandler(m_lobby, 4, LobbyPlayCallback, this);
    m_3e4 = LobbyApiOpenList(m_lobby, 0, 0, 0);
    m_request = LobbyApiOpenList(m_lobby, 5, 0, 0);
    m_3ec = LobbyApiOpenList(m_lobby, 4, 0, 0);
    m_3f0 = LobbyApiOpenList(m_lobby, 1, 0, 0);
    LobbyListSetSort(m_3f0, 0, 0, LobbyCompareEntries);
    LobbyListSetMode(m_3f0, 1);
    m_4b0 = LobbyTrackerCreate(m_lobby, 10);
    m_3d4[0] = (int)cbA;
    m_3d4[1] = (int)userA;
    m_3d4[2] = (int)cbB;
    m_3d4[3] = (int)userB;
    m_4b4 = false;
    m_rankQuery = 0;
    m_userId = -1;
    m_connected = false;
    m_loggedIn = false;
    m_21 = false;
    m_25 = false;
    m_28 = 0;
    m_34 = 0;
    m_resultReady = false;
    m_game = 0;
    m_error = 0;
    m_gameList[0] = 0;
    m_46c = 0;
    m_47c = -1;
    m_478 = -1;
    m_480 = 0;
    m_484 = 0;
    for (int i = 0; i < 5; i++)
        m_rooms[i][0] = 0;
    m_buddyCb[0] = 0;
    m_buddyCb[1] = 0;
    m_4a4 = 0;
    m_4a8 = 0;
    for (int i = 0; i < 8; i++)
        m_slot[i][0] = 0;
    m_3c = -1;
    m_21 = false;
    m_164 = -1;
    m_1c = 0;
    m_4cf = true;
    m_pad23 = 0;
    m_4ce = false;
    g_lobbyRecord = (char *)g_onlineAlloc(0x400, 0);
    return true;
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
        LobbyTrackerFree(LB_4B0(this));
        LB_4B0(this) = 0;
    }
    if (m_3e4) {
        LobbyApiCloseList(m_lobby, 0, m_3e4);
        m_3e4 = 0;
    }
    if (m_request) {
        LobbyApiCloseList(m_lobby, 5, m_request);
        m_request = 0;
    }
    if (m_3ec) {
        LobbyApiCloseList(m_lobby, 4, m_3ec);
        m_3ec = 0;
    }
    if (m_3f0) {
        LobbyApiCloseList(m_lobby, 1, m_3f0);
        m_3f0 = 0;
    }
    if (m_490[0] > -1) {
        LobbyApiDelHandler(m_lobby, m_490[0]);
        m_490[0] = -1;
    }
    if (m_490[1] > -1) {
        LobbyApiDelHandler(m_lobby, m_490[1]);
        m_490[1] = -1;
    }
    if (m_490[2] > -1) {
        LobbyApiDelHandler(m_lobby, m_490[2]);
        m_490[2] = -1;
    }
    if (m_490[3] > -1) {
        LobbyApiDelHandler(m_lobby, m_490[3]);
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


// ---- r4_cg1 ----
#define LB_4B4(o)          LOBBY_AT(o, bool, 0x4b4)
#define LB_3C(o)           LOBBY_AT(o, int, 0x3c)
#define LB_0C(o)           LOBBY_AT(o, int, 0x0c)

// FUNCTION: 0x001b98a0
// Mirrors the players' names into the client's 8 slots of 0x24 bytes; true when the set changed.
bool CLobbyClient::PlayersChanged()
{
    int count = 0;
    bool changed = false;
    char *cache = (char *)this + 0x40;
    {
        int offset = 0;
        while (offset < 800) {
            if (((const int *)((char *)m_game + offset))[0x1c0 / 4]) {
                count++;
                const char *name = (const char *)((const int *)((char *)m_game + offset)) + 0x200;
                if (strcmp(name, cache) != 0) {
                    strncpy(cache, name, 0x24);
                    changed = true;
                }
            }
            offset += 0x64, cache += 0x24;
        }
    }
    if ((count != 0 && count != LB_3C(this)) || changed) {
        LB_3C(this) = count;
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

// FUNCTION: 0x001b9a60
// Once the session has dropped: forgets the game, tells the presence callback and frees the session.
bool CLobbyClient::HandleSessionDrop()
{
    if (m_resultReady) {
        m_resultReady = false;
        m_connected = false;
        LB_INGAME(this) = false;
        m_userId = -1;
        m_game = 0;
        LB_25(this) = false;
        LB_28(this) = 0;
        LB_HOSTPOLLS(this) = 0;
        m_room = 0;
        m_gameName[0] = 0;
        if (LB_PRESENCECB(this))
            LB_PRESENCECB(this)(-1, LB_PRESENCEARG(this));
        if (m_session) {
            LobbyApiDestroySession(m_session);
            m_session = 0;
        }
        return true;
    }
    return false;
}

// FUNCTION: 0x001b9ad0
// Polls the 'self' info: after 200 polls without a host the client leaves the game.
bool CLobbyClient::CheckSelfPresent()
{
    const LobbyInfoT *info = LobbyApiGetInfo(m_lobby, 'self');
    if (LOBBY_AT(info, int, 0x130)) {
        LB_28(this) = 0;
        return true;
    }
    if (++LB_28(this) < 200)
        return true;
    m_connected = false;
    LB_INGAME(this) = false;
    m_game = 0;
    LB_25(this) = false;
    LB_28(this) = 0;
    LB_HOSTPOLLS(this) = 0;
    m_gameName[0] = 0;
    m_userId = -1;
    LB_LEAVECB(this)(1, LB_LEAVEARG(this));
    return false;
}

// FUNCTION: 0x001b9b40
// Once the game's player list no longer holds our name the client has been dropped from it.
bool CLobbyClient::CheckKicked()
{
    if (m_connected && LB_INGAME(this)) {
        bool found = false;
        for (int i = 0; i < m_game->m_numPlayers; i++) {
            if (found)
                return false;
            if (_stricmp(m_game->m_players[i].m_name, m_userName) == 0)
                found = true;
        }
        if (!found) {
            m_connected = false;
            LB_INGAME(this) = false;
            m_userId = -1;
            m_game = 0;
            m_gameName[0] = 0;
            if (LB_4CE(this))
                LB_LEAVECB(this)(3, LB_LEAVEARG(this));
            else
                LB_LEAVECB(this)(0, LB_LEAVEARG(this));
            LB_4CE(this) = false;
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x001b9c10
// Calls the pending list-done callback once the awaited request has finished.
bool CLobbyClient::DispatchListDone()
{
    if (m_47c > -1) {
        if (LobbyListAdvance(m_3ec, 0) > 0) {
            int id = m_47c;
            if (LobbyRequestGetId(m_3ec) == id) {
                if (LB_DONECB(this)) {
                    LB_DONECB(this)(id, LB_DONEARG(this));
                    LB_DONECB(this) = 0;
                    LB_DONEARG(this) = 0;
                }
                return true;
            }
        }
    }
    return false;
}
void LobbyRoomCallback(LobbyApiRefT *lobby, int event, void *user);
void LobbyCallback(LobbyApiRefT *lobby, int event, void *user);
int LobbyEntryIsBuddy(void *ctx, void *list, const int *entry);

// FUNCTION: 0x001b9c80
// The login-state poll (m_error: 1 look up ourselves, 2 wait for the lookup, 3 list the rooms and
// move into ours, 4 wait for the move). this=ESI, always returns true except in state 0.
bool CLobbyClient::ProcessLoginState()
{
    switch (m_error) {
    case 0:
        return false;
    case 1: {
        char *info = (char *)LobbyApiGetInfo(m_lobby, 'self');
        if (*(int *)info != 0) {
            const char *text = SocketInAddrGetText(*(unsigned *)(info + 0x20));
            strcpy(m_errorText, text);
            if (*(int *)(info + 0x130) == 0) {
                m_game = 0;
                m_error = 0;
                m_aborted = true;
                return true;
            }
            char *rec = g_lobbyRecord;
            m_error = 2;
            m_userId = *(int *)(info + 0x130);
            LB_25(this) = false;
            LB_28(this) = 0;
            LB_HOSTPOLLS(this) = 0;
            *rec = 0;
            TagFieldSetNumber(rec, LOBBY_RECORD_SIZE, "IDENT", *(int *)(info + 0x130));
            LobbyApiRequest(m_lobby, 'gget', g_lobbyRecord, LobbyRoomCallback, this);
            return true;
        }
        break;
    }
    case 2:
        if (m_failed) {
            m_error = 0;
            LobbyApiLogout(m_lobby, 0);
            m_aborted = false;
            m_error = 3;
            return true;
        }
        if (m_aborted) {
            m_aborted = false;
            m_error = 3;
            return true;
        }
        break;
    case 3:
        LobbyListSetFilter(m_3e4, 0, 1, LobbyEntryIsBuddy);
        LobbyListUpdate(m_3e4);
        m_room = 0;
        for (int i = 0; i < LobbyListCount(m_3e4); i++) {
            if (m_room)
                break;
            void *entry = LobbyListGet(m_3e4, i);
            if (entry && *(int *)entry == LB_ROOMCOUNT(this)) {
                m_room = (char *)entry;
                char *rec = g_lobbyRecord;
                *rec = 0;
                TagFieldSetString(rec, LOBBY_RECORD_SIZE, "NAME", m_room + 0x1c);
                TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "IDENT", *(int *)m_room);
                LobbyApiRequest(m_lobby, LOBBYCMD_MOVE, g_lobbyRecord, LobbyCallback, this);
                m_error = 4;
                m_busy = true;
                m_aborted = false;
                m_failed = false;
                m_resultReady = false;
                m_resultCount = 0;
            }
        }
        break;
    case 4:
        if (m_aborted) {
            LB_2C(this) = 0;
            m_aborted = false;
            m_error = 0;
            m_connected = true;
            return true;
        }
        if (m_failed) {
            LobbyApiLogout(m_lobby, 0);
            m_error = 0;
        }
        break;
    }
    return true;
}

// FUNCTION: 0x001b9ee0
// After 'join': waits (up to 600 polls) for our game to appear in the request's list and for our
// name to be among its players.
bool CLobbyClient::CheckJoined()
{
    if (++LB_2C(this) > 600) {
        LobbyApiLogout(m_lobby, 0);
        return false;
    }
    LobbyListUpdate(m_request);
    if (!m_game) {
        for (int i = 0; i < LobbyRequestGetId(m_request); i++) {
            if (m_game)
                break;
            SLobbyGame *game = (SLobbyGame *)LobbyListGet(m_request, i);
            if (*(int *)game == m_userId)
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
            LB_INGAME(this) = true;
        }
    }
    if (found) {
        LB_28(this) = 0;
        LB_HOSTPOLLS(this) = 0;
        m_aborted = true;
        LB_25(this) = true;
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

// FUNCTION: 0x001ba050
// Leaves the game once our user id has vanished from the request's list.
bool CLobbyClient::CheckSelfListed()
{
    LobbyListUpdate(m_request);
    for (int i = 0; i < LobbyRequestGetId(m_request); i++) {
        int *entry = (int *)LobbyListGet(m_request, i);
        if (*entry == m_userId)
            return true;
    }
    m_connected = false;
    LB_INGAME(this) = false;
    m_userId = -1;
    m_game = 0;
    LB_25(this) = false;
    LB_28(this) = 0;
    LB_HOSTPOLLS(this) = 0;
    m_gameName[0] = 0;
    LB_LEAVECB(this)(1, LB_LEAVEARG(this));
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

// FUNCTION: 0x001ba110
// Slot 2: the per-frame poll of the lobby connection.
int CLobbyClient::UpdateState()
{
    if (!m_lobby)
        return LOBBYREQ_DONE;
    LobbyApiUpdate(m_lobby);
    LB_0C(this) = 0;
    if (m_session) {
        int id = LobbySessionGetState(m_session);
        if (LobbySessionGetResult(m_session, id) == 0) {
            if (id == 3)
                LB_0C(this) = 1;
            else if (id == 4)
                LB_0C(this) = 2;
        }
    }
    PollPlugState();
    if (HandleSessionDrop()) {
        if (LB_4B0(this)) {
            LobbyTrackerFree(LB_4B0(this));
            LB_4B0(this) = 0;
        }
        return GetRequestStatus();
    }
    DispatchListDone();
    ProcessLoginState();
    if (IsConnected()) {
        if (!LB_25(this)) {
            CheckJoined();
        } else if (CheckSelfListed() && !CheckKicked() && CheckSelfPresent()) {
            NotifyPlayersChanged();
            CheckHostPresent();
        }
    }
    if (LB_4B4(this)) {
        int status = LobbyTrackerGetRowSize(LB_4B0(this), 0);
        if (status > 0) {
            m_aborted = true;
            LB_4B4(this) = false;
        } else if (status < 0) {
            m_failed = true;
            m_busy = false;
            m_resultCount = -1;
            LB_4B4(this) = false;
        }
    }
    return GetRequestStatus();
}

// FUNCTION: 0x001ba230
// Reply to the 'acct' request: on 'dupl' the OPTS field lists the five room names.
void LobbyOptsCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    if (ev->m_error == 0) {
        ((CLobbyClient *)user)->m_aborted = true;
        return;
    }
    if (ev->m_error == 'dupl') {
        TagFieldGetString(TagFieldFind(ev->m_record, "OPTS"), g_lobbyRecord, LOBBY_RECORD_SIZE, "");
        CLobbyClient *client = (CLobbyClient *)user;
        char *token = strtok(g_lobbyRecord, ",");
        for (int i = 0; i < 5; i++) {
            if (token)
                strncpy(client->m_rooms[i], token, 0x10);
            else
                _snprintf(client->m_rooms[i], 0x10, "unknown%d", i);
            token = strtok(0, ",");
        }
        int status = LobbyTranslateError(ev->m_error);
        client->m_failed = true;
        client->m_busy = false;
        client->m_resultCount = status;
        return;
    }
    int status = LobbyTranslateError(ev->m_error);
    CLobbyClient *client = (CLobbyClient *)user;
    client->m_failed = true;
    client->m_busy = false;
    client->m_resultCount = status;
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
    spam[0] = account->m_spamA ? 'Y' : 'N';
    spam[1] = account->m_spamB ? 'Y' : 'N';
    spam[2] = 0;
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "SPAM", spam);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "ALTS", 5);
    LobbyApiRefT *lobby = m_lobby;
    char *rec = g_lobbyRecord;
    m_busy = true;
    m_aborted = false;
    m_failed = false;
    m_resultReady = false;
    m_resultCount = 0;
    LobbyApiRequest(lobby, 'acct', rec, LobbyOptsCallback, this);
    GetRequestStatus();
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

// FUNCTION: 0x001ba500
// Completion callback of the session send in Login: success marks the login done and opens the tracker.
void LobbyLoginCallback(int a, int b, int status, CLobbyClient *client)
{
    switch (status) {
    case 2: {
        SSessionError error;
        LobbySessionGetInfo(client->m_session, &error);
        client->m_failed = true;
        client->m_busy = false;
        client->m_resultCount = LobbyTranslateError(error.m_w[3]);
        return;
    }
    case 3:
        client->m_aborted = true;
        if (LobbySessionGetState((void *)a) == 6) {
            client->m_aborted = true;
            client->m_loggedIn = true;
            SSessionError error;
            LobbySessionGetInfo((void *)a, &error);
            TagFieldGetString(TagFieldFind((const char *)error.m_w[4], "LKEY"), client->m_gameList, 0x80,
                              g_lobbyRequestData);
            client->m_error = 1;
            if (!LB_4B0(client))
                LB_4B0(client) = LobbyTrackerCreate(client->m_lobby, 10);
            if (!LobbyTrackerGetRows(LB_4B0(client)) || !LobbyTrackerGetRowSize(LB_4B0(client), 0))
                LobbyTrackerReset(LB_4B0(client));
            LobbyTrackerSetView(LB_4B0(client), "PS2");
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
    LobbySessionSend(m_session, id, g_lobbyRecord, LobbyLoginCallback, this);     // b3x: 0x1BA679 pushes 0x1BA500, the login callback
    m_busy = true;
    m_aborted = false;
}

// FUNCTION: 0x001ba6a0
void CLobbyClient::GetTosUrl(char *buf, int size)
{
    char format[0x80];
    const LobbyInfoT *info = LobbyApiGetInfo(m_lobby, 'conf');
    TagFieldGetString(TagFieldFind((const char *)info, "TOSAC_URL"), format, 0x80, "");
    _snprintf(buf, size, format, m_language);
}

// FUNCTION: 0x001ba710
void CLobbyClient::GetConfigUrl(char *buf, int size)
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
// Slot 10: logs in as `name` (the NAME/PASS/TOS record, then the GTAG session request).
void CLobbyClient::Login(const char *name, const char *pass, int unused)
{
    char *record = g_lobbyRecord;
    record[0] = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", name);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PASS", pass);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "TOS", 1);
    m_busy = true;
    m_aborted = false;
    m_failed = false;
    m_resultReady = false;
    m_resultCount = 0;
    LobbySessionGetResult(m_session, LobbySessionGetState(m_session));
    LobbySessionTransition(m_session, 2, 0, this);
    int id = LobbySessionGetState(m_session);
    record = g_lobbyRecord;
    record[0] = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "GTAG", name);
    LobbySessionSend(m_session, id, g_lobbyRecord, LobbyLoginCallback, this);
    LobbySessionGetResult(m_session, LobbySessionGetState(m_session));
    m_busy = true;
    m_aborted = false;
    strcpy(m_userName, name);
    strncpy(m_gameName + 0x40, name, 0x20);
    GetRequestStatus();
}
void LobbyCallback(LobbyApiRefT *lobby, int event, void *user);

// FUNCTION: 0x001ba900
void LobbySessionCallback(int a, int b, int status, CLobbyClient *client)
{
    if (status == 3) {
        LobbyApiRequest(client->m_lobby, 'sele', "MYGAME=1 GAMES=1 ROOMS=1 USERS=1 MESGS=1 STATS=1 RANKS=0",
                     LobbyCallback, client);
        LB_23(client) = true;
        return;
    }
    SSessionError error;
    LobbySessionGetInfo(client->m_session, &error);
    client->m_failed = true;
    client->m_busy = false;
    client->m_resultCount = LobbyTranslateError(error.m_w[3]);
    LB_23(client) = false;
}

// FUNCTION: 0x001ba970
// Slot 8: opens a lobby session for `name` on `port` (the session's callback is LobbySessionCallback).
int CLobbyClient::OpenSession(const char *name, int port)
{
    m_busy = true;
    m_aborted = false;
    m_failed = false;
    m_resultReady = false;
    m_resultCount = 0;
    m_session = LobbySessionCreate(m_lobby, "\x01");
    LobbySessionGetResult(m_session, LobbySessionGetState(m_session));
    LobbySessionTransition(m_session, 1, 0, this);
    int id = LobbySessionGetState(m_session);
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", name);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "PORT", port);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "TIME", 15000);
    LobbySessionSend(m_session, id, g_lobbyRecord, LobbySessionCallback, this);
    return GetRequestStatus();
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

// FUNCTION: 0x001baa70
// Reply to a login: the user id and the game name.
void LobbyIdentCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    CLobbyClient *client = (CLobbyClient *)user;
    if (ev->m_error == 0) {
        LB_25(client) = false;
        LB_2C(client) = 0;
        client->m_connected = true;
        client->m_userId = TagFieldGetNumber(TagFieldFind(ev->m_record, "IDENT"), -1);
        TagFieldGetString(TagFieldFind(ev->m_record, "NAME"), client->m_gameName, 0x20, "");
        return;
    }
    int status = LobbyTranslateError(ev->m_error);
    client->m_failed = true;
    client->m_busy = false;
    client->m_resultCount = status;
}

// FUNCTION: 0x001baaf0
// Slot 11: hosts a game and asks for the identity reply ('gcre' with NAME/PASS/PARAMS/MINSIZE/
// MAXSIZE/SYSFLAGS/ROOM; LobbyIdentCallback answers).
int CLobbyClient::CreateIdentGame(const SLobbyCreateParams *params)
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
    strcpy(m_gameName + 0x20, params->m_password);
    LOBBY_AT(this, char, 0x3c8) = (char)params->m_params[3];
    LB_PLAYERSCB(this) = params->m_playersCb;
    LB_PLAYERSARG(this) = params->m_playersArg;
    LobbyListenerT leaveCb = params->m_leaveCb;
    char *rec = g_lobbyRecord;
    LB_LEAVECB(this) = leaveCb;
    LobbyApiRefT *lobby = m_lobby;
    LB_LEAVEARG(this) = params->m_leaveArg;
    LB_25(this) = false;
    LB_2C(this) = 0;
    m_game = 0;
    m_busy = true;
    m_aborted = false;
    m_failed = false;
    m_resultReady = false;
    m_resultCount = 0;
    LobbyApiRequest(lobby, 'gcre', rec, LobbyIdentCallback, this);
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

// FUNCTION: 0x001bad70
// Joins (request->slot >= 0) or creates (slot < 0) a game: the 'gset'/'gjoi' request.
int CLobbyClient::Join(const SLobbyRequest *request)
{
    int values[3];
    char text[0x24];
    memset(values, 0, sizeof values);
    values[0] = request->a;
    values[1] = request->b;
    values[2] = request->c;
    LobbyFormatInts3(values, text);
    char *record = g_lobbyRecord;
    m_busy = true;
    m_aborted = false;
    m_failed = false;
    m_resultReady = false;
    m_resultCount = 0;
    *record = 0;
    if (request->slot < 0) {
        TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_gameName);
        TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "USERPARAMS", text);
        LobbyApiRequest(m_lobby, LOBBYCMD_GAMESET, g_lobbyRecord, LobbyCallback, this);
    } else {
        TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", request->name);
        TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PASS", request->password);
        TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "USERPARAMS", text);
        strcpy(m_gameName, request->name);
        strcpy(m_gameName + 0x20, request->password);
        m_userId = request->slot;
        LB_PLAYERSCB(this) = (LobbyHookT)request->callbackA;
        LB_PLAYERSARG(this) = (int)request->userA;
        char *rec = g_lobbyRecord;
        LB_LEAVECB(this) = (LobbyHookT)request->callbackB;
        LobbyApiRefT *lobby = m_lobby;
        LB_LEAVEARG(this) = (int)request->userB;
        LB_25(this) = false;
        LB_2C(this) = 0;
        m_game = 0;
        LobbyApiRequest(lobby, 'gjoi', rec, LobbyJoinCallback, this);
    }
    for (int i = 0; i < 8; i++)
        LOBBY_AT(this, char, 0x40 + i * 0x24) = 0;
    LOBBY_AT(this, int, 0x3c) = -1;
    LB_INGAME(this) = false;
    return GetRequestStatus();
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

// FUNCTION: 0x001baf70
// Slot 13: deletes the game if we own it, otherwise leaves it with 'glea'.
void CLobbyClient::Func_1BAF70()
{
    GetRequestStatus();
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
    m_aborted = false;
    m_failed = false;
    m_resultReady = false;
    m_resultCount = 0;
    GetRequestStatus();
}

// FUNCTION: 0x001bb020
// `if (!req) return req;` (returns the null handle itself, not a literal 0) gives the game's `jne L; ret; L: call` layout.
int CLobbyClient::CancelRequest()
{
    int req = (int)m_request;
    if (!req)
        return req;
    return LobbyRequestGetId(m_request);
}

// FUNCTION: 0x001bb040
// `i` declared before `end` gives the game's spill slots; the indexed player name (not a walked pointer)
// puts the `lea ebx` after the loop guard.
// Slot 15 (this=ECX, ret 0x14): reports the games first..first+count-1 of the list to `cb` (not those that
// already list this user's name), stopping when it returns false.
int CLobbyClient::ListGamesRange(int first, int count, int unused, LobbyGameListCb cb, void *ctx)
{
    LobbyListUpdate(m_request);
    int i = first;
    int end = first + count;
    for (; i < end; i++) {
        int *entry = (int *)LobbyListGet(m_request, i);
        if (!entry)
            continue;
        bool found = false;
        for (int n = 0; n < entry[0x6f]; n++) {
            if (found)
                break;
            if (_stricmp((const char *)(entry + 0x71) + n * 0x64, m_userName) == 0)
                found = true;
        }
        if (found)
            continue;
        int params[9];
        memset(params, 0, sizeof params);
        LobbyParseInts(params, (const char *)(entry + 0x23));
        unsigned sysFlags = entry[0x45];
        int flags = 0;
        if (sysFlags & 0x80000)
            flags = 1;
        if (sysFlags & 0x10000)
            flags |= 2;
        if (sysFlags & 0x1000)
            flags |= 4;
        if (!cb((const char *)(entry + 1), entry[0], params[0], params[1], params[2], entry[0x6f], entry[0x47],
                entry[0x12], params[3], params[4], params[5], params[6], params[7], flags, ctx))
            return LOBBYREQ_DONE;
    }
    return GetRequestStatus();
}

// FUNCTION: 0x001bb1e0
// Slot 46: starts the 'gsea' game search; `cb(count, arg)` is called when it finishes.
int CLobbyClient::StartListGames(int count, int room, bool async, void *cb, int arg)
{
    LB_DONECB(this) = (LobbyHookT)cb;
    m_47c = -1;
    LB_DONEARG(this) = arg;
    if (m_3ec) {
        LobbyApiCloseList(m_lobby, s_listKind, m_3ec);
        m_3ec = 0;
    }
    s_listKind = 4;
    m_3ec = LobbyApiOpenList(m_lobby, 4, 0, 0);
    LobbyListClear(m_3ec);
    LobbyListAdvance(m_3ec, 1);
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
    m_aborted = false;
    m_failed = false;
    m_resultReady = false;
    m_resultCount = 0;
    return GetRequestStatus();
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

// FUNCTION: 0x001bb370
// Slot 47: reports every game of the list to `callback`; stops (returning 2) when it returns false.
int CLobbyClient::ListGames(void *callback, void *user)
{
    LobbyListUpdate(m_3ec);
    for (int i = 0; i < LobbyRequestGetId(m_3ec); i++) {
        const char *entry = (const char *)LobbyListGet(m_3ec, i);
        if (entry) {
            unsigned sysflags = *(const unsigned *)(entry + 0x114);
            int flags = 0;
            if (sysflags & 0x80000)
                flags = 1;
            if (sysflags & 0x10000)
                flags |= 2;
            if (sysflags & 0x1000)
                flags |= 4;
            int v[9];
            memset(v, 0, sizeof v);
            LobbyParseInts(v, entry + 0x8c);
            if (!((ListCallback)callback)((char *)entry + 4, *(const int *)entry, v[0], v[1], v[2],
                                          *(const int *)(entry + 0x1bc), *(const int *)(entry + 0x11c),
                                          *(const int *)(entry + 0x48), v[3], v[4], v[5], v[6], v[7],
                                          (unsigned char)flags, user))
                return 2;
        }
    }
    return GetRequestStatus();
}

// FUNCTION: 0x001bb4b0
// Slot 17 (this=ECX, ret 0xC): reports one list entry to a callback, then returns the request status.
int CLobbyClient::Vfn17(int index, PlayerListCb cb, void *ctx)
{
    if (!m_connected) {
        LobbyListUpdate(m_3f0);
        char *entry = (char *)LobbyListGet(m_3f0, index);
        if (entry) {
            char *name = entry + 8;
            cb(name, *(int *)entry, _stricmp(m_userName, name) == 0, 0, 0, 0, "", 1, ctx);
        }
    }
    return GetRequestStatus();
}

// FUNCTION: 0x001bb530
// Looks a player up by name in the player list and reads its ping.
bool CLobbyClient::GetPlayerPing(const char *name, int *out)
{
    LobbyListUpdate(m_3f0);
    for (int i = 0; i < LobbyListCount(m_3f0); i++) {
        char *entry = (char *)LobbyListGet(m_3f0, i);
        if (entry && _stricmp(name, entry + 8) == 0) {
            *out = *(int *)(entry + 0x24);
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x001bb5b0
// Slot 18: reports the player-list entries [first, last] to `cb` while not in a game.
int CLobbyClient::ListPlayers(int first, int last, LobbyPlayerListCb cb, void *ctx)
{
    if (!m_connected) {
        LobbyListUpdate(m_3f0);
        int end = Min(LobbyListCount(m_3f0), last + 1);
        for (int i = first; i < end; i++) {
            const int *entry = (const int *)LobbyListGet(m_3f0, i);
            const char *name = (const char *)(entry + 2);
            cb(name, entry[0], _stricmp(m_userName, name) == 0, 0, 0, 0, "", i == end, ctx);
        }
    }
    return GetRequestStatus();
}

// FUNCTION: 0x001bb690
// Slot 16: refreshes the list and reads its size.
void CLobbyClient::Vfn16()
{
    LobbyListUpdate(m_3f0);
    LobbyListCount(m_3f0);
}

// One player of a game seen from the start of the game: a row of the player table with the table's offset in front (n12x; the game's row pointer in 0x1BB6B0
// is game + i * 0x64, without the table's 0x1C0).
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

// FUNCTION: 0x001bb6b0 (n12x 31 -> MATCH, plain C++. "No game" calls GetRequestStatus() and returns on its own: that call's scratch register (EAX) is the ring step
// n9x looked for in front of the first loop; the block is merged with the function's last one only after the registers are given out, so it leaves no instruction. The search
// leaves its two loops by `break` and the result is tested behind them; with `goto found` the "not found" call comes after the second report loop in the ring (74 in the
// plain compile). The row's id is tested through the table, the row pointer is made after it. docs/research/ltcg-matching.md "n12x"; older forms (31 to 194): docs/research/batches/n12x.md)
// Slot 19: reports the players of game `id` to `cb` (the callback of ListPlayers). While connected
// that is our own game, otherwise the game with that id in the request's or the buddy's list.
void CLobbyClient::QueryPlayers(int a, int id, int b, int max, PlayerCallback cb, void *ctx)
{
    LobbyPlayerListCb report = (LobbyPlayerListCb)cb;
    if (m_connected) {
        if (!m_game) {
            GetRequestStatus();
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
        LobbyListUpdate(m_request);
        for (int i = 0; i < LobbyRequestGetId(m_request); i++) {
            game = (SLobbyGame *)LobbyListGet(m_request, i);
            if (game && *(int *)game == id)
                break;
            game = 0;
        }
        if (!game) {
            for (int i = 0; i < LobbyRequestGetId(m_3ec); i++) {
                game = (SLobbyGame *)LobbyListGet(m_3ec, i);
                if (game && *(int *)game == id)
                    break;
                game = 0;
            }
        }
        if (!game) {
            GetRequestStatus();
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
    GetRequestStatus();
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
    LobbyApiRequest(m_lobby, 'gsta', g_lobbyRecord, (LobbyCallbackT)NullFunction, this);
}

// FUNCTION: 0x001bb970
bool CLobbyClient::IsGameRanked()
{
    if ((m_game->m_sysFlags >> 19) & 1) {
        return true;
    } else {
        return false;
    }
}

// FUNCTION: 0x001bb980
void CLobbyClient::ClearGameRanked()
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetString(record, LOBBY_RECORD_SIZE, "NAME", m_gameName);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "SYSFLAGS", m_game->m_sysFlags & ~0x80000);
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

// FUNCTION: 0x001bbae0 (i4s 14 -> MATCH: the queue starts at 0x49F148 and is indexed [count - 1], the count in a local. History: f38w: inline helpers for the row (LobbyMsgTop() / LobbyMsgAt(n) / a Get(n, text, size) setter: 14, same; a Pop() helper or a post-decrement index 27-28); regalloc: game builds the pointer with lea edx,[ecx+base] then loads text into ECX, ours loads text into EDX first and adds base to ECX; store order now = game; tried: n local, msg local, count-- forms, <<7/*0x80/&[0][off] indexing, struct row, store orders, if-wrapping; w54d: idx local, post-decrement index, char* arithmetic (14, same), pointer-to-row, msg local before the count store (28), != 0 block (36), and the data defined in a non-/GL harness object (lea/add form unchanged); suspect: g_lobbyMsgCount unescaped in the harness (escaping it costs 0x1B9480); best score 14)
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
        m_aborted = false;
        m_failed = false;
        m_resultReady = false;
        m_resultCount = 0;
        LobbyApiRequest(m_lobby, 'lost', g_lobbyRecord, LobbyCallback, this);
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
        char *record = g_lobbyRecord;
        m_onlineArgs[1] = b;
        *record = 0;
        TagFieldSetString(record, LOBBY_RECORD_SIZE, "PERS", persona);
        LobbyApiRequest(m_lobby, 'onln', g_lobbyRecord, LobbyOnlineCallback, this);
        m_busy = true;
        m_failed = m_aborted = false;
        m_resultReady = false;
        m_resultCount = 0;
    }
}

// Online-lookup completion hook stored at +0x438 by QueryOnline (0x1BBD20): the reply of the 'onln' request.
typedef void (*LobbyOnlineHookT)(int ok, const char *name, const char *persona, int ranked, int status,
                                 bool flags, int params3, int arg);
#define LB_ONLINECB(o)     LOBBY_AT(o, LobbyOnlineHookT, 0x438)
#define LB_ONLINEARG(o)    LOBBY_AT(o, int, 0x43c)
#define LB_PERSONA(o)      ((char *)(o) + 0x440)
#define LB_464(o)          LOBBY_AT(o, char, 0x464)
#define LB_468(o)          LOBBY_AT(o, int, 0x468)

// FUNCTION: 0x001bbd90
// Second stage of the 'onln' lookup (reply of 'gget'): the game's name, its parameters and its flags.
void LobbyOnlineInfoCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    CLobbyClient *client = (CLobbyClient *)user;
    if (ev->m_error == 0) {
        char name[0x24];
        char paramStr[0x84];
        TagFieldGetString(TagFieldFind(ev->m_record, "NAME"), name, 0x24, g_lobbyRequestData);
        TagFieldGetString(TagFieldFind(ev->m_record, "PARAMS"), paramStr, 0x84, g_lobbyRequestData);
        unsigned sysFlags = TagFieldGetNumber(TagFieldFind(ev->m_record, "SYSFLAGS"), 0);
        bool ranked = ((sysFlags >> 16) & 1) != 0;
        int params[9];
        memset(params, 0, sizeof params);
        LobbyParseInts(params, paramStr);
        client->m_aborted = true;
        if (LB_ONLINECB(client)) {
            LB_ONLINECB(client)(1, name, LB_PERSONA(client), LB_464(client), LB_468(client), ranked,
                                params[3], LB_ONLINEARG(client));
            LB_ONLINECB(client) = 0;
            LB_ONLINEARG(client) = 0;
        }
    } else {
        if (LB_ONLINECB(client)) {
            LB_ONLINECB(client)(0, 0, LB_PERSONA(client), LB_464(client), LB_468(client), 0, 0, LB_ONLINEARG(client));
            LB_ONLINECB(client) = 0;
            LB_ONLINEARG(client) = 0;
        }
        int status = LobbyTranslateError(ev->m_error);
        client->m_failed = true;
        client->m_busy = false;
        client->m_resultCount = status;
    }
}

// FUNCTION: 0x001bbf20
// Reply of the 'onln' request: the persona's game id, its rank and name; with a game id a 'gget' follows.
void LobbyOnlineCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    CLobbyClient *client = (CLobbyClient *)user;
    if (ev->m_error == 0) {
        LB_468(client) = TagFieldGetNumber(TagFieldFind(ev->m_record, "G"), -1);
        if (LB_468(client) >= 0) {
            LB_464(client) = (char)TagFieldGetNumber(TagFieldFind(ev->m_record, "RI"), 0);
            TagFieldGetString(TagFieldFind(ev->m_record, "RM"), LB_PERSONA(client), 0x24, g_lobbyRequestData);
            if (LB_468(client) == 0) {
                client->m_aborted = true;
                if (LB_ONLINECB(client)) {
                    LB_ONLINECB(client)(1, 0, LB_PERSONA(client), LB_464(client), 0, 0, 0, LB_ONLINEARG(client));
                    LB_ONLINECB(client) = 0;
                    LB_ONLINEARG(client) = 0;
                }
                return;
            }
            char *record = g_lobbyRecord;
            *record = 0;
            TagFieldSetNumber(record, LOBBY_RECORD_SIZE, "IDENT", LB_468(client));
            LobbyApiRequest(client->m_lobby, 'gget', g_lobbyRecord, LobbyOnlineInfoCallback, client);
            return;
        }
        client->m_failed = true;
        client->m_busy = false;
        client->m_resultCount = LobbyTranslateError('ugam');
    } else {
        if (LB_ONLINECB(client)) {
            LB_ONLINECB(client)(0, 0, 0, -1, -1, 0, 0, LB_ONLINEARG(client));
            LB_ONLINECB(client) = 0;
            LB_ONLINEARG(client) = 0;
        }
        int status = LobbyTranslateError(ev->m_error);
        client->m_busy = false;
        client->m_failed = true;
        client->m_resultCount = status;
    }
}

// FUNCTION: 0x001bc090
// Slot 37: reports each buddy-list entry to `cb`, stopping when it returns false.
void CLobbyClient::ListBuddies(BuddyListCb cb, void *ctx)
{
    LobbyListSetFilter(m_3e4, 0, 1, LobbyEntryIsBuddy);
    LobbyListUpdate(m_3e4);
    for (int i = 0; i < LobbyListCount(m_3e4); i++) {
        int *entry = (int *)LobbyListGet(m_3e4, i);
        if (entry) {
            bool last = i == LobbyListCount(m_3e4) - 1;
            if (!cb(entry[0], (const char *)(entry + 7), entry[4], entry[3], last, ctx)) {
                GetRequestStatus();
                return;
            }
        }
    }
    GetRequestStatus();
}

// FUNCTION: 0x001bc150
// Slot 38: moves to room `id` of the room list ('move'); fails with 'urom' for an unknown id.
int CLobbyClient::SelectRoom(int id)
{
    char *record = g_lobbyRecord;
    *record = 0;
    TagFieldSetNumber(record, LOBBY_RECORD_SIZE, "IDENT", id);
    LobbyListSetFilter(m_3e4, 0, 1, LobbyEntryIsBuddy);
    LobbyListUpdate(m_3e4);
    m_room = 0;
    for (int i = 0; i < LobbyListCount(m_3e4); i++) {
        if (m_room)
            break;
        char *entry = (char *)LobbyListGet(m_3e4, i);
        if (entry && *(int *)entry == id) {
            m_room = entry;
            LB_ROOMCOUNT(this) = *(int *)entry;
            m_busy = true;
            m_aborted = false;
            m_failed = false;
            m_resultReady = false;
            m_resultCount = 0;
            LobbyApiRequest(m_lobby, LOBBYCMD_MOVE, g_lobbyRecord, LobbyCallback, this);
            return GetRequestStatus();
        }
    }
    m_failed = true;
    m_busy = false;
    m_resultCount = LobbyTranslateError('urom');
    return 1;
}
void LobbyNewCallback(LobbyApiRefT *lobby, int event, void *user);

// FUNCTION: 0x001bc250
// Slot 39: asks the server for news record `id`; `hook` is called from LobbyNewCallback.
void CLobbyClient::RequestNews(int id, NewsHookT hook, int arg)
{
    if (m_lobby) {
        LB_NEWCB(this) = (LobbyNewHookT)hook;
        LB_NEWARG(this) = arg;
        LB_46C(this) = id;
        const char *info = (const char *)LobbyApiGetInfo(m_lobby, 'conf');
        TagFieldGetString(TagFieldFind(info, "NEWS_URL"), g_lobbyRecord, LOBBY_RECORD_SIZE, "");
        char *record = g_lobbyRecord;
        *record = 0;
        TagFieldSetNumber(record, LOBBY_RECORD_SIZE, "NAME", LB_46C(this));
        record = g_lobbyRecord;
        m_busy = true;
        m_aborted = false;
        m_failed = false;
        m_resultReady = false;
        m_resultCount = 0;
        LobbyApiRequest(m_lobby, 'news', record, LobbyNewCallback, this);
    }
}

// FUNCTION: 0x001bc310
// The hook's first param is bool (sete dl; push edx, no zero-extend); the success code is written inline twice.
void LobbyNewCallback(LobbyApiRefT *lobby, int event, void *user)
{
    const SLobbyEvent *ev = (const SLobbyEvent *)event;
    CLobbyClient *client = (CLobbyClient *)user;
    if (ev->m_error == LB_46C(client) + 'new0') {
        client->m_aborted = true;
    } else {
        int status = LobbyTranslateError(ev->m_error);
        client->m_failed = true;
        client->m_busy = false;
        client->m_resultCount = status;
    }
    if (LB_NEWCB(client)) {
        LB_NEWCB(client)(ev->m_error == LB_46C(client) + 'new0', ev->m_record, LB_NEWARG(client));
        LB_NEWCB(client) = 0;
        LB_NEWARG(client) = 0;
    }
}

// FUNCTION: 0x001bc380
void *CLobbyClient::GetRoom(int index)
{
    return m_rooms[index];
}

// FUNCTION: 0x001bc3a0
// Slot 42: publishes the game's USERPARAMS and the two screen callbacks ('gset').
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
    LB_PLAYERSCB(this) = params->m_playersCb;
    LB_PLAYERSARG(this) = params->m_playersArg;
    record = g_lobbyRecord;
    LB_LEAVECB(this) = params->m_leaveCb;
    LB_LEAVEARG(this) = params->m_leaveArg;
    m_busy = true;
    m_aborted = false;
    m_failed = false;
    m_resultReady = false;
    m_resultCount = 0;
    LobbyApiRequest(m_lobby, LOBBYCMD_GAMESET, record, LobbyCallback, this);
    GetRequestStatus();
}

// FUNCTION: 0x001bc480
// Slot 43: hosts a new game ('gset' with ROOM/MAXSIZE/MINSIZE/PARAMS).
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
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "ROOM", *(int *)m_room);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "MAXSIZE", params->m_maxSize);
    TagFieldSetNumber(g_lobbyRecord, LOBBY_RECORD_SIZE, "MINSIZE", 2);
    TagFieldSetString(g_lobbyRecord, LOBBY_RECORD_SIZE, "PARAMS", text);
    strcpy(m_gameName, params->m_name);
    strcpy(m_gameName + 0x20, params->m_password);
    LB_PLAYERSCB(this) = params->m_playersCb;
    LB_PLAYERSARG(this) = params->m_playersArg;
    char *rec = g_lobbyRecord;
    LB_LEAVECB(this) = params->m_leaveCb;
    LobbyApiRefT *lobby = m_lobby;
    LB_LEAVEARG(this) = params->m_leaveArg;
    m_busy = true;
    m_aborted = false;
    m_failed = false;
    m_resultReady = false;
    m_resultCount = 0;
    LobbyApiRequest(lobby, LOBBYCMD_GAMESET, rec, LobbyCallback, this);
    return GetRequestStatus();
}

// FUNCTION: 0x001bc640
// Slot 44: describes the game we are in: our user id, the game name and our USERPARAMS.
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
    out->m_userId = GetUserId();
    out->m_name = m_game->m_name;
    out->m_08 = 0;
    out->m_params[0] = params[0];
    out->m_params[1] = params[1];
    out->m_params[2] = params[2];
    out->m_playersCb = LB_PLAYERSCB(this);
    out->m_playersArg = LB_PLAYERSARG(this);
    out->m_leaveCb = LB_LEAVECB(this);
    out->m_leaveArg = LB_LEAVEARG(this);
    return GetRequestStatus();
}

// FUNCTION: 0x001bc710
// Fills in the joined game's description for the screens.
void CLobbyClient::GetGameInfo(SLobbyGameInfo *out)
{
    int parsed[9];
    LobbyParseInts(parsed, (char *)m_game + 0x8c);
    int *info = (int *)out;
    info[0] = (int)m_game->m_name;
    info[1] = (int)((char *)this + 0x368);
    info[2] = m_game->m_maxPlayers;
    for (int i = 0; i < 8; i++)
        info[3 + i] = parsed[i];
    info[0xb] = (int)LB_PLAYERSCB(this);
    info[0xc] = LB_PLAYERSARG(this);
    info[0xd] = (int)LB_LEAVECB(this);
    info[0xe] = LB_LEAVEARG(this);
    GetRequestStatus();
}

// FUNCTION: 0x001bc7c0
void *CLobbyClient::GetGameList()
{
    return m_gameList;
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

// FUNCTION: 0x001bc820
// Slot 48: sends a chat line ('mesg'); the attribute word tells whether we are in a game.
bool CLobbyClient::SendChat(const char *text)
{
    if (m_lobby && m_loggedIn) {
        char *record = g_lobbyRecord;
        *record = 0;
        TagFieldSetString(record, LOBBY_RECORD_SIZE, "TEXT", text);
        if (m_connected)
            TagFieldSetFlags(g_lobbyRecord, LOBBY_RECORD_SIZE, "ATTR", 0x40000088);
        else
            TagFieldSetFlags(g_lobbyRecord, LOBBY_RECORD_SIZE, "ATTR", 0x40000008);
        LobbyApiRequest(m_lobby, 'mesg', g_lobbyRecord, 0, 0);
        return true;
    }
    return false;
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

// FUNCTION: 0x001bc900
// Slot 50: the owner kicks a player (`record` is its name): 'mesg' tells the room when mode is 3, then
// 'gset' with KICK.
void CLobbyClient::Func_1BC900(const void *record, int mode)
{
    if (m_connected && IsGameOwner()) {
        const char *who = (const char *)record;
        if (mode == 3) {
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
    GetRequestStatus();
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

// FUNCTION: 0x001bca20
// The result is read back through a reference to the local (esc95). It compiles away, but LTCG's mod/ref summary
// is taken before that, so callers see a function that reads memory and writes none, as in the game:
// LobbyGameCallback 0x1BAF10 keeps its m_failed/m_busy stores after the call, LobbyNewCallback 0x1BC310 keeps
// m_46C+'new0' in EDX across it. A plain `return status;` is memory-free and lets 0x1BAF10 hoist the stores;
// a write through a pointer makes 0x1BC310 recompute the sum.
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
char g_lobbyMessages[8][0x80];                           // 0x0049F148
char *g_lobbyRecord;                                     // 0x0049F548
LobbyApiRoomT g_lobbyPlayInfo;                           // 0x0049F550 (p8x: 0x4E0 bytes, was char[292] and four parts)
int g_lobbyMsgCount;                                     // 0x0049FA30
// ==== end of data ====

// ---- online_007.cpp before the merge (tools/filemerge.py) ----
// External linkage (not static) so that the final link's /ORDER can place them (LNK4037); same code either way.
void BuddyMsgCallback(BuddyApiRefT *ref, BuddyMsgT *msg, void *user);
void BuddyAdminMessage(BuddyMsgT *msg);
void BuddyStateCallback(BuddyApiRefT *ref, int unused, int event, void *user);
void BuddyKickCallback(BuddyApiRefT *ref, int a, int b, void *user);


// FUNCTION: 0x001bd9d0
bool CBuddyClient::Reset()
{
    m_user[0]     = 0;
    m_password[0] = 0;
    m_locale[0]   = 0;
    m_kicked      = false;
    m_busy        = false;
    m_E0[0] = 0;
    m_E0[1] = 0;
    m_E0[2] = 0;
    m_E0[3] = 0;
    m_E0[4] = 0;
    m_E0[5] = 0;
    m_100[0] = 0;
    m_100[1] = 0;
    m_110[0] = 0;
    m_110[1] = 0;
    m_state = BUDDYSTATE_OFFLINE;
    m_error = 0;
    return true;
}

// FUNCTION: 0x001bda40
void CBuddyClient::SetLogin(const char *user, const char *password, const char *locale)
{
    strncpy(m_user, user, sizeof(m_user));
    strncpy(m_password, password, sizeof(m_password));
    strncpy(m_locale, locale, sizeof(m_locale));
}

// FUNCTION: 0x001bda80
bool CBuddyClient::Create(const char *user, const char *password, const char *locale, int language)
{
    if (m_created == true)
        return true;

    Reset();
    m_connected = false;
    m_created   = true;
    m_language  = language;
    strncpy(m_user, user, sizeof(m_user));
    strncpy(m_password, password, sizeof(m_password));
    strncpy(m_locale, locale, sizeof(m_locale));

    m_ref = BuddyApiCreate("Burnout3", "1.0");
    BuddyApiSetDebug(m_ref, 0, NullFunction);
    BuddyApiSetStateCallback(m_ref, BuddyStateCallback, this);
    BuddyApiSetMsgCallback(m_ref, BuddyMsgCallback, this);
    BuddyApiSetEventCallback(m_ref, BuddyKickCallback, this);
    BuddyApiSetRosterCallback(m_ref, NullFunction, this);
    BuddyApiSetSort(m_ref, BuddyCompareEntries);
    return true;
}

// FUNCTION: 0x001bdb70
void CBuddyClient::Destroy()
{
    if (m_created) {
        if (m_connected) {
            BuddyApiDisconnect(m_ref);
            BuddyApiFlush(m_ref);
        }
        BuddyApiRefT *ref = m_ref;
        m_created   = false;
        m_busy      = false;
        m_connected = false;
        BuddyApiDestroy(ref);
        m_ref = 0;
    }
}

extern const char kBuddyResource[];         // 0x003A78D4 (C_vt_003AC6F8.cpp)

// FUNCTION: 0x001bdbd0
int CBuddyClient::Connect(const char *account, const char *persona, int addr, int port)
{
    char name[0x80];

    if (m_connected)
        return 0;
    if (persona[0] == 0)
        _snprintf(name, sizeof(name), "%s", account);
    else
        _snprintf(name, sizeof(name), "%s:%s", account, persona);

    m_busy = true;
    BuddyApiSetProduct(m_ref, "BURNOUT3", 'brn5', g_buddyLocales[m_language]);
    return BuddyTranslateError(BuddyApiConnect(m_ref, addr, port, name, kBuddyResource));
}

// FUNCTION: 0x001bdc90
int CBuddyClient::GetBuddyName(int index, char *out)
{
    BuddyRosterT *entry = BuddyApiGetRoster(m_ref, index);
    if (entry == 0)
        return 5;
    strncpy(out, BuddyRosterName(entry), 0x10);
    return 0;
}

// FUNCTION: 0x001bdcd0
int CBuddyClient::GetBuddyState(const char *name, int *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry != 0) {
        switch (BuddyRosterState(entry)) {
        case 0: *out = 0; return 0;
        case 1: *out = 1; return 0;
        case 2: *out = 2; return 0;
        case 3: *out = 3; return 0;
        case 4: *out = 4; return 0;
        case 5: *out = 5; return 0;
        }
    }
    return 5;
}

// FUNCTION: 0x001bdd50
int CBuddyClient::IsMuted(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == 0) {
        *out = false;
        return 5;
    }
    *out = BuddyRosterIsMuted(entry) == 1;
    return 0;
}

// FUNCTION: 0x001bdd90
void BuddyMsgCallback(BuddyApiRefT *ref, BuddyMsgT *msg, void *user)
{
    if (msg->m_type == 'admn')
        BuddyAdminMessage(msg);
}

// FUNCTION: 0x001bddb0
// Administrator messages: the fields are read, but nothing is done with them in the retail build.
void BuddyAdminMessage(BuddyMsgT *msg)
{
    char type[0x80];
    TagFieldGetNumber(TagFieldFind(msg->m_text, "SECS"), -1);
    TagFieldGetString(TagFieldFind(msg->m_text, "TYPE"), type, sizeof(type), "");
}

// FUNCTION: 0x001bde00
void BuddyStateCallback(BuddyApiRefT *ref, int unused, int event, void *user)
{
    CBuddyClient *client = (CBuddyClient *)user;
    int error;

    switch (event) {
    case 0: error = 0x10; break;
    case 3: error = 0x0C; break;
    case 4: error = 0x02; break;
    case 5: error = 0x0B; break;
    case 6: error = 0x09; break;
    case 7: error = 0x0D; break;
    default:
        // switchcheck.py CASES 1, 2 (same behaviour): the game's table sends 1 and 2 straight to the return /
        // login arms (0x1BDE2D, 0x1BDE60) while ours sends them here; tried `case 1: case 2:` labels on this
        // arm (no change) and a second switch(event) for 1/2 (score 56)
        error = 0x11;
        if (event == 1)
            return;
        if (event == 2) {
            if (client->m_state != BUDDYSTATE_6) {
                client->m_state = BUDDYSTATE_ONLINE;
                BuddyApiLogin(client->m_ref, client->m_password, client->m_locale);
                BuddyApiPresence(client->m_ref, 1, client->m_presence, client, 0);
            }
            client->m_connected = true;
            client->m_busy      = false;
            client->m_error     = 0;
            return;
        }
        break;
    }
    client->m_connected = false;
    client->m_busy      = false;
    client->m_error     = error;
}

// FUNCTION: 0x001bdef0
void BuddyKickCallback(BuddyApiRefT *ref, int a, int b, void *user)
{
    ((CBuddyClient *)user)->m_kicked = true;
}
