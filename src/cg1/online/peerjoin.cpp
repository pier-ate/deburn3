// Who may talk over the headsets: one player at a time, after the others agreed (push to talk). A console asks with a request;
// when all others accept, it sends "talking" and the time it has.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include <string.h>
#include "cg1/peerjoin.h"
#include "core/conv.h"
void __stdcall ClearPendingSends(CPeerJoin *join);

// FUNCTION: 0x001bea60
// A talk control message (type 3) has come.
// ONLY-MATCHING: status, stamp (as an int) and value must be read volatile, in this order, before the flag is stored.
void __cdecl JoinPacketCallback(SJoinPacket *packet, int unused, CPeerJoin *join)
{
    if (!(packet->m_flags & 1))
        return;
    // matching: the three fields are loaded before the flag byte is stored; plain reads move past the store
    int status = *(MATCH_VOLATILE int *)&packet->m_type;
    int stamp = *(MATCH_VOLATILE unsigned short *)&packet->m_value;
    unsigned short value = *(MATCH_VOLATILE unsigned short *)&packet->m_port;
    packet->m_flags &= ~1;
    join->OnPacket(packet->m_from, value, stamp, status);
}

// FUNCTION: 0x001bea90
// Nobody talks.
void CPeerJoin::OnIdle(int status, int from, unsigned short value)
{
    switch (status) {
    case JOINPKT_RESTART:
        Restart(from, value);
        break;
    case JOINPKT_REQUEST:
        m_host = from;
        QueueEvent(JOINPKT_ACK, from);
        m_state = JOINSTATE_JOINING;
        m_stateTime = 0.0f;
        break;
    }
}

// FUNCTION: 0x001beae0
// We asked to talk: others that ask are refused, one refusal ends our request, and when every player of the session has
// accepted we talk.
void CPeerJoin::OnHosting(int status, int from, unsigned short value)
{
    int ackIdx;
    switch (status) {
    case JOINPKT_REQUEST :
        QueueEvent(JOINPKT_ACCEPT, from);
        return;
    case JOINPKT_ACCEPT :
        QueueEvent(JOINPKT_LEAVE, -1);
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
            QueueEvent(JOINPKT_RESTART, -1);
            m_state = JOINSTATE_STARTING;
            m_stateTime = 0.0f;
            return;
        }
    case JOINPKT_RESTART :
        Restart(from, value);
        return;
    }
}

// FUNCTION: 0x001bec20
// Another player asked to talk and we accepted.
void CPeerJoin::OnJoining(int status, int from, unsigned short value)
{
    switch (status) {
    case JOINPKT_REQUEST:
        QueueEvent(JOINPKT_ACCEPT, from);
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
        Restart(from, value);
        break;
    }
}

// FUNCTION: 0x001bec90
// Another player talks.
void CPeerJoin::OnRestarting(int from, int status, unsigned short value)
{
    switch (status) {
    case JOINPKT_REFUSE:
        if (m_target == from) {
            if (m_8164 != -1 && m_8120 != 0) {
                m_port = value;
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
        QueueEvent(JOINPKT_ACCEPT, from);
        break;
    }
}

// FUNCTION: 0x001bed00
// The order of the parameters must stay (caller: 0x1BEA60); stamp is not used.
void CPeerJoin::OnPacket(int from, unsigned short value, unsigned short stamp, int status)
{
    {
        const void *stampAddr = &stamp;
        (void) stampAddr;
    }
    if (0 > m_session->m_localPlayerId) {
        return;
    }
    switch (m_state) {
    case JOINSTATE_IDLE :
        OnIdle(status, from, value);
        return;
    case JOINSTATE_HOSTING :
        OnHosting(status, from, value);
        return;
    case JOINSTATE_STARTING :
        switch (status) {
        case JOINPKT_REQUEST :
            QueueEvent(JOINPKT_ACCEPT, from);
            break;
        }
        return;
    case JOINSTATE_JOINING :
        OnJoining(status, from, value);
        return;
    case JOINSTATE_RESTARTING :
        OnRestarting(from, status, value);
        return;
    }
}

// FUNCTION: 0x001bed80
// Another player begins to talk, for `talkTime`. The 60 bytes must be cleared by a loop over bytes.
void CPeerJoin::Restart(int playerId, unsigned short talkTime)
{
    m_target = playerId;
    m_host = -1;
    for (int i = 0; i < (int)sizeof(m_8128); i++)
        ((char *)m_8128)[i] = 0;
    m_8164 = -1;
    m_811c = 0;
    m_8120 = 0;
    m_port = 0xffff;
    m_829 = false;
    m_restartValue = talkTime;
    ClearPendingSends(this);
    m_state = JOINSTATE_RESTARTING;
    m_stateTime = 0.0f;
}

// FUNCTION: 0x001bedf0
// Queues a status for player `eventArg` (-1: probably for all). If the queue has leading empty slots it is first shifted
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
