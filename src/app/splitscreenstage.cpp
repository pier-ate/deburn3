// The race of two players on a split screen as a task of the program (CB3TwoPlayerSplitScreenStage, vtable 0x3A939C,
// g_game+0x2D5F8), and the loading of the game's texts. include/app/racetask.h describes the class.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include "core/defs.h"
#include "core/textbank.h"
#include "app/racetask.h"
#include "app/appstate.h"
#include "hud/hudwidget.h"
#include "render/graphicsmgr.h"
#include "cg1/viewcamera.h"
#include "frontend/menuflow.h"
#include "gamemodes/memorymanagerxbox.h"

// The file's own constants, in the game's order.
const float krTextBankValue1 = 0.01f;                                   // 0.01; no reader found, the meaning is not known

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants23(float r) { return r * krTextBankValue1; }

// The menu at the end of an event (kMenuStateEventFinished), the only one behind which the split-screen HUD keeps drawing.
const CgsID kEventFinishedStateId = 0x94413EA3518C496Cui64;

// FUNCTION: 0x00020930
// Turns the offsets in a loaded file of texts into pointers. The two pointer copies in the loop must stay.
bool LoadTextBank(CTextBank *data, CTextBank **out)
{
    *out = data;
    data->strings = (const unsigned short * *)(((int) data) + (char *)data->strings);
    {
        int i = 0;
        while (i < data->count) {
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
void CB3TwoPlayerSplitScreenStage::Construct()
{
    reset = true;
    mode = 0;
    owner = 0;
    m_wins[0] = 0;
    m_wins[1] = 0;
}

#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
// FUNCTION: 0x000209a0 ?Prepare@CB3TwoPlayerSplitScreenStage@@
// Sets the race up: a pad for each player, two views and the HUD for two, 30 pictures a second (g_halfRateRequest). A crash event begins
// with one view for its intro; the mode splits the screen after it (gamemodes/crashmode.cpp). False for the first two frames, until
// the memory manager has taken back the memory of the stage before (m_modeHold). slot0LastInputTime, slot1LastInputTime: when a player last pressed something.
bool CB3TwoPlayerSplitScreenStage::Prepare()
{
    g_onlineStage = false;
    bool started = false;
    if (g_memoryManager.m_modeHold <= 0) {
        if (g_memoryManager.mode != MEMMODE_SPLIT_SCREEN)
            g_memoryManager.mode = MEMMODE_SPLIT_SCREEN;
        if (!CStageBase::Prepare())
            return false;
        started = true;
    }
    if (!started)
        return false;
    g_game.slot0Entry = &g_game.input.pads[g_game.input.padOfPlayer[g_raceLocalPlayer]];
    float now = g_audioTime;
    g_game.slot0LastInputTime = now;
    g_game.slot1Entry = &g_game.input.pads[g_game.input.padOfPlayer[g_raceLocalPlayer2]];
    g_game.slot0Active = true;
    g_game.slot0LastInputTime = now;
    g_game.slot1Active = true;
    g_game.slot1LastInputTime = now;
    if (g_game.IsCrashMode())
        g_graphicsManager.SetView(0);
    else
        g_graphicsManager.SetSplitViews();
    g_hudManager.hudLayout = mode->GetHUDType();
    g_hudManager.SetViews(2);
    g_audioNumPlayers = 2;
    g_initialMenuState = kMenuStateMainMenu;
    g_halfRateRequest = true;
    g_frameTimerMode = TIMERMODE_FIXED;
    return true;
}

// FUNCTION: 0x00020ac0
// One step of the race; the cameras (g_app.camerasRun: the picture is not held) come last.
void CB3TwoPlayerSplitScreenStage::Update()
{
    if (g_app.running) {
        if (mode)
            mode->Update();
        if (owner)
            owner->Update();
        g_hudManager.Update(g_timeStep);
        if (mode->HasStageFinished())
            g_game.state = GAMESTATE_START_REPLAY;
    }
    if (g_app.camerasRun)
        mode->UpdateCameras();
}

// FUNCTION: 0x00020b30
// Draws both halves of the screen (in the intro and the aftermath of a crash event one picture, RenderOneView), then the HUD over them. Of
// the two cameras only the second goes through a local pointer; that must stay.
void CB3TwoPlayerSplitScreenStage::Render()
{
    g_viewCamera.Update();
    g_invViewWidth = 1.0f / g_viewCamera.m_viewWindow.x;
    CViewCamera *camera2 = &g_viewCamera2;
    camera2->Update();
    g_invViewWidth2 = 1.0f / g_viewCamera2.m_viewWindow.x;
    UpdateBoostEffects(&g_raceState.racerPool[0], &g_viewCamera, &g_boostEffectView);
    UpdateBoostEffects(&g_raceState.racerPool[1], camera2, &g_boostEffectView2);
    if (g_game.IsCrashMode() && g_game.current->mode->IsCrashIntroPlaying())
        g_world.RenderOneView();
    else
        g_world.RenderTwoPlayer();
    g_graphicsManager.StartView(0);
    if (!g_frontEndShared.m_screen || CurrentStateId(&g_menuFlow) == kEventFinishedStateId) {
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

// FUNCTION: 0x00020c70
// The race is left. In the menus both pads count again, and the memory stays reserved for two more frames. g_player1LastInputTime and
// g_player2LastInputTime are the slot0LastInputTime and slot1LastInputTime of Prepare.
void CB3TwoPlayerSplitScreenStage::Release()
{
    reset = true;
    if (owner)
        owner->Release();
    if (mode)
        mode->Release();
    float now = g_timeNow;
    g_player1Active = true;
    g_player1LastInputTime = now;
    g_player2Active = true;
    g_player2LastInputTime = now;
    g_memoryManager.m_modeHold = 2;
}
