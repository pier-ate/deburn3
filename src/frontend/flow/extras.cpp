// Menu-flow state of the extras (CB3MyBurnoutRewardsState, g_menuFlow+0x318): the menu, and a screen or film for the chosen entry;
// m_phase says which one is open.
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
#include "frontend/flowscreens.h"
#include "core/conv.h"

// FUNCTION: 0x000692b0
void CB3MyBurnoutRewardsState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_INIT:
        g_screenMgr.m_myBurnoutRewards.m_cursor = 0;
        break;

    case FLOW_MSG_ENTER:
        OpenExtrasList();
        m_phase = 0;
        break;

    case FLOW_MSG_RESULT:
        switch (m_phase) {
        case 0:
            ResultMenu(b);
            return;
        case 1:
            ResultSub(b);
            return;
        case 2:
            ResultMovie(b);
            return;
        }
        break;
    }
}

// FUNCTION: 0x00069340
// A result from the list: "accept" opens the entry's screen, "back" returns to the driver details.
// `m_phase = 1` must stand once, after the switch.
void CB3MyBurnoutRewardsState::ResultMenu(int b)
{
    CONV_STACK_THIS();                  // ONLY-MATCHING
    if (b != 0) {
        if (b != 3)
            return;
        g_menuFlow.SetState(kMenuStateMyBurnout, 0);
        return;
    }
    switch (g_screenMgr.m_myBurnoutRewards.m_cursor) {
    case 0:
        g_screenMgr.m_myBurnoutRewardsTrophies.Show();
        break;
    case 1:
        g_screenMgr.m_myBurnoutRewardsCar.Show();
        break;
    case 2:
        g_screenMgr.m_myBurnoutRewardsHeadlines.Show(2);
        break;
    case 3:
        g_screenMgr.m_myBurnoutRewardsHeadlines.Show(1);
        break;
    case 4:
        g_screenMgr.m_myBurnoutRewardsHeadlines.Show(0);
        break;
    }
    m_phase = 1;
}

// FUNCTION: 0x000693f0
// A result of the entry's screen: back to the menu, or (entry 0) plays the chosen film. Case 3 must stand first.
void CB3MyBurnoutRewardsState::ResultSub(int b)
{
    switch (b) {
    case 3:
        OpenExtrasList();
        m_phase = 0;
        return;
    case 0:
    case 2:
        if (g_screenMgr.m_myBurnoutRewards.m_cursor == 0) {
            g_screenMgr.m_movie.Play(g_screenMgr.m_myBurnoutRewardsTrophies.m_group, 1, 1);
            m_phase = 2;
        }
        break;
    }
}

// FUNCTION: 0x00069440
// The film is over: back to the entry's screen. The odd form of the test must stay.
void CB3MyBurnoutRewardsState::ResultMovie(int b)
{
    if (b == 0 || (b > 1 && b <= 3)) {
        m_phase = 0;
        ResultMenu(0);
    }
}
