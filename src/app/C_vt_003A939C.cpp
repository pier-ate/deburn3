// The split-screen race task (vtable 0x3A939C, g_race+0x2D5F8; config/tu_split.csv tu 23,
// 0x20930-0x20CD0), headed by the text bank relocation. include/app/racetask.h describes the class.
#include "core/defs.h"
#include "core/textbank.h"
#include "app/racetask.h"
#include "app/appstate.h"
#include "hud/hudwidget.h"
#include "render/graphicsmgr.h"
#include "cg1/viewcamera.h"
#include "frontend/menuflow.h"

// The front-end state during which the split-screen HUD keeps drawing (the pause menu).
const CgsID kStateRacePause = 0x94413EA3518C496Cui64;

// FUNCTION: 0x00020930
bool LoadTextBank(CTextBank *data, CTextBank **out)
{
    *out = data;
    data->strings = (const unsigned short * *)(((int) data) + (char *)data->strings);
    {
        int i = 0;
        while (i < *((int *)((char *)data + 8))) {
            const unsigned short **s = &data->strings[i];
            if (*s) {
                const unsigned short **tmp1 = s;
                const unsigned short **tmp0 = tmp1;
                *s = (const unsigned short *)(((char *)(char *)* tmp0) + (int)(data));
            }
            i++;
        }
    }
    return true;
}

// FUNCTION: 0x00020970
void CSplitRaceTask::Reset()
{
    reset = true;
    mode = 0;
    owner = 0;
    m_1c8 = 0;
    m_1cc = 0;
}

// FUNCTION: 0x000209a0 ?Start@CSplitRaceTask@@ (NONMATCHING m29: same unsolved block layout as CRaceTask::Start 0x1A000 (worldtime.cpp): the game has two return copies, StartRace-failure `pop esi; pop ebp; ret` (al already 0) and the delay `xor al,al; pop ebp; ret` second; ours merges them into one xor/ret block, which shifts the owner constant 2 from ESI to EAX; a const-int alias for the 2 changes nothing)
bool CSplitRaceTask::Start()
{
    g_fe_5A3759 = false;
    if (g_raceStartDelay > 0)
        return false;
    if (g_localOwnerId != 2)
        g_localOwnerId = 2;
    if (!StartRace())
        return false;
    float now = g_timeNow;
    g_raceStartTime = now;
    g_racePad = &g_race.input.pads[g_race.input.padOfPlayer[g_raceLocalPlayer]];
    g_racePad2 = &g_race.input.pads[g_race.input.padOfPlayer[g_raceLocalPlayer2]];
    g_raceViewReset = true;
    g_raceStartTime = now;
    g_raceViewFlag = true;
    g_raceStartTime2 = now;
    if (g_race.IsShowingReplay())
        g_graphicsManager.SetView(0);
    else
        g_graphicsManager.SetSplitViews();
    g_hud.m_174 = mode->HudLayout();
    g_hud.SetViews(2);
    g_40E128 = 2;
    g_raceMusicId = 0x94413FC035B0F871ui64;
    g_race2E1ED = true;
    g_race2E1F0 = 0;
    return true;
}

// FUNCTION: 0x00020ac0
void CSplitRaceTask::Update()
{
    if (g_app.paused) {
        if (mode)
            mode->Update();
        if (owner)
            owner->Slot4();
        g_hud.Update(g_timeStep);
        if (mode->WantsExit())
            g_race.state = 12;
    }
    if (g_app.showA)
        mode->Render();
}

// FUNCTION: 0x00020b30 (NONMATCHING m29: only the two UpdateBoostEffects set-ups differ (everything else incl. the rest of the body is the same): the game passes the second call's view in EBX = EDI (g_viewCamera2 kept in EDI since its Update, `mov ebx, edi`) and sets EAX before EBX in the first; ours re-materialises both as immediates (+3 bytes, hence the shifted jumps). Allocation/stand-in convention of the camera Update calls, not tried further)
void CSplitRaceTask::Render()
{
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    g_viewCamera2.Update();
    g_invViewWidth2 = 1.0f / g_viewCamera2.m_viewWindow.x;
    UpdateBoostEffects(&g_raceState.racerPool[0], &g_viewCamera, &g_boostEffectView);
    UpdateBoostEffects(&g_raceState.racerPool[1], &g_viewCamera2, &g_boostEffectView2);
    if (g_race.IsShowingReplay() && reinterpret_cast<CTaskMode *>(g_race.current->mode)->ShowsReplayWorld())
        g_entityMgr.BeginFrame();
    else
        g_entityMgr.BeginReplayFrame();
    g_graphicsManager.RenderWater(0);
    if (!g_feCurrentScreen || CurrentStateId(&g_menuFlow) == kStateRacePause) {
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

// FUNCTION: 0x00020c70
void CSplitRaceTask::Stop()
{
    reset = true;
    if (owner)
        owner->Slot2();
    if (mode)
        mode->Stop();
    float now = g_timeNow;
    g_raceViewReset = true;
    g_raceStartTime = now;
    g_raceViewFlag = true;
    g_raceStartTime2 = now;
    g_raceStartDelay = 2;
}
