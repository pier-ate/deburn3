// Online session helpers: player table and peer slot handling, config/tu_split.csv tu 532
// (0x1B6640-0x1B8960). Only the small functions are decompiled so far.
#include <string.h>
#include "net/netsession_min.h"
#include "cg1/netpeers.h"
#include "core/conv.h"

typedef void (*PFN_NetMsgHandler)(int isReliable, CNetMsgHeader *msg, int arg);
unsigned int IpFromString(const char *text);   // 0xFBDD0 (src/net/net_009.cpp)

// FUNCTION: 0x001b6a20
void SPeerLink::Attach(SPeerOwner *owner, int arg, int unused)
{
    CONV_STACK(unused);
    if (m_owner == 0) {
        m_owner = owner;
        m_arg = arg;
        strncpy(m_addrText, owner->address, 16);
        m_ip = IpFromString(m_addrText);
        table.ResetAll();
    }
    m_AC2 = 0;
    Open(m_owner, m_arg);
}

// FUNCTION: 0x001b6a90
bool SPeerLink::Close()
{
    if (m_owner)
        m_owner->Detach();
    m_owner = 0;
    m_arg = 0;
    m_580 = -1.0f;
    m_58C = 0;
    for (int i = 0; i < NET_PEER_SLOTS; i++)
        table.slots[i].Reset(-1);
    m_584 = 0;
    m_588 = 2;
    return true;
}

// FUNCTION: 0x001b6cd0
bool SPeerLink::Open(SPeerOwner *owner, int arg)
{
    if (m_owner == 0) {
        m_owner = owner;
        m_584 = 8;
        m_574 = 0;
        m_arg = arg;
        strncpy(m_addrText, owner->address, 16);
        m_ip = IpFromString(m_addrText);
        table.ResetAll();
        m_AA4 = 0;
    }
    return true;
}

// FUNCTION: 0x001b6b00
void OnPeerMsg(const SPeerMsg *msg, int unused, SPeerTable *table)
{
    int id = msg->id;
    table->Find(id)->m_58 = 1;          // a missing peer is dereferenced as is
}

// FUNCTION: 0x001b6bc0
void SPeerTable::ResetAll()
{
    for (int i = 0; i < NET_PEER_SLOTS; i++)
        slots[i].Reset(-1);
}

// FUNCTION: 0x001b6db0
void CNetPlayer::Reset(int owner)
{
    pad4 = 0;
    id = -1;
    ((int *)this)[3] = owner;
    strncpy((char *)this + 0x14, "0.0.0.0", 16);
    ((int *)this)[9] = -1;
    ((int *)this)[10] = -1;
    int *p = (int *)&m_inSlots[0].msg;
    for (int i = 0; i < 24; i++) {
        p[-2] = -1;
        p[-1] = -1;
        p[0] = 0;
        p[0x8e] = -1;
        p[0x8f] = -1;
        p[0x90] = 0;
        p += 6;
    }
    m_numMsgSlots = 0;
}

// FUNCTION: 0x001b73f0
void CNetPlayer::Func_1B73F0(int state, int value)
{
    for (int i = 0; i < m_numMsgSlots; i++) {
        if (m_inSlots[i].state == state) {
            m_inSlots[i].m_04 = value;
            return;
        }
    }
}

// FUNCTION: 0x001b7420
void SetPeerValue(SPeerTable *table, int id, int value)
{
    table->Find(id)->m_18 = value;      // a missing peer is dereferenced as is
}

// FUNCTION: 0x001b7e40
int CNetSession::FindFreeSlot()
{
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] == 0)
            return i;
    return -1;
}

// FUNCTION: 0x001b7e70
CNetPlayer *CNetSession::FindPlayer(int id)
{
    if (id == m_localPlayerId)
        return 0;
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] && m_players[i]->id == id)
            return m_players[i];
    return 0;
}

// FUNCTION: 0x001b7eb0
void CNetSession::Func_1B7EB0()
{
    CONV_STACK_THIS();
    if (m_active) {
        for (int i = 0; i < m_numPlayers; i++)
            if (m_players[i])
                m_players[i]->Func_1B6E10();
    }
}

// FUNCTION: 0x001b8650
int CNetSession::FindPlayerSlot(int id)
{
    if (id == m_localPlayerId) {
        for (int i = 0; i < m_numPlayers; i++)
            if (m_players[i] == 0)
                return i;
        return -1;
    }
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] && m_players[i]->id == id)
            return i;
    return -1;
}

// FUNCTION: 0x001b7100
void DispatchMsgSlot(CNetMsgHeader *msg, CNetPlayer *player)
{
    for (int i = 0; i < player->m_numMsgSlots; i++) {
        if (msg->type == player->m_outSlots[i].state) {
            PFN_NetMsgHandler handler = (PFN_NetMsgHandler)player->m_outSlots[i].pad[1];
            if (handler) {
                if (msg->reliable & 2)
                    handler(1, msg, player->m_outSlots[i].pad[2]);
                else
                    handler(0, msg, player->m_outSlots[i].pad[2]);
            }
            return;
        }
    }
}

// FUNCTION: 0x001b7380
void CNetPlayer::Func_1B7380()
{
    int i = 0;
    if (0 < m_numMsgSlots) {
        int *p = (int *)&m_inSlots[0].msg;      // the loop walks from the first in-slot's msg field
        do {
            CNetMsgHeader *m = (CNetMsgHeader *)p[0x90];
            if (m)
                m->Reset();
            p[-2] = -1;
            p[-1] = -1;
            p[0] = 0;
            p[0x8e] = -1;
            p[0x8f] = -1;
            p[0x90] = 0;
            i++;
            p += 6;
        } while (i < m_numMsgSlots);
    }
    m_numMsgSlots = 0;
}
