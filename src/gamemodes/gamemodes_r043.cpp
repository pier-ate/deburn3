// gamemodes_r043: the game's source file of row 43 of config/xcu/header_profiles.csv. Part of gamemodes_007.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
// Game-mode rules: small per-mode overrides (config/tu_split.csv tu 39, 0x243D0-0x27CC0).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"

const float krStartCountdown = 4.5f;

#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/inobject.h"
#include "gamemodes/modes007.h"
#include "core/rdataconst.h"
#include "gamemodes/racestats.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "gamemodes/modec.h"
#include "race/playerflow.h"
#include "vehicle/netsnapshot.h"
#include "audio/soundmgr.h"
#include "game/savegame.h"
#include "audio/sound3d.h"
#include "hud/hudplayer_min.h"
#include "debug/entitymgr.h"
#include "frontend/menuflow.h"
#include "render/graphicsmgr.h"
#include "game/input.h"
#include "hud/racestate.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "game/eventrequest.h"
#include "frontend/flow.h"
#include "frontend/C_vt_003AB4E8.h"
#include "app/racetask.h"
#include "score/boostbar.h"
#include "score/combo.h"
#include "score/scoreprogress.h"
#include "vehicle/vehiclemodel.h"
#include "ai/aidriver.h"
#include "game/gameobj.h"
#include "audio/musicplayer.h"
#include "audio/musicplayerdata.h"
#include "input/options.h"
#include "fx/fxtypes.h"
#include "core/conv.h"
#include <string.h>

// Raw field access for CRacer / CPlayerCar offsets that have no name yet.
template <class T>
static inline T &RawField(void *base, int off)
{
    return *(T *)((char *)base + off);
}

// The bar's per-level tuning, as the game expands it in both arms of OnRacerResult (esc583: one inline
// helper with the level as a parameter gives the else arm's `mov edx,eax` level copies and the game's
// m_rate reload order; written out per arm 20).
static __forceinline void SetBoostBarLevel(CBoostBar *b, int level)
{
    b->m_30 = level;
    b->m_size = g_boostBarSizes[level];
    b->m_rate = g_boostRate[level];
    b->m_multiplier = g_boostEarningMult[level];
    b->m_minFill = b->m_rate * g_minBoostTime;
}

// Sets the bar's "keep full" flag; a bar that is now kept full is topped up by its whole size (the same
// setter as gamemodes_013.cpp's, f38a). The test reads the stored flag back: with a constant false the
// branch is dead, but VC removes it late, so the bar pointer keeps a second use and the game's
// OnRacerResult has `add eax,0x119c; mov byte [eax+0x50],dl` instead of a folded `[ecx+0x11ec]` (f38p).
static __forceinline void BarSetFull(CBoostBar &bar, bool full)
{
    bar.m_full = full;
    if (bar.m_full)
        bar.Add(bar.m_size);
}

extern float g_boostEarnBase;           // 0x003F73FC (720.0)

// Steps a boost bar up one level (never past 3) and loads that level's tuning.
static __forceinline void StepBoostLevel(CBoostBar &bar)
{
    if (bar.m_30 < 3) {
        int level = ++bar.m_30;
        bar.m_size = g_boostBarSizes[level];
        bar.m_rate = g_boostRate[level];
        bar.m_multiplier = g_boostEarningMult[level];
        bar.m_minFill = bar.m_rate * g_minBoostTime;
    }
}

// The time is an argument, as in C_vt_003A99A8.cpp (q19x: the helper must not be the first reader of 4.5).
static __forceinline void ArmRacerTimers(float rCountdown)
{
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *r = g_raceState.racers[i];
        if (RawField<float>(r, 0x1350) < 0.0f)
            RawField<float>(r, 0x1350) = rCountdown;
    }
}

// FUNCTION: 0x00026ca0 ?V00@CModeRaceSlots@@UAEXXZ
void CModeRaceSlots::V00()
{
    m_04 = false;
    m_40 = 0;
    m_slots[0].player = 0;
    m_slots[1].player = 1;
    m_05 = false;
}

// FUNCTION: 0x00026cc0 ?V01@CModeRaceSlots@@UAE_NXZ
bool CModeRaceSlots::V01()
{
    if (!ResetSlotsAndFlag())
        return false;
    m_04 = false;
    m_40 = 1;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(0xf, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(0xf, 0);
    m_48 = -1.0f;
    m_46 = false;
    m_45 = false;
    if (g_raceState.numRacers == 2)
        m_45 = true;
    return true;
}

// FUNCTION: 0x00026d30 ?V02@CModeRaceSlots@@UAEXXZ
// Slot 2 of 0x3A9048/0x3A9770/0x3A9FB8 (tail of 0x3A9D50's): the race mode's per-frame state machine, the
// sibling of C_vt_003A99A8::V02 0x25050 without its car-part/V67/AI-driver steps. State 1 (intro): music
// mode 4, then on the armed frame the menu flow goes to the in-race state 0x94413E497BA7576B (g_752D30 set:
// the loading overlay ends), the race clock restarts and racer timers are armed; afterwards state 2 once
// g_worldTime passes racer 0's start time. State 2 (racing): music mode 5; when every local racer is out
// (racer+0x134C == 3) state 3 and back to the front end, else a pad A press picks the local player.
void CModeRaceSlots::V02()
{
    CModeSlots *self = (CModeSlots *)this;
    self->Func_27700();
    switch (self->m_40) {
    case 2: {
        int prevMusicMode = g_musicPlayer.m_mode;
        bool canRestartMusic = true;
        bool restarted = false;
        bool canStopMusic = true;
        g_sfxMixFlagsB |= 4;
        g_musicPlayer.m_fade = g_sfxScaleD;
        g_musicFlag_40FBAE = true;
        if (prevMusicMode != 5) {
            g_musicPlayer.m_mode = 5;
            switch (prevMusicMode) {
            case 4:
                if (g_musicPlayer.m_state != 13) {
                    canRestartMusic = false;
                    canStopMusic = false;
                }
                // fall through
            case 1:
            case 2:
            case 3:
            case 5:
                if (g_musicPlayer.m_state != 1) {
                    if (canStopMusic) {
                        g_musicPlayer.Func_155330();
                        if (g_musicPlayer.m_mode == 3)
                            goto stopped;
                    }
                    if (canRestartMusic) {
                        if (g_musicPlayer.IsIdle() || !g_musicPlayer.IsReady()) {
                            g_musicPlayer.Restart();
                            restarted = true;
                        }
                        if (g_musicPlayer.m_d0)
                            g_musicPlayer.m_state = 11;
                        else {
                            g_musicPlayer.Func_153230();
                            g_musicPlayer.m_state = 0;
                        }
                    }
                stopped:
                    if (g_musicPlayer.m_mode == 4) {
                        g_musicPlayer.Func_1552E0();
                        if (!restarted && (!g_musicPlayer.m_538 || g_musicPlayer.m_566 || !g_musicPlayer.IsReady()))
                            g_musicPlayer.Restart();
                        g_musicPlayer.m_state = 0;
                    }
                }
                break;
            }
        }
        self->m_48 = -1.0f;
        if (!self->CanRestart())
            ArmRacerTimers(krStartCountdown);
        bool allFinished = true;
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CStateMachine *flow = &g_playerFlows[i];
            char *done = &RawField<char>(&g_raceState.racerPool[i], 0x27D9);
            if (RawField<int>(&g_raceState.racerPool[i], 0x134C) == 3) {
                flow->Notify(0x12, 0);
                *done = 1;
            } else {
                allFinished = false;
            }
        }
        if (allFinished) {
            self->m_40 = 3;
            if (!g_noFrontEndReturn) {
                g_game.current->owner->Slot7();
                Func_61FC0(g_463C78);
                ChangeState(&g_menuFlow, 0x94413EA3518C496Cui64, 0);
            }
        } else if (g_game.feLocalPlayer == -1 && !g_noFrontEndReturn) {
            for (char pad = 0; pad < 2; pad++) {
                if ((&g_raceViewReset)[pad * 0x24]) {
                    if (g_game.input.ButtonAPressed(true, pad))
                        RawField<int>(&g_game, 0x2E1E0) = pad;
                }
            }
        }
        break;
    }
    case 1:
        g_musicPlayer.SetModeOol(4);
        {
            bool armed = self->m_05;
            self->m_48 = -1.0f;
            if (armed) {
                g_menuFlow.SetState(0x94413E497BA7576Bui64, 0);
                g_752D30 = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
                self->m_05 = false;
                if (self->CanRestart()) {
                    self->OnQuit();
                    ArmRacerTimers(krStartCountdown);
                }
            } else if (self->CanRestart()) {
                if (g_worldTime > RawField<float>(&g_raceState.racerPool[0], 0x1350))
                    self->m_40 = 2;
            }
        }
        break;
    }
    for (int i = 0; i < g_raceState.numRacers; i++)
        ScoreUpdate(&g_raceState.racers[i]->progress);
}

// FUNCTION: 0x00027170
int C_vt_003A9770::Slot13()
{
    CTaskView *owner = *(CTaskView **)((char *)g_session + 0x1BC);
    if (owner) {
        switch (owner->m_state) {
        case 0:
            return g_raceState.numLocal > 1 ? 11 : 7;
        case 1:
            if (*(int *)(*(char **)(g_game.series.pad + 8) + 0x38) > 1)
                return 5;
            return g_raceState.numRemote != 1 ? 0 : 3;
        }
    }
    return 7;
}

// FUNCTION: 0x000271e0 ?Slot11@C_vt_003A9770@@UAEHXZ
int C_vt_003A9770::Slot11() { return 2; }

// FUNCTION: 0x000271f0
bool CModeRaceSlots::V09()
{
    ResetSlots();
    m_04 = false;
    m_40 = 1;
    if (CanRestart()) {
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0x10, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0x10, 0);
    } else {
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(0x11, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(0x11, 0);
    }
    m_48 = -1.0f;
    return true;
}

// FUNCTION: 0x00027250 ?OnRacerResult@CModeRaceSlots@@UAEXPAUCRacer@@PBUCRaceResult@@@Z (f38p MATCH: esc583's doubled m_full store is now BarSetFull(bar, false) above, one store whose dead read-back gives the pointer its second use, same code; esc583 MATCH: the m_full store written twice 20 -> 8 (one store folds opp+0x119C into [ecx+0x11ec]; `first->m_full = first->m_full = false` also matches), m_size read through opp 8 -> 6 (mulss operand order), the SetBoostBarLevel helper for both arms 6 -> 0; without the double store 31, without the opp read 2). History: NONMATCHING esc334: 46 -> 20. Behaviour fix: the game clears m_full (bar+0x50) right after SetRaceResult, before the tests, and the tail clears only m_55/m_56 (the old source cleared m_full at the end); the arms read through an `opp` local (no reload inside an arm), `fill <= 0` gives the game's comiss order. Left: the first store keeps opp+0x119C in EAX (`add eax,0x119c; mov [eax+0x50],dl`), ours folds it into [ecx+0x11ec] (tried a bool* local, a CRaceProgress* local, a static inline helper (27)); mulss operand order (m_size loaded) does not follow the source order (both orders give multiplier first; opp->...m_size * bar->m_multiplier 24). Older notes: logic and registers match; the game keeps "opponent + 0x119C" in EAX for the first/tail stores (add eax,0x119c, [eax+0x50]) and branches to the level-down arm out of line first (je 0x2733c); ours folds the offsets into [ecx+0x11ec] and lays the drain arm first; mulss operands swapped; tried: bar pointer local at top (150), local per arm, m_size*m_mult vs m_mult*m_size, 0<fill vs fill>0, drain temp, arm swap with ||/!(&&) (70, tie); suspect: the game's EAX pointer comes from a CBoostBar* temp shared across the first store and the drain tail; best score 70)
// Slot 18 (ret 8; shared by 0x3A9B18/0x3A9770/0x3A9D50): copies the result to the opponent and
// resets its boost bar to level 0, or steps it down one level when both flags are set.
void CModeRaceSlots::OnRacerResult(CRacer *racer, const CRaceResult *result)
{
    SetRaceResult(result, &racer->progress.opponent->progress);
    BarSetFull(racer->progress.opponent->progress.boostBar, false);
    CRacer *opp = racer->progress.opponent;
    if (opp->progress.boostBar.m_55 && opp->progress.boostBar.m_56) {
        CBoostBar *bar = &opp->progress.boostBar;
        if (!bar->m_full) {
            if (!bar->m_infinite) {
                bar->m_fill -= opp->progress.boostBar.m_size * bar->m_multiplier;  // matching: m_size via opp (mulss operand order)
                if (bar->m_fill <= 0.0f) {
                    bar->m_fill = 0.0f;
                    if (bar->m_boosting) {
                        if (!bar->m_55) {
                            bar->m_53 = true;
                        }
                    }
                }
            }
        }
        SetBoostBarLevel(&racer->progress.opponent->progress.boostBar, 0);
    } else {
        CBoostBar *bar = &opp->progress.boostBar;
        int level = bar->m_30;
        if (level > 0) {
            level--;
            SetBoostBarLevel(bar, level);
            if (bar->m_fill > bar->m_size) {
                bar->m_fill = bar->m_size;
            }
            bar->m_full = false;
        }
    }
    CBoostBar *last = &racer->progress.opponent->progress.boostBar;
    last->m_55 = false;
    last->m_56 = false;
}

// FUNCTION: 0x000273d0
void CB3GameMode::V21(CRacer *racer, int arg)
{
    Func_197920(&racer->progress.opponent->progress, arg);
}

// FUNCTION: 0x000273f0 ?V23@CModeSlots@@UAEXPAUCRacer@@0@Z
// Race-event handler (vtable slot 23): runs the base race-event handling, steps the second racer's boost level
// up (capped at 3) and awards boost, scaled by the game mode; no award during replays.
void CModeSlots::V23(CRacer *racerA, CRacer *racerB)
{
    CModeSlotsBase::V23(racerA, racerB);
    if (racerB->progress.boostBar.m_30 < 3)
        StepBoostLevel(racerB->progress.boostBar);
    float boostEarned = g_boostEarnBase;
    if (g_game.IsShowingReplay()) {
        return;
    }
    CB3GameMode *mode;
    boostEarned = (racerB->progress.boostBar.m_multiplier + racerB->progress.boostBar.m_bonus) * boostEarned;
    if (g_game.current) {
        if (g_game.current && (mode = g_game.current->mode) != 0)
            boostEarned = boostEarned * ((*mode).GetBoostEarnScale());
    }
    racerB->progress.boostBar.m_earned += boostEarned;
    racerB->progress.boostBar.m_fill += boostEarned;
    if (racerB->progress.boostBar.m_size < racerB->progress.boostBar.m_fill) {
        racerB->progress.boostBar.m_fill = racerB->progress.boostBar.m_size;
    }
}

#pragma inline_depth(0)
// FUNCTION: 0x00027500 ?V25@CModeRaceSlots@@UAE_NHPAUCCarEntity@@0H@Z
// Rule check for slot 25's event kinds 1..6 (the jump table at 0x27658): kind 1 marks the two opponents'
// progress as met, 2 compares them, 3/4 and 5/6 call the score tests; for 5/6 the result also counts
// towards the "second hit" bonus (m_46 reaching 2 posts message 0x90 to the opponent's combo).
bool CModeRaceSlots::V25(int kind, CCarEntity *carA, CCarEntity *carB, int extra)
{
    CRacer *racerA = (CRacer *)carA;        // q31x: slot 25 hands the offline modes racers
    CRacer *racerB = (CRacer *)carB;
    bool passed;
    bool bonusEligible = false;
    switch (kind) {
    case 1:
        ScoreMarkMet(&racerA->progress.opponent->progress, racerB->progress.opponent);
        ScoreMarkMet(&racerB->progress.opponent->progress, racerA->progress.opponent);
        passed = true;
        break;
    case 2:
        passed = Func_197EA0(racerA->progress.opponent, racerB->progress.opponent);
        break;
    case 3:
        passed = Func_197D20((CCarEntity *)racerA, (CCarEntity *)racerB, (int)extra, 0);
        break;
    case 4:
        passed = Func_197D20((CCarEntity *)racerA, (CCarEntity *)racerB, (int)extra, 1);
        break;
    case 5:
        passed = Func_197BE0((CCarEntity *)racerA, false, (CCarEntity *)racerB, (int)extra);
        if (racerB->progress.opponent->progress.kind == 0)
            bonusEligible = true;
        else
            m_45 = false;
        break;
    case 6:
        passed = Func_197BE0((CCarEntity *)racerA, true, (CCarEntity *)racerB, (int)extra);
        if (racerB->progress.opponent->progress.kind == 0)
            bonusEligible = true;
        else
            m_45 = false;
        break;
    default:
        passed = false;
        break;
    }
    if (m_45 && bonusEligible && passed) {
        char &hitCount = reinterpret_cast<char &>(m_46);
        if (++hitCount == 2) {
            ((CScoreCombo *)((char *)racerB->progress.opponent + 0x11F4))->Post(0x90, 0, -1, false);
            m_45 = false;
        }
    }
    return passed;
}

#pragma inline_depth()
