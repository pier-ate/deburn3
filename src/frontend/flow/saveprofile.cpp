// Menu-flow state of saving a profile under a name (CB3MyBurnoutProfileSaveState, g_menuFlow+0x368; screen at 0x55AB74,
// g_screenMgr.m_myBurnoutProfileSave).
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
#include "frontend/savescreen.h"
#include "gamemodes/savestate.h"        // g_memCardMaster
#include "core/conv.h"

// The player came here with "yes" to the autosave's question whether to save (screens/autosave.cpp).
#define g_saveFromStart IN_OBJECT(g_game, 0x2d09d, bool *)  // 0x004D423D (g_game+0x2D09D)
void FlowPickNext();                    // 0x64500 (flow/autosave.cpp)

// FUNCTION: 0x00068d00 ?OnMessage@CB3MyBurnoutProfileSaveState@@UAEXHHHH@Z
// Entering opens the screen (with c set it asks first); every frame the save system runs, and its events go to the screen. Back
// leads to the profile menu, or on after an event if the player came here from the autosave.
// The order of the cases and RESULT_OPEN_KEYBOARD must stay (as in 0x68C50). The events that have only a number (0x37, 0x39)
// are never sent on the Xbox (gamemodes/savestate.h).
void CB3MyBurnoutProfileSaveState::OnMessage(int msg, int a, int b, int c)
{
    CB3MyBurnoutProfileSavePage *flow = &g_screenMgr.m_myBurnoutProfileSave;
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_BACK:
            if (g_saveFromStart) {
                g_saveFromStart = false;
                FlowPickNext();
                return;
            }
            g_menuFlow.SetState(kMenuStateMyBurnoutProfile, 0);
            return;
        case CFrontEndShared::RESULT_OPEN_KEYBOARD:
            CONV_ALIGN_NEED();      // ONLY-MATCHING
            return;
        case SAVEEVENT_NO_DEVICE:
            // Whatever the screen asked, there is no save device any more: close the question or the keyboard.
            switch (flow->m_step) {
            case CB3MyBurnoutProfileSavePage::STEP_SEARCH:
            case CB3MyBurnoutProfileSavePage::STEP_NO_SPACE:
            case CB3MyBurnoutProfileSavePage::STEP_CHOOSE_SLOT:
            case CB3MyBurnoutProfileSavePage::STEP_ASK_OVERWRITE:
                flow->m_step = CB3MyBurnoutProfileSavePage::STEP_NO_DEVICE;
                if (g_widgetMgr.m_profileMessageBox.m_active)
                    g_widgetMgr.m_profileMessageBox.Release();
                return;
            case CB3MyBurnoutProfileSavePage::STEP_NO_DEVICE:
            case CB3MyBurnoutProfileSavePage::STEP_SAVING:
            case CB3MyBurnoutProfileSavePage::STEP_FORMATTING:
                return;
            case CB3MyBurnoutProfileSavePage::STEP_ASK_FORMAT:
            case CB3MyBurnoutProfileSavePage::STEP_UNUSABLE:
                flow->m_step = CB3MyBurnoutProfileSavePage::STEP_NO_DEVICE;
                ShowSaveMessage(flow, CB3MyBurnoutProfileSavePage::MESSAGE_NONE);
                return;
            case CB3MyBurnoutProfileSavePage::STEP_TYPE_NAME:
                flow->m_step = CB3MyBurnoutProfileSavePage::STEP_NO_DEVICE;
                ShowSaveMessage(flow, CB3MyBurnoutProfileSavePage::MESSAGE_NONE);
                g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
                return;
            }
            return;
        case SAVEEVENT_DEVICE_READY:  ProcessSavePageCardEvent(flow, SAVEEVENT_DEVICE_READY); return;
        case SAVEEVENT_ROOM:          ProcessSavePageCardEvent(flow, SAVEEVENT_ROOM); return;
        case SAVEEVENT_NOT_FORMATTED: ProcessSavePageCardEvent(flow, SAVEEVENT_NOT_FORMATTED); return;
        case SAVEEVENT_SAVED:         ProcessSavePageCardEvent(flow, SAVEEVENT_SAVED); return;
        case SAVEEVENT_SAVE_FAILED:   ProcessSavePageCardEvent(flow, SAVEEVENT_SAVE_FAILED); return;
        case SAVEEVENT_LOAD_FAILED:   ProcessSavePageCardEvent(flow, SAVEEVENT_LOAD_FAILED); return;
        case 0x37:                    ProcessSavePageCardEvent(flow, 0x37); return;
        case SAVEEVENT_SLOTS_READ:    ProcessSavePageCardEvent(flow, SAVEEVENT_SLOTS_READ); return;
        case 0x39:                    ProcessSavePageCardEvent(flow, 0x39); return;
        case SAVEEVENT_FORMATTED:     ProcessSavePageCardEvent(flow, SAVEEVENT_FORMATTED); return;
        case SAVEEVENT_FORMAT_FAILED: ProcessSavePageCardEvent(flow, SAVEEVENT_FORMAT_FAILED); return;
        case SAVEEVENT_NO_ROOM:       ProcessSavePageCardEvent(flow, SAVEEVENT_NO_ROOM); return;
        case SAVEEVENT_UNUSABLE_PROFILE: ProcessSavePageCardEvent(flow, SAVEEVENT_UNUSABLE_PROFILE); return;
        case CFrontEndShared::RESULT_KEYBOARD_DONE:
            ConfirmNameEntry(flow);
            return;
        case CFrontEndShared::RESULT_KEYBOARD_LEFT:
            CancelNameEntry(flow);
            return;
        case SAVEEVENT_DEVICE_ERROR:  ProcessSavePageCardEvent(flow, SAVEEVENT_DEVICE_ERROR); return;
        }
        return;
    case STATEMSG_UPDATE:
        UpdateStateMachine(&g_memCardMaster);
        return;
    case FLOW_MSG_ENTER:
        flow->m_askFirst = c != 0;
        PrepareProfileSavePage(flow);
        return;
    }
}
