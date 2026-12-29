// Clearing the messages of the online session and of its players.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "net/netsession_min.h"
#include "core/conv.h"

// FUNCTION: 0x000fbf50
// Puts all messages of the players and the session into the state "nothing sent, nothing received", empties the send buffer and
// stops the exchange until LobbyPlayerCallback (netsession.cpp) sets m_active again.
// ONLY-MATCHING: messages 0 and 1 written out, a block border in message 0, and two loops (2..9 and 10..19) for the rest.
void CNetSession::ResetMessages()
{
    m_active = false;
    m_transport->ClearSendBuffer();
    for (int i = 0; i < m_numPlayers; i++) {
        if (m_players[i])
            m_players[i]->ResetMessages();
    }
    CNetMsgHeader &m0 = m_sessionMsgs[0];
    CNetMsgHeader &m1 = m_sessionMsgs[1];
    m0.flags = 0;
    m0.senderId = -1;
    BLOCK_BORDER(firstMessage)
    m0.receiverId = -1;
    m0.type = -1;
    m0.reliable = 0;
    m1.flags = 0;
    m1.senderId = -1;
    m1.receiverId = -1;
    m1.type = -1;
    m1.reliable = 0;
    m0.dest = 0xFF;
    m1.dest = 0xFF;
    m0.stamp = 0xFFFF;
    m1.stamp = 0xFFFF;
    // The rest in two loops that VC unrolls. The first ten are the receipts for accepted messages, the others for refused ones.
    for (int b = 2; b < 10; b++)
        m_sessionMsgs[b].Reset();
    for (int c = 10; c < NET_SESSION_MSGS; c++)
        m_sessionMsgs[c].Reset();
}
