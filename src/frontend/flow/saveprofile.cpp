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
#include "frontend/nameentryflow.h"
#include "gamemodes/savestate.h"        // g_memCardMaster
#include "core/conv.h"

#define g_saveFromStart IN_OBJECT(g_game, 0x2d09d, bool *)  // 0x004D423D (g_game+0x2D09D)
void FlowPickNext();                    // 0x64500 (awards.cpp)

// FUNCTION: 0x00068d00 ?OnMessage@CB3MyBurnoutProfileSaveState@@UAEXHHHH@Z
// Enter: opens the screen (its flag = c != 0). Update: runs the save system. Results: 3 = back (to the next flow
// state, or 0x338), 0x1A/0x1B = the keyboard was left / the name typed, 0x2E..0x3C = events of the save system,
// handed to ProcessSavePageCardEvent; 0x31 in sub-states 0/2/4/12 closes the message box, in 9/13/14 shows message 1.
// The order of the cases and case 0x19 must stay (as in 0x68C50).
void CB3MyBurnoutProfileSaveState::OnMessage(int msg, int a, int b, int c)
{
    // The screen at +0x17E4 (0x55AB74, read at 0x68DC4), not its neighbour at +0x17D8 (0x55AB68).
    CB3MyBurnoutProfileSavePage *flow = &g_screenMgr.m_myBurnoutProfileSave;
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            if (g_saveFromStart) {
                g_saveFromStart = false;
                FlowPickNext();
                return;
            }
            g_menuFlow.SetState(kMenuStateMyBurnoutProfile, 0);
            return;
        case 0x19:
            CONV_ALIGN_NEED();      // ONLY-MATCHING
            return;
        case 0x31:
            switch (flow->m_step) {
            case 0: case 2: case 4: case 12:
                flow->m_step = 1;
                if (g_widgetMgr.m_profileMessageBox.m_active)
                    g_widgetMgr.m_profileMessageBox.Release();
                return;
            case 1: case 5: case 10:
                return;
            case 9: case 13:
                flow->m_step = 1;
                ShowSaveMessage(flow, 1);
                return;
            case 14:
                flow->m_step = 1;
                ShowSaveMessage(flow, 1);
                g_widgetMgr.m_onScreenKeyboard.Show(false, 0);
                return;
            }
            return;
        case 0x30: ProcessSavePageCardEvent(flow, 0x30); return;
        case 0x2E: ProcessSavePageCardEvent(flow, 0x2E); return;
        case 0x32: ProcessSavePageCardEvent(flow, 0x32); return;
        case 0x35: ProcessSavePageCardEvent(flow, 0x35); return;
        case 0x34: ProcessSavePageCardEvent(flow, 0x34); return;
        case 0x36: ProcessSavePageCardEvent(flow, 0x36); return;
        case 0x37: ProcessSavePageCardEvent(flow, 0x37); return;
        case 0x38: ProcessSavePageCardEvent(flow, 0x38); return;
        case 0x39: ProcessSavePageCardEvent(flow, 0x39); return;
        case 0x3C: ProcessSavePageCardEvent(flow, 0x3C); return;
        case 0x3B: ProcessSavePageCardEvent(flow, 0x3B); return;
        case 0x2F: ProcessSavePageCardEvent(flow, 0x2F); return;
        case 0x3A: ProcessSavePageCardEvent(flow, 0x3A); return;
        case 0x1B:
            ConfirmNameEntry(flow);
            return;
        case 0x1A:
            ScreenFinishLoadStep(flow);
            return;
        case 0x33: ProcessSavePageCardEvent(flow, 0x33); return;
        }
        return;
    case STATEMSG_UPDATE:
        UpdateStateMachine(&g_memCardMaster);
        return;
    case FLOW_MSG_ENTER:
        flow->m_askFirst = c != 0;
        OpenNameEntry(flow);
        return;
    }
}
