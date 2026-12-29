// Menu-flow state of the option screens (CB3MyBurnoutSettingsDetailState, g_menuFlow+0x400). On entry it keeps a copy of g_options (+0x18);
// the screens change g_options directly, so that the player hears and sees a change at once. Going back puts the copy back.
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
#include "game/savegame.h"
#include "input/options.h"

// FUNCTION: 0x00069460
void CB3MyBurnoutSettingsDetailState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE:
            if (m_fromPause)
                g_menuFlow.SetState(kMenuStatePause, 0);
            else
                g_menuFlow.SetState(kMenuStateMyBurnoutSettings, 0);
            break;
        case CFrontEndShared::RESULT_RESUME:
            g_menuFlow.SetState(kMenuStateGame, 0);
            if (g_game.pausedBy >= 0)
                g_game.resumeRequest = g_game.pausedBy;
            break;
        case CFrontEndShared::RESULT_BACK:
            if (m_fromPause)
                g_menuFlow.SetState(kMenuStatePause, 0);
            else
                g_menuFlow.SetState(kMenuStateMyBurnoutSettings, 0);
            // fall through
        case CFrontEndShared::RESULT_OPTIONS_UNDONE:
            g_options = *(SGameOptions *)m_oldOptions;
            // fall through
        case CFrontEndShared::RESULT_OPTIONS_CHANGED:
            if (m_fromPause)
                ((CGameOptions *)&g_options)->ApplySound();
            else
                ((CGameOptions *)&g_options)->Apply();
            break;
        }
        break;

    case FLOW_MSG_ENTER: {
        bool fromPause = (b == (int)&g_menuFlow.m_pause);
        m_fromPause = fromPause;
        if (fromPause)
            g_frontEndShared.m_inGameMenu = true;
        *(SGameOptions *)m_oldOptions = g_options;
        switch (c) {
        case SCREEN_CONTROLLERS:
            g_screenMgr.m_myBurnoutSettingsController.Prepare(m_fromPause);
            break;
        case SCREEN_AUDIO:
            g_screenMgr.m_myBurnoutSettingsAudio.Prepare(m_fromPause);
            break;
        case SCREEN_GAMEPLAY:
            g_screenMgr.m_myBurnoutSettingsGameplay.Prepare();
            break;
        }
        break;
    }
    }
}
