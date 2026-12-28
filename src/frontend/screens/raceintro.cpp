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
#include "assets/vehicledb.h"
#include "frontend/menuflow.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// FUNCTION: 0x000722c0 Open@CB3ChallengeInfoPage
// Becomes the current screen. The title depends on the game mode (slot 13 of the mode object); for the
// crash modes it is the name of the crash event (texts from 0x549).
bool CB3ChallengeInfoPage::Open(bool canRestart, bool b)
{
    CStageBase *link = g_game.current;
    int mode = link->mode->GetTitleType();
    SetCurrentScreen(this);
    m_waitForAccept = b;
    m_canRestart = canRestart;
    if (canRestart)
        m_waitForAccept = false;

    int text;
    switch (mode) {
    case 1:
        text = TEXT_EVENT_BURNING_LAP;
        break;
    case 2:
    case 9:
    case 0xC:
    case 0x11:
        text = TEXT_ROAD_RAGE;
        break;
    case 3:
        text = TEXT_EVENT_FACE_OFF;
        break;
    case 5:                 // 5 -> 0xFD and 4 -> 0xFC is right (the game's byte table 0x72468)
        text = TEXT_EVENT_GRAND_PRIX;
        break;
    case 4:
        text = TEXT_EVENT_ELIMINATOR;
        break;
    case 6:
    case 10:
    case 0xD:
    case 0xE:
    case 0xF:
    case 0x12:
    case 0x13:
    case 0x14: {
        int index = FindCrashEventIndex(link->setup.event);
        if (index >= 0)
            text = index + TEXT_CRASH_EVENT_NAME_CAPITALS;
        else
            text = TEXT_LOBBY_INVALID_GAME_ID;
        break;
    }
    case 8:
        text = TEXT_TIME_ATTACK;
        break;
    default:
        text = TEXT_RACE;
        break;
    }
    g_widgetMgr.m_heading.SetText(5, g_textBank->strings[text]);
    if (m_waitForAccept)
        g_widgetMgr.m_prompts.Prepare(PromptMask(0x10, 0), 3);
    else
        g_widgetMgr.m_prompts.Prepare(PromptMask(0, 0), 3);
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
// Called from the game-mode code at 0x2A5C2: leave once the current screen is idle (phase 5).
void FeExitScreenWhenIdle()
{
    if (g_feFade.m_phase == CFeFade::PHASE_SHOWN)
        BeginScreenExit(true);
}

// FUNCTION: 0x00072500
// While idle: with m_canRestart the front-end is reset after three seconds in the flow's state; with m_waitForAccept pad 0's
// confirm closes the screen, or pad 1's in a split-screen race (g_special).
void CB3ChallengeInfoPage::Update()
{
    if (g_feFade.m_phase == CFeFade::PHASE_SHOWN) {
        if (m_canRestart && g_timeNow - g_menuFlow.m_enterTime >= 3.0f && g_feFade.m_screen)
            g_feFade.Reset();
        if (m_waitForAccept && (g_game.input.MenuAccept(0) ||
                     (g_game.input.MenuAccept(1) && g_game.current && g_game.current == &g_special)))
            BeginScreenExit(true);
    }
}
