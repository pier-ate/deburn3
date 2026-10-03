// Network player record (vtable 0x003AC6E8, 8 live instances at g_netSession+0x9A60, 0x4DB0 bytes)
// and the message helpers around it (config/tu_split.csv tu 364, 0xFF090-0x104410). Only the
// small functions are decompiled here so far. Names are placeholders.
#include <string.h>
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "net/netvoice.h"
#include "core/conv.h"

// 0x005A3760: the lobby clock base (the front end's g_fe_5A375A+0x6 in onlinefe.h; a dword here).
extern int g_netClockBase;

// 16-byte record copied out of a player (and out of other objects with the same field order).
struct SRec16
{
    int a, b, c, d;
};

// Any object holding a SRec16 at +0xD0 (only the layout is known).
struct SObjD0
{
    char   pad[0xd0];
    SRec16 rec;             // +0xD0
    SRec16 GetRec() const;
};

// FUNCTION: 0x000ffc50
// Returns the 16-byte record at +0xD0 (this in ECX, hidden result slot in EAX).
SRec16 SObjD0::GetRec() const
{
    return rec;
}

// FUNCTION: 0x000ffd20
// Wrapped 16-bit comparison of `stamp` with the player's stamp at +0x26 (0x5555/0xAAAA window).
bool IsStampNewer(const char *obj, unsigned short stamp)
{
    unsigned short mine = *(const unsigned short *)(obj + 0x26);
    if (mine < 0x5555 && stamp > 0xaaaa)
        return true;
    if (stamp < 0x5555 && mine > 0xaaaa)
        return false;
    if (mine > stamp)
        return true;
    return false;
}

// FUNCTION: 0x001010f0
// Network clock minus the lobby clock base, as a 16-bit stamp (0xFFFF reads as 0).
unsigned short NetClockSinceBase()
{
    int now = g_netClock;
    if ((short)now == -1)
        now = 0;
    unsigned short d = (unsigned short)(now - g_netClockBase);
    if (d == 0xffff)
        return 0;
    return d;
}

// FUNCTION: 0x00103f80
void PostMsg08(CNetMsgHeader *m)
{
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xffff)
        clock = 0;
    if (m->flags & NETMSG_STALE)
        m->flags &= ~NETMSG_STALE;
    m->type = 8;
    m->stamp = clock;
    m->flags |= NETMSG_PENDING;
}

// FUNCTION: 0x00102c70
void PostMsg0A(CNetMsgHeader *m)
{
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xffff)
        clock = 0;
    if (m->flags & NETMSG_STALE)
        m->flags &= ~NETMSG_STALE;
    m->type = 0x0a;
    m->stamp = clock;
    m->reliable = 1;
    m->flags |= NETMSG_PENDING;
}

// FUNCTION: 0x00104370
// Posts the snapshot message (type 0x12): the 0x60-byte snapshot header goes to +0x10.
void PostSnapshotMsg(CNetMsgHeader *m, const CSnapshotBuffer *snap)
{
    memcpy((char *)m + 0x10, snap, 0x60);
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xffff)
        clock = 0;
    if (m->flags & NETMSG_STALE)
        m->flags &= ~NETMSG_STALE;
    m->type = 0x12;
    m->stamp = clock;
    m->reliable = 1;
    m->flags |= NETMSG_PENDING;
}

// FUNCTION: 0x00102b50
// Clears the player's byte at +0x4B0 and dword at +0x4F0 (only after the front end left the
// lobby, g_fe_5A375A). No direct callers.
void ClearPlayerFlag4B0(CNetPlayer *p)
{
    extern bool g_fe_5A375A;
    if (g_fe_5A375A) {
        unsigned char *b = (unsigned char *)p + 0x4b0;
        if (*b) {
            *b = 0;
            p->m_4F0 = 0;
        }
    }
}

// FUNCTION: 0x001027c0
void CNetPlayer::Func_1027C0()
{
    unsigned char *b = (unsigned char *)this;
    for (int i = 0; i < 6; i++) {
        b[0x4d8d + i] = 0;
        b[0x4d93 + i] = 0;
    }
    int *cnt = (int *)(b + 0x4da0);
    if (*cnt <= 0) {
        b[0x4d9a] = 0;
        b[0x4d9b] = 0;
        b[0x4d99] = 0;
        b[0x4d9c] = 0xff;
        return;
    }
    (*cnt)--;
}

// The player record seen through its virtual interface (vtable 0x003AC6E8; CNetPlayer in
// net/netsession_min.h has the same layout but no virtuals, so it can be embedded in aggregates).
class CNetPlayerVt
{
public:
    virtual void Vfn00();
    virtual void Reset();                   // slot 1
    int  m_04;                              // +0x04
    int  m_id;                              // +0x08
    char pad0c[8];
    char m_addr[16];                        // +0x14 dotted address, "0.0.0.0" = none
    int  m_24;                              // +0x24
    int  m_28;                              // +0x28
};

// Queue of 0x16-byte records (0x18 of them from +0x30; the count byte is at +0x2B). Placeholder name.
struct CNetRecQueue
{
    char          pad[0x2b];
    unsigned char m_count;              // +0x2B
    char          pad2c[4];
    char          m_recs[0x18][0x16];   // +0x30
};
void __fastcall PushRec(const SRec16 *c, const SRec16 *d, CNetRecQueue *q, int a, int b);

// 0x00103150 (online/net record builder; not decompiled): fills `rec` from the two vectors.
void __stdcall BuildQueueRec(int b, char *rec, int a, const SRec16 *d, const SRec16 *c);

// FUNCTION: 0x00103f50
// Appends a record built from (c, d, a, b) unless the queue is full (this in ESI).
void __fastcall PushRec(const SRec16 *c, const SRec16 *d, CNetRecQueue *q, int a, int b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    if (q->m_count < 0x18) {
        BuildQueueRec(b, q->m_recs[q->m_count], a, d, c);
        q->m_count++;
    }
}

// FUNCTION: 0x00102470
// Virtual slot 1: drops the player's voice peer and clears its connection record.
void CNetPlayerVt::Reset()
{
    g_netComms.RemoveVoicePeer(m_id);
    m_04 = 0;
    m_id = -1;
    strncpy(m_addr, "0.0.0.0", sizeof(m_addr));
    m_24 = -1;
    m_28 = -1;
    ((CNetPlayer *)this)->Func_1B7380();
}
