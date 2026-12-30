// Menu-flow state of a single event for one player (CB3OnePlayerModeSelectState, g_menuFlow+0xE0): the kind of event, then the event.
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
#include "frontend/toursetup.h"
#include "frontend/flow.h"
#include "vehicle/snapshotbuffer.h"
#include "core/conv.h"
#include "frontend/crasheventpick.h"
#include "frontend/online/lobbypage.h"
#include "assets/events.h"

#include "game/eventrequest.h"

// FUNCTION: 0x00069e40 ?OnMessage@CB3OnePlayerModeSelectState@@UAEXHHHH@Z
// First the menu of the kinds of event, then the screen for choosing the event. When that is done the choice is copied to the
// event request and the car selection follows. "Back" there returns with the argument 3: the event screen opens at once.
void CB3OnePlayerModeSelectState::OnMessage(int msg, int a, int b, int c)
{
    CONV_ALIGN_NEED();                  // ONLY-MATCHING
    switch (msg) {
    case FLOW_MSG_ENTER:
        if (c != 3)
            OpenKindMenu();
        else
            OpenEventMenu();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_BACK:
            if (m_step)
                OpenKindMenu();
            else
                g_menuFlow.SetState(kMenuStateMainMenu, 0);
            break;
        case CFrontEndShared::RESULT_DONE_0: {
            if (m_step) {
                // The event is chosen.
                if (g_gameSubMode == SINGLE_CRASH) {
                    CgsID event = GetPickedCrashEvent((const SCrashEventPick *)&g_screenMgr.m_crashJunctionSelect);
                    g_tourTrack = GetEventTrack(event);
                    g_tourEvent = event;
                    g_eventRequest.m_numOpponents = 0;
                } else {
                    g_tourTrack = g_screenMgr.m_singleEventGameOptions.m_trackId;
                    g_tourEvent = g_screenMgr.m_singleEventGameOptions.m_crashEventId;
                    g_eventRequest.m_numOpponents = g_screenMgr.m_singleEventGameOptions.m_numOpponents;
                }
                g_eventRequest.m_trafficSet = 0;
                g_tourSetup.index = 0;
                g_tourSetup.cls[0] = VCLASS_NONE;       // any car
                g_menuFlow.SetState(kMenuStateCarSelect, 0);
            } else {
                // The kind of event is chosen.
                switch (g_screenMgr.m_genericVSelect.m_cursor) {
                case ENTRY_TIME_ATTACK:
                    g_gameSubMode = SINGLE_BURNING_LAP;
                    break;
                case ENTRY_ROAD_RAGE:
                    g_gameSubMode = SINGLE_ROAD_RAGE;
                    break;
                case ENTRY_CRASH:
                    g_gameSubMode = SINGLE_CRASH;
                    g_tourSetup.players = 1;
                    g_tourSetup.rounds = 1;
                    break;
                default:
                    g_gameSubMode = SINGLE_RACE;
                    break;
                }
                OpenEventMenu();
            }
            break;
        }
        }
        break;
    }
}

// FUNCTION: 0x00069ff0
// Clears the tour pick and refills the four-item screen CB3GenericVSelectPage (g_screenMgr+0x214) for the
// current sub-mode, then opens it.
void CB3OnePlayerModeSelectState::OpenKindMenu()
{
    m_step = STEP_KIND;
    g_tourSetup.index = 0;
    g_tourTrack = 0;
    g_tourEvent = 0;
    g_eventRequest.m_numOpponents = 5;
    g_eventRequest.m_trafficSet = 0;
    g_screenMgr.m_singleEventGameOptions.m_region = 0;
    g_screenMgr.m_singleEventGameOptions.m_track = 0;
    g_screenMgr.m_singleEventGameOptions.m_crashEvent = 0;
    g_screenMgr.m_singleEventGameOptions.m_opponents = 5;
    CB3GenericVSelectPage *menu = &g_screenMgr.m_genericVSelect;
    menu->Reset();
    menu->m_count = KIND_ENTRIES;
    menu->m_titleId = TEXT_SELECT_MODE;
    menu->m_textIds[ENTRY_RACE] = TEXT_RACE;
    menu->m_alwaysDisabled[ENTRY_RACE] = false;
    menu->m_textIds[ENTRY_TIME_ATTACK] = TEXT_TIME_ATTACK;
    menu->m_alwaysDisabled[ENTRY_TIME_ATTACK] = false;
    menu->m_textIds[ENTRY_ROAD_RAGE] = TEXT_ROAD_RAGE;
    menu->m_alwaysDisabled[ENTRY_ROAD_RAGE] = false;
    menu->m_textIds[ENTRY_CRASH] = TEXT_CRASH;
    menu->m_alwaysDisabled[ENTRY_CRASH] = false;
    switch (g_gameSubMode) {
    case SINGLE_BURNING_LAP:
        menu->m_cursor = ENTRY_TIME_ATTACK;
        break;
    case SINGLE_ROAD_RAGE:
        menu->m_cursor = ENTRY_ROAD_RAGE;
        break;
    case SINGLE_CRASH:
        menu->m_cursor = ENTRY_CRASH;
        break;
    default:
        menu->m_cursor = ENTRY_RACE;
        break;
    }
    menu->Activate();
}

// FUNCTION: 0x0006a100 ?OpenEventMenu@CB3OnePlayerModeSelectState@@QAEXXZ
// Opens the screen for choosing the event, crash events or the others.
void CB3OnePlayerModeSelectState::OpenEventMenu()
{
    m_step = STEP_EVENT;
    if (g_gameSubMode == SINGLE_CRASH)
        g_screenMgr.m_crashJunctionSelect.Start(true, -1, 0, 0);
    else
        g_screenMgr.m_singleEventGameOptions.Start(g_gameSubMode);
}
