// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/gamemodes/onlinemode.cpp.
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#define NEED_MODEC
#define HAVE_V02_2A180
#define HAVE_BASE_V08
#define HAVE_BASE_V33
#define NEED_MODE98
#define HAVE_GM013_SLOTS
#define HAVE_COL_V19
#define HAVE_COL_V28
#define HAVE_COL_OnRacerResult
#define HAVE_COL_GetQueryValue
#define HAVE_MODEC_Func_29BF0
#define HAVE_MODEC_ResetState
#define HAVE_MODEC_V33
#define HAVE_M98_V00
#define HAVE_M98_V01
#define HAVE_M98_V05
#define HAVE_M98_V09
#define HAVE_M98_V10
#define HAVE_M98_V33
#define HAVE_M98_V49
#define HAVE_M98_V50
#define HAVE_M98_V51
#define HAVE_M98_V52
#define HAVE_M98_V32
#define HAVE_M98_ClearFlags
#define HAVE_M98_V03
#define HAVE_M98_V02
#define HAVE_M98_V04
#define HAVE_M98_OnQuit
#define OWN_g_snapshot            // (b6x) config/inobject_keep.txt
#include "core/inobject.h"
#include "game/b3game.h"
#include "gamemodes/onlinemodeglobals.standins.h"
#include "render/graphicsmgr.h"
#include "gamemodes/memorymanagerxbox.h"
extern const float g_k3A2928 = 100.0f;  // 0x003A2928 (rdataconst.h)
extern const float g_k3A7F34 = 10.0f;   // 0x003A7F34
#include "common/pin.h"
#include "hud/hudplayer_min.h"
#include "game/memoryblock.h"
#include "vehicle/snapshotbuffer.h"
#include "cg1/statemachine.h"
#include "app/feloader.h"
#include "score/combo.h"
#include "cg1/netclock.h"

static int g_sink13;
static int g_sink14;
extern unsigned char g_playerOrder[];
extern int g_playerScore[];
#define g_onlineMenus IN_OBJECT(g_netSession, 0x30dda, bool *)  // 0x005A375A
int  g_rwXbRenderStateNumDirty;
unsigned g_rwXbRenderState[168], g_rwXbRenderStateDirty[168], g_rwXbRenderStateList[168];

// r2_game globals owned by other TUs.
CB3Game g_game;
int g_netClock;
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
extern "C" char g_menuFlowStorage[0x970];         // g_menuFlow (m_state630.m_82 was g_fe_567822, esc132)
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
CSnapshotBuffer g_snapshot;
struct CFrontEndRequest { int m_data[0x100]; };
CFrontEndRequest g_frontEndRequest;
extern "C" char g_frontEndFlowStorage[0x100];
char g_frontEndFlowStorage[0x100];
#pragma comment(linker, "/alternatename:?g_frontEndFlow@@3VCStateMachine@@A=_g_frontEndFlowStorage")

// r4_gm globals owned by other TUs.
// The target loads these by D_ address (g_session 0x4D5370, the breaker scale 0x73B938): definitions under those names, escaped so LTCG keeps the loads.
void *volatile g_d13Esc[] = { &g_session, &g_localCrashScore };

// Stand-ins
#define g_redTeamInfiniteBoost IN_OBJECT(g_eventRequest, 0x175, bool *)  // 0x00463C65
extern float g_minBoostTime;
float g_takedownBoost = 720.0f;
extern float g_boostBarSizes[4];
extern float g_boostEarningMult[4];
extern float g_boostRate[4];
// 0x1979E0 (real body shape): progress=EAX, other=ECX.
void ScoreMarkTouching(CRaceProgress *progress, CRacer *other)
{
    if (progress->state != 3) {
        ((char *)progress)[0x55E + ((signed char *)other)[0x19BC]] = 1;
        *(int *)((char *)progress + 0x510 + ((signed char *)other)[0x19BC] * 4) = *(int *)((char *)progress + 0xC);
    }
}
// 0x197EA0: b=EAX, a=ECX (a is read first), returns AL.
bool ConfirmGrinding(CRacer *a, CRacer *b)
{
    g_sink13 = (int)b;
    g_sink13 += (int)a;
    g_fp();
    return g_sink13 != 0;
}
// 0x197D20: a=EAX, b=EBX, two stack arguments (caller pops), returns AL.
bool ConfirmTradePaint(CCarEntity *a, CCarEntity *b, float d, bool flag)
{
    CONV_STACK(d); CONV_STACK(flag);
    __asm xor esi, esi
    __asm xor edi, edi
    g_sink13 = (int)a;
    g_fp();
    g_sink13 = (int)b;
    g_fp();
    g_sink13 += (int)b;
    return g_sink13 != 0;
}
// 0x197BE0: flag=AL, a=ECX, b=EDI, d on the stack (caller pops), returns AL.
bool ConfirmSlam(CCarEntity *a, bool flag, CCarEntity *b, float d)
{
    CONV_STACK(d);
    __asm xor esi, esi
    g_sink13 = ((int)flag << (int)a) + (int)a + (int)b;
    g_fp();
    g_sink13 += (int)b;
    return g_sink13 != 0;
}
void DetachNextPart(CRacer *racer) { g_sink13 = (int)racer; g_fp(); }      // racer=EAX
void HandleCrashReset(CRaceProgress *progress)                                 // progress=ESI
{
    g_fp();
    g_sink13 = progress->kind;
    g_fp();
    g_sink13 += progress->rank;
}
// 0x18BB0: this=ECX, id=EDX, real body
int CMemoryBlock::TryAcquire(int id)
{
    if (mode >= 0 && mode != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return address;
}
// 0x1B4260: this in EBX, callee-pop (the real body)
CState *CStateMachine::FindState(CgsID id)
{
    for (const CStateEntry *e = m_table; e->m_id != 0; e++) {
        if (e->m_id == id)
            return reinterpret_cast<CState *>(reinterpret_cast<char *>(this) + e->m_offset);
    }
    return 0;
}
// 0x0FE590: inlined into 0x2AB80 (declared inline in the original)
inline SNetPlayerResult *CNetSession::FindResult(int id)
{
    for (int i = 0; i < m_numResults; i++) {
        if (id == m_results[i].id)
            return &m_results[i];
    }
    return 0;
}
// 0xFD400: this=EDX (a leaf: the shape of the real body).
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
void CNetSession::StartCountingDroppedFrames()
{
    unsigned now = (unsigned)g_netClock;
    m_countFramesDropped = true;
    m_numFramesDropped = 0;
    unsigned other = g_graphicsManager.m_netClock;
    if ((now < 0x55555555 && other > 0xAAAAAAAA) || (!(other < 0x55555555 && now > 0xAAAAAAAA) && now > other)) {
        if (now < 0x55555555 && other > 0xAAAAAAAA)
            m_frameClockOffset = now - other - 1;
        else
            m_frameClockOffset = now - other;
    } else {
        if (other < 0x55555555 && now > 0xAAAAAAAA)
            m_frameClockOffset = -(other - now - 1);
        else
            m_frameClockOffset = -(other - now);
    }
}
void CNetSession::ResetResults()          // this=EDI (the loop takes ESI); also keeps FindResult emitted
{
    char *p = (char *)this;
    g_fp();
    for (int i = 0; i < 4; i++) {
        g_fp();
        g_sink13 += p[i];
    }
    g_sink13 = p[5];
    g_sink13 = (int)FindResult(3);
}
void CStateMachine::Notify(int a, int b) { g_sink13 = a + b; }
void CNetSession::UpdateHostKeepAlive(bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    g_fp();
    g_sink13 = m_numPlayers + flag;
}
int CLobbyClient::GetHostPlayerId() { g_fp(); return g_sink13; }
void UpdateComboCollidingPairs(SFxObj *effect) { g_sink13 = (int)effect; g_fp(); }
const CRaceResult *volatile g_lastResult;
void __stdcall HandleCrashStart(const CRaceResult *result, CRaceProgress *progress)
{
    CONV_STACK(progress);
    g_lastResult = result;
    g_fp();
    if (g_lastResult)
        ((char *)progress)[0x11F] = 1;
}
bool CNetSession::IsGameOwner() { g_fp(); g_sink13 = m_numPlayers; return m_onlineStage; }
void CNetPlayer::ClearPendingMessages()          // this=ESI
{
    g_fp();
    g_sink13 = id;
    m_dropped = true;
}

// 0x146E0: this and id on the stack, arg in EDI (used twice after a call), ret 0xC.
void CStateMachine::SetState(CgsID id, int arg)
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    for (int i = 0; i < 3; i++) {       // the loop counter takes ESI, arg takes EDI
        g_fp();
        g_sink13 += i;
    }
    g_sink13 = arg;
    g_fp();
    g_sink13 ^= arg;
}
void __stdcall OnRaceFinished(const void *request) { g_sink13 = (int)request; CONV_STACK(request); g_fp(); }
void CRacer::Retire(int reason) { CONV_STACK(reason); g_sink13 = (int)this; g_fp(); }
void FeExitScreenWhenIdle() { g_fp(); g_sink13 = 72; }
void CFrontEndShared::Reset() { g_sink13 = (int)this; g_fp(); }
void CRaceClock::Update() { g_sink13 = 1 << (int)this; g_fp(); }
// 0x210E0 / 0x21140: the real bodies (src/app/padbuttons.cpp), so the clobber set is the real one.
float CPad::ButtonX()
{
    float v = Value(18);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}
float CPad::ButtonYPress()
{
    float v = PressValue(19, true);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}
bool CSnapshotBuffer::Prepare()
{
    if (hdr.state != 1)
        return false;
    packetsWritten = hdr.packetsWritten;
    if (data == 0) {
        // esc187: the real body (score.cpp 0x190220: TryAcquire + f70) costs ReceiveSnapshot 0x2AEA0 5 -> 7.
        g_fp();
        unsigned p = (unsigned)g_sink13;
        data = (void *)p;
        m_error = 0;
        base = p;
        m_align = 0;
        cur = p;
        highWater = p;
    }
    return true;
}

// 0x17310 CB3Game::IsCrashMode (this=EAX, ret AL): mode kept in ESI across its virtual calls.
int (*volatile g_replayModeSlot)(void *mode);
bool CB3Game::IsCrashMode()
{
    CStageBase *cur = current;
    if (!cur)
        return false;
    CB3StageLogic *m = cur->mode;
    if (!m)
        return false;
    if (g_replayModeSlot(m) == 6)
        return true;
    if (g_replayModeSlot(m) == 3)
        return true;
    if (g_replayModeSlot(m) == 4)
        return true;
    if (g_replayModeSlot(m) == 5)
        return true;
    return false;
}
// 0x242E0: this=ECX, ret 8.
void CB3StageLogic::RecordGoals(const CRaceEvent *event, CRacer *racer)
{
    CONV_STACK(event);
    CONV_STACK(racer);
    g_sink13 = g_sink13 << (int)this;
    g_fp();
    g_sink13 = (int)event + (int)racer;
}
// 0x199D60: this=ESI.
void CScoreCombo::PostBoostLocked()
{
    g_fp();
    g_sink13 = (int)m_lastVictim;
    g_fp();
    g_sink13 += (int)m_lastVictim;
}
// 0x17A530 (real body): this=ESI, amount on the stack, ret 4.
#include "../../src/score/boostbar.cpp"
// 0x102C70 (real body): m=EAX.
void PostHello(CNetMsgHeader *m)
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
// 0x1B8DE0 (real body): this=EDI, enable=BL, remoteTime=XMM0, stamp on the stack, ret 4.
void CNetMsgPairTable::Reply(bool enable, float remoteTime, int stamp)
{
    for (int i = 0;; i++) {
        int count = 0;
        for (int j = 0; j < m_session->m_numPlayers; j++) {
            if (m_session->m_players[j])
                count++;
        }
        if (i >= count)
            break;
        SNetMsgPair *pair = &m_pairs[i];
        SNetTimeMsg *request = ((pair->m_in.m_hdr.flags & NETMSG_PENDING) == NETMSG_PENDING) ? &pair->m_in : NULL;
        if (enable && request) {
            if (!(pair->m_out.m_hdr.flags & NETMSG_PENDING)) {
                pair->m_out.m_time = request->m_time;
                pair->m_out.m_remoteTime = remoteTime;
                if (pair->m_out.m_hdr.flags & NETMSG_STALE)
                    pair->m_out.m_hdr.flags &= ~NETMSG_STALE;
                pair->m_out.m_hdr.stamp = stamp;
                pair->m_out.m_hdr.type = 1;
                pair->m_out.m_hdr.flags |= NETMSG_PENDING;
            }
            request->m_hdr.flags &= ~NETMSG_PENDING;
        }
    }
}
// 0x1B8960: this=EAX, clock=EDI, now on the stack, ret 4.
void CNetClockSync::Update(float *clock, unsigned short now)
{
    CONV_STACK(now);
    g_sink13 = (int)this;
    int keep = g_sink14;
    g_fp();
    *clock = *clock + (float)keep;
    g_fp();
    g_sink14 = keep;
    g_sink13 += keep;
    g_fp();
    g_sink14 ^= keep;
    g_sink13 -= keep;
    *clock = *clock * 0.5f;
}
// 0xFE6F0: this=EAX, returns AL.
bool CNetSession::IsClockStable()
{
    g_sink13 = (int)this;
    g_fp();
    return g_sink13 != 0;
}
// 0x1B7E70: this=EDI, id=EBX (the real body).
CNetPlayer *CNetSession::FindPlayer(int id)
{
    if (id == m_localPlayerId)
        return 0;
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] && m_players[i]->id == id)
            return m_players[i];
    return 0;
}
// ---- 0x2A5D0 callees and globals ----
#include "common/align.h"
#include "audio/soundmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/online/lobbypage.h"
#include "app/racetask.h"
#define g_pausePageStorage IN_OBJECT(g_screenMgr, 0x54, char (*)[0x6c])  // 0x005593E4
extern "C" char g_soundMgrStorage[0x6B68];
char g_soundMgrStorage[0x6B68];
#pragma comment(linker, "/alternatename:?g_soundMgr@@3VCSoundMgr@@A=_g_soundMgrStorage")
void *volatile harness_escape4[] = { g_pads, &g_padOfPlayer1, &g_frontEndShared.m_screen, g_pausePageStorage, &g_soundMgrStorage };
// 0x1935F0: progress=EAX (an aligned frame in the original).
void ScoreUpdate(CRaceProgress *progress)
{
    ALIGN_NEED();
    g_sink13 = (int)progress;
    g_fp();
}
// 0x85F70: this=EBX, two stack args (ret 8).
bool CB3PausePage::Activate(bool a, bool instant)
{
    ALIGN_NEED();
    CONV_STACK(a);
    CONV_STACK(instant);
    int k1 = g_sink13;
    int k2 = g_sink14;
    g_fp();
    g_sink13 = k1 + a + (int)&m_list;
    g_sink14 = k2 + instant + k1;
    g_fp();
    g_sink13 += k1 + k2;
    g_sink14 ^= k2 + (int)&m_list + k1;
    g_fp();
    g_sink13 -= k1;
    g_sink14 -= k2 - m_left;
    return true;
}
// 0x1B57A0 (real body shape): this=EDI, on=AL.
struct CFeedback { virtual void V0(); virtual void V1(); virtual void Enable(bool on); };
void CInput::SetRumblePaused(bool on)
{
    ALIGN_NEED();   // esc676: not visible in the game's 0x1B57A0 (plain frame), but UpdateRacing needs it (0 -> 51 without)
    CFeedback **fb = (CFeedback **)active;
    if (on == rumblePaused)
        return;
    rumblePaused = on;
    for (int i = 0; i < 4; i++) {
        if (fb[i])
            fb[i]->Enable(rumblePaused);
    }
}
// 0x2C080: name=ECX (a reference to the stack local), dst and fmt on the stack (cdecl).
#if 0   // esc185: the real body is in onlinemode.fmt.cpp
void FormatWithText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    g_sink13 = g_sink14 << (int)&name;
    g_fp();
    g_sink13 = (int)dst + (int)fmt;
}
#endif
// CRT qsort (0x2434C0, outside LTCG): cdecl, pointer arguments escape.
static void *volatile g_crtEsc13[4];
extern "C" void __cdecl qsort(void *base, size_t n, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    g_crtEsc13[0] = base;
    g_sink13 = n + size;
    g_sink13 += cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);
// h17c: no PIN_FUNC(UpdateWaitInitCountdownHost): with the h16c body the pin only exchanged EBX / EBP (score 4); without it 0x2A180 matches.

#define HAVE_V02_GLOBALS
#define HAVE_V02_FCE80
#define HAVE_V02_REAL013
#define HAVE_V02_RETIRE
#define HAVE_V02_SETSTATE
#include "game/eventrequest.h"
#include "audio/musicplayer.h"
// 0x1024C0: snap=EAX, this=ESI, data on the stack, ret 4.
// esc549: the real body (src/net/networkplayer.cpp, MATCH there) with its two callees (esc510); the old
// opaque stand-in passed `this` on the stack and snap in ECX (game: snap=EAX, this=ESI): 0x2AD10 132 -> see report.
void Snap013PostSnapshotMsg(CNetMsgHeader *m, const CSnapshotBuffer *snap)   // 0x104370 (eax, edx)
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
struct CNetMsgBlob013 : CNetMsgHeader
{
    unsigned size;                  // +0x10
    int      m_14;                  // +0x14
    char     data[1];               // +0x18
    void Post(unsigned n, const void *src, int v);
};
void CNetMsgBlob013::Post(unsigned n, const void *src, int v)   // 0x1043B0 (this=EAX, n=EDX, ret 8)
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
        Snap013PostSnapshotMsg((CNetMsgHeader *)(b + 0xd60), &g_snapshot);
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
        ((CNetMsgBlob013 *)(b + 0xe40))->Post(n, (const char *)data + idx * 1000, idx * 1000);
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
bool CSnapshotBuffer::FillHeader() { int v = m_error; g_fp(); g_sink13 = v; return g_sink13 != 0; }   // this=EAX
CEventRequest g_eventRequest;
// ---- UpdateSendResults (0x2A720) callees and globals ----
#define HAVE_REAL_2A720
#include "fx/fxtypes.h"
#include "game/savegame.h"
#include "score/scoreprogress.h"
SProfileRecord *g_profile;
struct SLocalPeerRef { char pad[8]; int id; };
#define g_localPeerRef IN_OBJECT(g_world, 0x13d858, SLocalPeerRef **)  // 0x0074C258
void *volatile harness_escape5[] = { &g_crashScore, &g_profile, &g_localPeerRef, &g_frontEndRequest, &g_netSession, &g_localFinishedScore };
// 0x102B80: m=EAX, r=ECX, caller-pop.
void PackResult(struct SResultMsg *m, const struct SResultRec *r) { g_sink13 = *(const int *)m << (int)r; g_fp(); }
// 0x198250: this=EDI, force/racer on the stack (ret 8).
bool CRacerEndBlock::SwapStolenScores(bool force, CRacer *racer)
{
    CONV_STACK(force);
    CONV_STACK(racer);
    int v = g_sink13;                 // esc356: a local across both calls takes ESI (this -> EDI, esc77)
    g_fp();
    g_sink13 = v * 3;
    g_sink13 += (int)racer + force;
    g_sink13 += crashTotal;
    g_fp();
    g_sink13 += v * 5;
    g_sink13 += crashPickups;
    g_sink13 ^= v;
    return g_sink13 != 0;
}
// 0x1B760: profile=ESI, delta=EDI, two stack args (ret 8).
void __stdcall AddCrashDamage(int delta, SProfileRecord *profile, int a, int b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    // esc356: the raceresults.drv.cpp form (SAME there: profile=ESI, delta=EDI). Tried first: delta first read
    // after the call sent it to the stack (ret 0xC), 0x2A720 112 -> 116.
    g_fp();
    g_sink13 = a + b;
    ((int *)profile)[0x44 / 4] += delta;
    ((int *)profile)[0x48 / 4] += delta;
}
// 0x1BE60: record=EAX.
void ApplyProfile(SProfileRecord *record) { g_sink13 = (int)record; g_fp(); }
// 0x62470: req on the stack (ret 4).
void __stdcall FindNewAwards(CFrontEndRequest *req) { CONV_STACK(req); g_sink13 = (int)req; g_fp(); }
#include "gamemodes/onlinemodeglobals.v02.standins.h"
#include "gamemodes/moderules.standins.h"

// p45_hot (0x289D0): callees and globals of CB3OnlineRoadRageRaceLogic::Update.
CB3HUDManager g_hudManager;
void UpdateCarDamage() { ALIGN_NEED(); g_fp(); g_sink13 = 3; }                          // 0x23DE0: no arguments
void __stdcall HudInitModeWidgets(CB3HUDManager *hud) { CONV_STACK(hud); ALIGN_NEED(); g_sink13 = (int)hud; g_fp(); }   // 0x52CE0 (ret 4)
void *volatile harness_escape3[] = { &g_hudManager, &g_audioTime, &g_redTeamInfiniteBoost };

// Overrides of 0x3A9EA0 / 0x3A98A0 that belong to other TUs.
bool CB3OnlineCoOpCrashLogic::Prepare() { return true; }
bool CB3OnlineCoOpCrashLogic::IsAftermathPlaying() { return m_state == 9; }
void CB3OnlineCoOpCrashLogic::Update() { ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */ g_sink13 = 2; }
void CB3OnlineCoOpCrashLogic::OnIntroFinished() { g_sink13 = 7; }
bool COnlineJointCrashMode::ClearUpCrash(int) { return false; }
void CB3OnlineCoOpCrashLogic::SetGameModeStatusMessageDelivered(unsigned short, int) { g_sink13 = 49; }
void CB3OnlineCoOpCrashLogic::SetGameModeStatusMessageArrived(int, unsigned char) { g_sink13 = 50; }
void CB3OnlineCoOpCrashLogic::LeaveLobby() { g_sink13 = 51; }
bool CB3OnlineCoOpCrashLogic::AllowRestartButton() { return false; }
CB3OnlineCoOpCrashLogic g_mode9ea0;
CB3OnlineRoadRageRaceLogic g_modeAA240;
CB3OnlineSingleRaceLogic g_mode9528;
CB3OnlineTurnBasedCrashLogic g_mode98a0;
CRaceResult g_result13;

bool (*volatile g_pReturnTrue)() = ModeReturnTrue;
// ResetState (0x29B40) and 0x29BF0 are CB3OnlineStageLogic's own V00/OnIntroFinished overrides (esc56): virtual, so
// thiscall without a pin.
// Globals whose address the game takes (they alias the mode's own stores).
void *volatile harness_escape[] = { &g_game, &g_frameTimerMode, &g_raceClockHeld, &g_waitsForTrack, &g_crashSceneActive };
int  (*volatile g_pCompare)(const SRankEntry *, const SRankEntry *) = CompareRankEntries;
int  (*volatile g_pCompareF)(const SRankEntryF *, const SRankEntryF *) = CompareRankEntriesF;
void *volatile harness_escape2[] = { &g_netStartTime, &g_sessionClock, &g_netStartOwner, &g_netStartReceived, &g_localFinishState, &g_snapshot,
                                     &g_memoryManager.mode, &g_localCrashScore, g_menuFlowStorage, &g_minBoostTime, &g_takedownBoost, g_boostBarSizes,
                                     g_boostEarningMult, g_boostRate, &g_localPlayerKey };

extern "C" __declspec(dllexport) int HarnessEntry(CB3StageLogic *mode, int a, int b, CRacer *racer, CCarEntity *car, CCarEntity *car2)
{
    int r = 0;
    r += mode->IsAftermathPlaying();
    mode->Update();
    r += g_pReturnTrue();
    r += g_netSession.GetHostId();
    g_mode9ea0.IsAftermathPlaying();
    g_modeAA240.Prepare();
    g_modeAA240.GetHUDType();
    g_modeAA240.GetRacePositionType();
    g_modeAA240.OnNetworkCarDeath(racer);
    g_modeAA240.DamageRaceCar(racer, (CRacer *)a, b);
    mode->OnIntroFinished();
    g_mode9528.ResetState();
    r += g_mode9528.UpdateStartWait();
    g_mode9528.BeginCountdownSync();
    g_mode98a0.ClearFlags();
    // r2_game
    g_modeAA240.CB3OnlineRoadRageRaceLogic::OnRaceCarFinished(racer, a);
    mode->OnGameOwnerChanged(a, b);
    mode->Release();
    mode->UpdateCameras();
    mode->OnIntroFinished();
    r += mode->Prepare();
    CB3OnlineStageLogic *on = (CB3OnlineStageLogic *)mode;
    r += on->UpdateWaitCountdown();
    r += on->QuitIfRequested();
    SendLeaveCountdown();
    SendLeaveNow();
    SendLeaveCancelled();
    ReceiveSnapshot();
    SyncSnapshotToSession();
    r += UpdateSyncResults();
    ReturnToFrontEndIfNeeded();
    g_mode98a0.Prepare();
    mode->OnPostCrashReset(car);                     // 0x29D30 is only reached through the vtable
    g_modeAA240.CB3OnlineRoadRageRaceLogic::OnPostCrashReset(car);
    g_modeAA240.CB3OnlineRoadRageRaceLogic::OnRaceCarCollision(a, car, car2, *(float *)&b);
    g_modeAA240.OnPreCrashReset(car);
    r += g_modeAA240.AssignStartPositionIndex(a);
    r += g_pCompareF(0, 0);
    // r4_gm
    g_modeAA240.CB3OnlineRoadRageRaceLogic::OnPlayerCarDeath(racer);
    g_modeAA240.CB3OnlineRoadRageRaceLogic::OnTakedown(racer, (CRacer *)car);
    { static CB3OnlineRoadRageRaceLogic *volatile s_vp = &g_modeAA240; s_vp->OnWorldPrepared(); }   // esc675: vtable-only (0x29140)
    r += on->UpdateLaunch(true, true);
    r += on->UpdateLaunch(false, true);
    on->PrepareToSyncReplay();
    r += PlaceByFinishTime(g_localFinishTime, g_netSession.m_localPlayerId);
    r += PlaceByScore(a, b);
    r += UpdateWaitInitCountdownClient((CB3OnlineStageLogic *)mode);
    r += UpdateRacing();
    r += UpdateSendResults();
          r += (int)((CB3OnlineTurnBasedCrashLogic *)&g_mode98a0)->CB3OnlineTurnBasedCrashLogic::GetResultsPageString();
      return r;
}

// ---- the driver of gamemodes_014.cpp until q2x (tools/filemerge.py) ----
CB3OnlineTurnBasedCrashLogic g_mode;
int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry_gamemodes_014(CB3StageLogic *mode)
{
    if (mode->IsAftermathPlaying())
        g_sink++;
}
