// Menu-flow state of the main menu (CB3MainMenuState, g_menuFlow+0xC0).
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
#include "frontend/online/onlinefe.h"
#include "audio/soundmgr.h"
#include "game/gameobj.h"
#include "game/teamcrashtally.h"
#include "game/savegame.h"
#include "core/textbank.h"
#include "net/netvoice.h"
#include "vehicle/netsnapshot.h"
#include "app/racetask.h"
#include "frontend/online/lobbypage.h"

void MainMenuNextPage(int c);                                 // 0x00067B40, below
bool __stdcall PrepareMainMenuPage(CScreenMgr *mgr);             // 0x00077DC0 (screens/mainmenu.cpp): opens the main menu; returns true

// FUNCTION: 0x00067a90
// On enter, stamps the time and either goes on to state +0x4F0 (g_game+0x2D09C set: the profile was reset) or
// releases the pads, clears the screen manager's flags and opens the main menu.
void CB3MainMenuState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_RESULT:
        if (b == 0)
            MainMenuNextPage(c);
        break;

    case FLOW_MSG_ENTER:
        *(float *)m_data = g_audioTime;
        g_game.input.MarkActive(-1);
        if (*(bool *)((char *)&g_game + 0x2D09C)) {
            g_menuFlow.SetState(kMenuStateBootMemoryCard, 0);
        } else {
            g_game.input.ReleasePlayers();
            g_onlineMenus = false;
            *((bool *)&g_screenMgr + 8) = false;
            *((bool *)&g_screenMgr + 9) = false;
            *((bool *)&g_screenMgr + 10) = false;
            *((bool *)&g_screenMgr + 11) = false;
            *((bool *)&g_screenMgr + 12) = false;
            PrepareMainMenuPage(&g_screenMgr);
        }
        break;

    case FLOW_MSG_INIT:
        *(int *)((char *)&g_screenMgr + 4) = 0;
        break;
    }
}

// FUNCTION: 0x00067b40
// An entry of the main menu was chosen on pad c: names the player (both players in entry 2) from the profile or by
// the default text, sets the game mode and goes to the entry's flow state. g_screenMgr+4 is the entry's number:
// 0 world tour, 1 single event, 2 two players, 3 online, 4 driver details.
void MainMenuNextPage(int c)
{
    CViewSlot *slot0 = (CViewSlot *)& g_racePad;
    *((bool *)& g_game + 0x7BA7) = true;
    g_onlineActivePlayer = (signed char) c;
    if (g_netComms.m_voip != 0)
        VoipControl(g_netComms.m_voip, 0x706F7274, c);
    switch (*(int *)((char *)& g_screenMgr + 4)) {
    case 0 :
        if (g_profile != 0)
            slot0->SetName(g_profile->name);
        else
            slot0->SetName(g_textBank->strings[0x690 / 4]);
        g_gameMode = 0;
        g_menuFlow.SetState(kMenuStateCrashNav, 0);
        break;
    case 1 :
        if (g_profile != 0)
            slot0->SetName(g_profile->name);
        else
            slot0->SetName(g_textBank->strings[0x690 / 4]);
        g_gameMode = 1;
        g_menuFlow.SetState(kMenuStateOnePlayerModeSelect, 0);
        break;
    case 2 :
        {
            const UTF16 *name2;
            if (g_profile != 0) {
                SProfileRecord *c0 = g_profile;
                slot0->SetName((const UTF16 *)((char *)c0 + 0x1A));
                name2 = (const UTF16 *)((char *)c0 + 0x2C);
            } else {
                slot0->SetName(g_textBank->strings[0x690 / 4]);
                name2 = g_textBank->strings[0x694 / 4];
            }
            ((CViewSlot *)& g_racePad2)->SetName(name2);
            // both players' totals; number 0 (0x4D4960) must be cleared first
            TeamCrashTally().m_numbers[1] = TeamCrashTally().m_numbers[0] = 0;
            g_gameMode = 2;
            g_menuFlow.SetState(kMenuStateTwoPlayerModeSelect, 0);
            break;
        }
    case 3 :
        if (g_profile != 0)
            slot0->SetName(g_profile->name);
        else
            slot0->SetName(g_textBank->strings[0x690 / 4]);
        g_onlineMenus = true;
        g_gameMode = 3;
        g_menuFlow.SetState(kMenuStateOnlineOpenConnection, 0);
        break;
    case 4 :
        g_menuFlow.SetState(kMenuStateMyBurnout, 2);
        break;
    }
}
