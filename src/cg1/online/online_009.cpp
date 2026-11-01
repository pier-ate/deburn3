// Buddy presence queries and the online game join handshake, config/tu_split.csv tu 541.
#include <string.h>
#include "cg1/peerjoin.h"

// FUNCTION: 0x001be940
int CBuddyList::GetPresence(const char *name, const char **presence)
{
    BuddyT *buddy = BuddyApiFind(m_buddyApi, name);
    if (buddy == 0)
        return BUDDY_ERR_NOT_FOUND;
    *presence = BuddyGetPresence(buddy);
    return 0;
}

// FUNCTION: 0x001be970
int CBuddyList::IsJoinable(const char *name, bool *joinable)
{
    BuddyT *buddy = BuddyApiFind(m_buddyApi, name);
    if (buddy == 0)
        return BUDDY_ERR_NOT_FOUND;
    *joinable = BuddyIsJoinable(buddy) != 0;
    return 0;
}

// The player's first message slot in use, or 0.
static inline unsigned char *FirstLiveIn(const SJoinPlayerView *player)
{
    for (int i = 0; i < player->m_numMsgSlots; i++)
        if (player->m_inSlots[i].m_state == 2)
            return player->m_inSlots[i].m_msg;
    return 0;
}

static inline unsigned char *FirstLiveOut(const SJoinPlayerView *player)
{
    for (int i = 0; i < player->m_numMsgSlots; i++)
        if (player->m_outSlots[i].m_state == 2)
            return player->m_outSlots[i].m_msg;
    return 0;
}

// FUNCTION: 0x001be9b0
void __stdcall ClearPendingSends(CPeerJoin *join)
{
    if (!join->m_clearPending)
        return;
    for (int i = 0; i < join->m_session->m_numPlayers; i++) {
        SJoinPlayerView *player = join->m_session->m_players[i];
        if (player) {
            unsigned char *in = FirstLiveIn(player);
            unsigned char *out = FirstLiveOut(player);
            *in &= ~1;
            *out &= ~1;
        }
    }
}

// FUNCTION: 0x001bea60  (NONMATCHING: esc313: the game passes m_value (+0xC) in OnPacket's stack slot and m_port (+0x14) in EAX = port; the earlier body swapped them (behaviour bug, fixed). OnPacket declared (from, port, value, type) so the game's ECX-type-first set-up order follows (esc293): 36 -> 31. Left: the game keeps the flags byte in BL and stores it after the argument loads (value loaded by movzx into ESI and pushed); ours stores AL first. tried: flags local, argument locals before the store, a 1-bit bitfield, value as int (37); best score 31)
void __cdecl JoinPacketCallback(SJoinPacket *packet, int unused, CPeerJoin *join)
{
    if (!(packet->m_flags & 1))
        return;
    packet->m_flags &= ~1;
    join->OnPacket(packet->m_from, packet->m_port, packet->m_value, packet->m_type);
}

// FUNCTION: 0x001bea90
void CPeerJoin::OnIdle(int type, int from, unsigned short port)
{
    switch (type) {
    case JOINPKT_RESTART:
        Restart(from, port);
        break;
    case JOINPKT_REQUEST:
        m_host = from;
        QueueEvent(3, from);
        m_state = JOINSTATE_JOINING;
        m_stateTime = 0.0f;
        break;
    }
}

// FUNCTION: 0x001beae0
// Host side of the join handshake: handles a join packet from a peer (request, accept, ack, restart);
// once every session player has acked, the host starts the session.
void CPeerJoin::OnHosting(int type, int from, unsigned short port)
{
    int ackIdx;
    switch (type) {
    case JOINPKT_REQUEST :
        QueueEvent(2, from);
        return;
    case JOINPKT_ACCEPT :
        QueueEvent(5, -1);
        m_state = JOINSTATE_IDLE;
        m_stateTime = 0.0f;
        return;
    case JOINPKT_ACK :
        {
            int i = 0;
            for (; i < m_numAcked; i++) {
                if (m_acked[i] == from)
                    break;
            }
            if (i == m_numAcked && m_numAcked < PEERJOIN_MAX_PLAYERS) {
                if (m_numAcked < PEERJOIN_MAX_PLAYERS) {
                    m_acked[m_numAcked] = from;
                    m_numAcked++;
                }
            }
            SJoinPlayerView *player;
            int playerIdx = 0;
            while (playerIdx < m_session->m_numPlayers) {
                player = m_session->m_players[playerIdx];
                if (player) {
                    for (ackIdx = 0; ackIdx < PEERJOIN_MAX_PLAYERS; ackIdx++)
                        if (m_acked[ackIdx] == player->m_id)
                            break;
                    if (ackIdx == PEERJOIN_MAX_PLAYERS)
                        return;
                }
                playerIdx++;
            }
            unsigned long localId = m_session->m_localPlayerId;
            m_started = true;
            m_820 = m_81c = 0;
            m_target = localId;
            m_restartValue = m_817c;
            m_816a = true;
            QueueEvent(6, -1);
            m_state = JOINSTATE_STARTING;
            m_stateTime = 0.0f;
            return;
        }
    case JOINPKT_RESTART :
        Restart(from, port);
        return;
    }
}

// FUNCTION: 0x001bec20
void CPeerJoin::OnJoining(int type, int from, unsigned short port)
{
    switch (type) {
    case JOINPKT_REQUEST:
        QueueEvent(2, from);
        break;
    case JOINPKT_REFUSE:
    case JOINPKT_LEAVE:
        if (m_host == from) {
            m_host = -1;
            m_state = JOINSTATE_IDLE;
            m_stateTime = 0.0f;
        }
        break;
    case JOINPKT_RESTART:
        Restart(from, port);
        break;
    }
}

// FUNCTION: 0x001bec90
void CPeerJoin::OnRestarting(int from, int type, unsigned short port)
{
    switch (type) {
    case JOINPKT_REFUSE:
        if (m_target == from) {
            if (m_8164 != -1 && m_8120 != 0) {
                m_port = port;
                return;
            }
            m_target = -1;
            m_host = -1;
            m_8120 = 0;
            m_8164 = -1;
            m_state = JOINSTATE_IDLE;
            m_stateTime = 0.0f;
        }
        break;
    case JOINPKT_REQUEST:
        QueueEvent(2, from);
        break;
    }
}

// FUNCTION: 0x001bed00
// esc313: declared (from, port, value, type): the only caller (0x1BEA60) sets ECX=type first, so type is
// the last declared register arg (esc293); still MATCH. value is the stack slot (packet +0xC, unused).
// (formerly not matching:: register assignment of the arguments (game: type=ECX, from=ESI, port=EAX; here type=ESI, from=EAX, port=ECX); the tail-call structure matches; M38: declaration orders (from, port, value, type) and (port, type, from, value) give the identical allocation, the body decides, not the order; sv52_09 tried: wrapping if + breaks (16, kept), (from, type, ...) decl+caller swap (16), no value-slot pin (worse), switch(type) in STARTING arm (worse), int port copy (worse); suspect: which of the 3 params is pushed out to ESI is an allocator tie, maybe a different STARTING-arm source; best score 16)
void CPeerJoin::OnPacket(int from, unsigned short port, unsigned short value, int type)
{
    {
        const void *valueAddr = &value;
        (void) valueAddr;
    }
    if (0 > m_session->m_localPlayerId) {
        return;
    }
    switch (m_state) {
    case JOINSTATE_IDLE :
        OnIdle(type, from, port);
        return;
    case JOINSTATE_HOSTING :
        OnHosting(type, from, port);
        return;
    case JOINSTATE_STARTING :
        switch (type) {
        case JOINPKT_REQUEST :
            QueueEvent(2, from);
            break;
        }
        return;
    case JOINSTATE_JOINING :
        OnJoining(type, from, port);
        return;
    case JOINSTATE_RESTARTING :
        OnRestarting(from, type, port);
        return;
    }
}

// FUNCTION: 0x001bed80  (NONMATCHING: memset set-up order only (lea edi before mov ecx, 15 in the game); esc80 tried: memset(&m_8128), pointer local, inline/forceinline clear helpers (all same), a 15-store loop (worse); sv42_05 tried: memset first/later/after 811c, m_host before m_target, memset((char*)this+0x8128,0,60), &m_8128[0], 60 literal, do/for/pointer loops (17), chained -1/0 stores, float store order (all >= base); sv65_10 tried: int zero var as fill, void* local, (float)(int)port, m_8164 = m_host, state/time order swap, unsigned loop, permuter 873 variants (all >= base); suspect: scheduler tie-break, not source; best score 6)
void CPeerJoin::Restart(int host, unsigned short port)
{
    m_target = host;
    m_host = -1;
    memset(m_8128, 0, sizeof(m_8128));
    m_8164 = -1;
    m_811c = 0;
    m_8120 = 0;
    m_port = 0xffff;
    m_829 = false;
    m_restartValue = port;
    ClearPendingSends(this);
    m_state = JOINSTATE_RESTARTING;
    m_stateTime = 0.0f;
}

// FUNCTION: 0x001bedf0
// Appends an event to the queue; if the queue has leading empty slots it is first shifted
// down so the oldest entry is at the front.
void CPeerJoin::QueueEvent(int eventType, int eventArg)
{
    bool foundEvent = false;
    int firstUsed;
    for (firstUsed = 0; firstUsed < PEERJOIN_MAX_EVENTS; firstUsed++) {
        if (foundEvent)
            break;
        if (m_events[firstUsed] != 0)
            foundEvent = true;
    }
    if (!foundEvent) {
        m_events[0] = eventType;
        m_eventArgs[0] = eventArg;
        return;
    }
    firstUsed--;
    if (firstUsed != 0) {
        int count = 0;
        for (int i = 0; i < PEERJOIN_MAX_EVENTS - firstUsed; i++) {
            m_events[i] = m_events[i + firstUsed];
            m_eventArgs[i] = m_eventArgs[i + firstUsed];
            if (m_events[i] != 0)
                count = i + 1;
        }
        m_events[count] = eventType;
        m_eventArgs[count] = eventArg;
        for (int i = count + 1; i < PEERJOIN_MAX_EVENTS; i++) {
            m_events[i] = 0;
            m_eventArgs[i] = -1;
        }
    } else {
        for (int i = 0; i < PEERJOIN_MAX_EVENTS; i++) {
            if (m_events[i] == 0) {
                m_events[i] = eventType;
                m_eventArgs[i] = eventArg;
                return;
            }
        }
    }
}
