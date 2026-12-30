// Menu-flow state of the menu of options: gameplay, audio, controllers, songs (CB3MyBurnoutSettingsState, g_menuFlow+0x3C8).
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

// The last item of the menu, the songs: they have a state of their own.
enum { ENTRY_EA_TRAX = 3 };

// 0x3EAF34: which option screen CB3MyBurnoutSettingsDetailState opens for each item of the menu.
static int s_itemArg[] = { CB3MyBurnoutSettingsDetailState::SCREEN_GAMEPLAY, CB3MyBurnoutSettingsDetailState::SCREEN_AUDIO,
                           CB3MyBurnoutSettingsDetailState::SCREEN_CONTROLLERS, 4 };

// FUNCTION: 0x000696d0
// A four-item menu on screen CB3MyBurnoutSettingsPage (g_screenMgr+0x1834).
void CB3MyBurnoutSettingsState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_myBurnoutSettings.Activate();
        break;

    case FLOW_MSG_RESULT: {
        int item = g_screenMgr.m_myBurnoutSettings.m_list.pos;          // must be read before the result is tested
        switch (b) {
        case CFrontEndShared::RESULT_DONE_0:
            if (item == ENTRY_EA_TRAX)
                g_menuFlow.SetState(kMenuStateMyBurnoutSettingsEATrax, 0);
            else
                g_menuFlow.SetState(kMenuStateMyBurnoutSettingsDetail, s_itemArg[item]);
            break;
        case CFrontEndShared::RESULT_BACK:
            g_menuFlow.SetState(kMenuStateMyBurnout, 0);
            break;
        }
        break;
    }
    }
}
