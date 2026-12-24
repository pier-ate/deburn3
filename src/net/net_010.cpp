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

// FUNCTION: 0x000fbf50 (NONMATCHING m3c 15 unchanged, 34 forms on m2c's: dead stores, equal arms, one-pass loops, the stores in the loop's exit 2-42. m2c 15 unchanged: the first two messages written out, all ten flags/seq/ack/type/reliable
// stores volatile 6 (`or eax,-1` after the first flags store), with seq before flags 2 (those two stores crossed); not kept. i7s 42 -> 15: the messages are reset in unrolled loops of 2, 8 and 10. Left: the game has
// `or eax,-1` in front of the first block's stores, ours after the four zero bytes (560 store orders of the first loop,
// loop shapes, memset / __int64 forms: 12 at best with a contrived order; k4s, not kept: messages 0 and 1 written out
// with volatile flags / seq / ack / type / reliable stores 6, fewer of them 11-15, a volatile store in the loop 142). i4s 42 unchanged, 793 climbed Reset forms: orders, AssignRef, wrappers. Store scheduling only. All instructions are the same; the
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
    // Three groups, each a loop that VC unrolls: the store order changes at message 2 and at message 11.
    for (int a = 0; a < 2; a++)
        m_sessionMsgs[a].Reset();
    for (int b = 2; b < 10; b++)
        m_sessionMsgs[b].Reset();
    for (int c = 10; c < NET_SESSION_MSGS; c++)
        m_sessionMsgs[c].Reset();
}
