// C_vt_003AC134: the game's source file of row 145 of config/xcu/header_profiles.csv. Part of flow_006.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "gamemodes/savestate.h"        // g_saveFlow

// FUNCTION: 0x00067d80
// (match: the choice==2 case carries its own SetState+return, which stops the compiler tail-merging the 138 calls)
// The debug unlock menu (C_vt_003ABFBC, g_screenMgr+0xF14). Choices 2 and 3 open the race-award
// views (state +0x260); anything else, or "back", returns to +0x138.
void C_vt_003AC134::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        UnlockMenu().choice = 0;
        UnlockMenu().m_08 = 0;
        UnlockMenu().m_0C = 0;
        g_screenMgr.m_s0F14.Activate();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 2:
            switch (UnlockMenu().choice) {
            case 2:
                g_frontEndRequest.m_crashEvent = false;
                g_frontEndRequest.m_countsForProfile = true;
                g_frontEndRequest.m_statRows = 9;
                g_menuFlow.SetState(kState_260, 0);
                return;
            case 3:
                g_frontEndRequest.m_crashEvent = true;
                g_frontEndRequest.m_countsForProfile = true;
                g_frontEndRequest.m_statRows = 0;
                break;
            default:
                g_menuFlow.SetState(kState_138, 0);
                return;
            }
            g_menuFlow.SetState(kState_260, 0);
            break;

        case 3:
            g_menuFlow.SetState(kState_138, 0);
            break;
        }
        break;
    }
}
