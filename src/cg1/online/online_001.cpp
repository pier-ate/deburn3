// Online session helpers: player table and peer slot handling, config/tu_split.csv tu 532
// (0x1B6640-0x1B8960). Only the small functions are decompiled so far.
#include <string.h>
#include <stdio.h>
#include "net/netsession_min.h"
#include "cg1/netpeers.h"
#include "cg1/netclock.h"
#include "core/conv.h"
#include "cg1/xnetlink.h"
#include "cg1/lobbyclient.h"

typedef void (*PFN_NetMsgHandler)(int isReliable, CNetMsgHeader *msg, int arg);
void NetSendHook(const void *buf);             // 0x1B7450 (not decompiled)
unsigned int IpFromString(const char *text);   // 0xFBDD0 (src/net/net_009.cpp)
void IpToString(char *text, unsigned int ip);  // 0xFBE20 (src/net/net_009.cpp)
void DispatchMsgSlot(CNetPlayer *player, CNetMsgHeader *msg);   // 0x1B7100

// FUNCTION: 0x001b7450
// Send hook of the link (the packet's first byte is a flag byte; the hook clears its low bit).
void NetSendHook(const void *buf)
{
    if (buf)
        *(unsigned char *)buf &= 0xFE;
}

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

// A peer slot's three 16-byte endpoint records (at SPeerSlot +0x60/+0x70/+0x80), all "unset".
struct SPeerEndpoint
{
    unsigned char a, b, c;
    signed char   d;
    int           e, f;
    unsigned short g;
    char          pad[2];
};

struct SPeerSlotX { char pad[0x60]; SPeerEndpoint ep[3]; };   // a slot's endpoint records

static __forceinline void InitEndpoint(SPeerEndpoint *ep)
{
    ep->a = 0;
    ep->e = -1;
    ep->f = -1;
    ep->b = 0xFF;
    ep->g = 0xFFFF;
    ep->d = -1;
    ep->c = 0;
}

// FUNCTION: 0x001b6900
// Resets a peer link to its initial state: no owner, all ids/handles -1, and every peer slot's
// endpoints and state cleared.
void SPeerLink::Init()
{
    // Raw dword view of the link for fields not yet described in the struct.
    int *words = (int *)this;
    m_owner = 0;
    m_arg = 0;
    // The 0x480 block is written through its own pointer: that keeps the game's store order around it.
    int *header = (int *)((char *)this + 0x480);
    header[0] = 4;
    header[1] = -1;
    header[2] = -1;
    header[3] = -1;
    header[4] = -1;
    m_574 = 0;
    words[0x578 / 4] = 0;
    m_58C = 0;
    words[0x53C / 4] = -1;
    words[0x540 / 4] = -1;
    words[0x554 / 4] = -1;
    words[0x558 / 4] = -1;
    words[0x56C / 4] = -1;
    words[0x570 / 4] = -1;
    words[0x57C / 4] = -1;
    m_580 = -1.0f;
    for (int slot = 0; slot < NET_PEER_SLOTS; slot++) {
        SPeerSlotX *peerSlot = (SPeerSlotX *)&table.slots[slot];
        InitEndpoint(&peerSlot->ep[0]);
        InitEndpoint(&peerSlot->ep[1]);
        InitEndpoint(&peerSlot->ep[2]);
    }
    for (int slot = 0; slot < NET_PEER_SLOTS; slot++)
        table.slots[slot].Reset(-1);
    m_584 = 0;
    m_588 = 2;
    words[0xAC8 / 4] = 0;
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

// FUNCTION: 0x001b6d40 ?NetPeerStampStale@@YG_NHPAUCNetSession@@H@Z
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
    unsigned short d;
    if (now < 0x5555 && last > 0xaaaa)
        d = now - last - 1;
    else
        d = now - last;
    if (d > 10)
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

// Session record layout used by the reset below (a view over CNetSession, offsets from 0x1B7460).
struct SSessionEntry                    // 0x14 bytes, 32 at +0xA0
{
    int  a, b, c;
    int  offset;                        // index * stride + base
    char flag;
    char pad[3];
};
struct SSessionRaw
{
    int            m_state0;            // +0x00
    bool           m_active;            // +0x04
    char           pad5[3];
    int            m_players[8];        // +0x08
    int            m_numPlayers;        // +0x28
    int            m_ids[8];            // +0x2C
    int            m_numIds;            // +0x4C
    int            m_50[8];             // +0x50
    int            m_70;                // +0x70
    int            m_count;             // +0x74
    int            pad78;
    int            m_7C;                // +0x7C
    int            pad80;
    int            m_stride;            // +0x84
    char           pad88[0x94 - 0x88];
    int            m_94;                // +0x94
    int            m_base;              // +0x98
    int            m_total;             // +0x9C
    SSessionEntry  m_entries[32];       // +0xA0
    int            m_320;               // +0x320
    int            m_324[30];           // +0x324
    int            m_39C;               // +0x39C
    CNetMsgHeader  m_msgs[20];          // +0x3A0
};
typedef char CheckSize_SSessionRaw[sizeof(SSessionRaw) == 0x4E0 ? 1 : -1];

// FUNCTION: 0x001b7460 (the entry offset is computed into a local before the a/b/c stores; the first three
// message slots are cleared field by field, their dest/stamp after the other fields, as the game stores them)
void CNetSession::Func_1B7460(const int *ids, int base, int total, int stride, int count)
{
    CONV_STACK(base);
    CONV_STACK(total);
    CONV_STACK(stride);
    SSessionRaw *s = (SSessionRaw *) this;
    int i = 0;
    while (i < count) {
        s->m_ids[i] = ids[i];
        s->m_players[i] = 0;
        s->m_50[i] = 0;
        i++;
    }
    for (; i < 8; i++) {
        s->m_ids[i] = 0;
        s->m_players[i] = 0;
        s->m_50[i] = 0;
    }
    s->m_stride = stride;
    s->m_numIds = s->m_count = count;
    s->m_base = base;
    s->m_numPlayers = 0;
    s->m_total = total;
    s->m_70 = 0;
    s->m_7C = 0;
    s->m_94 = 0;
    s->m_320 = 0;
    for (int j = 0; j < 32; j++) {
        SSessionEntry *e = &s->m_entries[j];
        int off = j * s->m_stride + s->m_base;
        e->a = -1;
        e->b = 0;
        e->c = -1;
        e->offset = off;
        e->flag = 1;
    }
    s->m_msgs[0].flags = 0;
    s->m_msgs[0].seq = -1;
    s->m_msgs[0].ack = -1;
    s->m_msgs[0].type = -1;
    s->m_msgs[0].reliable = 0;
    s->m_msgs[1].flags = 0;
    s->m_msgs[1].seq = -1;
    s->m_msgs[1].ack = -1;
    s->m_msgs[1].type = -1;
    s->m_msgs[1].reliable = 0;
    s->m_msgs[2].flags = 0;
    s->m_msgs[2].seq = -1;
    s->m_msgs[2].ack = -1;
    s->m_msgs[2].type = -1;
    s->m_msgs[2].reliable = 0;
    s->m_msgs[0].dest = 0xFF;
    s->m_msgs[1].dest = 0xFF;
    s->m_msgs[2].dest = 0xFF;
    s->m_msgs[0].stamp = 0xFFFF;
    s->m_msgs[1].stamp = 0xFFFF;
    s->m_msgs[2].stamp = 0xFFFF;
    s->m_msgs[3].Reset();
    s->m_msgs[4].Reset();
    s->m_msgs[5].Reset();
    s->m_msgs[6].Reset();
    s->m_msgs[7].Reset();
    s->m_msgs[8].Reset();
    s->m_msgs[9].Reset();
    s->m_msgs[10].Reset();
    s->m_msgs[11].Reset();
    s->m_msgs[12].Reset();
    s->m_msgs[13].Reset();
    s->m_msgs[14].Reset();
    s->m_msgs[15].Reset();
    s->m_msgs[16].Reset();
    s->m_msgs[17].Reset();
    s->m_msgs[18].Reset();
    s->m_msgs[19].Reset();
    for (int k = 0; k < 30; k++) {
        s->m_324[k] = -1;
    }
    s->m_39C = 0;
    ((SPeerLink *)((char *) this + 0x4e0))->Init();
    s->m_state0 = 1;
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

// FUNCTION: 0x001b7a40 ?Func_1B7A40@CNetSession@@QAE_NPAVCXNetLink@@HHM@Z
// (f38y: parameters in the order the game's one call site loads them, right to left: time and b pushed, then
// a in ECX, then link in EDI (0x9668F..0x966A2); this in EAX.)
bool CNetSession::Func_1B7A40(CXNetLink *link, int a, int b, float time)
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

// Raw view of the session fields the transmit helpers below touch (the shared CNetSession view in
// net/netsession_min.h hides them in padding).
struct SNetOutEntry                     // 0x14 bytes
{
    int            m_00;                // +0x00 -1
    int            m_04;                // +0x04 0
    int            m_08;                // +0x08 -1
    CNetMsgHeader *msg;                 // +0x0C buffer slot of this entry
    bool           done;                // +0x10 1 = nothing to resend
    char           pad11[3];

    void Reset(CNetMsgHeader *m)
    {
        m_00 = -1;
        m_04 = 0;
        m_08 = -1;
        msg = m;
        done = true;
    }
};

struct SPeerConn                        // a pending peer connection (slot 1 releases it)
{
    virtual void Slot0();
    virtual void Release();             // slot 1
    int m_04;
    int id;                             // +0x08
};

struct SPeerOwnerTimer                  // SPeerOwner as seen by the session: slot 4 takes a timeout
{
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
    virtual void Slot3();
    virtual void Start(int ms);         // slot 4
};

struct SNetSeen                         // 12 bytes
{
    int seq;
    int stamp;
    int type;
};

struct CNetSessionView
{
    char           pad0[5];
    bool           m_active;            // +0x05
    char           pad6[0x2c - 6];
    SPeerConn     *m_freeConns[8];      // +0x2C
    int            m_numFree;           // +0x4C
    SPeerConn     *m_conns[8];          // +0x50
    int            m_numConns;          // +0x70
    char           pad74[0x7c - 0x74];
    CNetTransport *m_transport;         // +0x7C
    char           pad80[0x84 - 0x80];
    int            m_msgSize;           // +0x84 size of one buffered message
    char           pad88[0x8c - 0x88];
    unsigned char  m_8C;                // +0x8C
    char           pad8d[0x94 - 0x8d];
    void         (*m_ackHook)(int seq, int type, int stamp);   // +0x94
    char          *m_msgPool;           // +0x98
    char           pad9c[0xa0 - 0x9c];
    SNetOutEntry   m_out[32];           // +0x0A0
    int            m_numOut;            // +0x320
    SNetSeen       m_seen[10];          // +0x324 recently received reliable messages
    int            m_seenNext;          // +0x39C ring cursor
    CNetMsgHeader  m_msgs[20];          // +0x3A0 header-only messages (to +0x4E0)
    SPeerLink      link;                // +0x4E0
};

static inline bool NetMsgEqual(const unsigned char *a, const unsigned char *b, int n)
{
    for (int k = 0; k < n; k++)
        if (a[k] != b[k])
            return false;
    return true;
}

// FUNCTION: 0x001b80c0
void CNetSession::Func_1B80C0(int key, const unsigned char *data, int size)
{
    CNetSessionView *s = (CNetSessionView *)this;
    SNetOutEntry *e = 0;
    // First free entry, starting at the rotating cursor.
    for (int tries = 0; tries < 32; tries++) {
        if (s->m_out[s->m_numOut].done && !(*(unsigned char *)s->m_out[s->m_numOut].msg & 1)) {
            e = &s->m_out[s->m_numOut];
            break;
        }
        s->m_numOut++;
        if (s->m_numOut >= 32)
            s->m_numOut = 0;
    }
    if (!e)
        return;
    // Drop it if an identical message is already pending.
    for (int j = 0; j < 32; j++) {
        SNetOutEntry *o = &s->m_out[j];
        if (!o->done && o->m_00 == key) {
            const unsigned char *p = (const unsigned char *)o->msg;
            if (p[3] == data[3] && NetMsgEqual(data, p, size))
                return;
        }
    }
    memcpy(e->msg, data, size);
    e->m_00 = key;
    e->m_04 = size;
    e->m_08 = -1;
    e->done = false;
}

// FUNCTION: 0x001b81b0 (matches with the ddc src/drivers (esc239); earlier notes: the original strength-reduces to a base at +0xA8 = m_08 and ours at +0xA4 = m_04, so every store displacement is off by 4; tried: msg computed into a local before the stores (54 -> 25, the original computes msg before the first store), pointer walk (173), hand-unrolled x4 do/for (25), int-index stores (25), int* m_08 store (30), entry declared outside the loop (25); suspect: the strength-reduction base choice (which entry field the induction pointer names); best score 25)
void CNetSession::Func_1B81B0()
{
    CNetSessionView *s = (CNetSessionView *) this;
    s->m_numOut = 0;
    for (int i = 0; i < 32; ++i)
        s->m_out[i].Reset((CNetMsgHeader *)(s->m_msgPool + i * s->m_msgSize));
}

// FUNCTION: 0x001b8270
void CNetSession::Func_1B8270(CNetMsgHeader *msg, DWORD addr, DWORD port)
{
    int i;
    CNetSessionView *s = (CNetSessionView *)this;
    if (msg->reliable & 1) {
        CNetMsgHeader *slot = 0;
        {
            i = 0;
            while (i < 10) {
                if (!(s->m_msgs[i].flags & 1)) {
                    slot = &s->m_msgs[i];
                    break;
                }
                i++;
            }
        }
        if (!slot) {
            return;
        } else {
            int type = msg->type;
            {
                int ack = msg->ack;
                int seq = msg->seq;
                {
                    slot->stamp = msg->stamp;
                }
                slot->type = type;
                slot->flags = 3;
                slot->seq = seq;
                slot->ack = ack;
            }
            slot->reliable = 2;
            slot->dest = 0;
            unsigned char sum = 0;
            CNetMsgHeader *tmp3 = slot;
            CNetMsgHeader *tmp2 = tmp3;
            tmp2->flags = 0;
            {
                int seq_0 = 0;
                do {
                    sum ^= ((unsigned char *)slot)[seq_0];
                    seq_0++;
                } while (seq_0 < 16);
            }
            slot->flags = sum | 3;
            s->m_transport->SendTo(slot, 16, addr, (WORD) port);
        }
    }
}

// FUNCTION: 0x001b8300
void CNetSession::Func_1B8300(CNetMsgHeader *msg, DWORD addr, DWORD port)
{
    int i;
    CNetSessionView *s = (CNetSessionView *)this;
    if (msg->reliable & 1) {
        CNetMsgHeader *slot = 0;
        {
            i = 0;
            while (i < 10) {
                if (!(s->m_msgs[10 + i].flags & 1)) {
                    slot = &s->m_msgs[10 + i];
                    break;
                }
                i++;
            }
        }
        if (!slot) {
            return;
        } else {
            int type = msg->type;
            {
                int ack = msg->ack;
                int seq = msg->seq;
                {
                    slot->stamp = msg->stamp;
                }
                slot->type = type;
                slot->flags = 3;
                slot->seq = seq;
                slot->ack = ack;
            }
            slot->reliable = 4;
            slot->dest = 0;
            unsigned char sum = 0;
            CNetMsgHeader *tmp3 = slot;
            CNetMsgHeader *tmp2 = tmp3;
            tmp2->flags = 0;
            {
                int seq_0 = 0;
                do {
                    sum ^= ((unsigned char *)slot)[seq_0];
                    seq_0++;
                } while (seq_0 < 16);
            }
            slot->flags = sum | 3;
            s->m_transport->SendTo(slot, 16, addr, (WORD)port);
        }
    }
}

// FUNCTION: 0x001b85a0
bool CNetSession::Func_1B85A0(CNetMsgHeader *msg)
{
    CONV_STACK_THIS();
    CNetSessionView *s = (CNetSessionView *)this;
    if (msg->reliable & 4) {
        for (int i = 0; i < 32; i++) {
            if (s->m_out[i].done)
                continue;
            unsigned char bit = s->m_out[i].msg->flags & 2;
            if (bit && !(msg->flags & 2))
                msg->flags |= 2;
            else if (bit != 2 && (msg->flags & 2))
                msg->flags &= 0xfd;
            if (s->m_out[i].msg->stamp == msg->stamp && s->m_out[i].msg->type == msg->type &&
                s->m_out[i].msg->seq == msg->seq && s->m_out[i].msg->ack == msg->ack) {
                s->m_out[i].done = true;
                break;
            }
        }
        if (msg->flags & 2)
            msg->flags &= 0xfd;
        return true;
    }
    if (msg->flags & 2)
        msg->flags &= 0xfd;
    return false;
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

// FUNCTION: 0x001b86a0
void CNetSession::Func_1B86A0()
{
    CNetSessionView *s = (CNetSessionView *)this;
    for (int i = 0; i < s->m_numConns; i++) {
        SPeerConn *c = s->m_conns[i];
        if (c) {
            int id = c->id;
            for (int j = 0; j < NET_PEER_SLOTS; j++) {
                if (s->link.table.slots[j].id == id) {
                    SPeerSlot *slot = &s->link.table.slots[j];
                    unsigned char *flag = (unsigned char *)slot + 0x5e;
                    if (*flag) {
                        ((SPeerOwnerTimer *)s->link.m_owner)->Start(1000);
                        *flag = 0;
                    }
                    slot->Reset(-1);
                    break;
                }
            }
            s->m_conns[i]->Release();
            s->m_freeConns[s->m_numFree] = s->m_conns[i];
            s->m_numFree++;
        }
    }
    s->m_numConns = 0;
    s->m_active = true;
}

// FUNCTION: 0x001b7100
void DispatchMsgSlot(CNetPlayer *player, CNetMsgHeader *msg)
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


extern void (*g_netTypeHook)(int);              // 0x4A1EC0
typedef void (*PFN_NetHandler)(CNetMsgHeader *msg, int size, int arg);

struct SPlayerInit                              // a free player record; slot 0 initialises it
{
    virtual void Init(int a1, int a2, CNetTransport *transport, int id, int a3);
};

// FUNCTION: 0x001b6640
// Looks up the stored user record whose name matches `gamertag`, makes it the active gamertag and
// sends the user service its NETCFG/SERVICEID ("prod") config. Returns 0 on success, 2 if not found.
int CXNetLink::Func_1B6640(const char *gamertag)
{
    CONV_STACK_THIS();
    int userState = XlUserGetState(m_users);
    XlUserGetError(m_users, userState);
    for (int i = 0; i < m_numUsers; i++) {
        if (strcmp(m_userRecords + i * 0x100 + 8, gamertag) == 0) {
            char config[0x40];
            strcpy(m_gamertag, gamertag);
            config[0] = 0;
            TagFieldSetNumber(config, sizeof(config), "NETCFG", (int)(m_userRecords + i * 0x100));
            TagFieldSetString(config, sizeof(config), "SERVICEID", "prod");
            XlUserFn_210A80(m_users, userState, config);
            return 0;
        }
    }
    return 2;
}

// FUNCTION: 0x001b6750
bool CXNetLink::Func_1B6750(const char *passcode)
{
    CONV_STACK_THIS();
    int state = XlUserGetState(m_users);
    XlUserGetError(m_users, state);
    for (int i = 0; i < m_numUsers; i++) {
        if (strcmp(m_userRecords + i * 0x100 + 8, m_gamertag) == 0) {
            char buf[0x40];
            buf[0] = 0;
            TagFieldSetNumber(buf, sizeof(buf), "NETCFG", (int)(m_userRecords + i * 0x100));
            TagFieldSetString(buf, sizeof(buf), "PASSCODE", passcode);
            XlUserFn_210A80(m_users, state, buf);
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x001b6840 ?Reset@SPeerSlot@@QAEXH@Z
// An out-of-line inline (COMDAT): the body leaves EAX untouched, yet every caller (0x1B6900,
// 0x1B6A90, 0x1B6BC0, 0xFDB05) reloads EAX after the call, because callers assume a COMDAT callee
// clobbers all scratch registers (esc327; R6b). A plain definition lets them keep the slot
// pointer in EAX. Defined here, not in netpeers.h, so the copy lands in this module.
inline __declspec(noinline) void SPeerSlot::Reset(int newId)
{
    unsigned char *p = (unsigned char *)this;
    *(int *)(p + 0x14) = newId;
    *(int *)p = 4;
    *(float *)(p + 0x2c) = -1.0f;
    *(float *)(p + 0x54) = -1.0f;
    int zero = 0;
    *(int *)(p + 0x1c) = zero;
    *(int *)(p + 0x20) = zero;
    *(int *)(p + 0x30) = zero;
    p[0x34] = zero;
    p[0x58] = zero;
    p[0x59] = zero;
    p[0x5a] = zero;
    p[0x5b] = zero;
    p[0x5c] = zero;
    p[0x5d] = zero;
    p[0x5e] = zero;
    *(int *)(p + 4) = -1;
    *(int *)(p + 8) = -1;
    *(int *)(p + 0xc) = -1;
    *(int *)(p + 0x10) = -1;
    *(int *)(p + 0x18) = -1;
    *(int *)(p + 0x24) = -1;
    *(int *)(p + 0x28) = -1;
    SPeerEndpoint *ep = ((SPeerSlotX *)this)->ep;
    InitEndpoint(&ep[0]);
    InitEndpoint(&ep[1]);
    InitEndpoint(&ep[2]);
}

// FUNCTION: 0x001b7ab0 (NONMATCHING esc407: a forceinline `if (m->flags & f) m->flags &= ~f;` helper called with 1: no change, 153; structure, unrolling x5 and registers match; the game tests the flag bytes with `test byte [m],dl` (dl=1) and clears with a memory `and byte [m],0xfe`, ours loads the byte into DL first (`mov dl,[m]; test dl,1; and dl,0xfe; mov [m],dl`); tried: volatile pointer (stops unrolling), `flags & 0xFE`, one 20-entry loop, bitfield view, volatile/char test cast)
void CNetSession::Func_1B7AB0(int id)
{
    CNetSessionView *s = (CNetSessionView *)this;
    unsigned char b = (unsigned char)id;
    s->m_8C = b;
    if (b == 0xff)
        s->m_8C = 0;
    m_transport->Vfn13();
    for (int k = 0; k < 2; k++) {
        for (int i = 0; i < 5; i++) {
            CNetMsgHeader *m = &s->m_msgs[k * 5 + i];
            if ((m->flags & 1) != 0)
                m->flags = m->flags & ~1;
            if (m->flags & 2)
                m->Reset();
            m->dest = 0;
        }
    }
    for (int k = 0; k < 2; k++) {
        for (int i = 0; i < 5; i++) {
            CNetMsgHeader *m = &s->m_msgs[10 + k * 5 + i];
            if ((m->flags & 1) != 0)
                m->flags = m->flags & ~1;
            if (m->flags & 2)
                m->Reset();
            m->dest = 0;
        }
    }
}

// FUNCTION: 0x001b7cc0
void CNetSession::Func_1B7CC0()
{
    CNetSessionView *s = (CNetSessionView *)this;
    for (int i = 0; i < m_numPlayers; i++) {
        if (m_players[i]) {
            int id = m_players[i]->id;
            for (int j = 0; j < NET_PEER_SLOTS; j++) {
                if (s->link.table.slots[j].id == id) {
                    SPeerSlot *slot = &s->link.table.slots[j];
                    unsigned char *flag = (unsigned char *)slot + 0x5e;
                    if (*flag) {
                        ((SPeerOwnerTimer *)s->link.m_owner)->Start(1000);
                        *flag = 0;
                    }
                    slot->Reset(-1);
                    break;
                }
            }
            ((SPeerConn *)m_players[i])->Release();
            s->m_freeConns[s->m_numFree] = (SPeerConn *)m_players[i];
            s->m_numFree++;
            m_players[i] = 0;
        }
    }
    m_numPlayers = 0;
    m_localPlayerId = -1;
    m_hostPlayerId = -1;
}

// FUNCTION: 0x001b7d80
void CNetSession::Func_1B7D80(int id, int a1, int a2, int a3)
{
    CNetSessionView *s = (CNetSessionView *)this;
    for (int i = 0; i < s->m_numConns; i++) {
        if (s->m_conns[i] && s->m_conns[i]->id == id) {
            m_players[m_numPlayers] = (CNetPlayer *)s->m_conns[i];
            s->m_conns[i] = 0;
            m_numPlayers++;
            return;
        }
    }
    s->m_numFree--;
    SPlayerInit *p = (SPlayerInit *)s->m_freeConns[s->m_numFree];
    p->Init(a1, a2, s->m_transport, id, a3);
    m_players[m_numPlayers] = (CNetPlayer *)p;
    m_numPlayers++;
    SPeerTable *t = &s->link.table;
    for (int j = 0; j < NET_PEER_SLOTS; j++) {
        if (t->slots[j].id < 0) {
            t->slots[j].Reset(id);
            break;
        }
    }
    NetPeerAssign(t, id);
}

// FUNCTION: 0x001b8390 (NONMATCHING esc390 119 -> 55, BEHAVIOUR FIX: cand starts at -1, not 0 (the game stores ebx=-1 into cand's slot at entry; with 0 a sequence match of another type reused slot 0); the second `if (e->type == msg->type) cand = i;` after the stamp checks gives the game's re-test (`cmp ebp,ebx`) and the spilled cand/i; left: cand/i slots swapped (game cand at the lower slot, i = `xor esi,esi` stored) and found in ESI where the game has EBX; tried: found = i single variable (113), the old cand = i inside the type block with -1 (119), cand declared first, cand = found (55, identical))
bool CNetSession::Func_1B8390(CNetMsgHeader *msg)
{
    CNetSessionView *s = (CNetSessionView *) this;
    int found = -1;
    int cand = -1;
    int i;
    if (!(msg->reliable & 1)) {
        return false;
    }
    SNetSeen *e = s->m_seen;
    for (i = 0; i < 10; i++, e++) {
        if (e->seq == msg->seq) {
            unsigned short stamp = msg->stamp;
            if (e->stamp == stamp && e->type == msg->type) {
                return true;
            }
            if (e->type == msg->type) {
                unsigned short last = (unsigned short) e->stamp;
                if (last < 0x5555 && stamp > 0xaaaa) {
                    return true;
                }
                if (!(stamp < 0x5555 && last > 0xaaaa) && last > stamp) {
                    return true;
                }
            }
            if (e->type == msg->type)
                cand = i;
            found = cand;
        }
    }
    if (found != -1) {
        s->m_seen[found].seq = msg->seq;
        s->m_seen[found].stamp = msg->stamp;
        s->m_seen[found].type = msg->type;
        return false;
    }
    s->m_seen[s->m_seenNext].seq = msg->seq;
    s->m_seen[s->m_seenNext].stamp = msg->stamp;
    s->m_seen[s->m_seenNext].type = msg->type;
    if (++s->m_seenNext >= 10) {
        s->m_seenNext = 0;
    }
    return false;
}


// FUNCTION: 0x001b84e0
bool CNetSession::Func_1B84E0(CNetMsgHeader *msg)
{
    CONV_STACK_THIS();
    CNetSessionView *s = (CNetSessionView *)this;
    if (msg->reliable & 2) {
        for (int i = 0; i < 32; i++) {
            SNetOutEntry *e = &s->m_out[i];
            if (s->m_out[i].done)
                continue;
            unsigned char bit = s->m_out[i].msg->flags & 2;
            if (bit && !(msg->flags & 2))
                msg->flags |= 2;
            else if (bit != 2 && (msg->flags & 2))
                msg->flags &= 0xfd;
            if (s->m_out[i].msg->stamp == msg->stamp && s->m_out[i].msg->type == msg->type &&
                s->m_out[i].msg->seq == msg->seq && s->m_out[i].msg->ack == msg->ack) {
                if (s->m_ackHook)
                    s->m_ackHook(msg->seq, e->msg->type, e->msg->stamp);
                s->m_out[i].done = true;
                break;
            }
        }
        if (msg->flags & 2)
            msg->flags &= 0xfd;
        return true;
    }
    if (msg->flags & 2)
        msg->flags &= 0xfd;
    return false;
}

// FUNCTION: 0x001b7040
void CNetPlayer::Func_1B7040(CNetMsgHeader *msg, int size)
{
    for (int i = 0; i < m_numMsgSlots; i++) {
        if (msg->type == m_outSlots[i].state) {
            if (size > 16)
                g_netTypeHook(msg->type);
            if (msg->reliable & 1) {
                ((PFN_NetHandler)m_outSlots[i].pad[0])(msg, size, m_outSlots[i].pad[2]);
                return;
            }
            bool isEcho = msg->type == 2;
            CNetMsgHeader *dst = m_outSlots[i].msg;
            unsigned short last = dst->stamp;
            if (last == 0xffff || (msg->stamp < 0x5555 && last > 0xaaaa) ||
                (!(last < 0x5555 && msg->stamp > 0xaaaa) && msg->stamp > last) || isEcho)
                memcpy(dst, msg, size);
            return;
        }
    }
}

// Stamps a message for sending: the flags byte is zeroed while the xor checksum of the whole message is
// formed, then flag bits 0 and 1 are put back (inlined twice in Func_1B6E10).
// The flags byte's two low bits as the sealing code sees them.
struct SMsgFlagBits
{
    unsigned char sent    : 1;
    unsigned char pending : 1;
    unsigned char rest    : 6;
};
static __forceinline void SealMsg(CNetMsgHeader *m, int size)
{
    // esc414: the game masks both bits in place (`and dl,1` / `and bl,2` on two byte reads) and merges them
    // back with `and al,0xfe; or al,dl; and al,0xfd; or al,bl`: plain masks, not bitfield members.
    unsigned char keep0 = ((SMsgFlagBits *)m)->sent;
    unsigned char keep1 = m->flags & 2;
    unsigned char sum = 0;
    m->flags = 0;
    for (int k = 0; k < size; k++)
        sum ^= ((unsigned char *)m)[k];
    sum = (sum & 0xfe) | keep0;
    sum = (sum & 0xfd) | keep1;
    m->flags = sum;
}

// The transport as Func_1B6E10 calls it: slot 1 takes the port as a full dword (the declared CNetTransport::SendTo
// has a WORD port, which would be zero-extended at the call).
struct CNetTransportRaw
{
    virtual void Slot0();
    virtual void SendTo(const void *buf, int len, DWORD addr, DWORD port);
};

static __forceinline CNetSession *PlayerSession(CNetPlayer *p)
{
    return (CNetSession *)((int *)p)[3];
}

// FUNCTION: 0x001b6e10 (NONMATCHING w55d analysis, no change (181): BL carries keep1 in the game (`mov dl,[ecx]; mov bl,[ecx]`), which is why the seal loop counter spills to [esp+0x24]; the game's `size` has a memory home from its load (`mov [esp+0x20],eax`) and EBX is free for keep1; look for a form that gives `size` a stack home before another SealMsg mask form; esc414 184 -> 181: SealMsg keeps the two flag bits as plain masks (`flags & 1`, `flags & 2`, merged back with `(s & 0xfe) | k0`, `(s & 0xfd) | k1`: the game's `or byte [ebp],2` RMW now matches, 182), the address printed through a byte union (the game stores it to a dead slot, 181); worse/no change: the bitfield read for keep0 (182), `(ip & 0xff000000) >> 24` masks (189), `int *` view of ip (182); left: the game reads the flags byte twice (ours CSEs it), keeps size and the out loop's seal counter in memory, and swaps EBP/EBX (offset/c0) in the out loop; earlier note: structure, calls and SendTo dword port match; frame is 0x28 vs 0x2c and the message size/loop counters/seal-loop counter sit in other registers or stack slots (the original keeps size in [esp+0x20] and the seal loop counter in memory, rereads the flags byte twice for keep0/keep1, and runs a separate i + (0xA0+i*0x14) pair in the out loop); tried: cached session/transport locals, WORD vs DWORD port (CNetTransportRaw view), PlayerSession() reread per use)
// Transmit pass of one player: sends every in-slot message that is waiting, then every out-queue entry
// whose peer stamp is stale, through the player's transport.
void CNetPlayer::Func_1B6E10()
{
    int localId = PlayerSession(this)->m_localPlayerId;
    int hello = ((CNetSessionView *) PlayerSession(this))->m_8C;
    int owner = id;
    for (int i = 0; i < m_numMsgSlots; i++) {
        CNetMsgHeader *m = m_inSlots[i].msg;
        if (m->flags & 1) {
            if (!(m->flags & 2)) {
                m->seq = localId;
                m_inSlots[i].msg->ack = owner;
                m_inSlots[i].msg->dest = hello;
                int size = m_inSlots[i].m_04;
                CNetMsgHeader *msg = m_inSlots[i].msg;
                if (msg->reliable & 1) {
                    PlayerSession(this)->Func_1B80C0(id, (const unsigned char *) msg, size);
                    m_inSlots[i].msg->flags &= 0xfe;
                    continue;
                }
                if (size > 16) {
                    g_netTypeHook(msg->type);
                }
                msg->flags |= 2;
                SealMsg(m_inSlots[i].msg, size);
                (*(CNetTransportRaw * *)((char *) this + 4))->SendTo(m_inSlots[i].msg, m_inSlots[i].m_04, ((DWORD *) this)[9], ((DWORD *) this)[10]);
            }
        }
    }
    {
        int i = 0;
        while (i < 32) {
            CNetSession *c0 = PlayerSession(this);
            if (NetPeerStampStale(i, c0, id)) {
                SNetOutEntry &e = ((CNetSessionView *) c0)->m_out[i];
                CNetMsgHeader *msg = e.msg;
                int size = e.m_04;
                if (!(msg->flags & 2)) {
                    if (size > 16) {
                        g_netTypeHook(msg->type);
                    }
                    msg->flags |= 2;
                }
                e.msg->flags |= 1;
                SealMsg(e.msg, size);
                (*(CNetTransportRaw * *)((char *) this + 4))->SendTo(e.msg, e.m_04, ((DWORD *) this)[9], ((DWORD *) this)[10]);
                // esc414: the address goes through a byte view (the game stores it to a stack slot no one reads
                // and extracts the bytes as shr 24 + and 0xff / shr 16 + movzx dl / movzx ah / and 0xff).
                union { unsigned int addr; unsigned char b[4]; } ip;
                ip.addr = ((unsigned *) this)[9];
                char text[16];
                _snprintf(text, 16, "%d.%d.%d.%d", ip.b[3], ip.b[2], ip.b[1], ip.b[0]);
                e.m_08 = ((int *) this)[4];
            }
            i++;
        }
    }
}

// FUNCTION: 0x001b8750
void CNetSession::Func_1B8750()
{
    int *w = (int *)this;
    for (int i = 0; i < 30; i++)
        w[0xc9 + i] = -1;
    w[0xc9 + 30] = 0;
}

void NullFunction();                            // 0x20CD0 (src/app/app_003.cpp)

// CNetSession::FindPlayer as expanded inline by the callers below.
static __forceinline CNetPlayer *FindPlayerInline(CNetSession *session, int id)
{
    if (id == session->m_localPlayerId)
        return 0;
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i] && session->m_players[i]->id == id)
            return session->m_players[i];
    return 0;
}

// True when the player already has an in-slot for message `state` (inlined at every use).
static __forceinline bool HasInSlot(CNetPlayer *player, int state)
{
    for (int i = 0; i < player->m_numMsgSlots; i++)
        if (player->m_inSlots[i].state == state)
            return true;
    return false;
}

// FUNCTION: 0x001b7240 ?NetPlayerRemoveSlot@@YAXPAUCNetPlayer@@H@Z (matches with the ddc src/drivers (esc239); earlier notes: logic and block order match; register allocation differs: game keeps id=EDI, null=ESI, i=ECX, n loaded into EDX first, ours id=ESI, null=EDI; tried: rotated do-while, hoisted zero local (ptr/int), pointer walk, loop-with-break)
// Removes the message slot with the given id: resets its out message, moves the last slot into the hole.
void NetPlayerRemoveSlot(CNetPlayer *player, int slotId)
{
    for (int i = 0; i < player->m_numMsgSlots; i++) {
        if (player->m_inSlots[i].state != slotId)
            continue;
        if (player->m_outSlots[i].msg)
            player->m_outSlots[i].msg->Reset();
        SNetMsgSlot *slot;
        if (player->m_numMsgSlots > 1) {
            player->m_inSlots[i] = player->m_inSlots[player->m_numMsgSlots - 1];
            player->m_outSlots[i] = player->m_outSlots[player->m_numMsgSlots - 1];
            slot = &player->m_inSlots[player->m_numMsgSlots - 1];
            slot->state = -1;
            slot->m_04 = -1;
            slot->msg = 0;
            slot = &player->m_outSlots[player->m_numMsgSlots - 1];
            slot->state = -1;
            slot->m_04 = -1;
            slot->msg = 0;
        } else {
            slot = &player->m_inSlots[i];
            slot->state = -1;
            slot->m_04 = -1;
            slot->msg = 0;
            slot = &player->m_outSlots[i];
            slot->state = -1;
            slot->m_04 = -1;
            slot->msg = 0;
        }
        player->m_numMsgSlots--;
        return;
    }
}

// FUNCTION: 0x001b7160
void __stdcall NetPlayerAddSlot(CNetPlayer *player, int id, CNetMsgHeader *in, CNetMsgHeader *out,
                                int size, int a, int b, int c)
{
    SNetMsgSlot *inSlot = &player->m_inSlots[player->m_numMsgSlots];
    inSlot->state = id;
    inSlot->msg = in;
    inSlot->m_04 = size;
    SNetMsgSlot *outSlot = &player->m_outSlots[player->m_numMsgSlots];
    outSlot->m_04 = size;
    outSlot->state = id;
    outSlot->msg = out;
    player->m_outSlots[player->m_numMsgSlots].pad[0] = a;
    player->m_outSlots[player->m_numMsgSlots].pad[1] = b;
    player->m_outSlots[player->m_numMsgSlots].pad[2] = c;
    in->Reset();
    if (out)
        out->Reset();
    player->m_numMsgSlots++;
}

// FUNCTION: 0x001b6bf0
void __stdcall NetPeerAssign(SPeerTable *table, int newId)
{
    CONV_STACK(table);
    SPeerLink *link = (SPeerLink *)table;
    CNetSession *session = (CNetSession *)link->m_arg;
    CNetPlayer *player = FindPlayerInline(session, newId);        // a missing player is dereferenced as is
    SPeerSlot *slot = table->Find(newId);                   // so is a missing peer slot
    if (!HasInSlot(player, 5))
        NetPlayerAddSlot(player, 5, (CNetMsgHeader *)((char *)slot + 0x60), 0, 0x10, (int)NullFunction, 0, (int)table);
    if (!HasInSlot(player, 4))
        NetPlayerAddSlot(player, 4, (CNetMsgHeader *)((char *)slot + 0x80), 0, 0x10, (int)OnPeerMsg, (int)PeerMsgSetFlag, (int)table);
}

// FUNCTION: 0x001b8820
void CNetClockSync::Func_1B8820()
{
    CNetSession *session = *(CNetSession **)((char *)this + 0x40);
    CNetPlayer *player = FindPlayerInline(session, session->m_hostPlayerId);   // a missing player is dereferenced as is
    if (!HasInSlot(player, 1))
        NetPlayerAddSlot(player, 1, &m_request.m_hdr, &m_reply.m_hdr, 0x20, 0, 0, 0);
    m_lastStamp = 0xFFFF;
    m_roundTripIndex = 0;
    m_replies = 0;
    m_numRoundTrips = 0;
    m_offsetIndex = 0;
    m_numOffsets = 0;
    for (int i = 0; i < 4; i++)
        m_roundTrip[i] = 0.0f;
    for (int i = 0; i < 4; i++)
        m_offset[i] = 3.4028235e38f;
}

// ---- 0x001B7EF0 receive pump -----------------------------------------------------------------
int g_netRxPackets;     // 0x004A1EC4 datagrams taken off the transport (debug counter)
int g_netRxEchoes;      // 0x004A1EC8 datagrams from a known player address that were echoed

struct CNetSessionRx                    // the session fields the pump reads (the shared view hides them)
{
    char           pad0[4];
    bool           m_active;            // +0x04
    char           pad5[0x7c - 5];
    CNetTransport *m_transport;         // +0x7C
    char           pad80[0x8c - 0x80];
    unsigned char  m_localSlot;         // +0x8C destination byte of our own messages
    char           pad8d[3];
    void         (*m_addrHook)(CNetPlayer *player, DWORD addr, DWORD oldAddr);   // +0x90 peer address changed
    char           pad94[0xa1c - 0x94];
    DWORD          m_linkAddr;          // +0xA1C datagrams from this address are ignored
};
struct CNetPlayerAddr { char pad[0x24]; DWORD addr; };    // CNetPlayer +0x24: the peer's address

// FUNCTION: 0x001b7ef0
// Drains the transport's receive queue and routes each datagram: acknowledgements, messages
// addressed to another slot (relayed), messages from known players (echoed, filtered, stored)
// and messages from unknown senders.
// esc171: the pump is a done-flag loop; esc185: DispatchMsgSlot is declared (player, msg), so the call sets msg
// (EBX) first, right to left, as the game does (R9; the registers stay msg=EBX, player=ESI).
void CNetSession::Func_1B7EF0()
{
    CONV_STACK_THIS();
    if (!((CNetSessionRx *)this)->m_transport || !((CNetSessionRx *)this)->m_active)
        return;
    char addrText[16];
    g_netRxPackets = 0;
    g_netRxEchoes = 0;
    // A done-flag loop: c2 merges its two `size <= 0` tests and leaves the pump top-tested (esc171).
    bool queueEmpty = false;
    while (!queueEmpty) {
        CNetSessionRx *session = (CNetSessionRx *)this;
        void *buf;
        DWORD fromAddr, fromPort;
        int size = session->m_transport->RecvFrom(&buf, &fromAddr, &fromPort);
        if (size <= 0) {
            queueEmpty = true;
            continue;
        }
        if (fromAddr == session->m_linkAddr)
            continue;
        g_netRxPackets++;
        CNetMsgHeader *msg = (CNetMsgHeader *)buf;
        if (!CheckPacketParity((unsigned char *)msg, size))
            break;
        msg->flags &= 0xfd;
        if (!Func_1B84E0(msg) && !Func_1B85A0(msg)) {
            if (msg->dest != session->m_localSlot) {
                Func_1B8300(msg, fromAddr, fromPort);
            } else {
                int playerId = msg->seq;
                CNetPlayer *player = FindPlayer(playerId);
                if (player) {
                    DWORD knownAddr = ((CNetPlayerAddr *)player)->addr;
                    if (knownAddr != fromAddr) {
                        IpToString(addrText, fromAddr);
                        IpToString(addrText, knownAddr);
                        if (session->m_addrHook)
                            session->m_addrHook(player, fromAddr, knownAddr);
                    } else {
                        g_netRxEchoes++;
                        Func_1B8270(msg, fromAddr, fromPort);
                        if (!Func_1B8390(msg))
                            player->Func_1B7040(msg, size);
                        SetPeerValue((SPeerTable *)((char *)this + 0x4e0), playerId, fromPort);
                    }
                } else {
                    IpToString(addrText, fromAddr);
                    Func_1B8300(msg, fromAddr, fromPort);
                }
            }
        } else {
            CNetPlayer *ackedPlayer = FindPlayer(msg->ack);
            if (ackedPlayer)
                DispatchMsgSlot(ackedPlayer, msg);
        }
    }
}
