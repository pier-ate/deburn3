// Part of the talk control over the headsets (CNetworkHeadset, networkheadset.cpp).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include <string.h>
#include "cg1/networkheadset.h"
#include "net/netsession.h"
#include "core/conv.h"

// The voice message that is sent to the player, and the one that comes from him (against their names); 0 if not registered.
static inline CNetMsgHeader *FirstLiveOut(const CNetPlayer *player)
{
    for (int i = 0; i < player->m_numMsgSlots; i++)
        if (player->m_sendSlots[i].type == NETMSGTYPE_VOICE)
            return player->m_sendSlots[i].msg;
    return 0;
}

static inline CNetMsgHeader *FirstLiveIn(const CNetPlayer *player)
{
    for (int i = 0; i < player->m_numMsgSlots; i++)
        if (player->m_receiveSlots[i].type == NETMSGTYPE_VOICE)
            return player->m_receiveSlots[i].msg;
    return 0;
}

// FUNCTION: 0x001be9b0
void __stdcall ClearPendingVoiceMessages(CNetworkHeadset *headset)
{
    if (!headset->m_clearPending)
        return;
    for (int i = 0; i < headset->m_session->m_numPlayers; i++) {
        CNetPlayer *player = headset->m_session->m_players[i];
        if (player) {
            CNetMsgHeader *toPlayer = FirstLiveOut(player);
            CNetMsgHeader *fromPlayer = FirstLiveIn(player);
            toPlayer->flags &= ~NETMSG_PENDING;
            fromPlayer->flags &= ~NETMSG_PENDING;
        }
    }
}
