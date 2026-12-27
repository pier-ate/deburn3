// Menu-flow state of loading a profile (CB3MyBurnoutProfileLoadState, g_menuFlow+0x350; screen CB3MyBurnoutProfileLoadPage, g_screenMgr.m_myBurnoutProfileLoad). The
// names with "delete" are probably wrong.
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

#define g_race_2D09C IN_OBJECT(g_game, 0x2d09c, bool *)  // 0x004D423C (g_game+0x2D09C: profile reset pending)

struct SScreenState;
void SaveMenuKey(SScreenState *s, int key);     // 0x7E660 (screens/choicebox.cpp)

// FUNCTION: 0x00068980 ?OnMessage@CB3MyBurnoutProfileLoadState@@UAEXHHHH@Z
// Enter: opens the screen. Update: runs the save system. Results: 3 = back (to state 0x338, or 0x4F0 after a
// profile reset), 4 = on to state 0xC0 (clears the reset flag), then as event 0x31 (no `break`), 0x2E..0x3A = events
// of the save system (SaveMenuKey); 0x30 in the screen's state 2 changes the message and calls StartLoad (0x18790).
// The order of the cases must stay, and in case 0x30 `return` for 1/4/5/8 but `break` for 3/6/7.
void CB3MyBurnoutProfileLoadState::OnMessage(int msg, int a, int b, int c)
{
    SScreenState *screen = (SScreenState *)&g_screenMgr.m_myBurnoutProfileLoad;
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            if (!g_race_2D09C)
                g_menuFlow.SetState(kMenuStateMyBurnoutProfile, 0);
            else
                g_menuFlow.SetState(kMenuStateBootMemoryCard, 0);
            break;
        case 4:
            g_race_2D09C = false;
            g_menuFlow.SetState(kMenuStateMainMenu, 0);
        case 0x31:
            SaveMenuKey(screen, 0x31);
            break;
        case 0x30:
            // only state 2 acts (the game's tables 0x68C44 and 0x68C38)
            switch (*(int *)((char *)&g_screenMgr.m_myBurnoutProfileLoad + 4)) {
            case 1: case 4: case 5: case 8:
                return;
            case 2: {
                if (g_widgetMgr.m_profileMessageBox.m_active)
                    g_widgetMgr.m_profileMessageBox.Release();
                g_widgetMgr.m_profileMessageBox.Open(false, 0, g_textBank->strings[0x2304 / 4], 0, 0);
                if (*((char *)&g_widgetMgr.m_prompts + 0xA))
                    g_widgetMgr.m_prompts.Release();
                *(int *)((char *)&g_screenMgr.m_myBurnoutProfileLoad + 4) = 1;
                StartLoad();
                break;
            }
            case 3: case 6: case 7:
                break;
            }
            break;
        case 0x32: SaveMenuKey(screen, 0x32); break;
        case 0x2E: SaveMenuKey(screen, 0x2E); break;
        case 0x2F: SaveMenuKey(screen, 0x2F); break;
        case 0x36: SaveMenuKey(screen, 0x36); break;
        case 0x37: SaveMenuKey(screen, 0x37); break;
        case 0x38: SaveMenuKey(screen, 0x38); break;
        case 0x39: SaveMenuKey(screen, 0x39); break;
        case 0x3A: SaveMenuKey(screen, 0x3A); break;
        case 0x33: SaveMenuKey(screen, 0x33); break;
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
