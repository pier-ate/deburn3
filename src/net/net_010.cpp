// Message-state reset for the online session and its players.
#include "net/netsession_min.h"
#include "core/conv.h"

// FUNCTION: 0x000FBED0
void CNetPlayer::ResetMessages()
{
    for (int i = 0; i < m_numMsgSlots; i++) {
        m_inSlots[i].msg->Reset();
        if (m_outSlots[i].msg)
            m_outSlots[i].msg->Reset();
    }
}

// FUNCTION: 0x000fbf50
// m7c 15 -> 0: messages 0 and 1 written out with a block border after message 0's first two stores. i7s 42 -> 15: the others
// are reset in two loops that VC unrolls (2..9 and 10..19). Without the border no form of about 1,500 did better than 2
// (all ten stores volatile): the constant stores of one long run are sorted by the scheduler, zeros first.
void CNetSession::ResetMessages()
{
    m_active = false;
    m_transport->Vfn13();
    for (int i = 0; i < m_numPlayers; i++) {
        if (m_players[i])
            m_players[i]->ResetMessages();
    }
    // The first two messages are written out: the game writes both `dest` and both `stamp` fields after everything else.
    // m7c: the block border keeps the zero bytes of message 1 from moving in front of message 0's -1 stores (15 without it).
    CNetMsgHeader &m0 = m_sessionMsgs[0];
    CNetMsgHeader &m1 = m_sessionMsgs[1];
    m0.flags = 0;
    m0.seq = -1;
    BLOCK_BORDER(firstMessage)
    m0.ack = -1;
    m0.type = -1;
    m0.reliable = 0;
    m1.flags = 0;
    m1.seq = -1;
    m1.ack = -1;
    m1.type = -1;
    m1.reliable = 0;
    m0.dest = 0xFF;
    m1.dest = 0xFF;
    m0.stamp = 0xFFFF;
    m1.stamp = 0xFFFF;
    // The rest in two loops that VC unrolls: the store order changes at message 11.
    for (int b = 2; b < 10; b++)
        m_sessionMsgs[b].Reset();
    for (int c = 10; c < NET_SESSION_MSGS; c++)
        m_sessionMsgs[c].Reset();
}
