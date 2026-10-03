// Network player record (vtable 0x003AC6E8, 8 live instances at g_netSession+0x9A60, 0x4DB0 bytes)
// and the message helpers around it (config/tu_split.csv tu 364, 0xFF090-0x104410). Only the
// small functions are decompiled here so far. Names are placeholders.
#include <string.h>
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "core/vec4.h"
#include "render/water.h"
#include "audio/trackaudio.h"
#include "vehicle/vehiclesim.h"
#include "game/racers.h"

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

// FUNCTION: 0x000ff090
// Componentwise absolute value (result slot in EAX, the vector pushed).
CVec4 AbsVec(const CVec4 &a)
{
    int mask = 0x7fffffff;
    CVec4 r;
    __asm {
        mov     esi, a
        movss   xmm0, mask
        shufps  xmm0, xmm0, 0
        andps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
}

// FUNCTION: 0x000ff0e0
// Dot product of two unit vectors, clamped to [-1, 1] (a = EAX, b = ECX, result in XMM0).
float ClampedDot(const CVec4 &a, const CVec4 &b)
{
    return ClampF(b.Dot(a), -1.0f, 1.0f);
}

// Four rows of a 4x4 matrix.
struct SMat4
{
    CVec4 r[4];
};

// An object holding a current matrix (+0x70) and a pointer to its master copy (+0x204).
struct SMatHolder
{
    char   pad[0x70];
    SMat4  m_cur;           // +0x70
    char   pad_b0[0x204 - 0xb0];
    SMat4 *m_master;        // +0x204
};

// FUNCTION: 0x000ffbf0
// Stores a matrix as the master, copies it to the current matrix and renormalises that.
void SetMasterMatrix(const SMat4 *src, SMatHolder *h)
{
    *h->m_master = *src;
    h->m_cur = *h->m_master;
    NormaliseLook((struct CMatrix *)&h->m_cur);
}

// A pair of identity matrices, three zero rows and two flag bytes (0xC0 bytes; sixteen of them
// from session+0x3B70).
struct SMatPair
{
    SMat4         a;        // +0x00
    SMat4         b;        // +0x40
    CVec4         z[3];     // +0x80
    unsigned char m_b0;     // +0xB0
    unsigned char m_b1;     // +0xB1
    void Init();
    SMatPair &operator=(const SMatPair &o);
};

// FUNCTION: 0x000ffd50
void SMatPair::Init()
{
    a.r[0].v = g_vecX.v;
    a.r[1].v = g_vecY.v;
    a.r[2].v = g_vecZ.v;
    a.r[3].v = g_vecOrigin.v;
    b.r[0].v = g_vecX.v;
    b.r[1].v = g_vecY.v;
    b.r[2].v = g_vecZ.v;
    b.r[3].v = g_vecOrigin.v;
    z[0].v = _mm_setzero_ps();
    z[1].v = _mm_setzero_ps();
    z[2].v = _mm_setzero_ps();
    m_b0 = 0xff;
    m_b1 = 0;
}

// Ring of sixteen 0x240-byte entries at +0x176C with the count after them (+0x3B6C).
struct SRingEntry
{
    char           data[0x26];
    unsigned short m_stamp;     // +0x26
    char           rest[0x240 - 0x28];
};

struct SEntryRing
{
    char       pad[0x5dc];
    int        m_5dc;           // +0x5DC (-1 = none)
    char       pad5e0[0x176c - 0x5e0];
    SRingEntry m_e[16];         // +0x176C
    int        m_count;         // +0x3B6C

    void Push(const SRingEntry *e);
};

// FUNCTION: 0x00100e80
// Appends an entry unless it is older than the stamp at +0x5DC (16-bit wrapped compare).
void SEntryRing::Push(const SRingEntry *e)
{
    if (m_5dc != -1) {
        unsigned short mine = (unsigned short)m_5dc;
        unsigned short stamp = e->m_stamp;
        if (stamp >= 0x5555 || mine <= 0xaaaa) {
            if (mine < 0x5555 && stamp > 0xaaaa)
                return;
            if (stamp <= mine)
                return;
        }
    }
    m_e[m_count] = *e;
    m_count++;
    if (m_count >= 16)
        m_count = 0;
}

// A record kept per peer (only the fields the two copies below touch).
struct SPeerRec
{
    char           pad0[0x08];
    int            m_08;            // +0x08
    int            m_0c;            // +0x0C
    char           pad10[0x3c - 0x10];
    int            m_3c;            // +0x3C
    char           pad40[0x68 - 0x40];
    int            m_68;            // +0x68
    char           pad6c[0x84 - 0x6c];
    int            m_84;            // +0x84
    int            m_88;            // +0x88
    int            m_8c;            // +0x8C
    int            m_90;            // +0x90
    unsigned char  m_94;            // +0x94
    unsigned char  m_95;            // +0x95
    char           pad96[2];
    int            m_98;            // +0x98
    char           pad9c[4];
    unsigned char  m_a0, m_a1, m_a2;    // +0xA0
};

// The packed form (0x30 bytes).
struct SPeerMsg
{
    unsigned char  m_tag;           // +0x00 (1 on write)
    unsigned char  m_a0, m_a1, m_a2;    // +0x01
    int            m_04;            // +0x04
    int            m_08;            // +0x08
    int            m_0c;            // +0x0C
    int            m_10;            // +0x10
    int            m_14;            // +0x14
    int            m_18;            // +0x18
    int            m_1c;            // +0x1C
    int            m_20;            // +0x20
    int            m_24;            // +0x24
    unsigned char  m_28, m_29;      // +0x28
    char           pad2a[2];
    int            m_2c;            // +0x2C
};

// FUNCTION: 0x00102b80
// Packs a peer record into its message form (record ECX, message EAX).
void PackPeer(SPeerMsg *m, const SPeerRec *r)
{
    m->m_tag = 1;
    m->m_a0 = r->m_a0;
    m->m_a1 = r->m_a1;
    m->m_a2 = r->m_a2;
    m->m_04 = r->m_08;
    m->m_08 = r->m_0c;
    m->m_0c = r->m_3c;
    m->m_10 = r->m_68;
    m->m_1c = r->m_88;
    m->m_18 = r->m_84;
    m->m_20 = r->m_8c;
    m->m_24 = r->m_90;
    m->m_28 = r->m_94;
    m->m_29 = r->m_95;
    m->m_2c = r->m_98;
}

// FUNCTION: 0x00102c00
// The reverse: unpacks a message into a peer record (record EAX, message ECX).
void UnpackPeer(const SPeerMsg *m, SPeerRec *r)
{
    r->m_a0 = m->m_a0;
    r->m_a1 = m->m_a1;
    r->m_a2 = m->m_a2;
    r->m_0c = m->m_08;
    r->m_3c = m->m_0c;
    r->m_68 = m->m_10;
    r->m_88 = m->m_1c;
    r->m_84 = m->m_18;
    r->m_8c = m->m_20;
    r->m_90 = m->m_24;
    r->m_94 = m->m_28;
    r->m_95 = m->m_29;
    r->m_98 = m->m_2c;
}

// A message carrying a variable-length payload (type 0x13): size at +0x10, an extra value at
// +0x14, data from +0x18.
struct CNetMsgBlob : CNetMsgHeader
{
    unsigned size;                  // +0x10
    int      m_14;                  // +0x14
    char     data[1];               // +0x18

    void Post(unsigned n, const void *src, int v);
};

// FUNCTION: 0x001043b0
void CNetMsgBlob::Post(unsigned n, const void *src, int v)
{
    CONV_STACK(src);
    CONV_STACK(v);
    memcpy(data, src, n);
    m_14 = v;
    size = n;
    unsigned short clock = (unsigned short)g_netClock;
    if (clock == 0xffff)
        clock = 0;
    if (flags & NETMSG_STALE)
        flags &= ~NETMSG_STALE;
    stamp = clock;
    type = 0x13;
    reliable = 1;
    flags |= NETMSG_PENDING;
}

// FUNCTION: 0x00101080 (NONMATCHING original takes the ring in EBX (no push ebx) and plain ret; mine puts it on the stack with push ebx; tried: member, free, swapped params, early-else, hoisted count, caller keeps ring live)
// Removes an entry by moving the last one into its place.
void RemoveEntry(SRingEntry *e, SEntryRing *r)
{
    int idx = (int)(e - r->m_e);
    if (idx == r->m_count - 1) {
        r->m_count = r->m_count - 1;
        return;
    }
    r->m_e[idx] = r->m_e[r->m_count - 1];
    r->m_count--;
}

// FUNCTION: 0x00101700 ??4SMatPair@@QAEAAU0@ABU0@@Z
// Copies one matrix-pair slot (dst = this in EAX, src in ECX).
SMatPair &SMatPair::operator=(const SMatPair &o)
{
    a = o.a;
    b = o.b;
    z[0] = o.z[0];
    z[1] = o.z[1];
    z[2] = o.z[2];
    m_b0 = o.m_b0;
    m_b1 = o.m_b1;
    return *this;
}

// FUNCTION: 0x00102730 (NONMATCHING register allocation: original keeps p in EBP, count in EAX and the local id in ESI with no re-test after the first loop; mine gives p to EBX and re-tests i; tried: break+test, goto-found loops, hoisted count, volatile result byte)
// True when the local player and every other connected player are acknowledged (state 3) in
// this player's table of (id, state) pairs.
bool __stdcall AllPeersReady(CNetPlayer *p)
{
    CNetSession *session = *(CNetSession **)((char *)p + 0x0c);
    int localId = session->m_localPlayerId;
    int count = g_netSession.m_numPlayers;
    volatile bool ok = true;
    int i;
    for (i = 0; i < NET_MAX_PLAYERS; i++) {
        if (p->m_blockA[i] == localId && p->m_blockB[i] == 3)
            break;
    }
    if (i >= NET_MAX_PLAYERS)
        return false;
    for (int j = 0; j < count; j++) {
        CNetPlayer *other = g_netSession.m_players[j];
        if (other && other != p) {
            int id = other->id;
            int k;
            for (k = 0; k < NET_MAX_PLAYERS; k++) {
                if (p->m_blockA[k] == id && p->m_blockB[k] == 3)
                    break;
            }
            if (k >= NET_MAX_PLAYERS)
                return false;
        }
    }
    return ok;
}

// FUNCTION: 0x000ffc80
// Sets the velocity (xyz at +0xB0), its length (+0xBC) and direction (+0xC0); a (nearly) zero
// velocity points along the car's forward row instead.
void CVehicle::SetVelocity(const CVec4 &v)
{
    char *raw = (char *)this;
    float *vel = (float *)(raw + 0xB0);
    vel[0] = v.x;
    vel[1] = v.y;
    vel[2] = v.z;
    float lenSq = v.Dot(v);
    if (lenSq < 2.3283064e-10f) {
        m_speed = 0.0f;
        *(CVec4 *)(raw + 0xC0) = *(CVec4 *)((char *)m_matrix + 0x20);
        return;
    }
    CVec4 *dir = (CVec4 *)(raw + 0xC0);
    *dir = v;
    m_speed = dir->NormaliseLength();
}

// A ring of wrapped 16-bit stamp differences with a running average.
struct SSampleRing
{
    char pad[0x5e0];
    int  m_avg;             // +0x5E0
    int  m_idx;             // +0x5E4
    int  m_ring[64];        // +0x5E8 (the first g_sampleRingSize are used)
    void Add(int now, int last);
};
extern int g_sampleRingSize;    // 0x003EBDB4 (30)

// FUNCTION: 0x00100b00 (NONMATCHING `this` arrives on the stack (ret 4) instead of ECX; the stamp tests and body agree; tried: member and free forms, int and ushort params, cast/mask forms, early use of this)
void SSampleRing::Add(int now, int last)
{
    int diff;
    if (((unsigned short)last < 0x5555 && (unsigned short)now > 0xaaaa)
        || (((unsigned short)now >= 0x5555 || (unsigned short)last <= 0xaaaa)
            && (unsigned short)last > (unsigned short)now))
        diff = 0;
    else if ((unsigned short)now < 0x5555 && (unsigned short)last > 0xaaaa)
        diff = now - last - 1;
    else
        diff = now - last;
    m_ring[m_idx] = (unsigned short)diff;
    m_idx++;
    int n = g_sampleRingSize;
    if (m_idx >= n)
        m_idx = 0;
    m_avg = 0;
    for (int i = 0; i < n; i++)
        m_avg += m_ring[i];
    m_avg /= n;
}

// 0x0040A210: the margin (0.01) added to the bounds below.
extern CVec4 g_boundsMargin;
extern CVec4 g_boundsMin0, g_boundsMin1, g_boundsMax1, g_boundsMax0;    // 0x5A38E0, 0x5A3910, 0x5A3920, 0x5A3940
extern int g_420C18;            // 0x00420C18 (-1 = unset)

// FUNCTION: 0x001042a0 (NONMATCHING one operand order: original `mov bl,al; and bl,[esi]` for the second mask test, mine `mov bl,[esi]; and bl,al`; tried: commuted operands, int bit, temp byte, byte-and form, test order)
// Picks the first of five bit slots that is set in either mask at `idx` and encodes it in the
// message byte at +0x2D (slot << 3 | idx, bit 6 = from the second mask); with none set the byte
// becomes 0x28 (after a scan of the other AI racers that has no effect).
void __stdcall PickMaskSlot(char *msg, const unsigned char *a, const unsigned char *b, int idx)
{
    int c;
    bool second = false;
    for (c = 0; c < 5; c++) {
        unsigned char bit = 1 << c;
        if ((a[idx] & bit) == bit) {
            second = false;
            break;
        }
        if ((b[idx] & bit) == bit) {
            second = true;
            break;
        }
    }
    if (c < 5) {
        unsigned char v = (unsigned char)((c << 3) | (unsigned char)idx);
        msg[0x2d] = v;
        if (second)
            msg[0x2d] = v | 0x40;
        return;
    }
    for (c = 0; c < 5; c++) {
        unsigned char bit = 1 << c;
        for (int j = 0; j < g_raceState.numRacers; j++) {
            if (j == idx)
                continue;
            if (*(int *)((char *)g_raceState.racers[j] + 0x1920) != 2)
                continue;
            if ((a[j] & bit) == bit)
                break;
            if ((bit & b[j]) == bit)
                break;
        }
    }
    msg[0x2d] = 0x28;
}

// FUNCTION: 0x00103860
// Resets the bounding-box vectors to (+-127 -+ margin), the shared index and a message header
// (EAX).
void ResetBoundsAndMsg(CNetMsgHeader *m)
{
    g_boundsMax0.z = g_boundsMax0.y = g_boundsMax0.x = 127.0f;
    g_boundsMin0.z = g_boundsMin0.y = g_boundsMin0.x = -127.0f;
    g_boundsMax1.z = g_boundsMax1.y = g_boundsMax1.x = 127.0f;
    g_boundsMin1.z = g_boundsMin1.y = g_boundsMin1.x = -127.0f;
    g_boundsMax0.v = _mm_sub_ps(g_boundsMax0.v, g_boundsMargin.v);
    g_boundsMin0.v = _mm_add_ps(g_boundsMin0.v, g_boundsMargin.v);
    g_boundsMax1.v = _mm_sub_ps(g_boundsMax1.v, g_boundsMargin.v);
    g_boundsMin1.v = _mm_add_ps(g_boundsMin1.v, g_boundsMargin.v);
    if (g_420C18 == -1)
        g_420C18 = 0;
    m->Reset();
}

// FUNCTION: 0x000ff550
// Quaternion axis part from a 3x3 rotation (rows at +0x00/+0x10/+0x20): picks the largest
// diagonal element, builds the unnormalised (x, y, z) from it and normalises (w is left as is).
void MatrixToQuatAxis(CVec4 *out, const float *m)
{
    CVec4 q;
    if (m[0] > m[5]) {
        if (m[0] > m[10]) {
            q.x = (m[0] + 1.0f) * 2.0f;
            q.y = m[4] + m[1];
            q.z = m[8] + m[2];
            *out = q;
            out->NormaliseLength();
            return;
        }
    } else if (m[5] > m[10]) {
        q.y = (m[5] + 1.0f) * 2.0f;
        q.z = m[9] + m[6];
        q.x = m[4] + m[1];
        *out = q;
        out->NormaliseLength();
        return;
    }
    q.z = (m[10] + 1.0f) * 2.0f;
    q.x = m[8] + m[2];
    q.y = m[9] + m[6];
    *out = q;
    out->NormaliseLength();
}

// A scheduling stamp: network clock minus the lobby clock base (0xFFFF reads as 0), inlined.
static __forceinline unsigned short NetStamp()
{
    int now = g_netClock;
    if ((short)now == -1)
        now = 0;
    unsigned short d = (unsigned short)(now - g_netClockBase);
    if (d == 0xffff)
        return 0;
    return d;
}

static __forceinline int FreeSlotOf(CNetSession *s)
{
    int n = s->m_numPlayers;
    int i = 0;
    if (0 < n) {
        CNetPlayer **pp = s->m_players;
        do {
            if (*pp == 0)
                return i;
            i++;
            pp++;
        } while (i < n);
    }
    return -1;
}

// FUNCTION: 0x00101fa0
// Chooses the next send stamp for this player (this in ESI, out on the stack, ret 4): the
// current stamp while a burst is pending, otherwise the next stamp in this player's slot of
// the send cycle that is newer than the last one.
bool CNetPlayer::Func_101FA0(unsigned *out)
{
    *out = 0xffffffff;
    int slot = g_netSession.FindPlayerSlot(id);
    CNetSession *session = *(CNetSession **)((char *)this + 0x0c);
    int freeIdx = FreeSlotOf(session);
    int t = NetStamp();
    char *raw = (char *)this;
    if (raw[0x6f8] & 1)
        return false;
    signed char burst = raw[0x4d79];
    if (burst > 0) {
        raw[0x4d79] = burst - 1;
        *(int *)(raw + 0x6ec) = t;
        *out = t;
        return true;
    }
    int interval = *(short *)(raw + 0x6ea);
    int rem = t % interval;
    int want = slot;
    if (slot == 5)
        want = freeIdx;
    if (rem == want) {
        *(int *)(raw + 0x6ec) = t;
        *out = t;
        return true;
    }
    int next = want - rem + t;
    if (next > t)
        next -= interval;
    if (next < 0 || next <= *(int *)(raw + 0x6ec))
        return false;
    *(int *)(raw + 0x6ec) = next;
    *out = next;
    return true;
}
