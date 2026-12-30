// PC port override of src/frontend/flow/options.cpp (docs/research/pc-port.md "PC settings"): the options flow
// state also runs the PC SETTINGS screen (port/frontend/pcsettings.cpp): entered with kPcSettingsFlowArg, and the
// screen's page changes come back here as result codes PcSettingsResult takes. Its Confirm / Cancel leave with code 1,
// which returns to the SETTINGS menu as the game's own option screens do. Everything else is the src/ code as it is.
// The pause menu's PC SETTINGS row (port/frontend/pausemenu.cpp) enters with AUDIO's argument 1; ENTER tells them apart
// by the pause menu's cursor, and code 1 then returns to the pause state +0x90. (`m_fromPause` is set when the state was
// entered from +0x90, which is the in-race pause state CB3PauseState, not the main menu: the AUDIO screen gets it as
// its in-race flag.)
//
// Menu-flow state CB3MyBurnoutSettingsDetailState (g_menuFlow+0x400) (config/tu_split.csv tu 146, 0x69460-0x69660,
// .CRT$XCU segment 139: headers H1 H2 H3 H5 H4 H6 H7). The options screen flow: on entry it
// takes a working copy of g_options (+0x18, 0x40 bytes); the screens edit it live and the
// result codes either keep it (3, 0x4A: copy back into g_options, then apply) or only re-apply
// the stored options (0x4B). +0x58 says whether the options were entered from the main menu
// (state +0x90) or from the pause menu.
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/savegame.h"
#include "input/options.h"

#include <port/pcsettings.h>

struct SFlowState174 : CState
{
    SGameOptions m_options;             // +0x18
    bool         m_fromPause;            // +0x58
};

static inline SFlowState174 *View(CB3MyBurnoutSettingsDetailState *s)
{
    return static_cast<SFlowState174 *>(static_cast<CState *>(s));
}

// FUNCTION: 0x00069460
void CB3MyBurnoutSettingsDetailState::OnMessage(int msg, int a, int b, int c)
{
    SFlowState174 *s = View(this);
    switch (msg) {
    case FLOW_MSG_RESULT:
        if (PcSettingsResult(b))        // a PC SETTINGS page change
            break;
        switch (b) {
        case 1:
            if (s->m_fromPause)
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
            if (s->m_fromPause)
                g_menuFlow.SetState(kMenuStatePause, 0);
            else
                g_menuFlow.SetState(kMenuStateMyBurnoutSettings, 0);
            // fall through
        case 0x4A:
            g_options = s->m_options;
            // fall through
        case 0x4B:
            if (s->m_fromPause)
                ((CGameOptions *)&g_options)->ApplySound();
            else
                ((CGameOptions *)&g_options)->Apply();
            break;
        }
        break;

    case FLOW_MSG_ENTER: {
        bool fromMain = (b == (int)&g_menuFlow + 0x90);
        s->m_fromPause = fromMain;
        if (fromMain)
            g_frontEndShared.m_inGameMenu = true;
        s->m_options = g_options;
        switch (c) {
        case 3:
            g_screenMgr.m_myBurnoutSettingsController.Prepare(s->m_fromPause);
            break;
        case 1:
            // the pause menu's PC SETTINGS row shares AUDIO's action (port/frontend/pausemenu.cpp)
            if (s->m_fromPause && PortPausePcSettingsChosen())
                PcSettingsEnter(true);
            else
                g_screenMgr.m_myBurnoutSettingsAudio.Prepare(s->m_fromPause);
            break;
        case 0:
            g_screenMgr.m_myBurnoutSettingsGameplay.Prepare();
            break;
        case kPcSettingsFlowArg:
            PcSettingsEnter(false);
            break;
        }
        break;
    }
    }
}
