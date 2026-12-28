// What the online game modes share (CModeCOnline): waiting for the other players, the vote and start times, the race snapshot
// that the host sends round, and handing out points and new lobby slots after a race.
#define OWN_g_snapshot            // this file defines g_snapshot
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

const float krScoreTime         = 3.0f;
const float krFinishedScoreTime = 7.0f;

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
#include "track/series.h"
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

// The file's own constants, in the game's order.
const float krShortVoteTime  = 5.0f;
const float krVoteTimeout    = 10.0f;
const float krVoteTime       = 10.0f;
const float krLoadTimeout    = 60.0f;
const float krSyncTimeout    = 35.0f;
const float krResendTime     = 1.0f;
const float krPlayerLostTime = 60.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants50(float r) { return r * krSyncTimeout; }

// ONLY-MATCHING: taking the addresses of these globals makes the compiler read them again after each store. The linker drops
// this table.
__declspec(selectany) void *volatile g_linkEscapeModeC[] = { &g_frameTimerMode, &g_raceClockHeld, &g_racePaused, &g_crashSceneActive, &g_memoryManager.mode };

#include "frontend/frontendrequest.h"           // g_frontEndRequest
extern class CB3MenuFlowFSM g_menuFlow;  // 0x00567170
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner)
void __stdcall OnRaceFinished(const void *request);         // 0x00061FC0 (frontend/loadscreen.cpp)
static const CgsID kFrontEndReturnState2 = 0x94413FA737AAA797ui64;
static const CgsID kFrontEndReturnState4 = 0x94413E497BA7576Bui64;
static const CgsID kFrontEndReturnState3 = 0x943D84EEB02101E9ui64;
#include "game/snapshotin.h"                    // g_snapshotIn (0x004D5144)
#include "gamemodes/gamemode.h"

// CBoostBar::Add (0x17A530) as it is inlined in ResetForRace 0x29140. ONLY-MATCHING: the copies made with BarCopy, and the two
// sums written in steps.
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

// Sets the bar's "keep full" flag; a bar that is now kept full is topped up by its whole size. The test must read the stored
// flag back.
static __forceinline void BarSetFull(CBoostBar &bar, bool full)
{
    bar.m_full = full;
    if (bar.m_full)
        BarTopUp(bar, bar.m_size);
}

// --- UpdateSendResults (0x2A720): the online results step (views of objects whose types are not recovered) ---
#include "fx/fxtypes.h"                 // BreakerKind / g_breakerState
#include "game/savegame.h"              // g_profile, ApplyProfile

// FUNCTION: 0x00029b20
int CNetSession::GetHostId()
{
    if (m_isHost)
        return m_hostPlayerId;
    return m_lobby.GetHostPlayerId();
}

// FUNCTION: 0x00029b40
// Clears the state of an online mode: no times, no lobby slots, the players in their own order without points. Every concrete
// mode's Construct and LeaveLobby call it.
void CModeCOnline::Construct()
{
    m_waitStartTime = -1.0f;
    m_raceStartTime = -1.0f;
    m_finished = false;
    m_loadingTrack = false;
    m_helloSent = false;
    m_replayPlayers[0] = -1;
    for (int i = 0; i < 8; i++) {
        m_replayPlayers[i + 1] = -1;
        g_playerOrder[i] = (unsigned char)i;
        g_playerScore[i] = 0;
    }
    m_replayReceived = false;
    m_firstContinuePressed = false;
    m_secondContinuePressed = false;
    m_worldPrepared = false;
}

extern float g_takedownBoost;           // 0x003F73FC (720.0)
static const CgsID kFrontEndState030 = 0x94413EDB6B01A028ui64;
#define g_netClockBase IN_OBJECT(g_netSession, 0x30de0, int *)  // 0x005A3760 (the lobby clock base)

// FUNCTION: 0x00029bf0
// Leaving an online mode: restart the race clock, return the menu flow to its idle state, tell
// the player flow whether the mode was restartable, flag every connected player and re-base the
// network clock.
// Every concrete mode's OnQuit calls it.
void CModeCOnline::OnQuit()
{
    g_raceClockHeld = false;
    if (!g_racePaused && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    ChangeState(&g_frontEndFlow, kFrontEndState030, 0);
    CStateMachine &playerFlow = g_playerFlows[0];
    if (CanRestart())
        playerFlow.Notify(0x10, 0);
    else
        playerFlow.Notify(0x11, 0);
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (player)
            player->m_sendInterval = 5;
    }
    unsigned short netClock = (unsigned short)g_netClock;
    if (netClock == 0xFFFF)
        netClock = 0;
    g_netClockBase = netClock;
    g_netSession.ResetNumFramesDropped();
    g_ambientMuted = false;
}

// FUNCTION: 0x00029d10
void CB3StageLogic::OnPreCrashReset(CCarEntity *car)
{
    void *recorder = car->m_racer->progress.crashRecorder;
    if (recorder)
        UpdateComboCollidingPairs(recorder);
}

// FUNCTION: 0x00029d30 ?OnPostCrashReset@CModeCOnline@@UAEXPAUCCarEntity@@@Z
// A player's car loses one level of its boost bar. A racer driven by a player also gets two timers of 4 seconds.
void CModeCOnline::OnPostCrashReset(CCarEntity *car)
{
    if (car->m_racer->progress.kind == 0) {
        int idx = car->m_racer->progress.playerIndex;
        m_timerB[idx] = 4.0f;
        m_timerC[idx] = 4.0f;
    }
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
    HandleCrashReset(&car->m_racer->progress);
}

// FUNCTION: 0x00029df0 ?OnTakedown@CModeCOnline@@UAEXPAUCRacer@@0@Z
// Slot 23 of the online modes: the race-event bookkeeping, then the boost bar steps up a level
// (at the top level it is filled and an award is posted instead) and earns boost for the event.
// CBoostBar::Add (0x17A530) is inlined for the 720-unit earning, so it is written out.
void CModeCOnline::OnTakedown(CRacer *victim, CRacer *attacker)
{
    RecordGoals((const CRaceEvent *)victim, attacker);
    if (attacker->progress.boostBar.m_level < 3) {
        // Must stay: written through `bar`, the level read back through the racer.
        CBoostBar *bar = &attacker->progress.boostBar;
        int lvl = ++bar->m_level;
        bar->m_size = g_boostBarSizes[lvl];
        bar->m_rate = g_boostRate[attacker->progress.boostBar.m_level];
        bar->m_multiplier = g_boostEarningMult[attacker->progress.boostBar.m_level];
        // ONLY-MATCHING: the volatile read, as in CBoostBar::Reset 0x17A3C0
        attacker->progress.boostBar.m_minFill = *(MATCH_VOLATILE float *)&g_minBoostTime * attacker->progress.boostBar.m_rate;
    } else if (!attacker->progress.boostBar.m_full) {
        attacker->progress.combo.PostAwardC3();
        CBoostBar *bar = &attacker->progress.boostBar;
        bar->m_full = true;
        bar->Add(bar->m_size);
    }
    float earn = g_takedownBoost;
    if (!g_game.IsCrashMode()) {
        earn = (attacker->progress.boostBar.m_bonus + attacker->progress.boostBar.m_multiplier) * earn;
        CB3StageLogic *mode;
        if (g_game.current && (mode = g_game.current->mode) != 0)
            earn = mode->GetBoostEarnScale() * earn;
        attacker->progress.boostBar.m_earned += earn;
        attacker->progress.boostBar.m_fill += earn;
        if (attacker->progress.boostBar.m_fill > attacker->progress.boostBar.m_size)
            attacker->progress.boostBar.m_fill = attacker->progress.boostBar.m_size;
    }
}

// FUNCTION: 0x00029f30 ?OnRaceCarCollision@CModeCOnline@@UAE_NHPAUCCarEntity@@0H@Z
// Online mode's reaction to a car-vs-car event (virtual slot 25): the event kind picks one score
// callee (1 = mutual "met" marks, 2 = racer check, 3/4 and 5/6 = trade/slam variants); false for an
// unknown kind. GAME BUG (0x29F30, kept for matching): kind 1 returns `result` without setting it.
bool CModeCOnline::OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, int strength)
{
    bool result;
    switch (kind) {
    case 1:
        ScoreMarkTouching(&attacker->m_racer->progress, victim->m_racer);
        ScoreMarkTouching(&victim->m_racer->progress, attacker->m_racer);
        break;
    case 2:
        return ConfirmGrinding(attacker->m_racer, victim->m_racer);
    case 3:
        return ConfirmTradePaint(attacker, victim, strength, 0);
    case 4:
        return ConfirmTradePaint(attacker, victim, strength, 1);
    case 5:
        return ConfirmSlam(attacker, false, victim, strength);
    case 6:
        return ConfirmSlam(attacker, true, victim, strength);
    default:
        return false;
    }
    return result;
}

// FUNCTION: 0x0002a040
void CModeCOnline::UpdateLoading()
{
    g_netSession.UpdateHostKeepAlive(1);
}

// FUNCTION: 0x0002a050
void CModeCStated::LeaveLobby()
{
    ResetState();
}

// FUNCTION: 0x0002a060
// Drives the online flow's "leave" handshake: m_loadingTrack requests it, and once the game's `loading` flag is
// up the flow returns to the front end (when `finish`).
bool CModeCOnline::UpdateLaunch(bool request, bool finish)
{
    g_netSession.UpdateHostKeepAlive(0);
    m_waitForAccept = request;
    if (m_loadingTrack) {
        if (g_game.loading) {
            if (finish) {
                g_raceClockHeld = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
                g_frontEndFlow.SetState(kFrontEndReturnState4, 0);
                if (!CanRestart())
                    g_ambientMuted = true;
            }
            m_loadingTrack = false;
            return true;
        }
    } else if (!request || g_game.input.pads[g_game.input.padOfPlayer[0]].menu.rep[4].pressed != 0
               || (!g_introRunning1 && !g_introRunning2)) {
        g_game.state = 4;
        g_crashSceneActive = g_game.loading = false;
        m_loadingTrack = true;
    }
    return false;
}

// FUNCTION: 0x0002a140
bool CModeCOnline::UpdateStartWait()
{
    m_waitStartTime = g_timeNow;
    g_netSession.UpdateHostKeepAlive(1);
    return true;
}

// FUNCTION: 0x0002a160
void CModeCOnline::BeginCountdownSync()
{
    m_helloSent = false;
    g_netSession.UpdateHostKeepAlive(1);
}

// FUNCTION: 0x0002a180 ?UpdateWaitInitCountdownHost@@YG_NPAVCModeCOnline@@@Z
// Once per frame before the start, on the game owner's machine: the host answers the clients' clock requests and a
// client syncs to the host, the player list is checked, and once everyone said hello (or the wait
// timed out) every player gets a start message with the common timeout. Returns whether to go on.
bool __stdcall UpdateWaitInitCountdownHost(CModeCOnline *mode)
{
    if ((LobbyIface().IsConnected() || g_modeOnlineStage) && IsSessionHost(&LobbyIface())) {
        unsigned short clock = g_netClock;
        if (clock == 0xFFFF) {
            clock = 0;
        }
        g_netMsgPairs.Reply(true, g_sessionClock, clock);
    } else {
        int clock = g_netClock;
        if ((unsigned short) clock == 0xFFFF) {
            clock = 0;
        }
        g_netClockSync.Update(&g_sessionClock, clock);
    }
    g_netSession.UpdateHostKeepAlive(1);
    int numPlayers = g_netSession.m_numPlayers;
    CONV_EXPOSE(numPlayers);            // ONLY-MATCHING
    int self = g_netSession.m_localPlayerId;
    if (g_netStartReceived) {
        int leader = g_netStartOwner;
        mode->m_raceStartTime = g_netStartTime;
        for (int i = 0; i < NET_MAX_PLAYERS; ++i) {
            if (g_netSession.m_rankOrder[i] == leader) {
                goto waiting;
            }
            if (g_netSession.m_rankOrder[i] == self) {
                return true;
            }
        }
        return true;
    } else {
        mode->m_raceStartTime = -1.0f;
    }
waiting :
    float timeout;
    if (mode->m_waitForAccept) {
        timeout = 45.0f;
    } else if (mode->IsTurnBased()) {
        timeout = krLoadTimeout;
    } else {
        timeout = krVoteTimeout;
    }
    int present = 0;
    for (int i = 0; i < g_netSession.m_numPlayers; ++i) {
        const CNetPlayer *peer = g_netSession.m_players[i];
        if (peer) {
            present++;
        }
    }
    if (g_netSession.m_numHello != present) {
        if (!(timeout < g_audioTime - mode->m_waitStartTime)) {
            return false;
        }
    }
    if (mode->IsRoadRage())
        mode->m_raceStartTime = g_sessionClock + krVoteTime;
    else
        mode->m_raceStartTime = g_sessionClock + krShortVoteTime;
    SPeerList start;                    // an empty id list: filled once here, copied member by member per player
    int *slot = start.ids;
    for (int k = 8; k != 0; k--)
        *slot++ = -1;
    for (int i = 0; i < numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (!player) {
            continue;
        }
        SPeerList *peers = &player->m_peers;
        start.id = self;
        start.time = mode->m_raceStartTime;
        peers->id = start.id;
        peers->time = start.time;
        // Must stay two loops of four.
        for (int k = 0; k < 4; k++)
            peers->ids[k] = start.ids[k];
        for (int k = 4; k < 8; k++)
            peers->ids[k] = start.ids[k];
        unsigned short clock = g_netClock;
        if (clock == 0xFFFF) {
            clock = 0;
        }
        CNetMsgHeader *msg = &player->m_startMsg;
        if (msg->flags & NETMSG_STALE) {
            msg->flags &= ~NETMSG_STALE;
        }
        msg->stamp = clock;
        msg->type = 0x0B;
        msg->flags |= NETMSG_PENDING;
        msg->reliable = 1;
    }
    float when = mode->m_raceStartTime;
    g_netStartOwner = self;
    g_netStartTime = when;
    g_netStartReceived = true;
    return true;
}

// FUNCTION: 0x0002a440 ?UpdateWaitInitCountdownClient@@YG_NPAVCModeCOnline@@@Z
// Once per frame before the start, on the machines that do not own the game. Until the mode has flagged itself
// (m_helloSent) the host side answers the clients' clock requests and a client syncs its clock to the host; then, when the clock
// is stable and nothing has been heard for a second, the host is pinged once. Returns whether
// the front end's flag is up and keeps m_raceStartTime in step with it.
bool __stdcall UpdateWaitInitCountdownClient(CModeCOnline *mode)
{
    if (!mode->m_helloSent) {
        if ((LobbyIface().IsConnected() || g_modeOnlineStage) && IsSessionHost(&LobbyIface())) {
            unsigned int clock = g_netClock;
            if ((unsigned short)clock == 0xFFFF) {
                clock = 0;
            }
            g_netMsgPairs.Reply(true, g_sessionClock, (unsigned short)clock);
        } else {
            unsigned short clock = g_netClock;
            if (clock == 0xFFFF) {
                clock = 0;
            }
            g_netClockSync.Update(&g_sessionClock, clock);
        }
    }
    g_netSession.UpdateHostKeepAlive(1);
    if (g_netSession.IsClockStable()) {
        if (const_cast<float &>(g_timeNow) - mode->m_waitStartTime > krResendTime) {
            if (!mode->m_helloSent) {
                if (!g_netSession.IsGameOwner()) {
                    PostMsg0A(&g_netSession.FindPlayer(g_netSession.GetHostId())->m_helloMsg);
                    mode->m_helloSent = true;
                }
            }
        }
    }
    if (g_netStartReceived) {
        mode->m_raceStartTime = g_netStartTime;
        return true;
    }
    mode->m_raceStartTime = -1.0f;
    return false;
}

// FUNCTION: 0x0002a580
bool CModeCOnline::UpdateWaitCountdown()
{
    g_netSession.UpdateHostKeepAlive(0);
    float t = g_netStartReceived ? g_netStartTime : -1.0f;
    if (t != m_raceStartTime)
        m_raceStartTime = t;
    if (m_raceStartTime <= g_sessionClock)
        FeExitScreenWhenIdle();
    return false;
}

// The online players' input record (g_onlinePlayers, stride 0x188): the pad it reads and the time it was last used. `stick`
// is really the pause button, with b31 and b15 for down now and down before.
struct SOnlinePad
{
    char  pad00[8];
    bool  connected;                    // +0x08
    char  pad09[0x15 - 0x09];
    bool  b15;                          // +0x15
    char  pad16[0x31 - 0x16];
    bool  b31;                          // +0x31
    char  pad32[0x74 - 0x32];
    float stick;                        // +0x74
};
struct SOnlineInputView
{
    char       pad00[4];
    SOnlinePad *pad;                    // +0x04
    char       pad08[0x184 - 8];
    float      lastActive;              // +0x184
};
#define g_pausePageStorage IN_OBJECT(g_screenMgr, 0x54, char (*)[])  // 0x005593E4 (a CB3PausePage screen; raw storage: it has virtuals)

// FUNCTION: 0x0002a5d0
// The race online, once per frame: every racer gets a start time and its score is updated, the pause page opens when
// the active player asks for it, and the result is whether every local racer has finished.
bool UpdateRacing()
{
    CONV_ALIGN_NEED();
    g_netSession.UpdateHostKeepAlive(0);
    SOnlineInputView *input = (SOnlineInputView *)&g_onlinePlayers[g_onlineActivePlayer];
    for (int racerIdx = 0; racerIdx < g_raceState.numRacers; racerIdx++) {
        CRacer *racer = g_raceState.racers[racerIdx];
        float *startTime = &racer->progress.startTime;
        if (0.0f > *startTime)
            *startTime = racer->progress.finished ? krFinishedScoreTime : krScoreTime;
        ScoreUpdate(&racer->progress);
    }
    SOnlinePad *pad = input->pad;
    float stickValue = 0.0f;
    if (pad->connected) {
        stickValue = pad->stick;
        if (!pad->b31 || pad->b15)
            stickValue = 0.0f;
    }
    if (Abs(stickValue) > 0.15f)
        input->lastActive = const_cast<float &>(g_timeNow);
    if (stickValue > 0.0f && !g_feFade.m_screen) {
        g_soundMgr.m_quiet = 1;
        g_raceState.racerPool[0].progress.controlsOn = 0;
        g_game.input.SetRumbleEnabled(true);
        g_game.input.rumbleOff = true;
        ((CB3PausePage *)g_pausePageStorage)->Activate(true, true);
    }
    bool allFinished = true;
    for (int localIdx = 0; localIdx < g_raceState.numLocal; localIdx++) {
        if (g_raceState.racerPool[localIdx].progress.state != RACESTATE_FINISHED)
            allFinished = false;
    }
    if (allFinished)
        return true;
    return false;
}
struct SProfileRecord;
void __stdcall AddCrashDamage(int delta, SProfileRecord *profile, int a, int b);   // 0x1B760 (include/frontend/loadscreen.h)
void __stdcall RefreshMenuLists(CFrontEndRequest *req);                        // 0x62470 (include/frontend/loadscreen.h)
struct SPeerMsg;
struct SPeerRec;
void PackPeer(SPeerMsg *m, const SPeerRec *r);          // 0x102B80 (src/net/networkplayer.cpp)
struct SPeerBuf { int d[14]; };                         // the 0x38-byte peer message
struct SLocalPeerRef { char pad[8]; int id; };
#define g_localPeerRef IN_OBJECT(g_world, 0x13d858, SLocalPeerRef **)  // 0x0074C258 (+8: the local player's id)

// The session's mode/link object behind g_session+0x1B8 (vtable slots 37, 57, 58, 59).
class CGmLinkView
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras(); virtual void Release();
    virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit(); virtual void HasStageFinished(); virtual void StartReplay();
    virtual void GetHUDType(); virtual void GetRacePositionType(); virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode();
    virtual void GetCheckpointMarkerFlags(); virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset();
    virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown(); virtual void OnBoostStart();
    virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared(); virtual void UpdateLoading(); virtual void OnPlayerCarDeath();
    virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished(); virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack();
    virtual void CarsBecomeFragileAfterBeingSlammed(); virtual void GetOfflineGameModeType();
    virtual int  Kind();                                // slot 37 (+0x94)
    virtual void IsTurnBased(); virtual void IsCooperative();
    virtual void IsCrashBattle(); virtual void IsCrashIntroPlaying(); virtual void UseCrashBattleScoring(); virtual void GetBoostEarnScale(); virtual void IsRoadRage();
    virtual void IsCrashType(); virtual void CanRestart(); virtual void DisplayDollarValuesAboveTraffic(); virtual void DoAfterTouchNotSlowMo(); virtual void SetGameModeStatusMessageDelivered();
    virtual void SetGameModeStatusMessageArrived(); virtual void LeaveLobby(); virtual void AllowRestartButton(); virtual void CanEndEarly(); virtual void SetFirstResultsPageContinuePressed();
    virtual void SetSecondResultsPageContinuePressed(); virtual void IsUsingTakedownCamera();
    virtual void Send(int id, const void *block, int *out);     // slot 57 (+0xE4)
    virtual int  Key();                                 // slot 58 (+0xE8)
    virtual void AddScore(int v);                       // slot 59 (+0xEC)
};
static __forceinline CGmLinkView *GmLink() { return (CGmLinkView *)((CStageBase *)g_session)->mode; }

// The lobby slot of a peer (0 if none).
static __forceinline SNetSlot *FindPeerSlot(int id)
{
    for (int i = 0; i < g_netSession.m_numSlots; i++) {
        if (id == g_netSession.m_slots[i].id)
            return &g_netSession.m_slots[i];
    }
    return 0;
}

static __forceinline SNetSlot *FindLocalSlot()
{
    int id = g_localPeerRef->id;        // must stay a loop of its own, not a call of FindPeerSlot
    for (int i = 0; i < g_netSession.m_numSlots; i++) {
        if (id == g_netSession.m_slots[i].id)
            return &g_netSession.m_slots[i];
    }
    return 0;
}

// BreakerKind and BreakerScale, inlined here.
static __forceinline int GmBreakerKind(unsigned char a, unsigned char b)
{
    if (a & 1)
        return 4;
    if (g_breakerState.m_cooperative) {
        if (b & 1)
            return 4;
        if ((a & 4) && (b & 4))
            return 6;
        if ((a & 2) && (b & 2))
            return 5;
        return 9;
    }
    if (a & 4)
        return 6;
    return (a & 2) == 2 ? 5 : 9;
}

static __forceinline int GmBreakerScale(int a, int mode, int b)
{
    int r = a + b;
    switch (mode) {
    case 4:
        r = (int)((float)r * 4.0f);
        break;
    case 2:
        r = (int)((float)r * 2.0f);
        break;
    case -2:
        r = (int)((float)r * 0.5f);
        break;
    }
    if (g_breakerState.m_override != -1)
        r = g_breakerState.m_override;
    return r;
}

// FUNCTION: 0x0002a720 ?UpdateSendResults@@YA_NXZ
// The online results.
// Stamps every player's peer message and ping clock, folds the local racer's Crash Breaker result into the lobby
// slot (kind -> scale -> score deltas sent through the link), then applies the pending profile. Always returns true.
bool UpdateSendResults()
{
    g_netSession.UpdateHostKeepAlive(false);
    CGmLinkView *link = GmLink();
    int n = g_netSession.m_numPlayers;
    SPeerBuf msg;
    PackPeer((SPeerMsg *)&msg, (const SPeerRec *)&g_localFinishedScore);
    int out;
    link->Send(g_netSession.m_localPlayerId, &g_localFinishedScore, &out);
    msg.d[11] = out;                    // +0x2C: the send result
    msg.d[12] = link->Key();            // +0x30
    for (int i = 0; i < n; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p) {
            *(SPeerBuf *)p->m_resultMsgData = msg;
            unsigned short t = (unsigned short)g_netClock;
            if (t == 0xffff)
                t = 0;
            unsigned char f = p->m_resultMsg.flags;
            if (f & NETMSG_STALE) {
                f &= ~NETMSG_STALE;
                p->m_resultMsg.flags = f;
            }
            f = p->m_resultMsg.flags;
            f |= NETMSG_PENDING;
            p->m_resultMsg.type = 0xc;
            p->m_resultMsg.stamp = t;
            p->m_resultMsg.reliable = 1;
            p->m_resultMsg.flags = f;
        }
    }
    CRacerEndBlock *eb = (CRacerEndBlock *)&g_localFinishedScore;
    if (eb->SwapStolenScores(true, &g_raceState.racerPool[0])) {
        // Must stay: the peer id read before the racer index, and the session read in place.
        int id = g_localPeerRef->id;
        int other = g_raceState.racerPool[0].progress.slot == 0;
        // ONLY-MATCHING: `other ? other : other`
        CRacerEndBlock *prog = &g_raceState.racers[other ? other : other]->progress.finalScore;
        SNetSlot *slot = FindPeerSlot(id);
        int score[2] = { g_localCrashScore, prog->crashTotal };     // the first racer's and the other one's
        slot->scoreChange += score[1] - score[0];
        int old = g_localCrashScore;
        ((CGmLinkView *)((CStageBase *)g_session)->mode)->AddScore(-prog->crashTotal);
        GmLink()->AddScore(old);
        PackPeer((SPeerMsg *)&slot->m_tag, (const SPeerRec *)prog);
    }
    if (GmLink()->Kind() == 5) {
        SNetSlot *slot = FindLocalSlot();
        if (slot) {
            int kind = GmBreakerKind(g_raceState.racerPool[0].progress.finalScore.crashPickups, slot->crashPickups);
            int m;
            switch (kind) {
            case 4:
                m = -2;
                slot->crashMultiplier = m;
                break;
            case 5:
                m = 2;
                slot->crashMultiplier = m;
                break;
            case 6:
                m = 4;
                slot->crashMultiplier = m;
                break;
            default:
                m = 1;
                slot->crashMultiplier = m;
                break;
            }
            g_raceState.racerPool[0].progress.finalScore.crashMultiplier = m;
            g_localCrashScore = GmBreakerScale(g_raceState.racerPool[0].progress.finalScore.crashDamage, m,
                                               g_raceState.racerPool[0].progress.finalScore.cashBonus);
            slot->crashTotal = GmBreakerScale(slot->cashBonus, slot->crashMultiplier, slot->crashDamage);
            GmLink()->AddScore(slot->crashTotal);
            GmLink()->AddScore(g_localCrashScore);
        }
    }
    if (GmLink()->Kind() == 4 || GmLink()->Kind() == 5) {
        SNetSlot *slot = FindLocalSlot();
        if (slot) {
            const int *track = (const int *)&((CStageBase *)g_session)->Setup()->track;
            int a = track[0];
            int b = track[1];
            int v = GmLink()->Kind() == 5 ? slot->crashTotal + g_localCrashScore : g_localCrashScore;
            if (g_frontEndRequest.m_dirty) {
                SProfileRecord *profile = g_profile;
                g_frontEndRequest.m_dirty = false;
                AddCrashDamage(v, profile, a, b);
                ApplyProfile(profile);
                RefreshMenuLists(&g_frontEndRequest);
            }
        }
    }
    return true;
}

// CNetSession::FindSlot (0x0FE590) as it is inlined in 0x2AB80, 0x2AC30 and 0x2B4C0. The copy must stay.
static __forceinline SNetSlot *FindSlotInline(int id)
{
    for (int j = 0; j < g_netSession.m_numSlots; j++) {
        if (id == g_netSession.m_slots[j].id)
            return &g_netSession.m_slots[j];
    }
    return 0;
}

// FUNCTION: 0x0002ab80
// True once every player seen in the last minute has a lobby slot; then the pending block is kept.
bool UpdateSyncResults()
{
    g_netSession.UpdateHostKeepAlive(0);
    bool ok = true;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p && !(const_cast<float &>(g_timeNow) - p->m_lastReceiveTime > krPlayerLostTime)) {
            int id = p->id;
            if (!FindSlotInline(id))
                ok = false;
        }
    }
    if (ok) {
        g_keptFinishedScore = g_localFinishedScore;
        return true;
    }
    return false;
}

// FUNCTION: 0x0002ac30
// Clears the lobby slots and picks as slot 0 the connected player with the best value (ties:
// lowest id), starting from the local player.
void CModeCOnline::PrepareToSyncReplay()
{
    g_netSession.UpdateHostKeepAlive(0);
    for (int i = 1; i < 9; i++)
        m_replayPlayers[i] = -1;
    m_replayReceived = false;
    m_replayPlayers[0] = g_netSession.m_localPlayerId;
    int best = g_localCrashScore;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p) {
            int id = p->id;
            SNetSlot *slot = FindSlotInline(id);
            if (slot->hasResult) {
                if (slot->crashTotal > best) {
                    m_replayPlayers[0] = id;
                    best = slot->crashTotal;
                } else if (slot->crashTotal == best && id < m_replayPlayers[0]) {
                    m_replayPlayers[0] = id;
                    best = slot->crashTotal;
                }
            }
        }
    }
    g_raceClockHeld = true;
    if (g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = false;
    }
}

// FUNCTION: 0x0002ad10 ?UpdateSyncReplay@@YA_NPAVCB3OnlineTurnBasedCrashLogic@@@Z
// Online host/client snapshot hand-off. A client waits for the host's snapshot and
// receives it; the host offers its snapshot to every player that has not got it yet. Returns
// true when the snapshot was received (client) or every live player has been served (host).
// m_replayPlayers holds the host's player id and then the eight ids already served. The order of the statements must
// stay, and the free slot must be stored through `mode`.
bool UpdateSyncReplay(CB3OnlineTurnBasedCrashLogic *mode)
{
    g_netSession.UpdateHostKeepAlive(0);
    int hostId = mode->m_replayPlayers[0];
    if (hostId != g_netSession.m_localPlayerId) {
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && p->id == hostId) {
                p = g_netSession.m_players[i];
                if (!p)
                    break;
                if (!mode->m_replayReceived) {
                    bool ok;
                    if (p->m_snapHeaderReceived == 0)
                        ok = false;
                    else
                        ok = p->m_snapshotOffset + 1000 >= (int)g_snapshotIn.header->size;
                    mode->m_replayReceived = ok;
                    return false;
                }
                ReceiveSnapshot();
                return true;
            }
        }
    }
    bool done = true;
    g_snapshot.FillHeader();
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (!p)
            continue;
        if (g_audioTime - p->m_lastReceiveTime > krPlayerLostTime)
            continue;
        int id = p->id;
        int *served = &mode->m_replayPlayers[1];
        bool found = false;
        int k = 0;
        int *s = served;
        for (; k < 8; k++, s++) {
            if (id == *s) {
                found = true;
                break;
            }
            if (*s == -1)
                break;
        }
        if (found)
            continue;
        done = false;
        if (p->SendSnapshotStep(&g_snapshot, g_snapshot.data)) {
            k = 0;
            s = served;
            for (; k < 8; k++, s++) {
                if (*s == -1) {
                    mode->m_replayPlayers[1 + k] = p->id;
                    break;
                }
            }
        }
    }
    if (done)
        return true;
    return false;
}

// FUNCTION: 0x0002aea0 ?ReceiveSnapshot@@YAXXZ
// A snapshot arrives: copy the header and the payload into the buffer and prepare it. `size` must stay declared before `base`;
// the nested helpers BarTopUp / BarSetFull above also decide the order of those two loads.
void ReceiveSnapshot()
{
    CSnapHeader &h = g_snapshot.hdr;
    h = *g_snapshotIn.header;
    memcpy(g_snapshot.data, g_snapshotIn.data, h.size);
    g_snapshot.Prepare();
    unsigned size = g_snapshot.hdr.size;
    unsigned base = g_snapshot.base;
    unsigned end = base + size;
    g_snapshot.end = end;
    if (end > g_snapshot.highWater)
        g_snapshot.highWater = end;
}

// The session object's snapshot mirror (g_session = 0x004D5370): the part 0x2AF10 touches.
struct CSessionSnapView
{
    char       pad00[8];
    int        trackLo, trackHi;        // +0x08
    CSnapRacer racers[kMaxRacers];      // +0x10
    char       pad40[0x78 - 0x40];
    int        flags[kMaxRacers];       // +0x78 per-racer flag (sign-extended)
    char       pad90[0xA8 - 0x90];
    int        numLocal;                // +0xA8
    int        numRemote;               // +0xAC
    int        fB0;                     // +0xB0
};

// The 8-byte ids of the snapshot header and the session mirror (the track, a racer's a/b pair) are
// compared and copied as 64-bit integers, which must stay.
#define SNAPID(p) (*(__int64 *)(p))
// FUNCTION: 0x0002af10 SyncSnapshotToSession
// Mirrors the buffered snapshot's header into the session; whether anything changed decides the game's next
// state (10 = changed, start the stage again first; 12 = unchanged; see CB3Game::state). The race clock is restarted on the way out.
void SyncSnapshotToSession()
{
    g_netSession.UpdateHostKeepAlive(0);
    CSessionSnapView *s = (CSessionSnapView *) g_session;
    int numLocal = g_snapshot.hdr.numLocal;
    int numRemote = g_snapshot.hdr.numRemote;
    bool changed = false;
    if (s->numLocal != numLocal || s->numRemote != numRemote || 0 != s->fB0) {
        changed = true;
        s->numLocal = numLocal;
        s->numRemote = numRemote;
        s->fB0 = 0;
    }
    if (SNAPID(&s->trackLo) != SNAPID(&g_snapshot.hdr.trackLo)) {
        changed = true;
        SNAPID(&s->trackLo) = SNAPID(&g_snapshot.hdr.trackLo);
    }
    for (int i = 0; i < numLocal; i++) {
        if (SNAPID(&s->racers[i]) != SNAPID(&g_snapshot.hdr.racers[i]) || s->flags[i] != g_snapshot.hdr.racerFlag[i]) {
            changed = true;
            SNAPID(&s->racers[i]) = SNAPID(&g_snapshot.hdr.racers[i]);
            s->flags[i] = g_snapshot.hdr.racerFlag[i];
        }
    }
    g_raceClockHeld = false;
    if (!g_racePaused) {
        if (!g_raceClock.m_running) {
            g_raceClock.Update();
            g_raceClock.m_running = true;
        }
    }
    if (changed)
        g_game.state = 10;
    else
        g_game.state = 12;
}

// FUNCTION: 0x0002b030
// Leaves for the front end: the owner task is told (slot 37 of the mode), then the menu flow is
// switched to its state (SetState inlined).
void ReturnToFrontEndIfNeeded()
{
    if (ModeIface(g_game.current->mode).GetOnlineGameModeType())
        OnRaceFinished(&g_frontEndRequest);
    ChangeState(&g_frontEndFlow, kFrontEndReturnState3, 0);
}

// FUNCTION: 0x0002b0c0
// Default of slot 33 (shared by six modes): the crashed cars go back on the road.
bool CB3StageLogic::ClearUpCrash(int)
{
    return true;
}

// FUNCTION: 0x0002b0d0
void CModeCStated::SetGameModeStatusMessageArrived(int playerId, unsigned char status)
{
    if (status & 1) {
        m_statusPlayer = playerId;
        m_statusArrived = true;
    }
    if (status & 2) {
        m_statusPlayer = -1;
        m_quitRequested = true;
    }
    if (status & 4) {
        m_statusPlayer = -1;
        m_statusArrived = false;
    }
}

// Mark every connected player's send state as pending, stamped with the network clock.
static __forceinline void MarkPlayers(unsigned char state)
{
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayerCtl *p = reinterpret_cast<CNetPlayerCtl *>(g_netSession.m_players[i]);
        if (p && !(p->m_flags & 1)) {
            unsigned short stamp = (unsigned short)g_netClock;
            p->m_event = state;
            if (stamp == 0xFFFF)
                stamp = 0;
            if (p->m_flags & 2)
                p->m_flags &= ~2;
            p->m_stamp = stamp;
            p->m_type = 0x14;
            p->m_reliable = 1;
            p->m_flags |= 1;
        }
    }
}

// FUNCTION: 0x0002b100
void MarkPlayersPending()
{
    MarkPlayers(1);
}

// FUNCTION: 0x0002b190
void MarkPlayersPending2()
{
    MarkPlayers(2);
}

// FUNCTION: 0x0002b220
void MarkPlayersPending4()
{
    MarkPlayers(4);
}

// FUNCTION: 0x0002b2b0
// Once the mode has been told to quit (m_quitRequested), return to the front end.
bool CModeCOnline::QuitIfRequested()
{
    if (m_quitRequested) {
        if (g_localFinishState == 0) {
            g_raceState.racerPool[0].Retire(2);
            OnRaceFinished(&g_frontEndRequest);
        }
        if (g_feFade.m_screen)
            g_feFade.Reset();
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = true;
        if (g_game.mode == 5) {
            g_game.nextTask = &g_frontEnd;
            g_game.state = 6;
        }
        g_frontEndFlow.SetState(kFrontEndReturnState2, 0);
        return true;
    }
    return false;
}

// FUNCTION: 0x0002b330
// qsort-style comparator: descending key, then descending tie-breaker.
int CompareRankEntries(const SRankEntry *a, const SRankEntry *b)
{
    if (a->m_key < b->m_key)
        return 1;
    else if (a->m_key > b->m_key)
        return -1;
    else if (a->m_tie < b->m_tie)
        return -1;
    else
        return a->m_tie > b->m_tie ? 1 : 0;
}

// FUNCTION: 0x0002b370
// qsort-style comparator: ascending float key, then ascending tie-breaker.
int CompareRankEntriesF(const SRankEntryF *a, const SRankEntryF *b)
{
    if (a->m_key < b->m_key)
        return -1;
    else if (a->m_key > b->m_key)
        return 1;
    else if (a->m_tie < b->m_tie)
        return -1;
    else
        return a->m_tie > b->m_tie ? 1 : 0;
}

static __forceinline int CallSlot58(CB3StageLogic *mode)
{
    return mode->GetTotalScore();
}

// FUNCTION: 0x0002b3b0
// Returns the 0-based place of (score, playerId) among the lobby sorted by descending score:
// each lobby player's score (the slot's value, or the local score table's when it has none)
// plus the local game mode's own. Returns 7 if the pair isn't found.
int __stdcall PlaceByScore(int score, int playerId)
{
    SRankEntry entries[8];
    int count = 0;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (player) {
            int pid = player->id;
            SNetSlot *slot = FindSlotInline(pid);
            if (!slot) {
                entries[count].m_key = g_playerScore[i];
            } else {
                entries[count].m_key = slot->scoreChange;
                if (entries[count].m_key < 0) {
                    entries[count].m_key = g_playerScore[i];
                }
            }
            entries[count].m_tie = player->id;
            count++;
        }
    }
    entries[count].m_key = CallSlot58(g_game.current->mode);
    entries[count].m_tie = g_netSession.m_localPlayerId;
    count++;
    qsort(entries, count, sizeof (SRankEntry), (int(__cdecl *)(const void *, const void *)) CompareRankEntries);
    for (int place = 0; place < count; place++) {
        if (entries[place].m_key == score) {
            if (entries[place].m_tie == playerId) {
                return place;
            }
        }
    }
    return 7;
}

// FUNCTION: 0x0002b4c0
// Returns the local player's place: every lobby player with a slot, plus the local one, is sorted by
// score and the entry matching (score, playerId) is looked up; 7 if the pair is not found.
int __stdcall PlaceByScoreF(float score, int playerId)
{
    SRankEntryF entries[8];
    int count = 0;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (player) {
            int id = player->id;
            SNetSlot *slot = FindSlotInline(id);
            if (slot) {
                entries[count].m_key = slot->time;
                entries[count].m_tie = player->id;
                count++;
            }
        }
    }
    entries[count].m_key = g_localFinishTime;
    entries[count].m_tie = g_netSession.m_localPlayerId;
    count++;
    qsort(entries, count, sizeof(SRankEntryF), (int (__cdecl *)(const void *, const void *))CompareRankEntriesF);
    for (int place = 0; place < count; place++) {
        if (entries[place].m_key == score && entries[place].m_tie == playerId)
            return place;
    }
    return 7;
}

// ==== data this file owns ====
unsigned char g_playerOrder[8] = { 0, 1, 2, 3, 4, 5, 6, 7 }; // 0x003C84C0
int g_playerScore[8] = { 0 };                            // 0x004A1CD4
