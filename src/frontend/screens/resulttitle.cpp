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
#include "frontend/raceresults.h"
#include "frontend/posteventpage.h"
#include "frontend/feheap.h"
#include "frontend/online/lobbypage.h"
#include "gamemodes/onlinemodeglobals.h"
#include "gamemodes/offlinemodes.h"
#include "net/netsession.h"
#include "game/racers.h"
#include "vehicle/snapshotbuffer.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "core/conv.h"

// The file's own constants, in the game's order.
const float krTwoPlayerWaitSeconds = 5.0f;
const float krOnlineWaitSeconds    = 3.0f;
const float krShowDelaySeconds     = 1.0f;

// 0xC8F10 FeTitleSetStyle (frontend/widgetmgr.h).

// FUNCTION: 0x00076010
// Becomes the current screen and shows the result at once; after an online race a second later (m_commitTime), probably
// so that the others' finish times can arrive, which decide the player's place.
bool CB3EventFinishedPage::Activate()
{
    CB3EventFinishedPage *view = this;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_START;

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

    CB3StageLogic *mode = g_session->mode;
    if (mode->GetOnlineGameModeType() == ONLINETYPE_RACE) {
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
    CB3EventFinishedPage *view = this;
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
    case REQUESTMEDAL_GOLD:
        style = HEADING_GOLD;
        break;
    case REQUESTMEDAL_SILVER:
        style = HEADING_SILVER;
        break;
    case REQUESTMEDAL_BRONZE:
        style = HEADING_BRONZE;
        break;
    default:
        style = HEADING_PLAIN;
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
    int lowerLayer = g_widgetMgr.m_background.m_layer + 1;
    int upperLayer = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_frontEndShared.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = CB3BackgroundComponent::STYLE_LOADING;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 16;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
    if (fader.m_loadingShown) {
        fader.Start(CB3BackgroundComponent::STYLE_DARK_MOVIE);
        fader.LayPattern();
    }
    g_widgetMgr.m_promptBar.Refresh();
}

// FUNCTION: 0x00076270
// After an online race first waits a moment, then works out the local player's place and fills in the results. Leaves when the
// leave timer runs out, or on accept; an accept while the numbers still count only hurries them to their end.
void CB3EventFinishedPage::Update()
{
    CB3EventFinishedPage *view = this;
    if (view->m_commitTime > 0.0f) {
        if (!(g_audioTime >= view->m_commitTime))
            return;
        // ONLY-MATCHING: volatile
        CB3StageLogic *MATCH_VOLATILE mode = g_session->mode;
        short place = (short)PlaceByFinishTime(g_localFinishTime, g_netSession.m_localPlayerId) + 1;
        g_raceState.racerPool[0].progress.rank = place;
        *(short *)&g_localFinishedScore = place;
        OnRaceFinished(&g_frontEndRequest);
        ShowResult();
        view->m_commitTime = -1.0f;
        return;
    }
    if (view->m_leaveTime > 0.0f) {
        if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
            return;
        if (g_audioTime > view->m_leaveTime)
            BeginScreenExit(false);
        return;
    }
    switch (g_frontEndShared.m_phase) {
    case CFrontEndShared::PHASE_FADE_IN:
    case CFrontEndShared::PHASE_SHOWN:
        if (g_widgetMgr.m_postEvent.m_finished) {
            if (g_game.input.MenuAccept(0)) {
                BeginScreenExit(false);
            } else if (!g_widgetMgr.m_prompts.m_active) {
                g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
            }
        } else if (g_game.input.MenuAccept(0)) {
            g_widgetMgr.m_postEvent.m_clock = krPopupWidth;     // any time past the end of the counting
        }
        break;
    }
}
