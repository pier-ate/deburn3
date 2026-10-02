// Network clock sync and the per-player message pairs, config/tu_split.csv tu 533
// (0x1B8960-0x1B8DE0). See include/cg1/netclock.h.
#include <stddef.h>
#include "cg1/netclock.h"

// FUNCTION: 0x001b8960  (NONMATCHING: register allocation; the game keeps the clock pointer in EDI and the sample count in BL)
// Folds a pending reply into the round-trip and offset averages (moving the local clock to the
// remote one plus half the round trip), and sends a new request every six clock ticks.
void CNetClockSync::Update(float *clock, unsigned short now)
{
    float sum = 0.0f;
    SNetTimeMsg *reply = (m_reply.m_hdr.flags & NETMSG_PENDING) ? &m_reply : NULL;
    if (reply) {
        m_roundTrip[m_roundTripIndex] = *clock - reply->m_time;
        m_roundTripIndex = (m_roundTripIndex + 1) % 4;
        if (m_numRoundTrips < 4)
            m_numRoundTrips++;
        unsigned char count = m_numRoundTrips;
        m_replies++;
        if (count) {
            float *sample = m_roundTrip;
            unsigned int n = count;
            do {
                sum += *sample++;
            } while (--n);
        }
        float half = sum / count * 0.5f;
        m_offset[m_offsetIndex] = *clock - (reply->m_remoteTime + half);
        m_offsetIndex = (m_offsetIndex + 1) % 4;
        if (m_numOffsets < 4)
            m_numOffsets++;
        *clock = reply->m_remoteTime + half;
        reply->m_hdr.flags &= ~NETMSG_PENDING;
    }
    if (m_lastStamp != 0xFFFF) {
        unsigned short elapsed;
        if (now < 0x5555 && m_lastStamp > 0xAAAA)
            elapsed = now - m_lastStamp - 1;
        else
            elapsed = now - m_lastStamp;
        if (elapsed < 6)
            return;
    }
    m_lastStamp = now;
    if (!(m_request.m_hdr.flags & NETMSG_PENDING)) {
        m_request.m_time = *clock;
        m_request.m_remoteTime = 0.0f;
        if (m_request.m_hdr.flags & NETMSG_STALE)
            m_request.m_hdr.flags &= ~NETMSG_STALE;
        m_request.m_hdr.type = 1;
        m_request.m_hdr.stamp = now;
        m_request.m_hdr.flags |= NETMSG_PENDING;
    }
}

// FUNCTION: 0x001b8ab0
void CNetMsgPairTable::Init(SNetMsgPair *pairs, CNetSession *session, int count)
{
    m_pairs = pairs;
    m_session = session;
    for (int i = 0; i < count; i++)
        m_pairs[i].Init(session);
}

// FUNCTION: 0x001b8ce0  (NONMATCHING: the game walks the player array by byte offset in EBP and keeps the pair offset on the stack)
// Registers a pair with every player that doesn't have message slot 1 yet.
void CNetMsgPairTable::RegisterAll()
{
    int offset = 0;
    for (int i = 0; i < m_session->m_numPlayers; i++) {
        CNetPlayer *player = m_session->m_players[i];
        if (player) {
            SNetMsgPair *pair = (SNetMsgPair *)((char *)m_pairs + offset);
            for (int j = 0; j < player->m_numMsgSlots; j++) {
                if (player->m_inSlots[j].state == 1)
                    goto registered;
            }
            NetPlayerAddSlot(player, 1, &pair->m_out.m_hdr, &pair->m_in.m_hdr, sizeof(SNetTimeMsg), 0, 0, 0);
        registered:
            offset += sizeof(SNetMsgPair);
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
                if (player->m_inSlots[j].state == 1) {
                    NetPlayerRemoveSlot(player, 1);
                    break;
                }
            }
        }
    }
}
