// Menu-flow state of loading a profile (CB3MyBurnoutProfileLoadState, g_menuFlow+0x350; screen CB3MyBurnoutProfileLoadPage,
// g_screenMgr.m_myBurnoutProfileLoad).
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
#include "core/inobject.h"
#include "frontend/flow.h"
#include "frontend/widgetmgr.h"
#include "frontend/newprofile.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"        // g_memCardMaster
#include "core/textbank.h"
#include "core/conv.h"

// FUNCTION: 0x00068980 ?OnMessage@CB3MyBurnoutProfileLoadState@@UAEXHHHH@Z
// Entering opens the screen; every frame the save system runs, and its events go to the screen. Back leads to the profile menu,
// or to the search for saved games when no profile is in use yet; the loaded profile to the main menu (then as event
// SAVEEVENT_NO_DEVICE, there is no `break`).
// The order of the cases must stay, and in SAVEEVENT_DEVICE_READY `return` for 1/4/5/8 but `break` for 3/6/7.
void CB3MyBurnoutProfileLoadState::OnMessage(int msg, int a, int b, int c)
{
    CB3MyBurnoutProfileLoadPage *screen = &g_screenMgr.m_myBurnoutProfileLoad;
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_BACK:
            if (!g_frontEnd.m_profileResetPending)
                g_menuFlow.SetState(kMenuStateMyBurnoutProfile, 0);
            else
                g_menuFlow.SetState(kMenuStateBootMemoryCard, 0);
            break;
        case CFrontEndShared::RESULT_PROFILE_READY:
            g_frontEnd.m_profileResetPending = false;
            g_menuFlow.SetState(kMenuStateMainMenu, 0);
        case SAVEEVENT_NO_DEVICE:
            ProcessLoadPageCardEvent(screen, SAVEEVENT_NO_DEVICE);
            break;
        case SAVEEVENT_DEVICE_READY:
            // Only a screen that had no device starts to load (the game's tables 0x68C44 and 0x68C38). No code sets the
            // states 3, 5 and 7.
            switch (g_screenMgr.m_myBurnoutProfileLoad.m_state) {
            case CB3MyBurnoutProfileLoadPage::STATE_SEARCH:
            case CB3MyBurnoutProfileLoadPage::STATE_CHOOSE_SLOT:
            case 5:
            case CB3MyBurnoutProfileLoadPage::STATE_LOAD_FAILED:
                return;
            case CB3MyBurnoutProfileLoadPage::STATE_NO_DEVICE: {
                if (g_widgetMgr.m_profileMessageBox.m_active)
                    g_widgetMgr.m_profileMessageBox.Release();
                g_widgetMgr.m_profileMessageBox.Open(false, PROFILEBOX_TEXT, g_textBank->strings[TEXT_LOADING], 0, 0);
                if (g_widgetMgr.m_prompts.m_active)
                    g_widgetMgr.m_prompts.Release();
                g_screenMgr.m_myBurnoutProfileLoad.m_state = CB3MyBurnoutProfileLoadPage::STATE_SEARCH;
                StartLoad();
                break;
            }
            case 3:
            case CB3MyBurnoutProfileLoadPage::STATE_LOADED:
            case 7:
                break;
            }
            break;
        // The events that have only a number are never sent on the Xbox (gamemodes/savestate.h).
        case SAVEEVENT_NOT_FORMATTED: ProcessLoadPageCardEvent(screen, SAVEEVENT_NOT_FORMATTED); break;
        case SAVEEVENT_ROOM:         ProcessLoadPageCardEvent(screen, SAVEEVENT_ROOM); break;
        case SAVEEVENT_NO_ROOM:      ProcessLoadPageCardEvent(screen, SAVEEVENT_NO_ROOM); break;
        case SAVEEVENT_LOAD_FAILED:  ProcessLoadPageCardEvent(screen, SAVEEVENT_LOAD_FAILED); break;
        case 0x37:                   ProcessLoadPageCardEvent(screen, 0x37); break;
        case SAVEEVENT_SLOTS_READ:   ProcessLoadPageCardEvent(screen, SAVEEVENT_SLOTS_READ); break;
        case 0x39:                   ProcessLoadPageCardEvent(screen, 0x39); break;
        case SAVEEVENT_UNUSABLE_PROFILE: ProcessLoadPageCardEvent(screen, SAVEEVENT_UNUSABLE_PROFILE); break;
        case SAVEEVENT_DEVICE_ERROR: ProcessLoadPageCardEvent(screen, SAVEEVENT_DEVICE_ERROR); break;
        }
        break;
    case STATEMSG_UPDATE:
        UpdateStateMachine(&g_memCardMaster);
        break;
    case FLOW_MSG_ENTER:
        PrepareProfileLoadPage(&g_screenMgr.m_myBurnoutProfileLoad);
        break;
    }
}
