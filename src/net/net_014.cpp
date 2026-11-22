// Online session helpers (config/tu_split.csv tu 358, 0xFE320-0xFEDB0): the player slot table at
// session+0x30800, error/event text ids and the clock-sync checks.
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

// The game-mode object the running session task points at (g_session+0x1B8); its slots 49 and 50
// take (player id, value) and are not named in app/racetask.h's CTaskMode.
struct CModeObj { void Slot(int playerId, int value); };
typedef void (CModeObj::*ModeSlotFn)(int playerId, int value);
struct CModeObjS { void Slot(unsigned short stamp, int playerId); };
typedef void (CModeObjS::*ModeStampFn)(unsigned short stamp, int playerId);
static __forceinline void *SessionMode()
{
    return g_session ? *(void **)((char *)g_session + 0x1B8) : 0;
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

// Crt function at 0x2425D0 (non-LTCG library code in .text): releases the block at session+0x91B8.
void __cdecl Crt_2425D0(void *p);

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

// FUNCTION: 0x000fe760
// Text id for a lobby event kind (this is a plain function, kind in EAX).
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

// FUNCTION: 0x000fe7d0
// Text id for a lobby error code (code in EAX, this on the stack, ret 4).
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

// FUNCTION: 0x000fece0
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

// FUNCTION: 0x000fe520
void CNetSession::ResetSlots()
{
    for (int i = 0; i < NET_MAX_PLAYERS; i++) {
        SNetSlot *slot = &m_slots[i];
        slot->id = -1;
        slot->m_04 = 0;
        // esc204: the four bytes at +0x14 are cleared through one byte pointer (an array in the
        // original, probably): that makes +0x16 the loop's anchor as in the game (member stores: 26).
        unsigned char *b = &slot->m_14;
        b[0] = 0;
        b[1] = 0;
        b[2] = 0;
        b[3] = 0;
        slot->m_18 = 0;
        slot->m_1C = 0.0f;
        slot->m_20 = 0.0f;
        slot->m_24 = 0;
        slot->m_30 = 0;
        slot->m_2C = 0;
        slot->m_34 = 0;
        slot->m_38 = 0;
        slot->m_3C = 0;
        slot->m_3D = 0;
        slot->m_40 = 0;
        slot->m_44 = 0;
        slot->m_48 = 0;
        slot->m_4C = 0;
        slot->m_4D = 0;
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

// f38y (36, unchanged): the whole sample test as an inline behind `IsGameOwner() ||` 42 (int constants, true and
// false blocks swapped); only the float test as an inline (`return ClockOffsetSmall(sum / n)`, if/return or
// ternary body) after an early `if (m_30D80 < 8) return false;` 36 with the same code as below: the three false
// exits are merged before layout whatever inline they come from.
// FUNCTION: 0x000fe6f0 (NONMATCHING esc400 141 -> 36: an `unsigned char` loop index stops the 4x unroll and gives the game's movzx count-down loop, `sum = m_30D70[i] + sum` the XMM1 shape, `avg > 0.05 || avg < -0.05` the two ja tests; left: the game places the shared `return false` block right after the m_30D80 test (jge over it), ours at the end. Same 36 for: early `if (m_30D80 < 8) return false;`, if/else, two separate ifs, `!(>) && !(<)`; worse: sum declared in the block, a bool result variable, m_30D85 re-read instead of n; esc403: `if (!IsGameOwner()) {..} return true;` 39, `return !(avg > .05 || avg < -.05)` 54 (the early count-test false block then DOES stay inline: it is only sunk once it is tail-merged with the float tests' false), goto to a label in the early block 36; w54c: early `if (m_30D80 < 8) return false;` + `return true` tail 36 / 39 (the false block is sunk to the end and the loop head then needs a 5-byte pad, `jmp +3; lea ecx,[ecx]`, where the game has a 1-byte nop: the 4-byte inline false block is the whole difference in the pad), `if (!(a || b)) return true; return false;` 36. Earlier: pointer walk, count-down byte, early return, negated conditions)
bool CNetSession::IsClockStable()
{
    if (IsGameOwner())
        return true;
    float sum = 0.0f;
    if (m_30D80 >= 8) {
        unsigned char n = m_30D85;
        for (unsigned char i = 0; i < n; i++)
            sum = m_30D70[i] + sum;
        float avg = sum / n;
        if (avg > 0.05f || avg < -0.05f)
            return false;
        return true;
    }
    return false;
}

// FUNCTION: 0x000fe5c0
void CNetSession::Func_FE5C0()
{
    for (int n = m_numPlayers, i = 0; i < n; i++) {
        if (m_players[i])
            *((unsigned char *)m_players[i] + 0x4d79) = 3;   // player state byte (placeholder)
    }
}

// FUNCTION: 0x000fe4d0
void CNetSession::Func_FE4D0(bool full)
{
    for (int i = 0; i < m_numPlayers; i++) {
        if (m_players[i])
            m_players[i]->Func_1002F0();
    }
    if (full)
        Func_1B8750();
    ResetSlots();
}

// FUNCTION: 0x000fe410
// Clears the clock/lobby state for a new session (this=EAX).
void CNetSession::Func_FE410()
{
    char *raw = (char *)this;
    *(int *)(raw + 0x30DE8) = -1;
    *(int *)(raw + 0x30DE0) = -1;
    *(float *)(raw + 0x30D98) = 0.0f;
    m_30DC4 = 0;
    m_30DC6 = 0;
    m_30DC8 = true;
    m_numHello = 0;
    *(float *)(raw + 0x30DE4) = -1.0f;
    raw[0x30DEC] = 0;
    raw[0x9A54] = 0;
    for (int i = 0; i < m_numPlayers; i++) {
        if (m_players[i])
            m_players[i]->m_gotHello = 0;
    }
    m_30DD8 = false;
    m_30DD4 = 0;
    ((CNetTransport *)(raw + 0x92A8))->Vfn13();
    CNetPlayer **ring = (CNetPlayer **)(raw + 0x307E0);
    int n = 8;
    do {
        (*ring)->Func_100440();
        ring++;
    } while (--n);
    ResetSlots();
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
    CBuddyClient *buddy = (CBuddyClient *)((char *)session + 0x984C);
    if (session->m_isHost) {
        buddy->Destroy();
        AbortLobbyRequest(session);
        g_raceMusicId = 0x94413E70BF8E74AFui64;
        return true;
    }
    if (session->m_30DDA) {
        g_menuFlow.m_state630.m_80 = false;
        g_menuFlow.m_state630.m_82 = false;
        buddy->Destroy();
        session->Func_1B7CC0();
        if (g_feCurrentScreen)
            g_feFade.Reset();
        g_menuFlow.SetState(0x6D6123044330FCCFui64, 0);
        g_menuFlow.SetState(0x94413E70BF8E74AFui64, 0);
        AbortLobbyRequest(session);
        return true;
    }
    buddy->Destroy();
    Crt_2425D0(*(void **)((char *)session + 0x91B8));
    *(void **)((char *)session + 0x91B8) = 0;
    *((char *)session + 0x30DCC) = 0;
    CLobbyClient *lobby = &session->m_lobby;
    g_menuFlow.m_state630.m_80 = false;
    g_menuFlow.m_state630.m_82 = false;
    lobby->AbortRequest();
    return true;
}
