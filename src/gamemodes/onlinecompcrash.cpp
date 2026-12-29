// The competitive online crash mode, Double Impact (CB3OnlineCompCrashLogic): both players crash at the same time, each for a score
// of their own. Its state machine (m_state) runs from loading the track to the results and the next round. What the online modes share is in
// onlinemode.cpp.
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

const float krStartCountdown = 30.0f;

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
#include "net/sessionhost.h"         // IsSessionHost
#include "gamemodes/onlinemodeglobals.h"
#include "game/b3game.h"
#include "audio/musicplayer.h"
#include "app/racetask.h"
#include "frontend/online/lobbypage.h"
#include "game/racers.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "cg1/statemachine.h"
#include "gamemodes/gamemode.h"

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants46(float r) { return r * krStartCountdown; }

struct CFrontEndRequest;
extern class CB3MenuFlowFSM g_menuFlow;  // 0x00567170
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner)
#include "frontend/menustates.h"

// Marks the accept button of player 1's pad as not held when the result is sent, probably meant to keep a press during the crash from
// counting as Continue. It changes nothing: the button has no auto-repeat, and a new press needs it to be up first (CPadRepeat, game/input.h).
static __forceinline void ReleaseAcceptButton()
{
    g_pads[g_padOfPlayer1].menu.rep[kMenuAccept].held = 0;
}

// FUNCTION: 0x00027d20
// Closes the front end's current screen, if one is up.
bool CFrontEndShared::CloseScreen()
{
    if (m_screen) {
        Reset();
        return true;
    }
    return false;
}

// FUNCTION: 0x00027d40
void COnlineStateMode::Construct()
{
    m_state = 0;
    ResetState();
}

// FUNCTION: 0x00027d50
// The mode starts: clears what belongs to one round (the total score and the number of rounds stay), and the camera shows the event's
// introduction. The first state is the one that loads the track.
bool CB3OnlineCompCrashLogic::Prepare()
{
    m_ownCrashEnded = false;
    m_otherCrashEnded = false;
    m_crashBegan = false;
    m_guestsReady = false;
    m_restartOrdered = false;
    m_messageDelivered = false;
    m_state = MODE_STATE_LAUNCH;
    RwXbSetRenderState(0x7F, 0x80000001);       // D3DRS_PRESENTATIONINTERVAL: wait for the refresh, but show a late picture at once
    g_frameTimerMode = 2;                       // TIMERMODE_KEEP_TIME (cg1/frametimer.h)
    g_crashSceneActive = true;
    m_resultsSent = false;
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

// FUNCTION: 0x00027de0
// The mode's state machine (per frame). Before the run: load the track, start the clock synchronisation, agree on the start time
// (one state for the owner of the game, one for the others) and wait for it; OnIntroFinished leads on to the run. After it: send
// my result, wait for everybody's, tell the others that I have them all, wait until they do. Then the results are up: the
// owner's Continue orders the next round if one is left, the others wait for that order.
// The loops' player count `n` must stay read once.
void CB3OnlineCompCrashLogic::Update()
{
    g_netSession.UpdateHostKeepAlive(0);
    if (m_state == STATE_OVER)
        return;
    // The owner's order goes before everything else.
    if (m_restartOrdered)
        m_state = STATE_START_ROUND;
    switch (m_state) {
    // Load the track, greet the others, agree on the start time, count down. OnIntroFinished sets MODE_STATE_RACING.
    case MODE_STATE_START:
        m_state = MODE_STATE_LAUNCH;
        break;
    case MODE_STATE_LAUNCH:
        g_musicPlayer.SetModeOol(MUSICMODE_PRE_RACE);
        if (UpdateLaunch(true, true))
            m_state = MODE_STATE_PREPARE_COUNTDOWN;
        break;
    case MODE_STATE_PREPARE_COUNTDOWN:
        if (UpdateStartWait()) {
            BeginCountdownSync();
            m_state = g_netSession.IsGameOwner() ? MODE_STATE_WAIT_INIT_HOST : MODE_STATE_WAIT_INIT_CLIENT;
        }
        break;
    case MODE_STATE_WAIT_INIT_HOST:
        if (UpdateWaitInitCountdownHost(this))
            m_state = MODE_STATE_WAIT_COUNTDOWN;
        break;
    case MODE_STATE_WAIT_INIT_CLIENT:
        if (UpdateWaitInitCountdownClient(this))
            m_state = MODE_STATE_WAIT_COUNTDOWN;
        break;
    case MODE_STATE_WAIT_COUNTDOWN:
        UpdateWaitCountdown();
        break;
    // The run. It is over for the player when his crash has ended (m_crashBegan: the crash has begun); then his score is added
    // to his total.
    case MODE_STATE_RACING:
        g_musicPlayer.SetModeOol(MUSICMODE_RACE);
        if (m_crashBegan) {
            if (m_ownCrashEnded)
                g_raceState.racerPool[0].Retire(FINISH_CRASHED);
        } else if (g_player1Crashing) {
            m_crashBegan = true;
        }
        if (UpdateRacing()) {
            if (!g_replayPlaying) {
                int score;
                GetGameModeScore(g_netSession.m_localPlayerId, (const CB3FinishedScore *)&g_localFinishedScore, &score);
                IncrementTotalScore(score);
            }
            if (g_localFinishState == FINISH_FINISHED) {
                CStateMachine &flow = g_playerFlows[0];
                flow.Notify(CAMEVENT_OUTRO, 0);
                g_raceState.racerPool[0].progress.watching = true;
            }
            ReturnToFrontEndIfNeeded();
            m_state = STATE_SEND_RESULT;
        } else {
            QuitIfRequested();
        }
        break;
    // Send the own result and wait for the other player's. Then each tells the other that he has them all (status 8) and waits for
    // the same message. In the waits `all` is true when nobody else is there any more.
    case STATE_SEND_RESULT:
        ReleaseAcceptButton();
        if (UpdateSendResults()) {
            m_resultsSent = true;
            m_state = STATE_WAIT_RESULTS;
        }
        break;
    case STATE_WAIT_RESULTS:
        if (UpdateSyncResults())
            m_state = STATE_TELL_GUESTS;
        break;
    case STATE_TELL_GUESTS: {
        int n = g_netSession.m_numPlayers;
        for (int i = 0; i < n; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p)
                ((CNetMsgGameModeStatus *)&p->m_modeMsg)->Post(8);
        }
        m_state = STATE_WAIT_GUESTS;
        break;
    }
    case STATE_WAIT_GUESTS: {
        int n = g_netSession.m_numPlayers;
        bool all = true;
        for (int i = 0; i < n; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && !p->m_dropped)
                all = false;
        }
        if (m_guestsReady || all)
            m_state = g_netSession.IsGameOwner() ? STATE_RESULTS_OWNER : STATE_RESULTS_GUEST;
        break;
    }
    // The results are up. The owner's second Continue sends the order for the next round (status 0x10) if one is left; his own
    // start waits for m_messageDelivered, which any status message sets, also the 8 of before, so probably it does not wait for the
    // order itself. STATE_RESULTS_GUEST has no case: m_restartOrdered above ends it.
    case STATE_RESULTS_OWNER:
        if (m_secondContinuePressed) {
            CStageBase *cur = g_game.current;   // must stay read before the GetNumRoundsPlayed call
            int roundsPlayed = GetNumRoundsPlayed();
            if (roundsPlayed < cur->GetNumLaps()) {
                int n = g_netSession.m_numPlayers;
                for (int i = 0; i < n; i++) {
                    CNetPlayer *p = g_netSession.m_players[i];
                    if (p)
                        ((CNetMsgGameModeStatus *)&p->m_modeMsg)->Post(0x10);
                }
                m_state = STATE_WAIT_ORDER_SENT;
            }
        }
        break;
    case STATE_WAIT_ORDER_SENT: {
        int n = g_netSession.m_numPlayers;
        bool all = true;
        for (int i = 0; i < n; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && !p->m_dropped)
                all = false;
        }
        if (m_messageDelivered || all)
            m_state = STATE_START_ROUND;
        break;
    }
    // Back to the menus. Nothing here sets this state.
    case STATE_LEAVE:
        g_game.LeaveFor(&g_frontEnd);
        g_frontEndFlow.SetState(kMenuStateLoading, 0);
        break;
    // Start the event again; this mode has nothing more to do until then.
    case STATE_START_ROUND:
        g_netSession.PrepareSyncTime();
        g_frontEndShared.CloseScreen();
        g_netSession.ResetForNewEvent();
        g_netSession.ClearPendingMessages(false);
        g_eventRequest.Start();
        m_state = STATE_OVER;
        break;
    }
}

// FUNCTION: 0x000281c0
void COnlineJointCrashMode::Release()
{
    m_state = 0;
    RwXbSetRenderState(0x7F, 0x80000001);
    g_frameTimerMode = 1;       // TIMERMODE_CATCH_UP (cg1/frametimer.h)
    g_raceClockHeld = false;
    if (!g_waitsForTrack && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    Construct();
}

// FUNCTION: 0x00028240
void COnlineStateMode::Destruct()
{
    m_state = 0;
    Construct();
}

// FUNCTION: 0x00028250
void CB3OnlineCompCrashLogic::OnIntroFinished()
{
    LeaveMode();
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        if (g_netSession.m_players[i])
            g_netSession.m_players[i]->ClearPendingMessages();
    }
    g_netSession.ResetResults();
    m_state = MODE_STATE_RACING;
    m_numRoundsPlayed++;
}

// The status bits 1, 2 and 4 are those of every online mode (COnlineRaceMode's version, onlinemode.cpp). 8: the other player has all
// results; 0x10: the owner's order for the next round. Nothing in the game sends 0x20.
// FUNCTION: 0x000282a0
void CB3OnlineCompCrashLogic::SetGameModeStatusMessageArrived(int playerId, unsigned char status)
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
    if (status & 8)
        m_guestsReady = true;
    if (status & 0x10)
        m_restartOrdered = true;
    if (status & 0x20)
        m_crashResultsSent = true;
}

// FUNCTION: 0x000282f0
void CB3OnlineCompCrashLogic::SetGameModeStatusMessageDelivered(unsigned short, int)
{
    m_messageDelivered = true;
}

// FUNCTION: 0x00028300
void CB3OnlineCompCrashLogic::LeaveLobby()
{
    m_numRoundsPlayed = 0;
    m_totalScore = 0;
    ResetState();
}

// FUNCTION: 0x00028310
// True when this console may order the next round or, after the last one, take everybody back to the lobby: it is in an online game,
// the host or the game's owner, and either all rounds are played, or it is at the results as the owner, or the next round is being
// ordered or started.
bool CB3OnlineCompCrashLogic::AllowRestartButton()
{
    if (LobbyIface().AmIInGame() || g_modeOnlineStage) {
        if (IsSessionHost(&LobbyIface())) {
            if (GetNumRoundsPlayed() >= g_game.current->GetNumLaps())
                return true;
            if (m_state >= STATE_RESULTS_OWNER && (m_state <= STATE_WAIT_ORDER_SENT || m_state == STATE_START_ROUND))
                return true;
        }
    }
    return false;
}

// FUNCTION: 0x000283a0
void CB3OnlineCompCrashLogic::OnGameOwnerChanged(int, int newOwner)
{
    switch (m_state) {
    case MODE_STATE_WAIT_INIT_HOST:
        m_state = MODE_STATE_WAIT_INIT_CLIENT;
        break;
    case MODE_STATE_WAIT_INIT_CLIENT:
        if (g_netSession.IsGameOwner())
            m_state = MODE_STATE_WAIT_INIT_HOST;
        break;
    case STATE_RESULTS_OWNER:
        m_state = STATE_RESULTS_GUEST;
        break;
    case STATE_RESULTS_GUEST:
        if (g_netSession.IsGameOwner())
            m_state = STATE_RESULTS_OWNER;
        break;
    default:
        break;
    }
    m_helloSent = false;
    if (newOwner != m_statusPlayer)
        m_statusArrived = false;
}

// FUNCTION: 0x00028440
// Slot 63. This mode never gets into that state, so always false.
bool CB3OnlineCompCrashLogic::IsAftermathPlaying()
{
    if (m_state == STATE_AFTERMATH)
        return true;
    return false;
}
