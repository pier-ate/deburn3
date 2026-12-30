// Harness driver for src/net/networkplayer.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#define OWN_g_firstPlayerCar            // (b6x) config/inobject_keep.txt
#include "core/inobject.h"
#include "common/pin.h"
#include "common/align.h"
#include "core/conv.h"
#include "core/rdataconst.h"
extern const float g_k39A34C;
extern const float g_k39BF24 = 3.1415927f;  // (q37x: no longer defined in networkplayer.cpp)
extern const float g_k3A7ED8 = 0.01f;
#include "net/netsession.h"
#include "vehicle/snapshotbuffer.h"
#include "net/netvoice.h"
#include "net/voip_standins.h"
#include "vehicle/crashdirector.h"
#include <string.h>
#include "core/vec4.h"
#include "core/matrix.h"
#include "audio/trackaudio.h"
#include "vehicle/vehiclesim.h"
#include "game/racers.h"
#include "cg1/netclock.h"
#include "cg1/networkheadset.h"
#include "traffic/trafficcar.h"
#include "world/trafficsystem.h"
#include "vehicle/entitytable.h"
#include "hud/playercars.h"

struct SVectorWords { int a, b, c, d; };
struct SSpinningBody { char pad[0xd0]; SVectorWords spin; SVectorWords GetSpin() const; };
struct SReceivedCarMessage;
bool IsStampNewer(const SReceivedCarMessage *entry, unsigned short stamp);
unsigned short NetClockSinceBase();
void PostCarMessage(CNetMsgHeader *m);
void PostHello(CNetMsgHeader *m);
void __fastcall SendPlayerList(int unused, CNetPlayer *p);
void PostSnapshotMsg(CNetMsgHeader *m, const CSnapshotBuffer *snap);
void OnPlayerAddressChanged(CNetPlayer *p);

int g_netClock;
volatile int g_sink;
static void (*volatile g_fp)();

// 0x1B7380 (this=EDI; online/netpeers): clobbers like the real one.
void CNetPlayer::UnRegisterAllMessages()
{
    for (int i = 0; i < m_numMsgSlots; i++) {
        g_fp();
        g_sink += i + id;
        m_sendSlots[i].type = 0;
    }
    g_sink = (int)this;
}

// CRT (non-LTCG): escape pointers, clobber.
const void *volatile g_escape;
extern "C" char *strncpy(char *d, const char *s, size_t n) { g_escape = d; g_escape = s; g_fp(); d[0] = s[n]; return d; }
PIN_FUNC(strncpy);

// The body of src/cg1/online/netpeers.cpp, which the game expands into 0x102470.
extern inline void CNetPlayer::Release()
{
    m_transport = 0;
    id = -1;
    strncpy(m_addressText, "0.0.0.0", 16);
    m_address = -1;
    m_port = -1;
    UnRegisterAllMessages();
}

// 0x1B6DB0 CNetPlayer::Reset (netpeers.cpp, matching): the real body (this=ESI, owner=EAX).
void CNetPlayer::Reset(int owner)
{
    m_transport = 0;
    id = -1;
    ((int *)this)[3] = owner;
    strncpy((char *)this + 0x14, "0.0.0.0", 16);
    ((int *)this)[9] = -1;
    ((int *)this)[10] = -1;
    int *p = (int *)&m_sendSlots[0].msg;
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

struct SCarMsgPoses
{
    char pad[0x2b]; unsigned char m_count; char pad2c[4]; char m_recs[0x18][0x16];
    void Push(const SVectorWords *d, const SVectorWords *c, unsigned char a, int b);     // 0x103F50
};
// ExtractRotationBytes (0x102CA0) is now defined in src (p437_mix).
// 0x5A3900

#include "net/networkplayer.h"
CB3NetworkPlayer g_vtKeep;      // keeps the vtable (and Reset) alive

// 0xFF090.. new targets
CVec4 AbsVec(const CVec4 &a);
struct SMat4 { CVec4 r[4]; };
struct SMatHolder { char pad[0x70]; SMat4 m_inverse; char pad_b0[0x204 - 0xb0]; SMat4 *m_matrix; };
void SetMasterMatrix(SMatHolder *h, const SMat4 *src);
struct STrafficPose { SMat4 pose; SMat4 stepTurn; CVec4 z[3]; unsigned char driverId; unsigned char blend; void Init(); STrafficPose &operator=(const STrafficPose &o); };
struct SReceivedCarMessage { char data[0x26]; unsigned short m_stamp; char rest[0x240 - 0x28]; };
struct SReceivedMessages { char pad[0x5dc]; int m_appliedStamp; char pad5e0[0x176c - 0x5e0]; SReceivedCarMessage m_e[16]; int m_count; void Push(const SReceivedCarMessage *e); SReceivedCarMessage *FindAndPrune(unsigned short stamp); };
void RemoveEntry(SReceivedMessages *r, SReceivedCarMessage *e);
struct SResultRec { char pad[0xa3]; };
struct SResultMsg { char pad[0x30]; };
void PackResult(SResultMsg *m, const SResultRec *r);
void UnpackResult(const SResultMsg *m, SResultRec *r);
struct CNetMsgBlob : CNetMsgHeader { unsigned size; int offset; char data[1]; void Post(unsigned n, const void *src, int v); };

// InvertRigid (0x40AE0, matched in viewrender.cpp; ret 4): stand-in
#include "render/normaliselook_real.h"     // esc186: the real leaf body (was g_fp)
CVec4 g_vecOrigin;
const CVec4 g_vecX = CVec4(_mm_set_ps(0, 0, 0, 1));
const CVec4 g_vecY = CVec4(_mm_set_ps(0, 0, 1, 0));
const CVec4 g_vecZ = CVec4(_mm_set_ps(0, 1, 0, 0));
float ClampedDotR(const CVec4 &b, const CVec4 &a);
float AngleBetween(const CVec4 *a, const CVec4 *b);
void MatrixAxisAngle(CMatrix *m, CVec4 *axis, float *angle, CVec4 *pos);

// MatrixSlerp (0xFF830) is now defined in src (p269_net).
void StepTransformBetween(int n, CMatrix *dst, const CMatrix *a, CVec4 *out, const CMatrix *src);

// 0x103660 callees (not decompiled)
#define g_netWorldMax IN_OBJECT(g_world, 0x144370, CVec4 *)    // 0x00752D70 g_netWorldMargin: defined in src/net/networkplayer.cpp (tools/datadefs.py)
static volatile float g_fa, g_fb, g_fc;
// 0x5A3964

// 0x101E10 callees: CRT ceil (0x243373, non-LTCG), IsCrashMode (0x17310), globals.
#include <math.h>
#include "game/b3game.h"
#include "race/flowrecord.h"
bool __stdcall BandwidthIsAvailableForCrashingTraffic(CNetPlayer *p);
static volatile double g_ceilBox;
extern "C" double __cdecl ceil(double x) { g_ceilBox = x; g_fp(); return g_ceilBox; }
void *volatile g_pinCeil = (void *)(double (__cdecl *)(double))&ceil;
CB3Game g_game;
void *volatile harness_escape_race197[] = {&g_game};
int *volatile g_drvEscCarCount = &g_numCrashedTraffic;    // i5s: written by game code outside this module (0x1020A0 keeps its count in a slot)
bool CB3Game::IsCrashMode() { g_escape = this; g_fp(); return g_sink != 0; }

// 0xFBE60 SeqDiff (ipaddress.cpp, matching): the real body.
unsigned short SeqDiff(unsigned short a, unsigned short b, unsigned short window)
{
    if (a < window && b > (unsigned short)(0xFFFF - window))
        return a - b + 0xFFFF;
    return a - b;
}

// 0x100950 (this=ESI), 0x101790 (e=EAX, p=ECX), 0x1019B0 (stdcall, p on the stack): not decompiled.
// UpdatePing is now defined in src (p223_net).
// ApplyBufferedUpdate is now defined in src (p231_net).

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
struct SCarPoseMsg { unsigned char a, b, c; char driver; unsigned short pos[3]; unsigned short v[6]; };
struct CPoseMatrix : CMatrix { bool Unpack(const SCarPoseMsg *msg, char *tag, float *out1, float *out2); };
// 0x101120 callees: 0x103FB0 (this=EAX matrix, msg=EDI, 5 stack args, ret 0x14), 0x102810 (stdcall), g_session.
struct SNetCarInput { char pad00[2]; unsigned char buttons; unsigned char timedUpdate; char pad04; unsigned char goodStart, boostStart; char pad07; int powerslide; char pad0c[4]; };
struct SPoseTail { int m_00; int carState; unsigned char finishFlags; char pad09[0x10 - 0x09]; int powerslide; char pad14[1]; unsigned char goodStart, boostStart; char pad17[0x20 - 0x17]; };
struct CPoseMatrixFull : CMatrix
{
    bool UnpackFull(const struct SCarPoseMsg *msg, CVec4 *a, CVec4 *b, SNetCarInput *in, SPoseTail *tail, int *extra);
    void PackFull(struct SCarFullMsg *msg, const CVec4 *vel1, const CVec4 *vel2, const struct SByte3 *in, const struct SPoseTailPack *tail, unsigned short extra);
};
char g_sessionStorage197[0x1c8];
void *volatile g_escSession[] = { &g_session };
// DealWithShuntsAndSlams (0x102810) is now defined in src (p269_net).


// no direct callers: address-taken
void (*volatile g_clr)(CNetPlayer *) = OnPlayerAddressChanged;

// p4_net targets
bool __stdcall AllPeersReady(CNetPlayer *p);
struct SSampleRing { char pad[0x5e0]; int m_avg; int m_idx; int m_ring[64]; void Add(unsigned short now, unsigned short last); };
extern int g_sampleRingSize;
extern int g_latencyOffset;
#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
void *volatile harness_escape_audio[] = {&g_audioTime};
void __stdcall PickMaskSlot(char *msg, const unsigned char *a, const unsigned char *b, int idx);
void ResetBoundsAndMsg(CNetMsgHeader *m);
void MatrixToQuatAxis(CVec4 *out, const float *m);
// g_boundsMargin: defined in src/net/networkplayer.cpp (p9x)  // g_maxLinearVelocity: defined in src/net/networkplayer.cpp (tools/datadefs.py)  // g_maxAngularVelocity: defined in src/net/networkplayer.cpp (tools/datadefs.py)  // g_minLinearVelocity: defined in src/net/networkplayer.cpp (tools/datadefs.py)  // g_minAngularVelocity: defined in src/net/networkplayer.cpp (tools/datadefs.py)
int g_cpuMonitors[31];      // 0x00420BE0 (b6x: g_raceUpdateMessageMonitorId is its [14])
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


// 0x1B7160 RegisterMessageType (online/netpeers, matching): the real body (player=EAX, in=ECX, out=EDX, ret 0x14).
void __stdcall RegisterMessageType(CNetPlayer *player, int id, CNetMsgHeader *in, CNetMsgHeader *out,
                                int size, int a, int b, int c)
{
    CONV_STACK(id); CONV_STACK(size); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    SNetMsgSlot *inSlot = &player->m_sendSlots[player->m_numMsgSlots];
    inSlot->type = id;
    inSlot->msg = in;
    inSlot->size = size;
    SNetMsgSlot *outSlot = &player->m_receiveSlots[player->m_numMsgSlots];
    outSlot->size = size;
    outSlot->type = id;
    outSlot->msg = out;
    player->m_receiveSlots[player->m_numMsgSlots].handler = a;
    player->m_receiveSlots[player->m_numMsgSlots].ackHandler = b;
    player->m_receiveSlots[player->m_numMsgSlots].arg = c;
    in->Reset();
    if (out)
        out->Reset();
    player->m_numMsgSlots++;
}
// Handler addresses installed by RegisterMessages (only their addresses matter).
struct CNetMsgPeers; struct CNetMsgData; struct CNetMsgStartCountdown;
static int g_hd[12];
void HeadsetControlMessageArrivedCallback(SHeadsetControlMessage *, int, CNetworkHeadset *) { g_hd[0]++; g_fp(); }
void HandleHello(CNetMsgHeader *, int, CNetSession *) { g_hd[1]++; g_fp(); }
void NATDataMessageArrivedCallback(CNetMsgPeers *, int, CNetSession *) { g_hd[2]++; g_fp(); }
void HandleSnapBlockDelivered(int, CNetMsgHeader *, CNetSession *) { g_hd[3]++; g_fp(); }
void HandleSnapBlock(CNetMsgData *, int, CNetSession *) { g_hd[4]++; g_fp(); }
void HandleSnapHeaderDelivered(int, CNetMsgHeader *, CNetSession *) { g_hd[5]++; g_fp(); }
void HandleStartCountdown(CNetMsgStartCountdown *, int, CNetSession *) { g_hd[6]++; g_fp(); }
void HandleModeValueDelivered(int, CNetMsgHeader *, CNetSession *) { g_hd[7]++; g_fp(); }
void HandleModeValue(CNetMsgHeader *, int, CNetSession *) { g_hd[8]++; g_fp(); }
struct CNetMsgPlayerResult;
void HandlePlayerResult(CNetMsgPlayerResult *, int, CNetSession *) { g_hd[9]++; g_fp(); }
void NullFunction() {}
extern "C" int __cdecl sscanf(const char *s, const char *f, ...) { g_escape = s; g_escape = f; g_fp(); return g_sink; }
PIN_FUNC(sscanf);

void *volatile harness_escape_pose[] = {&g_trafficDrivers, &g_trafficSystem, &g_carMgr};
void __stdcall ApplyCarPose(int n, CNetPlayer *p, SReceivedCarMessage *e);
// 0x114910 (online/vehicle surfaces; this=ECX, six stack args, ret 0x18): stand-in.
void CEntityTable::CrashTrafficBody(CEntitySlot *other, int ownerSlot, int crashSlot, int a, int b, int c)
{
    CONV_STACK(other); CONV_STACK(ownerSlot); CONV_STACK(crashSlot); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    g_escape = other;
    g_sink = ownerSlot + crashSlot + a + b + c + (int)this;
    g_fp();
}
typedef void (CEntityTable::*PFN_114910)(CEntitySlot *, int, int, int, int, int);
PIN_METHOD(CEntityTable, CrashTrafficBody, PFN_114910);
// 0x10EC10 (src/vehicle/crashdirector.cpp, matching): vel=EAX, this=EBX, three stack args, ret 0xc.
static int g_cpA, g_cpB, g_cpN;
static int g_cpArr[8];
void CPoolCar::ExplodeVehicle(const CVec4 *vel, int unused, float limit, bool noNet)
{
    CONV_STACK(unused); CONV_STACK(limit); CONV_STACK(noNet);
    g_cpA = (int)vel;
    g_fp();
    int *p = g_cpArr;
    for (int n = g_cpN; n; n--, p++) {
        g_fp();
        *p = n;
    }
    g_cpB = m_driver;
    g_cpA = (int)m_towPartner + m_isTrailer + (int)unused + noNet + (int)limit;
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
    SVectorWords r = ((SSpinningBody *)obj)->GetSpin();
    g_sink = r.a + r.b + r.c + r.d;
    if (IsStampNewer((const SReceivedCarMessage *)p, s))
        g_sink++;
    g_sink += NetClockSinceBase();
    PostCarMessage(m);
    PostHello(&h->msg);
    PostSnapshotMsg(m, &g_snapshot);
    p->ResetEventFlags();
    p->ApplyBufferedUpdate((SReceivedCarMessage *)h);
    p->ApplyRaceCarDataForPrediction(m, s);
    p->ResetForGame();
    g_sink += ((CB3NetworkPlayer *)p)->CB3NetworkPlayer::Prepare((const char *)m, s, *(int *)(obj + 4), *(int *)(obj + 8), (CNetRaceState *)h);
    p->RegisterMessages();
    p->UpdatePing();
    ApplyCarPose(s, p, (SReceivedCarMessage *)h);
    MatrixAxisAngle((CMatrix *)obj, (CVec4 *)h, (float *)(obj + 0x80), (CVec4 *)(obj + 0x40));
    g_sink += ((CPoseMatrix *)obj)->Unpack((SCarPoseMsg *)m, (char *)p, (float *)h, (float *)(obj + 0x100));
    p->UpdateReceive();
    g_sink += BandwidthIsAvailableForCrashingTraffic(p);
    p->ApplyRaceCarData((SCarPoseMsg *)m);
    for (int i = 0; i < g_netSession.m_numPlayers; i++)
        if (g_netSession.m_players[i])
            SendPlayerList(0, g_netSession.m_players[i]);
    g_sink += p->SendSnapshotStep(&g_snapshot, g_snapshot.data);
    StepTransformBetween(*(int *)(obj + 8), (CMatrix *)p, (CMatrix *)h, (CVec4 *)m, (CMatrix *)obj);
    p->ClearPendingMessages();
    p->Construct(s, *(int *)(obj + 0x10));
    ((CPoseMatrixFull *)obj)->PackFull((SCarFullMsg *)m, (CVec4 *)h, (CVec4 *)(obj + 0x100), (SByte3 *)(obj + 0x200), (SPoseTailPack *)p, s);
    SVectorWords r1 = r, r2 = r;
    ((SCarMsgPoses *)obj)->Push(&r2, &r1, ((unsigned char *)obj)[0x2429], *(int *)(obj + 0x204));
    ((SCarMsgPoses *)obj)->Push(&r2, &r1, 0, *(int *)(obj + 0x208));
    AlignedCalls(obj, p);
    SetMasterMatrix((SMatHolder *)p, (SMat4 *)obj);
    ((STrafficPose *)obj)->Init();
    SReceivedMessages *ring = (SReceivedMessages *)obj;
    ring->Push((SReceivedCarMessage *)p);
    RemoveEntry(ring, (SReceivedCarMessage *)h);
    g_sink += ring->m_count;
    g_sink += (int)ring->FindAndPrune(s);
    SResultMsg msg;
    PackResult(&msg, (SResultRec *)obj);
    UnpackResult(&msg, (SResultRec *)obj);
    ((CNetMsgBlob *)m)->Post(s, obj, *(int *)(obj + 4));
    *(STrafficPose *)obj = *(STrafficPose *)(obj + 0x100);
    ((SSampleRing *)obj)->Add(s, *(unsigned short *)(obj + 0x95e));
    PickMaskSlot(obj, (unsigned char *)p, (unsigned char *)h, *(int *)(obj + 8));
    ResetBoundsAndMsg(m);
    MatrixToQuatAxis((CVec4 *)obj, (float *)p);
    unsigned stamp;
    if (p->IsOurTurnToSend(&stamp))
        g_sink += stamp;
    p->SendCarPose();
}
