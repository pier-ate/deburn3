// The menu flow's saving state after an event (CB3AutoSaveState, g_menuFlow+0x4D8), and the choice of the state after it.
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
#include "frontend/posteventpage.h"
#include "frontend/flowscreens.h"
#include "frontend/raceresults.h"       // g_frontEndRequest
#include "frontend/online/gameoptions.h"                // g_calculatedData
#include "game/eventrequest.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "frontend/helpbar.h"
#include "vehicle/snapshotbuffer.h"
#include <string.h>

// FUNCTION: 0x00064500
// Picks the next menu-flow state from the request flags. The 0x3D only means "begin with the kind of game": that state
// (flow/twoplayer.cpp) asks whether it is 3.
__declspec(noinline) void FlowPickNext()
{
    if (g_frontEndRequest.m_inSeries) {
        g_menuFlow.SetState(kMenuStateAwardPresentation, 0);
    } else if (g_frontEndRequest.m_online) {
        g_menuFlow.SetState(kMenuStateOnlineLoginToLobby, 0);
    } else if (!g_frontEndRequest.m_twoPlayers && !g_frontEndRequest.m_teams && !g_frontEndRequest.m_crashParty) {
        g_menuFlow.SetState(kMenuStateAwardPresentation, 0);
    } else {
        g_menuFlow.SetState(kMenuStateTwoPlayerModeSelect, 0x3D);
    }
}

// Set when the autosave screen (m_autoSave) is left to save under a name, not to go on.
#define g_saveFromStart IN_OBJECT(g_game, 0x2d09d, bool *)  // 0x004D423D (g_game+0x2D09D)
extern CStateMachine g_memCardSlave;  // 0x003F9A30 (vtable 0x3AAE00)
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
extern const unsigned short kFeBlankText[];             // 0x0038E8A8 (screens/autosave.cpp)
static const CgsID kFlowMasterIdle   = 0x93CB4D00AA95607Fui64;    // g_memCardMaster
static const CgsID kFlowSlaveIdle = 0x93D12267889D607Fui64;    // g_memCardSlave
#define g_flowSaveScr g_screenMgr.m_autoSave
#define g_flowSaveScrState g_flowSaveScr.m_state   // 0x0055C508

// An empty helper called from the inner switches' empty cases 3 and 4 (probably a trace call that the retail build leaves
// out). Both cases and the calls must stay.
static void FlowSaveNop()
{
}

// The save device is gone: closes the message, the help line and the prompts, and stops both state machines of the save system.
static __forceinline void CloseAndIdleSaveFlows()
{
    g_flowSaveScrState = CB3AutoSavePage::STATE_NOT_FOUND;
    if (g_widgetMgr.m_profileMessageBox.m_active)
        g_widgetMgr.m_profileMessageBox.Release();
    if (g_widgetMgr.m_helpBar.m_active)
        g_widgetMgr.m_helpBar.Release();
    g_singleHelp.list.pos = 0;
    g_singleHelp.list.count = 1;
    g_singleHelp.text = kFeBlankText;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    g_widgetMgr.m_prompts.Prepare(HINT_CHANGE | HINT_CONFIRM, PADARROW_UP_DOWN);
    g_memCardMaster.SetState(kFlowMasterIdle, 0);
    g_memCardSlave.SetState(kFlowSlaveIdle, 0);
}

// FUNCTION: 0x00064580 ?OnMessage@CB3AutoSaveState@@UAEXHHHH@Z
// Entering opens the autosave screen (g_screenMgr+0x3174), unless nothing was won that has to be saved. While it is up, the
// state runs the save system and hands its events to the screen. The events that have only a number are never sent on the Xbox
// (gamemodes/savestate.h), and no code sets the screen's state 4.
void CB3AutoSaveState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case STATEMSG_NOTIFY:
        switch (b) {
        case CFrontEndShared::RESULT_DONE_2:
            if (g_saveFromStart) {
                g_menuFlow.SetState(kMenuStateMyBurnoutProfileSave, 0);
                return;
            }
            FlowPickNext();
            return;
        case SAVEEVENT_NO_DEVICE:
            // The screen gives up, but only when the save device has finished what it does.
            switch (g_flowSaveScrState) {
            case CB3AutoSavePage::STATE_SEARCH: {
                int dev = g_saveDevice.m_state;
                if (dev != SAVESTATE_IDLE && dev != SAVESTATE_ERROR) {
                    g_flowSaveScrState = CB3AutoSavePage::STATE_WAIT_DEVICE;
                    break;
                }
                CloseAndIdleSaveFlows();
                break;
            }
            case CB3AutoSavePage::STATE_NOT_FOUND:
                FlowSaveNop();
                break;
            case 4:
                FlowSaveNop();
                break;
            }
            break;          // must be `break`, not `return`, also in case SAVEEVENT_NOT_FORMATTED
        case SAVEEVENT_DEVICE_READY:
            switch (g_flowSaveScrState) {
            case CB3AutoSavePage::STATE_SEARCH:
                return;
            case CB3AutoSavePage::STATE_NOT_FOUND:
                FlowSaveNop();
                break;
            case 4:
                FlowSaveNop();
                break;
            }
            return;
        case SAVEEVENT_ROOM:
            g_flowSaveScr.OnSaveEvent(SAVEEVENT_ROOM);
            return;
        case SAVEEVENT_NOT_FORMATTED:
            switch (g_flowSaveScrState) {
            case CB3AutoSavePage::STATE_SEARCH: {
                int dev = g_saveDevice.m_state;
                if (dev != SAVESTATE_IDLE && dev != SAVESTATE_ERROR) {
                    g_flowSaveScrState = CB3AutoSavePage::STATE_WAIT_DEVICE;
                    break;
                }
                CloseAndIdleSaveFlows();
                break;
            }
            case CB3AutoSavePage::STATE_NOT_FOUND:
                FlowSaveNop();
                break;
            case 4:
                FlowSaveNop();
                break;
            }
            break;
        case SAVEEVENT_SAVED:
            g_flowSaveScr.OnSaveEvent(SAVEEVENT_SAVED);
            return;
        case SAVEEVENT_SAVE_FAILED:
            g_flowSaveScr.OnSaveEvent(SAVEEVENT_SAVE_FAILED);
            return;
        case SAVEEVENT_LOAD_FAILED:
            g_flowSaveScr.OnSaveEvent(SAVEEVENT_LOAD_FAILED);
            return;
        case 0x37:
            g_flowSaveScr.OnSaveEvent(0x37);
            return;
        case SAVEEVENT_SLOTS_READ:
            g_flowSaveScr.OnSaveEvent(SAVEEVENT_SLOTS_READ);
            return;
        case 0x39:
            g_flowSaveScr.OnSaveEvent(0x39);
            return;
        case SAVEEVENT_FORMATTED:
            g_flowSaveScr.OnSaveEvent(SAVEEVENT_FORMATTED);
            return;
        case SAVEEVENT_FORMAT_FAILED:
            g_flowSaveScr.OnSaveEvent(SAVEEVENT_FORMAT_FAILED);
            return;
        case SAVEEVENT_NO_ROOM:
            g_flowSaveScr.OnSaveEvent(SAVEEVENT_NO_ROOM);
            return;
        case SAVEEVENT_UNUSABLE_PROFILE:
            g_flowSaveScr.OnSaveEvent(SAVEEVENT_UNUSABLE_PROFILE);
            return;
        }
        return;

    case STATEMSG_UPDATE:
        UpdateStateMachine(&g_memCardMaster);
        return;

    case STATEMSG_ENTER:
        // Must stay one if / else if / else chain without returns in the arms.
        if (!g_frontEndRequest.m_countsForProfile && !g_frontEndRequest.m_newRecord)
            FlowPickNext();
        else if (g_gameMode == GAMEMODE_CAR_VIEWER)
            g_menuFlow.SetState(kMenuStateMainMenu, 0);
        else
            g_flowSaveScr.Activate();
        return;
    }
}
#include "app/feloader.h"
#include "camera/cartables.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "frontend/rewardtext.h"
#include "frontend/fecommon.h"
#include "frontend/screenviews.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"
#include "app/feloader.h"
#include "camera/cartables.h"
#include "core/textbank.h"
#include "frontend/rewardtext.h"
#include "frontend/fecommon.h"
#include "frontend/screenviews.h"
#include "frontend/widgetmgr.h"
