// Helpers of the online session (CNetSession): the table of the player slots, the texts for the lobby server's error codes,
// and the checks of the clock.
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
#include "net/netsession_min.h"
#include "core/conv.h"
#include "core/defs.h"
#include "vehicle/netsnapshot.h"
#include "cg1/buddyclient.h"
#include "cg1/statemachine.h"
#include "app/racetask.h"
#include "frontend/screenmgr.h"
#include "frontend/menuflow.h"
#include "frontend/online/onlinefe.h"
#include "app/stagebase.h"              // CStageBase::mode

// The game-mode object the running session task points at (g_session+0x1B8); its slots 49 and 50
// take (player id, value) and are not named in app/racetask.h's CB3StageLogic.
struct CModeObj { void Slot(int playerId, int value); };
typedef void (CModeObj::*ModeSlotFn)(int playerId, int value);
struct CModeObjS { void Slot(unsigned short stamp, int playerId); };
typedef void (CModeObjS::*ModeStampFn)(unsigned short stamp, int playerId);
static __forceinline void *SessionMode()
{
    return g_session ? (void *)((CStageBase *)g_session)->mode : 0;
}
static __forceinline void CallModeSlot(void *mode, int slot, int a, int b)
{
    union { void *raw; ModeSlotFn fn; } slotFn;
    slotFn.raw = (*(void ***)mode)[slot];
    (((CModeObj *)mode)->*slotFn.fn)(a, b);
}

static __forceinline void CallModeStamp(void *mode, int slot, unsigned short a, int b)
{
    union { void *raw; ModeStampFn fn; } slotFn;
    slotFn.raw = (*(void ***)mode)[slot];
    (((CModeObjS *)mode)->*slotFn.fn)(a, b);
}

// 0x2425D0, EA's voice chat library: ends the voice chat (session +0x91B8).
void __cdecl VoipShutdown(void *p);

// Receive handler (cdecl: msg, unused, session): relays a one-byte value to the mode object
// (slot 50) for the sending player and clears the message's flag bit 0.
// FUNCTION: 0x000fe320
void HandleModeValue(CNetMsgHeader *msg, int unused, CNetSession *session)
{
    if (msg->seq != session->m_localPlayerId) {
        int i = 0;
        if (0 < session->m_numPlayers) {
            CNetPlayer **pp = session->m_players;
            while (*pp == 0 || (*pp)->id != msg->seq) {
                i++;
                pp++;
                if (!(i < session->m_numPlayers))
                    return;
            }
            CNetPlayer *player = session->m_players[i];
            if (player) {
                int value;
                if (msg->flags & 1) {
                    *(unsigned char *)&value = ((unsigned char *)msg)[0x10];
                    msg->flags &= ~1;
                }
                void *mode = SessionMode();
                if (mode)
                    CallModeSlot(mode, 50, player->id, value);
            }
        }
    }
}

// Receive handler (cdecl: unused, msg, session) for a message carrying a stamp: relays it to the
// mode object (slot 49) for the sending player.
// FUNCTION: 0x000fe3a0
void HandleModeStamp(int unused, CNetMsgHeader *msg, CNetSession *session)
{
    if (msg->ack != session->m_localPlayerId) {
        int i = 0;
        if (0 < session->m_numPlayers) {
            CNetPlayer **pp = session->m_players;
            while (*pp == 0 || (*pp)->id != msg->ack) {
                i++;
                pp++;
                if (!(i < session->m_numPlayers))
                    return;
            }
            CNetPlayer *player = session->m_players[i];
            if (player) {
                void *mode = SessionMode();
                if (mode)
                    CallModeStamp(mode, 49, msg->stamp, msg->ack);
            }
        }
    }
}

// FUNCTION: 0x000fe410
// Clears the clock/lobby state for a new session.
void CNetSession::ResetNetworkTime()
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
    CNetPlayer **ring = m_freePlayers;
    int n = 8;
    do {
        (*ring)->ResetForGame();
        ring++;
    } while (--n);
    ResetSlots();
}

// FUNCTION: 0x000fe4d0
// Forgets the messages under way of every player, and the slots; `full` = also which reliable messages have already come in.
void CNetSession::ClearPendingMessages(bool full)
{
    for (int i = 0; i < m_numPlayers; i++) {
        if (m_players[i])
            m_players[i]->ClearPendingMessages();
    }
    if (full)
        ClearSeenMessages();
    ResetSlots();
}

// FUNCTION: 0x000fe520
// Empties the table of player slots.
void CNetSession::ResetSlots()
{
    for (int i = 0; i < NET_MAX_PLAYERS; i++) {
        SNetSlot *slot = &m_slots[i];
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
        slot->scoreChange = 0;
        slot->m_48 = 0;
        slot->hasResult = 0;
        slot->resultShown = 0;
    }
    m_numSlots = 0;
}

// FUNCTION: 0x000fe590
SNetSlot *CNetSession::FindSlot(int id)
{
    for (int i = 0; i < m_numSlots; i++) {
        if (id == m_slots[i].id)
            return &m_slots[i];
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
// Leaves the online session screens (cdecl: unused, session); always succeeds.
bool LeaveOnlineSession(int unused, CNetSession *session)
{
    CBuddyClient *buddy = (CBuddyClient *)session->m_buddies;
    if (session->m_isHost) {
        buddy->Destroy();
        AbortLobbyRequest(session);
        g_initialMenuState = 0x94413E70BF8E74AFui64;
        return true;
    }
    if (session->m_onlineMenus) {
        g_menuFlow.m_onlineLoginToLobby.m_gamertagCopied = false;
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
        buddy->Destroy();
        session->ClearAllPlayers();
        if (g_feFade.m_screen)
            g_feFade.Reset();
        g_menuFlow.SetState(0x6D6123044330FCCFui64, 0);
        g_menuFlow.SetState(0x94413E70BF8E74AFui64, 0);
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

// True when the mean of the clock offset samples is within 0.05 s (at least 8 samples needed).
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
// Text id for a lobby event kind.
int LobbyEventTextId(int kind)
{
    switch (kind) {
    case 4:
        return 0x77;
    case 5:
    case 6:
        return 0x7A;
    case 3:
        return 0x78;
    case 2:
        return 0x79;
    case 8:
        return 0x7B;
    case 9:
        return 0x7C;
    case 10:
        return 0xF90;
    case 7:
        return 0x7D;
    default:
        return 0x43D;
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
        return 0x10;
    case -3:
        return 0x73;
    case -5:
        return 0x7e;
    case -6:
        return 0x45b;
    case -7:
        return 0x442;
    case -19:
    case -8:
        return 0x493;
    case -9:
        return 0x40e;
    case -37:
    case -11:
    case -10:
        return 0x45c;
    case -12:
        return 0x46b;
    case -25:
    case -13:
        return 0x63;
    case -50:
    case -14:
        return 0x486;
    case -28:
    case -15:
        return 0x451;
    case -33:
    case -16:
        return 0x454;
    case -17:
        return 0x464;
    case -20:
    case -18:
        return 0x43e;
    case -21:
        return 0x440;
    case -22:
        return 0x441;
    case -23:
        return 0x448;
    case -24:
        return 0x44a;
    case -26:
        return 0x44c;
    case -27:
        return 0x450;
    case -29:
        return 0x452;
    case -30:
        return 0x449;
    case -31:
        return 0x44b;
    case -32:
        return 0x453;
    case -34:
        return 0x455;
    case -35:
        return 0x456;
    case -36:
        return 0x45a;
    case -38:
        return 0x45d;
    case -39:
        return 0x45e;
    case -40:
        return 0x463;
    case -41:
        return 0x477;
    case -42:
        return 0x478;
    case -43:
        return 0x47a;
    case -44:
        return 0x47b;
    case -45:
        return 0x47c;
    case -46:
        return 0x47d;
    case -47:
        return 0x481;
    case -48:
        return 0x482;
    case -49:
        return 0x483;
    case -51:
        return 0x487;
    case -52:
        return 0x488;
    case -53:
        return 0x489;
    case -54:
        return 0x490;
    case -55:
        return 0x496;
    case 0:
        return 0x7d;
    default:
        return 0x7d;
    }
}

// FUNCTION: 0x000fea50
// Text id for the lobby error codes -1061..-1000 (code in EAX, plain function, tail of ErrorTextId).
int LobbyErrorTextIdLow(int code)
{
    switch (code) {
    case -1000:
        return 0x43c;
    case -1001:
        return 0x43d;
    case -1002:
        return 0x43f;
    case -1003:
        return 0x443;
    case -1004:
        return 0x444;
    case -1005:
        return 0x445;
    case -1006:
        return 0x446;
    case -1007:
        return 0x447;
    case -1008:
        return 0x44d;
    case -1009:
        return 0x44e;
    case -1010:
        return 0x44f;
    case -1011:
        return 0x457;
    case -1012:
        return 0x458;
    case -1013:
        return 0x459;
    case -1014:
        return 0x45f;
    case -1015:
        return 0x460;
    case -1016:
        return 0x461;
    case -1017:
        return 0x462;
    case -1018:
        return 0x465;
    case -1019:
        return 0x466;
    case -1020:
        return 0x467;
    case -1021:
        return 0x468;
    case -1022:
        return 0x469;
    case -1023:
        return 0x46a;
    case -1024:
        return 0x46c;
    case -1025:
        return 0x46d;
    case -1026:
        return 0x46e;
    case -1027:
        return 0x46f;
    case -1028:
        return 0x470;
    case -1029:
        return 0x471;
    case -1030:
        return 0x472;
    case -1031:
        return 0x473;
    case -1032:
        return 0x474;
    case -1033:
        return 0x475;
    case -1034:
        return 0x476;
    case -1035:
        return 0x479;
    case -1036:
        return 0x47e;
    case -1037:
        return 0x47f;
    case -1038:
        return 0x480;
    case -1039:
        return 0x484;
    case -1040:
        return 0x485;
    case -1041:
        return 0x48a;
    case -1042:
        return 0x489;
    case -1043:
        return 0x48c;
    case -1044:
        return 0x48d;
    case -1045:
        return 0x48e;
    case -1046:
        return 0x48f;
    case -1047:
        return 0x491;
    case -1048:
        return 0x492;
    case -1049:
        return 0x493;
    case -1050:
        return 0x494;
    case -1052:
    case -1051:
        return 0x495;
    case -1053:
        return 0x498;
    case -1054:
        return 0x499;
    case -1055:
        return 0x49a;
    case -1056:
        return 0x49b;
    case -1057:
        return 0x49c;
    case -1058:
        return 0x49d;
    case -1059:
        return 0x49e;
    case -1060:
        return 0x49f;
    case -1061:
        return 0x4a0;
    default:
        return 0x7d;
    }
}

// FUNCTION: 0x000fece0
// Text id for an error of the lobby.
int LobbyErrorTextId(int code)
{
    switch (code) {
    case 0:
        return 0x7D;
    case 1:
        return 0x7D;
    case 2:
        return 0x43D;
    case 3:
        return 0x441;
    case 4:
        return 0x47A;
    case 6:
        return 0x464;
    case 7:
        return 0x43E;
    case 12:
        return 0x446;
    case 13:
        return 0x46B;
    case 14:
        return 0x497;
    case 15:
        return 0x7D;
    case 16:
        return 0x7D;
    case 17:
        return 0x7D;
    }
    return 0x7D;
}

// FUNCTION: 0x000fed70
// True for the types 8, 12 and 20, probably those that must arrive. It is only used as g_netTypeHook, whose callers do
// nothing with the answer.
bool IsReliableMsgType(int type)
{
    switch (type) {
    case 1: case 2: case 3: case 4: case 5: case 6: case 7:
        return false;
    case 8:
        return true;
    case 9: case 10: case 11:
        return false;
    case 12:
        return true;
    case 13: case 14: case 15: case 16: case 17: case 18: case 19:
        return false;
    case 20:
        return true;
    }
    return false;
}
