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
#include "vehicle/netsnapshot.h"
#include "core/conv.h"
#include "frontend/vehiclepick.h"
#include "frontend/online/lobbypage.h"
#include "assets/events.h"

// Members of the event request and of the screens, by their place.
#define g_requestNumOpponents IN_OBJECT(g_eventRequest, 0x18, int *)  // 0x00463B08
#define g_requestWorldEnv IN_OBJECT(g_eventRequest, 0x14c, int *)  // 0x00463C3C (g_tourEvent + 0xC)
#define g_fe_55BD84 IN_OBJECT(g_screenMgr, 0x29f4, int (*)[4])  // 0x0055BD84
#define g_singleEventPick IN_OBJECT(g_screenMgr, 0x2348, unsigned (*)[5])  // 0x0055B6D8 saved tour pick: track lo/hi, event lo/hi, +0x10

// FUNCTION: 0x00069e40 ?OnMessage@CB3OnePlayerModeSelectState@@UAEXHHHH@Z
// m_data[0] is the step: 0 the menu of the kinds of event, 1 the screen for choosing the event. When that is done the
// choice is copied to the event request and the car select (kMenuStateCarSelect) follows.
void CB3OnePlayerModeSelectState::OnMessage(int msg, int a, int b, int c)
{
    CONV_ALIGN_NEED();                  // ONLY-MATCHING
    switch (msg) {
    case FLOW_MSG_ENTER:
        if (c != 3)
            ResetPick();
        else
            Finish();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            if (m_data[0])
                ResetPick();
            else
                g_menuFlow.SetState(kMenuStateMainMenu, 0);
            break;
        case 0: {
            if (m_data[0]) {
                if (g_gameSubMode == 3) {
                    CgsID event = GetPickedCrashEvent((const SCrashEventPick *)&g_screenMgr.m_crashJunctionSelect);
                    g_tourTrack = GetEventTrack(event);
                    g_tourEvent = event;
                    g_requestNumOpponents = 0;
                } else {
                    ((unsigned *)&g_tourTrack)[0] = g_singleEventPick[0];
                    ((unsigned *)&g_tourTrack)[1] = g_singleEventPick[1];
                    ((unsigned *)&g_tourEvent)[0] = g_singleEventPick[2];
                    ((unsigned *)&g_tourEvent)[1] = g_singleEventPick[3];
                    g_requestNumOpponents = g_singleEventPick[4];
                }
                g_requestWorldEnv = 0;
                g_tourSetup.index = 0;
                g_tourSetup.cls[0] = 9;
                g_menuFlow.SetState(kMenuStateCarSelect, 0);
            } else {
                switch (g_screenMgr.m_genericVSelect.m_cursor) {
                case 1:
                    g_gameSubMode = 1;
                    break;
                case 2:
                    g_gameSubMode = 2;
                    break;
                case 3:
                    g_gameSubMode = 3;
                    g_tourSetup.cars = 1;
                    g_tourSetup.rounds = 1;
                    break;
                default:
                    g_gameSubMode = 0;
                    break;
                }
                Finish();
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
void CB3OnePlayerModeSelectState::ResetPick()
{
    m_data[0] = 0;
    g_tourSetup.index = 0;
    g_tourTrack = 0;
    g_tourEvent = 0;
    g_requestNumOpponents = 5;
    g_requestWorldEnv = 0;
    g_fe_55BD84[0] = 0;
    g_fe_55BD84[1] = 0;
    g_fe_55BD84[2] = 0;
    g_fe_55BD84[3] = 5;
    CB3GenericVSelectPage *s = &g_screenMgr.m_genericVSelect;
    s->Reset();
    s->m_count = 4;
    s->m_titleId = 0x149;
    s->m_textIds[0] = 0x14A;
    s->m_alwaysEnabled[0] = false;
    s->m_textIds[1] = 0x14C;
    s->m_alwaysEnabled[1] = false;
    s->m_textIds[2] = 0x14B;
    s->m_alwaysEnabled[2] = false;
    s->m_textIds[3] = 0x150;
    s->m_alwaysEnabled[3] = false;
    switch (g_gameSubMode) {
    case 1:
        s->m_cursor = 1;
        break;
    case 2:
        s->m_cursor = 2;
        break;
    case 3:
        s->m_cursor = 3;
        break;
    default:
        s->m_cursor = 0;
        break;
    }
    s->Activate();
}

// FUNCTION: 0x0006a100 ?Finish@CB3OnePlayerModeSelectState@@QAEXXZ
// Step 1: opens the screen for choosing the event, crash events (sub-mode 3) or the others.
void CB3OnePlayerModeSelectState::Finish()
{
    m_data[0] = 1;
    if (g_gameSubMode == 3)
        g_screenMgr.m_crashJunctionSelect.Start(true, -1, 0, 0);
    else
        g_screenMgr.m_singleEventGameOptions.Start(g_gameSubMode);
}
