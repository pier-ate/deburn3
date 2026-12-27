// The first screen after the finish line (CB3EventFinishedPage, g_screenMgr+0x0D10): the title of the result with the medal, while
// the result is added to the profile.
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
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/loadscreen.h"
#include "frontend/posteventpage.h"
#include "frontend/feheap.h"
#include "frontend/online/lobbypage.h"
#include "gamemodes/modec.h"
#include "gamemodes/offlinemodes.h"
#include "net/netsession_min.h"
#include "game/racers.h"
#include "vehicle/netsnapshot.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "core/conv.h"

// The file's own constants, in the game's order.
const float krTwoPlayerWaitSeconds = 5.0f;
const float krOnlineWaitSeconds    = 3.0f;
const float krShowDelaySeconds     = 1.0f;

// The screen's layout: two timestamps (0 / negative = unarmed).
struct CTimedScreenView
{
    void *vptr;                         // +0x00
    float m_leaveTime;                         // +0x04 time at which the screen leaves (0x76270 second branch)
    float m_commitTime;                         // +0x08 time at which the race result is committed
};

// 0xC8F10 FeTitleSetStyle (frontend/widgetmgr.h).

// FUNCTION: 0x00076010
// Becomes the current screen (phase 0), stamps the pads' last-activity time and, depending on
// the mode, either schedules the result commit or runs ShowResult at once.
bool CB3EventFinishedPage::Activate()
{
    CTimedScreenView *view = (CTimedScreenView *)this;
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 0;

    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i])
            pads[i]->lastActive = g_audioTime;
    }
    g_game.input.GetPads(pads, 1);
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i])
            pads[i]->lastActive = g_audioTime;
    }

    CModeIface *mode = *(CModeIface **)((char *)g_session + 0x1B8);
    if (mode->GetOnlineGameModeType() == 0) {
        view->m_commitTime = g_audioTime + krShowDelaySeconds;
        return true;
    }
    view->m_commitTime = -1.0f;
    ShowResult();
    return true;
}

// FUNCTION: 0x00076110 ?ShowResult@CB3EventFinishedPage@@QAEXXZ
// Arms the leave timer, shows the result's title with the medal and opens the widgets; with two players or
// teams it only sets the timer. The layers must be read from g_widgetMgr.m_background, not through `fader`.
void CB3EventFinishedPage::ShowResult()
{
    CTimedScreenView *view = (CTimedScreenView *)this;
    if (g_frontEndRequest.m_twoPlayers || g_frontEndRequest.m_teams) {
        view->m_leaveTime = g_audioTime + krTwoPlayerWaitSeconds;
        return;
    }
    if (g_onlineStage)
        view->m_leaveTime = g_audioTime + krOnlineWaitSeconds;
    else
        view->m_leaveTime = -1.0f;

    int style;
    switch (g_frontEndRequest.m_medal) {
    case 0:
        style = 0;
        break;
    case 1:
        style = 1;
        break;
    case 2:
        style = 2;
        break;
    default:
        style = 5;
        break;
    }
    const unsigned short *text = g_frontEndRequest.m_title;
    if (text)
        g_widgetMgr.m_heading.SetText(style, text);
    else
        FeTitleSetStyle(&g_widgetMgr.m_heading, style);
    g_widgetMgr.m_postEvent.PrepareRaceStats();
    g_widgetMgr.m_eventFinished.Prepare();

    CONV_ALIGN16_OBJ();                 // ONLY-MATCHING: 16-aligns the stack
    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    int lo = g_widgetMgr.m_background.m_layer + 1;
    int hi = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_feFade.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 8;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    if (fader.m_loadingShown) {
        fader.Start(0);
        fader.Update();
    }
    g_widgetMgr.m_promptBar.Refresh();
}

// FUNCTION: 0x00076270
// While waiting: commits the race result when the commit time has passed (the local player's
// place, then the next front-end request), leaves when the leave timer runs out, or on accept.
void CB3EventFinishedPage::Update()
{
    CTimedScreenView *view = (CTimedScreenView *)this;
    if (view->m_commitTime > 0.0f) {
        if (!(g_audioTime >= view->m_commitTime))
            return;
        // ONLY-MATCHING: volatile
        CModeIface *MATCH_VOLATILE mode = *(CModeIface **)((char *)g_session + 0x1B8);
        short place = (short)PlaceByScoreF(g_localFinishTime, g_netSession.m_localPlayerId) + 1;
        g_raceState.racerPool[0].progress.rank = place;
        *(short *)&g_localFinishedScore = place;
        OnRaceFinished(&g_frontEndRequest);
        ShowResult();
        view->m_commitTime = -1.0f;
        return;
    }
    if (view->m_leaveTime > 0.0f) {
        if (g_feFade.m_phase != 5)
            return;
        if (g_audioTime > view->m_leaveTime)
            BeginScreenExit(false);
        return;
    }
    switch (g_feFade.m_phase) {
    case 2:
    case 5:
        if (g_widgetMgr.m_postEvent.Raw<bool>(0x204)) {
            if (g_game.input.MenuAccept(0)) {
                BeginScreenExit(false);
            } else if (!g_widgetMgr.m_prompts.m_active) {
                g_widgetMgr.m_prompts.Prepare(0x10, 3);
            }
        } else if (g_game.input.MenuAccept(0)) {
            g_widgetMgr.m_postEvent.Raw<float>(0x13C) = krPopupWidth;
        }
        break;
    }
}
