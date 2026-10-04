// Online session helpers: player table and peer slot handling, config/tu_split.csv tu 532
// (0x1B6640-0x1B8960). Only the small functions are decompiled so far.
#include <string.h>
#include "net/netsession_min.h"
#include "cg1/netpeers.h"
#include "cg1/netclock.h"
#include "core/conv.h"

typedef void (*PFN_NetMsgHandler)(int isReliable, CNetMsgHeader *msg, int arg);
void NetSendHook(const void *buf);             // 0x1B7450 (not decompiled)
unsigned int IpFromString(const char *text);   // 0xFBDD0 (src/net/net_009.cpp)

// FUNCTION: 0x001b6a20
bool SPeerLink::Attach(SPeerOwner *owner, int arg, int unused)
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
    return Open(m_owner, m_arg);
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

// FUNCTION: 0x001b6b40
void PeerMsgSetFlag(bool set, const SPeerMsgAck *msg, SPeerTable *table)
{
    if (set) {
        int id = msg->id;
        SPeerSlot *slot = table->Find(id);          // a missing peer is dereferenced as is
        ((unsigned char *)slot)[0x59] = 1;
    } else {
        int id = msg->id;
        SPeerSlot *slot = table->Find(id);
        if (*(int *)((char *)slot + 0x20) == 7)
            *(int *)((char *)slot + 0x20) = 6;
    }
}

// FUNCTION: 0x001b6bc0
void SPeerTable::ResetAll()
{
    for (int i = 0; i < NET_PEER_SLOTS; i++)
        slots[i].Reset(-1);
}

// FUNCTION: 0x001b6d40 ?NetPeerStampStale@@YG_NHPAUCNetSession@@H@Z (NONMATCHING 1 insn: last path emits sub ax,cx for sub eax,ecx; tried: ushort/int/unsigned/masked diff)
bool __stdcall NetPeerStampStale(int index, CNetSession *session, int id)
{
    char *entry = (char *)session + index * 0x14;
    unsigned char busy = entry[0xb0];
    if (busy)
        return false;
    int owner = ((int *)session)[index * 5 + 0x28];
    if (owner != id)
        return false;
    if (*(int *)(entry + 0xa8) == -1)
        return true;
    unsigned short last = *(unsigned short *)(entry + 0xa8);
    unsigned short now = *(unsigned short *)((char *)session + 0x88);
    if (now < 0x5555 && last > 0xaaaa) {
        unsigned short d = (unsigned short)(now - last - 1);
        if (d > 10)
            return true;
        return false;
    }
    int d = now - last;
    if ((unsigned short)d > 10)
        return true;
    return false;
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

// FUNCTION: 0x001b79c0
void CNetSession::Func_1B79C0()
{
    int *w = (int *)this;
    for (int i = 0; i < 8; i++) {
        w[2 + i] = 0;
        w[11 + i] = 0;
        w[20 + i] = 0;
    }
    w[0x1d] = 0;
    m_numPlayers = 0;
    w[0x13] = 0;
    w[0x1c] = 0;
    m_transport = 0;
    m_localPlayerId = -1;
    w[0x21] = 0;
    w[0x25] = 0;
    m_state0 = 0x19;
}

// FUNCTION: 0x001b7a40
bool CNetSession::Func_1B7A40(int a, int b, float time, CXNetLink *link)
{
    CONV_STACK(b);
    CONV_STACK(time);
    switch (m_state0) {
    case 1:
    case 0x18:
        m_transport = link;
        *((unsigned char *)this + 0x8c) = 0xff;
        *(int *)((char *)this + 0x94) = b;
        *(int *)((char *)this + 0x90) = a;
        ResetMessages();
        ((CXNetLink *)m_transport)->m_sendHook = NetSendHook;
        m_state0 = 2;
        // fall through
    case 2:
        if (!((SPeerLink *)((char *)this + 0x4e0))->Attach((SPeerOwner *)link, (int)this, *(int *)&time))
            return false;
        m_state0 = 0x17;
    }
    pad5[0] = true;
    return true;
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

// FUNCTION: 0x001b88f0
void SNetMsgPair::Func_1B88F0()
{
    CNetSession *s = m_session;
    if (s->m_hostPlayerId == s->m_localPlayerId)
        return;
    for (int i = 0; i < s->m_numPlayers; i++) {
        if (s->m_players[i] && s->m_players[i]->id == s->m_hostPlayerId) {
            CNetPlayer *p = s->m_players[i];
            if (!p)
                return;
            for (int j = 0; j < p->m_numMsgSlots; j++) {
                if (p->m_inSlots[j].state == 1) {
                    NetPlayerRemoveSlot(p, 1);
                    return;
                }
            }
            return;
        }
    }
}

