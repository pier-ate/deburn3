// Menu-flow state of the question whether to switch autosave off (CB3MyBurnoutAutoSaveState, g_menuFlow+0x460).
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
#include "frontend/frontendrequest.h"
#include "gamemodes/savestate.h"        // g_memCardMaster

// FUNCTION: 0x00067d10
// Screen CB3MyBurnoutAutoSavePage (g_screenMgr+0x2320) while the save system runs; then back to the profile menu.
void CB3MyBurnoutAutoSaveState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_myBurnoutAutoSave.Activate();
        break;

    case STATEMSG_UPDATE:
        UpdateStateMachine(&g_memCardMaster);
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE:
            g_menuFlow.SetState(kMenuStateMyBurnoutProfile, 0);
            break;
        }
        break;
    }
}

