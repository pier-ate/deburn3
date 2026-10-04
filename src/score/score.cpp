// Score / award helpers (config/tu_split.csv tu 495, 0x190220-0x199D60; partial: n2_score).
// The CRaceProgress sub-object (racer+0x10D0) keeps a back pointer to its CRacer at +0xC8.
#include "game/racers.h"
#include "score/scorenet.h"
#include "score/scoreprogress.h"
#include "score/scoregate.h"
#include "vehicle/netsnapshot.h"
#include "game/locks.h"
#include "app/racetask.h"
#include "audio/sound3d.h"
#include "gamemodes/racestats.h"
#include "core/conv.h"
#include "score/combo.h"

extern CScoreCombo *ScoreComboReset(CScoreCombo *combo);   // 0x1991F0 (this=EAX, returns it)
extern int g_tailgatePoints[];                              // 0x3F74C0
extern unsigned char g_tailgateMessage[];                   // 0x3A4B0A

template <class T> static inline T &RawAt(void *base, int off) { return *(T *)((char *)base + off); }

static inline void *RacerOf(CRaceProgress *p) { return RawAt<void *>(p, 0xC8); }

// FUNCTION: 0x00190270
void NetFlag10_A(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D8D + slot) |= 0x10;
}

// FUNCTION: 0x001902a0
void NetFlag10_B(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D93 + slot) |= 0x10;
}

// FUNCTION: 0x001902d0
void NetFlag08_A(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D8D + slot) |= 0x08;
}

// FUNCTION: 0x00190300
void NetFlag08_B(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D93 + slot) |= 0x08;
}

// FUNCTION: 0x001903d0
void NetFlag01_A(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D8D + slot) |= 0x01;
}

// FUNCTION: 0x00190400
void NetFlag01_B(CNetSession *session, int slot)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i])
            RawAt<unsigned char>(session->m_players[i], 0x4D93 + slot) |= 0x01;
}

// FUNCTION: 0x001941c0
// True if either racer has already met the other (flag byte per opposing slot at progress+0x5B9).
bool CRaceProgress::EitherMet(CRaceProgress *other)
{
    signed char otherSlot = RawAt<signed char>(RacerOf(other), 0x19BC);
    if (RawAt<char>(this, 0x5B9 + otherSlot) == 0) {
        signed char mySlot = RawAt<signed char>(RacerOf(this), 0x19BC);
        if (RawAt<char>(other, 0x5B9 + mySlot) == 0)
            return false;
    }
    return true;
}

// FUNCTION: 0x00197720
// Links this racer to `other` (racer): remembers it and the time it was seen.
void CRaceProgress::LinkRacer(CRacer *other)
{
    void *me = RacerOf(this);
    RawAt<bool>(me, 0x16B4) = true;
    RawAt<CRacer *>(me, 0x16B0) = other;
    RawAt<void *>(other, 0x16BC) = me;
    RawAt<float>(other, 0x16C0) = RawAt<float>(other, 0x10DC);
}

// FUNCTION: 0x00198190
// True while the race time is within `margin` of the mark at racer+0x1598 (a negative mark = unset).
bool CRaceProgress::TimeSinceMarkA(float margin)
{
    if (0.0f > (*(float *)(((char *) RacerOf(this)) + 0x1598))) {
        return false;
    }
    if (*(float *)(((char *) RacerOf(this)) + 0x10DC) > margin + (*(float *)(((char *) RacerOf(this)) + 0x1598))) {
        return false;
    }
    return true;
}

// FUNCTION: 0x001981d0
// True while the race time is within `margin` of the mark at racer+0x1690 (a negative mark = unset).
bool CRaceProgress::TimeSinceMarkB(float margin)
{
    if (!(((*(float *)(((char *) RacerOf(this)) + 0x1690) < 0.0f) || (*(float *)(((char *) RacerOf(this)) + 0x10DC) > *(float *)(0x1690 + ((char *) RacerOf(this))) + margin)) ? false : true)) {
        return false;
    } else {
        return true;
    }
}

// FUNCTION: 0x00198210
// True while the race time is within `margin` of the mark at racer+0x1410 (a negative mark = unset).
bool CRaceProgress::TimeSinceMarkC(float margin)
{
    if (!((((*(float *)(((char *)(char *) RacerOf(this)) + 0x1410)) < 0.0f) || ((*(float *)(0x10DC + ((char *)(char *) RacerOf(this)))) > *(float *)(0x1410 + ((char *)(char *) RacerOf(this))) + margin)) ? false : true)) {
        return false;
    } else {
        return true;
    }
}

// FUNCTION: 0x00194400 ?LapProgress@CRaceProgress@@QAEMXZ
// Out-of-line copy of the header inline CRaceProgress::LapProgress (include/game/racers.h);
// the harness driver forces it with inline_depth(0).

// FUNCTION: 0x00190220 ?Prepare@CSnapshotBuffer@@
// Takes the snapshot buffer lock the first time a snapshot is received and resets the buffer.
bool CSnapshotBuffer::Prepare()
{
    if (hdr.state != 1)
        return false;
    f80 = hdr.f08;
    if (data == 0) {
        unsigned p = g_snapBufferLock.TryAcquire(g_localOwnerId);
        data = (void *)p;
        int limit = g_snapBufferLock.pad;
        f60 = 0;
        base = p;
        f70 = limit;
        f74 = 0;
        end = p;
        highWater = p;
    }
    return true;
}

// FUNCTION: 0x00190330
// Flags the slot in every connected player's record (+0x4D8D).
void __stdcall NetFlagSet_A(CNetSession *session, int slot, bool flag)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i]) {
            if (flag)
                RawAt<unsigned char>(session->m_players[i], 0x4D8D + slot) |= 4;
            else
                RawAt<unsigned char>(session->m_players[i], 0x4D8D + slot) |= 2;
        }
}

// FUNCTION: 0x00190380
// Same for the +0x4D93 table.
void __stdcall NetFlagSet_B(CNetSession *session, int slot, bool flag)
{
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i]) {
            if (flag)
                RawAt<unsigned char>(session->m_players[i], 0x4D93 + slot) |= 4;
            else
                RawAt<unsigned char>(session->m_players[i], 0x4D93 + slot) |= 2;
        }
}

// FUNCTION: 0x00192d20
// Records a new value and, if it reached a higher threshold than the current level, moves up.
CThresholdTracker *ThresholdUpdate(CThresholdTracker *t, float v)
{
    CThresholdTracker &self = *t;
    self.prevValue = self.value;
    self.value = v;
    self.stamp = self.owner->time;
    int n = self.count;
    if (self.level < n - 1 && n != 0) {
        const float *p = self.thresholds + n;
        do {
            p--;
            n--;
            if (*p <= v) {
                self.prevLevel = self.level;
                self.level = (signed char)n;
                break;
            }
        } while (n != 0);
    }
    return t;
}

// FUNCTION: 0x001979e0
void ScoreMarkMet(CRaceProgress *progress, CRacer *other)
{
    if (progress->state != 3 && RawAt<char>(RacerOf(progress), 0x18FA) == 0) {
        RawAt<char>(progress, 0x55E + RawAt<signed char>(other, 0x19BC)) = 1;
        RawAt<int>(progress, 0x510 + RawAt<signed char>(other, 0x19BC) * 4) = RawAt<int>(progress, 0xC);
    }
}

// FUNCTION: 0x00197680 RegisterNetworkSlam (NONMATCHING prologue register roles: original flag=EAX racer=EDX, ours racer=EAX flag=EDX; body/tail identical; tried: stdcall, locals, CONV_STACK(other/arg), param reorder, SlamImpl param reorder so the racer car is evaluated first)
void __stdcall RegisterNetworkSlam(bool flag, CRacer *racer, int arg, CRaceProgress *other)
{
    CONV_STACK(arg);
    CSlotCar *mine = g_slotCars[racer->progress.slot].car;
    CSlotCar *theirs = g_slotCars[RawAt<CRacer *>(other, 0xC8)->progress.slot].car;
    SlamImpl(theirs, arg, flag, mine);
}

// FUNCTION: 0x001976d0 RegisterNetworkTradingPaint
void __stdcall RegisterNetworkTradingPaint(bool flag, CRacer *racer, CRaceProgress *other, int arg)
{
    CONV_STACK(arg);
    TradingPaintImpl(g_slotCars[RawAt<CRacer *>(other, 0xC8)->progress.slot].car, g_slotCars[racer->progress.slot].car, arg, flag);
}

// Score object view for the gate checks (the CB3Score fields at +0x290..+0x2E8).
struct CScoreGateState
{
    char           pad000[0x294];
    CScoreGateRef *ref294;              // +0x294
    char           pad298[0x2A0 - 0x298];
    CMoveSegment   seg;                 // +0x2A0
    char           pad2C0[0x2DC - 0x2C0];
    int            count;               // +0x2DC
    int            lapSlots;            // +0x2E0
    CScoreGateRef *refs;                // +0x2E4
    int            record[8];           // +0x2E8
};

// FUNCTION: 0x00194550
void ScoreGateCheckA(CRaceProgress *s)
{
    CScoreGateState *g = (CScoreGateState *)s;
    if (g->ref294 && CrossedGate(g->ref294, &g->seg)) {
        if (s->lap >= 0)
            g->record[((g->lapSlots + 1) * s->lap + g->count) % 8] = RawAt<int>(s, 0xC);
        ScoreLapEvent(s);
    }
}

// FUNCTION: 0x001945a0
void ScoreGateCheckB(CRaceProgress *s)
{
    CScoreGateState *g = (CScoreGateState *)s;
    if (g->refs) {
        int c = g->count;
        if (CrossedGate(&g->refs[c], &g->seg)) {
            if (s->lap >= 0)
                g->record[((g->lapSlots + 1) * s->lap + c) % 8] = RawAt<int>(s, 0xC);
            g->count++;
        }
    }
}

// 0x197430 (esi = progress, record on the stack, ret 4; not decompiled) and 0x17ABB0 (esi = effect,
// edi = result; fx_001.cpp, not decompiled).
void __stdcall UpdateTakeDownStats(CRaceProgress *progress, CRaceResult *record);
void FxBeginResult(const CRaceResult *result, void *effect);

struct CResultRecord
{
    char a, b;
    int  c, d, e;
};

static inline void CopyResult16(void *dst, const void *src)
{
    const int *s = (const int *)src;
    int *d = (int *)dst;
    d[0] = s[0];
    d[1] = s[1];
    d[2] = s[2];
    d[3] = s[3];
}

// FUNCTION: 0x00197750
void __stdcall SetRaceResult(const CRaceResult *result, CRaceProgress *progress)
{
    if (RawAt<char>(progress, 0x11E) != 0 && RawAt<char>(progress, 0x121) == 0)
        RawAt<char>(progress, 0x11F) = 1;
    if (RawAt<int>(progress, 0x27C) == 3)
        return;
    CResultRecord *rec = &RawAt<CResultRecord>(progress, 0x308);
    if (result == 0) {
        rec->a = 0;
        RawAt<char>(progress, 0x309) = 0;
        RawAt<int>(progress, 0x30C) = 0;
        RawAt<int>(progress, 0x310) = 0;
        RawAt<int>(progress, 0x314) = 0;
    } else {
        *rec = *(const CResultRecord *)result;
    }
    UpdateTakeDownStats(progress, (CRaceResult *)rec);
    int takedowns = RawAt<int>(progress, 0x338);
    int total = RawAt<int>(progress, 0x9C);
    void *effect = RawAt<void *>(progress, 0x278);
    RawAt<int>(progress, 0x338) = takedowns + 1;
    RawAt<int>(progress, 0x9C) = total + 1;
    RawAt<int>(progress, 0x33C) = RawAt<int>(progress, 0xC);
    RawAt<char>(progress, 0x2D6) = 0;
    RawAt<char>(progress, 0x2D4) = 0;
    if (effect)
        FxBeginResult(result, effect);
    RawAt<int>(progress, 0x254) = 0;
    RawAt<int>(progress, 0x258) = 0;
    RawAt<float>(progress, 0x25C) = 0.0f;
    RawAt<char>(progress, 0x134) = 0;
    RawAt<char>(progress, 0x135) = 0;
}

// FUNCTION: 0x00194380
// Distance covered so far: the split position, plus whole laps for a circuit.
float CRaceProgress::LapDistance()
{
    if (g_raceState.numSplits == 0)
        return 0.0f;
    CSplit *sp = g_raceState.splits;
    float start = 0.0f;
    if (split)
        start = sp[split - 1].distance;
    float seg = sp[split].distance - start;
    if (g_raceState.pointToPoint)
        return splitFrac * seg + start;
    return RaceLength(RawAt<int>(this, 0x350) + 1) + (splitFrac * seg + start);
}

// FUNCTION: 0x00194430
// Fraction of the race run, from the lap distance.
float CRaceProgress::LapFraction()
{
    if (lapStart != -1.0f && numLaps > 0)
        return LapProgress() / RaceLength(numLaps);
    return 0.0f;
}

// FUNCTION: 0x00198f90 (NONMATCHING param arrives in XMM0 not XMM1 (orig: movaps xmm0,xmm1 temp, constants hoisted into xmm3/xmm4); tried: early-return/single-return, hoisted const locals, named intermediates, unused leading float param)
// Truncates a race time to hundredths of a second (FLT_MAX and 0 pass through).
float TruncateTimeToHundredths(float t)
{
    if (t == 3.402823466e+38f || t == 0.0f)
        return t;
    float minutes = (float)(int)(t * (1.0f / 60.0f)) * 60.0f;
    float rest = t - minutes;
    int secs = (int)rest;
    float frac = rest - (float)secs;
    int cs = (int)(frac * 100.0f) % 100;
    return (float)cs * 0.01f + ((float)(int)(t * (1.0f / 60.0f)) * 60.0f + (float)secs);
}


// FUNCTION: 0x00199020
// Resets the award state for a racer and parks the pending award at 0xD1.
void ScoreComboAttach(CScoreCombo *combo, CRacer *racer)
{
    combo->m_racer = racer;
    combo->m_award = 0;
    combo->m_awardValue = 0;
    combo->m_awardTime = 0.0f;
    RawAt<int>(combo, 0x13C) = 0;
    combo->m_showAward = false;
    combo->m_11 = false;
    RawAt<int>(combo, 0x14C) = 0xC4;
    combo->m_variant = 0;
    CScoreCombo *c = ScoreComboReset(combo);
    RawAt<int>(c, 0x140) = 0xD1;
    RawAt<float>(c, 0x144) = -1.0f;
}

// FUNCTION: 0x001992f0
// True for the awards that are not one of the listed special messages.
bool ScoreAwardIsPlain(int msg)
{
    if (msg == 0xC5 || msg == 0xC6 || msg == 0xC7)
        return false;
    if (msg >= 0x93 && msg <= 0xC4)
        return false;
    if (msg == 0x85 || msg == 0x86 || msg == 0x7E || msg == 0x7D || msg == 0x7C || msg == 0x7B
        || msg == 0x7A || msg == 0x76 || msg == 0x77 || msg == 0x78)
        return false;
    return true;
}

// Posts the tailgating award for the tracker's current step and credits its points.
// FUNCTION: 0x00199460
void ScoreTailgateAward(void *tracker, CScoreCombo *combo)
{
    int step = RawAt<signed char>(tracker, 0x11);
    if (step == -1)
        return;
    int points = g_tailgatePoints[step];
    combo->Post(g_tailgateMessage[step], points, 1, false);
    CRaceProgress *progress = &combo->m_racer->progress;
    if (g_race.current->mode->ScoreFlags() & 1) {
        int n = (int)(float)points;
        ProgressPointsA(progress) += n;
        RawAt<int>(progress, 0xB0) += n;
    }
}

// ---- p81_score batch ----
extern float g_scoreWindow;             // 0x003F7404 (1.0)
extern float g_takedownBoost;           // 0x003F7420 (3.0)
extern int   g_takedownPointMul;        // 0x003F7430 (10)
extern int   g_awardValueC;             // 0x003F7488 (15)
extern int   g_awardValueB;             // 0x003F748C (10)
void __fastcall Func_197920(CRaceProgress *progress, int arg);

// FUNCTION: 0x001942f0 (NONMATCHING block layout: orig puts the shared `xor al,al; ret` right after the 2nd frac compare and the slot compare after it, ours moves the false-return to the end; tried: early returns, if(c)return true forms, !(y>x) nesting)
// True if the racer x is ahead of racer y (this=none: x=EDI, y=ESI). Splits are compared with
// wrap-around over half the split count on a circuit.
bool RacerAhead(CRaceProgress *x, CRaceProgress *y)
{
    int half = g_raceState.numSplits / 2;
    int d = x->split - y->split;
    if (d == 0) {
        if (x->splitFrac > y->splitFrac)
            return true;
        if (!(y->splitFrac > x->splitFrac)) {
            if (RawAt<signed char>(RacerOf(x), 0x19BC) > RawAt<signed char>(RacerOf(y), 0x19BC))
                return true;
            return false;
        }
        return false;
    }
    if (g_raceState.pointToPoint)
        return d > 0;
    if (d > 0) {
        if (d < half)
            return true;
        return false;
    }
    if (d < 0 && d >= -half)
        return false;
    return true;
}

// FUNCTION: 0x00197a20 (NONMATCHING register/schedule of the counter updates: orig keeps [588]+1 in ESI (push esi early) and loads [590],[0xC],[588] first; tried: statement orders, ++ forms, local streak)
// A takedown-style event for the racer: bumps the counters, adds boost and (when the mode scores)
// points. progress=EDI.
void ScoreTakedownEvent(CRaceProgress *p)
{
    if (p->state == 3)
        return;
    if (RacerNoAwards((CRacer *)RacerOf(p)))
        return;
    int streak = RawAt<int>(p, 0x590) + 1;
    RawAt<float>(p, 0x58C) = p->time;
    RawAt<int>(p, 0x588) = RawAt<int>(p, 0x588) + 1;
    RawAt<int>(p, 0x590) = streak;
    if (RawAt<int>(p, 0x594) < streak)
        RawAt<int>(p, 0x594) = streak;
    p->boostBar.Add(g_takedownBoost);
    int n = RawAt<int>(p, 0x590) * g_takedownPointMul;
    if (g_race.current->mode->ScoreFlags() & 1) {
        int pts = (int)(float)n;
        ProgressPointsA(p) += pts;
        RawAt<int>(p, 0xB8) += pts;
    }
}

// FUNCTION: 0x00199be0
// Posts award 0x35 (value g_awardValueB). this=ESI.
void ScoreComboPostB(CScoreCombo *combo)
{
    combo->Post(0x35, g_awardValueB, 1, false);
}

// FUNCTION: 0x00199ca0
// Posts award 0x36 (value g_awardValueC). this=ESI.
void ScoreComboPostC(CScoreCombo *combo)
{
    combo->Post(0x36, g_awardValueC, 1, false);
}

// FUNCTION: 0x00197920 ?Func_197920@@YIXPAUCRaceProgress@@H@Z (NONMATCHING float window test: orig addss xmm0,[g] then comiss time,xmm0 / ja, ours loads g into xmm1 and compares lim,[time] / jb; tried: mark+g vs g+mark, !(t>lim), named lim/t locals, nested ifs)
// Remembers `arg`'s attacker id in the per-racer slot table (8 entries at +0x3E8, time at +0x3F0).
void __fastcall Func_197920(CRaceProgress *p, int arg)
{
    if (p->state == 3)
        return;
    if (RacerNoAwards((CRacer *)RacerOf(p)))
        return;
    float mark = RawAt<float>(p, 0x5F0);
    if (mark != -1.0f) {
        float lim = mark + g_scoreWindow;
        float t = p->time;
        if (t <= lim && RawAt<int>(p, 0x5EC) != 0) {
            RawAt<bool>(p, 0x5E5) = true;
            RawAt<bool>(p, 0x5E6) = true;
            RawAt<float>(p, 0x5E8) = p->time;
        }
    }
    char *other = RawAt<char *>((void *)arg, 0x10C);
    if (other)
        arg = (int)other;
    unsigned char id = RawAt<unsigned char>((void *)arg, 0x177);
    int i;
    for (i = 0; i < 8; i++) {
        if (RawAt<unsigned char>(p, 0x3E8 + i) == id) {
            RawAt<unsigned char>(p, 0x410 + i) = 0;
            return;
        }
    }
    for (i = 0; i < 8; i++) {
        if (RawAt<unsigned char>(p, 0x3E8 + i) == 0xFF) {
            RawAt<unsigned char>(p, 0x3E8 + i) = id;
            RawAt<float>(p, 0x3F0 + i * 4) = p->time;
            RawAt<unsigned char>(p, 0x410 + i) = 0;
            return;
        }
    }
}

// FUNCTION: 0x00194490
// Starts a new lap measurement: remembers the current distance as the lap start (once the gate,
// if any, has been crossed). progress=ESI.
void ProgressStartLap(CRaceProgress *p)
{
    if (RawAt<void *>(p, 0x290)
        && !CrossedGate((const CScoreGateRef *)RawAt<void *>(p, 0x290), (const CMoveSegment *)((char *)p + 0x2A0)))
        return;
    float pos;
    if (g_raceState.numSplits == 0) {
        pos = 0.0f;
    } else {
        CSplit *sp = g_raceState.splits;
        float start = 0.0f;
        if (p->split)
            start = sp[p->split - 1].distance;
        float seg = sp[p->split].distance - start;
        if (g_raceState.pointToPoint)
            pos = p->splitFrac * seg + start;
        else
            pos = RaceLength(RawAt<int>(p, 0x350) + 1) + (p->splitFrac * seg + start);
    }
    RawAt<float>(p, 0x2CC) = p->time;
    bool flag = RawAt<bool>(p, 0x11E);
    p->lapStart = pos;
    p->lap = 0;
    RawAt<bool>(p, 0x2D4) = true;
    if (flag)
        RawAt<bool>(p, 0x2D6) = true;
}

// ---- p107_score ----
#include "vehicle/raceresults.h"
#include <float.h>

// The session's scoring interface at g_session+0x1B8 (only slot 16 is used here).
class ISessionScoring
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03();
    virtual void V04(); virtual void V05(); virtual void V06(); virtual void V07();
    virtual void V08(); virtual void V09(); virtual void V10(); virtual void V11();
    virtual void V12(); virtual void V13(); virtual void V14(); virtual void V15();
    virtual int CountsScore();
};
static inline ISessionScoring *SessionScoring() { return RawAt<ISessionScoring *>(g_session, 0x1B8); }

extern int g_positionPoints[];                  // 0x3F74F0
void ProgressReplayHook(CRaceProgress *p);      // 0x198390 (this=EAX)
extern bool g_64B30C;                           // 0x0064B30C

// FUNCTION: 0x00197180
// Awards the points for each position gained since the last update. progress=stack, ret 4.
void __stdcall ScorePositionAwards(CRaceProgress *p)
{
    while (RawAt<int>(p, 0x44) > p->rank) {
        int n = --RawAt<int>(p, 0x44);
        if (g_raceState.numRemote > 0 || g_raceState.numLocal > 1) {
            int value = g_positionPoints[n];
            if (SessionScoring()->CountsScore() & 1) {
                int pts = (int)(float)value;
                ProgressPointsA(p) += pts;
                RawAt<int>(p, 0xB8) += pts;
            }
            if (SessionScoring()->CountsScore() & 1) {
                int msg;
                if (RawAt<int>(p, 0x44) == 5)
                    msg = 0x7A;
                else if (RawAt<int>(p, 0x44) == 4)
                    msg = 0x7B;
                else if (RawAt<int>(p, 0x44) == 3)
                    msg = 0x7C;
                else
                    msg = 0x7D + (RawAt<int>(p, 0x44) != 2);
                ((CScoreCombo *)((char *)p + 0x124))->Post(msg, value, 1, false);
            }
            RawAt<int>(p, 0x48) = RawAt<int>(p, 0xC);
        }
    }
}

// FUNCTION: 0x00197840 Func_197840
// Clears the per-lap score state. progress=ESI.
void Func_197840(CRaceProgress *p)
{
    void *car = RawAt<void *>(p, 0x278);
    if (car)
        RawAt<bool>(car, 0x119) = true;
    if (p->state == 3)
        return;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        RawAt<float>(p, 0x4D8 + i * 4) = -1.0f;
        RawAt<bool>(p, 0x4F0 + i) = false;
        RawAt<bool>(p, 0x4F6 + i) = false;
    }
    RawAt<float>(p, 0x340) = p->time;
    RawAt<bool>(p, 0x506) = false;
    RawAt<bool>(p, 0x2D6) = false;
    RawAt<bool>(p, 0x2D4) = false;
    RawAt<bool>(p, 0x5BF) = false;
    RawAt<float>(p, 0x5C0) = -1.0f;
    RawAt<float>(p, 0x4C8) = -1.0f;
    RawAt<float>(p, 0x4BC) = -1.0f;
    RawAt<bool>(p, 0x5E4) = false;
    RawAt<bool>(p, 0x5E5) = false;
    RawAt<bool>(p, 0x5E6) = false;
    RawAt<bool>(p, 0x504) = false;
    RawAt<bool>(p, 0x505) = false;
    RawAt<int>(p, 0x508) = 0;
    ScoreComboReset((CScoreCombo *)((char *)p + 0x124));
    RawAt<int>(p, 0x5EC) = 0;
    RawAt<float>(p, 0x5F0) = -1.0f;
}

// FUNCTION: 0x00195ce0
// Pays out the pending takedown awards once the window has closed. progress=EDI.
void ScoreWindowAwards(CRaceProgress *p)
{
    if (!RawAt<bool>(p, 0x5E5))
        return;
    if (RawAt<float>(p, 0x5F0) == -1.0f)
        return;
    float lim = g_scoreWindow + RawAt<float>(p, 0x5F0);
    if (p->time > lim)
        return;
    char *victim = RawAt<char *>(p, 0x5EC);
    if (!victim)
        return;
    if (RawAt<bool>(p, 0x5E6)) {
        ScoreComboPostC((CScoreCombo *)((char *)p + 0x124));
        int value = g_awardValueC;
        if (SessionScoring()->CountsScore() & 1) {
            int pts = (int)(float)value;
            ProgressPointsA(p) += pts;
            RawAt<int>(p, 0xB0) += pts;
        }
    }
    ScoreComboPostB((CScoreCombo *)(victim + 0x11F4));
    int value = g_awardValueB;
    if (SessionScoring()->CountsScore() & 1) {
        int pts = (int)(float)value;
        ProgressPointsA(p) += pts;
        RawAt<int>(p, 0xB0) += pts;
    }
    RawAt<bool>(p, 0x5E5) = false;
    RawAt<bool>(p, 0x5E6) = false;
}

// FUNCTION: 0x00194200 ?RaceProgressAhead@@YI_NPBUCRaceProgress@@0@Z
// Whether `a` is ahead of `b` (b=ECX, a=EDX).
bool __fastcall RaceProgressAhead(const CRaceProgress *b, const CRaceProgress *a)
{
    if (a->state == 3 && RawAt<int>((void *)a, 8) == 1) {
        if (b->state == 3 && RawAt<int>((void *)b, 8) == 1)
        {
            if (RawAt<short>(RacerOf((CRaceProgress *)a), 0x16D0) < RawAt<short>(RacerOf((CRaceProgress *)b), 0x16D0))
                return true;
            return false;
        }
        return true;
    }
    if (b->state == 3 && RawAt<int>((void *)b, 8) == 1)
        return false;
    void *rb = RacerOf((CRaceProgress *)b);
    void *ra = RacerOf((CRaceProgress *)a);
    bool fa = RawAt<bool>(ra, 0x19A8);
    if (fa != RawAt<bool>(rb, 0x19A8))
        return fa;
    if (RawAt<int>((void *)a, 0x350) > RawAt<int>((void *)b, 0x350))
        return true;
    if (RawAt<int>((void *)a, 0x350) < RawAt<int>((void *)b, 0x350))
        return false;
    if (a->split > b->split)
        return true;
    if (a->split < b->split)
        return false;
    if (a->splitFrac > b->splitFrac)
        return true;
    if (b->splitFrac > a->splitFrac)
        return false;
    if (RawAt<signed char>(ra, 0x19BC) > RawAt<signed char>(rb, 0x19BC))
        return true;
    return false;
}

// FUNCTION: 0x00197ea0 Func_197EA0
// Registers a rear-end hit of racer a on racer b when both are fast enough (a=ECX, b=EAX).
bool Func_197EA0(CRacer *a, CRacer *b)
{
    if (RawAt<int>(a, 0x134C) == 3 || RawAt<int>(b, 0x134C) == 3)
        return false;
    if (RawAt<float>(g_slotCars[RawAt<signed char>(a, 0x19BC)].car, 0xBC) * 2.23694f < 40.0f)
        return false;
    if (RawAt<float>(g_slotCars[RawAt<signed char>(b, 0x19BC)].car, 0xBC) * 2.23694f < 40.0f)
        return false;
    RawAt<bool>(a, 0x16B4) = true;
    RawAt<CRacer *>(a, 0x16B0) = b;
    int t = RawAt<int>(b, 0x10DC);
    RawAt<CRacer *>(b, 0x16BC) = a;
    RawAt<int>(b, 0x16C0) = t;
    if (RawAt<int>(a, 0x1920) == 2 && RawAt<int>(b, 0x1920) == 0)
        NetFlag10_A(&g_netSession, RawAt<signed char>(a, 0x19BC));
    else if (RawAt<int>(a, 0x1920) == 0 && RawAt<int>(b, 0x1920) == 2)
        NetFlag10_B(&g_netSession, RawAt<signed char>(b, 0x19BC));
    return true;
}

// FUNCTION: 0x001986a0 ?Func_1986A0@CRaceProgress@@QAEXH@Z (NONMATCHING only the replay-medal block's registers: orig src=ECX v=EAX gold=ECX, ours src=EAX v=ECX gold=EAX (compares swapped); tried: local declaration orders of src/v/thresholds, no locals)
// Ends the racer's race for `reason` (1 = finished, 2/3 = out). this=ESI, reason on the stack.
void CRaceProgress::Func_1986A0(int reason)
{
    RawAt<int>(this, 8) = reason;
    state = 3;
    if (g_race.IsShowingReplay() && !g_64B30C)
        ProgressReplayHook(this);
    if (!finished && reason == 1 && RawAt<int>(RacerOf(this), 0x1920) == 0)
        RawAt<bool>(this, 0xA2) = true;
    if (g_race.IsShowingReplay() && !g_64B30C) {
        CLapSource *src = g_735524;
        int v = RawAt<int>(this, 0x98);
        int bronze = (int)RawAt<float>(src, 0x3A8);
        int silver = (int)RawAt<float>(src, 0x3A4);
        int gold = (int)RawAt<float>(src, 0x3A0);
        if (v >= gold)
            RawAt<int>(this, 0x78) = 2;
        else if (v >= silver)
            RawAt<int>(this, 0x78) = 1;
        else
            RawAt<int>(this, 0x78) = (v >= bronze) ? 0 : 4;
    }
    if (reason == 2 || reason == 3) {
        time = FLT_MAX;
        if (RawAt<int>(this, 0x18) == 0)
            RawAt<float>(this, 0x3C) = FLT_MAX;
        if (!finished)
            retired = true;
    }
}
