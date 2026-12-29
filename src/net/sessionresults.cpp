// More of the online session (CNetSession): the game mode's messages, clearing the session for a new game, the table of the
// players' results (SNetPlayerResult), the loss of the lobby server, the check of the clock, and the texts for the server's error codes.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "net/netsession.h"
#include "core/conv.h"
#include "core/defs.h"
#include "vehicle/snapshotbuffer.h"
#include "cg1/buddyclient.h"
#include "cg1/statemachine.h"
#include "app/racetask.h"
#include "frontend/screenmgr.h"
#include "frontend/menuflow.h"
#include "frontend/online/onlinefe.h"
#include "app/stagebase.h"              // CStageBase::mode

// The rules of the game mode that runs, or 0.
static __forceinline CB3StageLogic *SessionMode()
{
    return g_session ? g_session->mode : 0;
}

// 0x2425D0, EA's voice chat library: ends the voice chat (session +0x91B8).
void __cdecl VoipShutdown(void *p);

// Receive handler (cdecl: msg, unused, session): relays a one-byte value to the mode object
// (slot 50) for the sending player. If the message was taken already the value is garbage (an uninitialised local, as in the
// original).
// FUNCTION: 0x000fe320
void HandleModeValue(CNetMsgHeader *msg, int unused, CNetSession *session)
{
    if (msg->senderId != session->m_localPlayerId) {
        int i = 0;
        if (0 < session->m_numPlayers) {
            CNetPlayer **pp = session->m_players;
            while (*pp == 0 || (*pp)->id != msg->senderId) {
                i++;
                pp++;
                if (!(i < session->m_numPlayers))
                    return;
            }
            CNetPlayer *player = session->m_players[i];
            if (player) {
                unsigned char status;
                if (msg->flags & NETMSG_PENDING) {
                    status = ((unsigned char *)msg)[0x10];
                    msg->flags &= ~NETMSG_PENDING;
                }
                CB3StageLogic *mode = SessionMode();
                if (mode)
                    mode->SetGameModeStatusMessageArrived(player->id, status);
            }
        }
    }
}

// Handler (cdecl: delivered, msg, session) for the confirmation of our game mode message: tells the
// mode object (slot 49) which player has it. A refusal counts as well: `delivered` is not looked at.
// FUNCTION: 0x000fe3a0
void HandleModeValueDelivered(int delivered, CNetMsgHeader *msg, CNetSession *session)
{
    if (msg->receiverId != session->m_localPlayerId) {
        int i = 0;
        if (0 < session->m_numPlayers) {
            CNetPlayer **pp = session->m_players;
            while (*pp == 0 || (*pp)->id != msg->receiverId) {
                i++;
                pp++;
                if (!(i < session->m_numPlayers))
                    return;
            }
            CNetPlayer *player = session->m_players[i];
            if (player) {
                CB3StageLogic *mode = SessionMode();
                if (mode)
                    mode->SetGameModeStatusMessageDelivered(msg->stamp, msg->receiverId);
            }
        }
    }
}

// FUNCTION: 0x000fe410
// Gets the session ready for a new game: no start of an event, no clock, the times of the host's messages, all eight players'
// records (in use or not) and the results cleared.
void CNetSession::ResetForNewEvent()
{
    m_startOwner = -1;
    m_clockBase = -1;
    m_sessionClock = 0.0f;
    m_keepAliveSentStamp = 0;
    m_hostHeardStamp = 0;
    m_restartHostTimeout = true;
    m_numHello = 0;
    m_startTime = -1.0f;
    m_startReceived = false;
    m_9A54 = false;
    for (int i = 0; i < m_numPlayers; i++) {
        if (m_players[i])
            m_players[i]->m_gotHello = 0;
    }
    m_countFramesDropped = false;
    m_numFramesDropped = 0;
    ((CNetTransport *)&m_link)->ClearSendBuffer();
    CNetPlayer **player = m_allPlayers;
    int n = 8;
    do {
        (*player)->ResetForGame();
        player++;
    } while (--n);
    ResetResults();
}

// FUNCTION: 0x000fe4d0
// Forgets the car, snapshot and game mode messages of every player, and the results; `full` = also which reliable messages have
// already come in.
void CNetSession::ClearPendingMessages(bool full)
{
    for (int i = 0; i < m_numPlayers; i++) {
        if (m_players[i])
            m_players[i]->ClearPendingMessages();
    }
    if (full)
        ClearSeenMessages();
    ResetResults();
}

// FUNCTION: 0x000fe520
// Empties the table of the players' results.
void CNetSession::ResetResults()
{
    for (int i = 0; i < NET_MAX_PLAYERS; i++) {
        SNetPlayerResult *slot = &m_results[i];
        slot->id = -1;
        slot->name[0] = 0;
        // The four bytes must be cleared through one pointer; probably they are an array in the original.
        unsigned char *b = &slot->m_tag;
        b[0] = 0;
        b[1] = 0;
        b[2] = 0;
        b[3] = 0;
        slot->finishReason = 0;
        slot->time = 0.0f;
        slot->bestLapTime = 0.0f;
        slot->takedowns = 0;
        slot->carsCrashed = 0;
        slot->crashDamage = 0;
        slot->crashMultiplier = 0;
        slot->cashBonus = 0;
        slot->crashPickups = 0;
        slot->scoreStolen = 0;
        slot->crashTotal = 0;
        slot->totalScore = 0;
        slot->m_48 = 0;
        slot->hasResult = 0;
        slot->resultShown = 0;
    }
    m_numResults = 0;
}

// FUNCTION: 0x000fe590
// The result of the player `id`, 0 if none has come.
SNetPlayerResult *CNetSession::FindResult(int id)
{
    for (int i = 0; i < m_numResults; i++) {
        if (id == m_results[i].id)
            return &m_results[i];
    }
    return 0;
}

// FUNCTION: 0x000fe5c0
// Every player's next three messages about the car go out at once, whoever's turn it is.
void CNetSession::StartSendBurst()
{
    for (int n = m_numPlayers, i = 0; i < n; i++) {
        if (m_players[i])
            m_players[i]->m_sendBurst = 3;
    }
}

static __forceinline void AbortLobbyRequest(CNetSession *session)
{
    CLobbyClient *lobby = &session->m_lobby;
    lobby->AbortRequest();
}

// FUNCTION: 0x000fe5f0
// The connection to the lobby server is lost (callback, cdecl: unused, session): cleans up and shows the screen that says so
// (MFS_DISCONNS), in the online menus at once, during an online event when the menus come back. Always returns true.
bool ConnectionDropped(int unused, CNetSession *session)
{
    CBuddyClient *buddy = (CBuddyClient *)session->m_buddies;
    if (session->m_onlineStage) {
        buddy->Destroy();
        AbortLobbyRequest(session);
        g_initialMenuState = kMenuStateServerDisconnect;
        return true;
    }
    if (session->m_onlineMenus) {
        g_menuFlow.m_onlineLoginToLobby.m_gamertagCopied = false;
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
        buddy->Destroy();
        session->ClearAllPlayers();
        if (g_frontEndShared.m_screen)
            g_frontEndShared.Reset();
        g_menuFlow.SetState(STATEID_NONE, 0);
        g_menuFlow.SetState(kMenuStateServerDisconnect, 0);
        AbortLobbyRequest(session);
        return true;
    }
    buddy->Destroy();
    VoipShutdown(session->m_voip);
    session->m_voip = 0;
    session->m_30DCC = false;
    CLobbyClient *lobby = &session->m_lobby;
    g_menuFlow.m_onlineLoginToLobby.m_gamertagCopied = false;
    g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
    lobby->AbortRequest();
    return true;
}

// True when the mean of the last four clock offsets is within 0.05 s (after at least 8 replies).
static __forceinline bool ClockOffsetsSmall(const CNetSession *s)
{
    float sum = 0.0f;
    if (s->m_numClockReplies < 8)
        return false;
    unsigned char n = s->m_numClockSamples;
    for (unsigned char i = 0; i < n; i++)
        sum = s->m_clockSamples[i] + sum;
    float avg = sum / n;
    if (avg > 0.05f)
        return false;
    if (avg < -0.05f)
        return false;
    return true;
}

// FUNCTION: 0x000fe6f0
// True for the owner of the game, and for the others once the measured clock offsets are small. The test must stay an
// inline function of its own with three `return false`, and its index an unsigned char.
bool CNetSession::IsClockStable()
{
    if (IsGameOwner())
        return true;
    return ClockOffsetsSmall(this);
}

// FUNCTION: 0x000fe760
// Text id for the kind of a login error (CXNetLink::m_errorKind). Nothing in the Xbox version sets the kind to anything but 0, and
// most of the texts are only "ERROR": what the others mean is not known.
int LobbyLoginErrorTextId(int kind)
{
    switch (kind) {
    case 4:
        return TEXT_ERROR_77;
    case 5:
    case 6:
        return TEXT_ERROR_7A;
    case 3:
        return TEXT_ERROR_78;
    case 2:
        return TEXT_ERROR_79;
    case 8:
        return TEXT_ERROR_7B;
    case 9:
        return TEXT_NO_NETWORK_DEVICE;
    case 10:
        return TEXT_NONE;
    case 7:
        return TEXT_ASK_RECONNECT;
    default:
        return TEXT_LOBBY_USER_NAME_INVALID;
    }
}
int LobbyErrorTextIdLow(int code);

// FUNCTION: 0x000fe7d0
// Text id for a lobby error code (code in EAX, this on the stack, ret 4). Among them: -2 can't play online now, -5 failed to
// sign in, -7 the name exists, -8 / -19 the game has started, -10 / -11 / -37 the name is not acceptable, -12 timeout,
// -17 no slots, -18 / -20 wrong password, -23 unknown room, -31 unknown machine, -43 not connected, -55 server busy.
int CNetSession::ErrorTextId(int code)
{
    CONV_STACK_THIS();
    if (code <= -1000)
        return LobbyErrorTextIdLow(code);
    switch (code) {
    case -2:
        return TEXT_CANNOT_PLAY_ONLINE_NOW;
    case -3:
        return TEXT_CREATE_GAME_FAILED;
    case -5:
        return TEXT_EA_SIGN_IN_FAILED;
    case -6:
        return TEXT_LOBBY_ACCOUNT_ALREADY_ON;
    case -7:
        return TEXT_LOBBY_GAME_NAME_EXISTS;
    case -19:
    case -8:
        return TEXT_LOBBY_ALREADY_STARTED;
    case -9:
        return TEXT_CREATE_PERSONA_FAILED;
    case -37:
    case -11:
    case -10:
        return TEXT_LOBBY_NAME_NOT_ACCEPTABLE;
    case -12:
        return TEXT_LOBBY_TIMEOUT;
    case -25:
    case -13:
        return TEXT_SESSION_GONE;
    case -50:
    case -14:
        return TEXT_LOBBY_TOURNAMENT_JOINED;
    case -28:
    case -15:
        return TEXT_LOBBY_USER_IN_GAME;
    case -33:
    case -16:
        return TEXT_LOBBY_NOT_IN_ROOM;
    case -17:
        return TEXT_LOBBY_NO_PLAYER_SLOTS;
    case -20:
    case -18:
        return TEXT_LOBBY_PASSWORD_INVALID;
    case -21:
        return TEXT_LOBBY_MISSING_PARAMETER;
    case -22:
        return TEXT_LOBBY_INVALID_PARAMETER;
    case -23:
        return TEXT_LOBBY_UNKNOWN_ROOM;
    case -24:
        return TEXT_LOBBY_NO_ACCOUNT_FOR_EMAIL;
    case -26:
        return TEXT_LOBBY_INVALID_RANGE;
    case -27:
        return TEXT_LOBBY_HOST_DOES_NOT_EXIST;
    case -29:
        return TEXT_LOBBY_NOT_ON_YOURSELF;
    case -30:
        return TEXT_LOBBY_UNKNOWN_RANKING;
    case -31:
        return TEXT_LOBBY_UNKNOWN_MACHINE;
    case -32:
        return TEXT_LOBBY_NO_PRIVATE_MESSAGES;
    case -34:
        return TEXT_LOBBY_NOT_IN_GAME;
    case -35:
        return TEXT_LOBBY_USER_IN_ROOM;
    case -36:
        return TEXT_LOBBY_NOT_OWNER;
    case -38:
        return TEXT_LOBBY_ACCOUNT_LOCKED;
    case -39:
        return TEXT_LOBBY_NAME_RESERVED;
    case -40:
        return TEXT_LOBBY_NO_GAME_PARAMETERS;
    case -41:
        return TEXT_LOBBY_ROOM_NOT_AUTHORIZED;
    case -42:
        return TEXT_LOBBY_ACCOUNT_HAS_NO_EMAIL;
    case -43:
        return TEXT_LOBBY_NOT_CONNECTED;
    case -44:
        return TEXT_LOBBY_INVALID_GAME_ID;
    case -45:
        return TEXT_LOBBY_INVALID_IP_ADDRESS;
    case -46:
        return TEXT_LOBBY_NOT_PLAYER_IN_GAME;
    case -47:
        return TEXT_LOBBY_PASSWORD_LENGTH;
    case -48:
        return TEXT_LOBBY_NAME_LENGTH;
    case -49:
        return TEXT_LOBBY_EMAIL_LENGTH;
    case -51:
        return TEXT_LOBBY_NO_SPACE;
    case -52:
        return TEXT_LOBBY_ITEM_NOT_FOUND;
    case -53:
        return TEXT_LOBBY_ITEM_EXISTS;
    case -54:
        return TEXT_LOBBY_NOT_GAME_HOST;
    case -55:
        return TEXT_LOBBY_SERVER_BUSY;
    case 0:
        return TEXT_ASK_RECONNECT;
    default:
        return TEXT_ASK_RECONNECT;
    }
}

// FUNCTION: 0x000fea50
// Text id for the lobby error codes -1061..-1000 (code in EAX, plain function, tail of ErrorTextId).
int LobbyErrorTextIdLow(int code)
{
    switch (code) {
    case -1000:
        return TEXT_LOBBY_ACCOUNT_NAME_INVALID;
    case -1001:
        return TEXT_LOBBY_USER_NAME_INVALID;
    case -1002:
        return TEXT_LOBBY_NETWORK_DIFFICULTIES;
    case -1003:
        return TEXT_LOBBY_TOO_MANY_USER_NAMES;
    case -1004:
        return TEXT_LOBBY_CHANGE_DEFAULT_NAME;
    case -1005:
        return TEXT_LOBBY_MASTER_NOT_AUTHORIZED;
    case -1006:
        return TEXT_LOBBY_USER_NOT_AUTHORIZED;
    case -1007:
        return TEXT_LOBBY_RANKING_NOT_UPDATED;
    case -1008:
        return TEXT_LOBBY_INVALID_START;
    case -1009:
        return TEXT_LOBBY_ON_DETENTION;
    case -1010:
        return TEXT_LOBBY_KICKED_FROM_ROOM;
    case -1011:
        return TEXT_LOBBY_NO_PRIVILEGES;
    case -1012:
        return TEXT_LOBBY_NEWS_START_INDEX;
    case -1013:
        return TEXT_LOBBY_USER_ALREADY_ON;
    case -1014:
        return TEXT_LOBBY_MUST_AGREE_TO_TERMS;
    case -1015:
        return TEXT_LOBBY_SAME_VALUE;
    case -1016:
        return TEXT_LOBBY_ACTION_IGNORED;
    case -1017:
        return TEXT_LOBBY_ALREADY_CHALLENGING;
    case -1018:
        return TEXT_LOBBY_FEATURE_DISABLED;
    case -1019:
        return TEXT_LOBBY_FALSE_REPORT;
    case -1020:
        return TEXT_LOBBY_CANNOT_KICK_HOST;
    case -1021:
        return TEXT_LOBBY_NOT_RANKED;
    case -1022:
        return TEXT_LOBBY_GAME_QUIT;
    case -1023:
        return TEXT_LOBBY_GAME_TOO_SHORT;
    case -1024:
        return TEXT_LOBBY_OVERFLOW;
    case -1025:
        return TEXT_LOBBY_BAD_COMMAND_LINE;
    case -1026:
        return TEXT_LOBBY_USER_ONLINE;
    case -1027:
        return TEXT_LOBBY_ALREADY_UNRANKED;
    case -1028:
        return TEXT_LOBBY_NOT_ON_KICK_LIST;
    case -1029:
        return TEXT_LOBBY_BLACKLISTED;
    case -1030:
        return TEXT_LOBBY_INVALID_EMAIL;
    case -1031:
        return TEXT_LOBBY_INVALID_PARENT_EMAIL;
    case -1032:
        return TEXT_LOBBY_INVALID_BIRTH_DATE;
    case -1033:
        return TEXT_LOBBY_INVALID_GENDER;
    case -1034:
        return TEXT_LOBBY_INVALID_SPAM_SETTINGS;
    case -1035:
        return TEXT_LOBBY_TOO_MANY_REQUESTS;
    case -1036:
        return TEXT_LOBBY_CHEATING;
    case -1037:
        return TEXT_LOBBY_TOO_YOUNG;
    case -1038:
        return TEXT_LOBBY_NO_SERVER;
    case -1039:
        return TEXT_LOBBY_TOURNAMENT_NAME;
    case -1040:
        return TEXT_LOBBY_TOURNAMENT_NOT_JOINED;
    case -1041:
        return TEXT_LOBBY_INVALID_TEAM;
    case -1042:
        return TEXT_LOBBY_ITEM_EXISTS;
    case -1043:
        return TEXT_LOBBY_TOURNAMENT_STARTED;
    case -1044:
        return TEXT_LOBBY_NEW_PASSWORD_INVALID;
    case -1045:
        return TEXT_LOBBY_CHEAT_DEVICE;
    case -1046:
        return TEXT_LOBBY_HOST_MAY_NOT_LEAVE;
    case -1047:
        return TEXT_LOBBY_TOO_FEW_PLAYERS;
    case -1048:
        return TEXT_LOBBY_ALREADY_HOSTING;
    case -1049:
        return TEXT_LOBBY_ALREADY_STARTED;
    case -1050:
        return TEXT_LOBBY_TOURNAMENT_FORMAT;
    case -1052:
    case -1051:
        return TEXT_LOBBY_INVALID_OPERATION;
    case -1053:
        return TEXT_LOBBY_UNKNOWN_VIEW;
    case -1054:
        return TEXT_LOBBY_INVALID_PARTITION;
    case -1055:
        return TEXT_LOBBY_NOT_A_MEMBER;
    case -1056:
        return TEXT_LOBBY_UNKNOWN_USER_SET;
    case -1057:
        return TEXT_LOBBY_ALREADY_IN_WBOC;
    case -1058:
        return TEXT_LOBBY_WBOC_FULL;
    case -1059:
        return TEXT_LOBBY_NOT_LOCKED;
    case -1060:
        return TEXT_LOBBY_WRONG_GAME_PASSWORD;
    case -1061:
        return TEXT_LOBBY_MUST_SHARE_INFO;
    default:
        return TEXT_ASK_RECONNECT;
    }
}

// FUNCTION: 0x000fece0
// Text id for an error of the friends list (ONLINEERROR_, cg1/buddyclient.h), not of the lobby server as in ErrorTextId.
int FriendsErrorTextId(int code)
{
    switch (code) {
    case ONLINEERROR_NONE:
        return TEXT_ASK_RECONNECT;
    case 1:
        return TEXT_ASK_RECONNECT;
    case ONLINEERROR_USER_NAME:
        return TEXT_LOBBY_USER_NAME_INVALID;
    case ONLINEERROR_PARAMETER:
        return TEXT_LOBBY_INVALID_PARAMETER;
    case ONLINEERROR_NOT_CONNECTED:
        return TEXT_LOBBY_NOT_CONNECTED;
    case ONLINEERROR_NO_SLOTS:
        return TEXT_LOBBY_NO_PLAYER_SLOTS;
    case ONLINEERROR_PASSWORD:
        return TEXT_LOBBY_PASSWORD_INVALID;
    case ONLINEERROR_NOT_AUTHORISED:
        return TEXT_LOBBY_USER_NOT_AUTHORIZED;
    case ONLINEERROR_TIMEOUT:
        return TEXT_LOBBY_TIMEOUT;
    case ONLINEERROR_CANCELLED:
        return TEXT_LOBBY_CANCELLED;
    case 15:
        return TEXT_ASK_RECONNECT;
    case 16:
        return TEXT_ASK_RECONNECT;
    case ONLINEERROR_UNKNOWN:
        return TEXT_ASK_RECONNECT;
    }
    return TEXT_ASK_RECONNECT;
}

// FUNCTION: 0x000fed70
// True for the cars, the results and the state of the game mode. What they have in common is not known: it is
// not what is sent reliably (the cars are not, the greeting and the start are). It is only used as g_netTypeHook, whose callers
// do nothing with the answer.
bool IsGameDataMsgType(int type)
{
    switch (type) {
    case NETMSGTYPE_CLOCK: case NETMSGTYPE_VOICE: case NETMSGTYPE_HEADSET: case NETMSGTYPE_NAT_TEST:
    case NETMSGTYPE_NAT_5: case NETMSGTYPE_CONNECT: case 7:
        return false;
    case NETMSGTYPE_CAR:
        return true;
    case NETMSGTYPE_PEERS: case NETMSGTYPE_HELLO: case NETMSGTYPE_START:
        return false;
    case NETMSGTYPE_RESULT:
        return true;
    case NETMSGTYPE_PING: case NETMSGTYPE_PONG: case NETMSGTYPE_KEEP_ALIVE: case NETMSGTYPE_NEW_HOST:
    case NETMSGTYPE_VOICE_STATE: case NETMSGTYPE_SNAP_HEADER: case NETMSGTYPE_SNAP_BLOCK:
        return false;
    case NETMSGTYPE_MODE_STATUS:
        return true;
    }
    return false;
}
