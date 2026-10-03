// Harness driver for src/gamemodes/gamemodes_013.cpp.
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#define NEED_MODEC
#define HAVE_BASE_V08
#define HAVE_BASE_V33
#define NEED_MODE98
#define HAVE_COL_V19
#define HAVE_COL_V28
#define HAVE_COL_OnRacerResult
#define HAVE_COL_GetQueryValue
#define HAVE_MODEC_Func_29BF0
#define HAVE_MODEC_ResetState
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
#define HAVE_M98_V04
#define HAVE_M98_OnQuit
bool g_4D538C;       // defined first: LTCG orders the 0x2A060 stores by definition order
#include "game/raceobj.h"
#include "gamemodes/modec.standins.h"
#include "common/pin.h"
#include "game/locks.h"
#include "vehicle/netsnapshot.h"
#include "cg1/statemachine.h"
#include "app/feloader.h"

static int g_sink13;
volatile float g_timeNow;
unsigned char g_playerOrder[8];
int g_playerScore[8];
bool g_5A3759, g_5A375A;
int  g_rwXbRenderStateNumDirty;
unsigned g_rwXbRenderState[168], g_rwXbRenderStateDirty[168], g_rwXbRenderStateList[168];
CLocalSlot g_localSlotA, g_localSlotB;
int g_localCountA, g_localCountB;

// r2_game globals owned by other TUs.
CRaceObj g_race;
CRaceState g_raceState;
CFeLoader g_feLoader;
int g_netClock;
bool g_5A376C;
float g_5A3764, g_5A3718;
int g_73B8A8;
bool g_feFlag_55927E, g_752D33, g_fe_567822;
int g_3FA5B4, g_3FA5C4, g_3FA0F4, g_3FA104, g_3F9DD4, g_3F9DE4;
int g_localOwnerId;
CSnapshotBuffer g_snapshot;
CSnapHeader *g_snapshotInHeader;
void *g_snapshotInData;
struct CFrontEndRequest { int m_data[8]; };
CFrontEndRequest g_frontEndRequest;
extern "C" char g_frontEndFlowStorage[0x100];
char g_frontEndFlowStorage[0x100];
#pragma comment(linker, "/alternatename:?g_frontEndFlow@@3VCStateMachine@@A=_g_frontEndFlowStorage")

// r4_gm globals owned by other TUs.
float g_73B8AC;
int   g_73B938;
bool  g_race_4D0767, g_race_4D13B7, g_40FC80;

// Stand-ins
CPlayerKey g_localPlayerKey;
float g_minBoostTime = 1.0f;
float g_boostBarSizes[4] = { 240.0f, 360.0f, 600.0f, 720.0f };
float g_boostEarningMult[4] = { 1.0f, 1.5f, 2.5f, 3.0f };
float g_boostRate[4] = { 36.0f, 36.0f, 36.0f, 36.0f };
SBlock200 g_block73B8A0, g_block565064;
bool CModeCOnline::Func_29F30(int kind, CCarEntity *a, CCarEntity *b, int d)
{
    CONV_STACK(kind); CONV_STACK(a); CONV_STACK(b); CONV_STACK(d);
    g_fp();
    g_sink13 = kind + d + (int)a + (int)b;
    return g_sink13 != 0;
}
void DetachNextPart(CRacer *racer) { g_sink13 = (int)racer; g_fp(); }      // racer=EAX
void Func_197840(CRaceProgress *progress)                                 // progress=ESI
{
    g_fp();
    g_sink13 = progress->kind;
    g_fp();
    g_sink13 += progress->rank;
}
// 0x18BB0: this=ECX, id=EDX, real body
int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return value;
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
inline SNetSlot *CNetSession::FindSlot(int id)
{
    for (int i = 0; i < m_numSlots; i++) {
        if (id == m_slots[i].id)
            return &m_slots[i];
    }
    return 0;
}
void CNetSession::ResetSlots() { g_sink13 = (int)FindSlot(3); }       // keeps FindSlot emitted
void CStateMachine::Notify(int a, int b) { g_sink13 = a + b; }
void CModeCOnline::Func_29BF0() { g_fp(); g_sink13 = 3; }
void CNetSession::Func_FCE80(int flag)
{
    CONV_STACK_THIS();
    CONV_STACK(flag);
    g_fp();
    g_sink13 = m_numPlayers + flag;
}
int CLobbyClient::GetHostPlayerId() { g_fp(); return g_sink13; }
void Func_17ACE0(void *effect) { g_sink13 = (int)effect; g_fp(); }
const CRaceResult *volatile g_lastResult;
void __stdcall SetRaceResult(const CRaceResult *result, CRaceProgress *progress)
{
    CONV_STACK(progress);
    g_lastResult = result;
    g_fp();
    if (g_lastResult)
        ((char *)progress)[0x11F] = 1;
}
bool CNetSession::Func_FD660() { g_fp(); g_sink13 = m_numPlayers; return m_isHost; }
void CNetSession::Func_FE520()          // this=EDI (the loop takes ESI)
{
    char *p = (char *)this;
    g_fp();
    for (int i = 0; i < 4; i++) {
        g_fp();
        g_sink13 += p[i];
    }
    g_sink13 = p[5];
}
void CNetPlayer::Func_1002F0()          // this=ESI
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
void __stdcall SetupFrontEnd(CFrontEndRequest *req) { g_sink13 = (int)req; CONV_STACK(req); g_fp(); }
void CRacer::Retire(int reason) { CONV_STACK(reason); g_sink13 = (int)this; g_fp(); }
void FeExitScreenWhenIdle() { g_fp(); g_sink13 = 72; }
void CFeObject::Reset() { g_sink13 = (int)this; g_fp(); }
void CRaceClock::Update() { g_sink13 = 1 << (int)this; g_fp(); }
// 0x210E0 / 0x21140: the real bodies (src/app/app_005.cpp), so the clobber set is the real one.
float CPad::Button18()
{
    float v = Value(18);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}
float CPad::Button19Press()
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
    f80 = hdr.f08;
    if (data == 0) {
        g_fp();
        unsigned p = (unsigned)g_sink13;
        data = (void *)p;
        f60 = 0;
        base = p;
        f74 = 0;
        end = p;
        highWater = p;
    }
    return true;
}

// 0x17310 CRaceObj::IsShowingReplay (this=EAX, ret AL): mode kept in ESI across its virtual calls.
int (*volatile g_replayModeSlot)(void *mode);
bool CRaceObj::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CGameMode *m = cur->mode;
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
// 0x29DF0 (this=ECX, two stack arguments, ret 8): the base slot 23.
void CModeCOnline::Func_29DF0(CRacer *a, CRacer *b)
{
    CONV_STACK(a); CONV_STACK(b);
    g_fp();
    g_sink13 = (int)a + (int)b;
}
void (CModeCOnline::*volatile g_pFunc29DF0)(CRacer *, CRacer *) = &CModeCOnline::Func_29DF0;
// CRT qsort (0x2434C0, outside LTCG): cdecl, pointer arguments escape.
static void *volatile g_crtEsc13[4];
extern "C" void __cdecl qsort(void *base, size_t n, size_t size, int (__cdecl *cmp)(const void *, const void *))
{
    g_crtEsc13[0] = base;
    g_sink13 = n + size;
    g_sink13 += cmp(base, (char *)base + size);
}
PIN_FUNC(qsort);

#include "gamemodes/moderules.standins.h"

// Overrides of 0x3A9EA0 / 0x3A98A0 that belong to other TUs.
bool C_vt_003A9EA0::V01() { return true; }
void C_vt_003A9EA0::V02() { g_sink13 = 2; }
void C_vt_003A9EA0::OnQuit() { g_sink13 = 7; }
bool C_vt_003A9EA0::V33(int) { return false; }
void C_vt_003A9EA0::V49(int, int) { g_sink13 = 49; }
void C_vt_003A9EA0::V50(int, unsigned char) { g_sink13 = 50; }
void C_vt_003A9EA0::V51() { g_sink13 = 51; }
bool C_vt_003A9EA0::V52() { return false; }
bool C_vt_003A98A0::Slot63() { return false; }
C_vt_003A9EA0 g_mode9ea0;
C_vt_003AA240 g_modeAA240;
C_vt_003A9528 g_mode9528;
C_vt_003A98A0 g_mode98a0;
CRaceResult g_result13;

bool (*volatile g_pReturnTrue)() = ModeReturnTrue;
// ResetState keeps the declared convention (this=ECX) in the game, as if its address were taken.
void (CModeCOnline::*volatile g_pResetState)() = &CModeCOnline::ResetState;
// Globals whose address the game takes (they alias the mode's own stores).
void *volatile harness_escape[] = { &g_race, &g_race2E1F0, &g_752D30, &g_752D31, &g_752D80 };
int  (*volatile g_pCompare)(const SRankEntry *, const SRankEntry *) = CompareRankEntries;
int  (*volatile g_pCompareF)(const SRankEntryF *, const SRankEntryF *) = CompareRankEntriesF;
void (C_vt_003AA240::*volatile g_pEvent31)(CRacer *, int) = &C_vt_003AA240::OnEvent31;
void (CModeCOnline::*volatile g_pV20)(CCarEntity *) = &CModeCOnline::OnV20;
void (C_vt_003AA240::*volatile g_pSlot29)(CRacer *) = &C_vt_003AA240::OnSlot29;
void (C_vt_003AA240::*volatile g_pV23)(CRacer *, CRacer *) = &C_vt_003AA240::OnV23;
void (C_vt_003AA240::*volatile g_pV20b)(CCarEntity *) = &C_vt_003AA240::OnV20;
bool (C_vt_003AA240::*volatile g_pV25)(int, CCarEntity *, CCarEntity *, int) = &C_vt_003AA240::OnV25;
void *volatile harness_escape2[] = { &g_5A3764, &g_5A3718, &g_5A376C, &g_73B8A8, &g_snapshot,
                                     &g_localOwnerId, &g_73B938, &g_fe_567822, &g_minBoostTime, g_boostBarSizes,
                                     g_boostEarningMult, g_boostRate, &g_localPlayerKey };

extern "C" __declspec(dllexport) int HarnessEntry(CGameMode *mode, int a, int b, CRacer *racer, CCarEntity *car, CCarEntity *car2)
{
    int r = 0;
    r += mode->Slot63();
    r += g_pReturnTrue();
    r += g_netSession.GetHostId();
    g_mode9ea0.Slot63();
    g_modeAA240.V01();
    g_modeAA240.V10();
    g_modeAA240.Slot11();
    g_modeAA240.V30(racer);
    g_modeAA240.DrainBoost(racer, a, b);
    mode->OnQuit();
    g_mode9528.ResetState();
    r += g_mode9528.Func_2A140();
    g_mode9528.Func_2A160();
    g_mode98a0.ClearFlags();
    // r2_game
    (g_modeAA240.*g_pEvent31)(racer, a);
    mode->V32(a, b);
    mode->V04();
    mode->V03();
    mode->OnQuit();
    r += mode->V01();
    CModeCOnline *on = (CModeCOnline *)mode;
    r += on->Func_2A580();
    r += on->Func_2B2B0();
    MarkPlayersPending();
    MarkPlayersPending2();
    MarkPlayersPending4();
    ReceiveSnapshot();
    r += Func_2AB80();
    ReturnToFrontEndIfNeeded();
    g_mode98a0.V01();
    (g_mode98a0.*g_pV20)(car);
    (g_modeAA240.*g_pV20b)(car);
    (g_modeAA240.*g_pV25)(a, car, car2, b);
    g_modeAA240.V19(car);
    r += g_modeAA240.Slot60(a);
    r += g_pCompareF(0, 0);
    // r4_gm
    (g_modeAA240.*g_pSlot29)(racer);
    (g_modeAA240.*g_pV23)(racer, (CRacer *)car);
    r += on->Func_2A060(true, true);
    r += on->Func_2A060(false, true);
    on->Func_2AC30();
    r += Func_2B4C0(g_73B8AC, g_netSession.m_localPlayerId);
    return r;
}
