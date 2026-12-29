// Menu-flow state of the game for two players on one console (CB3TwoPlayerModeSelectState, g_menuFlow+0x100): the menu of the
// kinds of game, then the event. The screen for the players' names opens from that menu and returns to it.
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants172(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "frontend/flowviews.h"
#include "audio/soundmgr.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/challenge.h"
#include "vehicle/snapshotbuffer.h"
#include "audio/musicplayer.h"
#include "frontend/online/lobbypage.h"
#include "frontend/crasheventpick.h"
#include "assets/events.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "frontend/felist.h"
#include "track/series.h"
#include "game/eventrequest.h"

bool __stdcall NameEntryActivate(void *screen);   // 0x7A4F0 (frontend/screens/twoplayernames.cpp)
void __stdcall NameEntryActivateFlow(CB3TwoPlayerModeSelectState *self);   // 0x6C700 (below)

void OpenKindMenuOnEnter(CB3TwoPlayerModeSelectState *self);   // OpenKindMenu's twin, below

// FUNCTION: 0x0006c410 ?OnMessage@CB3TwoPlayerModeSelectState@@UAEXHHHH@Z
// Entering the state opens the menu of the kinds of game (or, coming back with c = 3, the screen for choosing the
// event); results come from that menu, from the event screens and from the keyboard for the names.
// The enter arm must call OpenKindMenuOnEnter, not OpenKindMenu (0x6C5EE).
void CB3TwoPlayerModeSelectState::OnMessage(int msg, int a, int b, int c)
{
    CONV_ALIGN_NEED();                  // ONLY-MATCHING
    CB3TwoPlayerModeSelectState *self = this;
    switch (msg) {
    case FLOW_MSG_ENTER:
        if (c != 3) {
            g_game.input.ReleasePlayer(1);
            OpenKindMenuOnEnter(self);
        } else {
            OpenEventMenu(self);
        }
        break;
    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE_0:
            switch (self->m_step) {
            case STEP_NAMES:
                OpenKindMenu(self);
                return;
            case STEP_EVENT:
                // The event is chosen: into the request with it, then the players choose their cars.
                if (g_twoPlayerMode == MULTI_TEAM_CRUSH || g_twoPlayerMode == MULTI_DOUBLE_IMPACT) {
                    CgsID event = GetPickedCrashEvent((const SCrashEventPick *)&g_screenMgr.m_crashJunctionSelect);
                    g_tourTrack = GetEventTrack(event);
                    g_tourEvent = event;
                    g_eventRequest.m_numOpponents = 0;
                    g_eventRequest.m_trafficSet = 0;
                } else {
                    g_tourTrack = g_screenMgr.m_multiplayerGameOptions.m_trackId;
                    g_tourEvent = g_screenMgr.m_multiplayerGameOptions.m_crashEventId;
                    g_eventRequest.m_numOpponents = g_screenMgr.m_multiplayerGameOptions.m_numOpponents;
                    g_eventRequest.m_trafficSet = 0;
                }
                g_tourSetup.index = 0;
                g_tourSetup.cls[0] = VCLASS_NONE;       // any car
                g_tourSetup.cls[1] = VCLASS_NONE;
                g_menuFlow.SetState(kMenuStateCarSelect, 0);
                break;
            case STEP_KIND:
                // The kind of game is chosen, by the player who will be the first one.
                g_game.input.padAssigned[0] = 1;
                g_padOfPlayer1 = (signed char)c;
                g_netComms.SetVoicePort(c);
                switch (g_screenMgr.m_multiplayerModeSelect.m_cursor) {
                case ENTRY_ROAD_RAGE:
                    g_twoPlayerMode = MULTI_ROAD_RAGE;
                    break;
                case ENTRY_TEAM_CRUSH:
                    g_twoPlayerMode = MULTI_TEAM_CRUSH;
                    g_tourSetup.players = 2;
                    g_tourSetup.rounds = 1;
                    g_tourPairs = true;
                    break;
                case ENTRY_DOUBLE_IMPACT:
                    g_twoPlayerMode = MULTI_DOUBLE_IMPACT;
                    g_tourSetup.players = 2;
                    g_tourSetup.rounds = 1;
                    g_tourPairs = true;
                    break;
                case ENTRY_PARTY_CRASH:
                    g_twoPlayerMode = MULTI_PARTY_CRASH;
                    break;
                default:
                    g_twoPlayerMode = MULTI_RACE;
                    break;
                }
                OpenEventMenu(self);
                break;
            }
            break;
        case CFrontEndShared::RESULT_BACK:
            switch (self->m_step) {
            case STEP_NAMES:
            case STEP_EVENT:
                OpenKindMenu(self);
                break;
            case STEP_KIND:
                g_menuFlow.SetState(kMenuStateMainMenu, 0);
                break;
            }
            break;
        case CFrontEndShared::RESULT_OPEN_KEYBOARD:
            return;
        case CFrontEndShared::RESULT_KEYBOARD_DONE:
            if (self->m_step == STEP_NAMES)
                g_screenMgr.m_multiplayerNames.StoreName();
            break;
        case CFrontEndShared::RESULT_KEYBOARD_LEFT:
            if (self->m_step == STEP_NAMES)
                g_screenMgr.m_multiplayerNames.HideKeyboard();
            break;
        case CFrontEndShared::RESULT_EDIT_NAMES:
            NameEntryActivateFlow(self);
            break;
        }
        break;
    }
}

// FUNCTION: 0x0006c700
// Opens the screen for the two players' names (g_screenMgr+0x3194); leaving it either way returns to the menu of the kinds.
void __stdcall NameEntryActivateFlow(CB3TwoPlayerModeSelectState *self)
{
    NameEntryActivate(&g_screenMgr.m_multiplayerNames);
    self->m_step = CB3TwoPlayerModeSelectState::STEP_NAMES;
}

// FUNCTION: 0x0006c720
// Opens the menu of the kinds of game (CB3MultiplayerModeSelectPage, g_screenMgr+0x30D0) and sets the event options and the
// party crash back to their defaults.
void OpenKindMenu(CB3TwoPlayerModeSelectState *self)
{
    self->m_step = CB3TwoPlayerModeSelectState::STEP_KIND;
    g_tourSetup.index = 0;
    g_tourTrack = 0;
    g_tourEvent = 0;
    g_eventRequest.m_numOpponents = 4;
    g_eventRequest.m_trafficSet = 0;
    g_screenMgr.m_multiplayerGameOptions.m_region = 0;
    g_screenMgr.m_multiplayerGameOptions.m_track = 0;
    g_screenMgr.m_multiplayerGameOptions.m_crashEvent = 0;
    g_screenMgr.m_multiplayerGameOptions.m_opponents = 4;
    CB3MultiplayerModeSelectPage *menu = &g_screenMgr.m_multiplayerModeSelect;
    menu->Reset();
    g_screenMgr.m_partyCrashSetup.m_typeChoice = 0;
    g_screenMgr.m_partyCrashSetup.m_lockChoice = 0;
    g_screenMgr.m_partyCrashSetup.m_playersChoice = 2;
    g_screenMgr.m_partyCrashSetup.m_roundsChoice = 1;
    g_screenMgr.m_partyCrashSetup.m_randomChoice = 0;
    g_screenMgr.m_partyCrashSetup.m_severalPads = true;
    // The menu; only the party crash can be played with one pad. It starts on the kind that was played last.
    menu->m_count = CB3TwoPlayerModeSelectState::KIND_ENTRIES;
    menu->m_titleId = TEXT_SELECT_MODE;
    menu->m_textIds[CB3TwoPlayerModeSelectState::ENTRY_RACE] = TEXT_RACE;
    menu->m_alwaysDisabled[CB3TwoPlayerModeSelectState::ENTRY_RACE] = false;
    menu->m_multiOnly[CB3TwoPlayerModeSelectState::ENTRY_RACE] = true;
    menu->m_textIds[CB3TwoPlayerModeSelectState::ENTRY_ROAD_RAGE] = TEXT_ROAD_RAGE;
    menu->m_alwaysDisabled[CB3TwoPlayerModeSelectState::ENTRY_ROAD_RAGE] = false;
    menu->m_multiOnly[CB3TwoPlayerModeSelectState::ENTRY_ROAD_RAGE] = true;
    menu->m_textIds[CB3TwoPlayerModeSelectState::ENTRY_TEAM_CRUSH] = TEXT_TEAM_CRUSH;
    menu->m_alwaysDisabled[CB3TwoPlayerModeSelectState::ENTRY_TEAM_CRUSH] = false;
    menu->m_multiOnly[CB3TwoPlayerModeSelectState::ENTRY_TEAM_CRUSH] = true;
    menu->m_textIds[CB3TwoPlayerModeSelectState::ENTRY_DOUBLE_IMPACT] = TEXT_DOUBLE_IMPACT;
    menu->m_alwaysDisabled[CB3TwoPlayerModeSelectState::ENTRY_DOUBLE_IMPACT] = false;
    menu->m_multiOnly[CB3TwoPlayerModeSelectState::ENTRY_DOUBLE_IMPACT] = true;
    menu->m_textIds[CB3TwoPlayerModeSelectState::ENTRY_PARTY_CRASH] = TEXT_PARTY_CRASH;
    menu->m_alwaysDisabled[CB3TwoPlayerModeSelectState::ENTRY_PARTY_CRASH] = false;
    menu->m_multiOnly[CB3TwoPlayerModeSelectState::ENTRY_PARTY_CRASH] = false;
    switch (g_twoPlayerMode) {
    case MULTI_ROAD_RAGE:
        menu->m_cursor = CB3TwoPlayerModeSelectState::ENTRY_ROAD_RAGE;
        menu->Activate();
        break;
    case MULTI_TEAM_CRUSH:
        menu->m_cursor = CB3TwoPlayerModeSelectState::ENTRY_TEAM_CRUSH;
        menu->Activate();
        break;
    case MULTI_DOUBLE_IMPACT:
        menu->m_cursor = CB3TwoPlayerModeSelectState::ENTRY_DOUBLE_IMPACT;
        menu->Activate();
        break;
    case MULTI_PARTY_CRASH:
        menu->m_cursor = CB3TwoPlayerModeSelectState::ENTRY_PARTY_CRASH;
        menu->Activate();
        break;
    default:
        menu->m_cursor = CB3TwoPlayerModeSelectState::ENTRY_RACE;
        menu->Activate();
        break;
    }
}

// The same body as OpenKindMenu, called on FLOW_MSG_ENTER only: the linker folds the two into one at 0x6C720 (as
// OpenLobbyStatisticsResult 0x6F0C0 and OnlineMenuStatisticsResult 0x6EBA0). Keep the two bodies identical.
void OpenKindMenuOnEnter(CB3TwoPlayerModeSelectState *self)
{
    self->m_step = CB3TwoPlayerModeSelectState::STEP_KIND;
    g_tourSetup.index = 0;
    g_tourTrack = 0;
    g_tourEvent = 0;
    g_eventRequest.m_numOpponents = 4;
    g_eventRequest.m_trafficSet = 0;
    g_screenMgr.m_multiplayerGameOptions.m_region = 0;
    g_screenMgr.m_multiplayerGameOptions.m_track = 0;
    g_screenMgr.m_multiplayerGameOptions.m_crashEvent = 0;
    g_screenMgr.m_multiplayerGameOptions.m_opponents = 4;
    CB3MultiplayerModeSelectPage *menu = &g_screenMgr.m_multiplayerModeSelect;
    menu->Reset();
    g_screenMgr.m_partyCrashSetup.m_typeChoice = 0;
    g_screenMgr.m_partyCrashSetup.m_lockChoice = 0;
    g_screenMgr.m_partyCrashSetup.m_playersChoice = 2;
    g_screenMgr.m_partyCrashSetup.m_roundsChoice = 1;
    g_screenMgr.m_partyCrashSetup.m_randomChoice = 0;
    g_screenMgr.m_partyCrashSetup.m_severalPads = true;
    // The menu; only the party crash can be played with one pad. It starts on the kind that was played last.
    menu->m_count = CB3TwoPlayerModeSelectState::KIND_ENTRIES;
    menu->m_titleId = TEXT_SELECT_MODE;
    menu->m_textIds[CB3TwoPlayerModeSelectState::ENTRY_RACE] = TEXT_RACE;
    menu->m_alwaysDisabled[CB3TwoPlayerModeSelectState::ENTRY_RACE] = false;
    menu->m_multiOnly[CB3TwoPlayerModeSelectState::ENTRY_RACE] = true;
    menu->m_textIds[CB3TwoPlayerModeSelectState::ENTRY_ROAD_RAGE] = TEXT_ROAD_RAGE;
    menu->m_alwaysDisabled[CB3TwoPlayerModeSelectState::ENTRY_ROAD_RAGE] = false;
    menu->m_multiOnly[CB3TwoPlayerModeSelectState::ENTRY_ROAD_RAGE] = true;
    menu->m_textIds[CB3TwoPlayerModeSelectState::ENTRY_TEAM_CRUSH] = TEXT_TEAM_CRUSH;
    menu->m_alwaysDisabled[CB3TwoPlayerModeSelectState::ENTRY_TEAM_CRUSH] = false;
    menu->m_multiOnly[CB3TwoPlayerModeSelectState::ENTRY_TEAM_CRUSH] = true;
    menu->m_textIds[CB3TwoPlayerModeSelectState::ENTRY_DOUBLE_IMPACT] = TEXT_DOUBLE_IMPACT;
    menu->m_alwaysDisabled[CB3TwoPlayerModeSelectState::ENTRY_DOUBLE_IMPACT] = false;
    menu->m_multiOnly[CB3TwoPlayerModeSelectState::ENTRY_DOUBLE_IMPACT] = true;
    menu->m_textIds[CB3TwoPlayerModeSelectState::ENTRY_PARTY_CRASH] = TEXT_PARTY_CRASH;
    menu->m_alwaysDisabled[CB3TwoPlayerModeSelectState::ENTRY_PARTY_CRASH] = false;
    menu->m_multiOnly[CB3TwoPlayerModeSelectState::ENTRY_PARTY_CRASH] = false;
    switch (g_twoPlayerMode) {
    case MULTI_ROAD_RAGE:
        menu->m_cursor = CB3TwoPlayerModeSelectState::ENTRY_ROAD_RAGE;
        menu->Activate();
        break;
    case MULTI_TEAM_CRUSH:
        menu->m_cursor = CB3TwoPlayerModeSelectState::ENTRY_TEAM_CRUSH;
        menu->Activate();
        break;
    case MULTI_DOUBLE_IMPACT:
        menu->m_cursor = CB3TwoPlayerModeSelectState::ENTRY_DOUBLE_IMPACT;
        menu->Activate();
        break;
    case MULTI_PARTY_CRASH:
        menu->m_cursor = CB3TwoPlayerModeSelectState::ENTRY_PARTY_CRASH;
        menu->Activate();
        break;
    default:
        menu->m_cursor = CB3TwoPlayerModeSelectState::ENTRY_RACE;
        menu->Activate();
        break;
    }
}

// FUNCTION: 0x0006c8b0
// Opens the screen for choosing the event that fits the kind of game (a party crash has a flow state of its own).
void OpenEventMenu(CB3TwoPlayerModeSelectState *self)
{
    switch (g_twoPlayerMode) {
    case MULTI_PARTY_CRASH:
        g_menuFlow.SetState(kMenuStatePartyCrashSetup, 0);
        return;
    case MULTI_TEAM_CRUSH:
    case MULTI_DOUBLE_IMPACT:
        self->m_step = CB3TwoPlayerModeSelectState::STEP_EVENT;
        g_screenMgr.m_crashJunctionSelect.Start(true, -1, 0, 0);
        return;
    }
    self->m_step = CB3TwoPlayerModeSelectState::STEP_EVENT;
    g_screenMgr.m_multiplayerGameOptions.Prepare(g_twoPlayerMode);
}


#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/eventrequest.h"
#include "profile/calculateddata.h"
// ==== end of data ====
