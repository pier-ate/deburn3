// C_vt_003A9E5C: the game's source file of row 14 of config/xcu/header_profiles.csv. Part of worldtime.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "net/sessionhost.h"         // IsSessionHost (esc41)
#include "core/defs.h"
#include "core/maths.h"
#include "app/racetask.h"
#include "app/appstate.h"
#include "hud/hudwidget.h"
#include "render/graphicsmgr.h"
#include "cg1/viewcamera.h"
#include "app/feloader.h"
#include "net/netsession_min.h"
#include "audio/soundmgr.h"
#include "cg1/netclock.h"
#include "frontend/online/onlinefe.h"
#include <stdio.h>
#include "cg1/fenode.h"
#include "cg1/unicode.h"
#include "core/vec4.h"
#include "frontend/feicons.h"
#include "debug/entitymgr.h"
#include "frontend/menuflow.h"
#include "gamemodes/modec.h"
#include "gamemodes/statustable_aae48.h"

// The racers the online start-up links to the net players: CPlayerCar-sized objects (0x1AB0 bytes)
// at 0x0074A7C0 (the storage after g_raceState.aiDrivers, which the front-end calls g_feShowCars[5]).
struct CNetRaceCar
{
    char  pad[0x1A98];
    void *ai;                           // +0x1A98 (back link to the net player)
    char  pad1a9c[0x1AB0 - 0x1A9C];
};
#define g_netRaceCars IN_OBJECT(g_world, 0x13bdc0, CNetRaceCar (*)[])  // 0x0074A7C0
#include "cg1/wstring.h"
#include "core/textbank.h"
#include <math.h>

// FUNCTION: 0x0001a8f0 ?GetPlayerCar@CCarMgr@@
HEADER_INLINE(CPlayerCar *CCarMgr::GetPlayerCar(int player))

// FUNCTION: 0x0001a910
void CB3OnlineStage::Reset()
{
    reset = true;
    mode = 0;
    owner = 0;
    step = 1;
}

// FUNCTION: 0x0001a930 ?Start@CB3OnlineStage@@UAE_NXZ (matched: `bool started` flag like CB3OnePlayerStage::Start, case 24 shares case 1, cases 7..23 and default `goto dflt`, the buddy login written out in case 6, m_174 stored after g_40E128)
// Start-up state machine (step 1..6 fall through one another, anything else finishes): link the
// net players to cars, sort the players, log the buddy client in, then the race view set-up of
// CB3OnePlayerStage::Start.
bool CB3OnlineStage::Start()
{
    bool started = false;
    if (g_statusTable.m_modeHold <= 0) {
        if (g_statusTable.mode != 1)
            g_statusTable.mode = 1;
        if (!CTaskLink::Start())
            return false;
        started = true;
    }
    if (!started)
        return false;
    switch (step) {
    case 1:
    case 24: {
        g_menuFlow.m_state630.m_81 = true;
        g_menuFlow.m_state630.m_82 = true;
        g_raceMusicId = 0x94413E09C8514CA1ui64;
        g_fe_5A3759 = true;
        g_fe_5A375A = false;
        bool noHost = false;
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *player = g_netSession.m_players[i];
            if (!player) {
                g_netSession.m_active = true;
                noHost = true;
            } else {
                CNetRaceCar *slot = &g_netRaceCars[i];
                CNetRaceCar *car = noHost ? slot - 1 : slot;
                if (((CTaskLink *)g_game.current)->mode->ReplayType() != 3) {
                    player->m_race = (CNetRaceState *)car;
                    car->ai = player;
                }
            }
        }
        g_netSession.SortPlayerIds();
        step = 2;
    }
    case 2:
        *(int *)((char *)this + 0x1C8) = 0;
        step = 3;
    case 3:
        step = 4;
    case 4:
        step = 5;
    case 5:
        step = 6;
    case 6:
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            if (g_netSession.m_players[i])
                g_netSession.m_players[i]->m_5D4 = 1;
        }
        if (g_buddyClient.m_state != BUDDYSTATE_6) {
            g_buddyClient.m_state = (EBuddyState)5;
            BuddyApiLogin(g_buddyClient.m_ref, g_buddyClient.m_password, g_buddyClient.m_locale);
            BuddyApiPresence(g_buddyClient.m_ref, 5, g_buddyClient.m_presence, g_buddyClient.m_user, 0);
        }
        step = 7;
        g_5A3718 = 0.0f;
        goto dflt;
    case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15:
    case 16: case 17: case 18: case 19: case 20: case 21: case 22: case 23:
        goto dflt;
    default:
    dflt:
        g_netSession.Func_FCB90();
        g_racePad = &g_game.input.pads[g_game.input.padOfPlayer[g_raceLocalPlayer]];
        g_raceViewReset = true;
        g_raceStartTime = g_audioTime;
        g_raceViewFlag = false;
        g_graphicsManager.SetView(0);
        int hudLayout = mode->HudLayout();
        g_hudManager.players[0].rectMin.x = g_k3A7964;
        g_hudManager.players[0].rectMin.y = 22.0f;
        g_hudManager.players[0].rectMax.x = g_hudSafeRight;
        g_hudManager.players[0].rectMax.y = g_hudSafeBottom;
        g_hudManager.layoutMode = 1;
        g_40E128 = 1;
        g_hudManager.m_174 = hudLayout;
        g_hudManager.players[1].rectMin.x = 0.0f;
        g_hudManager.players[1].rectMin.y = 0.0f;
        g_hudManager.players[1].rectMax.x = 0.0f;
        g_hudManager.players[1].rectMax.y = 0.0f;
        step = 0x17;
        return true;
    }
}

// FUNCTION: 0x0001ac30
void CB3OnlineStage::Update()
{
    if (g_app.paused) {
        if (mode)
            mode->Update();
        if (owner)
            owner->Slot4();
        if (mode->WantsExit() && g_game.mode == 5) {
            g_game.thing = &g_frontEnd;
            g_game.state = 6;
        }
        g_hudManager.Update(g_timeStep);
        if (mode != (CTaskMode *)g_modeA && mode != (CTaskMode *)g_modeB) {
            if (g_hudHidden) {
                if (!g_race2E1EE)
                    g_race2E1ED = true;
            } else if (g_race2E1EE) {
                g_race2E1ED = false;
            }
        }
    }
    if (g_app.showA)
        mode->Render();
}

// FUNCTION: 0x0001ad00
// (esc101: matches with SetupBoostFx declared (view, racer, fx), the sv66_09 fix: all 4 game call sites set up
// EAX=racer before EBX=view, i.e. view is declared first.)
void CB3OnlineStage::Render()
{
    CONV_ALIGN_NEED();
    CViewCamera *camera = &g_viewCamera;
    camera->Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    UpdateBoostEffects(g_raceState.racerPool, camera, &g_boostEffectView);
    g_world.BeginFrame();
    g_graphicsManager.RenderWater(0);
    if (g_hudHidden) {
        if (!g_feFade.m_screen && !g_noFrontEndReturn)
            g_hudManager.Render();
    } else if (!g_feFade.m_screen) {
        if (!g_noFrontEndReturn)
            g_hudManager.Render();
        HudBeginBatch();
        HudFlush(0);
        DrawRaceMessages(g_raceState.racerPool);
        if (g_2dBatchCount > 0)
            Flush2D();
        HudEndBatch();
    }
    RwCameraEndUpdate(g_graphicsManager.m_currentView->m_camera);
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentView2 = 0;
}

// FUNCTION: 0x0001adf0 ?Stop@CB3OnlineStage@@UAEXXZ
void CB3OnlineStage::Stop()
{
    reset = true;
    if (owner)
        owner->Slot2();
    if (mode)
        mode->Stop();
    CLobbyClient *lobby = &g_netSession.m_lobby;
    CNetMsgPairTable *pairTable = (CNetMsgPairTable *)((char *)&g_netSession + 0x30D90);
    SNetMsgPair *pair = (SNetMsgPair *)((char *)&g_netSession + 0x30D10);
    if ((lobby->IsConnected() || g_fe_5A3759) && IsSessionHost(lobby))
        pairTable->UnregisterAll();
    else
        pair->Func_1B88F0();
    float now = g_audioTime;
    g_fe_5A3759 = false;
    g_fe_5A375A = true;
    g_raceViewReset = true;
    g_raceStartTime = now;
    g_raceViewFlag = true;
    g_raceStartTime2 = now;
    for (char *p = (char *)&g_netSession + 0xA034; (int)p < (int)&g_netSession + 0x30DB4; p += 0x4DB0)
        *p = 0;
    step = 0x18;
    g_race2E1F0 = 1;
    FeBuddyLogin(&g_buddyClient);
    g_statusTable.m_modeHold = 2;
}

// FUNCTION: 0x0001af20
void CB3OnlineStage::Slot7()
{
    step = 0x19;
}

// FUNCTION: 0x0001af30 ?GetLapCount@CB3OnlineStage@@UAEHXZ
// Slot 6. The split put it at the head of profile_001.cpp (p142_tiny filed it there on a view
// class); it is the last of CB3OnlineStage's methods, which all sit in this TU (0x1A910-0x1AF30).
int CB3OnlineStage::GetLapCount() { return m_lapCount; }
