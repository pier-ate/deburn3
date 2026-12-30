// The online team mode with a time limit (CB3OnlineRoadRageRaceLogic): one team, the runners, races against the clock, the other,
// the pursuers (the red team: m_onRedTeam in a player's key), tries to wreck its cars. `progress.isPursuer` is true
// for them from the start.
// The base class shared with the other online modes is in onlinemode.cpp.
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
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/inobject.h"
#include "net/sessionhost.h"         // IsSessionHost
#include "gamemodes/onlinemodeglobals.h"
#include "game/b3game.h"
#include "core/rdataconst.h"
#include <string.h>
#include <stdlib.h>
#include "game/racers.h"
#include "vehicle/snapshotbuffer.h"
#include "cg1/statemachine.h"
#include "app/feloader.h"
#include "game/memoryblock.h"
#include "score/scoreprogress.h"
#include "core/conv.h"
#include "score/combo.h"
#include "cg1/netclock.h"
#include "core/maths.h"
#include "audio/soundmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/online/lobbypage.h"
#include "app/racetask.h"
#include "core/textbank.h"
#include "gamemodes/modetext.h"
#include "score/boostbar.h"
#include "audio/musicplayer.h"
#include "game/eventrequest.h"
#include "hud/hudplayer_min.h"
#include "gamemodes/memorymanagerxbox.h"
#include "frontend/frontendrequest.h"           // g_frontEndRequest
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner)
#include "game/snapshotin.h"                    // g_snapshotIn (0x004D5144)
#include "gamemodes/gamemode.h"

static __forceinline float PadClamped18(CPad &pad)
{
    float v = pad.Value(kPadX);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// CBoostBar::Add (0x17A530) with other steps in between.
// ONLY-MATCHING: BarCopy and the copies `fill` and `earned` must stay, for OnWorldPrepared 0x29140 and OnPostCrashReset below.
template <class T> static __forceinline T BarCopy(const T &v) { return v; }

static __forceinline void BarTopUp(CBoostBar &bar, float amount)
{
    if (g_game.IsCrashMode())
        return;
    float scaled = (bar.m_bonus + bar.m_multiplier) * amount;
    CB3StageLogic *mode;
    if (g_game.current && (mode = g_game.current->mode) != 0)
        scaled = mode->GetBoostEarnScale() * BarCopy(scaled);
    float fill = BarCopy(scaled);
    float earned = scaled;
    earned += bar.m_earned;
    bar.m_earned = earned;
    fill += bar.m_fill;
    bar.m_fill = fill;
    if (fill > BarCopy(bar.m_size))
        bar.m_fill = bar.m_size;
}

// Sets the bar's "keep full" flag; a bar that is now kept full is topped up by its whole size. The test must
// stay on the stored flag, also where `full` is always false.
static __forceinline void BarSetFull(CBoostBar &bar, bool full)
{
    bar.m_full = full;
    if (bar.m_full)
        BarTopUp(bar, bar.m_size);
}

// ONLY-MATCHING: `total` by reference, for the additions in OnTakedown and OnRaceCarFinished.
static __forceinline void AddPoints(int &total, int points) { total += points; }

#include "fx/fxtypes.h"                 // MultiplierKind / g_crashScore
#include "game/savegame.h"              // g_profile, ApplyProfile

static inline CB3StageLogic *SessionMode()
{
    return g_session->mode;
}

// FUNCTION: 0x00028950
bool CB3OnlineRoadRageRaceLogic::Prepare()
{
    m_state = MODE_STATE_LAUNCH;
    g_frameTimerMode = TIMERMODE_KEEP_TIME;
    for (int i = 0; i < 6; i++)
        m_carHealth[i] = kHundred;
    m_numPursuersPlaced = 0;
    m_numRunnersPlaced = 0;
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(CAMEVENT_INTRO, 0);
    m_crashNode[0] = 0;
    m_crashNode[1] = 0;
    m_statusArrived = false;
    m_quitRequested = false;
    m_worldPrepared = true;
    m_statusPlayer = -1;
    return true;
}

// FUNCTION: 0x000289d0 ?Update@CB3OnlineRoadRageRaceLogic@@UAEXXZ
// The mode's state machine (per frame; state at +0x60): load the track, start the clock synchronisation, agree on the start time
// and wait for it, the race, send my result. In the race: as soon as a player reaches the goal the
// runners have won, and once every runner is out the pursuers have (Retire).
void CB3OnlineRoadRageRaceLogic::Update()
{
    g_netSession.UpdateHostKeepAlive(0);
    switch (m_state) {
    case MODE_STATE_START:
        m_state = MODE_STATE_LAUNCH;
        return;
    case MODE_STATE_LAUNCH:
        g_musicPlayer.SetModeOol(MUSICMODE_PRE_RACE);
        if (UpdateLaunch(false, true))
            m_state = MODE_STATE_PREPARE_COUNTDOWN;
        return;
    case MODE_STATE_PREPARE_COUNTDOWN:
        m_waitStartTime = g_audioTime;
        g_netSession.UpdateHostKeepAlive(1);
        BeginCountdownSync();
        HudInitModeWidgets(&g_hudManager);
        m_state = g_netSession.IsGameOwner() ? MODE_STATE_WAIT_INIT_HOST : MODE_STATE_WAIT_INIT_CLIENT;
        return;
    case MODE_STATE_WAIT_INIT_HOST:
        if (UpdateWaitInitCountdownHost(this))
            m_state = MODE_STATE_WAIT_COUNTDOWN;
        return;
    case MODE_STATE_WAIT_INIT_CLIENT:
        if (UpdateWaitInitCountdownClient(this))
            m_state = MODE_STATE_WAIT_COUNTDOWN;
        return;
    case MODE_STATE_WAIT_COUNTDOWN:
        UpdateWaitCountdown();
        return;
    case MODE_STATE_RACING: {
        g_musicPlayer.SetModeOol(MUSICMODE_RACE);
        UpdateCarDamage();
        if (UpdateRacing()) {
            CStateMachine &flow = g_playerFlows[0];
            flow.Notify(CAMEVENT_OUTRO, 0);
            g_raceState.racerPool[0].progress.watching = true;
            ReturnToFrontEndIfNeeded();
            m_state = MODE_STATE_SEND_RESULTS;
        }
        // A runner has reached the goal: every pursuer has lost, every other runner has won.
        bool anyFlagged = false;
        for (int i = 0; i < g_raceState.numRacers; i++) {
            if (g_raceState.racers[i]->progress.playerFinished)
                anyFlagged = true;
        }
        if (anyFlagged) {
            if (g_raceState.racerPool[0].progress.isPursuer) {
                if (g_localFinishState == FINISH_NONE)
                    g_raceState.racerPool[0].Retire(FINISH_LOST);
            } else if (g_localFinishState == FINISH_NONE) {
                if (SessionMode()->GetScoreModeFlags()) {
                    g_raceState.racerPool[0].progress.points += 1500;
                    g_raceState.racerPool[0].progress.drivingPoints += 1500;
                }
                g_raceState.racerPool[0].Retire(FINISH_WON);
            }
        }
        // No runner is left on the road (wrecked, out, or gone from the game): the pursuers have won.
        bool allSettled = true;
        for (int i = 0; i < g_raceState.numRacers; i++) {
            CRacer *racer = g_raceState.racers[i];
            if (racer->progress.isPursuer)
                continue;
            int kind = racer->progress.kind;
            bool notDisabled = true;
            if (kind == RACERKIND_NETWORK && racer->progress.time > kTen)
                notDisabled = !racer->progress.netPlayer->disabled;
            bool isOut = racer->progress.finalScore.finishReason == FINISH_OUT;
            if (notDisabled && !racer->progress.retired) {
                if (!(kind == RACERKIND_NETWORK && racer->progress.netPlayer->disabled) && !isOut)
                    allSettled = false;
            }
        }
        if (allSettled) {
            if (g_raceState.racerPool[0].progress.isPursuer) {
                if (g_localFinishState == FINISH_NONE) {
                    bool noneLost = true;
                    for (int i = 0; i < g_raceState.numRacers; i++) {
                        CRacer *racer = g_raceState.racers[i];
                        if (!racer->progress.finalScore.isPursuer &&
                            racer->progress.finalScore.finishReason == FINISH_LOST)
                            noneLost = false;
                    }
                    if (!noneLost) {
                        if (SessionMode()->GetScoreModeFlags()) {
                            g_raceState.racerPool[0].progress.points += 1000;
                            g_raceState.racerPool[0].progress.attackPoints += 1000;
                        }
                    }
                    g_raceState.racerPool[0].Retire(FINISH_WON);
                }
            } else if (g_localFinishState == FINISH_NONE) {
                g_raceState.racerPool[0].Retire(FINISH_LOST);
            }
        }
        // The time that a runner has left.
        if (!g_raceState.racerPool[0].progress.isPursuer) {
            float raceTime = g_raceState.racerPool[0].progress.time;
            if (raceTime > 2.0f)
                g_raceState.racerPool[0].progress.timeLeft = g_raceState.racerPool[0].progress.timeLimit - raceTime;
        }
        QuitIfRequested();
        return;
    }
    case MODE_STATE_SEND_RESULTS:
        g_pads[g_padOfPlayer1].menu.rep[kMenuAccept].held = 0;
        if (UpdateSendResults()) {
            g_keptFinishedScore = g_localFinishedScore;
            m_state = MODE_STATE_DONE;
        }
        return;
    }
}

// FUNCTION: 0x00028d70
// Slot 3 (shared by four modes): while the player drives, the pad's camera buttons: look back, or go to the next view
// (race/incamerastate.cpp).
void COnlineStateMode::UpdateCameras()
{
    if (!g_frontEndShared.m_inGameMenu && m_state == MODE_STATE_RACING) {
        CPad &pad = g_game.input.pads[g_game.input.padOfPlayer[0]];
        if (PadClamped18(pad) != 0.0f) {
            CStateMachine &flow = g_playerFlows[0];
            flow.Notify(CAMEVENT_LOOK_BACK, 0);
            return;
        }
        if (pad.ButtonYPress() != 0.0f) {
            CStateMachine &flow = g_playerFlows[0];
            flow.Notify(CAMEVENT_CHANGE_VIEW, 0);
        }
    }
}

// FUNCTION: 0x00028e30
void COnlineRaceMode::OnIntroFinished()
{
    LeaveMode();
    m_state = MODE_STATE_RACING;
}

// FUNCTION: 0x00028e50
// Slot 25: `attacker` has hit `victim` in the way `kind`; the victim takes the damage for it, and hard hits also knock a part off.
bool CB3OnlineRoadRageRaceLogic::OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, float strength)
{
    bool ok = CB3OnlineStageLogic::OnRaceCarCollision(kind, attacker, victim, strength);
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

#pragma inline_depth(0)
// FUNCTION: 0x00028f10
// Slot 29: a racer's car is wrecked. The racer is out and, unless a more important one is up, gets the message "ELIMINATED!".
// ONLY-MATCHING: Max (0x11510) must be called here, not inlined, hence the pragma and the steps of CScoreCombo::Post written out.
void CB3OnlineRoadRageRaceLogic::OnPlayerCarDeath(CRacer *racer)
{
    if (!racer->progress.retired) {
        racer->progress.retired = true;
        if (!g_game.IsCrashMode()) {
            if (racer->progress.combo.m_award > AWARD_ELIMINATED) {
                if (g_game.current->mode->GetScoreModeFlags())
                    racer->progress.combo.m_awardValue = Max(0, racer->progress.combo.m_awardValue);
            } else {
                racer->progress.combo.m_forced = true;
                g_game.current->mode->GetScoreModeFlags();
                racer->progress.combo.m_award = AWARD_ELIMINATED;
                racer->progress.combo.m_awardValue = Max(0, racer->progress.combo.m_awardValue);
                *(int *)&racer->progress.combo.m_awardTime = *(int *)&racer->progress.combo.m_racer->progress.time;
                racer->progress.combo.m_showAward = true;
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x00028fd0
void CB3OnlineRoadRageRaceLogic::OnNetworkCarDeath(CRacer *racer)
{
    if (!racer->progress.retired)
        racer->progress.retired = true;
}

// FUNCTION: 0x00028ff0
// Slot 19: a crash is over, before the car goes back on the road. It takes the damage of a crash; a runner whose car is then
// wrecked is out (slot 29).
void CB3OnlineRoadRageRaceLogic::OnPreCrashReset(CCarEntity *car)
{
    CRacer *racer = car->m_racer;
    if (racer->progress.takenDown && racer->progress.takenDownBy)
        DamageRaceCar(racer, racer->progress.takenDownBy, DAMAGE_TAKEN_DOWN);
    else
        DamageRaceCar(racer, 0, DAMAGE_CRASHED);
    racer = car->m_racer;
    if (racer->progress.kind == RACERKIND_PLAYER && !racer->progress.isPursuer && racer->progress.carHealth == 0.0f)
        OnPlayerCarDeath(racer);
    SFxObj *recorder = car->m_racer->progress.crashRecorder;
    if (recorder)
        UpdateComboCollidingPairs(recorder);
}

// FUNCTION: 0x00029080 ?OnPostCrashReset@CB3OnlineRoadRageRaceLogic@@UAEXPAUCCarEntity@@@Z
// Slot 20: the car's racer drops one boost level, unless it is one of the pursuers.
void CB3OnlineRoadRageRaceLogic::OnPostCrashReset(CCarEntity *car)
{
    if (car->m_racer->progress.kind == RACERKIND_PLAYER) {
        int idx = car->m_racer->progress.playerIndex;
        m_timerB[idx] = 4.0f;
        m_timerC[idx] = 4.0f;
    }
    if (!car->m_racer->progress.isPursuer) {
        BarSetFull(car->m_racer->progress.boostBar, false);
        CBoostBar &bar = car->m_racer->progress.boostBar;
        if (bar.m_level > 0) {
            int level = --bar.m_level;
            bar.m_size = g_boostBarSizes[level];
            bar.m_rate = g_boostRate[level];
            bar.m_multiplier = g_boostEarningMult[level];
            bar.m_minFill = bar.m_rate * g_minBoostTime;
            if (bar.m_fill > bar.m_size)
                bar.m_fill = bar.m_size;
            bar.m_full = false;
        }
    }
    HandleCrashReset(&car->m_racer->progress);
}

// FUNCTION: 0x00029140 ?OnWorldPrepared@CB3OnlineRoadRageRaceLogic@@UAEXXZ
// Slot 27: the time limit follows from the track and the number of laps. It goes to every runner. The pursuers have none, and on a
// circuit no last lap either (numLaps -1; a point-to-point track ends for them too); their boost bar may be kept full. Then the
// base reset. The track ids are numbers here. Each pair is one track in its two
// versions (EU_C1_V1 and EU_C1_V2); the names stand at the end of the group, in the same order.
void CB3OnlineRoadRageRaceLogic::OnWorldPrepared()
{
    float timeLimit;
    switch (*(CgsID *)&g_raceState.trackIdLo) {
    case 0x67E5FE5A1F445000i64:
    case 0x67E5FE5A1F1D4000i64:
        timeLimit = 180.0f;     // EU_C1
        break;
    case 0x67E5FE8044BD4000i64:
    case 0x67E5FE8044E45000i64:
        timeLimit = 300.0f;     // EU_C2
        break;
    case 0x505305F59F1D4000i64:
    case 0x505305F59F445000i64:
    case 0x5053061BC4BD4000i64:
    case 0x5053061BC4E45000i64:
    case 0x50530641EA5D4000i64:
    case 0x50530641EA845000i64:
    case 0x67E5FEA66A5D4000i64:
    case 0x67E5FEA66A845000i64:
    case 0x67E5FECC8FFD4000i64:
    case 0x67E5FECC90245000i64:
    case 0xC4BD587D9F1D4000i64:
    case 0xC4BD587D9F445000i64:
    case 0xC4BD58A3C4BD4000i64:
    case 0xC4BD58A3C4E45000i64:
    case 0xC4BD58C9EA5D4000i64:
    case 0xC4BD58C9EA845000i64:
        timeLimit = 240.0f;     // AS_C1, AS_C2, AS_C3, EU_C3, EU_C4, US_C1, US_C2, US_C3
        break;
    case 0x67E63A1B0EBD4000i64:
    case 0x67E63A1B0EE45000i64:
    case 0x5053419069445000i64:
    case 0x50534190691D4000i64:
    case 0xC4BD941869445000i64:
    case 0xC4BD9418691D4000i64:
    case 0x67E639F4E91D4000i64:
    case 0x67E639F4E9445000i64:
    case 0x67E64BFCB1E45000i64:
    case 0x67E64BFCB1BD4000i64:
    case 0x67E64BD68C445000i64:
    case 0x67E64BD68C1D4000i64:
        timeLimit = 420.0f;     // EU_M2, AS_M1, US_M1, EU_M1, EU_P2, EU_P1
        break;
    case 0xC4BDA5FA0C1D4000i64:
    case 0xC4BDA5FA0C445000i64:
    case 0xC4BDA62031BD4000i64:
    case 0xC4BDA62031E45000i64:
        timeLimit = 360.0f;     // US_P1, US_P2
        break;
    }
    timeLimit *= (float)g_game.current->GetNumLaps();    // g_session 0x4D5370; must stay this name, which BarTopUp uses
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        CRacer *racer;
        CPlayerKey *key;
        if (!player) {
            racer = &g_raceState.racerPool[0];
            key = &g_localPlayerKey;
        } else {
            racer = (CRacer *)player->m_race;
            key = (CPlayerKey *)player->LobbyName();
        }
        if (key->m_onRedTeam) {
            racer->progress.isPursuer = true;
            racer->progress.numLaps = g_raceState.pointToPoint ? 1 : -1;
            BarSetFull(racer->progress.boostBar, g_redTeamInfiniteBoost);
        } else {
            racer->progress.isPursuer = false;
            racer->progress.timeLimit = timeLimit;
        }
    }
    CB3StageLogic::OnWorldPrepared();
}

// FUNCTION: 0x000296c0
// Slot 23: a pursuer has taken down a runner: the pursuer gets 2000 points, and if the runner is the player at this console, their car
// is wrecked at once. Any other takedown gets only what every online mode gives (the call at the end).
void CB3OnlineRoadRageRaceLogic::OnTakedown(CRacer *victim, CRacer *attacker)
{
    if (victim == &g_raceState.racerPool[0]) {
        if (!victim->progress.isPursuer && attacker->progress.isPursuer) {
            victim->progress.carHealth -= 1.0f;
            if (victim->progress.carHealth < 0.0f)
                victim->progress.carHealth = 0.0f;
            DamageRaceCar(victim, attacker, DAMAGE_TAKEN_DOWN);
            OnPlayerCarDeath(&g_raceState.racerPool[0]);
        }
    }
    if (!victim->progress.isPursuer && attacker->progress.isPursuer) {
        if (g_game.current->mode->GetScoreModeFlags()) {
            AddPoints(attacker->progress.points, 2000);
            AddPoints(attacker->progress.takedownPoints, 2000);
        }
    }
    CB3OnlineStageLogic::OnTakedown(victim, attacker);
}

// FUNCTION: 0x00029780
// Slot 31: a player of the racing team who has crossed the line gets 3000 driving points.
void CB3OnlineRoadRageRaceLogic::OnRaceCarFinished(CRacer *racer, int reason)
{
    if (racer->progress.kind == RACERKIND_PLAYER && reason == FINISH_FINISHED && !racer->progress.isPursuer) {
        if (g_game.current->mode->GetScoreModeFlags()) {
            AddPoints(racer->progress.points, 3000);
            AddPoints(racer->progress.drivingPoints, 3000);
        }
    }
}

// FUNCTION: 0x000297e0
int CB3OnlineRoadRageRaceLogic::GetHUDType()
{
    return HUDTYPE_ONLINE_ROAD_RAGE;
}

// FUNCTION: 0x000297f0
int CB3OnlineRoadRageRaceLogic::GetRacePositionType()
{
    return 5;           // TAGSTYLE_PURSUER (vehicle/raceposition.h)
}

// FUNCTION: 0x00029800
// The linker uses this body for every `return true` override (slots 35, 38-40, 42, 44-46 and 48 of the modes).
bool ModeReturnTrue()
{
    return true;
}

// FUNCTION: 0x00029810
// Only the cars of the racing team take damage.
void CB3OnlineRoadRageRaceLogic::DamageRaceCar(CRacer *racer, CRacer *attacker, int reason)
{
    if (!racer->progress.isPursuer)
        CB3StageLogic::DamageRaceCar(racer, attacker, reason);
}

// FUNCTION: 0x00029830
// Slot 60: the places on the starting grid: the pursuers (red team) get 2, 1, 0 in turn, the runners 5, 4, 3; if a team has more
// than three players it goes on with the other three.
int CB3OnlineRoadRageRaceLogic::AssignStartPositionIndex(int racerIndex)
{
    int order[6] = { 5, 4, 3, 0, 1, 2 };
    CRacer *racer = g_raceState.racers[racerIndex];
    const CPlayerKey *key;
    if (racer->progress.kind != RACERKIND_NETWORK)
        key = &g_localPlayerKey;
    else
        key = (const CPlayerKey *)((CNetPlayer *)racer->progress.netPlayer)->LobbyName();
    if (key->m_onRedTeam)
        return order[5 - m_numPursuersPlaced++];
    return order[m_numRunnersPlaced++];
}
