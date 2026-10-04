// The race tasks (provisional name worldtime.cpp; config/tu_split.csv tu 18, 0x19FB0-0x1AF30,
// vtables 0x3A9ACC and 0x3A9E5C): the single-player race task, the online race task and their
// base class's shared slots. include/app/racetask.h describes the classes.
//
// The module starts with the out-of-line copy of core/maths.h's IsNearZero (0x19FB0).
#include "core/conv.h"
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

// FUNCTION: 0x00019fb0 ?IsNearZero@@YA_NM@Z
HEADER_INLINE(bool IsNearZero(float x))

// FUNCTION: 0x00019fe0
void CRaceTask::Reset()
{
    reset = true;
    mode = 0;
    owner = 0;
}

// FUNCTION: 0x0001a000 ?Start@CRaceTask@@  (NONMATCHING: block order only; the game places the `g_raceStartDelay > 0` return after the StartRace failure return. if/goto/nesting/inline-helper shapes tried)
bool CRaceTask::Start()
{
    g_fe_5A3759 = false;
    if (g_raceStartDelay > 0)
        return false;
    if (g_localOwnerId != 1)
        g_localOwnerId = 1;
    if (!StartRace())
        return false;
    g_racePad = &g_race.input.pads[g_race.input.padOfPlayer[g_raceLocalPlayer]];
    g_raceViewReset = true;
    g_raceStartTime = g_timeNow;
    g_raceViewFlag = false;
    g_graphicsManager.SetView(0);
    int layout = mode->HudLayout();
    g_hud.players[0].rectMin.x = 30.0f;
    g_hud.players[0].rectMin.y = 22.0f;
    g_hud.players[0].rectMax.x = g_hudSafeRight;
    g_hud.players[0].rectMax.y = g_hudSafeBottom;
    g_hud.m_174 = layout;
    g_hud.layoutMode = 1;
    g_40E128 = 1;
    g_hud.players[1].rectMin.x = 0.0f;
    g_hud.players[1].rectMin.y = 0.0f;
    g_hud.players[1].rectMax.x = 0.0f;
    g_hud.players[1].rectMax.y = 0.0f;
    g_raceMusicId = 0x94413FC035B0F871ui64;
    g_race2E1F0 = 0;
    return true;
}

// FUNCTION: 0x0001a130
void CRaceTask::Update()
{
    if (g_app.paused) {
        if (mode)
            mode->Update();
        if (owner)
            owner->Slot4();
        if (mode->WantsExit())
            g_race.state = 12;
        if (g_hudHidden) {
            if (!g_race2E1EE) {
                g_race2E1F0 = 0;
                g_race2E1ED = true;
            }
        } else if (g_race2E1EE) {
            g_race2E1F0 = 1;
            g_race2E1ED = false;
        }
    }
    g_hud.Update(g_timeStep);
    if (g_app.showA)
        mode->Render();
}

// FUNCTION: 0x0001a6a0  (NONMATCHING: the `and esp,-8` frame now matches (esc5 R7b: a provider of four aligned objects: CONV_ALIGN_NEED plus the camera/boost/entity callees, ALIGN_NEED in their stand-ins); left: the game reuses EDI (&g_viewCamera) for UpdateBoostEffects' camera (mov ebx,edi) and loads mode into ECX, ours rematerialises the constant and uses EAX)
void CRaceTask::Render()
{
    CONV_ALIGN_NEED();
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    UpdateBoostEffects(g_raceState.racerPool, &g_viewCamera, &g_boostEffectView);
    g_entityMgr.BeginFrame();
    bool paused;
    if (mode && mode->IsPaused(0))
        paused = true;
    else
        paused = false;
    g_graphicsManager.RenderWater(0);
    if (g_hudHidden || paused) {
        if (!g_feCurrentScreen && !g_752D33) {
            HudBeginBatch();
            HudFlush(0);
            if (g_app.pauseLatched)
                DrawWorldTime();
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
            g_hud.Render();
        }
    } else if (!g_feCurrentScreen) {
        if (g_752D33) {
            HudBeginBatch();
            HudFlush(0);
            DrawRaceMessages(g_raceState.racerPool);
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
        } else {
            g_hud.Render();
            HudBeginBatch();
            HudFlush(0);
            DrawRaceMessages(g_raceState.racerPool);
            if (g_app.pauseLatched)
                DrawWorldTime();
            if (g_2dBatchCount > 0)
                Flush2D();
            HudEndBatch();
        }
    }
    RwCameraEndUpdate(g_currentView->m_camera);
    g_currentView = 0;
    g_currentView2 = 0;
}

// FUNCTION: 0x0001a830
void CRaceTask::Stop()
{
    reset = true;
    if (owner)
        owner->Slot2();
    if (mode)
        mode->Stop();
    float now = g_timeNow;
    g_raceViewReset = true;
    g_raceViewFlag = true;
    g_race2E1F0 = 1;
    g_raceOver = false;
    g_raceStartTime = now;
    g_raceStartTime2 = now;
    g_race2E1ED = false;
    g_raceStartDelay = 2;
}

// FUNCTION: 0x0001a8b0
bool CTaskLink::IsFinished()
{
    if (mode->IsFinished()) {
        g_raceOver = true;
        return true;
    }
    return false;
}

// FUNCTION: 0x0001a8d0
int CTaskLink::GetLapCount()
{
    int laps = 0;
    if (g_735520)
        laps = g_735524->laps;
    return laps;
}

// FUNCTION: 0x0001a8f0 ?GetPlayerCar@CCarMgr@@
HEADER_INLINE(CPlayerCar *CCarMgr::GetPlayerCar(int player))

// FUNCTION: 0x0001a910
void CNetRaceTask::Reset()
{
    reset = true;
    mode = 0;
    owner = 0;
    step = 1;
}

// FUNCTION: 0x0001adf0 ?Stop@CNetRaceTask@@UAEXXZ (NONMATCHING prologue, vcalls and the tail (buddy login, stores, clear loop) match in shape; block layout of the unregister/Func_1B88F0 choice differs: the game puts one shared UnregisterAll block right after the IsGameOwner test (je to the other path) and the host==local test after it, ours places Func_1B88F0 first; tried: && chain, nested if/else, gotos in game order, swapped arms)
void CNetRaceTask::Stop()
{
    reset = true;
    if (owner)
        owner->Slot2();
    if (mode)
        mode->Stop();
    CLobbyClient *lobby = &g_netSession.m_lobby;
    CNetMsgPairTable *pairTable = (CNetMsgPairTable *)((char *)&g_netSession + 0x30D90);
    SNetMsgPair *pair = (SNetMsgPair *)((char *)&g_netSession + 0x30D10);
    if (lobby->IsConnected() || g_fe_5A3759) {
        if (g_fe_5A375A) {
            if (!lobby->IsGameOwner())
                pair->Func_1B88F0();
            else
                pairTable->UnregisterAll();
        } else if (g_netSession.m_hostPlayerId == g_netSession.m_localPlayerId) {
            pairTable->UnregisterAll();
        } else {
            pair->Func_1B88F0();
        }
    } else {
        pair->Func_1B88F0();
    }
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
    g_raceStartDelay = 2;
}

// FUNCTION: 0x0001ac30
void CNetRaceTask::Update()
{
    if (g_app.paused) {
        if (mode)
            mode->Update();
        if (owner)
            owner->Slot4();
        if (mode->WantsExit() && g_race.mode == 5) {
            g_race.thing = &g_feLoader;
            g_race.state = 6;
        }
        g_hud.Update(g_timeStep);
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

// FUNCTION: 0x0001ad00  (NONMATCHING: the `and esp,-8; push ecx` frame now matches (esc5 R7b, as 0x1A6A0); left: mov ebx,edi for UpdateBoostEffects' camera, as 0x1A6A0)
void CNetRaceTask::Render()
{
    CONV_ALIGN_NEED();
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    UpdateBoostEffects(g_raceState.racerPool, &g_viewCamera, &g_boostEffectView);
    g_entityMgr.BeginFrame();
    g_graphicsManager.RenderWater(0);
    if (g_hudHidden) {
        if (!g_feCurrentScreen && !g_752D33)
            g_hud.Render();
    } else if (!g_feCurrentScreen) {
        if (!g_752D33)
            g_hud.Render();
        HudBeginBatch();
        HudFlush(0);
        DrawRaceMessages(g_raceState.racerPool);
        if (g_2dBatchCount > 0)
            Flush2D();
        HudEndBatch();
    }
    RwCameraEndUpdate(g_currentView->m_camera);
    g_currentView = 0;
    g_currentView2 = 0;
}

// FUNCTION: 0x0001af20
void CNetRaceTask::Slot7()
{
    step = 0x19;
}
