// CModeRaceSlots, the base of most offline modes: the race from the intro to its end, and how hits, takedowns and crashes change
// score and boost.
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
#include "gamemodes/offlinemodes.h"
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
#include "frontend/online/lobbypage.h"
#include "game/eventrequest.h"
#include "frontend/flow.h"
#include "frontend/carview.h"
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

// Loads the tuning of a boost level into the bar. Must stay a helper for both arms of OnCrashStart.
static __forceinline void SetBoostBarLevel(CBoostBar *b, int level)
{
    b->m_30 = level;
    b->m_size = g_boostBarSizes[level];
    b->m_rate = g_boostRate[level];
    b->m_multiplier = g_boostEarningMult[level];
    b->m_minFill = b->m_rate * g_minBoostTime;
}

// Sets the bar's "keep full" flag; a bar that is now kept full is topped up by its whole size (the same
// setter as onlinemode.cpp's). The test must stay on the stored flag, also where `full` is always false.
static __forceinline void BarSetFull(CBoostBar &bar, bool full)
{
    bar.m_full = full;
    if (bar.m_full)
        bar.Add(bar.m_size);
}

extern float g_takedownBoost;           // 0x003F73FC (720.0)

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

// The time must stay an argument, as in roadrage.cpp.
static __forceinline void ArmRacerTimers(float rCountdown)
{
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *r = g_raceState.racers[i];
        if (RawField<float>(r, 0x1350) < 0.0f)
            RawField<float>(r, 0x1350) = rCountdown;
    }
}

// FUNCTION: 0x00026ca0 ?Construct@CModeRaceSlots@@UAEXXZ
void CModeRaceSlots::Construct()
{
    m_finished = false;
    m_state = 0;
    m_takedownCameras[0].player = 0;
    m_takedownCameras[1].player = 1;
    m_worldPrepared = false;
}

// FUNCTION: 0x00026cc0 ?Prepare@CModeRaceSlots@@UAE_NXZ
bool CModeRaceSlots::Prepare()
{
    if (!ResetSlotsAndFlag())
        return false;
    m_finished = false;
    m_state = 1;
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

// FUNCTION: 0x00026d30 ?Update@CModeRaceSlots@@UAEXXZ
// Slot 2 of 0x3A9048/0x3A9770/0x3A9FB8 (tail of 0x3A9D50's): the race mode's per-frame state machine, the
// sibling of CB3OfflineRoadRageLogic::Update 0x25050 without its car-part/V67/AI-driver steps. State 1 (intro): music
// mode 4, then on the armed frame the menu flow goes to the in-race state 0x94413E497BA7576B (g_raceClockHeld set:
// the loading overlay ends), the race clock restarts and racer timers are armed; afterwards state 2 once
// g_worldTime passes racer 0's start time. State 2 (racing): music mode 5; when every local racer is out
// (racer+0x134C == 3) state 3 and back to the front end, else a pad A press picks the local player.
void CModeRaceSlots::Update()
{
    CModeSlots *self = (CModeSlots *)this;
    self->UpdateSlots();
    switch (self->m_state) {
    case 2: {
        int prevMusicMode = g_musicPlayer.m_mode;
        bool canRestartMusic = true;
        bool restarted = false;
        bool canStopMusic = true;
        g_sfxMixFlagsB |= 4;
        g_musicPlayer.m_fade = g_sfxScaleD;
        g_musicOn = true;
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
                        g_musicPlayer.StopAll();
                        if (g_musicPlayer.m_mode == 3)
                            goto stopped;
                    }
                    if (canRestartMusic) {
                        if (g_musicPlayer.IsIdle() || !g_musicPlayer.IsReady()) {
                            g_musicPlayer.Restart();
                            restarted = true;
                        }
                        if (g_musicPlayer.m_noSongForMode)
                            g_musicPlayer.m_state = 11;
                        else {
                            g_musicPlayer.PrepareSong();
                            g_musicPlayer.m_state = 0;
                        }
                    }
                stopped:
                    if (g_musicPlayer.m_mode == 4) {
                        g_musicPlayer.StopDjStream();
                        if (!restarted && (!g_musicPlayer.m_isBuiltIn || g_musicPlayer.m_isIdle || !g_musicPlayer.IsReady()))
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
            self->m_state = 3;
            if (!g_noFrontEndReturn) {
                g_game.current->owner->OnChallengeFinishDriving();
                OnRaceFinished(g_raceRequest);
                ChangeState(&g_menuFlow, 0x94413EA3518C496Cui64, 0);
            }
        } else if (g_game.pausedBy == -1 && !g_noFrontEndReturn) {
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
            bool armed = self->m_worldPrepared;
            self->m_48 = -1.0f;
            if (armed) {
                g_menuFlow.SetState(0x94413E497BA7576Bui64, 0);
                g_raceClockHeld = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
                self->m_worldPrepared = false;
                if (self->CanRestart()) {
                    self->OnQuit();
                    ArmRacerTimers(krStartCountdown);
                }
            } else if (self->CanRestart()) {
                if (g_worldTime > RawField<float>(&g_raceState.racerPool[0], 0x1350))
                    self->m_state = 2;
            }
        }
        break;
    }
    for (int i = 0; i < g_raceState.numRacers; i++)
        ScoreUpdate(&g_raceState.racers[i]->progress);
}

// FUNCTION: 0x00027170
int CB3OfflineSingleRaceLogic::GetTitleType()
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

// FUNCTION: 0x000271e0 ?GetRacePositionType@CB3OfflineSingleRaceLogic@@UAEHXZ
int CB3OfflineSingleRaceLogic::GetRacePositionType() { return 2; }

// FUNCTION: 0x000271f0
bool CModeRaceSlots::StartReplay()
{
    ResetSlots();
    m_finished = false;
    m_state = 1;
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

// FUNCTION: 0x00027250 ?OnCrashStart@CModeRaceSlots@@UAEXPAUCRacer@@PBUCRaceResult@@@Z
// Slot 18 (shared by 0x3A9B18/0x3A9770/0x3A9D50): copies the result to the opponent and
// resets its boost bar to level 0, or steps it down one level when both flags are set.
void CModeRaceSlots::OnCrashStart(CRacer *racer, const CRaceResult *result)
{
    SetRaceResult(result, &racer->progress.opponent->progress);
    BarSetFull(racer->progress.opponent->progress.boostBar, false);
    CRacer *opp = racer->progress.opponent;
    if (opp->progress.boostBar.m_55 && opp->progress.boostBar.m_56) {
        CBoostBar *bar = &opp->progress.boostBar;
        if (!bar->m_full) {
            if (!bar->m_infinite) {
                bar->m_fill -= opp->progress.boostBar.m_size * bar->m_multiplier;  // m_size must stay read through opp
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
void CB3StageLogic::OnNonFatalCollision(CRacer *racer, int arg)
{
    HandleNonFatalCollision(&racer->progress.opponent->progress, arg);
}

// FUNCTION: 0x000273f0 ?OnTakedown@CModeSlots@@UAEXPAUCRacer@@0@Z
// Race-event handler (vtable slot 23): runs the base race-event handling, steps the second racer's boost level
// up (capped at 3) and awards boost, scaled by the game mode; no award during replays.
void CModeSlots::OnTakedown(CRacer *racerA, CRacer *racerB)
{
    CModeSlotsBase::OnTakedown(racerA, racerB);
    if (racerB->progress.boostBar.m_30 < 3)
        StepBoostLevel(racerB->progress.boostBar);
    float boostEarned = g_takedownBoost;
    if (g_game.IsCrashMode()) {
        return;
    }
    CB3StageLogic *mode;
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
// FUNCTION: 0x00027500 ?OnRaceCarCollision@CModeRaceSlots@@UAE_NHPAUCCarEntity@@0H@Z
// Rule check for slot 25's event kinds 1..6 (the jump table at 0x27658): kind 1 marks the two opponents'
// progress as met, 2 compares them, 3/4 and 5/6 call the score tests; for 5/6 the result also counts
// towards the "second hit" bonus (m_46 reaching 2 posts message 0x90 to the opponent's combo).
bool CModeRaceSlots::OnRaceCarCollision(int kind, CCarEntity *carA, CCarEntity *carB, int extra)
{
    CRacer *racerA = (CRacer *)carA;        // slot 25 hands the offline modes racers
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
        passed = ConfirmGrinding(racerA->progress.opponent, racerB->progress.opponent);
        break;
    case 3:
        passed = ConfirmTradePaint((CCarEntity *)racerA, (CCarEntity *)racerB, (int)extra, 0);
        break;
    case 4:
        passed = ConfirmTradePaint((CCarEntity *)racerA, (CCarEntity *)racerB, (int)extra, 1);
        break;
    case 5:
        passed = ConfirmSlam((CCarEntity *)racerA, false, (CCarEntity *)racerB, (int)extra);
        if (racerB->progress.opponent->progress.kind == 0)
            bonusEligible = true;
        else
            m_45 = false;
        break;
    case 6:
        passed = ConfirmSlam((CCarEntity *)racerA, true, (CCarEntity *)racerB, (int)extra);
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
