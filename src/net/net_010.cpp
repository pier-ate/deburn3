// Message-state reset for the online session and its players.
#include "net/netsession_min.h"

// FUNCTION: 0x000FBED0
void CNetPlayer::ResetMessages()
{
    for (int i = 0; i < m_numMsgSlots; i++) {
        m_inSlots[i].msg->Reset();
        if (m_outSlots[i].msg)
            m_outSlots[i].msg->Reset();
    }
}

// FUNCTION: 0x000fbf50 (NONMATCHING; i4s 42 unchanged, 793 climbed Reset forms: orders, AssignRef, wrappers. Store scheduling only. All instructions are the same; the
// original interleaves the stores of the first two and last resets differently (`or eax,-1`
// before the first store, `pop edi` before the last six). Array vs. explicit calls, pointer
// forms and the Reset store order were tried; sv33_08 also tried a for loop (not unrolled, 577),
// a 4x5 / 5x4 unrolled loop (516), m[i] through a local pointer and a walked pointer (worse);
// suspect: scheduler window position in the long store block; best score 42; w56c: a file-local
// ResetMsg helper with the Reset stores in other orders (flags/reliable first 61, dest/stamp/type first 130,
// the header's order 42): instances 2-9 already match, the three regimes (first two, middle, last ten) are
// the scheduler's, not the source order)
void CNetSession::ResetMessages()
{
    m_active = false;
    m_transport->Vfn13();
    for (int i = 0; i < m_numPlayers; i++) {
        if (m_players[i])
            m_players[i]->ResetMessages();
    }
    m_sessionMsgs[0].Reset();
    m_sessionMsgs[1].Reset();
    m_sessionMsgs[2].Reset();
    m_sessionMsgs[3].Reset();
    m_sessionMsgs[4].Reset();
    m_sessionMsgs[5].Reset();
    m_sessionMsgs[6].Reset();
    m_sessionMsgs[7].Reset();
    m_sessionMsgs[8].Reset();
    m_sessionMsgs[9].Reset();
    m_sessionMsgs[10].Reset();
    m_sessionMsgs[11].Reset();
    m_sessionMsgs[12].Reset();
    m_sessionMsgs[13].Reset();
    m_sessionMsgs[14].Reset();
    m_sessionMsgs[15].Reset();
    m_sessionMsgs[16].Reset();
    m_sessionMsgs[17].Reset();
    m_sessionMsgs[18].Reset();
    m_sessionMsgs[19].Reset();
}
