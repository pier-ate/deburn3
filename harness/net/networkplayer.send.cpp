// Stand-ins for 0x1020A0 (CNetPlayer::SendCarPose): the real bodies of the two online/netpeers leaves
// it calls (FindFreeSlot 0x1B7E40 this=ECX; UpdateSendMessageLength this=ESI/state=EDI/value on the stack) and
// the slot-car table.
#define OWN_g_firstPlayerCar            // (b6x) config/inobject_keep.txt
#include "core/conv.h"
#include "net/netsession.h"
#include "audio/sound3d.h"


int CNetSession::FindFreeSlot()
{
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] == 0)
            return i;
    return -1;
}

void CNetPlayer::UpdateSendMessageLength(int state, int value)
{
    for (int i = 0; i < m_numMsgSlots; i++) {
        if (m_sendSlots[i].type == state) {
            m_sendSlots[i].size = value;
            return;
        }
    }
}
