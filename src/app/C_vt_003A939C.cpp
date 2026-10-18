// The split-screen race task (vtable 0x3A939C, g_game+0x2D5F8; config/tu_split.csv tu 23,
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
void CB3TwoPlayerSplitScreenStage::Reset()
{
    reset = true;
    mode = 0;
    owner = 0;
    m_1c8 = 0;
    m_1cc = 0;
}

extern float g_audioTime; // 0x004AE200
// FUNCTION: 0x000209a0 ?Start@CB3TwoPlayerSplitScreenStage@@ (NONMATCHING the game has two return copies, StartRace-failure `pop esi; pop ebp; ret` and the delay `xor al,al; pop ebp; ret`; ours merges them, so the constant 2 lands in EAX instead of ESI for the whole function; tried: int local for the 2, `bool started` returned as-is, const alias; sv76_05: writing the view globals as g_game.slot0/slot1 members keeps the game's first, dead slot0Time store, 62 -> 55; hk3_13: now=g_audioTime (0x4AE200, the game's source; driver defines it) and reversed compare, both still 55; owner re-read from g_localOwnerId 65; suspect: game keeps owner=2 in ESI across StartRace (push esi before mov esi,2), ours folds the constant so EAX is scratch; the two return copies also differ; best score 55)
bool CB3TwoPlayerSplitScreenStage::Start()
{
    g_fe_5A3759 = false;
    if (g_raceStartDelay > 0)
        return false;
    int owner = 2;
    if (owner != g_localOwnerId)
        g_localOwnerId = owner;
    if (!StartRace())
        return false;
    float now = g_audioTime;
    g_game.slot0Time = now;
    g_game.slot0Entry = (char *)&g_game.input.pads[g_game.input.padOfPlayer[g_raceLocalPlayer]];
    g_game.slot1Entry = (char *)&g_game.input.pads[g_game.input.padOfPlayer[g_raceLocalPlayer2]];
    g_game.slot0Active = true;
    g_game.slot0Time = now;
    g_game.slot1Active = true;
    g_game.slot1Time = now;
    if (g_game.IsShowingReplay())
        g_graphicsManager.SetView(0);
    else
        g_graphicsManager.SetSplitViews();
    g_hudManager.m_174 = mode->HudLayout();
    g_hudManager.SetViews(owner);
    g_40E128 = owner;
    g_raceMusicId = 0x94413FC035B0F871ui64;
    g_race2E1ED = true;
    g_race2E1F0 = 0;
    return true;
}

// FUNCTION: 0x00020ac0
void CB3TwoPlayerSplitScreenStage::Update()
{
    if (g_app.paused) {
        if (mode)
            mode->Update();
        if (owner)
            owner->Slot4();
        g_hudManager.Update(g_timeStep);
        if (mode->WantsExit())
            g_game.state = 12;
    }
    if (g_app.showA)
        mode->Render();
}

// FUNCTION: 0x00020b30
// (esc101: matches with SetupBoostFx declared (view, racer, fx): the game sets up `mov eax,racer` before
// `mov ebx,view`, so view is declared first; the camera2 pointer local gives `mov ebx,edi`.)
void CB3TwoPlayerSplitScreenStage::Render()
{
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    CViewCamera *camera2 = &g_viewCamera2;
    camera2->Update();
    g_invViewWidth2 = 1.0f / g_viewCamera2.m_viewWindow.x;
    UpdateBoostEffects(&g_raceState.racerPool[0], &g_viewCamera, &g_boostEffectView);
    UpdateBoostEffects(&g_raceState.racerPool[1], camera2, &g_boostEffectView2);
    if (g_game.IsShowingReplay() && reinterpret_cast<CTaskMode *>(g_game.current->mode)->ShowsReplayWorld())
        g_world.BeginFrame();
    else
        g_world.BeginReplayFrame();
    g_graphicsManager.RenderWater(0);
    if (!g_feCurrentScreen || CurrentStateId(&g_menuFlow) == kStateRacePause) {
        g_hudManager.Render();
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
void CB3TwoPlayerSplitScreenStage::Stop()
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
