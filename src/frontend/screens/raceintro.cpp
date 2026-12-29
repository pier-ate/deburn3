// The screen that names the kind of event, or the crash event, and shows the panel for it (CB3ChallengeInfoPage,
// g_screenMgr+0xC0C), before the start.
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants191(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/femode.h"
#include "assets/progressiondata.h"
#include "frontend/menuflow.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// FUNCTION: 0x000722c0 Open@CB3ChallengeInfoPage
// Becomes the current screen. The title depends on the kind of event (GetTitleType, EVENTTITLE_); for the
// crash modes it is the name of the crash event.
bool CB3ChallengeInfoPage::Open(bool closesItself, bool waitForAccept)
{
    CStageBase *link = g_game.current;
    int mode = link->mode->GetTitleType();
    SetCurrentScreen(this);
    m_waitForAccept = waitForAccept;
    m_closesItself = closesItself;
    if (closesItself)
        m_waitForAccept = false;

    int text;
    switch (mode) {
    case EVENTTITLE_BURNING_LAP:
        text = TEXT_EVENT_BURNING_LAP;
        break;
    case EVENTTITLE_ROAD_RAGE:
    case EVENTTITLE_SINGLE_ROAD_RAGE:
    case EVENTTITLE_SPLIT_ROAD_RAGE:
    case EVENTTITLE_ONLINE_ROAD_RAGE:
        text = TEXT_ROAD_RAGE;
        break;
    case EVENTTITLE_FACE_OFF:
        text = TEXT_EVENT_FACE_OFF;
        break;
    case EVENTTITLE_GRAND_PRIX:
        text = TEXT_EVENT_GRAND_PRIX;
        break;
    case EVENTTITLE_ELIMINATOR:
        text = TEXT_EVENT_ELIMINATOR;
        break;
    case EVENTTITLE_CRASH:
    case EVENTTITLE_SINGLE_CRASH:
    case EVENTTITLE_TEAM_CRUSH:
    case EVENTTITLE_DOUBLE_IMPACT:
    case EVENTTITLE_CRASH_PARTY:
    case EVENTTITLE_ONLINE_TEAM_CRUSH:
    case EVENTTITLE_ONLINE_DOUBLE_IMPACT:
    case EVENTTITLE_ONLINE_CRASH_PARTY: {
        int index = FindCrashEventIndex(link->setup.event);
        if (index >= 0)
            text = index + TEXT_CRASH_EVENT_NAME_CAPITALS;
        else
            text = TEXT_LOBBY_INVALID_GAME_ID;
        break;
    }
    case EVENTTITLE_TIME_ATTACK:
        text = TEXT_TIME_ATTACK;
        break;
    default:
        text = TEXT_RACE;
        break;
    }
    // The title, the prompt and what the event is about; online also that the others are waited for.
    g_widgetMgr.m_heading.SetText(HEADING_PLAIN, g_textBank->strings[text]);
    if (m_waitForAccept)
        g_widgetMgr.m_prompts.Prepare(PromptMask(HINT_CONTINUE, 0), PADARROW_UP_DOWN);
    else
        g_widgetMgr.m_prompts.Prepare(PromptMask(0, 0), PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_eventSummary.Show(mode);
    if (g_onlineStage) {
        const unsigned short *help = g_textBank->strings[TEXT_WAITING_FOR_PLAYERS_SPACED];
        g_singleHelp.list.pos = 0;
        g_singleHelp.text = help;
        g_singleHelp.list.count = 1;
        g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);
    }
    return true;
}

// FUNCTION: 0x00072480
// Leaves the current screen once it is fully shown. The online modes close this screen with it when the common start time comes
// (CB3OnlineStageLogic::UpdateWaitCountdown, 0x2A580).
void FeExitScreenWhenIdle()
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN)
        BeginScreenExit(true);
}

// FUNCTION: 0x00072500
// While the screen is up: with m_closesItself (a rolling start) it goes away three seconds after the menu flow's last change of
// state, without a result, as the race runs already. With m_waitForAccept the first player closes it, on the split screen
// (g_splitScreenStage, the two-player stage) also the second.
void CB3ChallengeInfoPage::Update()
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        if (m_closesItself && g_timeNow - g_menuFlow.m_enterTime >= 3.0f && g_frontEndShared.m_screen)
            g_frontEndShared.Reset();
        if (m_waitForAccept && (g_game.input.MenuAccept(0) ||
                     (g_game.input.MenuAccept(1) && g_game.current && g_game.current == &g_splitScreenStage)))
            BeginScreenExit(true);
    }
}
