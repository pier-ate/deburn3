// The online team mode with a time limit (CB3OnlineRoadRageRaceLogic): one team, the runners, races against the clock, the other,
// the pursuers (the red team: m_onRedTeam in a player's key), tries to wreck its cars. In this mode `progress.finished` is true
// for the pursuers from the start.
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
#include "gamemodes/modec.h"
#include "game/raceobj.h"
#include "core/rdataconst.h"
#include <string.h>
#include <stdlib.h>
#include "game/racers.h"
#include "vehicle/netsnapshot.h"
#include "cg1/statemachine.h"
#include "app/feloader.h"
#include "game/locks.h"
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
#include "gamemodes/memorytable.h"
#include "frontend/frontendrequest.h"           // g_frontEndRequest
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner)
#include "game/snapshotin.h"                    // g_snapshotIn (0x004D5144)
#include "gamemodes/gamemode.h"

static __forceinline float PadClamped18(CPad &pad)
{
    float v = pad.Value(18);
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

// The session object's slot 6 (+0x18): the number the start timers are scaled by.
struct CSessionSlot6View
{
    virtual void S00(); virtual void S01(); virtual void S02(); virtual void S03();
    virtual void S04(); virtual void S05();
    virtual int  GetLapCount();
};

// ONLY-MATCHING: `total` by reference, for the additions in OnTakedown and OnRaceCarFinished.
static __forceinline void AddPoints(int &total, int points) { total += points; }

#include "fx/fxtypes.h"                 // BreakerKind / g_breakerState
#include "game/savegame.h"              // g_profile, ApplyProfile

// The session's task object (g_session + 0x1B8), seen only through slot 16 (+0x40).
struct CSessionTaskView
{
    virtual void S00(); virtual void S01(); virtual void S02(); virtual void S03();
    virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(); virtual void S09(); virtual void S10(); virtual void S11();
    virtual void S12(); virtual void S13(); virtual void S14(); virtual void S15();
    virtual int  GetScoreModeFlags();
};

static inline CSessionTaskView *SessionTask()
{
    return (CSessionTaskView *)((CStageBase *)g_session)->mode;
}

// FUNCTION: 0x00028950
bool CB3OnlineRoadRageRaceLogic::Prepare()
{
    m_state = 1;
    g_frameTimerMode = 2;
    for (int i = 0; i < 6; i++)
        m_carHealth[i] = kHundred;
    m_numPursuersPlaced = 0;
    m_numRunnersPlaced = 0;
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(0xF, 0);
    m_numCrashes[0] = 0;
    m_numCrashes[1] = 0;
    m_statusArrived = false;
    m_quitRequested = false;
    m_worldPrepared = true;
    m_statusPlayer = -1;
    return true;
}

// FUNCTION: 0x000289d0 ?Update@CB3OnlineRoadRageRaceLogic@@UAEXXZ
// The mode's state machine (per frame; state at +0x60): 0 start, 1 load the track, 2 start the clock synchronisation, 3/4 agree
// on the start time, 5 wait for it, 6 the race, 7 send my result, 8 over. In the race: as
// soon as a player reaches the goal the runners have won, and once every runner is out the pursuers have (Retire).
void CB3OnlineRoadRageRaceLogic::Update()
{
    g_netSession.UpdateHostKeepAlive(0);
    switch (m_state) {
    case 0:
        m_state = 1;
        return;
    case 1:
        g_musicPlayer.SetModeOol(4);
        if (UpdateLaunch(false, true))
            m_state = 2;
        return;
    case 2:
        m_waitStartTime = g_audioTime;
        g_netSession.UpdateHostKeepAlive(1);
        BeginCountdownSync();
        HudInitModeWidgets(&g_hudManager);
        m_state = g_netSession.IsGameOwner() ? 3 : 4;
        return;
    case 3:
        if (UpdateWaitInitCountdownHost(this))
            m_state = 5;
        return;
    case 4:
        if (UpdateWaitInitCountdownClient(this))
            m_state = 5;
        return;
    case 5:
        UpdateWaitCountdown();
        return;
    case 6: {
        g_musicPlayer.SetModeOol(5);
        UpdateCarDamage();
        if (UpdateRacing()) {
            CStateMachine &flow = g_playerFlows[0];
            flow.Notify(0x12, 0);
            g_raceState.racerPool[0].progress.watching = true;
            ReturnToFrontEndIfNeeded();
            m_state = 7;
        }
        bool anyFlagged = false;
        for (int i = 0; i < g_raceState.numRacers; i++) {
            if (g_raceState.racers[i]->progress.playerFinished)
                anyFlagged = true;
        }
        if (anyFlagged) {
            if (g_raceState.racerPool[0].progress.finished) {
                if (g_localFinishState == 0)
                    g_raceState.racerPool[0].Retire(FINISH_LOST);
            } else if (g_localFinishState == 0) {
                if (SessionTask()->GetScoreModeFlags()) {
                    g_raceState.racerPool[0].progress.points += 1500;
                    g_raceState.racerPool[0].progress.drivingPoints += 1500;
                }
                g_raceState.racerPool[0].Retire(FINISH_WON);
            }
        }
        bool allSettled = true;
        for (int i = 0; i < g_raceState.numRacers; i++) {
            CRacer *racer = g_raceState.racers[i];
            if (racer->progress.finished)
                continue;
            int kind = racer->progress.kind;
            bool notDisabled = true;
            if (kind == 2 && racer->progress.time > kTen)
                notDisabled = !racer->progress.ai->disabled;
            bool isOut = racer->progress.finalScore.finishReason == FINISH_OUT;
            if (notDisabled && !racer->progress.retired) {
                if (!(kind == 2 && racer->progress.ai->disabled) && !isOut)
                    allSettled = false;
            }
        }
        if (allSettled) {
            if (g_raceState.racerPool[0].progress.finished) {
                if (g_localFinishState == 0) {
                    bool noneLost = true;
                    for (int i = 0; i < g_raceState.numRacers; i++) {
                        CRacer *racer = g_raceState.racers[i];
                        if (!racer->progress.finalScore.finished &&
                            racer->progress.finalScore.finishReason == FINISH_LOST)
                            noneLost = false;
                    }
                    if (!noneLost) {
                        if (SessionTask()->GetScoreModeFlags()) {
                            g_raceState.racerPool[0].progress.points += 1000;
                            g_raceState.racerPool[0].progress.attackPoints += 1000;
                        }
                    }
                    g_raceState.racerPool[0].Retire(FINISH_WON);
                }
            } else if (g_localFinishState == 0) {
                g_raceState.racerPool[0].Retire(FINISH_LOST);
            }
        }
        if (!g_raceState.racerPool[0].progress.finished) {
            float raceTime = g_raceState.racerPool[0].progress.time;
            if (raceTime > 2.0f)
                g_raceState.racerPool[0].progress.m284 = g_raceState.racerPool[0].progress.timeLimit - raceTime;
        }
        QuitIfRequested();
        return;
    }
    case 7:
        g_onlinePlayers[g_onlineActivePlayer].m_acceptHeld = 0;
        if (UpdateSendResults()) {
            g_keptFinishedScore = g_localFinishedScore;
            m_state = 8;
        }
        return;
    }
}

// FUNCTION: 0x00028d70
// Slot 3 (shared by four modes): while the player drives (state 6), the pad's camera buttons: message 8 to the player flow looks
// back, 7 goes to the next view (race/incamerastate.cpp).
void CModeCRun::UpdateCameras()
{
    if (!g_feFade.m_inGameMenu && m_state == 6) {
        CPad &pad = g_game.input.pads[g_game.input.padOfPlayer[0]];
        if (PadClamped18(pad) != 0.0f) {
            CStateMachine &flow = g_playerFlows[0];
            flow.Notify(8, 0);
            return;
        }
        if (pad.ButtonYPress() != 0.0f) {
            CStateMachine &flow = g_playerFlows[0];
            flow.Notify(7, 0);
        }
    }
}

// FUNCTION: 0x00028e30
void CModeCStated::OnQuit()
{
    LeaveMode();
    m_state = 6;
}

// FUNCTION: 0x00028e50
// Slot 25: `attacker` has hit `victim` in the way `kind`; the victim takes the damage for it, and hard hits also knock a part off.
bool CB3OnlineRoadRageRaceLogic::OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, int strength)
{
    bool ok = CModeCOnline::OnRaceCarCollision(kind, attacker, victim, strength);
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

#pragma inline_depth(0)
// FUNCTION: 0x00028f10
// Slot 29: a racer's car is wrecked. The racer retires and, unless a more important one is up, gets message 0x86.
// ONLY-MATCHING: Max (0x11510) must be called here, not inlined, hence the pragma and the steps of CScoreCombo::Post written out.
void CB3OnlineRoadRageRaceLogic::OnPlayerCarDeath(CRacer *racer)
{
    if (!racer->progress.retired) {
        racer->progress.retired = true;
        if (!g_game.IsCrashMode()) {
            if (racer->progress.combo.m_award > 0x86) {
                if (g_game.current->mode->GetScoreModeFlags())
                    racer->progress.combo.m_awardValue = Max(0, racer->progress.combo.m_awardValue);
            } else {
                racer->progress.combo.m_forced = true;
                g_game.current->mode->GetScoreModeFlags();
                racer->progress.combo.m_award = 0x86;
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
// Slot 19: a car has crashed. It takes the damage of a crash; a player whose car is then wrecked is out (slot 29).
void CB3OnlineRoadRageRaceLogic::OnPreCrashReset(CCarEntity *car)
{
    CRacer *racer = car->m_racer;
    if (racer->progress.takenDown && racer->progress.takenDownBy)
        DamageRaceCar(racer, racer->progress.takenDownBy, BOOSTDRAIN_7);
    else
        DamageRaceCar(racer, 0, BOOSTDRAIN_8);
    racer = car->m_racer;
    if (racer->progress.kind == 0 && !racer->progress.finished && racer->progress.carHealth == 0.0f)
        ModeIface(this).OnPlayerCarDeath(racer);
    void *recorder = car->m_racer->progress.crashRecorder;
    if (recorder)
        UpdateComboCollidingPairs(recorder);
}

// FUNCTION: 0x00029080 ?OnPostCrashReset@CB3OnlineRoadRageRaceLogic@@UAEXPAUCCarEntity@@@Z
// Slot 20: the car's racer drops one boost level (unless it has finished).
void CB3OnlineRoadRageRaceLogic::OnPostCrashReset(CCarEntity *car)
{
    if (car->m_racer->progress.kind == 0) {
        int idx = car->m_racer->progress.playerIndex;
        m_timerB[idx] = 4.0f;
        m_timerC[idx] = 4.0f;
    }
    if (!car->m_racer->progress.finished) {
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
// Slot 27: the time limit follows from the track (by its id) and the number of laps. It goes to every racer of the racing team;
// the others have no end of their own, and their boost bar may be kept full. Then the base reset.
void CB3OnlineRoadRageRaceLogic::OnWorldPrepared()
{
    float startTime;
    switch (*(CgsID *)&g_raceState.trackIdLo) {
    case 0x67E5FE5A1F445000i64:
    case 0x67E5FE5A1F1D4000i64:
        startTime = 180.0f;
        break;
    case 0x67E5FE8044BD4000i64:
    case 0x67E5FE8044E45000i64:
        startTime = 300.0f;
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
        startTime = 240.0f;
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
        startTime = 420.0f;
        break;
    case 0xC4BDA5FA0C1D4000i64:
    case 0xC4BDA5FA0C445000i64:
    case 0xC4BDA62031BD4000i64:
    case 0xC4BDA62031E45000i64:
        startTime = 360.0f;
        break;
    }
    startTime *= (float)((CSessionSlot6View *)g_game.current)->GetLapCount();    // g_session 0x4D5370; must stay this name, which BarTopUp uses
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
            racer->progress.finished = true;
            racer->progress.numLaps = g_raceState.pointToPoint ? 1 : -1;
            BarSetFull(racer->progress.boostBar, g_redTeamInfiniteBoost);
        } else {
            racer->progress.finished = false;
            racer->progress.timeLimit = startTime;
        }
    }
    CB3StageLogic::OnWorldPrepared();
}

// FUNCTION: 0x000296c0
// Slot 23: when the player at this console is taken down by a car of the other team, the
// player's car is wrecked at once; the attacker gets 2000 points for a takedown of the racing team.
void CB3OnlineRoadRageRaceLogic::OnTakedown(CRacer *victim, CRacer *attacker)
{
    if (victim == &g_raceState.racerPool[0]) {
        if (!victim->progress.finished && attacker->progress.finished) {
            victim->progress.carHealth -= 1.0f;
            if (victim->progress.carHealth < 0.0f)
                victim->progress.carHealth = 0.0f;
            DamageRaceCar(victim, attacker, BOOSTDRAIN_7);
            ModeIface(this).OnPlayerCarDeath(&g_raceState.racerPool[0]);
        }
    }
    if (!victim->progress.finished && attacker->progress.finished) {
        if (g_game.current->mode->GetScoreModeFlags()) {
            AddPoints(attacker->progress.points, 2000);
            AddPoints(attacker->progress.takedownPoints, 2000);
        }
    }
    CModeCOnline::OnTakedown(victim, attacker);
}

// FUNCTION: 0x00029780
// Slot 31: a player of the racing team who has crossed the line gets 3000 driving points.
void CB3OnlineRoadRageRaceLogic::OnRaceCarFinished(CRacer *racer, int reason)
{
    if (racer->progress.kind == 0 && reason == FINISH_FINISHED && !racer->progress.finished) {
        if (g_game.current->mode->GetScoreModeFlags()) {
            AddPoints(racer->progress.points, 3000);
            AddPoints(racer->progress.drivingPoints, 3000);
        }
    }
}

// FUNCTION: 0x000297e0
int CB3OnlineRoadRageRaceLogic::GetHUDType()
{
    return 9;
}

// FUNCTION: 0x000297f0
int CB3OnlineRoadRageRaceLogic::GetRacePositionType()
{
    return 5;
}

// FUNCTION: 0x00029800
// The linker uses this body for every `return true` override (slots 1, 35, 38-40, 42, 44-46, 48 of sixteen modes).
bool ModeReturnTrue()
{
    return true;
}

// FUNCTION: 0x00029810
// Only the cars of the racing team take damage.
void CB3OnlineRoadRageRaceLogic::DamageRaceCar(CRacer *racer, CRacer *attacker, int reason)
{
    if (!racer->progress.finished)
        CB3StageLogic::DamageRaceCar(racer, attacker, reason);
}

// FUNCTION: 0x00029830
// Slot 60: hands out the next entry of a fixed order, counting up in
// m_numPursuersPlaced for a human racer whose record has m_onRedTeam set (reading the table from its end), else in m_numRunnersPlaced.
int CB3OnlineRoadRageRaceLogic::AssignStartPositionIndex(int racerIndex)
{
    int order[6] = { 5, 4, 3, 0, 1, 2 };
    CRacer *racer = g_raceState.racers[racerIndex];
    const CPlayerKey *key;
    if (racer->progress.kind != 2)
        key = &g_localPlayerKey;
    else
        key = (const CPlayerKey *)((CNetPlayer *)racer->progress.ai)->LobbyName();
    if (key->m_onRedTeam)
        return order[5 - m_numPursuersPlaced++];
    return order[m_numRunnersPlaced++];
}
