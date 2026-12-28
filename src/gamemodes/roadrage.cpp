// Road Rage (CB3OfflineRoadRageLogic): rivals are sent into the race one after another, every hit damages a car, a wrecked rival counts for
// the player who did it, and the event ends when the time is up or the player's own car is wrecked.
#define OWN_g_slotCars            // config/inobject_keep.txt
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
#include "physics/cardamage.h"
#include "core/conv.h"
#include <string.h>

// The cars, whose class is in vehicle/vehiclesim.h.
struct CVehicle
{
    void SetForwardSpeed(float t);      // 0x1204C0 (this=EAX, t=XMM0)
};

// The file's own constants, in the game's order. The two gaps are the distances at which a rival is moved back to the player.
const float krGapBehindWarning = 140.0f;
const float krGapAheadWarning  = 160.0f;
const float krEventTime        = 180.0f;

#define g_startDamagePercent IN_OBJECT(g_eventRequest, 0x38, int *)  // 0x00463B28 (the damage in percent a player's car starts with)

// A racer record seen through its vtable (the 0x27E0-byte records are polymorphic vehicle objects).
struct CRacerVtView
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3();
    virtual void S4(); virtual void S5(); virtual void S6(); virtual void S7();
    virtual void OnSetActive(bool restart);
};

#define g_trafficSpawnStopped IN_OBJECT(g_world, 0x3b19e, char *)  // 0x00649B9E (byte +3 of g_trafficActive's block; set when a human finishes)

// The time must stay an argument, not krStartCountdown read in here (the game's 4.5 is at 0x3B1AB4).
static __forceinline void ArmRacerTimers(float rCountdown)
{
    for (int i = 0; i < g_raceState.numRacers; i++) {
        CRacer *r = g_raceState.racers[i];
        if (r->progress.startTime < 0.0f)
            r->progress.startTime = rCountdown;
    }
}

extern int g_roadRageTakedownPoints[];            // 0x003F7530 (score per award step: 100, 250, 500, 1000, ...)

#pragma inline_depth(0)                 // ONLY-MATCHING: Min (0x114E0) and Max (0x11510) must be called, not inlined
static __forceinline int GmMin(int a, int b) { return Min(a, b); }
static __forceinline int GmMax(int a, int b) { return Max(a, b); }
#pragma inline_depth()

// The start value of UpdatePlayingState's statics (their guard bits are at 0x754B84). Must stay a function, so that they are not constants.
static inline float StaticIdentity(float v) { return v; }
int g_roadRageMedalTakedowns[3] = { 2, 4, 6 };                           // 0x003C84B4

// FUNCTION: 0x00025040 ?Prepare@CB3OfflineRoadRageLogic@@UAE_NXZ
bool CB3OfflineRoadRageLogic::Prepare()
{
    m_playerCanBeWrecked = true;
    m_4d = true;
    return CModeRaceSlots::Prepare();
}

// FUNCTION: 0x00025050 ?Update@CB3OfflineRoadRageLogic@@UAEXXZ
// Slot 2, once per frame; the two-player mode (vtable 0x3A9B18) uses it too. m_state 1: the track loads and the screen with the
// event's goals is up (OnQuit closes it). 2: the event: the music of a race, the damage of the cars, the rivals
// (UpdatePlayingState) and the pause button, until every player at this console is out; then 3, over. Every state ends with
// the update of the racers' scores, and on a point-to-point track with taking out the rivals that come near its end.
void CB3OfflineRoadRageLogic::Update()
{
    UpdateSlots();
    switch (m_state) {
    case 2: {
        int prevMusicMode = g_musicPlayer.m_mode;
        bool canRestartMusic = true;
        bool restarted = false;
        bool canStopMusic = true;
        g_musicSongFlags |= 4;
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
        m_48 = -1.0f;
        if (!CanRestart())
            ArmRacerTimers(krStartCountdown);
        bool allFinished = true;
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CStateMachine *flow = &g_playerFlows[i];
            bool *watching = &g_raceState.racerPool[i].progress.watching;
            if (g_raceState.racerPool[i].progress.state == RACESTATE_FINISHED) {
                flow->Notify(0x12, 0);
                *watching = true;
            } else {
                allFinished = false;
            }
        }
        if (allFinished) {
            m_state = 3;
            if (!g_noFrontEndReturn) {
                g_game.current->owner->OnChallengeFinishDriving();
                OnRaceFinished(g_raceRequest);
                ChangeState(&g_menuFlow, 0x94413EA3518C496Cui64, 0);
            }
        } else {
            UpdateCarDamage();
            UpdatePlayingState();
            if (g_game.pausedBy == -1 && !g_noFrontEndReturn) {
                for (char pad = 0; pad < 2; pad++) {
                    if ((&g_raceViewReset)[pad * 0x24]) {
                        if (g_game.input.StartButtonPressed(true, pad))
                            g_game.pauseRequest = pad;
                    }
                }
            }
        }
        break;
    }
    case 1:
        g_musicPlayer.SetModeOol(4);
        {
            bool armed = m_worldPrepared;
            m_48 = -1.0f;
            if (armed) {
                g_menuFlow.SetState(0x94413E497BA7576Bui64, 0);
                g_raceClockHeld = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
                m_worldPrepared = false;
                if (CanRestart()) {
                    OnQuit();
                    ArmRacerTimers(krStartCountdown);
                }
            } else if (CanRestart()) {
                if (g_worldTime > g_raceState.racerPool[0].progress.startTime)
                    m_state = 2;
            }
        }
        break;
    }
    for (int i = 0; i < g_raceState.numRacers; i++)
        ScoreUpdate(&g_raceState.racers[i]->progress);
    for (int i = 0; i < g_raceState.numAIDrivers; i++) {
        CAIDriverSlot *driver = &g_raceState.aiDrivers[i];
        if (g_raceState.pointToPoint && driver->Racer()->progress.slice >= g_raceState.numSplits - 20 &&
            driver->Racer()->progress.active) {
            driver->Racer()->progress.active = false;
            ((CRacerVtView *)driver)->OnSetActive(false);
        }
    }
}

// FUNCTION: 0x00025500 ?UpdatePlayingState@CB3OfflineRoadRageLogic@@UAEXXZ
// Slot 67, per frame, the rivals (AI racers) that are not out: a rival that has fallen too far behind or got too far ahead of
// its target player is put 30 track points in front of or behind that player with a whole car and some speed (at most every 4
// seconds); one that has not started yet is put in front of the player once its staggered start time passes.
void CB3OfflineRoadRageLogic::UpdatePlayingState()
{
    for (int i = 0; i < g_raceState.numAIDrivers; i++) {
        CRacer *racer = (CRacer *)&g_raceState.aiDrivers[i];
        CCarEntity **pcar = &racer->progress.car;
        if (!racer->progress.crashing) {
            CRacer *target = g_raceState.numLocal == 0 ? 0 : &g_raceState.racerPool[(*pcar)->m_comparedPlayer];
            if (!g_raceState.pointToPoint || target->progress.slice < g_raceState.numSplits - 0x1E) {
                if (racer->progress.active) {
                    if (m_nextResetTime[racer->progress.slot] < g_worldTime) {
                        float gap = racer->progress.gaps[target->progress.slot];
                        if ((!*pcar || !(*pcar)->m_fullPhysics) && (*pcar)->m_playerPlace == 3 && gap > krGapBehindWarning) {
                            if (!g_raceState.pointToPoint || target->progress.slice + 0x1E < g_raceState.numSplits - 0x19) {
                                ResetCarInSlice(target->progress.slice + 0x1E, target->progress.car->m_matrix, racer);
                                ResetCarDamage(racer);
                                static float s0 = StaticIdentity(13.4112f);
                                ((CVehicle *) *pcar)->SetForwardSpeed(s0);
                                m_nextResetTime[racer->progress.slot] = g_worldTime + 4.0f;
                            }
                        } else if ((!*pcar || !(*pcar)->m_fullPhysics) && (*pcar)->m_playerPlace == 2 && gap < -krGapAheadWarning) {
                            if (!g_raceState.pointToPoint || target->progress.slice - 0x1E > 0) {
                                ResetCarInSlice(target->progress.slice - 0x1E, target->progress.car->m_matrix, racer);
                                ResetCarDamage(racer);
                                static float s1 = StaticIdentity(44.704f);
                                ((CVehicle *) *pcar)->SetForwardSpeed(s1);
                                m_nextResetTime[racer->progress.slot] = g_worldTime + 4.0f;
                            }
                        }
                    }
                } else {
                    bool startTimePassed;
                    if (g_raceState.numLocal == 1)
                        startTimePassed = g_worldTime > i * 5.0f;
                    else
                        startTimePassed = g_worldTime > (i / 2) * 5.0f;
                    if (racer->progress.livesLeft == 0) {
                        if (startTimePassed) {
                            ResetCarInSlice(target->progress.slice + 0x1E, target->progress.car->m_matrix, racer);
                            bool wasZero = racer->progress.livesLeft == 0;
                            racer->progress.livesLeft = 1;
                            if (wasZero != false) {
                                if (wasZero)
                                    g_raceState.numActiveRacers++;
                                else
                                    g_raceState.numActiveRacers--;
                            }
                            racer->progress.carHealth = 1.0f;
                            ((CRacerSlotObject *) g_slotCars[racer->progress.slot].car)->OnBoostRefilled();
                            if (racer->progress.active != true) {
                                racer->progress.active = true;
                                ((CRacerVtView *) racer)->OnSetActive(true);
                            }
                            static float s2 = StaticIdentity(13.4112f);
                            ((CVehicle *) *pcar)->SetForwardSpeed(s2);
                            m_nextResetTime[racer->progress.slot] = g_worldTime + 4.0f;
                        }
                    }
                }
            }
        }
    }
}

// FUNCTION: 0x00025850 ?OnPreCrashReset@CB3OfflineRoadRageLogic@@UAEXPAUCCarEntity@@@Z
// Slot 19 (shared by 0x3A9B18): a car has crashed. It takes the damage of a crash; a player whose car is then wrecked is out.
void CB3OfflineRoadRageLogic::OnPreCrashReset(CCarEntity *car)
{
    CRacer *racer = car->m_racer;
    if (racer->progress.takenDown && racer->progress.takenDownBy)
        DamageRaceCar(racer, racer->progress.takenDownBy, BOOSTDRAIN_7);
    else
        DamageRaceCar(racer, 0, BOOSTDRAIN_8);
    if (racer->progress.livesLeft && racer->progress.carHealth == 0.0f && racer->progress.kind == 0)
        OnCarWrecked(racer, 0);
    if (car->m_racer->progress.crashRecorder)
        UpdateComboCollidingPairs(car->m_racer->progress.crashRecorder);
    if (racer->progress.kind == 0) {
        char &flag = m_lockedBoostTakedown[racer->progress.playerIndex];
        if (flag) {
            flag = 0;
            for (int i = 0; i < g_raceState.numAIDrivers; i++)
                g_raceState.aiDrivers[i].difficultyType = 2;
        }
    }
}

// FUNCTION: 0x00025930
int CB3OfflineRoadRageLogic::GetTitleType()
{
    CTaskView *owner = (CTaskView *)((CStageBase *)g_session)->owner;
    if (owner) {
        switch (owner->m_state) {
        case 0:
            return (((g_raceState.numLocal <= 1) - 1U) & 3) + 9;
        case 1:
            return 2;
        }
    }
    return 9;
}

// FUNCTION: 0x00025970 ?OnRaceCarCollision@CB3OfflineRoadRageLogic@@UAE_NHPAUCCarEntity@@0M@Z
// Slot 25: `attacker` has hit `victim` in the way `kind`; the victim takes the damage for it, and hard hits also knock a part off.
bool CB3OfflineRoadRageLogic::OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, float strength)
{
    bool ok = CModeRaceSlots::OnRaceCarCollision(kind, attacker, victim, strength);
    if (ok) {
        switch (kind) {
        case 1:
            DamageRaceCar(victim->m_racer, attacker->m_racer, BOOSTDRAIN_5);
            break;
        case 2:
            DamageRaceCar(victim->m_racer, attacker->m_racer, BOOSTDRAIN_4);
            break;
        case 3:
            DamageRaceCar(victim->m_racer, attacker->m_racer, BOOSTDRAIN_2);
            break;
        case 4:
            DamageRaceCar(victim->m_racer, attacker->m_racer, BOOSTDRAIN_3);
            break;
        case 5:
            DamageRaceCar(victim->m_racer, attacker->m_racer, BOOSTDRAIN_0);
            DetachNextPart(victim->m_racer);
            break;
        case 6:
            DamageRaceCar(victim->m_racer, attacker->m_racer, BOOSTDRAIN_1);
            DetachNextPart(victim->m_racer);
            break;
        }
    }
    return ok;
}

// FUNCTION: 0x00025a30 ?OnTakedown@CB3OfflineRoadRageLogic@@UAEXPAUCRacer@@0@Z
void CB3OfflineRoadRageLogic::OnTakedown(CRacer *victim, CRacer *attacker)
{
    CModeSlots::OnTakedown(victim, attacker);
    if (attacker->progress.boostBar.m_locked && attacker->progress.kind == 0)
        m_lockedBoostTakedown[attacker->progress.playerIndex] = 1;
    if (victim->progress.kind == 1 && attacker->progress.kind == 0)
        OnCarWrecked(victim, attacker);
    if (victim->progress.kind == 0 && 0.3f > victim->progress.carHealth)
        OnCarWrecked(victim, attacker);
}

// FUNCTION: 0x00025ab0 ?OnWorldPrepared@CB3OfflineRoadRageLogic@@UAEXXZ
// Race-start reset (shared with 0x3A9B18): every car is whole (a player's less the damage carried over), the rivals wait, a
// single player gets the medal targets and 180 seconds, and the players' flags and shown medals are cleared.
void CB3OfflineRoadRageLogic::OnWorldPrepared()
{
    CB3StageLogic::OnWorldPrepared();
    for (int racerIdx = 0; racerIdx < g_raceState.numRacers; racerIdx++) {
        CRacer *racer = g_raceState.racers[racerIdx];
        bool wasInactive = racer->progress.livesLeft == 0;
        racer->progress.livesLeft = 1;
        if (wasInactive != false) {
            if (wasInactive)
                g_raceState.numActiveRacers++;
            else
                g_raceState.numActiveRacers--;
        }
        if (racer->progress.kind == 0)
            racer->progress.carHealth = 1.0f - (float) g_startDamagePercent * kHundredth;
        else
            racer->progress.carHealth = 1.0f;
        if (racer->progress.kind == 1) {
            if (racer->progress.active) {
                racer->progress.active = false;
                ((CRacerVtView *)racer)->OnSetActive(false);
            }
            bool wasInactive2 = racer->progress.livesLeft == 0;
            racer->progress.livesLeft = 0;
            if (wasInactive2 != true) {
                if (wasInactive2)
                    g_raceState.numActiveRacers++;
                else
                    g_raceState.numActiveRacers--;
            }
        }
        m_nextResetTime[racerIdx] = 0.0f;
    }
    int *targets = 0;
    if (g_raceState.numLocal == 1) {
        g_roadRageMedalTakedowns[MEDAL_BRONZE] = (int) g_currentEvent->bronzeTarget;
        g_roadRageMedalTakedowns[MEDAL_SILVER] = (int) g_currentEvent->silverTarget;
        g_roadRageMedalTakedowns[MEDAL_GOLD] = (int) g_currentEvent->goldTarget;
        targets = g_roadRageMedalTakedowns;
    }
    for (int playerIdx = 0; playerIdx < g_raceState.numLocal; playerIdx++) {
        CRacer *localRacer = &g_raceState.racerPool[playerIdx];
        localRacer->progress.combo.m_14C = 0x87;
        m_lockedBoostTakedown[playerIdx] = 0;
        if (g_session) {
            if (((CStageBase *)g_session)->owner == (CTask *)& g_game.series) {
                localRacer->progress.takedownTargets = targets;
                localRacer->progress.timeLimit = krEventTime;
            }
        }
        m_shownMedal[playerIdx] = MEDAL_NONE;
    }
}

// FUNCTION: 0x00025c50 ?OnPlayerCarDeath@CB3OfflineRoadRageLogic@@UAEXPAUCRacer@@@Z
void CB3OfflineRoadRageLogic::OnPlayerCarDeath(CRacer *racer)
{
    OnCarWrecked(racer, 0);
    int slot = racer->progress.slot;
    CSlotCar *car = g_slotCars[slot].car;
    StartCrashOfRaceCar(&g_crashActionDirector, car, slot, 0, 0);
    car->FireAirRamWithDirection(10, 0.3f, &((CCarEntity *)car)->m_matrix->row[1]);
    ((CCarEntity *)car)->m_damage->pending |= 0x18;
}

// FUNCTION: 0x00025cc0 ?OnCarWrecked@CB3OfflineRoadRageLogic@@QAEXPAUCRacer@@0@Z
// A racer's car is wrecked: it is counted out of the active racers; a player retires (which ends the mode), and the opponent's
// carsWrecked goes up. A player who is that opponent then collects the points for the medal they are working towards.
void CB3OfflineRoadRageLogic::OnCarWrecked(CRacer *racer, CRacer *other)
{
    int lives = racer->progress.livesLeft;
    if (lives != -1) {
        if (lives > 0) {
            racer->progress.livesLeft = --lives;
            if (lives == 0) {
                g_raceState.numActiveRacers--;
            }
        }
    }
    racer->progress.carHealth -= 1.0f;
    if (racer->progress.carHealth < 0.0f) {
        racer->progress.carHealth = 0.0f;
    }
    if (racer->progress.livesLeft != 0) {
        racer->progress.carHealth = 1.0f;
        return;
    }
    if (racer->progress.kind == 0) {
        if (!m_playerCanBeWrecked) {
            return;
        }
        if (racer->progress.finishReason == FINISH_NONE) {
            if (MEDAL_NONE == racer->progress.takedownMedal) {
                racer->Retire(FINISH_LOST);
            } else {
                racer->Retire(FINISH_WON);
            }
        }
        g_timeScaleMode = 5;
        g_trafficSpawnStopped = 1;
    }
    if (other) {
        other->progress.carsWrecked++;
    }
    for (int i = 0; i < g_raceState.numLocal; i++) {
        CRacer *r = &g_raceState.racerPool[i];
        if (r->progress.livesLeft == 0) {
            continue;
        } else if (other != r) {
            continue;
        }
        int *takedownPoints = &r->progress.takedownPoints;
        const int *targets = r->progress.takedownTargets;
        int amount = 0;
        if (targets) {
            int step;
            switch (r->progress.takedownMedal) {
            case MEDAL_BRONZE :
                step = 1;
                break;
            case MEDAL_SILVER :
                step = 2;
                break;
            case MEDAL_GOLD :
                step = GmMin(r->progress.takedowns - targets[MEDAL_GOLD] + 3, 7);
                break;
            default :
                step = 0;
                break;
            }
            CB3StageLogic *mode = ((CStageBase *)g_session)->mode;
            amount = g_roadRageTakedownPoints[step];
            if (mode->GetScoreModeFlags() & 2) {
                int d = (int)(float) amount;
                r->progress.points += d;
                *takedownPoints += d;
            }
            int *shown = &m_shownMedal[i];
            // The same racer as r. Must stay looked up again.
            CRacer *local = &g_raceState.racerPool[i];
            if (*shown != local->progress.takedownMedal) {
                *shown = local->progress.takedownMedal;
                local->progress.combo.PostAward(local->progress.takedownMedal, 0);
            }
        }
        bool forced = r->progress.combo.m_forced;
        if (g_game.IsCrashMode()) {
            continue;
        }
        if (r->progress.combo.m_award > 0x85) {
            if (((CStageBase *)g_session)->mode->GetScoreModeFlags() & 2) {
                r->progress.combo.m_awardValue = Max(amount, r->progress.combo.m_awardValue);
            }
        } else {
            r->progress.combo.m_forced = forced;
            if (r->progress.combo.m_racer->progress.crashing) {
                if (!forced) {
                    continue;
                }
            }
            if (!(((CStageBase *)g_session)->mode->GetScoreModeFlags() & 2)) {
                amount = 0;
            }
            r->progress.combo.m_award = 0x85;
            r->progress.combo.m_awardValue = Max(amount, r->progress.combo.m_awardValue);
            *(int *)&r->progress.combo.m_awardTime = *(int *)&r->progress.combo.m_racer->progress.time;
            r->progress.combo.m_showAward = true;
        }
    }
}

// FUNCTION: 0x00025f40 ?ClearUpCrash@CB3OfflineRoadRageLogic@@UAE_NH@Z
bool CB3OfflineRoadRageLogic::ClearUpCrash(int racerIndex)
{
    if (m_playerCanBeWrecked) {
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CRacer *racer = &g_raceState.racerPool[i];
            if (racer && racer->progress.car->m_racerIndex == racerIndex) {
                if (racer->progress.carHealth == 0.0f || racer->progress.livesLeft == 0)
                    return false;
            }
        }
    }
    return true;
}

// FUNCTION: 0x00025fb0 ?GetGameModeScore@CB3OfflineRoadRageLogic@@UAEXHPBUCB3FinishedScore@@PAH@Z
void CB3OfflineRoadRageLogic::GetGameModeScore(int, const CB3FinishedScore *score, int *out)
{
    *out = score->takedowns;
}
