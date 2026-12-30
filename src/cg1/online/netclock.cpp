// Network clock sync and the per-player message pairs. See include/cg1/netclock.h.
#include <stddef.h>
#include "cg1/netclock.h"

// FUNCTION: 0x001b8960
// Takes a pending reply: moves the local clock to the remote one plus half the average of the last four round trips
// (the last four offsets are kept too). Then sends a new request every six clock ticks.
void CNetClockSync::Update(float *localClock, unsigned short nowTick)
{
    float roundTripSum = 0.0f;
    SNetTimeMsg *reply;
    if (m_reply.m_hdr.flags & NETMSG_PENDING) {
        reply = &m_reply;
    } else {
        reply = NULL;
    }
    if (reply) {
        m_roundTrip[m_roundTripIndex] = *localClock - reply->m_time;
        m_roundTripIndex = (m_roundTripIndex + 1) % 4;
        if (m_numRoundTrips < 4) {
            m_numRoundTrips++;
        }
        m_replies++;
        for (unsigned char i = 0; i < m_numRoundTrips; i++) {
            float sample = m_roundTrip[i];
            roundTripSum += sample;
        }
        float halfRoundTrip = (roundTripSum / m_numRoundTrips) * 0.5f;
        m_offset[m_offsetIndex] = *localClock - (reply->m_remoteTime + halfRoundTrip);
        m_offsetIndex = (m_offsetIndex + 1) % 4;
        if (m_numOffsets < 4) {
            m_numOffsets++;
        }
        *localClock = reply->m_remoteTime + halfRoundTrip;
        reply->m_hdr.flags &= ~NETMSG_PENDING;
    }
    if (0xFFFF != m_lastStamp) {
        unsigned short elapsed;
        if ((nowTick >= 0x5555) || (0xAAAA >= m_lastStamp)) {
            elapsed = nowTick - m_lastStamp;
        } else {                        // the 16-bit clock has started again at 0; it leaves out 0xFFFF
            elapsed = nowTick - m_lastStamp - 1;
        }
        if (elapsed < 6) {
            return;
        }
    }
    m_lastStamp = nowTick;
    if (m_request.m_hdr.flags & NETMSG_PENDING) {
        return;
    }
    m_request.m_time = *localClock;
    m_request.m_remoteTime = 0.0f;
    if (m_request.m_hdr.flags & NETMSG_STALE) {
        m_request.m_hdr.flags &= ~NETMSG_STALE;
    }
    m_request.m_hdr.type = NETMSGTYPE_CLOCK;
    m_request.m_hdr.stamp = nowTick;
    m_request.m_hdr.flags |= NETMSG_PENDING;
}

// FUNCTION: 0x001b8ab0
// Binds the table to its message pairs and owning session, then initialises each pair.
void CNetMsgPairTable::Init(SNetMsgPair *pairs, CNetSession *session, int count)
{
    m_pairs = pairs;
    m_session = session;
    for (int index = 0; index < count; index++)
        m_pairs[index].Init(session);
}

// FUNCTION: 0x001b8ce0
// Registers a pair with every player that doesn't have message type 1 (the clock message) yet.
void CNetMsgPairTable::RegisterAll()
{
    int k = 0;
    for (int i = 0; i < m_session->m_numPlayers; i++) {
        CNetPlayer *player = m_session->m_players[i];
        if (player) {
            SNetMsgPair *pair = &m_pairs[k];
            for (int j = 0; j < player->m_numMsgSlots; j++) {
                if (player->m_sendSlots[j].type == NETMSGTYPE_CLOCK)
                    goto registered;            // out of the inner loop; the pair counts as used all the same
            }
            RegisterMessageType(player, NETMSGTYPE_CLOCK, &pair->m_out.m_hdr, &pair->m_in.m_hdr, sizeof(SNetTimeMsg), 0, 0, 0);
        registered:
            k++;
        }
    }
}

// FUNCTION: 0x001b8d70
void CNetMsgPairTable::UnregisterAll()
{
    for (int i = 0; i < m_session->m_numPlayers; i++) {
        CNetPlayer *player = m_session->m_players[i];
        if (player) {
            for (int j = 0; j < player->m_numMsgSlots; j++) {
                if (player->m_sendSlots[j].type == NETMSGTYPE_CLOCK) {
                    UnRegisterMessageType(player, NETMSGTYPE_CLOCK);
                    break;
                }
            }
        }
    }
}
