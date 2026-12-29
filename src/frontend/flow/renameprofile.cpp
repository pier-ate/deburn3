// Menu-flow state of changing the profile's name (CB3MyBurnoutProfileRenameState, g_menuFlow+0x380).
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
#include "core/conv.h"

// FUNCTION: 0x00068c50
// Shows screen CB3MyBurnoutProfileRenamePage (g_screenMgr+0x180C) and forwards the keyboard's results back to it. The case
// RESULT_OPEN_KEYBOARD probably held code in the original that the compiler dropped; it must stay.
void CB3MyBurnoutProfileRenameState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_myBurnoutProfileRename.Show();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_BACK:
            g_menuFlow.SetState(kMenuStateMyBurnoutProfile, 0);
            return;
        case CFrontEndShared::RESULT_OPEN_KEYBOARD:
            CONV_ALIGN_NEED();      // ONLY-MATCHING
            break;
        case CFrontEndShared::RESULT_KEYBOARD_DONE:     // must stand before the next one (0x68C9B, 0x68CA7)
            g_screenMgr.m_myBurnoutProfileRename.OnKeyboardDone();
            return;
        case CFrontEndShared::RESULT_KEYBOARD_LEFT:
            g_screenMgr.m_myBurnoutProfileRename.OnKeyboardCancel();
            return;
        }
        break;
    }
}
