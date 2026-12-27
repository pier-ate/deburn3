// Buddy presence queries and the online game join handshake.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include <string.h>
#include "cg1/peerjoin.h"
#include "core/conv.h"
void __stdcall ClearPendingSends(CPeerJoin *join);

// FUNCTION: 0x001bea60
// Hands a packet of the handshake to its CPeerJoin.
// ONLY-MATCHING: type, value (as an int) and port must be read volatile, in this order, before the flag is stored.
void __cdecl JoinPacketCallback(SJoinPacket *packet, int unused, CPeerJoin *join)
{
    if (!(packet->m_flags & 1))
        return;
    // matching: the three fields are loaded before the flag byte is stored; plain reads move past the store
    int type = *(MATCH_VOLATILE int *)&packet->m_type;
    int value = *(MATCH_VOLATILE unsigned short *)&packet->m_value;
    unsigned short port = *(MATCH_VOLATILE unsigned short *)&packet->m_port;
    packet->m_flags &= ~1;
    join->OnPacket(packet->m_from, port, value, type);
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
// The order of the parameters must stay (caller: 0x1BEA60); value (packet +0xC) is not used.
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

// FUNCTION: 0x001bed80
// Starts the handshake again. The 60 bytes must be cleared by a loop over bytes.
void CPeerJoin::Restart(int host, unsigned short port)
{
    m_target = host;
    m_host = -1;
    for (int i = 0; i < (int)sizeof(m_8128); i++)
        ((char *)m_8128)[i] = 0;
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
