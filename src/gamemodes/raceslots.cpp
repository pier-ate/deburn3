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
#include "game/b3game.h"
#include "track/series.h"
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
#include "score/combo.h"
#include "score/scoreprogress.h"
#include "vehicle/vehiclemodel.h"
#include "ai/b3aicar.h"
#include "game/gameobj.h"
#include "audio/musicplayer.h"
#include "audio/musicplayerdata.h"
#include "input/options.h"
#include "fx/fxtypes.h"
#include "core/conv.h"
#include <string.h>

// Loads the tuning of a boost level into the bar. Must stay a helper for both arms of OnCrashStart.
static __forceinline void SetBoostBarLevel(CBoostBar *b, int level)
{
    b->m_level = level;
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
    if (bar.m_level < 3) {
        int level = ++bar.m_level;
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
        if (r->progress.startTime < 0.0f)
            r->progress.startTime = rCountdown;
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
    m_state = RACEMODE_START;
    CStateMachine *flow0 = &g_playerFlows[0];
    flow0->Notify(CAMEVENT_INTRO, 0);
    CStateMachine *flow1 = &g_playerFlows[1];
    flow1->Notify(CAMEVENT_INTRO, 0);
    m_48 = -1.0f;
    m_slamCount = 0;
    m_secondHitPossible = false;
    if (g_raceState.numRacers == 2)
        m_secondHitPossible = true;
    return true;
}

// FUNCTION: 0x00026d30 ?Update@CModeRaceSlots@@UAEXXZ
// The per-frame state machine of a race: single race, burning lap and split-screen race (and the end of the eliminator's
// Update). CB3OfflineRoadRageLogic::Update 0x25050 is the same with more steps. Before the start: once the world is
// ready the event's info screen opens. A mode with a rolling start (HasRollingStart) does not wait for it: the menus go on to the game
// at once, the screen stays for three seconds over the moving cars (CB3ChallengeInfoPage::Update), and the race runs when the
// start time of 4.5 seconds has passed. All six modes that use this class are of that kind, so the arms for !HasRollingStart never
// run. In the race: when every local racer has finished, it is over and the menus go to "event finished", else a player's START
// button pauses the game.
void CModeRaceSlots::Update()
{
    CModeSlots *self = (CModeSlots *)this;
    self->UpdateSlots();
    switch (self->m_state) {
    case RACEMODE_RUN: {
        // The music of the race: CMusicPlayer::SetMode(MUSICMODE_RACE) written out. A song of the menus makes room for it, but the
        // DJ, who talks before the race, may finish.
        int prevMusicMode = g_musicPlayer.m_mode;
        bool canRestartMusic = true;
        bool restarted = false;
        bool canStopMusic = true;
        g_musicSongFlags |= SONGF_IN_RACE;
        g_musicPlayer.m_fade = g_eventMusicFadeScale;
        g_musicOn = true;
        if (prevMusicMode != MUSICMODE_RACE) {
            g_musicPlayer.m_mode = MUSICMODE_RACE;
            switch (prevMusicMode) {
            case MUSICMODE_PRE_RACE:
                if (g_musicPlayer.m_state != MUSICSTATE_OFF) {
                    canRestartMusic = false;
                    canStopMusic = false;
                }
                // fall through
            case MUSICMODE_MENU:
            case MUSICMODE_MENU_2:
            case MUSICMODE_SILENT:
            case MUSICMODE_RACE:
                if (g_musicPlayer.m_state != MUSICSTATE_START_SONG) {
                    if (canStopMusic) {
                        g_musicPlayer.StopAll();
                        if (g_musicPlayer.m_mode == MUSICMODE_SILENT)
                            goto stopped;
                    }
                    if (canRestartMusic) {
                        if (g_musicPlayer.NeedsNewSong() || !g_musicPlayer.IsSongAllowed()) {
                            g_musicPlayer.ChooseNextSong();
                            restarted = true;
                        }
                        if (g_musicPlayer.m_noSongForMode)
                            g_musicPlayer.m_state = MUSICSTATE_NO_SONG;
                        else {
                            g_musicPlayer.PrepareSong();
                            g_musicPlayer.m_state = MUSICSTATE_WAIT_SONG;
                        }
                    }
                stopped:
                    if (g_musicPlayer.m_mode == MUSICMODE_PRE_RACE) {
                        g_musicPlayer.StopDjStream();
                        if (!restarted && (!g_musicPlayer.m_isBuiltIn || g_musicPlayer.m_needsNewSong || !g_musicPlayer.IsSongAllowed()))
                            g_musicPlayer.ChooseNextSong();
                        g_musicPlayer.m_state = MUSICSTATE_WAIT_SONG;
                    }
                }
                break;
            }
        }
        self->m_48 = -1.0f;
        if (!self->HasRollingStart())
            ArmRacerTimers(krStartCountdown);
        // Has every player at this console finished? The camera of one who has stands still ahead of the car on the road.
        bool allFinished = true;
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CStateMachine *flow = &g_playerFlows[i];
            bool *watching = &g_raceState.racerPool[i].progress.watching;
            if (g_raceState.racerPool[i].progress.state == RACESTATE_FINISHED) {
                flow->Notify(CAMEVENT_OUTRO, 0);
                *watching = true;
            } else {
                allFinished = false;
            }
        }
        if (allFinished) {
            // The end of the event: its result goes to the menus.
            self->m_state = RACEMODE_OVER;
            if (!g_replayPlaying) {
                g_game.current->owner->OnChallengeFinishDriving();
                OnRaceFinished(g_raceRequest);
                ChangeState(&g_menuFlow, kMenuStateEventFinished, 0);
            }
        } else if (g_game.pausedBy == -1 && !g_replayPlaying) {
            for (char pad = 0; pad < 2; pad++) {
                if ((&g_player1Active)[pad * 0x24]) {       // this player takes part (one entry of 0x24 bytes per player)
                    if (g_game.input.StartButtonPressed(true, pad))
                        g_game.pauseRequest = pad;
                }
            }
        }
        break;
    }
    case RACEMODE_START:
        // The world is ready: the event's info screen, and with it the rolling start; the race runs when that is over.
        g_musicPlayer.SetModeOol(MUSICMODE_PRE_RACE);
        {
            bool worldReady = self->m_worldPrepared;
            self->m_48 = -1.0f;
            if (worldReady) {
                g_menuFlow.SetState(kMenuStateChallengeInfo, 0);
                g_raceClockHeld = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
                self->m_worldPrepared = false;
                if (self->HasRollingStart()) {
                    self->OnIntroFinished();
                    ArmRacerTimers(krStartCountdown);
                }
            } else if (self->HasRollingStart()) {
                if (g_worldTime > g_raceState.racerPool[0].progress.startTime)
                    self->m_state = RACEMODE_RUN;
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
    CChallenge *owner = g_session->owner;
    if (owner) {
        switch (owner->type) {
        case CHALLENGETYPE_SINGLE:
            return g_raceState.numLocal > 1 ? EVENTTITLE_SPLIT_RACE : EVENTTITLE_SINGLE_RACE;
        case CHALLENGETYPE_SERIES:
            if (g_game.series.info->numStages > 1)
                return EVENTTITLE_GRAND_PRIX;
            return g_raceState.numAIDrivers != 1 ? EVENTTITLE_RACE : EVENTTITLE_FACE_OFF;
        }
    }
    return EVENTTITLE_SINGLE_RACE;
}

// FUNCTION: 0x000271e0 ?GetRacePositionType@CB3OfflineSingleRaceLogic@@UAEHXZ
int CB3OfflineSingleRaceLogic::GetRacePositionType() { return 2; }

// FUNCTION: 0x000271f0
bool CModeRaceSlots::StartReplay()
{
    ResetSlots();
    m_finished = false;
    m_state = RACEMODE_START;
    if (HasRollingStart()) {
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(CAMEVENT_ROLLING_START, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(CAMEVENT_ROLLING_START, 0);
    } else {
        CStateMachine *flow0 = &g_playerFlows[0];
        flow0->Notify(CAMEVENT_IN_GAME, 0);
        CStateMachine *flow1 = &g_playerFlows[1];
        flow1->Notify(CAMEVENT_IN_GAME, 0);
    }
    m_48 = -1.0f;
    return true;
}

// FUNCTION: 0x00027250 ?OnCrashStart@CModeRaceSlots@@UAEXPAUCCarEntity@@PBUCRaceResult@@@Z
// Slot 18 of both races, both road rages and the eliminator (all six but the burning lap): the score of the crashed car's racer
// notes the crash and its cause, and their boost bar loses a level, or all of them if boost was used while the bar was locked.
void CModeRaceSlots::OnCrashStart(CCarEntity *car, const CRaceResult *result)
{
    HandleCrashStart(result, &car->m_racer->progress);
    BarSetFull(car->m_racer->progress.boostBar, false);
    CRacer *opp = car->m_racer;
    if (opp->progress.boostBar.m_locked && opp->progress.boostBar.m_usedWhileLocked) {
        CBoostBar *bar = &opp->progress.boostBar;
        if (!bar->m_full) {
            if (!bar->m_infinite) {
                bar->m_fill -= opp->progress.boostBar.m_size * bar->m_multiplier;  // m_size must stay read through opp
                if (bar->m_fill <= 0.0f) {
                    bar->m_fill = 0.0f;
                    if (bar->m_boosting) {
                        if (!bar->m_locked) {
                            bar->m_boostRelease = true;
                        }
                    }
                }
            }
        }
        SetBoostBarLevel(&car->m_racer->progress.boostBar, 0);
    } else {
        CBoostBar *bar = &opp->progress.boostBar;
        int level = bar->m_level;
        if (level > 0) {
            level--;
            SetBoostBarLevel(bar, level);
            if (bar->m_fill > bar->m_size) {
                bar->m_fill = bar->m_size;
            }
            bar->m_full = false;
        }
    }
    CBoostBar *last = &car->m_racer->progress.boostBar;
    last->m_locked = false;
    last->m_usedWhileLocked = false;
}

// FUNCTION: 0x000273d0
void CB3StageLogic::OnNonFatalCollision(CCarEntity *car, CB3TrafficVehicle *vehicle)
{
    HandleNonFatalCollision(&car->m_racer->progress, (int)vehicle);
}

// FUNCTION: 0x000273f0 ?OnTakedown@CModeSlots@@UAEXPAUCRacer@@0@Z
// Slot 23: the base's handling; then the attacker's boost bar goes up a level
// (3 at most) and gets boost, scaled by the game mode; none in the crash modes.
void CModeSlots::OnTakedown(CRacer *victim, CRacer *attacker)
{
    CModeSlotsBase::OnTakedown(victim, attacker);
    if (attacker->progress.boostBar.m_level < 3)
        StepBoostLevel(attacker->progress.boostBar);
    float boostEarned = g_takedownBoost;
    if (g_game.IsCrashMode()) {
        return;
    }
    CB3StageLogic *mode;
    boostEarned = (attacker->progress.boostBar.m_multiplier + attacker->progress.boostBar.m_bonus) * boostEarned;
    if (g_game.current) {
        if (g_game.current && (mode = g_game.current->mode) != 0)
            boostEarned = boostEarned * ((*mode).GetBoostEarnScale());
    }
    attacker->progress.boostBar.m_earned += boostEarned;
    attacker->progress.boostBar.m_fill += boostEarned;
    if (attacker->progress.boostBar.m_size < attacker->progress.boostBar.m_fill) {
        attacker->progress.boostBar.m_fill = attacker->progress.boostBar.m_size;
    }
}

#pragma inline_depth(0)
// FUNCTION: 0x00027500 ?OnRaceCarCollision@CModeRaceSlots@@UAE_NHPAUCCarEntity@@0M@Z
// Slot 25: two racers' cars have touched in the way `kind` (RACECONTACT_). In a race of two, a player who is slammed twice
// without having slammed the rival gets the message "TAKE HIM DOWN!", once per race.
bool CModeRaceSlots::OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, float strength)
{
    bool passed;
    bool bonusEligible = false;
    switch (kind) {
    case RACECONTACT_TOUCHING:
        ScoreMarkTouching(&attacker->m_racer->progress, victim->m_racer);
        ScoreMarkTouching(&victim->m_racer->progress, attacker->m_racer);
        passed = true;
        break;
    case RACECONTACT_GRINDING:
        passed = ConfirmGrinding(attacker->m_racer, victim->m_racer);
        break;
    case RACECONTACT_LIGHT_SLAM:
        passed = ConfirmTradePaint(attacker, victim, strength, 0);
        break;
    case RACECONTACT_LIGHT_SHUNT:
        passed = ConfirmTradePaint(attacker, victim, strength, 1);
        break;
    case RACECONTACT_SLAM:
        passed = ConfirmSlam(attacker, false, victim, strength);
        if (victim->m_racer->progress.kind == RACERKIND_PLAYER)
            bonusEligible = true;
        else
            m_secondHitPossible = false;
        break;
    case RACECONTACT_SHUNT:
        passed = ConfirmSlam(attacker, true, victim, strength);
        if (victim->m_racer->progress.kind == RACERKIND_PLAYER)
            bonusEligible = true;
        else
            m_secondHitPossible = false;
        break;
    default:
        passed = false;
        break;
    }
    if (m_secondHitPossible && bonusEligible && passed) {
        if (++m_slamCount == 2) {
            victim->m_racer->progress.combo.Post(AWARD_TAKE_HIM_DOWN, 0, -1, false);
            m_secondHitPossible = false;
        }
    }
    return passed;
}

#pragma inline_depth()
