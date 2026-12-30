// Menu-flow state of the search for saved games at the start (CB3BootMemoryCardState, g_menuFlow+0x4F0).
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
#include "frontend/flowscreens.h"
#include "game/savegame.h"              // ResetSaveFlows
#include "gamemodes/savestate.h"        // g_memCardMaster
#include "frontend/widgetmgr.h"         // PROFILEANSWER_

// FUNCTION: 0x00066310
// Shows the screen at g_screenMgr+0x3184 while the save system runs and hands it the save system's events (0x2E on).
// Leaves for loading a profile or making a new one, as the player answered (m_answer is a PROFILEANSWER_).
void CB3BootMemoryCardState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        g_screenMgr.m_bootMemoryCard.Show();
        break;

    case STATEMSG_UPDATE:
        UpdateStateMachine(&g_memCardMaster);
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case CFrontEndShared::RESULT_DONE_0:
            switch (g_screenMgr.m_bootMemoryCard.m_answer) {
            case PROFILEANSWER_LOAD:
                g_menuFlow.SetState(kMenuStateMyBurnoutProfileLoad, 0);
                return;
            case PROFILEANSWER_NEW:
                g_menuFlow.SetState(kMenuStateMyBurnoutProfileCreateNew, 0);
                return;
            }
            break;
        case SAVEEVENT_ROOM:
            g_screenMgr.m_bootMemoryCard.Notify(SAVEEVENT_ROOM);
            return;
        case SAVEEVENT_NO_ROOM:
            if (g_screenMgr.m_bootMemoryCard.m_message == CB3BootMemoryCardPage::MESSAGE_SEARCH) {
                g_screenMgr.m_bootMemoryCard.m_message = CB3BootMemoryCardPage::MESSAGE_NO_SPACE;
                g_screenMgr.m_bootMemoryCard.Start();
                ResetSaveFlows();
                return;
            }
            break;
        case SAVEEVENT_DEVICE_READY:    // these four must stay, with `return`: the game's jump table has an entry for them
        case SAVEEVENT_NO_DEVICE:
        case SAVEEVENT_NOT_FORMATTED:
        case SAVEEVENT_LOAD_FAILED:
            return;
        case 0x37:                      // these two and NOT_FORMATTED are never sent on the Xbox (gamemodes/savestate.h)
        case SAVEEVENT_UNUSABLE_PROFILE:
            if (g_screenMgr.m_bootMemoryCard.m_message == CB3BootMemoryCardPage::MESSAGE_SEARCH) {
                g_screenMgr.m_bootMemoryCard.m_message = CB3BootMemoryCardPage::MESSAGE_LOAD_OR_NEW;
                g_screenMgr.m_bootMemoryCard.Start();
                ResetSaveFlows();
                return;
            }
            break;
        }
        break;
    }
}
