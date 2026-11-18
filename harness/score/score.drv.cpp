// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/score/score.cpp (n2_score batch). Call sites shaped like the originals.
extern const float g_k38994C = 2.2369363f;   // 0x0038994C (rdataconst.h)
extern const float g_k3A7950 = 20.0f;        // 0x003A7950 (rdataconst.h)
extern const float g_k3A7964 = 30.0f;        // 0x003A7964 (rdataconst.h)
#include "common/conv.h"
#include "game/racers.h"
#include "score/scorenet.h"
#include "score/scoreprogress.h"
#include "score/scoregate.h"
#include "vehicle/netsnapshot.h"
#include "game/locks.h"
#include "audio/sound3d.h"
#include "gamemodes/racestats.h"
#include "common/pin.h"
#include "score/combo.h"
#include "gamemodes/moderules.standins.h"
CB3Game g_game;
#include "score/replay.standins.h"

extern "C" char g_netSessionStorage[0x31000];
char g_netSessionStorage[0x31000];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
CRaceState g_raceState;

CSnapshotBuffer g_snapshot;
CLock g_snapBufferLock;
int g_localOwnerId;
CRacerSlotRec g_slotCars[8];
static void (*volatile g_fp)();
volatile int g_sinkS;
void *volatile harness_escape_score[] = { &g_snapshot, &g_snapBufferLock, &g_localOwnerId, g_slotCars };

// 0x18BB0 (game/locks.cpp), this=ECX id=EDX.
int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return value;
}

// 0x1989A0 SlamImpl: the real body is built everywhere since esc479 (its stand-in is gone).
// Callees and data of SlamImpl. CSfxPlayer::Func_140480/140610: pos=EAX, car=EDX, this and other on the stack, ret 8.
#include "audio/sfxplayer.h"
// esc479: both params feed a shift (count in ECX) so pos takes EAX and car EDX, as the game's (conv SAME; the old
// `&pos + car` form gave pos=ECX car=EAX, a plain `g_sink = car` store left car on the stack).
volatile int g_sfxShift[2];
// w25a: in the 2026-11-18 build these take pos=EDX car=EAX (shl edx first), the reverse of the game's; no statement
// order, use count or use after the call changed it (tried: car first, pos read x3, pos read after g_fp()).
void CSfxPlayer::Func_140480(const CVec4 &pos, CCarEntity *other, CCarEntity *car)
{
    CONV_STACK_THIS(); CONV_STACK(other);
    g_sfxShift[0] = (int)&pos << g_sfxShift[1];
    g_sfxShift[0] = (int)car << g_sfxShift[1];
    g_fp();
    g_sinkS = (int)other + (int)this;
}
void CSfxPlayer::Func_140610(const CVec4 &pos, CCarEntity *other, CCarEntity *car)
{
    CONV_STACK_THIS(); CONV_STACK(other);
    g_sfxShift[0] = (int)&pos << g_sfxShift[1];
    g_sfxShift[0] = (int)car << g_sfxShift[1] + 1;
    g_fp();
    g_sinkS = (int)other + (int)this + 1;
}
extern "C" char g_playerFlowsStorage[0xC50 * 2];        // 0x004CFB20 (CPlayerFlow has virtuals: storage, not objects)
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCPlayerFlow@@A=_g_playerFlowsStorage")
float g_boostBarSizes[4];               // 0x003F72E4
void *volatile harness_escape_slam[] = { g_playerFlowsStorage, g_boostBarSizes };
// 0x194600 ScoreLapEvent is real source now (p555); the pin keeps its stdcall convention for ScoreGateCheckA.
PIN_FUNC(ScoreLapEvent);
PIN_FUNC(TradingPaintImpl);
// UpdateTakeDownStats 0x197430 is real (src); its data:
char  g_racerSlots73A1A8[8 * 4];
int   g_scoreRacerCount73A19C;
int   g_scoreNumPlayers731F90;
char  g_scorePlayerCars667E90[2 * 0x4AD0];
float g_takedownContactMin = 0.5f;
// the game reloads these after stores through the progress/racer pointers (address-taken there)
void *volatile harness_escape_takedown[] = { &g_takedownContactMin, &g_scoreRacerCount73A19C };
// 0x17ABB0: result = EDI, effect = ESI (never written, used twice after the call).
void FxBeginResult(const CRaceResult *result, void *effect)
{
    g_fp();
    *(volatile int *)effect = 1;
    *(volatile int *)result = 2;
    *(volatile int *)((char *)effect + 4) = 3;
    *(volatile int *)((char *)result + 4) = 4;
}

int g_tailgatePoints[8] = { 5, 10, 15, 20, 25, 30, 35, 40 };
unsigned char g_tailgateMessage[8] = { 0x3D, 0x3E, 0x3F, 0x44, 0x44, 0x44, 0x40, 0x40 };
void ScoreComboAttach(CScoreCombo *combo, CRacer *racer);
bool ScoreAwardIsPlain(int msg);
void ScoreTailgateAward(CScoreCombo *combo, void *tracker);
float TruncateTimeToHundredths(float t);
// 0x1942F0 CRaceProgress::RacerAhead (this = x in EDI; src/score/score.cpp; declared in game/racers.h)
void ScoreTakedownEvent(CRaceProgress *p);
void ScoreComboPostB(CScoreCombo *combo);
void ScoreComboPostC(CScoreCombo *combo);
void __fastcall Func_197920(CRaceProgress *progress, int arg);
void ProgressStartLap(CRaceProgress *p);
float g_scoreWindow = 1.0f;
float g_takedownBoost = 3.0f;
int g_takedownPointMul = 10;
int g_awardValueC = 15;
int g_awardValueB = 10;
PIN_FUNC(Func_197920);

// ---- p107_score ----
#include "app/racetask.h"
CSnapSession *g_session;
bool g_64B30C;
int g_positionPoints[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
CLapSource *g_735524;
void ProgressReplayHook(CRaceProgress *p);
void __stdcall ScorePositionAwards(CRaceProgress *p);
void Func_197840(CRaceProgress *p);
void ScoreWindowAwards(CRaceProgress *p);
bool __fastcall RaceProgressAhead(const CRaceProgress *b, const CRaceProgress *a);
bool Func_197EA0(CRacer *a, CRacer *b);
void *volatile harness_escape_p107[] = { &g_session, &g_64B30C, &g_735524, g_positionPoints };

// ---- p113_score ----
float g_comboBoostRate = 15.0f;         // 0x3F75CC (p131; below g_frameTime like the original)
float g_frameTime = 0.016f;
float g_shuntBoost = 50.0f;
int g_shuntPoints = 50;
// 0x1994D0 CAwardTracker::Credit (this=ECX, four stack arguments, ret 0x10) is in src since mvploop82; its
// callees and data are in score.credit.cpp.
// esc583: the game keeps Credit's declared thiscall (ecx + 4 stack args, ret 0x10) at its one call site
// (0x198F0A); unpinned, LTCG gave it victim in EAX and Func_198E60 its `mov eax,edi` arg setup.
struct CAwardTracker { void Credit(CScoreCombo *, CRacer *, unsigned char, unsigned char); };
typedef void (CAwardTracker::*PFN_CAwardTracker_Credit)(CScoreCombo *, CRacer *, unsigned char, unsigned char);
PIN_METHOD(CAwardTracker, Credit, PFN_CAwardTracker_Credit);
void ScoreShuntAward(CRaceProgress *p);
bool Func_198E60(CRacer *victim, CRaceProgress *p);
void ScoreComboUpdate(CScoreCombo *c);
void ScoreCrashEscapeAward(CScoreCombo *combo, int idx);
struct CB3FinishedScore { char raw[0xC8]; bool Prepare(short id); };
struct CB3Score { bool Prepare(int slot); };   // 0x192EA0 (slot=EAX, this=EDI)// Score-event vtables read by CB3Score::Prepare (addresses are masked).
char g_scoreEvtVt3F7550_[16], g_scoreEvtVt3F7560_[16], g_scoreEvtVt3F7570_[16], g_scoreEvtVt3A4A0C_[16];
char g_scoreEvtVt3F75A4_[16], g_scoreEvtVt3F758C_[16], g_scoreEvtVt3F7580_[16], g_scoreEvtVt3F7598_[16];
void *volatile harness_escape_p113[] = { &g_comboBoostRate, &g_shuntBoost, &g_shuntPoints, &g_frameTime };

// ---- p131_score ----
#include "score/scoreprogress.h"
void __stdcall CalculateScoreForTakedowns(CRaceProgress *p);
void Func_197260(CRaceProgress *p);
// SMeetArg: score/scoreprogress.h (esc688)
int Func_197F90(CCarEntity *b, CCarEntity *a, SMeetArg arg);
bool Func_197BE0(CCarEntity *a, bool flag, CCarEntity *b, int d);
bool Func_197D20(CCarEntity *a, CCarEntity *b, int d, bool flag);

// ---- m17: CalculateScoreForAir 0x196940 ----
void CalculateScoreForAir(CRaceProgress *p, float dt);
float g_score3F73A0 = 5.0f;
float g_score3F73A4 = 2.0f;
int   g_score3F7490[4] = { 100, 250, 500, 1000 };
int   g_rumbleAirBigAirJoltType0Samll1Large;       // 0x004A1CA8
float g_rumbleAirBigAirFadeTimeS;                  // 0x004A1CAC
float g_rumbleAirBigAirBaseJoltAmount00To10 = 1.0f; // 0x003C8454
float g_rumbleAirBigAirJoltTimeS = 0.05f;          // 0x003C8458
// 0x17EC0 / 0x17F00 / 0x17F60: the game_004 bodies (Jolt's convention comes from them: this=EAX,
// amount=XMM0, mask=EDX; type, player, time, delay, fade on the stack, ret 0x14).
bool g_noFrontEndReturn;
int  g_557A70;
void CInput::JoltSmall(char player, float time, unsigned mask)
{
    if (rumbleOff || g_noFrontEndReturn || g_557A70)
        return;
    if (CanRumble(player, mask) && time > smallTime[player])
        smallTime[player] = time;
}
void CInput::JoltLarge(char player, float amount, float time, float fade, unsigned mask)
{
    if (rumbleOff || g_noFrontEndReturn || g_557A70)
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
float g_tradeBoost = 3.0f;              // 0x3F742C
int g_tradePoints = 25;                 // 0x3F7438
int g_tradePointsBonus = 15;            // 0x3F7444
void *volatile harness_escape_p226b[] = { &g_tradeBoost, &g_tradePoints, &g_tradePointsBonus };
void CalculateScoreForOncoming(CRaceProgress *p, float dt);
void CalculateScoreForDrift(CRaceProgress *p, float dt);
float g_oncomingMinSpeed = 30.0f;       // 0x3F73A8
float g_oncomingMinTime = 10.0f;
float g_oncomingBoostRate = 0.3f;
float g_driftMinSpeed = 30.0f;          // 0x3F73B4
float g_driftMinTime = 10.0f;
float g_driftBoostRate = 1.0f;
int g_oncomingAwards[4] = { 100, 250, 500, 1000 };   // 0x3F74A0
int g_driftAwards[4] = { 100, 250, 500, 1000 };      // 0x3F74B0
void *volatile harness_escape_p226[] = { &g_oncomingMinSpeed, &g_oncomingMinTime, &g_oncomingBoostRate, &g_driftMinSpeed, &g_driftMinTime, &g_driftBoostRate, g_oncomingAwards, g_driftAwards };

// ---- m19: DetectAndScoreTailgating 0x1959A0 ----
#include "ai/aituning.h"
char  g_racerSlotObjs64B38C[8 * 0x30];
float g_score3F75B4 = 15.0f;
float g_score3F75BC = 15.0f;
float g_score3F75C0 = 15.0f;
float g_score3F75C4 = 0.5f;
extern const unsigned g_flashPatterns[16] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };
int   g_nextFlashPattern;
CRandom g_aiRandom;
// 0x48760 CRandom::Float (this=EAX, result on x87): the game's leaf body.
extern inline __declspec(noinline) float CRandom::Float()   // w24a: the real leaf body
{
    return (float)Int() * kRandScale;
}
void DetectAndScoreTailgating(CRaceProgress *p);
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_nextFlashPattern
void *volatile harness_escape_m19[] = { g_racerSlotObjs64B38C, &g_score3F75B4, &g_score3F75BC, &g_score3F75C0, &g_score3F75C4, &g_aiRandom };

void UnregisterScoreTuning();                   // 0x192320 (src/score/score.cpp)
void RegisterScoreTuning();                     // 0x190430 (src/score/score.cpp; registers the score tuning)

// 0x1965F0 (progress=ESI, idx=EDI, m and b pushed, ret 8); caller 0x195490's escape loop (an MVP draft).
struct CMatrix;
// Reached only through DetectAndScoreCrashEscape's two call sites (as in the game): a direct driver call
// would be a third call site and change the convention LTCG picks (esc246, ddc's driver).
// 0x194A80 (progress=ESI): called from CB3Score::Update 0x1935F0 (an MVP draft), p555.
void DetectNonSlamTakedowns(char *p);
// p556: data the near-miss / crash-escape drafts read (0x194EE0, 0x195490).
extern float g_boostMsgRange;           // 0x3F73D0, defined in score.p510.cpp
extern float g_nearTrafficMargin;       // defined in score.p510.cpp
unsigned char g_nearTraffic[6][8];
unsigned char g_numNearTraffic[6];
unsigned char g_mvpProx64B310[0x70];
char *g_mvpFlowCars731E90[256];
void *volatile harness_escape_nm[] = { &g_boostMsgRange, g_nearTraffic, g_numNearTraffic, g_mvpProx64B310,
                                       g_mvpFlowCars731E90, &g_nearTrafficMargin };
bool DetectNormalNearMiss(char *p, char *tc);   // 0x195DD0 (progress=EAX, traffic driver=ECX)
void DetectAndScoreNearMiss(char *p);       // 0x194EE0 (progress=ESI)
void DetectAndScoreCrashEscape(char *p);    // 0x195490 (progress=EAX)
extern "C" __declspec(dllexport) void HarnessEntryTakedowns(char *p)
{
    DetectNonSlamTakedowns(p);
    DetectAndScoreNearMiss(p);
    DetectAndScoreCrashEscape(p);
}
// second call sites: a single-caller function would be inlined into the entry (symbol not found)
extern "C" __declspec(dllexport) void HarnessEntryNearMiss2(char *p)
{
    DetectAndScoreNearMiss(p);
    DetectAndScoreCrashEscape(p);
    g_sinkS = DetectNormalNearMiss(p, p + 0x100);
}
// ScoreLapEvent 0x194600 (p555) callees: CRacer::Retire 0x18E050 (this=EAX, reason on the stack, ret 4) and the
// single race's second rules object.
void CRacer::Retire(int reason) { CONV_STACK(reason); g_sinkS = (int)this; g_sinkS = reason; g_fp(); }
extern "C" char g_mode4D4BD8Storage[0x100];     // 0x004D4BD8 (only its address is compared; CB3GameMode has virtuals)
char g_mode4D4BD8Storage[0x100];
#pragma comment(linker, "/alternatename:?g_mode4D4BD8@@3VCB3GameMode@@A=_g_mode4D4BD8Storage")
float g_timeStep;                       // 0x004AE1FC (DetectNonSlamTakedowns, p555)
void *volatile harness_escape_p555[] = { &g_timeStep };
char g_mvpSlotCars64B380[0x30 * 8];     // 0x0064B380
void *volatile harness_escape_nearmiss[] = { g_mvpSlotCars64B380 };

// p566: 0x1935F0 ScoreUpdate (progress=EAX), promoted out of B3_MVP; its callees without stand-ins are unresolved.
void ScoreUpdate(CRaceProgress *progress);
extern "C" __declspec(dllexport) void HarnessEntryScoreUpdate(CRaceProgress *progress)
{
    ScoreUpdate(progress);
}

#pragma inline_depth(0)
extern "C" __declspec(dllexport) float HarnessEntry(CRacer *a, CRacer *b, int k)
{
    float r = 0;
    // 0x1029f9: ecx = [x+0x6f0]+0x10d0, eax = racer
    a->progress.LinkRacer(b);
    // 0x18f4de: eax = &a->progress, ecx = &b->progress
    if (b->progress.EitherMet(&a->progress))
        r += 1;
    // 0x197e12 / 0x197dd0 / 0x11839a: push 1.0f; eax = progress
    if (a->progress.TimeSinceMarkA(1.0f)) r += 2;
    if (a->progress.TimeSinceMarkB(1.0f)) r += 3;
    if (b->progress.TimeSinceMarkC(1.0f)) r += 4;
    // 0x164270: lap progress
    r += a->progress.GetLapProgress();
    // net flag setters: mov edi,[racer slot]; mov esi,0x572980
    int slot = *((signed char *)a + 0x19bc);
    // 0x1979e0 (eax = opponent+0x10d0, ecx = other opponent)
    if (k == 20) ScoreMarkMet(&a->progress.opponent->progress, b->progress.opponent);
    if (k == 21) { ThresholdUpdate((CThresholdTracker *)((char *)&a->progress + 0x598), r + 3.0f); r += ((CThresholdTracker *)((char *)&a->progress + 0x598))->value; }
    if (k == 22) ScoreGateCheckA(&a->progress);
    if (k == 23) ScoreGateCheckB(&a->progress);
    if (k == 24) g_snapshot.Prepare();
    if (k == 40) UnregisterScoreTuning();       // 0x1564b2: plain call, no arguments
    if (k == 41) RegisterScoreTuning();           // 0x16538: plain call, no arguments
    if (k == 31) SetRaceResult((const CRaceResult *)b, &a->progress);
    // esc223/esc226: the first stack argument is the other racer's progress, the second the value (as the net
    // callers in 0x102810 push them).
    if (k == 25) RegisterNetworkSlam(true, g_raceState.racers[slot], &a->progress, 0);
    if (k == 26) RegisterNetworkSlam(true, a, &g_raceState.racers[slot]->progress, 0);
    if (k == 27) RegisterNetworkTradingPaint(true, g_raceState.racers[slot], &a->progress, 0);
    if (k == 28) RegisterNetworkTradingPaint(true, a, &g_raceState.racers[slot]->progress, 0);
    if (k == 29) NetFlagSet_A(&g_netSession, slot, b->progress.finished);
    if (k == 30) NetFlagSet_B(&g_netSession, slot, b->progress.finished);
    if (k == 40) r += a->progress.LapFraction();
    if (k == 41) r += TruncateTimeToHundredths(r);
    if (k == 42) ScoreComboAttach((CScoreCombo *)((char *)a + 0x124), b);
    if (k == 43 && ScoreAwardIsPlain(slot)) r += 1;
    if (k == 44) ScoreTailgateAward((CScoreCombo *)((char *)a + 0x124), (char *)a + 0x598);
    if (k == 50 && a->progress.RacerAhead(&b->progress)) r += 5;
    if (k == 51) ScoreTakedownEvent(&a->progress);
    if (k == 52) ScoreComboPostB((CScoreCombo *)((char *)a + 0x124));
    if (k == 53) ScoreComboPostC((CScoreCombo *)((char *)a + 0x124));
    if (k == 54) Func_197920(&a->progress.opponent->progress, (int)b);
    if (k == 55) ProgressStartLap(&a->progress);
    if (k == 60) ScorePositionAwards(&a->progress);
    if (k == 61) Func_197840(&a->progress);
    if (k == 62) ScoreWindowAwards(&a->progress);
    if (k == 63 && b->progress.IsAheadOf(&a->progress)) r += 6;
    if (k == 64 && Func_197EA0(a, b)) r += 7;
    if (k == 65) a->progress.Func_1986A0(slot);
    if (k == 70) ScoreShuntAward(&a->progress);
    if (k == 71 && Func_198E60(a, &b->progress)) r += 8;
    if (k == 72) { CB3FinishedScore fs; if (fs.Prepare(slot)) r += 9; g_sinkS = (int)&fs; }
    // 0x18d707: movsx eax,[racer+0x19bc]; lea edi,[racer+0x10d0]
    if (k == 75 && ((CB3Score *)&a->progress)->Prepare(slot)) r += 13;
    if (k == 73) ScoreComboUpdate((CScoreCombo *)((char *)a + 0x124));
    if (k == 74) ScoreCrashEscapeAward((CScoreCombo *)((char *)a + 0x124), slot);
    if (k == 80) CalculateScoreForTakedowns(&a->progress);
    if (k == 81) Func_197260(&a->progress);
    if (k == 90) CalculateScoreForOncoming(&a->progress, r);
    if (k == 91) CalculateScoreForDrift(&a->progress, r);
    if (k == 92) CalculateScoreForAir(&a->progress, r);
    if (k == 93) CalculateScoreForAir(&b->progress, r + 1.0f);
    if (k == 94) DetectAndScoreTailgating(&a->progress);
    if (k == 95) DetectAndScoreTailgating(&b->progress);
    if (k == 82) { SMeetArg m = { slot }; r += Func_197F90((CCarEntity *)b, (CCarEntity *)a, m); }
    if (k == 83 && Func_197BE0((CCarEntity *)a, slot != 0, (CCarEntity *)b, slot)) r += 10;
    if (k == 84 && Func_197D20((CCarEntity *)a, (CCarEntity *)b, slot, k != 0)) r += 11;
    if (k == 85) { if (((CRacerEndBlock *)((char *)&g_raceState.racerPool[0] + 0x16D0))->Func_198250(true, &g_raceState.racerPool[0])) r += 12; }
    if (k == 86) ProgressReplayHook(&a->progress);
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
