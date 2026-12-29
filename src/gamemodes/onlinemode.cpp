// What the online game modes share (CB3OnlineStageLogic): waiting for the other players and agreeing on a common start time, the race
// itself, sending the results round, passing the best replay (a race snapshot) to everybody, and the places.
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

const float krRacerStartDelay         = 3.0f;
const float krPursuerStartDelay = 7.0f;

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
#include "gamemodes/memorymanagerxbox.h"

// The file's own constants, in the game's order.
const float krEventStartDelay  = 5.0f;
const float krHelloTimeout    = 10.0f;   // how long the start waits for a hello from every player
const float krRoadRageStartDelay       = 10.0f;
const float krTurnHelloTimeout    = 60.0f;   // the same in the turn-based crash mode
const float krSyncTimeout    = 35.0f;
const float krMinHelloWait     = 1.0f;    // the hello is sent at the earliest this long after the wait began
const float krPlayerLostTime = 60.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants50(float r) { return r * krSyncTimeout; }

// ONLY-MATCHING: taking the addresses of these globals makes the compiler read them again after each store. The linker drops
// this table.
__declspec(selectany) void *volatile g_linkEscapeModeC[] = { &g_frameTimerMode, &g_raceClockHeld, &g_waitsForTrack, &g_crashSceneActive, &g_memoryManager.mode };

#include "frontend/frontendrequest.h"           // g_frontEndRequest
extern class CB3MenuFlowFSM g_menuFlow;  // 0x00567170
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner)
void __stdcall OnRaceFinished(const void *request);         // 0x00061FC0 (frontend/raceresults.cpp)
#include "frontend/menustates.h"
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
#include "fx/fxtypes.h"                 // MultiplierKind / g_crashScore
#include "game/savegame.h"              // g_profile, ApplyProfile
#include "world/eventmarkers.h"         // EPickupKind

// FUNCTION: 0x00029b20
int CNetSession::GetHostId()
{
    if (m_onlineStage)
        return m_hostPlayerId;
    return m_lobby.GetHostPlayerId();
}

// FUNCTION: 0x00029b40
// Clears the state of an online mode: no times, no replay to show, the players in their own order without points. Every
// concrete mode's Construct and LeaveLobby call it.
void CB3OnlineStageLogic::Construct()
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
#define g_netClockBase IN_OBJECT(g_netSession, 0x30de0, int *)  // 0x005A3760 (the lobby clock base)

// FUNCTION: 0x00029bf0
// Slot 7, called when the info screen before the event closes: the event begins. The race clock runs, the menus go to
// their state for the game, the player's camera goes behind the car, every player is sent our car each 5th tick, and the network
// clock starts from here. No online mode has a rolling start, so none begins with its camera.
// Every concrete mode's OnIntroFinished calls it.
void CB3OnlineStageLogic::OnIntroFinished()
{
    g_raceClockHeld = false;
    if (!g_waitsForTrack && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    ChangeState(&g_frontEndFlow, kMenuStateGame, 0);
    CStateMachine &playerFlow = g_playerFlows[0];
    if (HasRollingStart())
        playerFlow.Notify(CAMEVENT_ROLLING_START, 0);
    else
        playerFlow.Notify(CAMEVENT_IN_GAME, 0);
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (player)
            player->m_sendInterval = 5;
    }
    unsigned short netClock = (unsigned short)g_netClock;
    if (netClock == 0xFFFF)
        netClock = 0;
    g_netClockBase = netClock;
    g_netSession.StartCountingDroppedFrames();
    g_ambientMuted = false;
}

// FUNCTION: 0x00029d10
void CB3StageLogic::OnPreCrashReset(CCarEntity *car)
{
    SFxObj *recorder = car->m_racer->progress.crashRecorder;
    if (recorder)
        UpdateComboCollidingPairs(recorder);
}

// FUNCTION: 0x00029d30 ?OnPostCrashReset@CB3OnlineStageLogic@@UAEXPAUCCarEntity@@@Z
// The crashed car's boost bar loses a level. For a player of this console two timers that nothing reads are set, too.
void CB3OnlineStageLogic::OnPostCrashReset(CCarEntity *car)
{
    if (car->m_racer->progress.kind == RACERKIND_PLAYER) {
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

// FUNCTION: 0x00029df0 ?OnTakedown@CB3OnlineStageLogic@@UAEXPAUCRacer@@0@Z
// Slot 23 of the online modes: counts the takedown for the goals, then the attacker's boost bar gets longer by a level
// (at the top level it is kept full instead, with a message) and earns 720 boost.
// CBoostBar::Add (0x17A530) is inlined for the 720, so it is written out.
void CB3OnlineStageLogic::OnTakedown(CRacer *victim, CRacer *attacker)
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
        attacker->progress.combo.PostBoostLocked();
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

// FUNCTION: 0x00029f30 ?OnRaceCarCollision@CB3OnlineStageLogic@@UAE_NHPAUCCarEntity@@0M@Z
// Slot 25: two racers' cars have touched in the way `kind` (RACECONTACT_). The score functions decide whether it counts; false for
// an unknown kind. GAME BUG (0x29F30, kept for matching): RACECONTACT_TOUCHING returns `result` without setting it.
bool CB3OnlineStageLogic::OnRaceCarCollision(int kind, CCarEntity *attacker, CCarEntity *victim, float strength)
{
    bool result;
    switch (kind) {
    case RACECONTACT_TOUCHING:
        ScoreMarkTouching(&attacker->m_racer->progress, victim->m_racer);
        ScoreMarkTouching(&victim->m_racer->progress, attacker->m_racer);
        break;
    case RACECONTACT_GRINDING:
        return ConfirmGrinding(attacker->m_racer, victim->m_racer);
    case RACECONTACT_LIGHT_SLAM:
        return ConfirmTradePaint(attacker, victim, strength, 0);
    case RACECONTACT_LIGHT_SHUNT:
        return ConfirmTradePaint(attacker, victim, strength, 1);
    case RACECONTACT_SLAM:
        return ConfirmSlam(attacker, false, victim, strength);
    case RACECONTACT_SHUNT:
        return ConfirmSlam(attacker, true, victim, strength);
    default:
        return false;
    }
    return result;
}

// FUNCTION: 0x0002a040
void CB3OnlineStageLogic::UpdateLoading()
{
    g_netSession.UpdateHostKeepAlive(1);
}

// FUNCTION: 0x0002a050
void COnlineRaceMode::LeaveLobby()
{
    ResetState();
}

// FUNCTION: 0x0002a060
// Loads the track, per frame until it returns true. Loading starts at once, or with `waitForAccept` only when the player accepts
// or the camera's introduction to the event is over (race/introcamerastate.cpp). When the world is there, with `showInfo` the race
// clock stops and the menus show the event's info screen, which waits for the common start.
bool CB3OnlineStageLogic::UpdateLaunch(bool waitForAccept, bool showInfo)
{
    g_netSession.UpdateHostKeepAlive(0);
    m_waitForAccept = waitForAccept;
    if (m_loadingTrack) {
        if (g_game.worldLoaded) {
            if (showInfo) {
                g_raceClockHeld = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
                g_frontEndFlow.SetState(kMenuStateChallengeInfo, 0);
                if (!HasRollingStart())
                    g_ambientMuted = true;
            }
            m_loadingTrack = false;
            return true;
        }
    } else if (!waitForAccept || g_game.input.pads[g_game.input.padOfPlayer[0]].menu.rep[kMenuAccept].pressed != 0
               || (!g_introRunning1 && !g_introRunning2)) {
        g_game.state = GAMESTATE_LOAD_WORLD;
        g_crashSceneActive = g_game.worldLoaded = false;
        m_loadingTrack = true;
    }
    return false;
}

// FUNCTION: 0x0002a140
bool CB3OnlineStageLogic::UpdateStartWait()
{
    m_waitStartTime = g_timeNow;
    g_netSession.UpdateHostKeepAlive(1);
    return true;
}

// FUNCTION: 0x0002a160
void CB3OnlineStageLogic::BeginCountdownSync()
{
    m_helloSent = false;
    g_netSession.UpdateHostKeepAlive(1);
}

// FUNCTION: 0x0002a180 ?UpdateWaitInitCountdownHost@@YG_NPAVCB3OnlineStageLogic@@@Z
// Once per frame before the start, on the game owner's machine: the host answers the clients' clock requests and a
// client syncs to the host, and once everyone has said hello (or the wait took too long) every player gets a start message with
// the common start time: 5 seconds from now, 10 in road rage. Returns whether the start time is settled.
bool __stdcall UpdateWaitInitCountdownHost(CB3OnlineStageLogic *mode)
{
    if ((LobbyIface().AmIInGame() || g_modeOnlineStage) && IsSessionHost(&LobbyIface())) {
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
    // Another player has sent a start time too, so the game has changed owners. The duty passes down the rank order: a sender below
    // us is the newer owner and his time counts; one above us is the old owner, and we send our own.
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
        timeout = krTurnHelloTimeout;
    } else {
        timeout = krHelloTimeout;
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
        mode->m_raceStartTime = g_sessionClock + krRoadRageStartDelay;
    else
        mode->m_raceStartTime = g_sessionClock + krEventStartDelay;
    SStartCountdown start;                    // an empty id list: filled once here, copied member by member per player
    int *slot = start.ids;
    for (int k = 8; k != 0; k--)
        *slot++ = -1;
    for (int i = 0; i < numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (!player) {
            continue;
        }
        SStartCountdown *peers = &player->m_startData;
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
        msg->type = NETMSGTYPE_START;
        msg->flags |= NETMSG_PENDING;
        msg->reliable = 1;
    }
    float when = mode->m_raceStartTime;
    g_netStartOwner = self;
    g_netStartTime = when;
    g_netStartReceived = true;
    return true;
}

// FUNCTION: 0x0002a440 ?UpdateWaitInitCountdownClient@@YG_NPAVCB3OnlineStageLogic@@@Z
// Once per frame before the start, on the machines that do not own the game. Until we have said hello
// (m_helloSent) the host side answers the clients' clock requests and a client syncs its clock to the host; when the clock
// is stable, at the earliest a second after the wait began, the host gets our hello message. Returns whether
// the start message has arrived, and takes the start time from it.
bool __stdcall UpdateWaitInitCountdownClient(CB3OnlineStageLogic *mode)
{
    if (!mode->m_helloSent) {
        if ((LobbyIface().AmIInGame() || g_modeOnlineStage) && IsSessionHost(&LobbyIface())) {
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
        if (const_cast<float &>(g_timeNow) - mode->m_waitStartTime > krMinHelloWait) {
            if (!mode->m_helloSent) {
                if (!g_netSession.IsGameOwner()) {
                    PostHello(&g_netSession.FindPlayer(g_netSession.GetHostId())->m_helloMsg);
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

// Waits for the common start time; then the info screen closes, which starts the event (OnIntroFinished).
// FUNCTION: 0x0002a580
bool CB3OnlineStageLogic::UpdateWaitCountdown()
{
    g_netSession.UpdateHostKeepAlive(0);
    float t = g_netStartReceived ? g_netStartTime : -1.0f;
    if (t != m_raceStartTime)
        m_raceStartTime = t;
    if (m_raceStartTime <= g_sessionClock)
        FeExitScreenWhenIdle();
    return false;
}

#define g_pausePageStorage IN_OBJECT(g_screenMgr, 0x54, char (*)[])  // 0x005593E4 (a CB3PausePage screen; raw storage: it has virtuals)

// FUNCTION: 0x0002a5d0
// The race online, once per frame: every racer gets a start time (3 seconds, or 7 for the pursuers of the road rage, whose
// `isPursuer` is set from the start) and its score is updated, START opens the pause page (the race goes on), and the result is
// whether every local racer has finished.
bool UpdateRacing()
{
    CONV_ALIGN_NEED();
    g_netSession.UpdateHostKeepAlive(0);
    CPad *input = &g_pads[g_padOfPlayer1];
    for (int racerIdx = 0; racerIdx < g_raceState.numRacers; racerIdx++) {
        CRacer *racer = g_raceState.racers[racerIdx];
        float *startTime = &racer->progress.startTime;
        if (0.0f > *startTime)
            *startTime = racer->progress.isPursuer ? krPursuerStartDelay : krRacerStartDelay;
        ScoreUpdate(&racer->progress);
    }
    // CPad::PressValue(kPadStart, true), written out.
    CPadDevice *pad = input->device;
    float startValue = 0.0f;
    if (pad->connected) {
        startValue = pad->value[kPadStart];
        if (!pad->isDown[kPadStart] || pad->wasDown[kPadStart])
            startValue = 0.0f;
    }
    if (Abs(startValue) > 0.15f)
        input->lastActive = const_cast<float &>(g_timeNow);
    if (startValue > 0.0f && !g_frontEndShared.m_screen) {
        g_soundMgr.m_quiet = 1;
        g_raceState.racerPool[0].progress.controlsOn = 0;
        g_game.input.SetRumblePaused(true);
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
void __stdcall AddCrashDamage(int delta, SProfileRecord *profile, int a, int b);   // 0x1B760 (include/frontend/raceresults.h)
void __stdcall FindNewAwards(CFrontEndRequest *req);                        // 0x62470 (include/frontend/raceresults.h)
struct SResultMsg;
struct SResultRec;
void PackResult(SResultMsg *m, const SResultRec *r);          // 0x102B80 (src/net/networkplayer.cpp)
struct SPeerBuf { int d[14]; };                         // the 0x38-byte peer message
// The player on this console, of whom only the id is read.
struct SLocalPeerRef { char pad[8]; int id; };
#define g_localPeerRef IN_OBJECT(g_world, 0x13d858, SLocalPeerRef **)  // 0x0074C258 (+8: the local player's id)

static __forceinline CB3StageLogic *SessionMode() { return g_session->mode; }

// The lobby slot of a peer (0 if none).
static __forceinline SNetPlayerResult *FindPeerResult(int id)
{
    for (int i = 0; i < g_netSession.m_numResults; i++) {
        if (id == g_netSession.m_results[i].id)
            return &g_netSession.m_results[i];
    }
    return 0;
}

static __forceinline SNetPlayerResult *FindLocalResult()
{
    int id = g_localPeerRef->id;        // must stay a loop of its own, not a call of FindPeerResult
    for (int i = 0; i < g_netSession.m_numResults; i++) {
        if (id == g_netSession.m_results[i].id)
            return &g_netSession.m_results[i];
    }
    return 0;
}

// MultiplierKind and CrashScoreScale, inlined here.
// The multiplier that counts, from the bits (CRASHPICKUP_) of what each of the two has driven through. In a team one heartbreaker
// is enough, but a multiplier needs both players.
static __forceinline int GmMultiplierKind(unsigned char ours, unsigned char theirs)
{
    if (ours & CRASHPICKUP_HALF)
        return CRASHFACTOR_HALF;
    if (g_crashScore.m_cooperative) {
        if (theirs & CRASHPICKUP_HALF)
            return CRASHFACTOR_HALF;
        if ((ours & CRASHPICKUP_FOUR_TIMES) && (theirs & CRASHPICKUP_FOUR_TIMES))
            return CRASHFACTOR_FOUR;
        if ((ours & CRASHPICKUP_DOUBLE) && (theirs & CRASHPICKUP_DOUBLE))
            return CRASHFACTOR_DOUBLE;
        return CRASHFACTOR_NONE;
    }
    if (ours & CRASHPICKUP_FOUR_TIMES)
        return CRASHFACTOR_FOUR;
    return (ours & CRASHPICKUP_DOUBLE) == CRASHPICKUP_DOUBLE ? CRASHFACTOR_DOUBLE : CRASHFACTOR_NONE;
}

// The crash score: damage and bonus times the multiplier (ECrashMultiplier).
static __forceinline int GmBreakerScale(int damage, int multiplier, int bonus)
{
    int score = damage + bonus;
    switch (multiplier) {
    case CRASHMULTIPLIER_FOUR:
        score = (int)((float)score * 4.0f);
        break;
    case CRASHMULTIPLIER_DOUBLE:
        score = (int)((float)score * 2.0f);
        break;
    case CRASHMULTIPLIER_HALF:
        score = (int)((float)score * 0.5f);
        break;
    }
    if (g_crashScore.m_override != -1)
        score = g_crashScore.m_override;
    return score;
}

// FUNCTION: 0x0002a720 ?UpdateSendResults@@YA_NXZ
// After the event: sends our result to all players (message type 0xC). In the Double Impact a score stealer swaps the two
// players' crash scores; in the Team Crush both players' pickups together make one multiplier (GmMultiplierKind), and the common
// total goes up by both scores. In both modes the crash score (in the Team Crush the sum of the two) is then added to the profile,
// once. Always returns true.
bool UpdateSendResults()
{
    g_netSession.UpdateHostKeepAlive(false);
    CB3StageLogic *mode = SessionMode();
    int n = g_netSession.m_numPlayers;
    SPeerBuf msg;
    PackResult((SResultMsg *)&msg, (const SResultRec *)&g_localFinishedScore);
    int score;
    mode->GetGameModeScore(g_netSession.m_localPlayerId, (const CB3FinishedScore *)&g_localFinishedScore, &score);
    msg.d[11] = score;                  // +0x2C: of this event (SNetPlayerResult::crashTotal at the receiver)
    msg.d[12] = mode->GetTotalScore();  // +0x30: over all rounds (SNetPlayerResult::totalScore, which is no change but this total)
    for (int i = 0; i < n; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (player) {
            *(SPeerBuf *)player->m_resultMsgData = msg;
            unsigned short stamp = (unsigned short)g_netClock;
            if (stamp == 0xffff)
                stamp = 0;
            unsigned char flags = player->m_resultMsg.flags;
            if (flags & NETMSG_STALE) {
                flags &= ~NETMSG_STALE;
                player->m_resultMsg.flags = flags;
            }
            flags = player->m_resultMsg.flags;
            flags |= NETMSG_PENDING;
            player->m_resultMsg.type = NETMSGTYPE_RESULT;
            player->m_resultMsg.stamp = stamp;
            player->m_resultMsg.reliable = NETMSGREL_RELIABLE;
            player->m_resultMsg.flags = flags;
        }
    }
    CRacerEndBlock *ownResult = (CRacerEndBlock *)&g_localFinishedScore;
    if (ownResult->SwapStolenScores(true, &g_raceState.racerPool[0])) {
        // Must stay: the peer id read before the racer index, and the session read in place.
        int id = g_localPeerRef->id;
        int other = g_raceState.racerPool[0].progress.slot == 0;
        // ONLY-MATCHING: `other ? other : other`
        CRacerEndBlock *prog = &g_raceState.racers[other ? other : other]->progress.finalScore;
        SNetPlayerResult *slot = FindPeerResult(id);
        int score[2] = { g_localCrashScore, prog->crashTotal };     // the first racer's and the other one's
        slot->totalScore += score[1] - score[0];
        int old = g_localCrashScore;
        g_session->mode->IncrementTotalScore(-prog->crashTotal);
        SessionMode()->IncrementTotalScore(old);
        PackResult((SResultMsg *)&slot->m_tag, (const SResultRec *)prog);
    }
    if (SessionMode()->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE) {
        SNetPlayerResult *slot = FindLocalResult();
        if (slot) {
            int kind = GmMultiplierKind(g_raceState.racerPool[0].progress.finalScore.crashPickups, slot->crashPickups);
            int multiplier;
            switch (kind) {
            case CRASHFACTOR_HALF:
                multiplier = -2;
                slot->crashMultiplier = multiplier;
                break;
            case CRASHFACTOR_DOUBLE:
                multiplier = 2;
                slot->crashMultiplier = multiplier;
                break;
            case CRASHFACTOR_FOUR:
                multiplier = 4;
                slot->crashMultiplier = multiplier;
                break;
            default:
                multiplier = 1;
                slot->crashMultiplier = multiplier;
                break;
            }
            g_raceState.racerPool[0].progress.finalScore.crashMultiplier = multiplier;
            g_localCrashScore = GmBreakerScale(g_raceState.racerPool[0].progress.finalScore.crashDamage, multiplier,
                                               g_raceState.racerPool[0].progress.finalScore.cashBonus);
            slot->crashTotal = GmBreakerScale(slot->cashBonus, slot->crashMultiplier, slot->crashDamage);
            SessionMode()->IncrementTotalScore(slot->crashTotal);
            SessionMode()->IncrementTotalScore(g_localCrashScore);
        }
    }
    if (SessionMode()->GetOnlineGameModeType() == ONLINETYPE_CRASH_COMPETITIVE || SessionMode()->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE) {
        SNetPlayerResult *slot = FindLocalResult();
        if (slot) {
            const int *track = (const int *)&g_session->setup.track;
            int trackLow = track[0];
            int trackHigh = track[1];
            int damage = SessionMode()->GetOnlineGameModeType() == ONLINETYPE_CRASH_COOPERATIVE ? slot->crashTotal + g_localCrashScore : g_localCrashScore;
            if (g_frontEndRequest.m_creditPending) {
                SProfileRecord *profile = g_profile;
                g_frontEndRequest.m_creditPending = false;
                AddCrashDamage(damage, profile, trackLow, trackHigh);
                ApplyProfile(profile);
                FindNewAwards(&g_frontEndRequest);
            }
        }
    }
    return true;
}

// CNetSession::FindResult (0x0FE590) as it is inlined in 0x2AB80, 0x2AC30 and 0x2B4C0. The copy must stay.
static __forceinline SNetPlayerResult *FindResultInline(int id)
{
    for (int j = 0; j < g_netSession.m_numResults; j++) {
        if (id == g_netSession.m_results[j].id)
            return &g_netSession.m_results[j];
    }
    return 0;
}

// FUNCTION: 0x0002ab80
// True once the result of every player heard in the last minute is in (has a session slot); then our own is kept for the menus.
bool UpdateSyncResults()
{
    g_netSession.UpdateHostKeepAlive(0);
    bool ok = true;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p && !(const_cast<float &>(g_timeNow) - p->m_lastReceiveTime > krPlayerLostTime)) {
            int id = p->id;
            if (!FindResultInline(id))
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
// Before the winning replay: picks the player with the best crash score (ties: lowest id), whose replay everybody will see, and
// stops the race clock.
void CB3OnlineStageLogic::PrepareToSyncReplay()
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
            SNetPlayerResult *slot = FindResultInline(id);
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
// Passes the winning replay round, per frame until it returns true. The player whose replay it is (m_replayPlayers[0], here
// `hostId`, which need not be the host) sends the recording to every player that has not got it yet and is done when all live
// players have it (their ids are in m_replayPlayers[1..8]); the others wait until it has arrived. The order of the statements
// must stay, and the free slot must be stored through `mode`.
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
    g_snapshot.cur = end;
    if (end > g_snapshot.highWater)
        g_snapshot.highWater = end;
}

// The 8-byte ids of the snapshot header (the track, a racer's a/b pair, which is the id of its car) are compared and copied as
// 64-bit integers, which must stay.
#define SNAPID(p) (*(__int64 *)(p))
// FUNCTION: 0x0002af10 SyncSnapshotToSession
// Copies the buffered snapshot's header into the set-up of the stage: how many racers, the track, the cars and their colours. If
// anything changed the stage has to start again before the replay (GAMESTATE_NEXT_REPLAY). The race clock runs again.
void SyncSnapshotToSession()
{
    g_netSession.UpdateHostKeepAlive(0);
    CStageBase *s = g_session;
    int numLocal = g_snapshot.hdr.numLocal;
    int numAIDrivers = g_snapshot.hdr.numAIDrivers;
    bool changed = false;
    if (s->setup.numLocal != numLocal || s->setup.numAIDrivers != numAIDrivers || 0 != s->setup.numOpponents) {
        changed = true;
        s->setup.numLocal = numLocal;
        s->setup.numAIDrivers = numAIDrivers;
        s->setup.numOpponents = 0;
    }
    if (SNAPID(&s->setup.track) != SNAPID(&g_snapshot.hdr.trackLo)) {
        changed = true;
        SNAPID(&s->setup.track) = SNAPID(&g_snapshot.hdr.trackLo);
    }
    for (int i = 0; i < numLocal; i++) {
        if (SNAPID(&s->setup.cars[i]) != SNAPID(&g_snapshot.hdr.racers[i]) || s->setup.colours[i] != g_snapshot.hdr.colours[i]) {
            changed = true;
            SNAPID(&s->setup.cars[i]) = SNAPID(&g_snapshot.hdr.racers[i]);
            s->setup.colours[i] = g_snapshot.hdr.colours[i];
        }
    }
    g_raceClockHeld = false;
    if (!g_waitsForTrack) {
        if (!g_raceClock.m_running) {
            g_raceClock.Update();
            g_raceClock.m_running = true;
        }
    }
    if (changed)
        g_game.state = GAMESTATE_NEXT_REPLAY;
    else
        g_game.state = GAMESTATE_START_REPLAY;
}

// FUNCTION: 0x0002b030
// The event is over: after any online event but a race (type 0) the front end's request takes the result (OnRaceFinished), then
// the menus show the results of an online event (SetState inlined).
void ReturnToFrontEndIfNeeded()
{
    if (g_game.current->mode->GetOnlineGameModeType())
        OnRaceFinished(&g_frontEndRequest);
    ChangeState(&g_frontEndFlow, kMenuStateOnlineEndOfRace, 0);
}

// FUNCTION: 0x0002b0c0
// Default of slot 33 (shared by six modes): yes, the bodies of a racer's crash may be cleared away (ClearCrashingBodies 0x114D10
// in vehicle/entitytable.cpp).
bool CB3StageLogic::ClearUpCrash(int)
{
    return true;
}

// The status bits that mean the same in every online mode: 1 a player is about to end the game (his countdown of 20 seconds runs,
// frontend/screens/posteventpage.cpp; the HUD of the others counts it too), 2 he has ended it, everybody goes back to the lobby, 4 he
// has changed his mind. The bits from 8 on are the crash modes' own.
// FUNCTION: 0x0002b0d0
void COnlineRaceMode::SetGameModeStatusMessageArrived(int playerId, unsigned char status)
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

// Sends every player the game mode message (type 0x14) with the status `state`, unless one is still on its way.
static __forceinline void SendModeStatus(unsigned char state)
{
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayerCtl *p = reinterpret_cast<CNetPlayerCtl *>(g_netSession.m_players[i]);
        if (p && !(p->m_flags & NETMSG_PENDING)) {
            unsigned short stamp = (unsigned short)g_netClock;
            p->m_event = state;
            if (stamp == 0xFFFF)
                stamp = 0;
            if (p->m_flags & NETMSG_STALE)
                p->m_flags &= ~NETMSG_STALE;
            p->m_stamp = stamp;
            p->m_type = NETMSGTYPE_MODE_STATUS;
            p->m_reliable = 1;
            p->m_flags |= NETMSG_PENDING;
        }
    }
}

// FUNCTION: 0x0002b100
void SendLeaveCountdown()
{
    SendModeStatus(1);
}

// FUNCTION: 0x0002b190
void SendLeaveNow()
{
    SendModeStatus(2);
}

// FUNCTION: 0x0002b220
void SendLeaveCancelled()
{
    SendModeStatus(4);
}

// FUNCTION: 0x0002b2b0
// Once the mode has been told to quit (m_quitRequested): ends the player's race, closes the pause page and leaves for the lobby.
bool CB3OnlineStageLogic::QuitIfRequested()
{
    if (m_quitRequested) {
        if (g_localFinishState == FINISH_NONE) {
            g_raceState.racerPool[0].Retire(FINISH_OUT);
            OnRaceFinished(&g_frontEndRequest);
        }
        if (g_frontEndShared.m_screen)
            g_frontEndShared.Reset();
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = true;
        if (g_game.mode == GAMESTATE_RUN) {
            g_game.nextTask = &g_frontEnd;
            g_game.state = GAMESTATE_LEAVE_STAGE;
        }
        g_frontEndFlow.SetState(kMenuStateLoading, 0);
        return true;
    }
    return false;
}

// FUNCTION: 0x0002b330
// qsort-style comparator: descending key, then ascending tie-breaker.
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

// FUNCTION: 0x0002b3b0
// Returns the 0-based place of (score, playerId) among the lobby sorted by descending total score:
// each lobby player's (the slot's value, or the local score table's when it has none)
// and the local player's own. Returns 7 if the pair isn't found.
int __stdcall PlaceByScore(int score, int playerId)
{
    SRankEntry entries[8];
    int count = 0;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (player) {
            int pid = player->id;
            SNetPlayerResult *slot = FindResultInline(pid);
            if (!slot) {
                entries[count].m_key = g_playerScore[i];
            } else {
                entries[count].m_key = slot->totalScore;
                if (entries[count].m_key < 0) {
                    entries[count].m_key = g_playerScore[i];
                }
            }
            entries[count].m_tie = player->id;
            count++;
        }
    }
    entries[count].m_key = g_game.current->mode->GetTotalScore();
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
// The 0-based place of a player in a race: every player whose result is in, and the local one, sorted by finish time, the
// shortest first; 7 if the pair (finishTime, playerId) is not found.
int __stdcall PlaceByFinishTime(float finishTime, int playerId)
{
    SRankEntryF entries[8];
    int count = 0;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (player) {
            int id = player->id;
            SNetPlayerResult *slot = FindResultInline(id);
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
        if (entries[place].m_key == finishTime && entries[place].m_tie == playerId)
            return place;
    }
    return 7;
}

// ==== data this file owns ====
unsigned char g_playerOrder[8] = { 0, 1, 2, 3, 4, 5, 6, 7 }; // 0x003C84C0
int g_playerScore[8] = { 0 };                            // 0x004A1CD4
