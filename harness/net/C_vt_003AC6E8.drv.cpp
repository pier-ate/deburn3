// Harness driver for src/net/C_vt_003AC6E8.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "core/rdataconst.h"
extern const float g_k39A34C = 10240.0f;
extern const float g_k39BF24 = 3.14159274f;
extern const float g_k3A7ED8 = 0.01f;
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

// 0x1B6DB0 CNetPlayer::Reset (online_001.cpp, matching): the real body (this=ESI, owner=EAX).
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

struct CNetRecQueue
{
    char pad[0x2b]; unsigned char m_count; char pad2c[4]; char m_recs[0x18][0x16];
    void Push(const SRec16 *d, const SRec16 *c, unsigned char a, int b);     // 0x103F50
};
// ExtractRotationBytes (0x102CA0) is now defined in src (p437_mix).
float g_netAngleToByte;     // 0x5A3900

class CB3NetworkPlayer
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
CB3NetworkPlayer g_vtKeep;      // keeps the vtable (and Reset) alive

// 0xFF090.. new targets
CVec4 AbsVec(const CVec4 &a);
struct SMat4 { CVec4 r[4]; };
struct SMatHolder { char pad[0x70]; SMat4 m_cur; char pad_b0[0x204 - 0xb0]; SMat4 *m_master; };
void SetMasterMatrix(SMatHolder *h, const SMat4 *src);
struct SMatPair { SMat4 a; SMat4 b; CVec4 z[3]; unsigned char m_b0; unsigned char m_b1; void Init(); SMatPair &operator=(const SMatPair &o); };
struct SRingEntry { char data[0x26]; unsigned short m_stamp; char rest[0x240 - 0x28]; };
struct SEntryRing { char pad[0x5dc]; int m_5dc; char pad5e0[0x176c - 0x5e0]; SRingEntry m_e[16]; int m_count; void Push(const SRingEntry *e); SRingEntry *FindAndPrune(unsigned short stamp); };
void RemoveEntry(SEntryRing *r, SRingEntry *e);
struct SPeerRec { char pad[0xa3]; };
struct SPeerMsg { char pad[0x30]; };
void PackPeer(SPeerMsg *m, const SPeerRec *r);
void UnpackPeer(const SPeerMsg *m, SPeerRec *r);
struct CNetMsgBlob : CNetMsgHeader { unsigned size; int m_14; char data[1]; void Post(unsigned n, const void *src, int v); };

// NormaliseLook (0x40AE0, matched in water.cpp; ret 4): stand-in
#include "render/normaliselook_real.h"     // esc186: the real leaf body (was g_fp)
CVec4 g_vecOrigin;
const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));
float ClampedDotR(const CVec4 &b, const CVec4 &a);
float AngleBetween(const CVec4 *a, const CVec4 *b);
void MatrixAxisAngle(CMatrix *m, CVec4 *axis, float *angle, CVec4 *pos);

// MatrixSlerp (0xFF830) is now defined in src (p269_net).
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
CB3Game g_game;
void *volatile harness_escape_race197[] = {&g_game};
int g_hudCarCount;
int *volatile g_drvEscCarCount = &g_hudCarCount;    // i5s: written by game code outside this module (0x1020A0 keeps its count in a slot)
CFlowCar *g_flowCars[64];
bool CB3Game::IsShowingReplay() { g_escape = this; g_fp(); return g_sink != 0; }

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

// 0x486E0 SinCosVec2: hidden result slot in EAX, two float args on the stack, cdecl (not LTCG-visible here).
extern inline __declspec(noinline) CVec4 SinCosVec2(float a, float b)    // esc516: COMDAT, as in src
{
    CVec4 r;
    r.x = Sin(a);
    r.y = Cos(a);
    r.z = Sin(b);
    r.w = Cos(b);
    return r;
}
struct SCarPoseMsg { unsigned char a, b, c; char tag; unsigned short pos[3]; unsigned short v[6]; };
struct CPoseMatrix : CMatrix { bool Unpack(const SCarPoseMsg *msg, char *tag, float *out1, float *out2); };
// 0x101120 callees: 0x103FB0 (this=EAX matrix, msg=EDI, 5 stack args, ret 0x14), 0x102810 (stdcall), g_session.
struct SNetCarInput { char pad00[2]; unsigned char m_flags; unsigned char m_23; char pad04; unsigned char m_25, m_26; char pad07; int m_28; char pad0c[4]; };
struct SPoseTail { int m_00; int m_04; unsigned char m_08; char pad09[0x10 - 0x09]; int m_10; char pad14[1]; unsigned char m_15, m_16; char pad17[0x20 - 0x17]; };
struct CPoseMatrixFull : CMatrix
{
    bool UnpackFull(const struct SCarPoseMsg *msg, CVec4 *a, CVec4 *b, SNetCarInput *in, SPoseTail *tail, int *extra);
    void PackFull(struct SCarFullMsg *msg, const CVec4 *vel1, const CVec4 *vel2, const struct SByte3 *in, const struct SPoseTailPack *tail, unsigned short extra);
};
char g_sessionStorage197[0x1c8];
CSnapSession *g_session = (CSnapSession *)g_sessionStorage197;
void *volatile g_escSession[] = { &g_session };
// DealWithShuntsAndSlams (0x102810) is now defined in src (p269_net).


// no direct callers: address-taken
void (*volatile g_clr)(CNetPlayer *) = ClearPlayerFlag4B0;

// p4_net targets
bool __stdcall AllPeersReady(CNetPlayer *p);
struct SSampleRing { char pad[0x5e0]; int m_avg; int m_idx; int m_ring[64]; void Add(unsigned short now, unsigned short last); };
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
struct CNetMsgJoin;
void HandleJoinInfo(CNetMsgJoin *, int, CNetSession *) { g_hd[9]++; g_fp(); }
void NullFunction() {}
struct CSnapHeader;
CSnapHeader *g_snapshotInHeader;                // 0x004D5144, read by HandleFE100
void *volatile harness_escape_snapheader[] = { &g_snapshotInHeader };
extern "C" int __cdecl sscanf(const char *s, const char *f, ...) { g_escape = s; g_escape = f; g_fp(); return g_sink; }
PIN_FUNC(sscanf);

CB3TrafficVehicle g_trafficDrivers[8];
CB3TrafficSystem g_trafficSystem;
CCarMgr g_carMgr;
void *volatile harness_escape_pose[] = {&g_trafficDrivers, &g_trafficSystem, &g_carMgr};
void __stdcall ApplyCarPose(int n, CNetPlayer *p, SRingEntry *e);
// 0x114910 (online/vehicle surfaces; this=ECX, six stack args, ret 0x18): stand-in.
void CEntityTable::Func_114910(CEntitySlot *other, int racerPoolSlot, int racerSlot, int a, int b, int c)
{
    CONV_STACK(other); CONV_STACK(racerPoolSlot); CONV_STACK(racerSlot); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    g_escape = other;
    g_sink = racerPoolSlot + racerSlot + a + b + c + (int)this;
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
    g_sink += (int)ClampedDotR(*(CVec4 *)(obj + 16), va);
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
    g_sink += ((CB3NetworkPlayer *)p)->CB3NetworkPlayer::Vfn00((const char *)m, s, *(int *)(obj + 4), *(int *)(obj + 8), (CNetRaceState *)h);
    p->RegisterMessages();
    p->Func_100950();
    ApplyCarPose(s, p, (SRingEntry *)h);
    MatrixAxisAngle((CMatrix *)obj, (CVec4 *)h, (float *)(obj + 0x80), (CVec4 *)(obj + 0x40));
    g_sink += ((CPoseMatrix *)obj)->Unpack((SCarPoseMsg *)m, (char *)p, (float *)h, (float *)(obj + 0x100));
    p->Func_101C90();
    g_sink += Func_101E10(p);
    p->Func_101120((SCarPoseMsg *)m);
    for (int i = 0; i < g_netSession.m_numPlayers; i++)
        if (g_netSession.m_players[i])
            SendPlayerList(0, g_netSession.m_players[i]);
    g_sink += p->SendSnapshotStep(&g_snapshot, g_snapshot.data);
    Func_FFDD0(*(int *)(obj + 8), (CMatrix *)p, (CMatrix *)h, (CVec4 *)m, (CMatrix *)obj);
    p->Func_1002F0();
    p->Func_FFF00(s, *(int *)(obj + 0x10));
    ((CPoseMatrixFull *)obj)->PackFull((SCarFullMsg *)m, (CVec4 *)h, (CVec4 *)(obj + 0x100), (SByte3 *)(obj + 0x200), (SPoseTailPack *)p, s);
    SRec16 r1 = r, r2 = r;
    ((CNetRecQueue *)obj)->Push(&r2, &r1, ((unsigned char *)obj)[0x2429], *(int *)(obj + 0x204));
    ((CNetRecQueue *)obj)->Push(&r2, &r1, 0, *(int *)(obj + 0x208));
    AlignedCalls(obj, p);
    SetMasterMatrix((SMatHolder *)p, (SMat4 *)obj);
    ((SMatPair *)obj)->Init();
    SEntryRing *ring = (SEntryRing *)obj;
    ring->Push((SRingEntry *)p);
    RemoveEntry(ring, (SRingEntry *)h);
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
    p->Func_1020A0();
}
