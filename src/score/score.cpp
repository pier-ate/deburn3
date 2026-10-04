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
