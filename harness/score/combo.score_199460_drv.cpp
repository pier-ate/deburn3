// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/score/score.cpp (n2_score batch). Call sites shaped like the originals.
extern const float g_k38994C = 2.2369363f;   // 0x0038994C (rdataconst.h; hud/takedowns.cpp has it)
extern const float g_k3A7950 = 20.0f;        // 0x003A7950 (rdataconst.h)
extern const float g_k3A7964 = 30.0f;        // 0x003A7964 (rdataconst.h)
#include "core/consts/randomconsts.h"
#include "core/inobject.h"
#include "common/conv.h"
#include "game/racers.h"
#include "score/scorenet.h"
#include "score/scoreprogress.h"
#include "score/scoregate.h"
#include "vehicle/snapshotbuffer.h"
#include "game/memoryblock.h"
#include "audio/sound3d.h"
#include "gamemodes/racestats.h"
#include "common/pin.h"
#include "score/combo.h"
#include "gamemodes/moderules.standins.h"
#include "gamemodes/memorymanagerxbox.h"
extern CB3Game g_game;
#include "score/replay.standins.h"

extern "C" char g_netSessionStorage[0x31000];
char g_netSessionStorage[0x31000];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")

static void (*volatile g_fp)();
volatile int g_sinkS;
void *volatile harness_escape_score[] = { &g_snapshot, &g_memoryManager.m_snapshotBuffer, &g_memoryManager.mode, g_slotCars };

// 0x18BB0 (game/memorymanager.cpp), this=ECX id=EDX.
int CMemoryBlock::TryAcquire(int id)
{
    if (mode >= 0 && mode != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return address;
}

// 0x1989A0 SlamImpl: the real body is built everywhere since esc479 (its stand-in is gone).
// Callees and data of SlamImpl. CSfxPlayer::Func_140480/140610 (pos=EAX, car=EDX, this and other on the stack, ret 8) are
// the REAL bodies of src/audio/sfxplayer.cpp, linked through score.sfx.cpp (w49aj): seven stand-in bodies
// (esc479/w25a/w49af) never gave pos=EAX car=EDX; the real ones do (conv SAME, sizes 0x186 / 0x194 as the game's).
#include "audio/sfxplayer.h"
extern "C" char g_playerFlowsStorage[0xC50 * 2];        // 0x004CFB20 (CB3PlayerCameraManager has virtuals: storage, not objects)
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCB3PlayerCameraManager@@A=_g_playerFlowsStorage")
float g_boostBarSizes[4];               // 0x003F72E4
void *volatile harness_escape_slam[] = { g_playerFlowsStorage, g_boostBarSizes };
// 0x194600 ScoreLapEvent is real source now (p555); the pin keeps its stdcall convention for CheckLapGate.
PIN_FUNC(ScoreLapEvent);
PIN_FUNC(TradingPaintImpl);
// UpdateTakeDownStats 0x197430 is real (src); its data:
#define g_scoreNumRacers IN_OBJECT(g_world, 0x12b79c, int *)  // 0x0073A19C
extern float g_takedownContactMin;
// the game reloads these after stores through the progress/racer pointers (address-taken there)
// (h6a: also g_worldTime and the racer count at 0x73A188, ScoreUpdate 0x1935F0)
#define g_scoreNumSplits IN_OBJECT(g_world, 0x12b788, int *)  // 0x0073A188
void *volatile harness_escape_takedown[] = { &g_takedownContactMin, &g_scoreNumRacers, &g_worldTime, &g_scoreNumSplits };
// 0x17ABB0: result = EDI, effect = ESI (never written, used twice after the call).
void FxBeginResult(const CRaceResult *result, SFxObj *effect)
{
    g_fp();
    *(volatile int *)effect = 1;
    *(volatile int *)result = 2;
    *(volatile int *)((char *)effect + 4) = 3;
    *(volatile int *)((char *)result + 4) = 4;
}

extern int g_tailgatePoints[];
void ScoreComboAttach(CScoreCombo *combo, CRacer *racer);
bool ScoreAwardIsPlain(int msg);
void ScoreTailgateAward(CScoreCombo *combo, void *tracker);
float TruncateTimeToHundredths(float t);
// 0x1942F0 CRaceProgress::RacerAhead (this = x in EDI; src/score/score.cpp; declared in game/racers.h)
void HandlePropHit(CRaceProgress *p);
void PostTakedownDenied(CScoreCombo *combo);
void PostLuckyEscape(CScoreCombo *combo);
void __fastcall HandleNonFatalCollision(CRaceProgress *progress, int arg);
void ProgressStartLap(CRaceProgress *p);
extern float g_maxCrashWaitTime;
extern float g_propHitBoost;
extern int g_propHitPoints;
extern int g_youWereLuckyPoints;
extern int g_takedownDeniedPoints;
PIN_FUNC(HandleNonFatalCollision);

// ---- p107_score ----
#include "app/racetask.h"
#define g_snapshotReplaying IN_OBJECT(g_world, 0x3c90c, bool *)  // 0x0064B30C
extern int g_positionPoints[];
void FillCrashScore(CRaceProgress *p);
void __stdcall ScorePositionAwards(CRaceProgress *p);
void HandleCrashReset(CRaceProgress *p);
void ScoreWindowAwards(CRaceProgress *p);
bool __fastcall RaceProgressAhead(const CRaceProgress *b, const CRaceProgress *a);
bool ConfirmGrinding(CRacer *a, CRacer *b);
void *volatile harness_escape_p107[] = { &g_session, &g_snapshotReplaying, &g_currentEvent, g_positionPoints };

// ---- p113_score ----
extern float g_grindBoostRate;         // 0x3F75CC (p131; below g_frameTime like the original)
extern float g_boostStartBoost;
extern int g_boostStartPoints;
// 0x1994D0 CAwardTracker::Credit (this=ECX, four stack arguments, ret 0x10) is in src since mvploop82; its
// callees and data are in score.credit.cpp.
// esc583: the game keeps Credit's declared thiscall (ecx + 4 stack args, ret 0x10) at its one call site
// (0x198F0A); unpinned, LTCG gave it victim in EAX and ScoreTakedown its `mov eax,edi` arg setup.
typedef void (CAwardTracker::*PFN_CAwardTracker_Credit)(CScoreCombo *, CRacer *, unsigned char, unsigned char);
PIN_METHOD(CAwardTracker, Credit, PFN_CAwardTracker_Credit);
void HandleBoostStart(CRaceProgress *p);
bool ScoreTakedown(CRacer *victim, CRaceProgress *p);
void ScoreComboUpdate(CScoreCombo *c);
void ScoreCrashEscapeAward(CScoreCombo *combo, int idx);
// Thresholds CB3Score::Prepare hands to the fast-boost tracker (addresses are masked).
float g_fastBoostMinima[4];
void *volatile harness_escape_p113[] = { &g_grindBoostRate, &g_boostStartBoost, &g_boostStartPoints, &g_frameTime };

// ---- p131_score ----
#include "score/scoreprogress.h"
void __stdcall CalculateScoreForTakedowns(CRaceProgress *p);
void UpdateGrinding(CRaceProgress *p);
// SMeetArg: score/scoreprogress.h (esc688)
int CarsMeeting(CCarEntity *b, CCarEntity *a, SMeetArg arg);
bool ConfirmSlam(CCarEntity *a, bool flag, CCarEntity *b, float strength);
bool ConfirmTradePaint(CCarEntity *a, CCarEntity *b, float strength, bool flag);

// ---- m17: CalculateScoreForAir 0x196940 ----
void CalculateScoreForAir(CRaceProgress *p, float dt);
extern float g_airMinDistance;
extern float g_airBoostRate;
extern int g_airAwards[];
int   g_rumbleAirBigAirJoltType0Samll1Large;       // 0x004A1CA8
float g_rumbleAirBigAirFadeTimeS;                  // 0x004A1CAC
float g_rumbleAirBigAirBaseJoltAmount00To10 = 1.0f; // 0x003C8454
float g_rumbleAirBigAirJoltTimeS = 0.05f;          // 0x003C8458
// 0x17EC0 / 0x17F00 / 0x17F60: the game_004 bodies (Jolt's convention comes from them: this=EAX,
// amount=XMM0, mask=EDX; type, player, time, delay, fade on the stack, ret 0x14).
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
void CInput::JoltSmall(char player, float time, unsigned mask)
{
    if (rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
        return;
    if (CanRumble(player, mask) && time > smallTime[player])
        smallTime[player] = time;
}
void CInput::JoltLarge(char player, float amount, float time, float fade, unsigned mask)
{
    if (rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
        return;
    if (CanRumble(player, mask) && amount > largeAmount[player]) {
        largeTime[player] = time;
        largeFade[player] = fade;
        largeAmount[player] = amount;
        if (amount > 0.999999f)
            largeAmount[player] = 0.999999f;
    }
}
void CInput::Jolt(int type, int player, float amount, float time, float delay, float fade, unsigned mask)
{
    CONV_STACK(type); CONV_STACK(player); CONV_STACK(delay);
    switch (type) {
    case 0: JoltSmall(player, time, mask); break;
    case 1: JoltLarge(player, amount, time, fade, mask); break;
    }
}

// ---- p226_score ----
extern float g_tradeBoost;              // 0x3F742C
extern int g_tradePoints;                 // 0x3F7438
extern int g_boostingHitPoints;            // 0x3F7444
void *volatile harness_escape_p226b[] = { &g_tradeBoost, &g_tradePoints, &g_boostingHitPoints };
void CalculateScoreForOncoming(CRaceProgress *p, float dt);
void CalculateScoreForDrift(CRaceProgress *p, float dt);
extern float g_oncomingMinSpeed;       // 0x3F73A8
extern float g_oncomingMinDistance;
extern float g_oncomingBoostRate;
extern float g_driftMinSpeed;          // 0x3F73B4
extern float g_driftMinDistance;
extern float g_driftBoostRate;
extern int g_oncomingAwards[];   // 0x3F74A0
extern int g_driftAwards[];      // 0x3F74B0
void *volatile harness_escape_p226[] = { &g_oncomingMinSpeed, &g_oncomingMinDistance, &g_oncomingBoostRate, &g_driftMinSpeed, &g_driftMinDistance, &g_driftBoostRate, g_oncomingAwards, g_driftAwards };

// ---- m19: DetectAndScoreTailgating 0x1959A0 ----
#include "ai/aituning.h"
#define g_racerSlotCars IN_OBJECT(g_world, 0x3c98c, char (*)[8 * 0x30])  // 0x0064B38C
extern float g_tailgateMaxDistance;
extern float g_tailgateConeAngle;
extern float g_tailgateBoostRate;
extern float g_tailgateMinTime;
extern const unsigned g_hornPatterns[];
int   g_nextHornPattern;
CRandom g_aiRandom;
// 0x48760 CRandom::Float (this=EAX, result on x87): the game's leaf body.
extern inline __declspec(noinline) float CRandom::Float()   // w24a: the real leaf body
{
    return (float)Int() * krRandomIntToUnit;
}
void DetectAndScoreTailgating(CRaceProgress *p);
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_nextHornPattern
void *volatile harness_escape_m19[] = { g_racerSlotCars, &g_tailgateMaxDistance, &g_tailgateConeAngle, &g_tailgateBoostRate, &g_tailgateMinTime, &g_aiRandom };

void UnregisterScoreTuning();                   // 0x192320 (src/score/score.cpp)
void RegisterScoreTuning();                     // 0x190430 (src/score/score.cpp; registers the score tuning)

// 0x1965F0 (progress=ESI, idx=EDI, m and b pushed, ret 8); caller 0x195490's escape loop (an MVP draft).
struct CMatrix;
// Reached only through DetectAndScoreCrashEscape's two call sites (as in the game): a direct driver call
// would be a third call site and change the convention LTCG picks (esc246, ddc's driver).
// 0x194A80 (progress=ESI): called from CB3Score::Update 0x1935F0 (an MVP draft), p555.
void DetectNonSlamTakedowns(CRaceProgress *p);
// p556: data the near-miss / crash-escape drafts read (0x194EE0, 0x195490).
extern float g_nearMissChainTime;           // 0x3F73D0, defined in score.p510.cpp
extern float g_nearTrafficMargin;       // defined in score.p510.cpp
#define g_nearTraffic IN_OBJECT(g_world, 0x3b08e, unsigned char (*)[6][8])  // 0x00649A8E
#define g_numNearTraffic IN_OBJECT(g_world, 0x3b13c, unsigned char (*)[6])  // 0x00649B3C
#define g_nearTrafficLists IN_OBJECT(g_world, 0x3c910, unsigned char (*)[0x70])  // 0x0064B310
#define g_trafficCarsById IN_OBJECT(g_world, 0x123490, char *(*)[256])  // 0x00731E90
void *volatile harness_escape_nm[] = { &g_nearMissChainTime, g_nearTraffic, g_numNearTraffic, g_nearTrafficLists,
                                       g_trafficCarsById, &g_nearTrafficMargin };
struct CB3TrafficVehicle;
bool DetectNormalNearMiss(CRaceProgress *p, CB3TrafficVehicle *tc);   // 0x195DD0 (progress=EAX, traffic driver=ECX)
void DetectAndScoreNearMiss(CRaceProgress *p);       // 0x194EE0 (progress=ESI)
void DetectAndScoreCrashEscape(CRaceProgress *p);    // 0x195490 (progress=EAX)
extern "C" __declspec(dllexport) void HarnessEntryTakedowns(CRaceProgress *p)
{
    DetectNonSlamTakedowns(p);
    DetectAndScoreNearMiss(p);
    DetectAndScoreCrashEscape(p);
}
// second call sites: a single-caller function would be inlined into the entry (symbol not found)
extern "C" __declspec(dllexport) void HarnessEntryNearMiss2(CRaceProgress *p)
{
    DetectAndScoreNearMiss(p);
    DetectAndScoreCrashEscape(p);
    g_sinkS = DetectNormalNearMiss(p, (CB3TrafficVehicle *)((char *)p + 0x100));
}
// ScoreLapEvent 0x194600 (p555) callees: CRacer::Retire 0x18E050 (this=EAX, reason on the stack, ret 4) and the
// single race's second rules object.
void CRacer::Retire(int reason) { CONV_STACK(reason); g_sinkS = (int)this; g_sinkS = reason; g_fp(); }
extern "C" char g_mode4D4BD8Storage[0x100];     // 0x004D4BD8 (only its address is compared; CB3StageLogic has virtuals)
char g_mode4D4BD8Storage[0x100];
#pragma comment(linker, "/alternatename:?g_lapEliminatorLogic@@3VCB3StageLogic@@A=_g_mode4D4BD8Storage")
void *volatile harness_escape_p555[] = { &g_timeStep };
#define g_racerSlotRecords IN_OBJECT(g_world, 0x3c980, char (*)[0x30 * 8])  // 0x0064B380
void *volatile harness_escape_nearmiss[] = { g_racerSlotRecords };

// p566: 0x1935F0 ScoreUpdate (progress=EAX), promoted out of B3_MVP; its callees without stand-ins are unresolved.
void ScoreUpdate(CRaceProgress *progress);
extern "C" __declspec(dllexport) void HarnessEntryScoreUpdate(CRaceProgress *progress)
{
    ScoreUpdate(progress);
}

#pragma inline_depth(0)
extern "C" __declspec(dllexport) float HarnessEntry_score_199460(CRacer *a, CRacer *b, int k)
{
    float r = 0;
    // 0x1029f9: ecx = [x+0x6f0]+0x10d0, eax = racer
    a->progress.LinkRacer(b);
    // 0x18f4de: eax = &a->progress, ecx = &b->progress
    if (b->progress.CheckIfNeedRevenge(&a->progress))
        r += 1;
    // 0x197e12 / 0x197dd0 / 0x11839a: push 1.0f; eax = progress
    if (a->progress.TookSlamWithin(1.0f)) r += 2;
    if (a->progress.TradedPaintWithin(1.0f)) r += 3;
    if (b->progress.ResetWithin(1.0f)) r += 4;
    // 0x164270: lap progress
    r += a->progress.GetLapProgress();
    // net flag setters: mov edi,[racer slot]; mov esi,0x572980
    int slot = *((signed char *)a + 0x19bc);
    // 0x1979e0 (eax = opponent+0x10d0, ecx = other opponent)
    if (k == 20) ScoreMarkTouching(&((CCarEntity *)a)->m_racer->progress, ((CCarEntity *)b)->m_racer);
    if (k == 21) { ThresholdUpdate((CThresholdTracker *)((char *)&a->progress + 0x598), r + 3.0f); r += ((CThresholdTracker *)((char *)&a->progress + 0x598))->value; }
    if (k == 22) CheckLapGate(&a->progress);
    if (k == 23) CheckNextGate(&a->progress);
    if (k == 24) g_snapshot.Prepare();
    if (k == 40) UnregisterScoreTuning();       // 0x1564b2: plain call, no arguments
    if (k == 41) RegisterScoreTuning();           // 0x16538: plain call, no arguments
    if (k == 31) HandleCrashStart((const CRaceResult *)b, &a->progress);
    // esc223/esc226: the first stack argument is the other racer's progress, the second the value (as the net
    // callers in 0x102810 push them).
    if (k == 25) RegisterNetworkSlam(true, g_raceState.racers[slot], &a->progress, 0);
    if (k == 26) RegisterNetworkSlam(true, a, &g_raceState.racers[slot]->progress, 0);
    if (k == 27) RegisterNetworkTradingPaint(true, g_raceState.racers[slot], &a->progress, 0);
    if (k == 28) RegisterNetworkTradingPaint(true, a, &g_raceState.racers[slot]->progress, 0);
    if (k == 29) NetFlagSet_A(&g_netSession, slot, b->progress.isPursuer);
    if (k == 30) NetFlagSet_B(&g_netSession, slot, b->progress.isPursuer);
    if (k == 40) r += a->progress.LapFraction();
    if (k == 41) r += TruncateTimeToHundredths(r);
    if (k == 42) ScoreComboAttach((CScoreCombo *)((char *)a + 0x124), b);
    if (k == 43 && ScoreAwardIsPlain(slot)) r += 1;
    if (k == 44) ScoreTailgateAward((CScoreCombo *)((char *)a + 0x124), (char *)a + 0x598);
    if (k == 50 && a->progress.RacerAhead(&b->progress)) r += 5;
    if (k == 51) HandlePropHit(&a->progress);
    if (k == 52) PostTakedownDenied((CScoreCombo *)((char *)a + 0x124));
    if (k == 53) PostLuckyEscape((CScoreCombo *)((char *)a + 0x124));
    if (k == 54) HandleNonFatalCollision(&((CCarEntity *)a)->m_racer->progress, (int)b);
    if (k == 55) ProgressStartLap(&a->progress);
    if (k == 60) ScorePositionAwards(&a->progress);
    if (k == 61) HandleCrashReset(&a->progress);
    if (k == 62) ScoreWindowAwards(&a->progress);
    if (k == 63 && b->progress.IsAheadOf(&a->progress)) r += 6;
    if (k == 64 && ConfirmGrinding(a, b)) r += 7;
    if (k == 65) a->progress.SetFinished(slot);
    if (k == 70) HandleBoostStart(&a->progress);
    if (k == 71 && ScoreTakedown(a, &b->progress)) r += 8;
    if (k == 72) { CB3FinishedScore fs; if (fs.Prepare(slot)) r += 9; g_sinkS = (int)&fs; }
    // 0x18d707: movsx eax,[racer+0x19bc]; lea edi,[racer+0x10d0]
    if (k == 75 && ((CB3Score *)&a->progress)->Prepare(slot)) r += 13;
    if (k == 73) ScoreComboUpdate((CScoreCombo *)((char *)a + 0x124));
    if (k == 74) ScoreCrashEscapeAward((CScoreCombo *)((char *)a + 0x124), slot);
    if (k == 80) CalculateScoreForTakedowns(&a->progress);
    if (k == 81) UpdateGrinding(&a->progress);
    if (k == 90) CalculateScoreForOncoming(&a->progress, r);
    if (k == 91) CalculateScoreForDrift(&a->progress, r);
    if (k == 92) CalculateScoreForAir(&a->progress, r);
    if (k == 93) CalculateScoreForAir(&b->progress, r + 1.0f);
    if (k == 94) DetectAndScoreTailgating(&a->progress);
    if (k == 95) DetectAndScoreTailgating(&b->progress);
    if (k == 82) { SMeetArg m = { slot }; r += CarsMeeting((CCarEntity *)b, (CCarEntity *)a, m); }
    if (k == 83 && ConfirmSlam((CCarEntity *)a, slot != 0, (CCarEntity *)b, (float)slot)) r += 10;
    if (k == 84 && ConfirmTradePaint((CCarEntity *)a, (CCarEntity *)b, (float)slot, k != 0)) r += 11;
    if (k == 85) { if (((CRacerEndBlock *)((char *)&g_raceState.racerPool[0] + 0x16D0))->SwapStolenScores(true, &g_raceState.racerPool[0])) r += 12; }
    if (k == 86) FillCrashScore(&a->progress);
    switch (k) {
    case 0: NetFlag10_A(&g_netSession, slot); break;
    case 1: NetFlag10_B(&g_netSession, slot); break;
    case 2: NetFlag08_A(&g_netSession, slot); break;
    case 3: NetFlag08_B(&g_netSession, slot); break;
    case 4: NetFlag01_A(&g_netSession, slot); break;
    case 5: NetFlag01_B(&g_netSession, slot); break;
    }
    return r;
}
