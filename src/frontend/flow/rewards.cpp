// Menu-flow state of the REWARDS menu (CB3MyBurnoutRewardsState, g_menuFlow+0x318): the menu, and a screen or film for the chosen
// entry; m_phase says which one is open.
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
#include "frontend/feicons.h"
#include "core/conv.h"

// FUNCTION: 0x000692b0
void CB3MyBurnoutRewardsState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_INIT:
        g_screenMgr.m_myBurnoutRewards.m_cursor = 0;
        break;

    case FLOW_MSG_ENTER:
        OpenRewardsList();
        m_phase = PHASE_MENU;
        break;

    case FLOW_MSG_RESULT:
        switch (m_phase) {
        case PHASE_MENU:
            ResultMenu(b);
            return;
        case PHASE_SUB_SCREEN:
            ResultSub(b);
            return;
        case PHASE_MOVIE:
            ResultMovie(b);
            return;
        }
        break;
    }
}

// FUNCTION: 0x00069340
// A result from the list: "accept" opens the entry's screen, "back" returns to the driver details.
// Setting m_phase must stand once, after the switch.
void CB3MyBurnoutRewardsState::ResultMenu(int result)
{
    CONV_STACK_THIS();                  // ONLY-MATCHING
    if (result != CFrontEndShared::RESULT_DONE_0) {
        if (result != CFrontEndShared::RESULT_BACK)
            return;
        g_menuFlow.SetState(kMenuStateMyBurnout, 0);
        return;
    }
    switch (g_screenMgr.m_myBurnoutRewards.m_cursor) {
    case ENTRY_TROPHIES:
        g_screenMgr.m_myBurnoutRewardsTrophies.Show();
        break;
    case ENTRY_GARAGE:
        g_screenMgr.m_myBurnoutRewardsCar.Show();
        break;
    case ENTRY_SIGNATURES:
        // The same screen shows three collections, not only the headlines.
        g_screenMgr.m_myBurnoutRewardsHeadlines.Show(FEICONKIND_SIGNATURE);
        break;
    case ENTRY_SPECIAL_EVENTS:
        g_screenMgr.m_myBurnoutRewardsHeadlines.Show(FEICONKIND_POSTCARD);
        break;
    case ENTRY_HEADLINES:
        g_screenMgr.m_myBurnoutRewardsHeadlines.Show(FEICONKIND_HEADLINE);
        break;
    }
    m_phase = PHASE_SUB_SCREEN;
}

// FUNCTION: 0x000693f0
// A result of the entry's screen: back to the menu, or plays the film of the chosen trophy. The case for back must stand first.
void CB3MyBurnoutRewardsState::ResultSub(int result)
{
    switch (result) {
    case CFrontEndShared::RESULT_BACK:
        OpenRewardsList();
        m_phase = PHASE_MENU;
        return;
    case CFrontEndShared::RESULT_DONE_0:
    case CFrontEndShared::RESULT_DONE_2:
        if (g_screenMgr.m_myBurnoutRewards.m_cursor == ENTRY_TROPHIES) {
            g_screenMgr.m_movie.Play(g_screenMgr.m_myBurnoutRewardsTrophies.m_group, CB3MoviePage::KIND_TAKEDOWN_TARGET, 1);
            m_phase = PHASE_MOVIE;
        }
        break;
    }
}

// FUNCTION: 0x00069440
// The film is over (or skipped): opens the entry's screen again, as if it had just been chosen in the menu. The odd form of the
// test must stay.
void CB3MyBurnoutRewardsState::ResultMovie(int result)
{
    if (result == CFrontEndShared::RESULT_DONE_0 || (result > CFrontEndShared::RESULT_DONE && result <= CFrontEndShared::RESULT_BACK)) {
        m_phase = PHASE_MENU;
        ResultMenu(CFrontEndShared::RESULT_DONE_0);
    }
}
