// Menu-flow state of the game for two players on one console (CB3TwoPlayerModeSelectState, g_menuFlow+0x100): the players' names, the
// kind of game, then the event.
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
#include "gamemodes/task.h"
#include "vehicle/netsnapshot.h"
#include "audio/musicplayer.h"
#include "frontend/online/lobbypage.h"
#include "frontend/vehiclepick.h"
#include "assets/events.h"
#include "net/netvoice.h"
#include "core/conv.h"
#include "frontend/felist.h"
#include "track/series.h"
#include "game/eventrequest.h"

bool __stdcall NameEntryActivate(void *screen);   // 0x7A4F0 (frontend/screens/twoplayernames.cpp)
void __stdcall NameEntryActivateFlow(CB3TwoPlayerModeSelectState *self);   // 0x6C700 (below)

void FlowStepDEnter(CB3TwoPlayerModeSelectState *self);   // FlowStepD's twin, below

// FUNCTION: 0x0006c410 ?OnMessage@CB3TwoPlayerModeSelectState@@UAEXHHHH@Z
// Entering the state opens the menu of the kinds of game (or, coming back with c = 3, the screen for choosing the
// event); results come from that menu, from the event screens and from the keyboard for the names.
// m_step: 0 the names, 1 the menu, 2 the event. The enter arm must call FlowStepDEnter, not FlowStepD (0x6C5EE).
void CB3TwoPlayerModeSelectState::OnMessage(int msg, int a, int b, int c)
{
    CONV_ALIGN_NEED();                  // ONLY-MATCHING
    CB3TwoPlayerModeSelectState *self = this;
    switch (msg) {
    case FLOW_MSG_ENTER:
        if (c != 3) {
            g_game.input.ReleasePlayer(1);
            FlowStepDEnter(self);
        } else {
            FlowStepC(self);
        }
        break;
    case FLOW_MSG_RESULT:
        switch (b) {
        case 0:
            switch (self->m_step) {
            case 0:
                FlowStepD(self);
                return;
            case 2:
                if (g_twoPlayerMode == MULTI_TEAM_CRUSH || g_twoPlayerMode == MULTI_DOUBLE_IMPACT) {
                    CgsID event = GetPickedCrashEvent((const SCrashEventPick *)&g_screenMgr.m_crashJunctionSelect);
                    g_tourTrack = GetEventTrack(event);
                    g_tourEvent = event;
                    g_eventRequest.m_numOpponents = 0;
                    g_eventRequest.m_worldEnv = 0;
                } else {
                    g_tourTrack = g_screenMgr.m_multiplayerGameOptions.m_trackId;
                    g_tourEvent = g_screenMgr.m_multiplayerGameOptions.m_crashEventId;
                    g_eventRequest.m_numOpponents = g_screenMgr.m_multiplayerGameOptions.m_numOpponents;
                    g_eventRequest.m_worldEnv = 0;
                }
                g_tourSetup.index = 0;
                g_tourSetup.cls[0] = 9;
                g_tourSetup.cls[1] = 9;
                g_menuFlow.SetState(kMenuStateCarSelect, 0);
                break;
            case 1:
                g_game.input.padAssigned[0] = 1;
                g_onlineActivePlayer = (signed char)c;
                g_netComms.SetVoicePort(c);
                switch (g_screenMgr.m_multiplayerModeSelect.m_cursor) {
                case 1:
                    g_twoPlayerMode = MULTI_ROAD_RAGE;
                    break;
                case 2:
                    g_twoPlayerMode = MULTI_TEAM_CRUSH;
                    g_tourSetup.players = 2;
                    g_tourSetup.rounds = 1;
                    g_tourPairs = true;
                    break;
                case 3:
                    g_twoPlayerMode = MULTI_DOUBLE_IMPACT;
                    g_tourSetup.players = 2;
                    g_tourSetup.rounds = 1;
                    g_tourPairs = true;
                    break;
                case 4:
                    g_twoPlayerMode = MULTI_PARTY_CRASH;
                    break;
                default:
                    g_twoPlayerMode = MULTI_RACE;
                    break;
                }
                FlowStepC(self);
                break;
            }
            break;
        case 3:
            switch (self->m_step) {
            case 0:
            case 2:
                FlowStepD(self);
                break;
            case 1:
                g_menuFlow.SetState(kMenuStateMainMenu, 0);
                break;
            }
            break;
        case 0x19:
            return;
        case 0x1b:
            if (self->m_step == 0)
                g_screenMgr.m_multiplayerNames.StoreName();
            break;
        case 0x1a:
            if (self->m_step == 0)
                g_screenMgr.m_multiplayerNames.HideKeyboard();
            break;
        case 0x3e:
            NameEntryActivateFlow(self);
            break;
        }
        break;
    }
}

// FUNCTION: 0x0006c700
// Opens the screen for the two players' names (g_screenMgr+0x3194) and goes back to step 0.
void __stdcall NameEntryActivateFlow(CB3TwoPlayerModeSelectState *self)
{
    NameEntryActivate(&g_screenMgr.m_multiplayerNames);
    self->m_step = 0;
}

// FUNCTION: 0x0006c720
// Clears the tour pick and refills the five-item screen CB3MultiplayerModeSelectPage (g_screenMgr+0x30D0) for the
// current front-end mode, then opens it.
void FlowStepD(CB3TwoPlayerModeSelectState *self)
{
    self->m_step = 1;
    g_tourSetup.index = 0;
    g_tourTrack = 0;
    g_tourEvent = 0;
    g_eventRequest.m_numOpponents = 4;
    g_eventRequest.m_worldEnv = 0;
    g_screenMgr.m_multiplayerGameOptions.m_region = 0;
    g_screenMgr.m_multiplayerGameOptions.m_track = 0;
    g_screenMgr.m_multiplayerGameOptions.m_crashEvent = 0;
    g_screenMgr.m_multiplayerGameOptions.m_opponents = 4;
    CB3MultiplayerModeSelectPage *s = &g_screenMgr.m_multiplayerModeSelect;
    s->Reset();
    g_screenMgr.m_partyCrashSetup.m_typeChoice = 0;
    g_screenMgr.m_partyCrashSetup.m_lockChoice = 0;
    g_screenMgr.m_partyCrashSetup.m_playersChoice = 2;
    g_screenMgr.m_partyCrashSetup.m_roundsChoice = 1;
    g_screenMgr.m_partyCrashSetup.m_randomChoice = 0;
    g_screenMgr.m_partyCrashSetup.m_severalPads = true;
    s->m_count = 5;
    s->m_titleId = TEXT_SELECT_MODE;
    s->m_textIds[0] = 0x14A;
    s->m_alwaysDisabled[0] = false;
    s->m_multiOnly[0] = true;
    s->m_textIds[1] = 0x14B;
    s->m_alwaysDisabled[1] = false;
    s->m_multiOnly[1] = true;
    s->m_textIds[2] = 0x14D;
    s->m_alwaysDisabled[2] = false;
    s->m_multiOnly[2] = true;
    s->m_textIds[3] = 0x14E;
    s->m_alwaysDisabled[3] = false;
    s->m_multiOnly[3] = true;
    s->m_textIds[4] = 0x14F;
    s->m_alwaysDisabled[4] = false;
    s->m_multiOnly[4] = false;
    switch (g_twoPlayerMode) {
    case MULTI_ROAD_RAGE:
        s->m_cursor = 1;
        s->Activate();
        break;
    case MULTI_TEAM_CRUSH:
        s->m_cursor = 2;
        s->Activate();
        break;
    case MULTI_DOUBLE_IMPACT:
        s->m_cursor = 3;
        s->Activate();
        break;
    case MULTI_PARTY_CRASH:
        s->m_cursor = 4;
        s->Activate();
        break;
    default:
        s->m_cursor = 0;
        s->Activate();
        break;
    }
}

// The same body as FlowStepD, called on FLOW_MSG_ENTER only: the linker folds the two into one at 0x6C720 (as
// FlowState130_PromptResult2 0x6F0C0 and FlowState164_Mode4 0x6EBA0). Keep the two bodies identical.
void FlowStepDEnter(CB3TwoPlayerModeSelectState *self)
{
    self->m_step = 1;
    g_tourSetup.index = 0;
    g_tourTrack = 0;
    g_tourEvent = 0;
    g_eventRequest.m_numOpponents = 4;
    g_eventRequest.m_worldEnv = 0;
    g_screenMgr.m_multiplayerGameOptions.m_region = 0;
    g_screenMgr.m_multiplayerGameOptions.m_track = 0;
    g_screenMgr.m_multiplayerGameOptions.m_crashEvent = 0;
    g_screenMgr.m_multiplayerGameOptions.m_opponents = 4;
    CB3MultiplayerModeSelectPage *s = &g_screenMgr.m_multiplayerModeSelect;
    s->Reset();
    g_screenMgr.m_partyCrashSetup.m_typeChoice = 0;
    g_screenMgr.m_partyCrashSetup.m_lockChoice = 0;
    g_screenMgr.m_partyCrashSetup.m_playersChoice = 2;
    g_screenMgr.m_partyCrashSetup.m_roundsChoice = 1;
    g_screenMgr.m_partyCrashSetup.m_randomChoice = 0;
    g_screenMgr.m_partyCrashSetup.m_severalPads = true;
    s->m_count = 5;
    s->m_titleId = TEXT_SELECT_MODE;
    s->m_textIds[0] = 0x14A;
    s->m_alwaysDisabled[0] = false;
    s->m_multiOnly[0] = true;
    s->m_textIds[1] = 0x14B;
    s->m_alwaysDisabled[1] = false;
    s->m_multiOnly[1] = true;
    s->m_textIds[2] = 0x14D;
    s->m_alwaysDisabled[2] = false;
    s->m_multiOnly[2] = true;
    s->m_textIds[3] = 0x14E;
    s->m_alwaysDisabled[3] = false;
    s->m_multiOnly[3] = true;
    s->m_textIds[4] = 0x14F;
    s->m_alwaysDisabled[4] = false;
    s->m_multiOnly[4] = false;
    switch (g_twoPlayerMode) {
    case MULTI_ROAD_RAGE:
        s->m_cursor = 1;
        s->Activate();
        break;
    case MULTI_TEAM_CRUSH:
        s->m_cursor = 2;
        s->Activate();
        break;
    case MULTI_DOUBLE_IMPACT:
        s->m_cursor = 3;
        s->Activate();
        break;
    case MULTI_PARTY_CRASH:
        s->m_cursor = 4;
        s->Activate();
        break;
    default:
        s->m_cursor = 0;
        s->Activate();
        break;
    }
}

// FUNCTION: 0x0006c8b0
// Step 2: opens the screen for choosing the event that fits the kind of game (kind 4 has a flow state of its own).
void FlowStepC(CB3TwoPlayerModeSelectState *self)
{
    switch (g_twoPlayerMode) {
    case MULTI_PARTY_CRASH:
        g_menuFlow.SetState(kMenuStatePartyCrashSetup, 0);
        return;
    case MULTI_TEAM_CRUSH:
    case MULTI_DOUBLE_IMPACT:
        self->m_step = 2;
        g_screenMgr.m_crashJunctionSelect.Start(true, -1, 0, 0);
        return;
    }
    self->m_step = 2;
    g_screenMgr.m_multiplayerGameOptions.Prepare(g_twoPlayerMode);
}


#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/eventrequest.h"
#include "profile/calculateddata.h"
// ==== end of data ====
