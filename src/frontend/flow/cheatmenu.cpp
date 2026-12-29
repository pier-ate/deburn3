// Menu-flow state of the debug/cheat menu (CB3InGameCheatState, g_menuFlow+0xA8).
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
#include "core/rdataconst.h"
#include "frontend/flow.h"

// FUNCTION: 0x00067760
// The debug/cheat menu (screen CB3InGameCheatPage, g_screenMgr+0xC0); "accept" and "back" both return to the pause menu.
void CB3InGameCheatState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_inGameCheat.Activate();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE:
            g_menuFlow.SetState(kMenuStatePause, 0);
            break;
        case CFrontEndShared::RESULT_BACK:
            g_menuFlow.SetState(kMenuStatePause, 0);
            break;
        }
        break;
    }
}
