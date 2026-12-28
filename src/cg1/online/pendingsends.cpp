// Part of the talk control over the headsets (CNetworkHeadset, peerjoin.cpp).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include <string.h>
#include "cg1/peerjoin.h"
#include "net/netsession_min.h"
#include "core/conv.h"

// The voice message that is sent to the player, and the one that comes in; 0 if they are not registered.
static inline CNetMsgHeader *FirstLiveIn(const CNetPlayer *player)
{
    for (int i = 0; i < player->m_numMsgSlots; i++)
        if (player->m_sendSlots[i].type == 2)
            return player->m_sendSlots[i].msg;
    return 0;
}

static inline CNetMsgHeader *FirstLiveOut(const CNetPlayer *player)
{
    for (int i = 0; i < player->m_numMsgSlots; i++)
        if (player->m_receiveSlots[i].type == 2)
            return player->m_receiveSlots[i].msg;
    return 0;
}

// FUNCTION: 0x001be9b0
void __stdcall ClearPendingVoiceMessages(CNetworkHeadset *join)
{
    if (!join->m_clearPending)
        return;
    for (int i = 0; i < join->m_session->m_numPlayers; i++) {
        CNetPlayer *player = join->m_session->m_players[i];
        if (player) {
            CNetMsgHeader *in = FirstLiveIn(player);
            CNetMsgHeader *out = FirstLiveOut(player);
            in->flags &= ~NETMSG_PENDING;
            out->flags &= ~NETMSG_PENDING;
        }
    }
}
