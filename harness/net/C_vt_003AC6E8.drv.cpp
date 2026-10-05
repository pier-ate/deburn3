// Harness driver for src/net/C_vt_003AC6E8.cpp.
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "net/netvoice.h"
#include "net/voip_standins.h"
#include "vehicle/crashprops.h"
#include <string.h>
#include "core/vec4.h"
#include "core/matrix.h"
#include "audio/trackaudio.h"
#include "vehicle/vehiclesim.h"
#include "game/racers.h"
#include "cg1/netclock.h"
#include "cg1/peerjoin.h"
#include "traffic/trafficcar.h"
#include "world/trafficnet.h"
#include "vehicle/entitytable.h"
#include "hud/racestate.h"

struct SRec16 { int a, b, c, d; };
struct SObjD0 { char pad[0xd0]; SRec16 rec; SRec16 GetRec() const; };
bool IsStampNewer(const char *obj, unsigned short stamp);
unsigned short NetClockSinceBase();
void PostMsg08(CNetMsgHeader *m);
void PostMsg0A(CNetMsgHeader *m);
void __fastcall SendPlayerList(int unused, CNetPlayer *p);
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
    virtual bool Vfn00(const char *addr, int a28, int a4, int playerId, struct CNetRaceState *race);
    virtual void Reset();
    virtual char *Vfn02();
    int  m_04, m_id;
    char pad0c[8];
    char m_addr[16];
    int  m_24, m_28;
};
CNetPlayerVt g_vtKeep;      // keeps the vtable (and Reset) alive

// 0xFF090.. new targets
CVec4 AbsVec(const CVec4 &a);
struct SMat4 { CVec4 r[4]; };
struct SMatHolder { char pad[0x70]; SMat4 m_cur; char pad_b0[0x204 - 0xb0]; SMat4 *m_master; };
void SetMasterMatrix(const SMat4 *src, SMatHolder *h);
struct SMatPair { SMat4 a; SMat4 b; CVec4 z[3]; unsigned char m_b0; unsigned char m_b1; void Init(); SMatPair &operator=(const SMatPair &o); };
struct SRingEntry { char data[0x26]; unsigned short m_stamp; char rest[0x240 - 0x28]; };
struct SEntryRing { char pad[0x5dc]; int m_5dc; char pad5e0[0x176c - 0x5e0]; SRingEntry m_e[16]; int m_count; void Push(const SRingEntry *e); SRingEntry *FindAndPrune(unsigned short stamp); };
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
float AngleBetween(const CVec4 *a, const CVec4 *b);
void MatrixAxisAngle(CVec4 *axis, float *angle, CVec4 *pos, CMatrix *m);

// 0xFF830 (not decompiled): stand-in, hidden result slot + three args + angle pointer on the stack, cdecl.
CMatrix MatrixSlerp(const CMatrix &a, const CMatrix &b, float t, float *angleOut)
{
    CMatrix r;
    r.row[0].v = a.row[0].v;
    r.row[1].v = b.row[1].v;
    r.row[2].v = a.row[2].v;
    r.row[3].v = b.row[3].v;
    g_escape = angleOut;
    g_sink = (int)t;
    g_fp();
    return r;
}
PIN_FUNC(MatrixSlerp);
void Func_FFDD0(int n, CMatrix *dst, const CMatrix *a, CVec4 *out, const CMatrix *src);

// 0x103660 callees (not decompiled)
CVec4 g_netWorldMin, g_netWorldMax;  // g_netWorldMargin: defined in src/net/C_vt_003AC6E8.cpp (tools/datadefs.py)
static volatile float g_fa, g_fb, g_fc;
float g_netAngleScale;      // 0x5A3964

// 0x101E10 callees: CRT ceil (0x243373, non-LTCG), IsShowingReplay (0x17310), globals.
#include <math.h>
#include "game/raceobj.h"
#include "race/flowrecord.h"
bool __stdcall Func_101E10(CNetPlayer *p);
static volatile double g_ceilBox;
extern "C" double __cdecl ceil(double x) { g_ceilBox = x; g_fp(); return g_ceilBox; }
void *volatile g_pinCeil = (void *)(double (__cdecl *)(double))&ceil;
CRaceObj g_race;
void *volatile harness_escape_race197[] = {&g_race};
int g_numFlowCars;
CFlowCar *g_flowCars[64];
bool CRaceObj::IsShowingReplay() { g_escape = this; g_fp(); return g_sink != 0; }

// 0xFBE60 SeqDiff (net_009.cpp, matching): the real body.
unsigned short SeqDiff(unsigned short a, unsigned short b, unsigned short window)
{
    if (a < window && b > (unsigned short)(0xFFFF - window))
        return a - b + 0xFFFF;
    return a - b;
}

// 0x100950 (this=ESI), 0x101790 (e=EAX, p=ECX), 0x1019B0 (stdcall, p on the stack): not decompiled.
// Func_100950 is now defined in src (p223_net).
// Func_101790 is now defined in src (p231_net).
void __stdcall Func_1019B0(CNetPlayer *p)
{
    CONV_STACK(p);
    g_escape = p;
    g_fp();
}

// 0x486E0 SinCosVec2: hidden result slot in EAX, two float args on the stack, cdecl (not LTCG-visible here).
CVec4 SinCosVec2(float a, float b)
{
    CVec4 r;
    r.x = Sin(a);
    r.y = Cos(a);
    r.z = Sin(b);
    r.w = Cos(b);
    return r;
}
void Orthonormalise(CMatrix *m)
{
    g_fp();
    m->row[0].x = 1.0f;
    m->row[1].y = 1.0f;
    m->row[2].z = 1.0f;
}
struct SCarPoseMsg { unsigned char a, b, c; char tag; unsigned short pos[3]; unsigned short v[6]; };
struct CPoseMatrix : CMatrix { bool Unpack(char *tag, float *out2, float *out1, const SCarPoseMsg *msg); };
// 0x101120 callees: 0x103FB0 (this=EAX matrix, msg=EDI, 5 stack args, ret 0x14), 0x102810 (stdcall), g_session.
struct SNetCarInput { char pad00[2]; unsigned char m_flags; unsigned char m_23; char pad04; unsigned char m_25, m_26; char pad07; int m_28; char pad0c[4]; };
struct SPoseTail { int m_00; int m_04; unsigned char m_08; char pad09[0x10 - 0x09]; int m_10; char pad14[1]; unsigned char m_15, m_16; char pad17[0x20 - 0x17]; };
struct CPoseMatrixFull : CMatrix
{
    void UnpackFull(const struct SCarPoseMsg *msg, CVec4 *a, CVec4 *b, SNetCarInput *in, SPoseTail *tail, int *extra);
};
char g_sessionStorage197[0x1c8];
CSnapSession *g_session = (CSnapSession *)g_sessionStorage197;
void *volatile g_escSession[] = { &g_session };
void CPoseMatrixFull::UnpackFull(const SCarPoseMsg *msg, CVec4 *a, CVec4 *b, SNetCarInput *in, SPoseTail *tail, int *extra)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(in); CONV_STACK(tail); CONV_STACK(extra);
    ALIGN_NEED();
    g_escape = this;
    int acc = 0;
    g_fp();
    acc += msg->a;
    acc += msg->b;
    acc += msg->c;
    acc += msg->tag;
    g_sink = acc;
    tail->m_04 = acc;
    tail->m_08 = msg->tag;
    tail->m_10 = acc;
    tail->m_15 = (unsigned char)acc;
    tail->m_16 = (unsigned char)acc;
    in->m_flags = (unsigned char)acc;
    *extra = acc;
    g_escape = a; g_escape = b;
}
void __stdcall DealWithShuntsAndSlams(CNetPlayer *p, SPoseTail *tail)
{
    CONV_STACK(p); CONV_STACK(tail);
    g_escape = p; g_escape = tail;
    g_fp();
}


// no direct callers: address-taken
void (*volatile g_clr)(CNetPlayer *) = ClearPlayerFlag4B0;

// p4_net targets
bool __stdcall AllPeersReady(CNetPlayer *p);
struct SSampleRing { char pad[0x5e0]; int m_avg; int m_idx; int m_ring[64]; void Add(int now, int last); };
int g_sampleRingSize = 30;
int g_netStampLead = 4;
float g_audioTime;
void *volatile harness_escape_audio[] = {&g_audioTime};
void __stdcall PickMaskSlot(char *msg, const unsigned char *a, const unsigned char *b, int idx);
void ResetBoundsAndMsg(CNetMsgHeader *m);
void MatrixToQuatAxis(CVec4 *out, const float *m);
CVec4 g_boundsMargin;  // g_boundsMax0: defined in src/net/C_vt_003AC6E8.cpp (tools/datadefs.py)  // g_boundsMax1: defined in src/net/C_vt_003AC6E8.cpp (tools/datadefs.py)  // g_boundsMin0: defined in src/net/C_vt_003AC6E8.cpp (tools/datadefs.py)  // g_boundsMin1: defined in src/net/C_vt_003AC6E8.cpp (tools/datadefs.py)
int g_420C18;
CRaceState g_raceState;
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
// 0x1B8650 CNetSession::FindPlayerSlot: this=ECX, id=EDI; the real body (a leaf).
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


// 0x1B7160 NetPlayerAddSlot (online_001, matching): the real body (player=EAX, in=ECX, out=EDX, ret 0x14).
void __stdcall NetPlayerAddSlot(CNetPlayer *player, int id, CNetMsgHeader *in, CNetMsgHeader *out,
                                int size, int a, int b, int c)
{
    CONV_STACK(id); CONV_STACK(size); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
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
// Handler addresses installed by RegisterMessages (only their addresses matter).
struct CNetMsgBlocks; struct CNetMsgData; struct CNetMsgPeers;
static int g_hd[12];
void JoinPacketCallback(SJoinPacket *, int, CPeerJoin *) { g_hd[0]++; g_fp(); }
void HandleHello(CNetMsgHeader *, int, CNetSession *) { g_hd[1]++; g_fp(); }
void HandleBlocks(CNetMsgBlocks *, int, CNetSession *) { g_hd[2]++; g_fp(); }
void HandleStamp(int, CNetMsgHeader *, CNetSession *) { g_hd[3]++; g_fp(); }
void HandleSnapBlock(CNetMsgData *, int, CNetSession *) { g_hd[4]++; g_fp(); }
void HandleMark(int, CNetMsgHeader *, CNetSession *) { g_hd[5]++; g_fp(); }
void HandlePeerList(CNetMsgPeers *, int, CNetSession *) { g_hd[6]++; g_fp(); }
void HandleModeStamp(int, CNetMsgHeader *, CNetSession *) { g_hd[7]++; g_fp(); }
void HandleModeValue(CNetMsgHeader *, int, CNetSession *) { g_hd[8]++; g_fp(); }
void HandleJoinInfo(CNetMsgHeader *, int, CNetSession *) { g_hd[9]++; g_fp(); }
void HandleFE100(CNetMsgHeader *, int, CNetSession *) { g_hd[10]++; g_fp(); }
void HandleFD7D0(CNetMsgHeader *, int, CNetSession *) { g_hd[11]++; g_fp(); }
void NullFunction() {}
extern "C" int __cdecl sscanf(const char *s, const char *f, ...) { g_escape = s; g_escape = f; g_fp(); return g_sink; }
PIN_FUNC(sscanf);

CTrafficDriver g_trafficDrivers[8];
CTrafficWorld g_trafficWorld;
CCarMgr g_carMgr;
void *volatile harness_escape_pose[] = {&g_trafficDrivers, &g_trafficWorld, &g_carMgr};
void __stdcall ApplyCarPose(int n, CNetPlayer *p, SRingEntry *e);
// 0x114910 (online/vehicle surfaces; this=ECX, six stack args, ret 0x18): stand-in.
void CEntityTable::Func_114910(CEntitySlot *other, int racerPoolSlot, int racerSlot, int a, int b, int c)
{
    CONV_STACK(other); CONV_STACK(racerPoolSlot); CONV_STACK(racerSlot); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    g_escape = other;
    g_sink = racerPoolSlot + racerSlot + a + b + c;
    g_fp();
}
typedef void (CEntityTable::*PFN_114910)(CEntitySlot *, int, int, int, int, int);
PIN_METHOD(CEntityTable, Func_114910, PFN_114910);
char g_64ACE8[16];      // 0x0064ACE8
// 0x10EC10 (src/vehicle/crashprops.cpp, matching): vel=EAX, this=EBX, three stack args, ret 0xc.
static int g_cpA, g_cpB, g_cpN;
static int g_cpArr[8];
void SCrashCar::Func_10EC10(const CPartVec3 *vel, int unused, float limit, bool noNet)
{
    CONV_STACK(unused); CONV_STACK(limit); CONV_STACK(noNet);
    g_cpA = (int)vel;
    g_fp();
    int *p = g_cpArr;
    for (int n = g_cpN; n; n--, p++) {
        g_fp();
        *p = n;
    }
    g_cpB = m_2429;
    g_cpA = (int)m_towed + m_2428 + (int)unused + noNet + (int)limit;
}
struct CMsgHolder { char pad[0xbc0]; CNetMsgHeader msg; };

// esc10: the CVec4 temporaries live in their own helper so HarnessEntry stays unaligned (R7a/R7d).
static __declspec(noinline) void AlignedCalls(char *obj, CNetPlayer *p)
{
    CVec4 va = AbsVec(*(CVec4 *)obj);
    g_sink += (int)va.x;
    g_sink += (int)AngleBetween((CVec4 *)obj, (CVec4 *)(obj + 16));
    g_sink += (int)ClampedDot(va, *(CVec4 *)(obj + 16));
    ((CVehicle *)p)->SetVelocity(*(CVec4 *)obj);
    g_sink += AllPeersReady(p);
}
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
    p->Func_101790((SRingEntry *)h);
    p->Func_1012B0(m, s);
    p->Func_100440();
    g_sink += ((CNetPlayerVt *)p)->CNetPlayerVt::Vfn00((const char *)m, s, *(int *)(obj + 4), *(int *)(obj + 8), (CNetRaceState *)h);
    p->RegisterMessages();
    p->Func_100950();
    ApplyCarPose(s, p, (SRingEntry *)h);
    MatrixAxisAngle((CVec4 *)h, (float *)(obj + 0x80), (CVec4 *)(obj + 0x40), (CMatrix *)obj);
    g_sink += ((CPoseMatrix *)obj)->Unpack((char *)p, (float *)(obj + 0x100), (float *)h, (SCarPoseMsg *)m);
    p->Func_100BB0(s);
    p->Func_101C90();
    g_sink += Func_101E10(p);
    p->Func_101120((SCarPoseMsg *)m);
    for (int i = 0; i < g_netSession.m_numPlayers; i++)
        if (g_netSession.m_players[i])
            SendPlayerList(0, g_netSession.m_players[i]);
    g_sink += p->SendSnapshotStep(&g_snapshot, g_snapshot.data);
    Func_FFDD0(*(int *)(obj + 8), (CMatrix *)p, (CMatrix *)h, (CVec4 *)m, (CMatrix *)obj);
    p->Func_1002F0();
    SRec16 r1 = r, r2 = r;
    PushRec(&r1, &r2, (CNetRecQueue *)obj, ((unsigned char *)obj)[0x2429], *(int *)(obj + 0x204));
    PushRec(&r1, &r2, (CNetRecQueue *)obj, 0, *(int *)(obj + 0x208));
    AlignedCalls(obj, p);
    SetMasterMatrix((SMat4 *)obj, (SMatHolder *)p);
    ((SMatPair *)obj)->Init();
    SEntryRing *ring = (SEntryRing *)obj;
    ring->Push((SRingEntry *)p);
    RemoveEntry((SRingEntry *)h, ring);
    g_sink += ring->m_count;
    g_sink += (int)ring->FindAndPrune(s);
    SPeerMsg msg;
    PackPeer(&msg, (SPeerRec *)obj);
    UnpackPeer(&msg, (SPeerRec *)obj);
    ((CNetMsgBlob *)m)->Post(s, obj, *(int *)(obj + 4));
    *(SMatPair *)obj = *(SMatPair *)(obj + 0x100);
    ((SSampleRing *)obj)->Add(s, *(unsigned short *)(obj + 0x95e));
    PickMaskSlot(obj, (unsigned char *)p, (unsigned char *)h, *(int *)(obj + 8));
    ResetBoundsAndMsg(m);
    MatrixToQuatAxis((CVec4 *)obj, (float *)p);
    unsigned stamp;
    if (p->Func_101FA0(&stamp))
        g_sink += stamp;
}
