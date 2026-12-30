// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/gamemodes/crashmode.cpp.
#define HAVE_RESETFORRACE
#define HAVE_GM007_SLOTS
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define NEED_BOTHKINDZERO_B
#define OWN_g_slotCars            // (b6x) config/inobject_keep.txt
#include "core/inobject.h"
#include "gamemodes/moderules.standins.h"
extern const float g_k3A7964 = 30.0f;   // 0x003A7964 (rdataconst.h)
extern const float g_k3A7ED8 = 0.01f;   // 0x003A7ED8
extern const float g_k385A00;    // 0x00385A00
extern const float g_k395E88;    // 0x00395E88
#include "score/combo.h"
#include "audio/sfxplayer.standins.h"
#include "common/conv.h"
#include "common/pin.h"
#include "gamemodes/offlinemodes.h"
#include "gamemodes/racestats.h"
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "gamemodes/onlinemodeglobals.h"
#include "race/playerflow.h"
#include "vehicle/snapshotbuffer.h"
#include "audio/soundmgr.h"
#include "game/savegame.h"
#include "audio/sound3d.h"
#include "hud/hudplayer_min.h"
#include "world/entitymgr.h"
#include "frontend/menuflow.h"
#include "render/graphicsmgr.h"
#include "game/input.h"
#include "hud/playercars.h"
#include "frontend/online/lobbypage.h"
#include "game/eventrequest.h"
#include "frontend/flow.h"
#include "frontend/carview.h"
#include "app/racetask.h"
#include "score/boostbar.h"
#include "vehicle/vehiclemodel.h"
#include "ai/aiplanner.h"
#include <string.h>

// Raw storage for the polymorphic g_playerFlows.
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCB3PlayerCameraManager@@A=_g_playerFlowsStorage")

static int g_sink9;
void CStateMachine::Notify(int a, int b) { g_sink9 = a + b; }
CB3Game g_game;
// esc329: re-escaped g_worldReady (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// g_raceClockNewRate escaped again (esc316): it is g_raceClock.m_newRate (CRaceClock +0x24), a field of an address-taken object.
void *volatile harness_escape[] = { &g_timeStep, &g_game, &g_raceState, &g_crashSceneActive, &g_hudManager, g_slotCars, &g_raceClockNewRate, &g_worldReady };

static void (*volatile g_fp)();
static int g_sink;
static int g_sink2, g_sink3, g_sink4;
static int g_sink5, g_sink6;            // esc144: InduceTrafficVehicleCrash's EBP/EDI locals

// 0x197750 stand-in: result=EAX, progress on the stack, ret 4.
const CRaceResult *volatile g_lastResult;
void __stdcall HandleCrashStart(const CRaceResult *result, CRaceProgress *progress)
{
    CONV_STACK(progress);
    g_lastResult = result;
    g_fp();
    if (g_lastResult)
        ((char *)progress)[0x11F] = 1;
}

// 0x197920 stand-in: progress=ECX, arg=EDX.
void __fastcall HandleNonFatalCollision(CRaceProgress *progress, int arg)
{
    g_sink = (int)progress + arg;
    g_fp();
}

extern float g_soundPitchScale;

// 0x197840: progress=ESI.
void HandleCrashReset(CRaceProgress *progress)
{
    g_fp();
    g_sink = progress->kind;
    g_fp();
    g_sink += progress->rank;
}

// 0x18E050: this=EAX, reason on the stack, ret 4.
void CRacer::Retire(int reason)
{
    CONV_STACK(reason);
    g_sink = (int)this;
    g_fp();
    g_sink = reason;
}

// 0x242E0: this=ECX, ret 8. esc601: the stand-in reads `this` (the real body calls the virtual
// Slot44), so LTCG keeps it in ECX like the game (it had regs[-]: OnRaceEvent 0x278B0's this/b swap).
void CB3StageLogic::RecordGoals(const CRaceEvent *event, CRacer *racer)
{
    CONV_STACK(event);
    CONV_STACK(racer);
    g_sink = g_sink << (int)this;
    g_fp();
    g_sink = (int)event + (int)racer;
}

// 0x279C0 (this=EDX), 0x27A60 (this=EDX, returns AL), 0x27920 (this=ESI): shaped like the real bodies.
void CB3StageLogic::OnWorldPrepared() { g_fp(); g_sink = 27; }
CB3HUDManager g_hudManager;
CRacerSlotRec g_slotCars[8];
// 0x53D20: state=EAX, this=EDI.
void CB3HUD::SetState(int s)
{
    g_sink = s;
    __asm xor esi, esi
    g_fp();
    *(int *)(pad + 4) = g_sink;
    *(int *)(pad + 8) = g_sink;
    g_fp();
    *(int *)(pad + 0xC) = *(int *)(pad + 4);
}

// Globals owned by other TUs.
CGraphicsManager g_graphicsManager;
__declspec(align(16)) char g_menuFlowStorage[0x4000];
#pragma comment(linker, "/ALTERNATENAME:?g_menuFlow@@3VCB3MenuFlowFSM@@A=?g_menuFlowStorage@@3PADA")
// esc329: re-escaped g_aftermathTint (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape2[] = { &g_replayRunning, &g_replayPlaying, &g_worldTime, &g_padOfPlayer1,
                                     g_pads, g_playerCars, &g_game.splitScreenStage, &g_graphicsManager, g_menuFlowStorage, &g_aftermathTint };
static volatile float g_padv;

// 0x146E0: this and the id on the stack, arg=EDI, ret 0xC.
void CStateMachine::SetState(CgsID id, int arg)
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    int t = g_sink2;
    g_fp();
    g_sink = arg;
    t += g_sink;
    g_fp();
    g_sink += arg;
    g_sink2 = t;
    g_sink = t + g_sink2;
}
// 0x2F480: this=ESI.
void CGraphicsManager::SetSplitViews()
{
    g_fp();
    g_sink = (int)this;
    g_fp();
    g_sink = m_trailPS;
}
// 0x21140
float CPad::ButtonYPress()
{
    g_sink = g_sink2 << (int)this;
    g_fp();
    return g_padv;
}
// 0x61FC0
void __stdcall OnRaceFinished(const void *request)
{
    CONV_STACK(request);
    g_sink = (int)request;
    g_fp();
}
// 0x23CF0: racer=EAX.
void DetachNextPart(CRacer *racer) { g_sink = (int)racer; g_fp(); }
// 0x17A530 CBoostBar::Add: only named by BarSetFull's dead top-up arm (OnCrashStart 0x27250, f38p).
void CBoostBar::Add(float amount) { g_sink = (int)(m_fill + amount); g_fp(); }
// p79: callees of 0x27500 (shapes copied from onlinemode.drv.cpp).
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
    g_sink = (int)b;
    g_sink += (int)a;
    g_fp();
    return g_sink != 0;
}
// 0x197D20: a=EAX, b=EBX, two stack arguments (caller pops), returns AL.
bool ConfirmTradePaint(CCarEntity *a, CCarEntity *b, float d, bool flag)
{
    CONV_STACK(d); CONV_STACK(flag);
    __asm xor esi, esi
    __asm xor edi, edi
    g_sink = (int)a;
    g_fp();
    g_sink = (int)b;
    g_fp();
    g_sink += (int)b;
    return g_sink != 0;
}
// 0x197BE0: flag=AL, a=ECX, b=EDI, d on the stack (caller pops), returns AL.
bool ConfirmSlam(CCarEntity *a, bool flag, CCarEntity *b, float d)
{
    CONV_STACK(d);
    __asm xor esi, esi
    g_sink3 = (int)b + flag;
    g_sink = g_sink2 << (int)a;
    g_fp();
    g_sink += (int)b;
    return g_sink != 0;
}
// 0x10DCA0: two zeros in EDI/ESI, three stack arguments, ret 0xC.
void __stdcall StartCrashOfRaceCar(CB3CrashActionDirector *table, CSlotCar *car, int slot, const CSlotContact *pair, const CRaceResult *info)
{
    int contactPair = (int)pair, crashInfo = (int)info;
    CONV_STACK(table); CONV_STACK(car); CONV_STACK(slot);
    g_fp();
    g_sink = crashInfo;
    g_sink2 = contactPair;
    g_fp();
    g_sink2 += crashInfo;
    g_sink += contactPair;
}
// 0x125100: this=ESI, three stack arguments, ret 0xC.
void CSlotCar::FireAirRamWithDirection(int a, float b, void *c)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    g_fp();
    g_sink = (int)this;
    g_fp();
    g_sink2 = (int)this;
}

// ---- p163_gm: 0x24BB0 ----
#define g_snapshotReplaying IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C
int g_roadRageTakedownPoints[16] = { 100, 250, 500, 1000, 1250, 1500, 1750, 2000, 0, 0, 0, 0, 0, 0, 0, 0 };
// 0x198390: progress=EAX, clobbers like a call.
void FillCrashScore(CRaceProgress *p)
{
    g_sink = (int)p;
    g_fp();
}
// q31x: 0x26CC0, 0x26D30, 0x26A70, 0x25970 and 0x27500 need no pins any more: they are virtual (CModeRaceSlots, CB3OfflineSingleCrashLogic, CB3OfflineRoadRageLogic).

// (q15x) src/score/combo.cpp is a file of its own beside this one (<file>.combo_src.cpp): its headers declare CVehicle again.

// ---- p5_gm stand-ins and globals ----
float g_boostBarSizes[4] = { 240.0f, 360.0f, 600.0f, 720.0f };
float g_boostEarningMult[4] = { 1.0f, 1.5f, 2.5f, 3.0f };
float g_boostRate[4] = { 36.0f, 36.0f, 36.0f, 36.0f };
float g_minBoostTime = 1.0f;
float g_takedownBoost = 720.0f;
#define g_trafficSpawnStopped IN_OBJECT(g_world, 0x3b19e, char *)  // 0x00649B9E
// 0x17310 CB3Game::IsCrashMode: this=EAX, ret AL (shape from hud_standins.h).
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
    return false;
}
extern float g_lapMedalTimes[];
extern int g_roadRageMedalTakedowns[];
#define g_startDamagePercent IN_OBJECT(g_eventRequest, 0x38, int *)  // 0x00463B28
#include "core/vec4init.h"
static volatile float s_kPartAxisY[4]; extern const CVec4F kPartAxisY(s_kPartAxisY[0], s_kPartAxisY[1], s_kPartAxisY[2], s_kPartAxisY[3]);
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
// esc329: re-escaped g_raceClockHeld, g_ambientMuted, g_trafficSpawnStopped (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape3[] = { &g_waitsForTrack, &g_raceClock, &g_currentEvent, g_boostBarSizes,
                                     g_boostEarningMult, g_boostRate, &g_minBoostTime, &g_takedownBoost, &g_snapshotReplaying, &g_session, g_roadRageTakedownPoints, g_lapMedalTimes, g_roadRageMedalTakedowns, &g_startDamagePercent, (void *)&kPartAxisY,
                                     g_feShowCars, &g_frontEndShared.m_screen, (void *)&g_timeNow, &g_carMgr, &g_raceClockHeld, &g_ambientMuted, &g_trafficSpawnStopped };

// 0x1B4260: this in EBX, callee-pop (the real body)
CState *CStateMachine::FindState(CgsID id)
{
    for (const CStateEntry *e = m_table; e->m_id != 0; e++) {
        if (e->m_id == id)
            return reinterpret_cast<CState *>(reinterpret_cast<char *>(this) + e->m_offset);
    }
    return 0;
}
void CRaceClock::Update() { g_sink = 1 << (int)this; g_fp(); }
// 0x17BB0 (real body): this=EDX, out=EDI, player=AL.
void CInput::GetPads(CPad *out[kNumPads], char player)
{
    if (player < 0) {
        for (char i = 0; i < kNumPads; i++)
            out[i] = &pads[i];
        return;
    }
    if (padAssigned[player]) {
        memset(out, 0, sizeof(CPad *) * kNumPads);
        out[padOfPlayer[player]] = &pads[padOfPlayer[player]];
        return;
    }
    for (char i = 0; i < kNumPads; i++)
        out[i] = &pads[i];
    for (char p = 0; p < kNumPlayers; p++) {
        if (padAssigned[p])
            out[padOfPlayer[p]] = 0;
    }
}
// 0x18CB60: self=EAX, on=ECX (shaped like the real body: compares against a flag, then acts).
static bool g_modelOut;
void SetAIControlled(CB3AICar *self, bool on)
{
    g_sink = (int)self;
    g_sink2 = on;
    g_fp();
}
// 0x179760: this=EAX. Only referenced from the dead `on` arm of Release's SetAIControlled twin.
void CAIPlanner::Reset() { g_sink = (int)this; g_fp(); }
// 0x17ACE0: effect=EAX.
void UpdateComboCollidingPairs(SFxObj *effect) { g_sink = (int)effect; g_fp(); }
// 0x111750: racer=EBX, mgr=ESI, other and zero on the stack, ret 8.
CSlotCar *__stdcall InduceTrafficVehicleCrash(CCarMgr *mgr, CRacer *other, CRacer *racer, int zero)
{
    CONV_STACK(other); CONV_STACK(zero);
    // esc144: the game never writes EBX/ESI (racer/mgr direct) and keeps two values in EBP/EDI across calls.
    int a = g_sink5;
    int b = g_sink6;
    g_fp();
    g_sink = (int)racer;
    g_sink2 = (int)mgr;
    g_sink5 = a;
    g_fp();
    g_sink3 = (int)racer;
    g_sink4 = (int)mgr;
    g_sink6 = b + a;
    g_sink9 = (int)mgr;
    return (CSlotCar *)g_sink2;
}
// 0x27700 / 0x276C0 need no pin: CModeSlots's own virtual Update/StartReplay (esc56).
PIN_FUNC(HandleNonFatalCollision);
// 0x27670 needs no pin: CModeSlots's own virtual Prepare (p562).
// 0x278B0 needs no pin: CModeSlotsBase's own virtual OnTakedown (esc680).

CB3OfflineBurningLapLogic g_m1;
CB3OfflineSingleCrashLogic g_m2;
CB3Offline2PRoadRageLogic g_m3;
CB3OfflineLapEliminatorLogic g_m4;
CB3OfflineSingleRaceLogic g_m5;
CB3OfflineRoadRageLogic g_m6;
typedef void (CB3OfflineSingleCrashLogic::*PFN_F26C20)();
PIN_METHOD(CB3OfflineSingleCrashLogic, EndEvent, PFN_F26C20);
CRaceResult g_result;


// esc20: the tiny slot bodies are virtual overrides. A qualified (direct) call keeps each one in
// the link; being virtual, it keeps its declared thiscall (R1).
static volatile int g_slotSink;
extern "C" __declspec(dllexport) void KeepSlots(CB3StageLogic *m, CB3OfflineBurningLapLogic *c48, CB3OfflineSingleCrashLogic *c170,
    CB3Offline2PCrashPartyLogic *e8, CB3OfflineSingleRaceLogic *c770, CModeSlots *sl, CB3OfflineRoadRageLogic *a8, CRacer *racer, CCarEntity *car)
{
    m->CB3StageLogic::OnPropHit(car);
    g_slotSink += m->CB3StageLogic::GetAIMode();
    m->CB3StageLogic::OnRaceCarFinished(racer, g_slotSink);
    g_slotSink += m->CB3StageLogic::IsUsingTakedownCamera(g_slotSink);
    g_slotSink += c48->CB3OfflineBurningLapLogic::OnRaceCarCollision(g_slotSink, car, car, *(float *)&g_slotSink);
    g_slotSink += (int)c48->CB3OfflineBurningLapLogic::GetBoostEarnScale();
    c170->CB3OfflineSingleCrashLogic::Construct();
    c170->CB3OfflineSingleCrashLogic::Release();
    c170->CB3OfflineSingleCrashLogic::Update();
    g_slotSink += c170->CB3OfflineSingleCrashLogic::HasStageFinished();
    g_slotSink += c170->CB3OfflineSingleCrashLogic::OnRaceCarCollision(g_slotSink, car, car, *(float *)&g_slotSink);
    g_slotSink += c170->CB3OfflineSingleCrashLogic::IsAftermathPlaying();
    g_slotSink += c170->CB3OfflineSingleCrashLogic::GetHUDType();
    g_slotSink += e8->CB3Offline2PCrashPartyLogic::GetHUDType();
    g_slotSink += c770->CB3OfflineSingleRaceLogic::GetRacePositionType();
    sl->CModeSlots::Release();
    g_slotSink += a8->CB3OfflineRoadRageLogic::Prepare();
}

extern "C" __declspec(dllexport) void HarnessEntry(CB3OfflineBurningLapLogic *a, CB3OfflineSingleCrashLogic *b, CB3Offline2PRoadRageLogic *c,
                                                   CB3OfflineLapEliminatorLogic *d, CRacer *racer, CCarEntity *car)
{
    a->OnCrashStart((CCarEntity *)racer, &g_result);
    g_sink += a->GetHUDType();
    g_sink += a->GetTitleType();
    g_sink += a->CB3OfflineBurningLapLogic::CanEndEarly();
    a->CB3StageLogic::OnNonFatalCollision((CCarEntity *)racer, (CB3TrafficVehicle *)g_sink);
    b->StartLoadingTrack();
    g_sink += b->StartReplay();
    g_sink += b->GetTitleType();
    b->OnWorldPrepared();
    b->CB3OfflineSingleCrashLogic::OnPostCrashReset(car);
    g_sink += c->Prepare();
    c->CB3Offline2PRoadRageLogic::UpdatePlayingState();
    g_sink += d->ClearUpCrash(g_sink);
    d->OnWorldPrepared();
    g_sink += c->GetTitleType();
    g_sink += c->StartReplay();
    g_sink += c->CModeRaceSlots::Prepare();
    CB3OfflineSingleRaceLogic *e = &g_m5;
    g_sink += e->GetTitleType();
    g_sink += a->StartReplay();
    g_sink += a->Prepare();
    a->CModeSlots::OnPostCrashReset(car);
    a->CModeSlotsBase::OnTakedown(racer, racer);
    g_sink += b->ClearUpCrash(g_sink);
    a->CB3OfflineBurningLapLogic::OnRaceCarStartNewLap(racer);
    d->CB3OfflineLapEliminatorLogic::OnRaceCarStartNewLap(racer);
    d->CB3OfflineLapEliminatorLogic::Update();
    a->UpdateCameras();
    g_sink += b->Prepare();
    b->EndEvent();
    CB3OfflineRoadRageLogic *f = &g_m6;
    f->CB3OfflineRoadRageLogic::OnTakedown(racer, racer);
    g_sink += f->CB3OfflineRoadRageLogic::OnRaceCarCollision(g_sink, car, car, *(float *)&g_sink);
    f->CB3OfflineRoadRageLogic::OnPlayerCarDeath(racer);
    f->CB3OfflineRoadRageLogic::UpdatePlayingState();
    g_sink += f->CB3OfflineRoadRageLogic::ClearUpCrash(g_sink);
    a->OnIntroFinished();
    b->OnIntroFinished();
    a->OnWorldPrepared();
    a->UpdateSlots();
    ((CModeSlots *)a)->CModeSlots::OnTakedown(racer, racer);
    a->CB3OfflineBurningLapLogic::OnTakedown(racer, racer);
    b->CB3OfflineSingleCrashLogic::OnNonFatalCollision((CCarEntity *)racer, (CB3TrafficVehicle *)g_sink);
    CB3OfflineRoadRageLogic *volatile fv = &g_m6;
    fv->OnPreCrashReset(car);
}

// ---- p207_gm: callees of 0x24400 / 0x25500 ----
#define g_takedownTarget IN_OBJECT(g_eventRequest, 0x170, unsigned char *)  // 0x00463C60
void *volatile g_esc463C60[] = { &g_takedownTarget };   // the game sets the lap limit elsewhere
// 0x241A0 (real body shape): racer=EDX, tail call of slot 3.
void ResetCarDamage(CRacer *racer)
{
    CRacerSlotObject *object = g_racerSlots[racer->progress.slot].m_object;
    racer->progress.carHealth = 1.0f;
    object->StopCrashing();
}
// 0x1714F0: value=EAX, carField=ECX, driver=ESI (used after calls).
void ResetCarInSlice(int value, void *carField, CRacer *driver)
{
    g_sink = value;
    g_sink2 = (int)carField;
    g_fp();
    g_sink3 = (int)driver;
    g_fp();
    g_sink3 += (int)driver;
}
// 0x1204C0: this=EAX, t=XMM0.
static float g_t1204;
void CVehicle::SetForwardSpeed(float t)
{
    g_sink = (int)this;
    g_t1204 = t;
    g_fp();                             // the game's 0x1204C0 calls out: not a leaf
}
void *volatile harness_escape4[] = { g_racerSlots, &g_takedownTarget };

