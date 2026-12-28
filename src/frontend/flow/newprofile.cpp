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
// Enter: starts the profile screen. Update: runs the save system. Results: 3 = back (to the profile menu 0x338, or to the
// search for saved games 0x4F0 when no profile is in use yet), 4 = on to the main menu 0xC0 with the profile, 0x1A / 0x1B =
// the keyboard was left / the name typed, 0x2E..0x3C = events of the save system; 0x31 also closes the message box.
// The order of the cases must stay.
void CB3MyBurnoutProfileCreateNewState::OnMessage(int msg, int a, int b, int c)
{
    CB3MyBurnoutProfileCreateNewPage *screen = &g_screenMgr.m_myBurnoutProfileCreateNew;
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            if (!g_frontEnd.m_profileResetPending)
                g_menuFlow.SetState(kMenuStateMyBurnoutProfile, 0);
            else
                g_menuFlow.SetState(kMenuStateBootMemoryCard, 0);
            return;
        case 4:
            g_frontEnd.m_profileResetPending = false;
            g_menuFlow.SetState(kMenuStateMainMenu, 0);
            return;
        case 0x31:
            switch (screen->m_state) {
            case 0: case 5: case 0xD: case 0x10:
                screen->m_state = 2;
                if (g_widgetMgr.m_profileMessageBox.m_active)
                    g_widgetMgr.m_profileMessageBox.Release();
                return;
            case 3: case 0xC:
                screen->m_state = 2;
                FeProfileMenuSetup(2, screen);
                return;
            // These do nothing but must stay, as 0x19 below: the game's jump tables (0x68958, 0x688CC) have an entry
            // for them.
            case 2: case 6: case 0xE:
                return;
            }
            return;
        case 0x30: ProcessNewProfileCardEvent(screen, 0x30); return;
        case 0x2E: ProcessNewProfileCardEvent(screen, 0x2E); return;
        case 0x32: ProcessNewProfileCardEvent(screen, 0x32); return;
        case 0x35: ProcessNewProfileCardEvent(screen, 0x35); return;
        case 0x34: ProcessNewProfileCardEvent(screen, 0x34); return;
        case 0x36: ProcessNewProfileCardEvent(screen, 0x36); return;
        case 0x37: ProcessNewProfileCardEvent(screen, 0x37); return;
        case 0x38: ProcessNewProfileCardEvent(screen, 0x38); return;
        case 0x39: ProcessNewProfileCardEvent(screen, 0x39); return;
        case 0x3C: ProcessNewProfileCardEvent(screen, 0x3C); return;
        case 0x3B: ProcessNewProfileCardEvent(screen, 0x3B); return;
        case 0x2F: ProcessNewProfileCardEvent(screen, 0x2F); return;
        case 0x3A: ProcessNewProfileCardEvent(screen, 0x3A); return;
        case 0x33: ProcessNewProfileCardEvent(screen, 0x33); return;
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
        if (g_memCardMaster.m_current)
            g_memCardMaster.m_current->OnMessage(STATEMSG_UPDATE, g_memCardMaster.m_context, 0, 0);
        break;
    case FLOW_MSG_ENTER:
        FeProfileScreenStart(screen);
        break;
    }
}
