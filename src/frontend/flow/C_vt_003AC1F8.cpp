// Menu-flow state C_vt_003AC1F8 (g_menuFlow+0x4F0) (config/tu_split.csv tu 125, 0x66310-0x6648B,
// .CRT$XCU segment 118: headers H1 H2 H3 H5 H4 H6 H7).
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
#include "game/savegame.h"              // ResetSaveFlows
#include "gamemodes/savestate.h"        // g_saveFlow

// FUNCTION: 0x00066310
// The memory-card popup (g_screenMgr+0x3184) while the save flow runs.
void C_vt_003AC1F8::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        PopupScreen().Show();
        break;

    case STATEMSG_UPDATE:
        UpdateStateMachine(&g_saveFlow);
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 0:
            switch (PopupScreen().m_page) {
            case 4:
                g_menuFlow.SetState(kState_350, 0);
                return;
            case 5:
                g_menuFlow.SetState(kState_398, 0);
                return;
            }
            break;
        case 0x2E:
            PopupScreen().Notify(0x2E);
            return;
        case 0x2F:
            if (PopupScreen().m_result == 0) {
                PopupScreen().m_result = 3;
                PopupScreen().Start();
                ResetSaveFlows();
                return;
            }
            break;
        case 0x30:                  // q24x: named and without effect: the game's jump table has an entry of its own for these four (with `break` it has not)
        case 0x31:
        case 0x32:
        case 0x36:
            return;
        case 0x37:
        case 0x3A:
            if (PopupScreen().m_result == 0) {
                PopupScreen().m_result = 2;
                PopupScreen().Start();
                ResetSaveFlows();
                return;
            }
            break;
        }
        break;
    }
}
