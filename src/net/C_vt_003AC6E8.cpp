// Network player record (vtable 0x003AC6E8, 8 live instances at g_netSession+0x9A60, 0x4DB0 bytes)
// and the message helpers around it (config/tu_split.csv tu 364, 0xFF090-0x104410). Only the
// small functions are decompiled here so far. Names are placeholders.
#include <string.h>
#include <math.h>
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "core/rdataconst.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "core/anglebetween.h"   // AngleBetween 0xFF160 (header inline, out of line here)
#include "render/water.h"
#include "audio/trackaudio.h"
#include "audio/sound3d.h"   // g_slotCars, CSlotCar
#include "vehicle/vehiclesim.h"
#include "game/racers.h"
#include "game/raceobj.h"
#include "race/flowrecord.h"
#include "app/racetask.h"
#include "cg1/netclock.h"
#include "cg1/peerjoin.h"
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "vehicle/entitytable.h"
#include "vehicle/crashprops.h"
#include "hud/racestate.h"
#include "audio/sfxplayer.h"
#include "gamemodes/modec.h"
#include "gamemodes/modes007.h"
#include "score/scoreprogress.h"
#include "debug/entitymgr.h"
#include "vehicle/collisionhull.h"   // Vec4Min, Vec4Max

// 0x005A3760: the lobby clock base (the front end's g_fe_5A375A+0x6 in onlinefe.h; a dword here).
extern int g_netClockBase;
unsigned short SeqDiff(unsigned short a, unsigned short b, unsigned short window);   // 0xFBE60 (net_009.cpp)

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

// Clears the two 6-byte input tables and ticks the countdown at +0x4DA0 (inlined into 0x100440).
static __forceinline void ClearInputTables(CNetPlayer *player)
{
    unsigned char *b = (unsigned char *)player;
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

// FUNCTION: 0x001027c0
void CNetPlayer::Func_1027C0()
{
    ClearInputTables(this);
}

// The player record seen through its virtual interface (vtable 0x003AC6E8; CNetPlayer in
// net/netsession_min.h has the same layout but no virtuals, so it can be embedded in aggregates).
class CB3NetworkPlayer
{
public:
    virtual bool Vfn00(const char *addr, int a28, int a4, int playerId, struct CNetRaceState *race);   // slot 0 (0x1006C0)
    virtual void Reset();                   // slot 1
    virtual char *Vfn02();                  // slot 2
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

    // 0x103F50: this=ESI, d=EDX, c=ECX, a/b on the stack (ret 8). esc102: a member with d declared before c
    // (game call sites set up ECX, then EDX, then `this`: reverse declaration order).
    void Push(const SRec16 *d, const SRec16 *c, int a, int b);
};

// Packed car pose as sent over the network (0x16 bytes).
struct SCarPoseMsg
{
    unsigned char  a, b, c;     // +0x00 three angle bytes
    char           tag;         // +0x03
    unsigned short pos[3];      // +0x04 position as fractions of the (padded) world bounds
    unsigned short v[6];        // +0x0A sign-magnitude 8.8 fixed point: two vectors
};

// A matrix that can be filled from a pose message (or written into one).
struct CPoseMatrix : CMatrix
{
    bool Unpack(char *tag, float *out2, float *out1, const SCarPoseMsg *msg);
    void Pack(SCarPoseMsg *msg, char tag, const CVec4 *vel1, const CVec4 *vel2);    // 0x103150 (this=EAX, ret 0x10)
};

// FUNCTION: 0x00103f50 ?Push@CNetRecQueue@@QAEXPBUSRec16@@0HH@Z
// Appends a record built from (c, d, a, b) unless the queue is full (this in ESI).
void CNetRecQueue::Push(const SRec16 *d, const SRec16 *c, int a, int b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    if (m_count < 0x18) {
        ((CPoseMatrix *)b)->Pack((SCarPoseMsg *)m_recs[m_count], (char)a, (const CVec4 *)d, (const CVec4 *)c);
        m_count++;
    }
}

// FUNCTION: 0x00102600
// Virtual slot 2: the embedded record at +0x4B8.
char *CB3NetworkPlayer::Vfn02()
{
    return (char *)this + 0x4B8;
}

// FUNCTION: 0x00102470
// Virtual slot 1: drops the player's voice peer and clears its connection record.
void CB3NetworkPlayer::Reset()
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
// HAND-ASM: 0xFF09A stores the mask to [esp+0xC] and reloads the pointer `mov esi,[ebp+8]` for
// `andps xmm0,[esi]`; VC 7.1 _mm_and_ps loads both operands into registers (esc18 t1.cpp f_absv).
CVec4 AbsVec(const CVec4 &a)
{
#if defined(_M_IX86)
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
#else
    CVec4 r;
    r.v = _mm_andnot_ps(_mm_set1_ps(-0.0f), a.v);
    return r;
#endif
}

// FUNCTION: 0x000ff0e0
// Dot product of two unit vectors, clamped to [-1, 1] (a = EAX, b = ECX, result in XMM0).
// match_m36: declared (b, a) so the EAX operand is set up first at the call sites (ClampedDotR in trackaudio.h).
// g16: `extern inline` (COMDAT, esc514): SignedAngleAbout 0x10C3B0 spills its two normalised vectors to the stack
// across this call and reloads them (0x10C42F / 0x10C489), where a plain function let the whole-program link keep
// them in XMM3 / XMM4 (47 -> MATCH there; AngleBetween 0xFF160 and the other three callers unchanged).
extern inline __declspec(noinline) float ClampedDotR(const CVec4 &b, const CVec4 &a)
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
void SetMasterMatrix(SMatHolder *h, const SMat4 *src)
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

// FUNCTION: 0x000ffd50 ?Init@SMatPair@@QAEXXZ
inline void SMatPair::Init()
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
    char           pad28[3];
    unsigned char  m_count;     // +0x2B cars in the message
    unsigned char  m_flags;     // +0x2C bit 2 = carries pose records
    char           rest[0x240 - 0x2d];
};

// Wrapped 16-bit stamp order: s is newer than o (s just past the wrap while o is near the top counts as newer).
// esc207: the branchy form with ushort params is what 0x100BB0 inlines (its param copy is the `mov cx,ax`).
static inline bool StampNewer(unsigned short s, unsigned short o)
{
    if (s < 0x5555 && o > 0xaaaa)
        return true;
    if (o < 0x5555 && s > 0xaaaa)
        return false;
    if (s <= o)
        return false;
    return true;
}

struct SEntryRing
{
    char       pad[0x5dc];
    int        m_5dc;           // +0x5DC (-1 = none)
    char       pad5e0[0x176c - 0x5e0];
    SRingEntry m_e[16];         // +0x176C
    int        m_count;         // +0x3B6C

    void Push(const SRingEntry *e);
    SRingEntry *FindAndPrune(unsigned short stamp);
    __forceinline SRingEntry *FindStamp(unsigned short stamp)
    {
        for (int i = 0; i < m_count; i++)
            if (m_e[i].m_stamp == stamp)
                return &m_e[i];
        return 0;
    }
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
    int            m_0C;            // +0x0C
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
    int            m_0C;            // +0x0C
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
// h15c: the message pointer in a local: stores through the parameter itself tell LTCG that the callee only fills *m, and
// it then removes the caller's own message (0x6A130 175 -> 8). The code of this function does not change.
void PackPeer(SPeerMsg *m, const SPeerRec *r)
{
    SPeerMsg *d = m;
    d->m_tag = 1;
    d->m_a0 = r->m_a0;
    d->m_a1 = r->m_a1;
    d->m_a2 = r->m_a2;
    d->m_04 = r->m_08;
    d->m_08 = r->m_0C;
    d->m_0C = r->m_3c;
    d->m_10 = r->m_68;
    d->m_1c = r->m_88;
    d->m_18 = r->m_84;
    d->m_20 = r->m_8c;
    d->m_24 = r->m_90;
    d->m_28 = r->m_94;
    d->m_29 = r->m_95;
    d->m_2c = r->m_98;
}

// FUNCTION: 0x00102c00
// The reverse: unpacks a message into a peer record (record EAX, message ECX).
void UnpackPeer(const SPeerMsg *m, SPeerRec *r)
{
    r->m_a0 = m->m_a0;
    r->m_a1 = m->m_a1;
    r->m_a2 = m->m_a2;
    r->m_0C = m->m_08;
    r->m_3c = m->m_0C;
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

// FUNCTION: 0x00101080
// Removes an entry by moving the last one into its place. (r, e): the caller sets e=EAX before r=EBX (esc144).
void RemoveEntry(SEntryRing *r, SRingEntry *e)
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

// True when p's (id, state) table holds `id` acknowledged (state 3).
static inline bool PeerAcked(CNetPlayer *p, int id)
{
    for (int k = 0; k < NET_MAX_PLAYERS; k++)
        if (p->m_blockA[k] == id && p->m_blockB[k] == 3)
            return true;
    return false;
}

// FUNCTION: 0x00102730 (NONMATCHING register allocation: original keeps p in EBP, count in EAX, j in EBX, the looked-up id in ESI, &m_blockB in EDI; tried: break+test, goto-found loops, hoisted count, volatile result byte; esc207: the inline PeerAcked helper gives the game's block layout (no re-test, tail-duplicated `xor al,al` returns): 76 -> 54; count loaded first 54, session read inline 53, goto-found + volatile 89, helper without MATCH_VOLATILE 68; hk4_01: pointer walk over m_players 53, return true (no ok) 69, ok declared first 54, count reloaded in bound 86, continue form and while-loop j and separate block pointer in helper: no gain; left: ours p=EBX, count=EBP, id=EDX, k=ECX; game p=EBP, count=EAX, id=ESI, &m_blockB=EDI; suspect: p's home is decided by a body value LTCG keeps in EBX; best score 53)
// True when the local player and every other connected player are acknowledged (state 3) in
// this player's table of (id, state) pairs.
bool __stdcall AllPeersReady(CNetPlayer *p)
{
    int count = g_netSession.m_numPlayers;
    MATCH_VOLATILE bool ok = true;
    if (!PeerAcked(p, (*(CNetSession **)((char *)p + 0x0c))->m_localPlayerId))
        return false;
    for (int j = 0; j < count; j++) {
        CNetPlayer *other = g_netSession.m_players[j];
        if (other && other != p && !PeerAcked(p, other->id))
            return false;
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
    void Add(unsigned short now, unsigned short last);
};
extern int g_sampleRingSize;    // 0x003EBDB4 (30)

// FUNCTION: 0x00100b00
void SSampleRing::Add(unsigned short now, unsigned short last)
{
    unsigned short diff;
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

// FUNCTION: 0x001042a0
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
        unsigned char v = (unsigned char)((c << 3) | (unsigned char) idx);
        msg[0x2d] = v;
        if (second)
            msg[0x2d] = v | 0x40;
        return;
    }
    for (c = 0; 5 > c; c++) {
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

void ResetBoundsAndMsg(CNetMsgHeader *m);

// FUNCTION: 0x001002f0 ?Func_1002F0@CNetPlayer@@
// Resets the player's message slots (and the bounds/message pair at +0x938) to "none".
void CNetPlayer::Func_1002F0()
{
    char *b = (char *)this;
    ((CNetMsgHeader *)(b + 0x6f8))->Reset();
    ResetBoundsAndMsg((CNetMsgHeader *)(b + 0x938));
    ((CNetMsgHeader *)(b + 0xd60))->Reset();
    ((CNetMsgHeader *)(b + 0xdd0))->Reset();
    ((CNetMsgHeader *)(b + 0xe40))->Reset();
    ((CNetMsgHeader *)(b + 0x1240))->Reset();
    ((CNetMsgHeader *)(b + 0x1640))->Reset();
    m_4FC = -1;
    b[0x4f8] = 0;
    *(int *)(b + 0x1760) = 0;
}

// FUNCTION: 0x00100f00
// esc246: matched once the final lookup is written out as its own loop (ddc) instead of a second FindStamp
// call (was 71; esc10/esc207 history: ring in EBX, StampNewer helper, `p = &m_e[j]` in the arm).
// Finds the entry with the given stamp, drops every entry older than it (RemoveEntry inlined),
// then looks the stamp up again (ring EBX, stamp EDX, result EAX).
SRingEntry *SEntryRing::FindAndPrune(unsigned short stamp)
{
    SRingEntry *e = FindStamp(stamp);
    if (!e)
        return 0;
    unsigned short ref = e->m_stamp;
    for (int j = 0; j < m_count; j++) {
        if (StampNewer(ref, m_e[j].m_stamp)) {
            SRingEntry *p = &m_e[j];
            int idx = (int)(p - m_e);
            if (idx == m_count - 1) {
                m_count = m_count - 1;
            } else {
                m_e[idx] = m_e[m_count - 1];
                m_count--;
            }
            j--;
        }
    }
    SRingEntry *result = 0;             // esc246 (ddc): the second search written out, not FindStamp again
    for (int i = 0; i < m_count; i++) {
        if (m_e[i].m_stamp == ref) {
            result = &m_e[i];
            break;
        }
    }
    return result;
}

// CVec4::NormaliseFast (0xFF030) as the game inlines it here (vec4.h declares it out of line).
static inline float NormaliseFastInline(CVec4 &vec)
{
    __m128 a = vec.v;
    __m128 sq = _mm_mul_ps(a, a);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_rsqrt_ss(len);
    len = _mm_shuffle_ps(len, len, 0);
    vec.v = _mm_mul_ps(a, len);
    float r;
    _mm_store_ss(&r, len);
    return r;
}

// FUNCTION: 0x000ff160 AngleBetween
// Angle in degrees between two vectors (a = EAX, b = ECX, result in XMM0). A header inline
// (include/core/anglebetween.h), out of line in every caller: a COMDAT, so the callers assume it clobbers
// every XMM register (esc227: 0x17AEC0, 0x125D70; moved into the header by esc229).
HEADER_INLINE(float AngleBetween(const CVec4 *a, const CVec4 *b))

// Spherical blend of two matrices by t (angle optionally returned); result by value (hidden slot
// first on the stack), cdecl. Defined below (0xFF830).
CMatrix MatrixSlerp(const CMatrix &a, const CMatrix &b, float t, float *angleOut);

void Func_FFDD0(int n, CMatrix *dst, const CMatrix *a, CVec4 *out, const CMatrix *src);

// FUNCTION: 0x000ffdd0 Func_FFDD0
// esc246: MATCH with the row-by-row copy of the slerp result into dst (ddc). sv46_09 had tried that copy
// alone at score 9; it matched here together with this TU's other ddc bodies (0xFF270, 0x100F00).
// Builds the per-step transform towards matrix `a`: dst = normalised(src) * a, out = (a.pos -
// src.pos) / n, then dst = slerp(identity, dst, 1 / n). src = EDI, dst = ESI, rest on the stack.
void Func_FFDD0(int n, CMatrix *dst, const CMatrix *a, CVec4 *out, const CMatrix *src)
{
    CMatrix m;
    m.row[0].v = src->row[0].v;
    m.row[1].v = src->row[1].v;
    m.row[2].v = src->row[2].v;
    m.row[3].v = src->row[3].v;
    NormaliseLook(&m);
    *dst = m * *a;
    float f = (float)n;
    CVec4 d = Vec4Sub(a->row[3], src->row[3]);
    out->v = _mm_div_ps(d.v, _mm_load1_ps(&f));
    CMatrix id;
    id.row[0].v = g_vecX.v;
    id.row[1].v = g_vecY.v;
    id.row[2].v = g_vecZ.v;
    id.row[3].v = g_vecOrigin.v;
    m = MatrixSlerp(id, *dst, 1.0f / f, 0);
    dst->row[0] = m.row[0];             // esc246 (ddc): row by row, not *dst = m
    dst->row[1] = m.row[1];
    dst->row[2] = m.row[2];
    dst->row[3] = m.row[3];
}

// FUNCTION: 0x001024c0 ?SendSnapshotStep@CNetPlayer@@
// One step of sending the snapshot to this player in 1000-byte chunks (state at +0x1760: 0 post
// the header message, 1 wait for its ack, 2 post chunk +0x1764, 3 wait for the chunk ack, 4
// done). Returns true once every chunk was acknowledged.
bool CNetPlayer::SendSnapshotStep(const CSnapshotBuffer *snap, const void *data)
{
    char *b = (char *)this;
    int chunks = (int)snap->hdr.size / 1000;
    if ((int)snap->hdr.size % 1000 != 0)
        chunks++;
    switch (*(int *)(b + 0x1760)) {
    case 0:
        b[0x4f5] = 0;
        *(unsigned short *)(b + 0x4f6) = 0xffff;
        *(int *)(b + 0x1764) = 0;
        PostSnapshotMsg((CNetMsgHeader *)(b + 0xd60), &g_snapshot);
        *(int *)(b + 0x1760) = 1;
        return false;
    case 1:
        if (b[0x4f5] == 0)
            return false;
        *(int *)(b + 0x1760) = 2;
        return false;
    case 2: {
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xffff)
            clock = 0;
        *(unsigned short *)(b + 0x1768) = clock;
        int idx = *(int *)(b + 0x1764);
        unsigned n;
        if (idx == chunks - 1)
            n = (int)snap->hdr.size % 1000;
        else
            n = 1000;
        ((CNetMsgBlob *)(b + 0xe40))->Post(n, (const char *)data + idx * 1000, idx * 1000);
        *(int *)(b + 0x1760) = 3;
        return false;
    }
    case 3:
        if (*(unsigned short *)(b + 0x4f6) != *(unsigned short *)(b + 0x1768))
            return false;
        if (*(int *)(b + 0x1764) == chunks - 1) {
            *(int *)(b + 0x1760) = 4;
            return true;
        }
        (*(int *)(b + 0x1764))++;
        *(int *)(b + 0x1760) = 2;
        return false;
    case 4:
        return true;
    }
    return false;
}

// The player's table of (id, state) pairs at +0x500 with the copy last sent to the others, and
// the payload of the type 9 message that carries it (+0xC90).
struct SPlayerTable
{
    int ids[8];             // +0x00
    int states[8];          // +0x20
    int sentIds[8];         // +0x40
    int sentStates[8];      // +0x60
};

struct SPlayerListMsg
{
    int ids[8];
    int states[8];
};

// FUNCTION: 0x00102610 ?SendPlayerList@@YIXHPAUCNetPlayer@@@Z (NONMATCHING body shape and p in EDX agree (fastcall dummy first param); original keeps the states pointer live in EBP across the function and makes separate src/dst pointer bumps in the message copy, mine merges them (ecx+eax addressing) and drops EBP; tried: indexed loops, struct overlay, pointer loops, fastcall dummy, dst/src declaration order; esc379 (best stays 99): the game loads m_numPlayers once (`mov edi,[count]` before the loop), but a hoisted `count` local scores 105 (sp still in EAX, not EBP), plus dst from msg+0x30 139, an indexed SPlayerListMsg copy 192)
// Rebuilds the player's table of (id, state) pairs from the session (unused slots are -1 / 5)
// and, when it differs from the last sent copy and no message is pending, queues a type 9
// message carrying the table (header at +0xC80).
void __fastcall SendPlayerList(int unused, CNetPlayer *p)
{
    char *b = (char *)p;
    SPlayerTable *t = (SPlayerTable *)(b + 0x500);
    CNetMsgHeader *msg = (CNetMsgHeader *)(b + 0xc80);
    int *sp = t->states;
    int *ps = sp;
    int n = 8;
    do {
        ps[-8] = -1;
        ps[0] = 5;
        ps++;
    } while (--n);
    ps = sp;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *pl = g_netSession.m_players[i];
        if (pl) {
            ps[-8] = pl->id;
            ps[0] = pl->m_4F0;
        }
        ps++;
    }
    for (int i = 0; i < 8; i++) {
        if (t->sentIds[i] != t->ids[i] || t->sentStates[i] != t->states[i])
            goto changed;
    }
    return;
changed:
    if (!(msg->flags & NETMSG_PENDING) && p->m_4F0 == 3) {
        int *src = sp;
        int *dst = (int *)(b + 0xcb0);
        n = 8;
        do {
            dst[-8] = src[-8];
            dst[0] = src[0];
            src++;
            dst++;
        } while (--n);
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xffff)
            clock = 0;
        if (msg->flags & NETMSG_STALE)
            msg->flags &= ~NETMSG_STALE;
        msg->stamp = clock;
        msg->flags |= NETMSG_PENDING;
        msg->type = 9;
        msg->reliable = 1;
        int *si = t->sentIds;
        n = 8;
        do {
            si[0] = si[-16];
            si[8] = si[-8];
            si++;
        } while (--n);
    }
}

// 0x003EBDB8 (.data, 4): lead subtracted from the clock difference.
extern int g_netStampLead;
extern float g_audioTime;       // 0x004AE200
// Link-only escape (p572, esc229 linkctx.py kind 2): six harnesses escape g_audioTime. /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeAudioTime[] = { &g_audioTime };

// FUNCTION: 0x00100bb0 ?Func_100BB0@CNetPlayer@@
// (esc207: SSampleRing::Add's 2nd param is unsigned short (`mov dx,[+0x95e]`), and both stamp checks are one
// inline StampNewer(unsigned short, unsigned short) whose ushort param copy gives the game's `mov cx,ax`.)
// Handles a pending received message (header at +0x938) for the stamp `id`: records the arrival
// time in the sample ring, queues it in the entry ring when newer than the last one (and the
// race allows it), otherwise passes it on to 0x1012B0, then clears the pending bit.
void CNetPlayer::Func_100BB0(unsigned short id)
{
    CNetPlayer *self = this;
    char *b = (char *)self;
    SSampleRing *ring = (SSampleRing *)self;
    unsigned short d = (unsigned short)id - (unsigned short)ring->m_avg - g_netStampLead;
    if (d == 0xffff)
        d = 0;
    CNetMsgHeader *m = (CNetMsgHeader *)(b + 0x938);
    if (m->flags & NETMSG_PENDING) {
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xffff)
            clock = 0;
        *(unsigned short *)(b + 0x4d84) = clock;
        *(float *)(b + 0x4d7c) = g_audioTime;
        ring->Add(id, *(unsigned short *)(b + 0x95e));
        if (*(int *)(b + 0x5dc) == -1 || StampNewer(*(unsigned short *)(b + 0x95e), *(unsigned short *)(b + 0x5dc))) {
            if (!StampNewer(d, *(unsigned short *)(b + 0x95e))) {
                if (*(*(char **)(b + 0x6f4) + 0x210) && (b[0x964] & 4))
                    ((SEntryRing *)self)->Push((SRingEntry *)m);
            }
            if (!(*(*(char **)(b + 0x6f4) + 0x210) && (b[0x964] & 4)))
                self->Func_1012B0(m, id);
        }
        m->flags &= ~NETMSG_PENDING;
    }
}

// Per-car input/flag block at SNetRaceRec+0x1A20 (0x10 bytes; only the bytes the receive step touches).
struct SNetCarInput
{
    char          pad00[2];
    unsigned char m_flags;          // +0x02 (0x1A22; bit 3 = ...)
    unsigned char m_23;             // +0x03 (0x1A23)
    unsigned char m_24;             // +0x04 (0x1A24)
    unsigned char m_25, m_26;       // +0x05, +0x06 (0x1A25 / 0x1A26)
    char          pad07;
    int           m_28;             // +0x08 (0x1A28)
    char          pad0c[4];
};

// Fields of the per-player race record (CNetPlayer::m_race, +0x6F0) used by the receive step.
struct SNetRaceRec
{
    char          pad0[0x1171];
    unsigned char m_1171;           // +0x1171
    unsigned char m_1172;           // +0x1172
    char          pad1173[0x11ee - 0x1173];
    unsigned char m_11ee;           // +0x11EE
    char          pad11ef[0x16c4 - 0x11ef];
    float         m_16c4;           // +0x16C4
    char          pad16c8[0x179c - 0x16c8];
    int           m_179c;           // +0x179C
    char          pad17a0[0x18f8 - 0x17a0];
    unsigned char m_18f8;           // +0x18F8
    char          pad18f9[0x19c0 - 0x18f9];
    CMatrix       m_19c0;           // +0x19C0
    CVec4         m_1a00;           // +0x1A00
    CVec4         m_1a10;           // +0x1A10
    SNetCarInput  m_1a20;           // +0x1A20
    char          pad1a30[0x1a94 - 0x1a30];
    unsigned char m_1a94, m_1a95;   // +0x1A94 / +0x1A95
    unsigned short m_1a96;          // +0x1A96 how far the received stamp is behind
};

// Decoded tail of a received car message (filled by 0x103FB0 through its fourth stack argument).
struct SPoseTail
{
    int           m_00;
    int           m_04;             // scaled by 1/255 into the race record's m_16c4
    unsigned char m_08;             // flag bits (1, 2)
    char          pad09[3];
    unsigned char m_0C;             // stored to the player's +0x4D9D (scripted car id)
    char          pad0d[3];
    int           m_10;
    unsigned char m_14;
    unsigned char m_15, m_16;
    unsigned char m_17, m_18, m_19, m_1a;   // DealWithShuntsAndSlams event flags
    char          pad1b[0x24 - 0x1b];
    unsigned char m_24;             // which side of the contact the local racer is
    char          pad25[3];
    int           m_28;             // racer index of the other party
    int           m_2c;             // event kind (0..4)
};
typedef char CheckSize_SPoseTail[sizeof(SPoseTail) == 0x30 ? 1 : -1];

// 0x00103FB0 (this=EAX matrix, msg=EDI, five stack args, ret 0x14) and 0x00102810 (stdcall, ret 8): not decompiled.
struct SByte3 { unsigned char b[3]; };
struct SCarFullMsg;
struct CPoseMatrixFull : CMatrix
{
    bool UnpackFull(const struct SCarPoseMsg *msg, CVec4 *a, CVec4 *b, SNetCarInput *in, SPoseTail *tail, int *extra);
    void PackFull(struct SCarFullMsg *msg, const CVec4 *vel1, const CVec4 *vel2, const SByte3 *in, const struct SPoseTailPack *tail, unsigned short extra);   // 0x103950 (this=EAX, ret 0x18)
};
void __stdcall DealWithShuntsAndSlams(CNetPlayer *p, SPoseTail *tail);

// 0xFF270 CMatrix::Orthonormalise (below; core/matrix.h)

// The traffic car object a pose-ring entry drives (only the fields 0x1019B0 touches).
struct SPoseCar
{
    char          pad000[0x70];
    SMat4         m_cur;            // +0x70 current matrix
    char          pad_b0[0xd0 - 0xb0];
    CVec4         m_vel;            // +0xD0
    char          pad_e0[0x204 - 0xe0];
    SMat4        *m_master;         // +0x204
    char          pad208[0x2424 - 0x208];
    SPoseCar     *m_towed;          // +0x2424
    char          m_2428;
    unsigned char m_2429;           // +0x2429 index of the owner in the pose ring
};

// SetMasterMatrix (0xFFBF0) expanded for a pose car.
static __forceinline void PoseSetMaster(const SMat4 *src, SPoseCar *car)
{
    *car->m_master = *src;
    car->m_cur = *car->m_master;
    NormaliseLook((CMatrix *)&car->m_cur);
}

// A pose-ring slot of the traffic world: the car it drives, when it is a live scripted car.
static __forceinline SPoseCar *PoseRingCar(const SMatPair *e)
{
    int id = e->m_b0;
    if (!(g_trafficSystem.m_freeDrivers[(unsigned)id >> 5] & (1 << (id % 32))))
        return 0;
    CEntitySlot *slot = (CEntitySlot *)g_trafficDrivers[id].m_16c;
    if (!slot || slot->type != 4)
        return 0;
    return (SPoseCar *)slot->obj;
}

// FUNCTION: 0x001019b0 (NONMATCHING esc424 211 -> 98: loop 2 is `m = master * b` (the product's row-3 copy dies, no t temp) into an SMat4 local and the master rows stored one by one (PoseSetMaster's struct copy from the stack local became 16 int moves; the game keeps movaps); loop 2 now lines up. Left: loop 1's ring pointer bias (+0x20 in the game, 0 in ours) and the spilled ring base the search loop reuses (game: lea ecx,[edx+0x3c20] from p, count re-read from memory), frame 0xa4 vs 0x94. Older: logic, calls and the SetMasterMatrix expansions agree; differs: the original walks the ring with a pointer based at ring+0x20 (m_b0 at +0x90, a-rows at -0x20..+0x10) in loop 1 and at &m_b0 (+0xb0) in loop 2, recomputing b+0x3c20 for the search loop, while mine bases at ring+0 and spills the ring pointer (frame 0xa4 vs 0x94); loop-2 temp matrix handling differs too; tried: ring local vs inline b+0x3b70 indexing, CVec4 copy-init vs assignment for pos, CMatrix t = vs t =, SetMasterMatrix forceinline helper)
// Applies the stored pose-ring entries of a player (player on the stack, ret 4): when the flag at
// +0x4D78 is set, hands each entry's velocity to its car and, unless the entry carries the "snap"
// byte, makes its matrix the car's master and current matrix; then while the catch-up count at
// +0x4D74 is positive, blends every flagged entry's step transform into its car's master matrix
// (orthonormalised, translation moved by the entry's step) and drops the count by one.
void __stdcall Func_1019B0(CNetPlayer *p)
{
    char *b = (char *)p;
    if (b[0x4d78]) {
        b[0x4d78] = 0;
        for (int i = 0; i < *(int *)(b + 0x4d70); i++) {
            SMatPair *e = (SMatPair *)(b + 0x3b70) + i;
            SPoseCar *car = PoseRingCar(e);
            if (car) {
                if (car->m_towed) {
                    int j = 0;
                    if (*(int *)(b + 0x4d70) > 0) {
                        SMatPair *q = (SMatPair *)(b + 0x3b70);
                        do {
                            if (q->m_b0 == car->m_towed->m_2429)
                                break;
                            j++;
                            q++;
                        } while (j < *(int *)(b + 0x4d70));
                    }
                    if (j >= *(int *)(b + 0x4d70))
                        continue;
                }
                ((CVehicle *)car)->SetVelocity(e->z[0]);
                car->m_vel = e->z[1];
                if (!e->m_b1) {
                    PoseSetMaster(&e->a, car);
                }
            }
        }
    }
    if (*(int *)(b + 0x4d74) > 0) {
        for (int i = 0; i < *(int *)(b + 0x4d70); i++) {
            SMatPair *e = (SMatPair *)(b + 0x3b70) + i;
            if (!e->m_b1)
                continue;
            SPoseCar *car = PoseRingCar(e);
            if (car) {
                SMat4 m;
                CVec4 pos;
                pos = car->m_master->r[3];
                *(CMatrix *)&m = *(CMatrix *)car->m_master * *(CMatrix *)&e->b;
                m.r[3].v = _mm_add_ps(pos.v, e->z[2].v);
                ((CMatrix &)m).Orthonormalise();
                car->m_master->r[0] = m.r[0];
                car->m_master->r[1] = m.r[1];
                car->m_master->r[2] = m.r[2];
                car->m_master->r[3] = m.r[3];
                car->m_cur = *car->m_master;
                NormaliseLook((CMatrix *)&car->m_cur);
            }
        }
        *(int *)(b + 0x4d74) -= 1;
    }
}

// FUNCTION: 0x00101c90 ?Func_101C90@CNetPlayer@@
// Matching notes: RemoveEntry is declared (ring, e) (the game sets e=EAX before ring=EBX), the old stamp is
// read twice from the field (`*(int *)` for the -1 test, `*(unsigned short *)` for IsStampNewer) and 0x4D8C is
// cleared before the m_179c restore (esc144). esc303: the stamp stays 16-bit all the way down: `now` is an
// unsigned short passed raw to Func_100BB0(unsigned short), which hands it to SSampleRing::Add(unsigned short,
// ..) and Func_1012B0(m, unsigned short); with all three ushort (and the driver's extra direct 100BB0 call gone:
// the game's only caller is here) the `movzx` goes and the 100BB0 entry keeps id=EAX, this=ECX.
// Per-tick receive step (this=EAX): stamps the player, then (when the lobby clock runs and the
// player is a live remote) feeds the entry ring, applies the oldest due entry, and watches the
// age of the last arrival: more than 180 ticks quiet switches the race record to state 2.
void CNetPlayer::Func_101C90()
{
    char *b = (char *)this;
    unsigned short clk = (unsigned short)g_netClock;
    if (clk == 0xffff)
        clk = 0;
    *(int *)(b + 0x10) = clk;
    Func_100950();
    if (b[0x5d4] && !b[0x5d5] && *(int *)(b + 0x6f4) && g_netClockBase != -1) {
        unsigned short now = NetClockSinceBase();
        unsigned short d = now -*(unsigned short *)(b + 0x5e0) - g_netStampLead;
        if (d == 0xffff)
            d = 0;
        Func_100BB0(now);
        SEntryRing *ring = (SEntryRing *)this;
        SRingEntry *e = ring->FindAndPrune(d);
        if (e) {
            if (*(int *)(b + 0x5dc) == -1 || IsStampNewer((const char *)e, *(unsigned short *)(b + 0x5dc)))
                Func_101790(e);
            RemoveEntry(ring, e);
        }
        Func_1019B0(this);
        unsigned short last = *(unsigned short *)(b + 0x4d84);
        if (last != 0xffff) {
            unsigned short now = (unsigned short)g_netClock;
            if (now == 0xffff)
                now = 0;
            if (SeqDiff(now, last, 0x5555) > 180) {
                if (!b[0x4d8c]) {
                    *(int *)(b + 0x4d88) = 0;
                    b[0x4d8c] = 1;
                    *(int *)(b + 0x4d80) = ((SNetRaceRec *)m_race)->m_179c;
                    ((SNetRaceRec *)m_race)->m_179c = 2;
                    return;
                }
                if (++*(int *)(b + 0x4d88) > 30)
                    ((SNetRaceRec *)m_race)->m_18f8 = 0;
                if (*(int *)(b + 0x4d88) > 60)
                    *(int *)(b + 0x4d88) = 0;
            } else if (b[0x4d8c]) {
                b[0x4d8c] = 0;
                ((SNetRaceRec *)m_race)->m_179c = *(int *)(b + 0x4d80);
            }
        }
    }
}

// FUNCTION: 0x00101e10
// Send-rate gate for this player (player on the stack, ret 4). While flow cars are assigned to the
// free session slot, works out the minimum number of ticks between two sends from the bandwidth
// budget (10240 shared by the players, minus 76 bytes of overhead at the player's rate, per 22 bytes per
// car); false when the last send (+0x6E8) is more recent than that.
bool __stdcall Func_101E10(CNetPlayer *p)
{
    int hits = 0;
    if (g_hudCarCount == 0)
        return true;
    int cap = g_game.IsShowingReplay() ? 0x18 : 8;
    int players = 0;
    for (int i = 0; i < g_netSession.m_numPlayers; i++)
        if (g_netSession.m_players[i])
            players++;
    float fplayers = (float)players;
    int numCars = g_hudCarCount;
    for (int i = 0; i < numCars; i++) {
        CFlowCar *car = g_flowCars[i];
        int slot = FreeSlotOf(*(CNetSession **)((char *)p + 0x0c));
        if (*(signed char *)((char *)car + 0x242b) == slot) {
            if (hits >= cap)
                break;
            hits++;
        }
    }
    if (hits != 0) {
        float fhits = (float)(unsigned)(hits * 0x16);
        float perCar = (g_k39A34C / fplayers - (60.0f / (float)*(short *)((char *)p + 0x6ea)) * 76.0f) / fhits;
        int minGap = (int)ceil(60.0f / perCar);
        int clk = g_netClock;
        if ((unsigned short)clk == 0xffff)
            clk = 0;
        unsigned short last = *(unsigned short *)((char *)p + 0x6e8);
        if (last != 0xffff) {
            unsigned short diff;
            if ((unsigned short)clk < 0x5555 && last > 0xaaaa)
                diff = clk - last - 1;
            else
                diff = clk - last;
            if ((int)diff < minGap)
                return false;
        }
        *(unsigned short *)((char *)p + 0x6e8) = (unsigned short)clk;
    }
    return true;
}

// FUNCTION: 0x00101120 ?Func_101120@CNetPlayer@@
// Applies a freshly decoded car message to the player's race record (this=ESI, msg=EDI): unpacks
// the pose and input tail, copies the input bytes, then (by the session mode's replay type) turns
// the tail into the throttle scale and the two flag bytes.
void CNetPlayer::Func_101120(const SCarPoseMsg *msg)
{
    ((SNetRaceRec *)m_race)->m_1a20.m_23 = 1;
    ((SNetRaceRec *)m_race)->m_1a95 = 1;
    ((SNetRaceRec *)m_race)->m_1a94 = 0;
    int extra;
    SPoseTail tail;
    CVec4 aligned;                  // dead: the original frame is `and esp,-16`
    (void)aligned;
    SNetRaceRec *r = (SNetRaceRec *)m_race;
    ((CPoseMatrixFull *)&r->m_19c0)->UnpackFull(msg, &r->m_1a00, &r->m_1a10, &r->m_1a20, &tail, &extra);
    ((SNetRaceRec *)m_race)->m_1a20.m_25 = tail.m_15;
    ((SNetRaceRec *)m_race)->m_1a20.m_26 = tail.m_16;
    ((SNetRaceRec *)m_race)->m_1a20.m_28 = tail.m_10;
    ((SNetRaceRec *)m_race)->m_11ee = 0;
    r = (SNetRaceRec *)m_race;
    if (r->m_1a20.m_flags & 8)
        r->m_11ee = 1;
    if (*(int *)((char *)this + 0x6f4))
        DealWithShuntsAndSlams(this, &tail);
    switch (((CTaskMode *)*(void **)((char *)g_session + 0x1b8))->ReplayType()) {
    case 0:
    case 3:
    case 4:
    case 5:
        ((SNetRaceRec *)m_race)->m_16c4 = (float)tail.m_04 * (1.0f / 255.0f);
        break;
    case 2:
        ((SNetRaceRec *)m_race)->m_16c4 = (float)tail.m_04 * (1.0f / 255.0f);
        ((SNetRaceRec *)m_race)->m_1172 = 0;
        unsigned char bits = tail.m_08;
        if (bits & 1)
            ((SNetRaceRec *)m_race)->m_1172 = 1;
        ((SNetRaceRec *)m_race)->m_1171 = 0;
        if (bits & 2)
            ((SNetRaceRec *)m_race)->m_1171 = 1;
        break;
    }
}

// 0x005A3964: radians per angle byte (2*pi/255 style scale; set at run time).
extern float g_netAngleScale;
CVec4 SinCosVec2(float a, float b);     // 0x000486E0 (src/render/C_vt_003AB368.cpp)
// SinCosVec (0x48680) expanded in place.
static __forceinline CVec4 SinCosInline(float angle)
{
    CVec4 r;
    r.x = Sin(angle);
    r.y = Cos(angle);
    return r;
}

// FUNCTION: 0x00102FD0 BuildRotationBytes
// Builds the rotation part of `out` (ESI) from three angle bytes (yaw-like a, pitch-like b, roll c).
void BuildRotationBytes(unsigned char a, unsigned char b, unsigned char c, CMatrix *out)
{
    float ang0 = (float)a * g_netAngleScale - g_k39BF24;
    float ang1 = (float)b * g_netAngleScale - g_k39BF24;
    float ang2 = (float)c * g_netAngleScale - g_k39BF24;
    CVec4 v;
    v = SinCosVec2(ang2, ang1);
    CVec4 sc = SinCosInline(ang0);
    float sA = sc.x;
    float cA = sc.y;
    float sinc = v.x, cosc = v.y, sinb = v.z, cosb = v.w;
    out->row[0].x = cosc * cA;
    out->row[0].y = cosc * sA;
    out->row[0].z = 0.0f - sinc;
    float t = sinb * cA;
    out->row[1].x = t * sinc - cosb * sA;
    out->row[1].y = sinb * sinc * sA + cosb * cA;
    out->row[1].z = sinb * cosc;
    float u = cosb * cA;
    out->row[2].x = u * sinc + sinb * sA;
    out->row[2].y = cosb * sinc * sA - t;
    out->row[2].z = cosb * cosc;
}
// a x b written out in place (statement macro: the game inlines the cross product in the degenerate
// cases only, while the main case calls CVec4::Dot / Vec4Cross / operator= out of line, so the
// function is built under inline_depth(0) and the inlined products are spelled out).
#define ORTHO_CROSS_TO(dst, a, b)                                                  {                                                                                  __m128 a1_ = _mm_shuffle_ps((a)->v, (a)->v, 0xC9);                             __m128 b1_ = _mm_shuffle_ps((b)->v, (b)->v, 0xD2);                             __m128 a2_ = _mm_shuffle_ps(a1_, a1_, 0xC9);                                   __m128 b2_ = _mm_shuffle_ps(b1_, b1_, 0xD2);                                   (dst)->v = _mm_sub_ps(_mm_mul_ps(a1_, b1_), _mm_mul_ps(a2_, b2_));         }

#pragma inline_depth(0)
// FUNCTION: 0x000ff270
// Whole function under inline_depth(0) with spelled-out cross products in the degenerate cases.
// Orthonormalises the rotation rows of the matrix in ESI. The rows are normalised first; a row of
// zero length is rebuilt as a cross product of the other two; otherwise the two rows least
// aligned (smallest |dot|) with the third are rebuilt from the cross products.
// esc564: a CMatrix member (core/matrix.h), as esc562 found from its caller 0x160080.
void CMatrix::Orthonormalise()
{
    // esc246 (ddc): the two lengths live in d.x/d.y (the game's [esp+0x10]/[esp+0x14] slots, reused for the
    // dots), the row pointers taken after each previous NormaliseLength, `0.0f < l` compares, and the
    // 3-way pick as plain nested if/else (no early returns or goto).
    CVec4 *r0 = &row[0];
    CVec4 d;
    d.x = r0->NormaliseLength();
    CVec4 *r1 = &row[1];
    d.y = r1->NormaliseLength();
    CVec4 *r2 = &row[2];
    float l2 = r2->NormaliseLength();
    if (0.0f < d.x) {
        if (0.0f < d.y) {
            if (l2 > 0.0f) {
                d.x = r1->Dot(*r2);
                d.y = r2->Dot(*r0);
                d.z = r0->Dot(*r1);
                d.v = AbsVec(d).v;
                if (d.y > d.x) {
                    if (d.z > d.x) {
                        *r0 = Vec4Cross(*r1, *r2);
                        r0->Normalise();
                        *r2 = Vec4Cross(*r0, *r1);
                        r2->Normalise();
                    } else {
                        *r2 = Vec4Cross(*r0, *r1);
                        r2->Normalise();
                        *r1 = Vec4Cross(*r2, *r0);
                        r1->Normalise();
                    }
                } else {
                    if (d.z > d.y) {
                        *r1 = Vec4Cross(*r2, *r0);
                        r1->Normalise();
                        *r0 = Vec4Cross(*r1, *r2);
                        r0->Normalise();
                    } else {
                        *r2 = Vec4Cross(*r0, *r1);
                        r2->Normalise();
                        *r1 = Vec4Cross(*r2, *r0);
                        r1->Normalise();
                    }
                }
            } else {
                ORTHO_CROSS_TO(r2, r0, r1);
                r2->Normalise();
                ORTHO_CROSS_TO(r1, r2, r0);
                r1->Normalise();
            }
        } else {
            ORTHO_CROSS_TO(r1, r2, r0);
            r1->Normalise();
            ORTHO_CROSS_TO(r0, r1, r2);
            r0->Normalise();
        }
    } else {
        ORTHO_CROSS_TO(r0, r1, r2);
        r0->Normalise();
        ORTHO_CROSS_TO(r2, r0, r1);
        r2->Normalise();
    }
}
#pragma inline_depth()

// World bounds used to unpack positions (0x00752D60 / 0x00752D70) and the margin added (0x0040A200).
extern CVec4 g_netWorldMin, g_netWorldMax, g_netWorldMargin;

// Sign-magnitude 8.8 fixed point (bit 15 = sign).
static __forceinline float UnpackFixed88(unsigned short w)
{
    // High byte first: the game converts hi (temp ECX) and then adds the scaled low byte (temp EDX).
    float v = (float)((w >> 8) & 0x7f);
    v += (float)(w & 0xff) * 0.00390625f;
    if (w & 0x8000)
        v = 0.0f - v;
    return v;
}

// A position packed as 16-bit fractions of the world bounds (padded by the margin).
static __forceinline CVec4 UnpackPosition(const unsigned short *pos)
{
    CVec4 r;
    CVec4 f;
    CVec4 lo = Vec4Sub(g_netWorldMin, g_netWorldMargin);
    CVec4 range = Vec4Sub(Vec4Add(g_netWorldMax, g_netWorldMargin), lo);
    f.x = (float)pos[0] * (1.0f / 65536.0f);
    f.y = (float)pos[1] * (1.0f / 65536.0f);
    f.z = (float)pos[2] * (1.0f / 65536.0f);
    r.v = _mm_add_ps(_mm_mul_ps(f.v, range.v), lo.v);
    return r;
}

// FUNCTION: 0x00103660 ?Unpack@CPoseMatrix@@ (NONMATCHING score 13; f38u (13): `f *= range` / `f += lo` member operators, in-place intrinsics on f, `r = f * range; r += lo`, a named `hi`, range assigned instead of initialised, a `__m128` copy of range; worse: `range -= lo` 44, `range *= f` 19, range declared after f 42, `f * Vec4Sub(hi, lo)` 18; history (esc253,was 163; ddc's forms: UnpackPose wrapper in ApplyCarPose keeps out1 in EBX (R11), UnpackPosition helper, hi-first UnpackFixed88). Left: the game moves range out of XMM0 (movaps xmm2,xmm0 after the f.z mulss) so f/product/sum share XMM0; ours keeps range in XMM0 and copies the product back (ddc 13 too; w54c (all worse, reverted): range as `hi` + `range.v = _mm_sub_ps(range.v, lo.v)` 44, f computed before lo/range 54, range declared between f.y and f.z (= 13, VC floats the subps back), `r = Vec4Add(f * range, lo)` 34, intrinsics throughout 44, `mul(range, f)` 19 (149 insns, subps after the f load), `add(lo, mul)` 29, range as a mul argument expression 18; the game's lo/hi (addps/subps) go before f.x and its range subps sits between f.y and f.z's cvtsi2ss, then `movaps xmm2,xmm0` frees XMM0 for the f load))
// Unpacks a car pose message: rotation (angle bytes) and position into this matrix, two vectors
// into out1 / out2 and the tag byte into *tag.
bool CPoseMatrix::Unpack(char *tag, float *out2, float *out1, const SCarPoseMsg *msg)
{
    BuildRotationBytes(msg->a, msg->b, msg->c, (CMatrix *)this);
    row[3] = UnpackPosition(msg->pos);
    Orthonormalise();
    out1[0] = UnpackFixed88(msg->v[0]);
    out1[1] = UnpackFixed88(msg->v[1]);
    out1[2] = UnpackFixed88(msg->v[2]);
    out2[0] = UnpackFixed88(msg->v[3]);
    out2[1] = UnpackFixed88(msg->v[4]);
    out2[2] = UnpackFixed88(msg->v[5]);
    *tag = msg->tag;
    return true;
}

// The full 0x30-byte car message UnpackFull decodes (the first byte's bit 0 = carries a pose).
struct SCarFullMsg
{
    unsigned char  flags;           // +0x00
    char           pad01[0x0f];
    unsigned char  rotA, rotB, rotC;// +0x10 angle bytes
    unsigned char  m_13;            // +0x13
    unsigned short pos[3];          // +0x14 position as fractions of the (padded) world bounds
    unsigned short v[6];            // +0x1A two sign-magnitude 8.8 vectors
    unsigned short m_26;            // +0x26
    unsigned char  in[3];           // +0x28 input bytes
    char           pad2b;
    unsigned char  f2c;             // +0x2C flag bits
    unsigned char  f2d;             // +0x2D flag bits / fields
    unsigned char  m_2e, m_2f;      // +0x2E, +0x2F
};


// The decoded tail as UnpackFull fills it (SPoseTail above names only what the callers read).
struct SPoseTailFull
{
    int           m_00;
    int           m_04;             // +0x04
    int           m_08;             // +0x08
    unsigned char m_0C;             // +0x0C
    char          pad0d[3];
    int           m_10;             // +0x10
    unsigned char m_14, m_15, m_16, m_17, m_18, m_19, m_1a;     // +0x14
    char          pad1b[0x24 - 0x1b];
    unsigned char m_24;             // +0x24
    char          pad25[3];
    int           m_28;             // +0x28
    int           m_2c;             // +0x2C
};

// FUNCTION: 0x00103fb0 (NONMATCHING esc351 76 -> 39: the position through Unpack's UnpackPosition helper (0x103660's esc253 form); left: Unpack's range-in-XMM0 leftover, `movzx edx,al` for (f2c >> 1) & 1 (ours shr eax; `& 2 != 0`, `(& 2) >> 1`, a bitfield all give the same code) and the f2d tail registers; earlier: same fixed-point decode problem as Unpack 0x103660 (original lo=EDX/hi=ECX, mine reversed; hi-first statement order did not change it) and the position maths schedules the loads of g_netWorld* and the 1/65536 pool constant differently; frame and the rest agree; tried: early-return vs wrapped body, hi/lo statement order; w54c: the f2d tail register rotation (game eax,ecx,edx; ours edx,eax,ecx) follows from the one `movzx edx,al` row (the game loads f2c into AL for `test al,1`, then zero-extends it for the shift; ours shifts AL's EAX directly), so one fix there should take both; `tail->m_10 = (f2c & 1) ? 2 : (f2c >> 1) & 1` 43; the position rows are Unpack's (see 0x103660)) ?UnpackFull@CPoseMatrixFull@@QAE_NPBUSCarPoseMsg@@PAUCVec4@@1PAUSNetCarInput@@PAUSPoseTail@@PAH@Z
// Unpacks a full car message when its bit 0 is set: rotation and position into this matrix
// (orthonormalised), the two velocity vectors into a / b, the input bytes into `in`, the flag bits
// into `tail` (the message's top flag bit is consumed) and the stamp word into *extra.
bool CPoseMatrixFull::UnpackFull(const SCarPoseMsg *msgArg, CVec4 *a, CVec4 *b, SNetCarInput *in, SPoseTail *tailArg, int *extra)
{
    SCarFullMsg *msg = (SCarFullMsg *)msgArg;
    SPoseTailFull *tail = (SPoseTailFull *)tailArg;
    if (msg->flags & 1) {
        CMatrix *m = this;
        BuildRotationBytes(msg->rotA, msg->rotB, msg->rotC, m);
        m->row[3] = UnpackPosition(msg->pos);
        m->Orthonormalise();
        a->x = UnpackFixed88(msg->v[0]);
        a->y = UnpackFixed88(msg->v[1]);
        a->z = UnpackFixed88(msg->v[2]);
        b->x = UnpackFixed88(msg->v[3]);
        b->y = UnpackFixed88(msg->v[4]);
        b->z = UnpackFixed88(msg->v[5]);
        *(SByte3 *)in = *(const SByte3 *)msg->in;
        tail->m_04 = msg->m_13;
        tail->m_08 = msg->m_2e;
        tail->m_0C = msg->m_2f;
        tail->m_14 = 0;
        tail->m_15 = 0;
        tail->m_16 = 0;
        tail->m_17 = 0;
        tail->m_18 = 0;
        tail->m_19 = 0;
        tail->m_1a = 0;
        if (msg->f2c & 4)
            tail->m_14 = 1;
        if (msg->f2c & 8)
            tail->m_15 = 1;
        if (msg->f2c & 0x10)
            tail->m_16 = 1;
        if (msg->f2c & 1)
            tail->m_10 = 2;
        else
            tail->m_10 = (msg->f2c >> 1) & 1;
        if (msg->f2c & 0x20)
            tail->m_17 = 1;
        if (msg->f2c & 0x40)
            tail->m_18 = 1;
        if (msg->f2c & 0x80)
            tail->m_1a = 1;
        if (msg->f2d & 0x80) {
            tail->m_19 = 1;
            msg->f2d &= 0x7f;
        }
        tail->m_24 = 0;
        if (msg->f2d & 0x40)
            tail->m_24 = 1;
        tail->m_2c = (msg->f2d >> 3) & 7;
        tail->m_28 = msg->f2d & 7;
        *(unsigned short *)extra = msg->m_26;
        return true;
    }
    return false;
}

// Receive handlers installed by RegisterMessages (src/net/net_013.cpp, net_014.cpp).
struct CNetMsgBlocks;
struct CNetMsgData;
struct CNetMsgPeers;
void HandleHello(CNetMsgHeader *msg, int unused, CNetSession *session);
void HandleBlocks(CNetMsgBlocks *msg, int unused, CNetSession *session);
void HandleStamp(int unused, CNetMsgHeader *msg, CNetSession *session);
void HandleSnapBlock(CNetMsgData *msg, int unused, CNetSession *session);
void HandleMark(int unused, CNetMsgHeader *msg, CNetSession *session);
void HandlePeerList(CNetMsgPeers *msg, int unused, CNetSession *session);
void HandleModeStamp(int unused, CNetMsgHeader *msg, CNetSession *session);
void HandleModeValue(CNetMsgHeader *msg, int unused, CNetSession *session);
struct CNetMsgJoin;
void HandleJoinInfo(CNetMsgJoin *msg, int unused, CNetSession *session);       // 0xFDBA0 (net_013.cpp)
void HandleFE100(CNetMsgHeader *msg, int unused, CNetSession *session);        // 0xFE100 (not decompiled)

#define NET_MSG_AT(off) ((CNetMsgHeader *)((char *)this + (off)))

// FUNCTION: 0x00100cd0 ?RegisterMessages@CNetPlayer@@
// Installs the player's in/out message slot pairs (id, size, handlers) in the original's order.
void CNetPlayer::RegisterMessages()
{
    void *joinPeer = *(void **)((char *)this + 0x1654);
    if (joinPeer) {
        NetPlayerAddSlot(this, 3, NET_MSG_AT(0x1740), 0, 0x20, (int)JoinPacketCallback, 0, (int)joinPeer);
        NetPlayerAddSlot(this, 2, NET_MSG_AT(0x1660), NET_MSG_AT(0x16d0), 0x70, 0, 0, 0);
    }
    NetPlayerAddSlot(this, 8, NET_MSG_AT(0x6f8), NET_MSG_AT(0x938), 0x240, 0, 0, 0);
    NetPlayerAddSlot(this, 0xb, NET_MSG_AT(0xbd0), 0, 0x38, (int)HandlePeerList, 0, (int)&g_netSession);
    NetPlayerAddSlot(this, 0xa, NET_MSG_AT(0xbc0), 0, 0x10, (int)HandleHello, 0, (int)&g_netSession);
    NetPlayerAddSlot(this, 0xc, NET_MSG_AT(0xb78), 0, 0x48, (int)HandleJoinInfo, 0, (int)&g_netSession);
    NetPlayerAddSlot(this, 0xd, NET_MSG_AT(0xc08), NET_MSG_AT(0xc1c), 0x14, 0, 0, 0);
    NetPlayerAddSlot(this, 0xe, NET_MSG_AT(0xc30), NET_MSG_AT(0xc44), 0x14, 0, 0, 0);
    NetPlayerAddSlot(this, 9, NET_MSG_AT(0xc80), 0, 0x50, (int)HandleBlocks, 0, (int)&g_netSession);
    NetPlayerAddSlot(this, 0x11, NET_MSG_AT(0xc58), NET_MSG_AT(0xc6c), 0x14, 0, 0, 0);
    NetPlayerAddSlot(this, 0xf, NET_MSG_AT(0xcd0), NET_MSG_AT(0xce4), 0x14, 0, 0, 0);
    NetPlayerAddSlot(this, 0x10, NET_MSG_AT(0xcf8), NET_MSG_AT(0xd2c), 0x34, 0, 0, 0);
    NetPlayerAddSlot(this, 0x12, NET_MSG_AT(0xd60), 0, 0x70, (int)HandleFE100, (int)HandleMark, (int)&g_netSession);
    NetPlayerAddSlot(this, 0x13, NET_MSG_AT(0xe40), 0, 0x400, (int)HandleSnapBlock, (int)HandleStamp, (int)&g_netSession);
    NetPlayerAddSlot(this, 0x14, NET_MSG_AT(0x1640), 0, 0x14, (int)HandleModeValue, (int)HandleModeStamp, (int)&g_netSession);
}

// Posts a message stamped with the (wrapped) network clock.
static __forceinline int PostStamped(CNetMsgHeader *m, char type)
{
    int now = g_netClock;
    unsigned short stamp = (unsigned short)now;
    if (stamp == 0xffff)
        stamp = 0;
    if (m->flags & NETMSG_STALE)
        m->flags &= ~NETMSG_STALE;
    m->type = type;
    m->stamp = stamp;
    m->flags |= NETMSG_PENDING;
    return now;
}

// FUNCTION: 0x00100950 ?Func_100950@CNetPlayer@@ (NONMATCHING body/flow agree, g_audioTime needs escaping in the driver; remaining: type/stamp store order in the post block (orig type then stamp then flags with flags in AL, stamp in ECX), the clock reload goes through ECX then `mov edx,ecx` where the original loads straight into EDX on both paths; tried: single clock variable, separate now variable, forceinline PostStamped helper (clock param / internal read / returning now), join-load vs per-arm load, flag store order; esc379 (best stays 99): stamp-then-type in PostStamped 100 (PostMsg08's type-then-stamp is right), a forceinline NetStampOf(now) wrap helper (the game copies now to ECX before the 0xFFFF compare) in PostStamped alone or also in both reply blocks 99)
// Periodic keep-alive step (this=ESI): while the player record is live (byte +0x4B0), posts the
// type 0xD message on this player's slot of the clock cycle, then forwards the two pending
// type 0xD/0xE messages' times (+0x4D7C/+0x4D84) and posts type 0xE; the last one also times the
// round trip (+0x5D8, ms).
void CNetPlayer::Func_100950()
{
    char *b = (char *)this;
    if (!b[0x4b0])
        return;
    int period = 10;
    if (m_5D4 && !b[0x5d5] && *(int *)(b + 0x6f4) && g_netClockBase != -1)
        period = 0x3c;
    int clock = g_netClock;
    if ((unsigned short)clock == 0xffff)
        clock = 0;
    CNetSession *owner = *(CNetSession **)(b + 0xc);
    int slot = g_netSession.FindPlayerSlot(id);
    CNetMsgHeader *post = NET_MSG_AT(0xc08);
    int now;
    if ((unsigned short)clock % (owner->m_numPlayers * period) == slot * period && !(post->flags & NETMSG_PENDING)) {
        *(float *)((char *)post + 0x10) = g_audioTime;
        now = PostStamped(post, 0xd);
    } else {
        now = g_netClock;
    }
    CNetMsgHeader *reply = NET_MSG_AT(0xc1c);
    if (reply->flags & NETMSG_PENDING) {
        float sent = *(float *)((char *)reply + 0x10);
        reply->flags &= ~NETMSG_PENDING;
        unsigned short stamp = (unsigned short)now;
        if (stamp == 0xffff)
            stamp = 0;
        *(unsigned short *)(b + 0x4d84) = stamp;
        *(float *)(b + 0x4d7c) = g_audioTime;
        CNetMsgHeader *echo = NET_MSG_AT(0xc30);
        if (!(echo->flags & NETMSG_PENDING)) {
            *(float *)((char *)echo + 0x10) = sent;
            PostStamped(echo, 0xe);
        }
    }
    CNetMsgHeader *echoReply = NET_MSG_AT(0xc44);
    if (echoReply->flags & NETMSG_PENDING) {
        float sent = *(float *)((char *)echoReply + 0x10);
        echoReply->flags &= ~NETMSG_PENDING;
        unsigned short stamp = (unsigned short)now;
        if (stamp == 0xffff)
            stamp = 0;
        *(unsigned short *)(b + 0x4d84) = stamp;
        *(float *)(b + 0x4d7c) = g_audioTime;
        *(float *)(b + 0x5d8) = (g_audioTime - sent) * 1000.0f;
    }
}

// FUNCTION: 0x000ff650 ?MatrixAxisAngle@@YAXPAUCVec4@@PAM0PAUCMatrix@@@Z
// Axis, angle (degrees) and translation of a matrix (axis = EAX, angle on the stack, pos = EDI,
// m = ESI): the axis is the antisymmetric part of the rotation, the angle atan2(|axis|, trace-1);
// a near-zero angle with a negative trace falls back to MatrixToQuatAxis. The translation is
// re-expressed in the basis (I - m) with its origin row, normalised like NormaliseLook.
void MatrixAxisAngle(CVec4 *axis, float *angle, CVec4 *pos, CMatrix *m)
{
    CVec4 v;
    float trace = m->row[2].z + m->row[1].y + m->row[0].x - 1.0f;
    v.x = m->row[1].z - m->row[2].y;
    v.y = m->row[2].x - m->row[0].z;
    v.z = m->row[0].y - m->row[1].x;
    float len = v.Length();
    if (len > 0.0f) {
        CVec4 tmp0 = v;
        *axis = v * (1.0f / len);
    } else
        axis->v = _mm_setzero_ps();
    *angle = ATan2(len, trace) * 57.2957764f;   // esc62: the game's 0x42652EE0 (0x3B1C28); RAD_TO_DEG is ...EE1
    if (len <= g_k3A7ED8) {
        if (len <= g_k3A7ED8 && trace <= 0.0f)
            MatrixToQuatAxis(axis, (const float *)m);
    }
    CMatrix t;
    CVec4 d0 = Vec4Sub(g_vecX, m->row[0]);
    CVec4 d1 = Vec4Sub(g_vecY, m->row[1]);
    CVec4 d2 = Vec4Sub(g_vecZ, m->row[2]);
    t.row[0] = d0;
    t.row[1] = d1;
    t.row[2] = d2;
    t.row[3] = g_vecOrigin;
    NormaliseLook(&t);
    *pos = t.row[3];
    *pos += t.row[0] * m->row[3].x;
    *pos += t.row[1] * m->row[3].y;
    *pos += t.row[2] * m->row[3].z;
}

// esc44 wrapper (from ddc): ApplyCarPose holds the aligned SMatPair, so a direct call from its body limits
// Unpack to two register params (R11: out1 re-homed on the stack); through this it keeps out1 in EBX.
static __forceinline bool UnpackPose(CPoseMatrix *m, char *tag, float *out2, float *out1, const SCarPoseMsg *msg)
{
    return m->Unpack(tag, out2, out1, msg);
}

// FUNCTION: 0x001014f0 ?ApplyCarPose@@YGXHPAUCNetPlayer@@PAUSRingEntry@@@Z (NONMATCHING esc377 96 -> 39: the ring
// slot is written by index (`rings[count] = pair`) and the ring pointer re-derived after the copy from the reloaded
// count (the game recomputes it into EBX after the operator= call; 96 -> 66), and g_trafficDrivers[id].m_174/m_16c
// indexed at each use instead of a `d` pointer local (the game addresses [id*0x180 + abs]; 66 -> 39). Left: the
// Unpack call set-up computes msg (edi) between the two pushes in the game, before both in ours (a forceinline
// wrapper with msg moved before out1: identical); temp registers in the race lookup and the 0x242b compare; the
// m_b1 = 1 store sits before `add esp,0xc` in the game. Inline call arguments for Func_114910: identical. Earlier: ret 8 / n=EAX / stack p,e now right (CONV_STACK); body logic agrees but the in-TU CPoseMatrix::Unpack (0x103660, itself NONMATCHING: ret 0xc, out1 on stack) gives a different call set-up so ebx/esi homes and the scratch frame (0xd4 vs 0xc4) differ; tried: plain stdcall, CONV_STACK p,e, unsigned id>>5, if/else duplicated bit test; esc383: Unpack(tag, out2, msg, out1) parameter order (mirrors the game's out1/msg/out2 set-up order) identical 39, dropping the driver's second Unpack call site identical 39; esc396 all identical 39: msg computed inside a forceinline wrapper taking (e, n), racerSlot/pool inline in the Func_114910 call, CONV_STACK(e) after the Unpack call; without CONV_STACK(e) e goes to ECX (51). The race-chain / 0x242b / ring-index temps are a register rotation (game edx,eax,ecx; ours ecx,edx,eax); xmmclobber/rocallee: no GP or read-only difference)
// Applies pose n of a received snapshot entry (poses are 0x16 bytes each from +0x30): unpacks it
// into a scratch matrix pair, finds the traffic car it names (assigning it to this player's racer
// slot when it is not a trailer), checks the car belongs to this player and stores the pair in the
// player's pose ring (+0x3B70, index +0x4D70) with the step transform towards it.
void __stdcall ApplyCarPose(int n, CNetPlayer *p, SRingEntry *e)
{
    CONV_STACK(p);
    CONV_STACK(e);
    SMatPair pair;
    char *b = (char *)p;
    b[0x4d78] = 1;
    UnpackPose((CPoseMatrix *)&pair.a, (char *)&pair.m_b0, (float *)&pair.z[1], (float *)&pair.z[0],
               (const SCarPoseMsg *)((char *)e + 0x30 + n * 0x16));
    int id = pair.m_b0;
    CEntitySlot *slot;
    if (g_trafficDrivers[id].m_174 & 2) {
        if (!(g_trafficSystem.m_freeDrivers[(unsigned)id >> 5] & (1 << (id % 32))))
            return;
        slot = (CEntitySlot *)g_trafficDrivers[id].m_16c;
        if (!slot)
            return;
    } else {
        if (!(g_trafficSystem.m_freeDrivers[(unsigned)id >> 5] & (1 << (id % 32))))
            return;
        slot = (CEntitySlot *)g_trafficDrivers[id].m_16c;
        if (!slot)
            return;
        char *race = *(char **)(*(char **)(b + 0x6f4) + 0x13f4);
        int racerSlot = *(signed char *)(race + 0x19bc);
        int pool = g_netSession.FindPlayerSlot(p->id);
        ((CEntityTable *)&g_carMgr)->Func_114910(slot, pool, racerSlot, 1, 1, 1);
    }
    char *car = (char *)slot->obj;
    if (*(signed char *)(car + 0x242b) != g_netSession.FindPlayerSlot(p->id))
        return;
    ((SMatPair *)(b + 0x3b70))[*(int *)(b + 0x4d70)] = pair;
    SMatPair *ring = (SMatPair *)(b + 0x3b70) + *(int *)(b + 0x4d70);
    *(int *)(b + 0x4d70) += 1;
    Func_FFDD0(*(short *)(b + 0x6ea), (CMatrix *)&ring->b, (CMatrix *)&ring->a, &ring->z[2], *(CMatrix **)(car + 0x204));
    ring->m_b1 = 1;
    if (!(Abs(ring->z[2].x) <= 5.0f && Abs(ring->z[2].y) <= 5.0f && Abs(ring->z[2].z) <= 5.0f))
        ring->m_b1 = 0;
    *(int *)(b + 0x4d74) = *(short *)(b + 0x6ea);
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
CVec4 g_netWorldMargin;                                  // 0x0040a200  TODO: initialised data at 0x0040a200 (type CVec4); add its initialiser
CVec4 g_boundsMax1;                                      // 0x005a3920
CVec4 g_boundsMin0;                                      // 0x005a38e0
CVec4 g_boundsMin1;                                      // 0x005a3910
CVec4 g_boundsMax0;                                      // 0x005a3940
// ==== end datadefs ====

// A 0x14-byte message header seen field by field (the order of the stores in 0x100440).
struct SSeqBlock
{
    bool           a;       // +0x00
    unsigned char  b;       // +0x01 0xFF = none
    bool           c;       // +0x02
    char           d;       // +0x03 -1 = none
    int            e;       // +0x04 -1 = none
    int            f;       // +0x08 -1 = none
    unsigned short g;       // +0x0C 0xFFFF = none
    __forceinline void Reset()
    {
        e = -1;
        f = -1;
        d = -1;
        a = false;
        b = 0xff;
        g = 0xffff;
        c = false;
    }
    // The same reset in another store order: the block at +0x6F8 in 0x100440 (its a/c take AL from the
    // preceding memset's zero EAX). esc207: the Reset order there scores 13, this one 6.
    __forceinline void ResetX()
    {
        a = false;
        c = false;
        e = -1;
        f = -1;
        b = 0xff;
        g = 0xffff;
        d = -1;
    }
};

#define NET_FIELD(type, off) (*(type *)((char *)this + (off)))

// FUNCTION: 0x00100440 ?Func_100440@CNetPlayer@@ (MATCH: the 0x5E8 zero block as an explicit int loop of 0x40 stores, not memset; the memset form scheduled `mov ecx,0x40` early (score 6). Earlier levers: short -1 at +0x6EA, SMatPair::Init inline vs call, head store order)
// Clears the player record to its idle state (called for each lobby slot and from Vfn00).
void CNetPlayer::Func_100440()
{
    m_gotHello = 0;
    NET_FIELD(float, 0x5d8) = 0.0f;
    NET_FIELD(int, 0x5dc) = -1;
    NET_FIELD(int, 0x5e0) = 0;
    NET_FIELD(int, 0x5e4) = NET_FIELD(int, 0x5e0);
    {
        int *p = (int *)((char *)this + 0x5e8);
        for (int i = 0; i < 0x40; i++)
            p[i] = 0;
    }
    NET_FIELD(short, 0x6ea) = -1;
    NET_FIELD(int, 0x6ec) = -1;
    NET_FIELD(unsigned short, 0x6e8) = 0xffff;
    NET_FIELD(SSeqBlock, 0x6f8).ResetX();
    ResetBoundsAndMsg(NET_MSG_AT(0x938));
    NET_FIELD(SSeqBlock, 0xc08).Reset();
    NET_FIELD(SSeqBlock, 0xc1c).Reset();
    NET_FIELD(SSeqBlock, 0xc30).Reset();
    NET_FIELD(SSeqBlock, 0xc44).Reset();
    NET_FIELD(SSeqBlock, 0xc80).Reset();
    NET_FIELD(SSeqBlock, 0x1640).Reset();
    CNetMsgHeader *ring = NET_MSG_AT(0x176c);
    for (int i = 0; i < 16; i++) {
        ResetBoundsAndMsg(ring);
        ring = (CNetMsgHeader *)((char *)ring + 0x240);
    }
    NET_FIELD(int, 0x3b6c) = 0;
    SMatPair *pairs = (SMatPair *)((char *)this + 0x3b70);
    for (int i = 0; i < 24; i++)
        pairs[i].Init();
    NET_FIELD(int, 0x4d70) = 0;
    NET_FIELD(int, 0x4d74) = 0;
    NET_FIELD(unsigned char, 0x4d78) = 0;
    NET_FIELD(unsigned char, 0x4d79) = 0;
    NET_FIELD(float, 0x4d7c) = 0.0f;
    NET_FIELD(int, 0x4d80) = 0;
    NET_FIELD(unsigned short, 0x4d84) = 0xffff;
    m_dropped = true;
    NET_FIELD(int, 0x4d88) = 0;
    NET_FIELD(int, 0x4da0) = 0;
    NET_FIELD(int, 0x4da4) = 0;
    ClearInputTables(this);
}

#define NET_PLAYER_FIELD(p, type, off) (*(type *)((char *)(p) + (off)))
#define NET_MSG_AT_P(p, off) ((CNetMsgHeader *)((char *)(p) + (off)))

// Handler installed for message 6 (0xFD7D0, not decompiled).
void HandleFD7D0(CNetMsgHeader *msg, int unused, CNetSession *session);
void NullFunction();                            // 0x20CD0 (src/app/app_003.cpp)
extern "C" int __cdecl sscanf(const char *s, const char *format, ...);     // 0x243B8E (libcmt)

// FUNCTION: 0x001006c0 ?Vfn00@CB3NetworkPlayer@@
// Virtual slot 0: sets the player up for a new connection (dotted address, ids, race state) and
// registers it as a voice peer.
bool CB3NetworkPlayer::Vfn00(const char *addr, int a28, int a4, int playerId, CNetRaceState *race)
{
    CNetPlayer *self = (CNetPlayer *)this;
    self->RegisterMessages();
    self->m_race = race;
    NET_PLAYER_FIELD(self, int, 0x6f4) = 0;
    self->m_4F0 = 0;
    self->m_5D4 = 0;
    // Three {ids[8] = -1, counts[8] = 5} tables at +0x500, +0x540 and +0x580.
    int *t0 = (int *)((char *)self + 0x500);
    int *t1 = (int *)((char *)self + 0x540);
    int *t2 = (int *)((char *)self + 0x580);
    for (int i = 0; i < 8; i++) {
        t0[i] = -1;
        t1[i] = -1;
        t2[i] = -1;
        t0[8 + i] = 5;
        t1[8 + i] = 5;
        t2[8 + i] = 5;
    }
    NET_PLAYER_FIELD(self, unsigned char, 0x4b8) = 0;
    NET_PLAYER_FIELD(self, unsigned char, 0x4c8) = 0;
    NET_PLAYER_FIELD(self, int, 0x4d8) = 0;
    NET_PLAYER_FIELD(self, int, 0x4dc) = 0;
    NET_PLAYER_FIELD(self, int, 0x4e0) = 0;
    NET_PLAYER_FIELD(self, int, 0x4e4) = -1;
    NET_PLAYER_FIELD(self, unsigned char, 0x4e8) = 0;
    NET_PLAYER_FIELD(self, unsigned char, 0x4e9) = 0;
    NET_PLAYER_FIELD(self, unsigned char, 0x4ea) = 0;
    self->Func_100440();
    g_netComms.m_voicePeers[g_netComms.m_numVoicePeers].playerId = playerId;
    g_netComms.m_voicePeers[g_netComms.m_numVoicePeers].active = false;
    g_netComms.m_voicePeers[g_netComms.m_numVoicePeers].addr[0] = 0;
    g_netComms.m_numVoicePeers++;
    for (int slot = 0; slot < self->m_numMsgSlots; slot++)
        if (self->m_inSlots[slot].state == 6)
            goto haveSlot;
    NetPlayerAddSlot(self, 6, NET_MSG_AT_P(self, 0x5c0), 0, 0x10, (int)NullFunction, (int)HandleFD7D0, (int)&g_netSession);
haveSlot:
    strncpy(m_addr, addr, sizeof(m_addr));
    int a, b, c, d;
    sscanf(m_addr, "%d.%d.%d.%d", &a, &b, &c, &d);
    m_24 = (((a << 8) + b << 8) + c << 8) + d;
    m_id = playerId;
    NET_PLAYER_FIELD(self, unsigned char, 0x4b0) = 0;
    m_28 = a28;
    m_04 = a4;
    return true;
}

// FUNCTION: 0x001012b0 ?Func_1012B0@CNetPlayer@@
// Applies a car message that carries a stamp (this=ESI, msg=EDI, `id` = the stamp of the previous
// message, overwritten by the decoder with the new one): like Func_101120, plus the distance
// between the two stamps (16-bit wrapped) for the race record.
void CNetPlayer::Func_1012B0(CNetMsgHeader *m, unsigned short id)
{
#define RACE ((SNetRaceRec *)m_race)
    RACE->m_1a94 = 1;
    unsigned short old = (unsigned short)id;
    RACE->m_1a20.m_23 = 0;
    RACE->m_1a95 = 1;
    SPoseTail tail;
    SNetRaceRec *r = RACE;
    // PORT: the decoder writes a 32-bit stamp over the 16-bit param's 4-byte stack slot (as the game does);
    // a portable build should decode into an int local and keep its low 16 bits.
    ((CPoseMatrixFull *)&r->m_19c0)->UnpackFull((const SCarPoseMsg *)m, &r->m_1a00, &r->m_1a10, &r->m_1a20, &tail, (int *)&id);
    RACE->m_1a20.m_24 = tail.m_14;
    RACE->m_1a20.m_25 = tail.m_15;
    RACE->m_1a20.m_26 = tail.m_16;
    RACE->m_1a20.m_28 = tail.m_10;
    unsigned short now = (unsigned short)id;
    if ((old < 0x5555 && now > 0xaaaa) || (!(now < 0x5555 && old > 0xaaaa) && old > now)) {
        unsigned short ahead;
        if (old < 0x5555 && now > 0xaaaa)
            ahead = old - now - 1;
        else
            ahead = old - now;
        RACE->m_1a96 = ahead;
    } else {
        unsigned short diff;
        if (now < 0x5555 && old > 0xaaaa)
            diff = now - old - 1;
        else
            diff = now - old;
        if (diff > 4)
            *(int *)((char *)&g_game + 0x2e1c8) = 1;
        RACE->m_1a96 = 0;
    }
    RACE->m_11ee = 0;
    if (RACE->m_1a20.m_flags & 8)
        RACE->m_11ee = 1;
    if (*(int *)((char *)this + 0x6f4))
        DealWithShuntsAndSlams(this, &tail);
    switch (((CTaskMode *)*(void **)((char *)g_session + 0x1b8))->ReplayType()) {
    case 0:
    case 3:
    case 4:
    case 5:
        RACE->m_16c4 = (float)tail.m_04 * (1.0f / 255.0f);
        break;
    case 2:
        RACE->m_16c4 = (float)tail.m_04 * (1.0f / 255.0f);
        RACE->m_1172 = 0;
        if (tail.m_08 & 1)
            RACE->m_1172 = 1;
        RACE->m_1171 = 0;
        if (tail.m_08 & 2)
            RACE->m_1171 = 1;
        break;
    }
    NET_FIELD(int, 0x4d70) = 0;
    NET_FIELD(int, 0x4d74) = 0;
#undef RACE
}

extern char g_64ACE8[];                                 // 0x0064ACE8 (placeholder; passed to 0x10EC10)

// Is traffic driver `id` live and a car (slot kind 4)? Returns its car object, else 0 (inlined twice in 0x101790).
static __forceinline CCarObject *DriverCar(int id)
{
    if (g_trafficSystem.m_freeDrivers[(unsigned)id >> 5] & (1 << (id % 32))) {
        CEntitySlot *slot = (CEntitySlot *)g_trafficDrivers[id].m_16c;
        if (slot && slot->type == 4)
            return slot->obj;
    }
    return 0;
}

// FUNCTION: 0x00101790 ?Func_101790@CNetPlayer@@ (NONMATCHING f38u (all 7): both guard bytes through one `const char *` local, one `char` local, both, a FlagSet(const char &) inline, a FlagAt(const char *, int) inline; only scratch registers differ:original loads this+0x6f4 into EAX and the byte into CL (mine ECX/AL), so the stamp goes through ECX not EDX and the pose count through EDX not EAX; everything else, incl. the EBX save and the 0x10EC10 call, agrees; tried: ready/active byte locals, peer pointer local, stamp local, towed==car operand order, unsigned char id, one || guard instead of three early returns = same 7, do-while pose loop = 16; suspect: scratch tie-break from the NONMATCHING callees Func_101120/ApplyCarPose; esc324 (all 7): the guard as a forceinline bool helper (43), both guard bytes through one `NetByteAt(base, ptrOff, off)` inline, a stamp local + shared loop counter, the driver's direct call removed (game has 1 call site, ours 2); class: regalloc tie (instructions identical); esc576: the peer byte through a typed struct pointer, NET_FIELD(char *, 0x6f4)[0x210], the m_race byte raw, separate/nested guards, a bool `ok` value (esc560), `&& this` / `|| !this` (esc562), permuter 500 s mix: all 7; w54c (all 7): the byte as a `bool` member of a typed peer struct, the same behind a nested struct member (like guard 1's m_1a20.m_24), the peer pointer as a member of a CNetPlayer view struct, `((char *)((void **)&m_race)[1])[0x210]`; the guard-3 pair (ecx/al vs the game's eax/cl) is the allocator's free order after guard 1 (ours frees ptr then byte, so the next ptr takes ECX; the game's next ptr takes EAX again), not a source typing; best score 7)
// Applies a decoded car-pose ring entry (e=EAX, this=ECX): runs the car update, queues the pose
// records, then un-validates the poses of any two cars that tow each other and nudges the
// scripted car (id at +0x4D9D).
void CNetPlayer::Func_101790(SRingEntry *e)
{
    if (!((SNetRaceRec *)m_race)->m_1a20.m_24 || !(e->m_flags & 4)
        || !*(*(char **)((char *)this + 0x6f4) + 0x210))
        return;
    NET_FIELD(int, 0x5dc) = e->m_stamp;
    Func_101120((const SCarPoseMsg *)e);
    NET_FIELD(int, 0x4d70) = 0;
    NET_FIELD(unsigned char, 0x4d78) = 0;
    for (int i = 0; i < e->m_count; i++)
        ApplyCarPose(i, this, e);
    SMatPair *pairs = (SMatPair *)((char *)this + 0x3b70);
    for (int i = 0; i < NET_FIELD(int, 0x4d70); i++) {
        CSlotCar *towed = ((SCrashCar *)DriverCar(pairs[i].m_b0))->m_towed;
        if (!towed)
            continue;
        int n = NET_FIELD(int, 0x4d70);
        int j = 0;
        for (; j < NET_FIELD(int, 0x4d70); j++)
            if (towed == (CSlotCar *)((SCrashCar *)DriverCar(pairs[j].m_b0)))
                break;
        if (j < n) {
            if (!pairs[i].m_b1 || !pairs[j].m_b1) {
                pairs[i].m_b1 = 0;
                pairs[j].m_b1 = 0;
            }
        }
    }
    unsigned char id = NET_FIELD(unsigned char, 0x4d9d);
    if (id != 0xff) {
        if (g_trafficSystem.m_freeDrivers[(unsigned)id >> 5] & (1 << (id % 32))) {
            CEntitySlot *slot = (CEntitySlot *)g_trafficDrivers[id].m_16c;
            if (slot && slot->type == 4)
                ((SCrashCar *)slot->obj)->Func_10EC10(0, (int)g_64ACE8, 0.0f, true);
        }
    }
}

// ---- 0x102810 ----
// Views of the objects DealWithShuntsAndSlams calls through vtables (only the slots it uses).
class CNetVObj
{
public:
    virtual void S00(); virtual void S01();
    virtual void S02(int a, int b);
    virtual void S03(); virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(int a);
};
class CNetVMode
{
public:
    virtual void S00(); virtual void S01(); virtual void S02(); virtual void S03();
    virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(); virtual void S09(); virtual void S10(); virtual void S11();
    virtual void S12(); virtual void S13(); virtual void S14(); virtual void S15();
    virtual int  S16();
};
// The sub-object at (local racer + 0x13F4)->+0x11F4 (a hit/shunt timer block).
struct SShuntBlock
{
    char          pad00[0x10];
    unsigned char m_10, m_11;
    char          pad12[0x130 - 0x12];
    int           m_130;
    int           m_134;
    float         m_138;
    char          pad13c[0x148 - 0x13c];
    CRacer       *m_148;
};
struct SLocalSlotView { char pad[0x13F4]; char *m_13f4; };

bool Func_198E60(CRacer *victim, CRaceProgress *p);     // 0x198E60 (score.cpp)

// The race object's byte at +0x19A8 (inlined accessors).
static inline bool NetRaceFlag(CNetVObj *race) { return *((char *)race + 0x19a8) != 0; }
static inline void NetRaceSetFlag(CNetVObj *race, bool on)
{
    if (*((bool *)race + 0x19a8) != on) {
        *((bool *)race + 0x19a8) = on;
        race->S08(on);
    }
}

// esc687 (esc568 wrapper, one level below the realigning holder Func_101120 as esc683 did for the sound): called
// straight from DealWithShuntsAndSlams, RegisterNetworkSlam 0x197680 handed the aligned context on to SlamImpl
// 0x1989A0, which lost `mine` = EAX in the whole-program link (hubscan: this object, depth 2). The trading-paint
// calls stay direct: the game's TradingPaintImpl 0x1987A0 takes everything on the stack.
static __forceinline void NetSlam(bool flag, CRacer *racer, CRaceProgress *other)
{
    RegisterNetworkSlam(flag, racer, other, 0);
}

// FUNCTION: 0x00102810
// esc246 (ddc): the race byte's double test comes from the accessors taking p's race pointer twice,
// `NetRaceFlag(race)` then `NetRaceSetFlag(race, false)`; a session local in the first S16 branch gives its
// EAX load (was 26).
// Applies the shunt/slam tail of a received car message: cools down a pending contact, restarts the
// local slot's contact timer and the effects, then registers the event the tail names (0..4)
// against the racer it names.
void __stdcall DealWithShuntsAndSlams(CNetPlayer *p, SPoseTail *tail)
{
    int &cooldown = *(int *)((char *)p + 0x4da4);
    if (cooldown > 0) {
        cooldown--;
    } else {
        if (tail->m_17) {
            (*(CNetVObj **)((char *)p + 0x6f4))->S08(0);
            cooldown = 5;
        }
        if (tail->m_18) {
            CLocalSlot *a = g_localCountA > 0 ? &g_localSlotA : 0;
            int idx = g_raceState.racerPool[0].progress.slot;
            CrashStartCall(g_64ACE8, (CSlotCar *)a, idx, 0, 0);
            ((CNetVObj *)a)->S02(idx, 0);
            ((CNetVObj *)a)->S08(1);
            *(float *)((char *)a + 0x3a74) = g_worldTime;
            cooldown = 5;
        }
        if (tail->m_19) {
            CLocalSlot *a = g_localCountA > 0 ? &g_localSlotA : 0;
            SShuntBlock *r = (SShuntBlock *)(((SLocalSlotView *)a)->m_13f4 + 0x11f4);
            if (!g_game.IsShowingReplay() && r->m_130 > 0xd0) {
                CSnapSession *session = g_session;
                if ((*(CNetVMode **)((char *)session + 0x1b8))->S16())
                    r->m_134 = Max(0, r->m_134);
            } else {
                r->m_11 = 1;
                (*(CNetVMode **)((char *)g_session + 0x1b8))->S16();
                r->m_130 = 0xd0;
                r->m_134 = Max(0, r->m_134);
                r->m_138 = r->m_148->progress.time;
                r->m_10 = 1;
            }
            // esc683: through the inline helper: this function runs under Func_101120's realigned frame, and the
            // direct call took FindSound 0x1C9E50's id out of EBX for the whole program (hubscan depth 2).
            SfxPlayInline(g_sfx.m_channelA, 0xB929D77B9C000000ui64, 1.0f, 1.0f, false, 0.0f);
        }
    }
    *(unsigned char *)((char *)p + 0x4d9d) = tail->m_0C;
    if (tail->m_1a && NetRaceFlag(*(CNetVObj **)((char *)p + 0x6f0)))
        NetRaceSetFlag(*(CNetVObj **)((char *)p + 0x6f0), false);
    switch (tail->m_2c) {
    case 4: {
        CRacer *other = g_raceState.racers[tail->m_28];
        if (tail->m_24) ((CRacer *)p->m_race)->progress.LinkRacer(other);
        else other->progress.LinkRacer((CRacer *)p->m_race);
        break;
    }
    case 3: {
        CRacer *other = g_raceState.racers[tail->m_28];
        if (tail->m_24) RegisterNetworkTradingPaint(true, other, &((CRacer *)p->m_race)->progress, 0);
        else RegisterNetworkTradingPaint(true, (CRacer *)p->m_race, &other->progress, 0);
        break;
    }
    case 2: {
        CRacer *other = g_raceState.racers[tail->m_28];
        if (tail->m_24) NetSlam(true, other, &((CRacer *)p->m_race)->progress);
        else NetSlam(true, (CRacer *)p->m_race, &other->progress);
        break;
    }
    case 1: {
        CRacer *other = g_raceState.racers[tail->m_28];
        if (tail->m_24) NetSlam(false, other, &((CRacer *)p->m_race)->progress);
        else NetSlam(false, (CRacer *)p->m_race, &other->progress);
        break;
    }
    case 0: {
        CRacer *other = g_raceState.racers[tail->m_28];
        if (tail->m_24) Func_198E60(other, &((CRacer *)p->m_race)->progress);
        else Func_198E60((CRacer *)p->m_race, &other->progress);
        break;
    }
    }
}

// ---- 0xFF830 ----
// The game calls CVec4::operator*=, Normalise, CMatrix::operator* and Rotation out of line here.
#pragma inline_depth(0)
// FUNCTION: 0x000ff830 MatrixSlerp (NONMATCHING instruction sequence agrees (both paths, calls and constants) but the stack slots differ: the game has m at +0x10, r at +0x50, pos +0x90, axis +0xC0, the operator* temporary at +0xD0, a0 at +0x110; mine puts the temporary lowest (m +0x50, rel +0x10); also AngleBetween's b arrives in EDX (our 0xFF160 is itself NONMATCHING) where the game uses ECX; tried: Vec4Sub vs _mm_sub_ps, a_i copies, m reused as the difference matrix, local declaration orders, m = m*b (calls operator=), forceinline assign helper; esc388: rel in an inner block (119, no change); `const CMatrix *rel = &(m * b)` read through EAX (127: the temp moves up to +0xE0 near the game's +0xD0, but m stays at +0x50 and the row copies read [eax]). In the angle < 2 path the game packs a1/a2 into pos/axis's dead slots (0x90/0xC0) and a0 at 0x110)
// Blends matrix a towards b by t in [0, 1]: t <= 0 gives a, t >= 1 gives b; otherwise the relative
// rotation (normalised a * b, as axis and angle in degrees) is scaled by t and applied to a, with
// the translation interpolated linearly (a nearly-equal pair is interpolated row-wise and
// renormalised instead). *angleOut receives the remaining angle in degrees.
CMatrix MatrixSlerp(const CMatrix &a, const CMatrix &b, float t, float *angleOut)
{
    if (t <= 0.0f) {
        if (angleOut)
            *angleOut = AngleBetween(&a.row[2], &b.row[2]);
        return a;
    }
    if (t >= 1.0f) {
        if (angleOut)
            *angleOut = 0.0f;
        return b;
    }
    CVec4 axis;
    CVec4 pos;
    CMatrix r;
    CMatrix m;
    float angle;
    m.row[0].v = a.row[0].v;
    m.row[1].v = a.row[1].v;
    m.row[2].v = a.row[2].v;
    m.row[3].v = a.row[3].v;
    NormaliseLook(&m);
    CMatrix rel = m * b;
    m.row[0].v = rel.row[0].v;
    m.row[1].v = rel.row[1].v;
    m.row[2].v = rel.row[2].v;
    m.row[3].v = rel.row[3].v;
    MatrixAxisAngle(&axis, &angle, &pos, &m);
    if (angle < 2.0f) {
        CVec4 a0, a1, a2, a3;
        a0.v = a.row[0].v;
        m.row[0].v = _mm_sub_ps(b.row[0].v, a0.v);
        a1.v = a.row[1].v;
        m.row[1].v = _mm_sub_ps(b.row[1].v, a1.v);
        a2.v = a.row[2].v;
        m.row[2].v = _mm_sub_ps(b.row[2].v, a2.v);
        a3.v = a.row[3].v;
        m.row[3].v = _mm_sub_ps(b.row[3].v, a3.v);
        m.row[0] *= t;
        m.row[1] *= t;
        m.row[2] *= t;
        m.row[3] *= t;
        r.row[0].v = _mm_add_ps(a0.v, m.row[0].v);
        r.row[1].v = _mm_add_ps(a1.v, m.row[1].v);
        r.row[2].v = _mm_add_ps(a2.v, m.row[2].v);
        r.row[3].v = _mm_add_ps(a3.v, m.row[3].v);
        r.row[0].Normalise();
        r.row[1].Normalise();
        r.row[2].Normalise();
    } else {
        CVec4 b3;
        b3.v = b.row[3].v;
        CVec4 a3;
        a3.v = a.row[3].v;
        CMatrix m2;
        m2.row[0].v = a.row[0].v;
        m2.row[1].v = a.row[1].v;
        m2.row[2].v = a.row[2].v;
        m2.row[3].v = a3.v;
        m2.row[3].x = 0.0f;
        m2.row[3].y = 0.0f;
        m2.row[3].z = 0.0f;
        // The game copies the Rotation result into rot through the returned pointer (EAX):
        // CMatrix::operator= inlined. Under this inline_depth(0) the assignment would be a call, so
        // the rows are copied by hand through the temporary's address (a `const CMatrix &` copy
        // reads the slot off ESP instead; a __forceinline helper drops the copy) (esc119).
        CMatrix rot;
        const CMatrix *rt = &CMatrix::Rotation(axis, angle * t);
        rot.row[0].v = rt->row[0].v;
        rot.row[1].v = rt->row[1].v;
        rot.row[2].v = rt->row[2].v;
        rot.row[3].v = rt->row[3].v;
        CMatrix prod = m2 * rot;
        r.row[0].v = prod.row[0].v;
        r.row[1].v = prod.row[1].v;
        r.row[2].v = prod.row[2].v;
        r.row[3].v = _mm_sub_ps(b3.v, a3.v);
        r.row[3] *= t;
        r.row[3].v = _mm_add_ps(r.row[3].v, a3.v);
    }
    if (angleOut)
        *angleOut = angle - angle * t;
    return r;
}
#pragma inline_depth()

// ---- p282_net: the pose packers (inverses of CPoseMatrix::Unpack / CPoseMatrixFull::UnpackFull) and
// the player record initialiser.

extern float g_netAngleToByte;      // 0x5A3900
static __forceinline float ClampUnit(float v)
{
    if (v > 1.0f)
        v = 1.0f;
    else if (v < -1.0f)
        v = -1.0f;
    return v;
}
static __forceinline unsigned char AngleByte(float ang)
{
    // the game reads +pi from the object 0x39BF24 twice and -pi from the float pool (0x3B1874)
    return (unsigned char)((MinF(g_k39BF24, MaxF(-3.14159274f, ang)) + g_k39BF24) * g_netAngleToByte);
}

// FUNCTION: 0x00102CA0 (NONMATCHING)
// Differs: register homes. The game keeps the clamped row1.z/row2.z/row0.x in xmm5/xmm2/xmm4 across the
// clamps; ours reuses xmm0 and reloads from t. Tried: ref clamp, by-value clamp with/without local
// copies, volatile t stores, t = *m. esc351: the game stores each clamp only when it clamps (an in-place
// `if (v > 1) v = 1; else if (v < -1) v = -1;` on t's field) and passes r1z/r2z/r0y (main) and r1y (else) to
// ATan2's asm as register values copied into param slots just before the fld, while r0x/r1x are read from t
// itself. In-place void clamp: 82 (no value forwarded); in-place clamp returning v, with sb/cb/sa locals: 77
// (forwarded, but the locals coalesce with ATan2's param slots and are stored right after each clamp).
// The three angle bytes of the matrix in EAX (inverse of BuildRotationBytes): a = roll-like
// atan2(row0.y, row0.x), b = atan2(row1.z, row2.z), c = asin-like pitch from row0.z.
void ExtractRotationBytes(const CMatrix *m, unsigned char *a, unsigned char *b, unsigned char *c)
{
    CMatrix t = *m;
    float nz = 0.0f - (t.row[0].z = ClampUnit(t.row[0].z));
    float cy = Sqrt(1.0f - nz * nz);
    float pitch = ATan2(nz, cy);
    float rollA, rollB;
    if (Abs(pitch) != 1.57079637f) {   // game 0x39A25C = 0x3FC90FDB (esc308; was 1.5708f)
        t.row[1].z = ClampUnit(t.row[1].z);
        t.row[2].z = ClampUnit(t.row[2].z);
        t.row[0].y = ClampUnit(t.row[0].y);
        t.row[0].x = ClampUnit(t.row[0].x);
        rollB = ATan2(t.row[1].z, t.row[2].z);
        rollA = ATan2(t.row[0].y, t.row[0].x);
    } else {
        t.row[1].x = ClampUnit(t.row[1].x);
        t.row[1].y = ClampUnit(t.row[1].y);
        rollB = ATan2(t.row[1].x, t.row[1].y);
        rollA = 0.0f;
    }
    *a = AngleByte(rollA);
    *b = AngleByte(rollB);
    *c = AngleByte(pitch);
}

// Fraction part of |v| (the position fraction and the sign-magnitude 8.8 value both use it).
static __forceinline float AbsFrac(float v, int *whole, bool *neg)
{
    int i = (int)v;
    float frac;
    if (v < 0.0f) {
        i = -i;
        float a = 0.0f - v;
        frac = a - (float)i;
        *neg = true;
    } else {
        frac = v - (float)i;
        *neg = false;
    }
    *whole = i;
    return frac;
}

// Sign-magnitude 8.8 fixed point (bit 15 = sign); the inverse of UnpackFixed88.
static __forceinline unsigned short PackFixed88(float v)
{
    int whole;
    bool neg;
    float frac = AbsFrac(v, &whole, &neg);
    unsigned short w = (unsigned short)((whole << 8) - (unsigned)(frac * -256.0f));
    if (neg)
        w |= 0x8000;
    else
        w &= 0x7fff;
    return w;
}

static __forceinline unsigned short PackFraction(float v)
{
    int whole;
    bool neg;
    float frac = AbsFrac(v, &whole, &neg);
    return (unsigned short)(unsigned)(frac * 65536.0f);
}

// v clamped to [lo, hi] in SSE inline asm (the game's own helper style, see ClampToBounds in
// physics_002.cpp): v / lo / hi are named in the asm and so stay in their homes, the temporary's
// address is spilled to a slot.
// HAND-ASM: 0x103306.. `mov esi,[ebp+0x10]; mov edi,0x5A38E0; movaps; maxps` / `mov esi,[esp+0x1c]; mov edi,0x5A3940; minps`.
static __forceinline CVec4 ClampVec(const CVec4 *v, const CVec4 *lo, const CVec4 *hi)
{
#if defined(_M_IX86)
    CVec4 r1;
    __asm
    {
        mov     esi, v
        mov     edi, lo
        movaps  xmm0, [esi]
        maxps   xmm0, [edi]
        movaps  r1, xmm0
    }
    CVec4 t = r1;
    const CVec4 *pt = &t;
    CVec4 r2;
    __asm
    {
        mov     esi, pt
        mov     edi, hi
        movaps  xmm0, [esi]
        minps   xmm0, [edi]
        movaps  r2, xmm0
    }
    return r2;
#else
    CVec4 r;
    r.v = _mm_min_ps(hi->v, _mm_max_ps(v->v, lo->v));
    return r;
#endif
}

// Position as a fraction of the padded world bounds, the two velocity vectors clamped to the
// +-127 bounds, then everything quantised. Shared by both packers up to the message offsets.
// FUNCTION: 0x00103150 ?Pack@CPoseMatrix@@ (NONMATCHING w55d analysis, no change (169): by w6a (highest reference count = lowest address) the game's order c1/c2 (0x20/0x30) > f (0x40) > asm temp (0x50) > bounds (0x60) means f and b have FEWER references in the game than ours (ours f 0x20, b 0x30 first): the game's Vec4Min/Max probably do not take f / b by address; only stack-slot layout and instruction scheduling differ: the original has c1/c2 at +0x20/+0x30, frac at +0x40, one shared asm temp at +0x50 and the bounds at +0x60 (frame 0x64) where mine puts frac +0x20, bounds +0x30, c1/c2 +0x40/+0x50, temp +0x60 (frame 0x74), and the original loads the next component before storing the previous word and does `neg` before `subss`; calls, _ftol2 conversions, flags and tail agree; tried: Vec4Max/Min helpers, ClampVec asm helper (direct operand loads now match), shared locals b/f, c1/c2 declared first, t=r2 NRVO (worse), unsigned/ushort conversion forms)
void CPoseMatrix::Pack(SCarPoseMsg *msg, char tag, const CVec4 *vel1, const CVec4 *vel2)
{
    CONV_STACK_ASM(msg);    // t4: not CONV_STACK (g17 rule 1: &msg aliases the escaped locals); whole-program 191 -> 169
    ExtractRotationBytes(this, &msg->a, &msg->b, &msg->c);
    CVec4 c1, c2;
    CVec4 lo, hi;
    lo.v = _mm_sub_ps(g_netWorldMin.v, g_netWorldMargin.v);
    hi.v = _mm_add_ps(g_netWorldMax.v, g_netWorldMargin.v);
    CVec4 b;
    b.v = _mm_add_ps(lo.v, g_boundsMargin.v);
    CVec4 f = Vec4Max(b, row[3]);
    b.v = _mm_sub_ps(hi.v, g_boundsMargin.v);
    f.v = _mm_div_ps(_mm_sub_ps(Vec4Min(b, f).v, lo.v), _mm_sub_ps(hi.v, lo.v));
    msg->pos[0] = PackFraction(f.x);
    msg->pos[1] = PackFraction(f.y);
    msg->pos[2] = PackFraction(f.z);
    c1 = ClampVec(vel1, &g_boundsMin0, &g_boundsMax0);
    c2 = ClampVec(vel2, &g_boundsMin1, &g_boundsMax1);
    msg->v[0] = PackFixed88(c1.x);
    msg->v[1] = PackFixed88(c1.y);
    msg->v[2] = PackFixed88(c1.z);
    msg->v[3] = PackFixed88(c2.x);
    msg->v[4] = PackFixed88(c2.y);
    msg->v[5] = PackFixed88(c2.z);
    msg->tag = tag;
}

// The tail the packer reads (the event flags and the two racer-mask arrays PickMaskSlot scans).
struct SPoseTailPack
{
    int                  m_00;              // racer index
    int                  m_04;              // +0x04
    int                  m_08;              // +0x08
    unsigned char        m_0C;              // +0x0C
    char                 pad0d[3];
    int                  m_10;              // +0x10 (1 / 2)
    unsigned char        m_14, m_15, m_16, m_17, m_18, m_19, m_1a;  // +0x14 flag bytes
    char                 pad1b;
    const unsigned char *m_1c;              // +0x1C
    const unsigned char *m_20;              // +0x20
};

// FUNCTION: 0x00103950 ?PackFull@CPoseMatrixFull@@ (NONMATCHING only stack-slot layout and instruction scheduling differ: the original has c1/c2 at +0x20/+0x30, frac at +0x40, one shared asm temp at +0x50 and the bounds at +0x60 (frame 0x64) where mine puts frac +0x20, bounds +0x30, c1/c2 +0x40/+0x50, temp +0x60 (frame 0x74), and the original loads the next component before storing the previous word and does `neg` before `subss`; calls, _ftol2 conversions, flags and tail agree; tried: Vec4Max/Min helpers, ClampVec asm helper (direct operand loads now match), shared locals b/f, c1/c2 declared first, t=r2 NRVO (worse), unsigned/ushort conversion forms; esc411: frame is 0x64 now, instruction count equal (417), 53 of the 100 rows are stack slots: the game puts every asm helper temp (Vec4Max, Vec4Min, both ClampVec) in ONE slot 0x50, ours gives Vec4Max's its own (0x50) and the rest 0x60, so f/b/c1/c2 shift; `{ }` blocks round the Vec4Max/Vec4Min statements (esc50_slots) = same 174; best score 174)
void CPoseMatrixFull::PackFull(SCarFullMsg *msg, const CVec4 *vel1, const CVec4 *vel2, const SByte3 *in, const SPoseTailPack *tail, unsigned short extra)
{
    CONV_STACK_ASM(msg);    // t4: as Pack 0x103150; whole-program 174 -> 152
    ExtractRotationBytes(this, &msg->rotA, &msg->rotB, &msg->rotC);
    CVec4 c1, c2;
    CVec4 lo, hi;
    lo.v = _mm_sub_ps(g_netWorldMin.v, g_netWorldMargin.v);
    hi.v = _mm_add_ps(g_netWorldMax.v, g_netWorldMargin.v);
    CVec4 b;
    b.v = _mm_add_ps(lo.v, g_boundsMargin.v);
    CVec4 f = Vec4Max(b, row[3]);
    b.v = _mm_sub_ps(hi.v, g_boundsMargin.v);
    f.v = _mm_div_ps(_mm_sub_ps(Vec4Min(b, f).v, lo.v), _mm_sub_ps(hi.v, lo.v));
    msg->pos[0] = PackFraction(f.x);
    msg->pos[1] = PackFraction(f.y);
    msg->pos[2] = PackFraction(f.z);
    c1 = ClampVec(vel1, &g_boundsMin0, &g_boundsMax0);
    c2 = ClampVec(vel2, &g_boundsMin1, &g_boundsMax1);
    msg->v[0] = PackFixed88(c1.x);
    msg->v[1] = PackFixed88(c1.y);
    msg->v[2] = PackFixed88(c1.z);
    msg->v[3] = PackFixed88(c2.x);
    msg->v[4] = PackFixed88(c2.y);
    msg->v[5] = PackFixed88(c2.z);
    msg->pad2b = 0;
    *(SByte3 *)msg->in = *in;
    msg->m_13 = (unsigned char)tail->m_04;
    msg->m_2e = (unsigned char)tail->m_08;
    msg->m_2f = tail->m_0C;
    msg->f2c = 0;
    msg->f2d = 0;
    if (tail->m_14)
        msg->f2c = 4;
    if (tail->m_15)
        msg->f2c |= 8;
    if (tail->m_16)
        msg->f2c |= 0x10;
    if (tail->m_10 == 1)
        msg->f2c |= 2;
    if (tail->m_10 == 2)
        msg->f2c |= 1;
    if (tail->m_17)
        msg->f2c |= 0x20;
    if (tail->m_18)
        msg->f2c |= 0x40;
    if (tail->m_1a)
        msg->f2c |= 0x80;
    PickMaskSlot((char *)msg, tail->m_1c, tail->m_20, tail->m_00);
    if (tail->m_19) {
        msg->f2d |= 0x80;
        msg->m_26 = extra;
        return;
    }
    msg->m_26 = extra;
}

// The trailing header and counter of the snapshot state (+0x1740 / +0x1750 of the player): cleared together
// by one inline member (f38u: that makes them ONE statement in front of the ResetBoundsAndMsg call, so the
// call's EAX argument `lea` is set up above all eight stores, as in the game).
struct SNetSnapTail
{
    CNetMsgHeader m_hdr;                    // +0x00
    int           m_count;                  // +0x10
    void Clear() { m_hdr.Reset(); m_count = 0; }
};

// The snapshot state at +0x6F8: its trailing header (+0x1048) and counter (+0x1058) are cleared,
// then the bounds and the leading header.
struct SNetPlayerSnapView
{
    char          pad0[0x6f8];
    CNetMsgHeader m_msg6f8;                 // +0x6F8
    char          pad708[0x1740 - 0x708];
    SNetSnapTail  m_tail1740;               // +0x1740
};

static __forceinline void InitSnapState(SNetPlayerSnapView *v)
{
    v->m_tail1740.Clear();
    ResetBoundsAndMsg(&v->m_msg6f8);
}

// FUNCTION: 0x000fff00 ?Func_FFF00@CNetPlayer@@QAEXHH@Z
// f38u 8 -> MATCH: the header at +0x1740 and the dword at +0x1750 are one sub-object cleared by an inline
// member (SNetSnapTail::Clear). VC sets up a register argument one STATEMENT above the call: with the
// header Reset() and the `m_1750 = 0` store as two statements the `lea eax,[esi+0x6f8]` sat between them
// (score 8 in every earlier form: arg locals, typed views, swapped stores); as one inlined statement the
// lea goes above all eight stores. History: esc368's Init() member on the +0x6F8 object put the lea first
// too, but based the stores on EAX (16).
// Constructs a player record in place (called for the eight records at session+0x9A60): clears the
// record (owner forwarded to Reset), stores `value` at +0x1654 and puts every message header slot
// into the "none" state.
void CNetPlayer::Func_FFF00(int owner, int value)
{
    char *b = (char *)this;
    m_5D4 = 0;
    Reset(owner);
    *(int *)(b + 0x1654) = value;
    InitSnapState((SNetPlayerSnapView *)this);
    ResetBoundsAndMsg((CNetMsgHeader *)(b + 0x938));
    ((CNetMsgHeader *)(b + 0xb78))->Reset();
    ((CNetMsgHeader *)(b + 0xbc0))->Reset();
    ((CNetMsgHeader *)(b + 0xbd0))->Reset();
    ((CNetMsgHeader *)(b + 0xc08))->Reset();
    ((CNetMsgHeader *)(b + 0xc1c))->Reset();
    ((CNetMsgHeader *)(b + 0xc30))->Reset();
    ((CNetMsgHeader *)(b + 0xc44))->Reset();
    ((CNetMsgHeader *)(b + 0xc58))->Reset();
    ((CNetMsgHeader *)(b + 0xc6c))->Reset();
    ((CNetMsgHeader *)(b + 0xc80))->Reset();
    ((CNetMsgHeader *)(b + 0xcd0))->Reset();
    ((CNetMsgHeader *)(b + 0xce4))->Reset();
    ((CNetMsgHeader *)(b + 0xcf8))->Reset();
    ((CNetMsgHeader *)(b + 0xd2c))->Reset();
    ((CNetMsgHeader *)(b + 0xd60))->Reset();
    ((CNetMsgHeader *)(b + 0xdd0))->Reset();
    ((CNetMsgHeader *)(b + 0xe40))->Reset();
    ((CNetMsgHeader *)(b + 0x1240))->Reset();
    ((CNetMsgHeader *)(b + 0x1640))->Reset();
    *(float *)(b + 0x4d7c) = 0.0f;
}

// Raw views for the send step below (the flow car and the local slot car are only partly known).
// (A macro: a __forceinline template accessor is not expanded under inline_depth(0) below.)
#define NRAW(T, p, off) (*(T *)((char *)(p) + (off)))

#pragma inline_depth(0)     // CVec4::operator= (0x116A0) and FindFreeSlot stay calls here, as in the game
// FUNCTION: 0x001020A0 ?Func_1020A0@CNetPlayer@@ (NONMATCHING w55d 313 -> 309 (`int count = 0;` before the else arm's PackFull: the game's `xor ebx,ebx` sits right before that call); the game builds the PackFull argument pushes ONCE before the gate branch (`test al,al` early, `je` between the pushes, the !gate arm jumps to its own `call 0x103950`, the else arm falls through `xor ebx,ebx; call`), ours repeats the pushes in each arm: calling PackFull once before the if = 338, the count first = 309; left: this=EDI / car=EBX (ours EBX / EDI: `this` has the higher use count in ours: 14 reads against the car's 9; msg = this + 0x6F8 is ESI), frame 0xC4 (separate pos/rec/GetRec temps) vs 0xB4; structure, calls, jump table and operator= out-of-line copies agree; differs in registers (game: this=EDI, slot car=EBX, msg=ESI loaded late; ours this=EBX, car=EDI, msg=ESI at entry), frame 0xC4 vs 0xB4 (the game keeps pos/rec/pos2/rec2 and two GetRec temps in separate slots), tail-store schedule and the PushRec argument set-up order; tried: operator= vs .v copies, inline_depth(0) with raw-offset macros (template accessors become calls under it), NetRaw template)
// Builds and queues the local car's pose message (this on the stack, ret 4): when the lobby clock
// runs, the player is a live local and the send stamp is due, packs the slot car's state into the
// 0x30-byte message at +0x6F8 (PackFull) and, while the send-rate gate allows, appends one 0x16-byte
// record per flow car that belongs to the free session slot (and per car it tows); then posts the
// message with the record count folded into its length and resets the input tables.
void CNetPlayer::Func_1020A0()
{
    char *b = (char *)this;
    if (!m_5D4 || b[0x5d5])
        return;
    if (g_netClockBase == -1)
        return;
    CSlotCar *car = g_slotCars[*(signed char *)((char *)&g_raceState + 0x1a08)].car;
    if (!car)
        return;
    unsigned stamp;
    if (!Func_101FA0(&stamp))
        return;
    if (((CTaskMode *)*(void **)((char *)g_session + 0x1b8))->ReplayType() == 3)
        return;
    CVec4 pos;
    pos.v = car->velocity.v;
    SRec16 recSrc = ((SObjD0 *)car)->GetRec();
    CVec4 rec;
    rec = *(CVec4 *)&recSrc;
    int extra = stamp;
    if ((unsigned short)extra == 0xffff)
        extra = 0;
    bool gate = false;
    if (NRAW(unsigned char, car, 0x210))
        gate = Func_101E10(this);
    SPoseTailPack tail;
    switch (((CTaskMode *)*(void **)((char *)g_session + 0x1b8))->ReplayType()) {
    case 0:
    case 3:
    case 4:
    case 5:
        tail.m_04 = (int)(NRAW(float, &g_raceState, 0x1710) * 255.0f);
        tail.m_08 = 0;
        break;
    case 2:
        tail.m_04 = (int)(NRAW(float, &g_raceState, 0x1710) * 255.0f);
        tail.m_08 = 0;
        if (NRAW(unsigned char, &g_raceState, 0x11be))
            tail.m_08 = 1;
        if (NRAW(unsigned char, &g_raceState, 0x11bd))
            tail.m_08 |= 2;
        break;
    }
    tail.m_14 = NRAW(unsigned char, car, 0x210);
    tail.m_10 = NRAW(int, car, 0x1524);
    tail.m_16 = NRAW(unsigned char, car, 0x1446);
    tail.m_15 = NRAW(unsigned char, car, 0x1528);
    tail.m_0C = b[0x4d9c];
    tail.m_17 = b[0x4d99];
    tail.m_18 = b[0x4d9a];
    tail.m_19 = b[0x4d9b];
    tail.m_1a = NRAW(unsigned char, &g_raceState, 0x19f4) == 0;
    tail.m_1c = (const unsigned char *)(b + 0x4d8d);
    tail.m_20 = (const unsigned char *)(b + 0x4d93);
    tail.m_00 = NRAW(signed char, m_race, 0x19bc);
    CNetRecQueue *msg = (CNetRecQueue *)(b + 0x6f8);
    int len;
    if (!gate) {
        ((CPoseMatrixFull *)((char *)&g_raceState + 0x5c))->PackFull((SCarFullMsg *)msg, &pos, &rec, (SByte3 *)((char *)&g_raceState + 0x24c0), &tail, (unsigned short)extra);
        PostMsg08((CNetMsgHeader *)msg);
        len = 0x30;
    } else {
        int count = 0;
        ((CPoseMatrixFull *)((char *)&g_raceState + 0x5c))->PackFull((SCarFullMsg *)msg, &pos, &rec, (SByte3 *)((char *)&g_raceState + 0x24c0), &tail, (unsigned short)extra);
        int cap = g_game.IsShowingReplay() ? 0x18 : 8;
        int n = g_hudCarCount;
        for (int i = 0; i < n; i++) {
            CFlowCar *fc = g_flowCars[i];
            CNetSession *session = *(CNetSession **)((char *)this + 0x0c);
            if (NRAW(signed char, fc, 0x242b) != session->FindFreeSlot())
                continue;
            pos.v = NRAW(CVec4, fc, 0xb0).v;
            SRec16 rs = ((SObjD0 *)fc)->GetRec();
            rec = *(CVec4 *)&rs;
            unsigned char tag = NRAW(unsigned char, fc, 0x2429);
            int tick = NRAW(int, fc, 0x204);
            if (count >= cap)
                break;
            if (NRAW(unsigned char, fc, 0x2428))
                continue;
            CFlowCar *tow = NRAW(CFlowCar *, fc, 0x2424);
            if (tow) {
                CVec4 pos2;
                pos2.v = NRAW(CVec4, tow, 0xb0).v;
                SRec16 rs2 = ((SObjD0 *)tow)->GetRec();
                CVec4 rec2;
                rec2 = *(CVec4 *)&rs2;
                if (count + 1 >= cap)
                    break;
                msg->Push((const SRec16 *)&pos2, (const SRec16 *)&rec2, NRAW(unsigned char, tow, 0x2429), NRAW(int, tow, 0x204));
                count++;
            }
            msg->Push((const SRec16 *)&pos, (const SRec16 *)&rec, tag, tick);
            count++;
        }
        PostMsg08((CNetMsgHeader *)msg);
        len = count * 0x16 + 0x30;
    }
    Func_1027C0();
    Func_1B73F0(8, len);
}
#pragma inline_depth()
