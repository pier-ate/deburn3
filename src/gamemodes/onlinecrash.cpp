// The co-operative online crash mode, Team Crush (CB3OnlineCoOpCrashLogic), like the competitive one in onlinecrashtour.cpp but without
// counting rounds.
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
#include "net/sessionhost.h"         // IsSessionHost
#include "gamemodes/modec.h"
#include "game/b3game.h"
#include "audio/musicplayer.h"
#include "app/racetask.h"
#include "frontend/online/lobbypage.h"
#include "game/racers.h"
#include "game/eventrequest.h"
#include "gamemodes/gamemode.h"
#include "core/rdataconst.h"
#include "gamemodes/racestats.h"

// The accept button of the active online player counts as released: on entry to state 7. The same in 0x27DE0 and 0x2B690.
static __forceinline void ClearOnlinePadShort()
{
    g_onlinePlayers[g_onlineActivePlayer].menu.rep[kMenuAccept].held = 0;
}

// FUNCTION: 0x00028450
bool CB3OnlineCoOpCrashLogic::Prepare()
{
    m_hudWasHidden = false;
    m_clearUpRequested = false;
    m_clearUpRequested2 = false;
    m_guestsReady = false;
    m_restartOrdered = false;
    m_state = 1;
    RwXbSetRenderState(0x7F, 0x80000001);
    g_frameTimerMode = 2;
    g_crashSceneActive = true;
    m_crashResultsSent = false;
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

// FUNCTION: 0x000284e0
// The mode's state machine (per frame). 0 to 6 are those of CB3OnlineCompCrashLogic::Update (onlinecrashtour.cpp), 6 the run.
// Then: 7 send my result, 8 wait for everybody's, 10 the results are up: the owner's Continue orders the next start, 11 wait
// until the order has arrived, 12 start again, 13 over. The loops' player count `n` must stay read once.
void CB3OnlineCoOpCrashLogic::Update()
{
    g_netSession.UpdateHostKeepAlive(0);
    if (m_state == 13)
        return;
    if (m_guestsReady)
        m_state = 12;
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
            m_crashResultsSent = true;
            m_state = 8;
        }
        break;
    case 8:
        if (UpdateSyncResults())
            m_state = 10;
        break;
    case 10:
        if (g_netSession.IsGameOwner() && m_secondContinuePressed) {
            int n = g_netSession.m_numPlayers;
            for (int i = 0; i < n; i++) {
                CNetPlayer *p = g_netSession.m_players[i];
                if (p)
                    ((CNetMsgGameModeStatus *)&p->m_modeMsg)->Post(8);
            }
            m_state = 11;
        }
        break;
    case 11: {
        int n = g_netSession.m_numPlayers;
        bool all = true;
        for (int i = 0; i < n; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && !p->m_dropped)
                all = false;
        }
        if (m_restartOrdered || all)
            m_state = 12;
        break;
    }
    case 12:
        g_netSession.PrepareSyncTime();
        g_feFade.CloseScreen();
        g_netSession.ResetNetworkTime();
        g_netSession.ClearPendingMessages(false);
        g_eventRequest.Start();
        m_state = 13;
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
    g_netSession.ResetSlots();
    m_state = 6;
}

// FUNCTION: 0x000287f0
// Notes which local player's crash has ended.
bool CModeCStates::ClearUpCrash(int racerIndex)
{
    int i = 0;
    CLocalSlot *a = i < g_localCountA ? &g_localSlotA + i : 0;
    CLocalSlot *b = i < g_localCountB ? &g_localSlotB + i : 0;
    if (a->m_id == racerIndex)
        m_clearUpRequested = true;
    if (b->m_id == racerIndex)
        m_clearUpRequested2 = true;
    return false;
}

// FUNCTION: 0x00028840
void CB3OnlineCoOpCrashLogic::SetGameModeStatusMessageDelivered(unsigned short, int)
{
    m_restartOrdered = true;
}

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

// FUNCTION: 0x000288a0
bool CB3OnlineCoOpCrashLogic::AllowRestartButton()
{
    if (LobbyIface().IsConnected() || g_modeOnlineStage) {
        if (IsSessionHost(&LobbyIface()) && m_state >= 10 && m_state <= 12)
            return true;
    }
    return false;
}

// FUNCTION: 0x00028900
// Of the three online crash modes: every racer has 30 seconds; the base's is 0x241E0.
void CModeCRacing::OnWorldPrepared()
{
    for (int i = 0; i < g_raceState.numRacers; i++)
        g_raceState.racers[i]->progress.timeLimit = krStartCountdown;
    CB3StageLogic::OnWorldPrepared();
}

// Slot 63. This mode never gets into state 9, so always false.
// FUNCTION: 0x00028940
bool CB3OnlineCoOpCrashLogic::IsAftermathPlaying()
{
    if (m_state == 9)
        return true;
    return false;
}
