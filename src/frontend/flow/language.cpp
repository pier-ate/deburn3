// Menu-flow state of the language screen (CB3LanguageSelectState). No code is known that enters it: the game takes the language
// from the console's settings.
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

// The file's own constants, in the game's order.
const float krLanguageScreenIdleSeconds = 10.0f;

// FUNCTION: 0x000677b0
// The language screen (CB3LanguageSelectPage, g_screenMgr+0x3200). Leaves for the main menu when a
// language is picked or after ten idle seconds.
void CB3LanguageSelectState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        m_shownTime = g_timeNow;
        g_screenMgr.m_languageSelect.Activate();
        g_game.input.MarkActive(-1);
        break;

    case STATEMSG_UPDATE:
        if (g_game.input.IdleTime(-1) > krLanguageScreenIdleSeconds) {
            if (g_frontEndShared.m_screen)
                g_frontEndShared.Reset();
            g_menuFlow.SetState(kMenuStateMainMenu, 0);
        }
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE:
            if (g_frontEndShared.m_screen)
                g_frontEndShared.Reset();
            g_menuFlow.SetState(kMenuStateMainMenu, 0);
            break;
        }
        break;
    }
}
