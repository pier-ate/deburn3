// Menu-flow state C_vt_003AC1EC (g_menuFlow+0x368) (config/tu_split.csv tu 140, 0x68D00-0x69060, .CRT$XCU
// segment 133: headers H1 H2 H3 H5 H4 H6 H7). Vtable 0x3AC1EC slot 0 is 0x68D00: the OnMessage that the MVP
// play session trapped as va=? (bugs 14/15). This state is the name-entry (profile creation) prompt: it
// drives the flow object at 0x55AB74 (g_screenMgr.m_s17E4) through its key states.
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
#include "gamemodes/savestate.h"        // g_saveFlow
#include "core/conv.h"

#define g_fe_4D423D IN_OBJECT(g_game, 0x2d09d, bool *)  // 0x004D423D (g_game+0x2D09D)
void FlowPickNext();                    // 0x64500 (flow_003.cpp)

// FUNCTION: 0x00068d00 ?OnMessage@C_vt_003AC1EC@@UAEXHHHH@Z
// Enter: opens the name entry (the flag = c != 0). Update: runs the save flow's current state. Results: 3 =
// back (to the next flow state, or 0x338), 0x1A/0x1B = finish the load / confirm the name, 0x2E..0x3C = the
// keys, forwarded to NameEntryKey, 0x31 in sub-states 0/2/4/12 closes the message box, 9/13/14 show message 1.
// Case bodies are in the game's code order; case 0x19 held dead code (jump table entry, as in 0x68C50).
void C_vt_003AC1EC::OnMessage(int msg, int a, int b, int c)
{
    // b3x: 0x68DC4 `mov esi, 0x55AB74` = the name-entry page at +0x17E4; ours passed +0x17D8 (0x55AB68), the save-delete
    // page of state 0x3AC200, so creating a profile opened and drove the wrong menu page.
    SNameEntryFlow *flow = (SNameEntryFlow *)&g_screenMgr.m_s17E4;
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            if (g_fe_4D423D) {
                g_fe_4D423D = false;
                FlowPickNext();
                return;
            }
            g_menuFlow.SetState(kState_338, 0);
            return;
        case 0x19:
            CONV_ALIGN_NEED();
            return;
        case 0x31:
            switch (flow->sub) {
            case 0: case 2: case 4: case 12:
                flow->sub = 1;
                if (g_widgetMgr.m_w68F0.m_active)
                    g_widgetMgr.m_w68F0.Release();
                return;
            case 1: case 5: case 10:
                return;
            case 9: case 13:
                flow->sub = 1;
                ShowSaveMessage(flow, 1);
                return;
            case 14:
                flow->sub = 1;
                ShowSaveMessage(flow, 1);
                g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
                return;
            }
            return;
        case 0x30: NameEntryKey(flow, 0x30); return;
        case 0x2E: NameEntryKey(flow, 0x2E); return;
        case 0x32: NameEntryKey(flow, 0x32); return;
        case 0x35: NameEntryKey(flow, 0x35); return;
        case 0x34: NameEntryKey(flow, 0x34); return;
        case 0x36: NameEntryKey(flow, 0x36); return;
        case 0x37: NameEntryKey(flow, 0x37); return;
        case 0x38: NameEntryKey(flow, 0x38); return;
        case 0x39: NameEntryKey(flow, 0x39); return;
        case 0x3C: NameEntryKey(flow, 0x3C); return;
        case 0x3B: NameEntryKey(flow, 0x3B); return;
        case 0x2F: NameEntryKey(flow, 0x2F); return;
        case 0x3A: NameEntryKey(flow, 0x3A); return;
        case 0x1B:
            ConfirmNameEntry(flow);
            return;
        case 0x1A:
            ScreenFinishLoadStep((SScreenState *)flow);
            return;
        case 0x33: NameEntryKey(flow, 0x33); return;
        }
        return;
    case STATEMSG_UPDATE:
        UpdateStateMachine(&g_saveFlow);
        return;
    case FLOW_MSG_ENTER:
        flow->m_04 = c != 0;
        OpenNameEntry(flow);
        return;
    }
}
