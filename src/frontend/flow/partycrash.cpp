// Menu-flow state of setting up a crash tour on one console (CB3PartyCrashSetupState): the options, then one crash event per round.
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
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/raceresults.h"
#include "game/b3game.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/challenge.h"
#include "track/series.h"
#include "vehicle/snapshotbuffer.h"
#include "render/graphicsmgr.h"
#include "frontend/crasheventpick.h"
#include "frontend/randomunlock.h"
#include "frontend/menuflow.h"
#define g_tourPairs IN_OBJECT(g_eventRequest, 0x174, bool *)  // 0x00463C64

#include "frontend/toursetup.h"
#include "game/eventrequest.h"

// Shows the screen for choosing the crash event of round `index`.
static __forceinline void ShowTourRound(int index)
{
    const unsigned *id = (const unsigned *)&g_tourSetup.crashEvents[index];
    g_screenMgr.m_crashJunctionSelect.Start(false, index, id[0], id[1]);
}

// FUNCTION: 0x0006b380 ?OnMessage@CB3PartyCrashSetupState@@UAEXHHHH@Z
// The options' accept draws the events at random or moves on to choosing one per round. Entering with c = 3 (back from the car
// selection) returns to the last round's choice.
void CB3PartyCrashSetupState::OnMessage(int msg, int a, int b, int c)
{
    CB3PartyCrashSetupPage *setup = &g_screenMgr.m_partyCrashSetup;
    switch (msg) {
    case STATEMSG_ENTER:
        if (c == 3 && !setup->m_random) {
            m_index--;
            ShowTourRound(m_index);
            return;
        }
        g_screenMgr.m_partyCrashSetup.Activate();
        m_picking = false;
        break;
    case STATEMSG_NOTIFY:
        switch (b) {
        case CFrontEndShared::RESULT_DONE_0:
        case CFrontEndShared::RESULT_DONE: {
            if (m_picking) {
                // The event of a round is chosen: on to the next round, or to the cars.
                g_tourSetup.crashEvents[m_index] = GetPickedCrashEvent((SCrashEventPick *)&g_screenMgr.m_crashJunctionSelect);
                m_index++;
                if (m_index < g_tourSetup.rounds) {
                    ShowTourRound(m_index);
                    return;
                }
                g_menuFlow.SetState(kMenuStateCarSelect, 0);
                return;
            }
            // The options are chosen.
            g_tourSetup.players = setup->m_numPlayers;
            g_tourSetup.rounds = setup->m_rounds;
            g_eventRequest.m_sameCar = setup->m_changeCars == 0;
            g_tourPairs = setup->m_coop != 0;
            for (int i = 0; i < g_tourSetup.players; i++)
                g_tourSetup.cls[i] = VCLASS_NONE;       // any car
            if (setup->m_random) {
                for (int i = 0; i < g_tourSetup.rounds; i++)
                    g_tourSetup.crashEvents[i] = PickRandomCrashEvent();
                g_menuFlow.SetState(kMenuStateCarSelect, 0);
                return;
            }
            // GAME BUG (0x6B380, kept for matching): clears one place each time, not all of them.
            for (int i = 0; i < g_tourSetup.rounds; i++)
                g_tourSetup.crashEvents[m_index] = 0;
            g_screenMgr.m_crashJunctionSelect.Start(false, 0, 0, 0);
            m_picking = true;
            m_index = 0;
            break;
        }
        case CFrontEndShared::RESULT_BACK:
            if (m_picking) {
                if (m_index == 0) {
                    g_screenMgr.m_partyCrashSetup.Activate();
                    m_picking = false;
                    break;
                }
                m_index--;
                ShowTourRound(m_index);
                return;
            }
            g_menuFlow.SetState(kMenuStateTwoPlayerModeSelect, 0);
            return;
        }
        break;
    }
}
