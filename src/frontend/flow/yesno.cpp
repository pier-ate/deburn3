// Menu-flow state of the question whether to leave the game although unsaved progress is lost (CB3NFSConfirmState, g_menuFlow+0x2B0).
// A state that the game no longer uses.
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
#include "game/b3game.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "app/feloader.h"
#include "frontend/femisc.h"
#include "frontend/feheap.h"
#include "frontend/carpictures.h"
#include "frontend/widgetmgr.h"
#include "frontend/flowscreens.h"

// FUNCTION: 0x00067e50
// Shows CB3NFSConfirmPage (g_screenMgr+0xFF0). A yes ends the program (0x4D5378 is g_game.quit; nothing reads 0x4D53BF), a no
// goes to the extras' film menu. No code is known that enters this state.
void CB3NFSConfirmState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_nfsConfirm.Activate();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE_0:
        case CFrontEndShared::RESULT_DONE_2:
            reinterpret_cast<char *>(&g_game)[0x2E21F] = 1;                 // 0x4D53BF
            g_game.quit = true;
            break;
        case CFrontEndShared::RESULT_BACK:
            g_menuFlow.SetState(kMenuStateMyBurnoutExtras, 0);
            break;
        }
        break;
    }
}
