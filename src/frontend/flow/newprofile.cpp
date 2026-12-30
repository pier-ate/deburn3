// Menu-flow state of making a new profile (CB3MyBurnoutProfileCreateNewState, g_menuFlow+0x398; screen CB3MyBurnoutProfileCreateNewPage, g_screenMgr.m_myBurnoutProfileCreateNew).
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
#include "frontend/openprofile.h"
#include "frontend/newprofile.h"
#include "gamemodes/savestate.h"        // g_memCardMaster
#include "core/conv.h"

// FUNCTION: 0x00068620 ?OnMessage@CB3MyBurnoutProfileCreateNewState@@UAEXHHHH@Z
// Entering starts the profile screen; every frame the save system runs, and its events go to the screen. Back leads to the
// profile menu, or to the search for saved games when no profile is in use yet; the finished profile to the main menu.
// The order of the cases must stay.
void CB3MyBurnoutProfileCreateNewState::OnMessage(int msg, int a, int b, int c)
{
    CB3MyBurnoutProfileCreateNewPage *screen = &g_screenMgr.m_myBurnoutProfileCreateNew;
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_BACK:
            if (!g_frontEnd.m_profileResetPending)
                g_menuFlow.SetState(kMenuStateMyBurnoutProfile, 0);
            else
                g_menuFlow.SetState(kMenuStateBootMemoryCard, 0);
            return;
        case CFrontEndShared::RESULT_PROFILE_READY:
            g_frontEnd.m_profileResetPending = false;
            g_menuFlow.SetState(kMenuStateMainMenu, 0);
            return;
        case SAVEEVENT_NO_DEVICE:
            // Whatever the screen asked, there is no save device any more.
            switch (screen->m_state) {
            case CB3MyBurnoutProfileCreateNewPage::STATE_SEARCH:
            case CB3MyBurnoutProfileCreateNewPage::STATE_CHOOSE_SLOT:
            case CB3MyBurnoutProfileCreateNewPage::STATE_ASK_FORMAT:
            case CB3MyBurnoutProfileCreateNewPage::STATE_UNUSABLE:
                screen->m_state = CB3MyBurnoutProfileCreateNewPage::STATE_NO_DEVICE;
                if (g_widgetMgr.m_profileMessageBox.m_active)
                    g_widgetMgr.m_profileMessageBox.Release();
                return;
            case CB3MyBurnoutProfileCreateNewPage::STATE_NO_SPACE:
            case CB3MyBurnoutProfileCreateNewPage::STATE_ASK_OVERWRITE:
                screen->m_state = CB3MyBurnoutProfileCreateNewPage::STATE_NO_DEVICE;
                FeProfileMenuSetup(2, screen);      // there is no message 2: it only closes the box
                return;
            // These do nothing but must stay, as RESULT_OPEN_KEYBOARD below: the game's jump tables (0x68958, 0x688CC)
            // have an entry for them.
            case CB3MyBurnoutProfileCreateNewPage::STATE_NO_DEVICE:
            case CB3MyBurnoutProfileCreateNewPage::STATE_SAVING:
            case CB3MyBurnoutProfileCreateNewPage::STATE_FORMATTING:
                return;
            }
            return;
        case SAVEEVENT_DEVICE_READY:  ProcessNewProfileCardEvent(screen, SAVEEVENT_DEVICE_READY); return;
        case SAVEEVENT_ROOM:          ProcessNewProfileCardEvent(screen, SAVEEVENT_ROOM); return;
        // The events that have only a number are never sent on the Xbox (gamemodes/savestate.h).
        case SAVEEVENT_NOT_FORMATTED: ProcessNewProfileCardEvent(screen, SAVEEVENT_NOT_FORMATTED); return;
        case SAVEEVENT_SAVED:         ProcessNewProfileCardEvent(screen, SAVEEVENT_SAVED); return;
        case SAVEEVENT_SAVE_FAILED:   ProcessNewProfileCardEvent(screen, SAVEEVENT_SAVE_FAILED); return;
        case SAVEEVENT_LOAD_FAILED:   ProcessNewProfileCardEvent(screen, SAVEEVENT_LOAD_FAILED); return;
        case 0x37:                    ProcessNewProfileCardEvent(screen, 0x37); return;
        case SAVEEVENT_SLOTS_READ:    ProcessNewProfileCardEvent(screen, SAVEEVENT_SLOTS_READ); return;
        case 0x39:                    ProcessNewProfileCardEvent(screen, 0x39); return;
        case SAVEEVENT_FORMATTED:     ProcessNewProfileCardEvent(screen, SAVEEVENT_FORMATTED); return;
        case SAVEEVENT_FORMAT_FAILED: ProcessNewProfileCardEvent(screen, SAVEEVENT_FORMAT_FAILED); return;
        case SAVEEVENT_NO_ROOM:       ProcessNewProfileCardEvent(screen, SAVEEVENT_NO_ROOM); return;
        case SAVEEVENT_UNUSABLE_PROFILE: ProcessNewProfileCardEvent(screen, SAVEEVENT_UNUSABLE_PROFILE); return;
        case SAVEEVENT_DEVICE_ERROR:  ProcessNewProfileCardEvent(screen, SAVEEVENT_DEVICE_ERROR); return;
        case CFrontEndShared::RESULT_KEYBOARD_DONE:
            FeProfileNameEntered(screen);
            return;
        case CFrontEndShared::RESULT_KEYBOARD_LEFT:
            FeProfileNameCancel(screen);
            return;
        case CFrontEndShared::RESULT_OPEN_KEYBOARD:
            return;
        }
        break;
    case STATEMSG_UPDATE:
        if (g_memCardMaster.m_current)
            g_memCardMaster.m_current->OnMessage(STATEMSG_UPDATE, g_memCardMaster.m_context, 0, 0);
        break;
    case FLOW_MSG_ENTER:
        FeProfileScreenStart(screen);
        break;
    }
}
