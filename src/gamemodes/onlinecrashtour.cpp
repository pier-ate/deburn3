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
#include "gamemodes/modec.h"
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
static const CgsID kFrontEndReturnState2 = 0x94413FA737AAA797ui64;

// The accept button of the active online player counts as released: on entry to the "front end ready" state of the online state
// machines.
static __forceinline void ClearOnlinePadShort()
{
    g_onlinePlayers[g_onlineActivePlayer].menu.rep[kMenuAccept].held = 0;
}

// FUNCTION: 0x00027d20
// Closes the front end's current screen, if one is up.
bool CFeFade::CloseScreen()
{
    if (m_screen) {
        Reset();
        return true;
    }
    return false;
}

// FUNCTION: 0x00027d40
void CModeCRun::Construct()
{
    m_state = 0;
    ResetState();
}

// FUNCTION: 0x00027d50
// The mode starts: clears the per-race flags, enters state 1 and tells player flow 0 (0xF).
bool CB3OnlineCompCrashLogic::Prepare()
{
    m_clearUpRequested = false;
    m_clearUpRequested2 = false;
    m_hudWasHidden = false;
    m_guestsReady = false;
    m_restartOrdered = false;
    m_messageDelivered = false;
    m_state = 1;
    RwXbSetRenderState(0x7F, 0x80000001);
    g_frameTimerMode = 2;
    g_crashSceneActive = true;
    m_resultsSent = false;
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(0xF, 0);
    m_crashNode[0] = 0;
    m_crashNode[1] = 0;
    m_statusArrived = false;
    m_quitRequested = false;
    m_worldPrepared = true;
    m_statusPlayer = -1;
    return true;
}

// FUNCTION: 0x00027de0
// The mode's state machine (per frame). Before the run: 0 start, 1 load the track, 2 start the clock synchronisation,
// 3 (owner of the game) or 4 (the others) agree on the start time, 5 wait for it. 6 is the run. After it: 7 send my result,
// 9 wait for everybody's, 10 tell the others that I have them all, 11 wait until they do, 12 (owner) the results are up:
// Continue orders the next round if one is left, 14 the others wait for that order, 13 wait until the order has arrived,
// 15 start the round, 17 over. 16 leaves for the menus. In 5, OnIntroFinished leads on to 6.
// The loops' player count `n` must stay read once.
void CB3OnlineCompCrashLogic::Update()
{
    g_netSession.UpdateHostKeepAlive(0);
    if (m_state == 17)
        return;
    if (m_restartOrdered)
        m_state = 15;
    switch (m_state) {
    case 0:
        m_state = 1;
        break;
    case 1:
        g_musicPlayer.SetModeOol(4);
        if (UpdateLaunch(true, true))
            m_state = 2;
        break;
    case 2:
        if (UpdateStartWait()) {
            BeginCountdownSync();
            m_state = g_netSession.IsGameOwner() ? 3 : 4;
        }
        break;
    case 3:
        if (UpdateWaitInitCountdownHost(this))
            m_state = 5;
        break;
    case 4:
        if (UpdateWaitInitCountdownClient(this))
            m_state = 5;
        break;
    case 5:
        UpdateWaitCountdown();
        break;
    case 6:
        g_musicPlayer.SetModeOol(5);
        if (m_hudWasHidden) {
            if (m_clearUpRequested)
                g_raceState.racerPool[0].Retire(FINISH_CRASHED);
        } else if (g_player1Crashing) {
            m_hudWasHidden = true;
        }
        if (UpdateRacing()) {
            if (!g_replayPlaying) {
                int out;
                GetGameModeScore(g_netSession.m_localPlayerId, (const CB3FinishedScore *)&g_localFinishedScore, &out);
                IncrementTotalScore(out);
            }
            if (g_localFinishState == 1) {
                CStateMachine &flow = g_playerFlows[0];
                flow.Notify(0x12, 0);
                g_raceState.racerPool[0].progress.watching = true;
            }
            ReturnToFrontEndIfNeeded();
            m_state = 7;
        } else {
            QuitIfRequested();
        }
        break;
    case 7:
        ClearOnlinePadShort();
        if (UpdateSendResults()) {
            m_resultsSent = true;
            m_state = 9;
        }
        break;
    case 9:
        if (UpdateSyncResults())
            m_state = 10;
        break;
    case 10: {
        int n = g_netSession.m_numPlayers;
        for (int i = 0; i < n; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p)
                ((CNetMsgGameModeStatus *)&p->m_modeMsg)->Post(8);
        }
        m_state = 11;
        break;
    }
    case 11: {
        int n = g_netSession.m_numPlayers;
        bool all = true;
        for (int i = 0; i < n; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && !p->m_dropped)
                all = false;
        }
        if (m_guestsReady || all)
            m_state = g_netSession.IsGameOwner() ? 12 : 14;
        break;
    }
    case 12:
        if (m_secondContinuePressed) {
            CStageBase *cur = g_game.current;   // must stay read before the GetNumRoundsPlayed call
            int lap = GetNumRoundsPlayed();
            if (lap < cur->GetNumLaps()) {
                int n = g_netSession.m_numPlayers;
                for (int i = 0; i < n; i++) {
                    CNetPlayer *p = g_netSession.m_players[i];
                    if (p)
                        ((CNetMsgGameModeStatus *)&p->m_modeMsg)->Post(0x10);
                }
                m_state = 13;
            }
        }
        break;
    case 13: {
        int n = g_netSession.m_numPlayers;
        bool all = true;
        for (int i = 0; i < n; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && !p->m_dropped)
                all = false;
        }
        if (m_messageDelivered || all)
            m_state = 15;
        break;
    }
    case 16:
        g_game.LeaveFor(&g_frontEnd);
        g_frontEndFlow.SetState(kFrontEndReturnState2, 0);
        break;
    case 15:
        g_netSession.PrepareSyncTime();
        g_feFade.CloseScreen();
        g_netSession.ResetNetworkTime();
        g_netSession.ClearPendingMessages(false);
        g_eventRequest.Start();
        m_state = 17;
        break;
    }
}

// FUNCTION: 0x000281c0
void CModeCStates::Release()
{
    m_state = 0;
    RwXbSetRenderState(0x7F, 0x80000001);
    g_frameTimerMode = 1;
    g_raceClockHeld = false;
    if (!g_waitsForTrack && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    Construct();
}

// FUNCTION: 0x00028240
void CModeCRun::Destruct()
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
    g_netSession.ResetSlots();
    m_state = 6;
    m_numRoundsPlayed++;
}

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
// True when this console may start the next round or a new game: it is online, the host or the game's owner, and either all
// rounds are played or the next one is being ordered (states 12, 13, 15).
bool CB3OnlineCompCrashLogic::AllowRestartButton()
{
    if (LobbyIface().IsConnected() || g_modeOnlineStage) {
        if (IsSessionHost(&LobbyIface())) {
            if (GetNumRoundsPlayed() >= g_game.current->GetNumLaps())
                return true;
            if (m_state >= 12 && (m_state <= 13 || m_state == 15))
                return true;
        }
    }
    return false;
}

// FUNCTION: 0x000283a0
void CB3OnlineCompCrashLogic::OnGameOwnerChanged(int, int newOwner)
{
    switch (m_state) {
    case 3:
        m_state = 4;
        break;
    case 4:
        if (g_netSession.IsGameOwner())
            m_state = 3;
        break;
    case 12:
        m_state = 14;
        break;
    case 14:
        if (g_netSession.IsGameOwner())
            m_state = 12;
        break;
    default:
        break;
    }
    m_helloSent = false;
    if (newOwner != m_statusPlayer)
        m_statusArrived = false;
}

// FUNCTION: 0x00028440
// Slot 63. This mode never gets into state 8, so always false.
bool CB3OnlineCompCrashLogic::IsAftermathPlaying()
{
    if (m_state == 8)
        return true;
    return false;
}
