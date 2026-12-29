// The online race as a task of the program (CB3OnlineStage, vtable 0x3A9E5C). include/app/racetask.h describes the class.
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
#include "core/conv.h"
#include "core/rdataconst.h"
#include "net/sessionhost.h"         // IsSessionHost
#include "core/defs.h"
#include "core/maths.h"
#include "app/racetask.h"
#include "app/appstate.h"
#include "hud/hudwidget.h"
#include "render/graphicsmgr.h"
#include "cg1/viewcamera.h"
#include "app/feloader.h"
#include "net/netsession.h"
#include "audio/soundmgr.h"
#include "cg1/netclock.h"
#include "frontend/online/onlinefe.h"
#include <stdio.h>
#include "cg1/fenode.h"
#include "cg1/unicode.h"
#include "core/vec4.h"
#include "frontend/feicons.h"
#include "world/entitymgr.h"
#include "frontend/menuflow.h"
#include "gamemodes/onlinemodeglobals.h"
#include "gamemodes/memorymanagerxbox.h"

// The cars that the other consoles drive, behind g_raceState.aiDrivers. Prepare below links each to its net player. The full type is
// SEntNetworkRacer (world/entitylayout.h); `m_player` is its m_player, no AI driver.
struct CNetRaceCar
{
    char  pad[0x1A98];
    void *m_player;                           // +0x1A98 the CNetPlayer who drives it
    char  pad1a9c[0x1AB0 - 0x1A9C];
};
#define g_netRaceCars IN_OBJECT(g_world, 0x13bdc0, CNetRaceCar (*)[])  // 0x0074A7C0
#include "cg1/wstring.h"
#include "core/textbank.h"
#include <math.h>

// FUNCTION: 0x0001a8f0 ?GetPlayerCar@CCarMgr@@
HEADER_INLINE(CVehicle *CCarMgr::GetPlayerCar(int player))

// FUNCTION: 0x0001a910
void CB3OnlineStage::Construct()
{
    reset = true;
    mode = 0;
    owner = 0;
    step = LOADSTEP_BEGIN;
}

// FUNCTION: 0x0001a930 ?Prepare@CB3OnlineStage@@UAE_NXZ
// Sets an online race up, all steps in one call (after Release it begins again; 3 to 5 have nothing to do, STEP_VIEW to 23 only the
// end part): link the other players to their cars, sort all by id, tell the friends that the player is in a race, start to match the
// consoles' clocks, then what CB3OnePlayerStage::Prepare does. False for the first two frames, as there. After the
// race the menus begin with the autosave. g_player1LastInputTime: when the player last pressed something.
// The `started` flag, the empty steps and the `goto` must stay.
bool CB3OnlineStage::Prepare()
{
    bool started = false;
    if (g_memoryManager.m_modeHold <= 0) {
        if (g_memoryManager.mode != MEMMODE_RACE)
            g_memoryManager.mode = MEMMODE_RACE;
        if (!CStageBase::Prepare())
            return false;
        started = true;
    }
    if (!started)
        return false;
    switch (step) {
    case LOADSTEP_BEGIN:
    case LOADSTEP_RELEASED: {
        g_menuFlow.m_onlineLoginToLobby.m_uploadResults = true;
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = true;
        g_initialMenuState = kMenuStateAutoSave;
        g_onlineStage = true;
        g_onlineMenus = false;
        // The place of the player at this console is empty in m_players (LobbyPlayerCallback, net/netsession.cpp) and has no car among
        // these: the players after it take the car before theirs.
        bool gapPassed = false;
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *player = g_netSession.m_players[i];
            if (!player) {
                g_netSession.m_active = true;
                gapPassed = true;
            } else {
                CNetRaceCar *slot = &g_netRaceCars[i];
                CNetRaceCar *car = gapPassed ? slot - 1 : slot;
                if (g_game.current->mode->GetOnlineGameModeType() != ONLINETYPE_CRASH_TURNS) {
                    player->m_race = (CNetRaceState *)car;
                    car->m_player = player;
                }
            }
        }
        g_netSession.SortPlayerIds();
        step = STEP_CLEAR;
    }
    case STEP_CLEAR:
        m_1c8 = 0;
        step = 3;
    case 3:
        step = 4;
    case 4:
        step = 5;
    case 5:
        step = STEP_TELL_FRIENDS;
    case STEP_TELL_FRIENDS:
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            if (g_netSession.m_players[i])
                g_netSession.m_players[i]->m_inGame = 1;
        }
        if (g_buddyClient.m_state != BUDDYSTATE_HIDDEN) {
            g_buddyClient.m_state = BUDDYSTATE_IN_RACE;
            BuddyApiPresenceDiff(g_buddyClient.m_ref, g_buddyClient.m_statusOtherGame, g_buddyClient.m_statusLanguage);
            BuddyApiPresence(g_buddyClient.m_ref, BUDDYSTATE_IN_RACE, g_buddyClient.m_hasHeadset, g_buddyClient.m_statusSameGame, 0);
        }
        step = STEP_VIEW;
        g_sessionClock = 0.0f;
        goto dflt;
    case STEP_VIEW: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15:
    case 16: case 17: case 18: case 19: case 20: case 21: case 22: case 23:
        goto dflt;
    default:
    dflt:
        g_netSession.PrepareSyncTime();
        g_racePad = &g_game.input.pads[g_game.input.padOfPlayer[g_raceLocalPlayer]];
        g_player1Active = true;
        g_player1LastInputTime = g_audioTime;
        g_player2Active = false;
        g_graphicsManager.SetView(0);
        int hudLayout = mode->GetHUDType();
        g_hudManager.players[0].rectMin.x = kThirty;
        g_hudManager.players[0].rectMin.y = 22.0f;
        g_hudManager.players[0].rectMax.x = g_hudSafeRight;
        g_hudManager.players[0].rectMax.y = g_hudSafeBottom;
        g_hudManager.numViews = 1;
        g_audioNumPlayers = 1;
        g_hudManager.hudLayout = hudLayout;
        g_hudManager.players[1].rectMin.x = 0.0f;
        g_hudManager.players[1].rectMin.y = 0.0f;
        g_hudManager.players[1].rectMax.x = 0.0f;
        g_hudManager.players[1].rectMax.y = 0.0f;
        step = LOADSTEP_READY;
        return true;
    }
}

// FUNCTION: 0x0001ac30
// One step of the race. There is no replay: at the end it goes back to the menus. While the player crashes the game asks for 30
// pictures a second (g_halfRateRequest), but not in Team Crush and Double Impact. The cameras (g_app.camerasRun: the picture is not held)
// come last.
void CB3OnlineStage::Update()
{
    if (g_app.running) {
        if (mode)
            mode->Update();
        if (owner)
            owner->Update();
        if (mode->HasStageFinished() && g_game.mode == GAMESTATE_RUN) {
            g_game.nextTask = &g_frontEnd;
            g_game.state = GAMESTATE_LEAVE_STAGE;
        }
        g_hudManager.Update(g_timeStep);
        if (mode != (CB3StageLogic *)g_onlineCoOpCrash && mode != (CB3StageLogic *)g_onlineCompCrash) {
            if (g_player1Crashing) {
                if (!g_halfRateOn)
                    g_halfRateRequest = true;
            } else if (g_halfRateOn) {
                g_halfRateRequest = false;
            }
        }
    }
    if (g_app.camerasRun)
        mode->UpdateCameras();
}

// FUNCTION: 0x0001ad00
// Draws one frame of the race: the world, then the HUD and the race messages unless a screen of the front end is open.
void CB3OnlineStage::Render()
{
    CONV_ALIGN_NEED();
    CViewCamera *camera = &g_viewCamera;
    camera->Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    UpdateBoostEffects(g_raceState.racerPool, camera, &g_boostEffectView);
    g_world.RenderOneView();
    g_graphicsManager.StartView(0);
    if (g_player1Crashing) {
        if (!g_frontEndShared.m_screen && !g_replayPlaying)
            g_hudManager.Render();
    } else if (!g_frontEndShared.m_screen) {
        if (!g_replayPlaying)
            g_hudManager.Render();
        Begin2D();
        HudFlush(0);
        DrawRaceMessages(g_raceState.racerPool);
        if (g_2dBatchCount > 0)
            Flush2D();
        End2D();
    }
    RwCameraEndUpdate(g_graphicsManager.m_currentView->m_camera);
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentBlurView = 0;
}

// FUNCTION: 0x0001adf0 ?Release@CB3OnlineStage@@UAEXXZ
// The race is left: stops the messages that match the clocks (the host has a pair for each player, the others one), marks all players
// as not racing and tells the friends that the player is back online.
void CB3OnlineStage::Release()
{
    reset = true;
    if (owner)
        owner->Release();
    if (mode)
        mode->Release();
    CLobbyClient *lobby = &g_netSession.m_lobby;
    CNetMsgPairTable *pairTable = (CNetMsgPairTable *)g_netSession.m_clockPairTable;
    SNetMsgPair *pair = (SNetMsgPair *)g_netSession.m_clockPair;
    if ((lobby->AmIInGame() || g_onlineStage) && IsSessionHost(lobby))
        pairTable->UnregisterAll();
    else
        pair->Unregister();
    float now = g_audioTime;
    g_onlineStage = false;
    g_onlineMenus = true;
    g_player1Active = true;
    g_player1LastInputTime = now;
    g_player2Active = true;
    g_player2LastInputTime = now;
    // Must step from flag to flag, with the addresses compared as signed numbers.
    for (char *p = (char *)&g_netSession.m_playerPool[0].m_inGame; (int)p < (int)&g_netSession.m_playerPool[NET_MAX_PLAYERS].m_inGame;
         p += sizeof(CNetPlayer))
        *p = 0;
    step = LOADSTEP_RELEASED;
    g_frameTimerMode = TIMERMODE_CATCH_UP;
    FeBuddySendPresence(&g_buddyClient);
    g_memoryManager.m_modeHold = 2;
}

// FUNCTION: 0x0001af20
void CB3OnlineStage::Destruct()
{
    step = LOADSTEP_DESTROYED;
}

// FUNCTION: 0x0001af30 ?GetNumLaps@CB3OnlineStage@@UAEHXZ
// The laps, or in the crash modes the rounds, that were agreed in the lobby.
int CB3OnlineStage::GetNumLaps() { return m_lapCount; }
