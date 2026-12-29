// The co-operative online crash mode, Team Crush (CB3OnlineCoOpCrashLogic): two players crash at the same time for one common score. Like
// the competitive one in onlinecompcrash.cpp, but it can be played again without end: no rounds are counted. Also two functions that
// the online crash modes share: ClearUpCrash and OnWorldPrepared.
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

const float krCrashTimeLimit = 30.0f;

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
#include "net/sessionhost.h"         // IsSessionHost
#include "gamemodes/onlinemodeglobals.h"
#include "game/b3game.h"
#include "audio/musicplayer.h"
#include "app/racetask.h"
#include "frontend/online/lobbypage.h"
#include "game/racers.h"
#include "game/eventrequest.h"
#include "gamemodes/gamemode.h"
#include "core/rdataconst.h"
#include "gamemodes/racestats.h"

// Marks the accept button of player 1's pad as not held when the result is sent, probably meant to keep a press during the crash from
// counting as Continue. It changes nothing: the button has no auto-repeat, and a new press needs it to be up first (CPadRepeat, game/input.h).
// The same in 0x27DE0 and 0x2B690.
static __forceinline void ReleaseAcceptButton()
{
    g_pads[g_padOfPlayer1].menu.rep[kMenuAccept].held = 0;
}

// FUNCTION: 0x00028450
bool CB3OnlineCoOpCrashLogic::Prepare()
{
    m_crashBegan = false;
    m_ownCrashEnded = false;
    m_otherCrashEnded = false;
    m_guestsReady = false;
    m_restartOrdered = false;
    m_state = MODE_STATE_LAUNCH;
    RwXbSetRenderState(0x7F, 0x80000001);       // D3DRS_PRESENTATIONINTERVAL: wait for the refresh, but show a late picture at once
    g_frameTimerMode = 2;                       // TIMERMODE_KEEP_TIME (cg1/frametimer.h)
    g_crashSceneActive = true;
    m_crashResultsSent = false;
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

// FUNCTION: 0x000284e0
// The mode's state machine (per frame): up to the run as in CB3OnlineCompCrashLogic::Update (onlinecompcrash.cpp), then the
// results; the owner's Continue orders the next start. The loops' player count `n` must stay read once.
// The flags it shares with the competitive mode mean something else here: m_guestsReady is the owner's order for the next start,
// which has arrived; m_restartOrdered tells the owner that a status message of his was delivered. m_crashBegan is set when the
// player's crash begins, m_ownCrashEnded when it has ended (both modes).
void CB3OnlineCoOpCrashLogic::Update()
{
    g_netSession.UpdateHostKeepAlive(0);
    if (m_state == STATE_OVER)
        return;
    // The owner's order goes before everything else.
    if (m_guestsReady)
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
    // The run. It is over for the player when his crash has ended, or when he has not crashed in time.
    case MODE_STATE_RACING:
        g_musicPlayer.SetModeOol(MUSICMODE_RACE);
        if (m_crashBegan) {
            if (m_ownCrashEnded)
                g_raceState.racerPool[0].Retire(FINISH_CRASHED);
        } else if (g_player1Crashing) {
            m_crashBegan = true;
        }
        if (UpdateRacing()) {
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
    // Send the own result, then wait for the other player's.
    case STATE_SEND_RESULT:
        ReleaseAcceptButton();
        if (UpdateSendResults()) {
            m_crashResultsSent = true;
            m_state = STATE_WAIT_RESULTS;
        }
        break;
    case STATE_WAIT_RESULTS:
        if (UpdateSyncResults())
            m_state = STATE_RESULTS;
        break;
    // The results are up. The owner's Continue on the second page sends the order for the next start (status 8); his own start waits
    // until a status message of his was delivered, or until nobody else is there any more (`all`). The other player stays in
    // STATE_RESULTS until the order comes.
    case STATE_RESULTS:
        if (g_netSession.IsGameOwner() && m_secondContinuePressed) {
            int n = g_netSession.m_numPlayers;
            for (int i = 0; i < n; i++) {
                CNetPlayer *p = g_netSession.m_players[i];
                if (p)
                    ((CNetMsgGameModeStatus *)&p->m_modeMsg)->Post(8);
            }
            m_state = STATE_WAIT_ORDER_SENT;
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
        if (m_restartOrdered || all)
            m_state = STATE_START_ROUND;
        break;
    }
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

// FUNCTION: 0x000287a0
void CB3OnlineCoOpCrashLogic::OnIntroFinished()
{
    LeaveMode();
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        if (g_netSession.m_players[i])
            g_netSession.m_players[i]->ClearPendingMessages();
    }
    g_netSession.ResetResults();
    m_state = MODE_STATE_RACING;
}

// FUNCTION: 0x000287f0
// A racer's crash has ended (ClearCrashingBodies in vehicle/entitytable.cpp): notes whether it was the player of this console
// (m_ownCrashEnded, which ends his run) or the other one (m_otherCrashEnded, no reader found). g_firstNetworkCar is, in spite of its
// name, the first network player's car. The answer false leaves the wrecks lying in the crash.
// GAME BUG (0x287F0, kept for matching): without such a car the pointer is 0 and is read all the same.
bool COnlineJointCrashMode::ClearUpCrash(int racerIndex)
{
    int i = 0;
    CPlayerCarView *ownCar = i < g_numPlayers ? &g_firstPlayerCar + i : 0;
    CPlayerCarView *otherCar = i < g_numNetworkCars ? &g_firstNetworkCar + i : 0;
    if (ownCar->m_racerIndex == racerIndex)
        m_ownCrashEnded = true;
    if (otherCar->m_racerIndex == racerIndex)
        m_otherCrashEnded = true;
    return false;
}

// FUNCTION: 0x00028840
void CB3OnlineCoOpCrashLogic::SetGameModeStatusMessageDelivered(unsigned short, int)
{
    m_restartOrdered = true;
}

// The status bits 1, 2 and 4 are those of every online mode (COnlineRaceMode's version, onlinemode.cpp). 8: the owner's order for the
// next start. Nobody sends 0x10 in this mode, and nothing here reads what it sets.
// FUNCTION: 0x00028850
void CB3OnlineCoOpCrashLogic::SetGameModeStatusMessageArrived(int playerId, unsigned char status)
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
        m_messageDelivered = true;
}

// FUNCTION: 0x00028890
void CB3OnlineCoOpCrashLogic::LeaveLobby()
{
    m_numRoundsPlayed = 0;
    ResetState();
}

// True when this console may order the next start: it is in an online game, the host or the game's owner, and at the results or
// already on the way to the next start. There is no last round, so it stays true however often the event was played.
// FUNCTION: 0x000288a0
bool CB3OnlineCoOpCrashLogic::AllowRestartButton()
{
    if (LobbyIface().AmIInGame() || g_modeOnlineStage) {
        if (IsSessionHost(&LobbyIface()) && m_state >= STATE_RESULTS && m_state <= STATE_START_ROUND)
            return true;
    }
    return false;
}

// FUNCTION: 0x00028900
// Of the three online crash modes: a racer who has not crashed after 30 seconds is out (FINISH_OUT, ScoreUpdate in score/score.cpp).
// The rest is the base's, 0x241E0.
void COnlineCrashMode::OnWorldPrepared()
{
    for (int i = 0; i < g_raceState.numRacers; i++)
        g_raceState.racers[i]->progress.timeLimit = krCrashTimeLimit;
    CB3StageLogic::OnWorldPrepared();
}

// Slot 63. This mode never gets into that state, so always false.
// FUNCTION: 0x00028940
bool CB3OnlineCoOpCrashLogic::IsAftermathPlaying()
{
    if (m_state == STATE_AFTERMATH)
        return true;
    return false;
}
