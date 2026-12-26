// PC port override of src/frontend/flow/C_vt_003AC174.cpp (docs/research/pc-port.md "PC settings"): the options flow
// state also runs the PC SETTINGS screen (port/frontend/pcsettings.cpp): entered with kPcSettingsFlowArg, and the
// screen's page changes come back here as result codes PcSettingsResult takes. Its Confirm / Cancel leave with code 1,
// which returns to the SETTINGS menu as the game's own option screens do. Everything else is the src/ code as it is.
// The pause menu's PC SETTINGS row (port/frontend/pausemenu.cpp) enters with AUDIO's argument 1; ENTER tells them apart
// by the pause menu's cursor, and code 1 then returns to the pause state +0x90. (`m_fromMain` is set when the state was
// entered from +0x90, which is the in-race pause state C_vt_003AC118, not the main menu: the AUDIO screen gets it as
// its in-race flag.)
//
// Menu-flow state C_vt_003AC174 (g_menuFlow+0x400) (config/tu_split.csv tu 146, 0x69460-0x69660,
// .CRT$XCU segment 139: headers H1 H2 H3 H5 H4 H6 H7). The options screen flow: on entry it
// takes a working copy of g_options (+0x18, 0x40 bytes); the screens edit it live and the
// result codes either keep it (3, 0x4A: copy back into g_options, then apply) or only re-apply
// the stored options (0x4B). +0x58 says whether the options were entered from the main menu
// (state +0x90) or from the pause menu.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/savegame.h"
#include "input/options.h"

#include <port/pcsettings.h>

struct SFlowState174 : CState
{
    SGameOptions m_options;             // +0x18
    bool         m_fromMain;            // +0x58
};

static inline SFlowState174 *View(C_vt_003AC174 *s)
{
    return static_cast<SFlowState174 *>(static_cast<CState *>(s));
}

// FUNCTION: 0x00069460
void C_vt_003AC174::OnMessage(int msg, int a, int b, int c)
{
    SFlowState174 *s = View(this);
    switch (msg) {
    case FLOW_MSG_RESULT:
        if (PcSettingsResult(b))        // a PC SETTINGS page change
            break;
        switch (b) {
        case 1:
            if (s->m_fromMain)
                g_menuFlow.SetState(kState_090, 0);
            else
                g_menuFlow.SetState(kState_3C8, 0);
            break;
        case 6:
            g_menuFlow.SetState(kState_030, 0);
            if (g_game.feLocalPlayer >= 0)
                g_game.fe2E1E4 = g_game.feLocalPlayer;
            break;
        case 3:
            if (s->m_fromMain)
                g_menuFlow.SetState(kState_090, 0);
            else
                g_menuFlow.SetState(kState_3C8, 0);
            // fall through
        case 0x4A:
            g_options = s->m_options;
            // fall through
        case 0x4B:
            if (s->m_fromMain)
                ((CGameOptions *)&g_options)->ApplySound();
            else
                ((CGameOptions *)&g_options)->Apply();
            break;
        }
        break;

    case FLOW_MSG_ENTER: {
        bool fromMain = (b == (int)&g_menuFlow + 0x90);
        s->m_fromMain = fromMain;
        if (fromMain)
            g_feFade.m_19fe = true;
        s->m_options = g_options;
        switch (c) {
        case 3:
            g_screenMgr.m_s22C0.Func_82FC0(s->m_fromMain);
            break;
        case 1:
            // the pause menu's PC SETTINGS row shares AUDIO's action (port/frontend/pausemenu.cpp)
            if (s->m_fromMain && PortPausePcSettingsChosen())
                PcSettingsEnter(true);
            else
                g_screenMgr.m_s185C.Func_828F0(s->m_fromMain);
            break;
        case 0:
            g_screenMgr.m_s18B4.Func_84E20();
            break;
        case kPcSettingsFlowArg:
            PcSettingsEnter(false);
            break;
        }
        break;
    }
    }
}
