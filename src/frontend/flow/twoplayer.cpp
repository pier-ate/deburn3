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

// Members of the event request and of the screens, by their place.
#define g_requestNumOpponents IN_OBJECT(g_eventRequest, 0x18, int *)  // 0x00463B08
#define g_requestWorldEnv IN_OBJECT(g_eventRequest, 0x14c, int *)  // 0x00463C3C (g_tourEvent + 0xC)
#define g_fe_55C44C IN_OBJECT(g_screenMgr, 0x30bc, int (*)[4])  // 0x0055C44C
#define g_fe_559F70 IN_OBJECT(g_screenMgr, 0xbe0, int (*)[5])  // 0x00559F70
#define g_fe_559F88 IN_OBJECT(g_screenMgr, 0xbf8, bool *)  // 0x00559F88
#define g_fe_55C468 IN_OBJECT(g_screenMgr, 0x30d8, int *)  // 0x0055C468
#define g_multiplayerPick IN_OBJECT(g_screenMgr, 0x2a10, unsigned (*)[5])  // 0x0055BDA0 saved tour pick: track lo/hi, event lo/hi, +0x10
bool __stdcall NameEntryActivate(void *screen);   // 0x7A4F0 (screens_013.cpp)
void __stdcall NameEntryActivateFlow(CFlowSel1D4 *self);   // 0x6C700 (below)

void FlowStepDEnter(CFlowSel1D4 *self);   // FlowStepD's twin, below

// FUNCTION: 0x0006c410 ?OnMessage@CB3TwoPlayerModeSelectState@@UAEXHHHH@Z
// Entering the state opens the menu of the kinds of game (or, coming back with c = 3, the screen for choosing the
// event); results come from that menu, from the event screens and from the keyboard for the names. m_18 is the
// step: 0 the names, 1 the menu, 2 the event. The enter arm must call FlowStepDEnter, not FlowStepD (0x6C5EE).
void CB3TwoPlayerModeSelectState::OnMessage(int msg, int a, int b, int c)
{
    CONV_ALIGN_NEED();                  // ONLY-MATCHING
    CFlowSel1D4 *self = (CFlowSel1D4 *)this;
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
            switch (self->m_18) {
            case 0:
                FlowStepD(self);
                return;
            case 2:
                if (g_twoPlayerMode == 2 || g_twoPlayerMode == 3) {
                    CgsID event = GetPickedCrashEvent((const SCrashEventPick *)&g_screenMgr.m_crashJunctionSelect);
                    g_tourTrack = GetEventTrack(event);
                    g_tourEvent = event;
                    g_requestNumOpponents = 0;
                    g_requestWorldEnv = 0;
                } else {
                    ((unsigned *)&g_tourTrack)[0] = g_multiplayerPick[0];
                    ((unsigned *)&g_tourTrack)[1] = g_multiplayerPick[1];
                    ((unsigned *)&g_tourEvent)[0] = g_multiplayerPick[2];
                    ((unsigned *)&g_tourEvent)[1] = g_multiplayerPick[3];
                    g_requestNumOpponents = g_multiplayerPick[4];
                    g_requestWorldEnv = 0;
                }
                g_tourSetup.index = 0;
                g_tourSetup.cls[0] = 9;
                g_tourSetup.cls[1] = 9;
                g_menuFlow.SetState(kMenuStateCarSelect, 0);
                break;
            case 1:
                g_game.input.m_b3b[0] = 1;
                g_onlineActivePlayer = (signed char)c;
                g_netComms.SetVoicePort(c);
                switch (g_fe_55C468) {
                case 1:
                    g_twoPlayerMode = 1;
                    break;
                case 2:
                    g_twoPlayerMode = 2;
                    g_tourSetup.cars = 2;
                    g_tourSetup.rounds = 1;
                    g_tourPairs = true;
                    break;
                case 3:
                    g_twoPlayerMode = 3;
                    g_tourSetup.cars = 2;
                    g_tourSetup.rounds = 1;
                    g_tourPairs = true;
                    break;
                case 4:
                    g_twoPlayerMode = 4;
                    break;
                default:
                    g_twoPlayerMode = 0;
                    break;
                }
                FlowStepC(self);
                break;
            }
            break;
        case 3:
            switch (self->m_18) {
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
            if (self->m_18 == 0)
                g_screenMgr.m_multiplayerNames.StoreName();
            break;
        case 0x1a:
            if (self->m_18 == 0)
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
void __stdcall NameEntryActivateFlow(CFlowSel1D4 *self)
{
    NameEntryActivate(&g_screenMgr.m_multiplayerNames);
    self->m_18 = 0;
}

// FUNCTION: 0x0006c720
// Clears the tour pick and refills the five-item screen CB3MultiplayerModeSelectPage (g_screenMgr+0x30D0) for the
// current front-end mode, then opens it.
void FlowStepD(CFlowSel1D4 *self)
{
    self->m_18 = 1;
    g_tourSetup.index = 0;
    g_tourTrack = 0;
    g_tourEvent = 0;
    g_requestNumOpponents = 4;
    g_requestWorldEnv = 0;
    g_fe_55C44C[0] = 0;
    g_fe_55C44C[1] = 0;
    g_fe_55C44C[2] = 0;
    g_fe_55C44C[3] = 4;
    CB3MultiplayerModeSelectPage *s = &g_screenMgr.m_multiplayerModeSelect;
    s->Reset();
    g_fe_559F70[0] = 0;
    g_fe_559F70[1] = 0;
    g_fe_559F70[2] = 2;
    g_fe_559F70[3] = 1;
    g_fe_559F70[4] = 0;
    g_fe_559F88 = true;
    s->m_count = 5;
    s->m_titleId = 0x149;
    s->m_textIds[0] = 0x14A;
    s->m_alwaysEnabled[0] = false;
    s->m_multiOnly[0] = true;
    s->m_textIds[1] = 0x14B;
    s->m_alwaysEnabled[1] = false;
    s->m_multiOnly[1] = true;
    s->m_textIds[2] = 0x14D;
    s->m_alwaysEnabled[2] = false;
    s->m_multiOnly[2] = true;
    s->m_textIds[3] = 0x14E;
    s->m_alwaysEnabled[3] = false;
    s->m_multiOnly[3] = true;
    s->m_textIds[4] = 0x14F;
    s->m_alwaysEnabled[4] = false;
    s->m_multiOnly[4] = false;
    switch (g_twoPlayerMode) {
    case 1:
        s->m_cursor = 1;
        s->Activate();
        break;
    case 2:
        s->m_cursor = 2;
        s->Activate();
        break;
    case 3:
        s->m_cursor = 3;
        s->Activate();
        break;
    case 4:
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
void FlowStepDEnter(CFlowSel1D4 *self)
{
    self->m_18 = 1;
    g_tourSetup.index = 0;
    g_tourTrack = 0;
    g_tourEvent = 0;
    g_requestNumOpponents = 4;
    g_requestWorldEnv = 0;
    g_fe_55C44C[0] = 0;
    g_fe_55C44C[1] = 0;
    g_fe_55C44C[2] = 0;
    g_fe_55C44C[3] = 4;
    CB3MultiplayerModeSelectPage *s = &g_screenMgr.m_multiplayerModeSelect;
    s->Reset();
    g_fe_559F70[0] = 0;
    g_fe_559F70[1] = 0;
    g_fe_559F70[2] = 2;
    g_fe_559F70[3] = 1;
    g_fe_559F70[4] = 0;
    g_fe_559F88 = true;
    s->m_count = 5;
    s->m_titleId = 0x149;
    s->m_textIds[0] = 0x14A;
    s->m_alwaysEnabled[0] = false;
    s->m_multiOnly[0] = true;
    s->m_textIds[1] = 0x14B;
    s->m_alwaysEnabled[1] = false;
    s->m_multiOnly[1] = true;
    s->m_textIds[2] = 0x14D;
    s->m_alwaysEnabled[2] = false;
    s->m_multiOnly[2] = true;
    s->m_textIds[3] = 0x14E;
    s->m_alwaysEnabled[3] = false;
    s->m_multiOnly[3] = true;
    s->m_textIds[4] = 0x14F;
    s->m_alwaysEnabled[4] = false;
    s->m_multiOnly[4] = false;
    switch (g_twoPlayerMode) {
    case 1:
        s->m_cursor = 1;
        s->Activate();
        break;
    case 2:
        s->m_cursor = 2;
        s->Activate();
        break;
    case 3:
        s->m_cursor = 3;
        s->Activate();
        break;
    case 4:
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
void FlowStepC(CFlowSel1D4 *self)
{
    switch (g_twoPlayerMode) {
    case 4:
        g_menuFlow.SetState(kMenuStatePartyCrashSetup, 0);
        return;
    case 2:
    case 3:
        self->m_18 = 2;
        g_screenMgr.m_crashJunctionSelect.Start(true, -1, 0, 0);
        return;
    }
    self->m_18 = 2;
    Screen2A08().Prepare(g_twoPlayerMode);
}


#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/eventrequest.h"
#include "profile/calculateddata.h"
// ==== end of data ====
