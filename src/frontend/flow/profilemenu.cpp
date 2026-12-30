// Menu-flow state of the choice what to do with the profile: load, save, autosave, new (CB3MyBurnoutProfileState, g_menuFlow+0x338).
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
#include "frontend/widgetmgr.h"         // PROFILEANSWER_

// FUNCTION: 0x00069060
// The menu of what to do with the profile, on screen CB3MyBurnoutProfilePage (g_screenMgr+0x17D0). While autosave is off, its
// entry leads to saving under a name, which switches it on.
void CB3MyBurnoutProfileState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_myBurnoutProfile.Activate();
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE_0:
            switch (g_screenMgr.m_myBurnoutProfile.m_selection) {
            case PROFILEANSWER_LOAD:
                g_menuFlow.SetState(kMenuStateMyBurnoutProfileLoad, 0);
                break;
            case PROFILEANSWER_SAVE:
                g_menuFlow.SetState(kMenuStateMyBurnoutProfileSave, 0);
                break;
            case PROFILEANSWER_AUTOSAVE:
                if (g_game.padRumble[0x13])     // no pad: this byte is g_options.autosave (game/savegame.h)
                    g_menuFlow.SetState(kMenuStateMyBurnoutAutoSave, 0);
                else
                    g_menuFlow.SetState(kMenuStateMyBurnoutProfileSave, 1);
                break;
            case PROFILEANSWER_MENU_NEW:
                g_menuFlow.SetState(kMenuStateMyBurnoutProfileCreateNew, 0);
                break;
            }
            break;
        case CFrontEndShared::RESULT_BACK:
            g_menuFlow.SetState(kMenuStateMyBurnout, 0);
            break;
        }
        break;
    }
}
