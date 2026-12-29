// Menu-flow state of the choice of the songs (CB3MyBurnoutSettingsEATraxState, g_menuFlow+0x3E0).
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

// FUNCTION: 0x00069660
// Shows screen CB3MyBurnoutSettingsEATraxPage (g_screenMgr+0x18F0) with its options cleared; accept and back
// both lead to the menu of options.
void CB3MyBurnoutSettingsEATraxState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_myBurnoutSettingsEATrax.m_player = 0;
        g_screenMgr.m_myBurnoutSettingsEATrax.m_preset = 0;
        g_screenMgr.m_myBurnoutSettingsEATrax.m_940 = 0;
        g_screenMgr.m_myBurnoutSettingsEATrax.m_soundtrack = 0;
        g_screenMgr.m_myBurnoutSettingsEATrax.m_playOrder = 1;
        g_screenMgr.m_myBurnoutSettingsEATrax.Activate();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE:
            g_menuFlow.SetState(kMenuStateMyBurnoutSettings, 0);
            break;
        case CFrontEndShared::RESULT_BACK:     // must stay an arm of its own
            g_menuFlow.SetState(kMenuStateMyBurnoutSettings, 0);
            break;
        }
        break;
    }
}
