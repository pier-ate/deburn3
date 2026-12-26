// Menu-flow state C_vt_003AC1C0 (g_menuFlow+0x398) (config/tu_split.csv tu 137, 0x68620-0x68980): the
// profile screen (g_screenMgr.m_s1810, C_vt_003ABEF4) after SELECT OPTION -> NEW PROFILE.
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
#include "frontend/screens_016.h"
#include "frontend/screens_017.h"
#include "gamemodes/savestate.h"        // g_saveFlow
#include "core/conv.h"

#define g_race_2D09C IN_OBJECT(g_game, 0x2d09c, bool *)  // 0x004D423C (g_game+0x2D09C: profile reset pending)

// FUNCTION: 0x00068620 ?OnMessage@C_vt_003AC1C0@@UAEXHHHH@Z
// Enter: starts the profile screen. Update: runs the save flow's current state. Results: 3 = back (to state
// 0x338, or 0x4F0 after a profile reset), 4 = on to state 0xC0 (clears the reset flag), 0x1A / 0x1B = the
// name entry confirmed / entered, 0x2E..0x3C = profile-menu keys, 0x31 also closes the message box.
// The case order follows the game's code layout (the key cases are one call each, in the game's order).
void C_vt_003AC1C0::OnMessage(int msg, int a, int b, int c)
{
    C_vt_003ABEF4 *screen = &g_screenMgr.m_s1810;
    SProfileScreenView *view = (SProfileScreenView *)screen;
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            if (!g_race_2D09C)
                g_menuFlow.SetState(kState_338, 0);
            else
                g_menuFlow.SetState(kState_4F0, 0);
            return;
        case 4:
            g_race_2D09C = false;
            g_menuFlow.SetState(kState_0C0, 0);
            return;
        case 0x31:
            switch (view->state) {
            case 0: case 5: case 0xD: case 0x10:
                view->state = 2;
                if (g_widgetMgr.m_w68F0.m_active)
                    g_widgetMgr.m_w68F0.Release();
                return;
            case 3: case 0xC:
                view->state = 2;
                FeProfileMenuSetup(2, screen);
                return;
            // q4x: cases that do nothing, here and 0x19 below: the game's jump tables have an entry of their own for them
            // (0x68958, 0x688CC), which makes the function 16 bytes longer
            case 2: case 6: case 0xE:
                return;
            }
            return;
        case 0x30: FeProfileMenuKey(screen, 0x30); return;
        case 0x2E: FeProfileMenuKey(screen, 0x2E); return;
        case 0x32: FeProfileMenuKey(screen, 0x32); return;
        case 0x35: FeProfileMenuKey(screen, 0x35); return;
        case 0x34: FeProfileMenuKey(screen, 0x34); return;
        case 0x36: FeProfileMenuKey(screen, 0x36); return;
        case 0x37: FeProfileMenuKey(screen, 0x37); return;
        case 0x38: FeProfileMenuKey(screen, 0x38); return;
        case 0x39: FeProfileMenuKey(screen, 0x39); return;
        case 0x3C: FeProfileMenuKey(screen, 0x3C); return;
        case 0x3B: FeProfileMenuKey(screen, 0x3B); return;
        case 0x2F: FeProfileMenuKey(screen, 0x2F); return;
        case 0x3A: FeProfileMenuKey(screen, 0x3A); return;
        case 0x33: FeProfileMenuKey(screen, 0x33); return;
        case 0x1B:
            FeProfileNameEntered(screen);
            return;
        case 0x1A:
            FeProfileNameConfirm(screen);
            return;
        case 0x19:
            return;
        }
        break;
    case STATEMSG_UPDATE:
        if (g_saveFlow.m_current)
            g_saveFlow.m_current->OnMessage(STATEMSG_UPDATE, g_saveFlow.m_context, 0, 0);
        break;
    case FLOW_MSG_ENTER:
        FeProfileScreenStart(screen);
        break;
    }
}
