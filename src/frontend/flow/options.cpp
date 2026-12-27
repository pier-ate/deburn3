// Menu-flow state of the option screens (CB3MyBurnoutSettingsDetailState, g_menuFlow+0x400). On entry it keeps a copy of g_options (+0x18);
// the screens change g_options directly. Results 3 and 0x4A put the copy back and apply it, 0x4B only applies the
// options as they are, 1 keeps the change. +0x58: opened from the pause menu (state +0x90), not from the driver
// details; the name m_fromPause is wrong.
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
        case 1:
            if (m_fromPause)
                g_menuFlow.SetState(kMenuStatePause, 0);
            else
                g_menuFlow.SetState(kMenuStateMyBurnoutSettings, 0);
            break;
        case 6:
            g_menuFlow.SetState(kMenuStateGame, 0);
            if (g_game.pausedBy >= 0)
                g_game.resumeRequest = g_game.pausedBy;
            break;
        case 3:
            if (m_fromPause)
                g_menuFlow.SetState(kMenuStatePause, 0);
            else
                g_menuFlow.SetState(kMenuStateMyBurnoutSettings, 0);
            // fall through
        case 0x4A:
            g_options = *(SGameOptions *)m_oldOptions;
            // fall through
        case 0x4B:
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
            g_feFade.m_inGameMenu = true;
        *(SGameOptions *)m_oldOptions = g_options;
        switch (c) {
        case 3:
            g_screenMgr.m_myBurnoutSettingsController.Prepare(m_fromPause);
            break;
        case 1:
            g_screenMgr.m_myBurnoutSettingsAudio.Prepare(m_fromPause);
            break;
        case 0:
            g_screenMgr.m_myBurnoutSettingsGameplay.Prepare();
            break;
        }
        break;
    }
    }
}
