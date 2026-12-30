// Road Rage (CB3OfflineRoadRageLogic): rivals are sent into the race one after another, hard hits and crashes damage a car, a wrecked
// rival counts for the player who did it, and the event ends when the time is up or the player's own car is wrecked.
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
#include "world/eventmarkers.h"         // CEventHeader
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
#include "physics/cardamage.h"
#include "core/conv.h"
#include <string.h>

// The file's own constants, in the game's order. The two gaps are the distances at which a rival is moved back to the player.
const float krGapBehindWarning = 140.0f;
const float krGapAheadWarning  = 160.0f;
const float krEventTime        = 180.0f;

#define g_startDamagePercent IN_OBJECT(g_eventRequest, 0x38, int *)  // 0x00463B28 (the damage in percent a player's car starts with)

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
// Slot 2, once per frame; the two-player mode (vtable 0x3A9B18) uses it too. At the start the track loads, then comes the rolling
// start as in CModeRaceSlots::Update. The event itself: the music of a race, the damage of the cars, the rivals
// (UpdatePlayingState) and the pause button, until every player at this console is out. Every state ends with
// the update of the racers' scores, and on a point-to-point track with taking out the rivals that come near its end.
void CB3OfflineRoadRageLogic::Update()
{
    UpdateSlots();
    switch (m_state) {
    case RACEMODE_RUN: {
        // The music of the race, as in CModeRaceSlots::Update: a song of the menus makes room for it, the DJ may finish.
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
        m_48 = -1.0f;
        if (!HasRollingStart())
            ArmRacerTimers(krStartCountdown);
        // Is every player at this console out? The camera of one who is stands still ahead of the car on the road.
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
            m_state = RACEMODE_OVER;
            if (!g_replayPlaying) {
                g_game.current->owner->OnChallengeFinishDriving();
                OnRaceFinished(g_raceRequest);
                ChangeState(&g_menuFlow, kMenuStateEventFinished, 0);
            }
        } else {
            UpdateCarDamage();
            UpdatePlayingState();
            if (g_game.pausedBy == -1 && !g_replayPlaying) {
                for (char pad = 0; pad < 2; pad++) {
                    if ((&g_player1Active)[pad * 0x24]) {
                        if (g_game.input.StartButtonPressed(true, pad))
                            g_game.pauseRequest = pad;
                    }
                }
            }
        }
        break;
    }
    case RACEMODE_START:
        // The world is ready: the event's info screen, and with it the rolling start; the event runs when that is over.
        g_musicPlayer.SetModeOol(MUSICMODE_PRE_RACE);
        {
            bool worldReady = m_worldPrepared;
            m_48 = -1.0f;
            if (worldReady) {
                g_menuFlow.SetState(kMenuStateChallengeInfo, 0);
                g_raceClockHeld = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
                m_worldPrepared = false;
                if (HasRollingStart()) {
                    OnIntroFinished();
                    ArmRacerTimers(krStartCountdown);
                }
            } else if (HasRollingStart()) {
                if (g_worldTime > g_raceState.racerPool[0].progress.startTime)
                    m_state = RACEMODE_RUN;
            }
        }
        break;
    }
    for (int i = 0; i < g_raceState.numRacers; i++)
        ScoreUpdate(&g_raceState.racers[i]->progress);
    // A point-to-point track ends: a rival within its last 20 track points leaves the road.
    for (int i = 0; i < g_raceState.numAIDrivers; i++) {
        CAIDriverSlot *driver = &g_raceState.aiDrivers[i];
        if (g_raceState.pointToPoint && driver->Racer()->progress.slice >= g_raceState.numSplits - 20 &&
            driver->Racer()->progress.active) {
            driver->Racer()->progress.active = false;
            ((CB3RaceCar *)driver)->OnSetActive(false);
        }
    }
}

// FUNCTION: 0x00025500 ?UpdatePlayingState@CB3OfflineRoadRageLogic@@UAEXXZ
// Slot 67, per frame, the rivals (AI racers): a rival that has fallen too far behind or got too far ahead of its target player is
// put 30 track points in front of or behind that player with a whole car and some speed (at most every 4 seconds). One that is
// not on the road is put in front of the player once its staggered start time has passed. That is how the event begins, and
// how a wrecked rival comes back: when its crash is over CB3AICar::UpdateDead takes it off the road, and here it returns whole.
void CB3OfflineRoadRageLogic::UpdatePlayingState()
{
    for (int i = 0; i < g_raceState.numAIDrivers; i++) {
        CRacer *racer = (CRacer *)&g_raceState.aiDrivers[i];
        CCarEntity **pcar = &racer->progress.car;
        if (!racer->progress.crashing) {
            CRacer *target = g_raceState.numLocal == 0 ? 0 : &g_raceState.racerPool[(*pcar)->m_comparedPlayer];
            if (!g_raceState.pointToPoint || target->progress.slice < g_raceState.numSplits - 30) {
                if (racer->progress.active) {
                    if (m_nextResetTime[racer->progress.slot] < g_worldTime) {
                        // On the road: too far behind goes in front of the player, too far ahead goes behind.
                        float gap = racer->progress.gaps[target->progress.slot];
                        if ((!*pcar || !(*pcar)->m_fullPhysics) && (*pcar)->m_playerPlace == PLAYERPLACE_BEHIND && gap > krGapBehindWarning) {
                            if (!g_raceState.pointToPoint || target->progress.slice + 30 < g_raceState.numSplits - 25) {
                                ResetCarInSlice(target->progress.slice + 30,target->progress.car->m_matrix, racer);
                                ResetCarDamage(racer);
                                static float s0 = StaticIdentity(13.4112f);     // 30 mph, so that the player catches up
                                ((CVehicle *) *pcar)->SetForwardSpeed(s0);
                                m_nextResetTime[racer->progress.slot] = g_worldTime + 4.0f;
                            }
                        } else if ((!*pcar || !(*pcar)->m_fullPhysics) && (*pcar)->m_playerPlace == PLAYERPLACE_AHEAD && gap < -krGapAheadWarning) {
                            if (!g_raceState.pointToPoint || target->progress.slice - 30 > 0) {
                                ResetCarInSlice(target->progress.slice - 30,target->progress.car->m_matrix, racer);
                                ResetCarDamage(racer);
                                static float s1 = StaticIdentity(44.704f);      // 100 mph, to catch up with the player
                                ((CVehicle *) *pcar)->SetForwardSpeed(s1);
                                m_nextResetTime[racer->progress.slot] = g_worldTime + 4.0f;
                            }
                        }
                    }
                } else {
                    // Not on the road: at the start one more rival every 5 seconds (with two players, two more).
                    bool startTimePassed;
                    if (g_raceState.numLocal == 1)
                        startTimePassed = g_worldTime > i * 5.0f;
                    else
                        startTimePassed = g_worldTime > (i / 2) * 5.0f;
                    if (racer->progress.livesLeft == 0) {
                        if (startTimePassed) {
                            ResetCarInSlice(target->progress.slice + 30, target->progress.car->m_matrix, racer);
                            bool wasZero = racer->progress.livesLeft == 0;
                            racer->progress.livesLeft = 1;
                            if (wasZero != false) {
                                if (wasZero)
                                    g_raceState.numActiveRacers++;
                                else
                                    g_raceState.numActiveRacers--;
                            }
                            racer->progress.carHealth = 1.0f;
                            ((CRacerSlotObject *) g_slotCars[racer->progress.slot].car)->StopCrashing();
                            if (racer->progress.active != true) {
                                racer->progress.active = true;
                                ((CB3RaceCar *)racer)->OnSetActive(true);
                            }
                            static float s2 = StaticIdentity(13.4112f);     // 30 mph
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
// Slot 19 (shared by 0x3A9B18): a crash is over, before the car goes back on the road. It takes the damage of a crash; a player
// whose car is then wrecked is out. After the crash of a player who has made a takedown while their boost bar was locked all rivals
// are set to keep control when they are hit (difficultyType 2), but in a road rage they have that from the start (0x172870).
void CB3OfflineRoadRageLogic::OnPreCrashReset(CCarEntity *car)
{
    CRacer *racer = car->m_racer;
    if (racer->progress.takenDown && racer->progress.takenDownBy)
        DamageRaceCar(racer, racer->progress.takenDownBy, DAMAGE_TAKEN_DOWN);
    else
        DamageRaceCar(racer, 0, DAMAGE_CRASHED);
    if (racer->progress.livesLeft && racer->progress.carHealth == 0.0f && racer->progress.kind == RACERKIND_PLAYER)
        OnCarWrecked(racer, 0);
    if (car->m_racer->progress.crashRecorder)
        UpdateComboCollidingPairs(car->m_racer->progress.crashRecorder);
    if (racer->progress.kind == RACERKIND_PLAYER) {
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
    CChallenge *owner = g_session->owner;
    if (owner) {
        switch (owner->type) {
        case CHALLENGETYPE_SINGLE:
            // EVENTTITLE_SPLIT_ROAD_RAGE for two players, else EVENTTITLE_SINGLE_ROAD_RAGE
            return (((g_raceState.numLocal <= 1) - 1U) & 3) + EVENTTITLE_SINGLE_ROAD_RAGE;
        case CHALLENGETYPE_SERIES:
            return EVENTTITLE_ROAD_RAGE;
        }
    }
    return EVENTTITLE_SINGLE_ROAD_RAGE;
}

// FUNCTION: 0x00025970 ?OnRaceCarCollision@CB3OfflineRoadRageLogic@@UAE_NHPAUCCarEntity@@0M@Z
// Slot 25: `attacker` has hit `victim` in the way `kind`; the victim takes the damage for it, which is
// nothing for all but the two hard hits (krCrashCost, gamemode.cpp); those also knock a part off.
bool CB3OfflineRoadRageLogic::OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, float strength)
{
    bool ok = CModeRaceSlots::OnRaceCarCollision(kind, attacker, victim, strength);
    if (ok) {
        switch (kind) {
        case RACECONTACT_TOUCHING:
            DamageRaceCar(victim->m_racer, attacker->m_racer, DAMAGE_TOUCHING);
            break;
        case RACECONTACT_GRINDING:
            DamageRaceCar(victim->m_racer, attacker->m_racer, DAMAGE_GRINDING);
            break;
        case RACECONTACT_LIGHT_SLAM:
            DamageRaceCar(victim->m_racer, attacker->m_racer, DAMAGE_LIGHT_SLAM);
            break;
        case RACECONTACT_LIGHT_SHUNT:
            DamageRaceCar(victim->m_racer, attacker->m_racer, DAMAGE_LIGHT_SHUNT);
            break;
        case RACECONTACT_SLAM:
            DamageRaceCar(victim->m_racer, attacker->m_racer, DAMAGE_SLAM);
            DetachNextPart(victim->m_racer);
            break;
        case RACECONTACT_SHUNT:
            DamageRaceCar(victim->m_racer, attacker->m_racer, DAMAGE_SHUNT);
            DetachNextPart(victim->m_racer);
            break;
        }
    }
    return ok;
}

// Slot 23: a rival taken down by a player is wrecked at once, a player only if their car had less than 30% of its health left.
// FUNCTION: 0x00025a30 ?OnTakedown@CB3OfflineRoadRageLogic@@UAEXPAUCRacer@@0@Z
void CB3OfflineRoadRageLogic::OnTakedown(CRacer *victim, CRacer *attacker)
{
    CModeSlots::OnTakedown(victim, attacker);
    if (attacker->progress.boostBar.m_locked && attacker->progress.kind == RACERKIND_PLAYER)
        m_lockedBoostTakedown[attacker->progress.playerIndex] = 1;
    if (victim->progress.kind == RACERKIND_AI && attacker->progress.kind == RACERKIND_PLAYER)
        OnCarWrecked(victim, attacker);
    if (victim->progress.kind == RACERKIND_PLAYER && 0.3f > victim->progress.carHealth)
        OnCarWrecked(victim, attacker);
}

// FUNCTION: 0x00025ab0 ?OnWorldPrepared@CB3OfflineRoadRageLogic@@UAEXXZ
// Race-start reset (shared with 0x3A9B18): every car is whole (a player's less the damage carried over), the rivals wait, in an
// event of the World Tour the player gets the medal targets and 180 seconds, and the players' flags and shown medals are cleared.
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
        if (racer->progress.kind == RACERKIND_PLAYER)
            racer->progress.carHealth = 1.0f - (float) g_startDamagePercent * kHundredth;
        else
            racer->progress.carHealth = 1.0f;
        if (racer->progress.kind == RACERKIND_AI) {
            if (racer->progress.active) {
                racer->progress.active = false;
                ((CB3RaceCar *)racer)->OnSetActive(false);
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
        g_roadRageMedalTakedowns[MEDAL_BRONZE] = (int) g_currentEvent->m_medalLimits[CEventHeader::LIMIT_BRONZE];
        g_roadRageMedalTakedowns[MEDAL_SILVER] = (int) g_currentEvent->m_medalLimits[CEventHeader::LIMIT_SILVER];
        g_roadRageMedalTakedowns[MEDAL_GOLD] = (int) g_currentEvent->m_medalLimits[CEventHeader::LIMIT_GOLD];
        targets = g_roadRageMedalTakedowns;
    }
    for (int playerIdx = 0; playerIdx < g_raceState.numLocal; playerIdx++) {
        CRacer *localRacer = &g_raceState.racerPool[playerIdx];
        localRacer->progress.combo.m_unusedAward = AWARD_RAGEBREAKER_AVAILABLE;
        m_lockedBoostTakedown[playerIdx] = 0;
        if (g_session) {
            if (g_session->owner == (CChallenge *)& g_game.series) {
                localRacer->progress.takedownTargets = targets;
                localRacer->progress.timeLimit = krEventTime;
            }
        }
        m_shownMedal[playerIdx] = MEDAL_NONE;
    }
}

// FUNCTION: 0x00025c50 ?OnPlayerCarDeath@CB3OfflineRoadRageLogic@@UAEXPAUCRacer@@@Z
// Slot 29: wrecks the player's car at once and blows it up. Nothing in the game calls it for an offline mode: OnPreCrashReset and
// OnTakedown wreck a car by OnCarWrecked.
void CB3OfflineRoadRageLogic::OnPlayerCarDeath(CRacer *racer)
{
    OnCarWrecked(racer, 0);
    int slot = racer->progress.slot;
    CSlotCar *car = g_slotCars[slot].car;
    StartCrashOfRaceCar(&g_crashActionDirector, car, slot, 0, 0);
    car->FireAirRamWithDirection(RAM_REAR | RAM_RIGHT, 0.3f, &((CCarEntity *)car)->m_matrix->row[1]);
    ((CCarEntity *)car)->m_damage->pending |= DAMAGEFX_EXPLOSION | DAMAGEFX_BURNT;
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
    if (racer->progress.kind == RACERKIND_PLAYER) {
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
        g_raceClockNewRate = 5;
        g_trafficSpawnStopped = 1;
    }
    if (other) {
        other->progress.carsWrecked++;
    }
    // The player who did it gets the points, the medal it may have brought, and the message on the screen.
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
            CB3StageLogic *mode = g_session->mode;
            amount = g_roadRageTakedownPoints[step];
            if (mode->GetScoreModeFlags() & SCOREMODE_TAKEDOWNS) {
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
        if (r->progress.combo.m_award > AWARD_TARGET_ELIMINATED) {
            if (g_session->mode->GetScoreModeFlags() & SCOREMODE_TAKEDOWNS) {
                r->progress.combo.m_awardValue = Max(amount, r->progress.combo.m_awardValue);
            }
        } else {
            r->progress.combo.m_forced = forced;
            if (r->progress.combo.m_racer->progress.crashing) {
                if (!forced) {
                    continue;
                }
            }
            if (!(g_session->mode->GetScoreModeFlags() & SCOREMODE_TAKEDOWNS)) {
                amount = 0;
            }
            r->progress.combo.m_award = AWARD_TARGET_ELIMINATED;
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
