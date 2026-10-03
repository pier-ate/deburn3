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

// FUNCTION: 0x000fe520 (NONMATCHING instructions identical; the loop pointer is anchored at slot+0x16 in the original, slot+0x14 here. Not explained by field order, indexing form or array layout of +0x14..+0x17)
void CNetSession::ResetSlots()
{
    for (int i = 0; i < NET_MAX_PLAYERS; i++) {
        SNetSlot *slot = &m_slots[i];
        slot->id = -1;
        slot->m_04 = 0;
        slot->m_14 = 0;
        slot->m_15 = 0;
        slot->m_16 = 0;
        slot->m_17 = 0;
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

// FUNCTION: 0x000fe6f0 (NONMATCHING float register roles/compare orientation: original keeps sum in XMM0 with `sum = f + sum` through XMM1 and tests `avg > 0.05` via comiss mem; tried: pointer walk, count-down byte, early return, negated conditions)
bool CNetSession::IsClockStable()
{
    if (IsGameOwner())
        return true;
    float sum = 0.0f;
    if (m_30D80 >= 8) {
        unsigned char n = m_30D85;
        for (int i = 0; i < n; i++)
            sum += m_30D70[i];
        float avg = sum / n;
        if (avg <= 0.05f && avg >= -0.05f)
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

// FUNCTION: 0x000fe5f0 (NONMATCHING last branch: original stores +0x91B8/+0x30DCC, computes lea ecx, stores both g_fe bools, then loads the vtable; mine loads the vtable before the bool stores; tried: helper, local lobby ptr at top/mid/end, cast pointer, blk local)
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
        g_fe_567820 = false;
        g_fe_567822 = false;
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
    g_fe_567820 = false;
    g_fe_567822 = false;
    lobby->AbortRequest();
    return true;
}
