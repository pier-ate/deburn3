// Network clock sync and the per-player message pairs, config/tu_split.csv tu 533
// (0x1B8960-0x1B8DE0). See include/cg1/netclock.h.
#include <stddef.h>
#include "cg1/netclock.h"

// FUNCTION: 0x001b8960
// (formerly not matching: : the stack param `now` is read as a dword by the game (`mov ebp,[esp+8]`) but as a word here (`movzx ebp, word`), and clock sits in EBX not EDI; count is not held in BL across the loop; tried: for-loop with jbe guard (80->78), do-while under `if (count)` (77), int/unsigned-int count (77/121), n declared before sample (110), clock/now copy locals (86/63; both copies 52, kept), `unsigned int now` in the header (79, wrong mangled name PAG, reverted), count moved to function top (52), clock copy in the block (52), count after m_replies++ (86); suspect: the game's `now` type is wider than unsigned short (int-typed param), needs a header-level check; best score 52)
// Folds a pending reply into the round-trip and offset averages (moving the local clock to the
// remote one plus half the round trip), and sends a new request every six clock ticks.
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
        } else {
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
    m_request.m_hdr.type = 1;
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
// Registers a pair with every player that doesn't have message slot 1 yet.
void CNetMsgPairTable::RegisterAll()
{
    int k = 0;
    for (int i = 0; i < m_session->m_numPlayers; i++) {
        CNetPlayer *player = m_session->m_players[i];
        if (player) {
            SNetMsgPair *pair = &m_pairs[k];
            for (int j = 0; j < player->m_numMsgSlots; j++) {
                if (player->m_inSlots[j].state == 1)
                    goto registered;
            }
            NetPlayerAddSlot(player, 1, &pair->m_out.m_hdr, &pair->m_in.m_hdr, sizeof(SNetTimeMsg), 0, 0, 0);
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
                if (player->m_inSlots[j].state == 1) {
                    NetPlayerRemoveSlot(player, 1);
                    break;
                }
            }
        }
    }
}
