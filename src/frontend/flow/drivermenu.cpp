// Menu-flow state of the driver details menu (CB3MyBurnoutState, g_menuFlow+0x138).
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

// FUNCTION: 0x00069760
// A seven-entry menu on screen CB3MyBurnoutPage (g_screenMgr+0x2F0); each entry leads to a state, and that state comes back
// here with the argument 0, so that m_mode still tells where the menu was opened from.
void CB3MyBurnoutState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_INIT:
        g_screenMgr.m_myBurnout.m_selection = 0;
        break;

    case FLOW_MSG_ENTER:
        g_screenMgr.m_myBurnout.Activate();
        if (c != 0)
            m_mode = c;
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE:
            switch (g_screenMgr.m_myBurnout.m_selection) {
            case ENTRY_PROGRESS: g_menuFlow.SetState(kMenuStateMyBurnoutProgress, 0); return;
            case ENTRY_REWARDS:  g_menuFlow.SetState(kMenuStateMyBurnoutRewards, 0); return;
            case ENTRY_RECORDS:  g_menuFlow.SetState(kMenuStateMyBurnoutRecords, 0); return;
            case ENTRY_PROFILE:  g_menuFlow.SetState(kMenuStateMyBurnoutProfile, 0); return;
            case ENTRY_SETTINGS: g_menuFlow.SetState(kMenuStateMyBurnoutSettings, 0); return;
            case ENTRY_TRAINING: g_menuFlow.SetState(kMenuStateMyBurnoutTraining, 0); return;
            case ENTRY_EXTRAS:   g_menuFlow.SetState(kMenuStateMyBurnoutExtras, 0); return;
            }
            g_menuFlow.SetState(kMenuStateMainMenu, 0);
            break;

        case CFrontEndShared::RESULT_BACK:
            if (m_mode == FROM_WORLD_TOUR)
                g_menuFlow.SetState(kMenuStateCrashNav, 1);
            else
                g_menuFlow.SetState(kMenuStateMainMenu, 0);
            break;
        }
        break;
    }
}
