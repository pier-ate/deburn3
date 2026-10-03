// Harness driver for src/net/C_vt_003AC6E8.cpp.
#include "common/pin.h"
#include "core/conv.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "net/netvoice.h"
#include "net/voip_standins.h"
#include <string.h>
#include "core/vec4.h"
#include "audio/trackaudio.h"

struct SRec16 { int a, b, c, d; };
struct SObjD0 { char pad[0xd0]; SRec16 rec; SRec16 GetRec() const; };
bool IsStampNewer(const char *obj, unsigned short stamp);
unsigned short NetClockSinceBase();
void PostMsg08(CNetMsgHeader *m);
void PostMsg0A(CNetMsgHeader *m);
void PostSnapshotMsg(CNetMsgHeader *m, const CSnapshotBuffer *snap);
void ClearPlayerFlag4B0(CNetPlayer *p);

int g_netClock;
int g_netClockBase;
bool g_fe_5A375A;
CSnapshotBuffer g_snapshot;
volatile int g_sink;
CNetComms g_netComms;
static void (*volatile g_fp)();

// 0x1B7380 (this=EDI; online_001): clobbers like the real one.
void CNetPlayer::Func_1B7380()
{
    for (int i = 0; i < m_numMsgSlots; i++) {
        g_fp();
        g_sink += i + id;
        m_inSlots[i].state = 0;
    }
    g_sink = (int)this;
}

// CRT (non-LTCG): escape pointers, clobber.
const void *volatile g_escape;
extern "C" char *strncpy(char *d, const char *s, size_t n) { g_escape = d; g_escape = s; g_fp(); d[0] = s[n]; return d; }
PIN_FUNC(strncpy);

struct CNetRecQueue
{
    char pad[0x2b]; unsigned char m_count; char pad2c[4]; char m_recs[0x18][0x16];
};
void __fastcall PushRec(const SRec16 *c, const SRec16 *d, CNetRecQueue *q, int a, int b);
// 0x103150: eax = b, four stack args, ret 0x10
void __stdcall BuildQueueRec(int b, char *rec, int a, const SRec16 *d, const SRec16 *c)
{
    CONV_STACK(rec); CONV_STACK(a); CONV_STACK(d); CONV_STACK(c);
    g_sink = b;
    g_escape = rec; g_escape = d; g_escape = c;
    g_fp();
    g_sink += a;
}

class CNetPlayerVt
{
public:
    virtual void Vfn00();
    virtual void Reset();
    int  m_04, m_id;
    char pad0c[8];
    char m_addr[16];
    int  m_24, m_28;
};
void CNetPlayerVt::Vfn00() {}
CNetPlayerVt g_vtKeep;      // keeps the vtable (and Reset) alive

// 0xFF090.. new targets
CVec4 AbsVec(const CVec4 &a);
struct SMat4 { CVec4 r[4]; };
struct SMatHolder { char pad[0x70]; SMat4 m_cur; char pad_b0[0x204 - 0xb0]; SMat4 *m_master; };
void SetMasterMatrix(const SMat4 *src, SMatHolder *h);
struct SMatPair { SMat4 a; SMat4 b; CVec4 z[3]; unsigned char m_b0; unsigned char m_b1; void Init(); };
struct SRingEntry { char data[0x26]; unsigned short m_stamp; char rest[0x240 - 0x28]; };
struct SEntryRing { char pad[0x5dc]; int m_5dc; char pad5e0[0x176c - 0x5e0]; SRingEntry m_e[16]; int m_count; void Push(const SRingEntry *e); };
void RemoveEntry(SRingEntry *e, SEntryRing *r);
struct SPeerRec { char pad[0xa3]; };
struct SPeerMsg { char pad[0x30]; };
void PackPeer(SPeerMsg *m, const SPeerRec *r);
void UnpackPeer(const SPeerMsg *m, SPeerRec *r);
struct CNetMsgBlob : CNetMsgHeader { unsigned size; int m_14; char data[1]; void Post(unsigned n, const void *src, int v); };

// NormaliseLook (0x40AE0, matched in water.cpp; ret 4): stand-in
void __stdcall NormaliseLook(struct CMatrix *m) { CONV_STACK(m); g_escape = m; g_fp(); }
PIN_FUNC(NormaliseLook);
CVec4 g_vecOrigin;
const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));
float ClampedDot(const CVec4 &a, const CVec4 &b);

// no direct callers: address-taken
void (*volatile g_clr)(CNetPlayer *) = ClearPlayerFlag4B0;

struct CMsgHolder { char pad[0xbc0]; CNetMsgHeader msg; };

extern "C" __declspec(dllexport) void HarnessEntry(char *obj, CNetPlayer *p, CMsgHolder *h, CNetMsgHeader *m, unsigned short s)
{
    SRec16 r = ((SObjD0 *)obj)->GetRec();
    g_sink = r.a + r.b + r.c + r.d;
    if (IsStampNewer((char *)p, s))
        g_sink++;
    g_sink += NetClockSinceBase();
    PostMsg08(m);
    PostMsg0A(&h->msg);
    PostSnapshotMsg(m, &g_snapshot);
    p->Func_1027C0();
    SRec16 r1 = r, r2 = r;
    PushRec(&r1, &r2, (CNetRecQueue *)obj, ((unsigned char *)obj)[0x2429], *(int *)(obj + 0x204));
    PushRec(&r1, &r2, (CNetRecQueue *)obj, 0, *(int *)(obj + 0x208));
    CVec4 va = AbsVec(*(CVec4 *)obj);
    g_sink += (int)va.x;
    g_sink += (int)ClampedDot(va, *(CVec4 *)(obj + 16));
    SetMasterMatrix((SMat4 *)obj, (SMatHolder *)p);
    ((SMatPair *)obj)->Init();
    SEntryRing *ring = (SEntryRing *)obj;
    ring->Push((SRingEntry *)p);
    RemoveEntry((SRingEntry *)h, ring);
    g_sink += ring->m_count;
    SPeerMsg msg;
    PackPeer(&msg, (SPeerRec *)obj);
    UnpackPeer(&msg, (SPeerRec *)obj);
    ((CNetMsgBlob *)m)->Post(s, obj, *(int *)(obj + 4));
}
