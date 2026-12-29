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
#include "vehicle/snapshotbuffer.h"
#include "app/racetask.h"
#include "frontend/online/lobbypage.h"

void MainMenuNextPage(int pad);                              // 0x00067B40, below
bool __stdcall PrepareMainMenuPage(CScreenMgr *mgr);             // 0x00077DC0 (screens/mainmenu.cpp): opens the main menu; returns true

// FUNCTION: 0x00067a90
// Entering: while no profile is in use yet, on to the search for saved games. Otherwise no pad belongs to a player any more
// (whoever chooses an entry becomes player 1), all the entries are enabled and the menu opens.
void CB3MainMenuState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_RESULT:
        if (b == CFeFade::RESULT_DONE_0)
            MainMenuNextPage(c);
        break;

    case FLOW_MSG_ENTER:
        m_shownTime = g_audioTime;
        g_game.input.MarkActive(-1);
        if (g_frontEnd.m_profileResetPending) {
            g_menuFlow.SetState(kMenuStateBootMemoryCard, 0);
        } else {
            g_game.input.ReleasePlayers();
            g_onlineMenus = false;
            g_screenMgr.m_mainMenu.m_disabled[CB3MainMenuPage::ENTRY_WORLD_TOUR] = false;
            g_screenMgr.m_mainMenu.m_disabled[CB3MainMenuPage::ENTRY_SINGLE_EVENT] = false;
            g_screenMgr.m_mainMenu.m_disabled[CB3MainMenuPage::ENTRY_MULTIPLAYER] = false;
            g_screenMgr.m_mainMenu.m_disabled[CB3MainMenuPage::ENTRY_XBOX_LIVE] = false;
            g_screenMgr.m_mainMenu.m_disabled[CB3MainMenuPage::ENTRY_DRIVER_DETAILS] = false;
            PrepareMainMenuPage(&g_screenMgr);
        }
        break;

    case FLOW_MSG_INIT:
        g_screenMgr.m_mainMenu.m_entry = CB3MainMenuPage::ENTRY_WORLD_TOUR;
        break;
    }
}

// FUNCTION: 0x00067b40
// An entry of the main menu was chosen on a pad: that pad is player 1's from now on. Names the player (or both players) from
// the profile or by the default text, sets the game mode and goes to the entry's flow state.
void MainMenuNextPage(int pad)
{
    CViewSlot *slot0 = (CViewSlot *)& g_racePad;
    g_game.input.padAssigned[0] = true;
    g_padOfPlayer1 = (signed char) pad;
    if (g_netComms.m_voip != 0)
        VoipControl(g_netComms.m_voip, 0x706F7274, pad);        // 'port': the pad with the headset
    switch (g_screenMgr.m_mainMenu.m_entry) {
    case CB3MainMenuPage::ENTRY_WORLD_TOUR:
        if (g_profile != 0)
            slot0->SetName(g_profile->name);
        else
            slot0->SetName(g_textBank->strings[TEXT_P1]);
        g_gameMode = GAMEMODE_WORLD_TOUR;
        g_menuFlow.SetState(kMenuStateCrashNav, 0);
        break;
    case CB3MainMenuPage::ENTRY_SINGLE_EVENT:
        if (g_profile != 0)
            slot0->SetName(g_profile->name);
        else
            slot0->SetName(g_textBank->strings[TEXT_P1]);
        g_gameMode = GAMEMODE_SINGLE_EVENT;
        g_menuFlow.SetState(kMenuStateOnePlayerModeSelect, 0);
        break;
    case CB3MainMenuPage::ENTRY_MULTIPLAYER:
        {
            const UTF16 *name2;
            if (g_profile != 0) {
                SProfileRecord *profile = g_profile;
                slot0->SetName(profile->playerNames[0]);
                name2 = profile->playerNames[1];
            } else {
                slot0->SetName(g_textBank->strings[TEXT_P1]);
                name2 = g_textBank->strings[TEXT_P2];
            }
            ((CViewSlot *)& g_racePad2)->SetName(name2);
            // both players' totals; number 0 (0x4D4960) must be cleared first
            g_teamCrashWins[1] = g_teamCrashWins[0] = 0;
            g_gameMode = GAMEMODE_MULTIPLAYER;
            g_menuFlow.SetState(kMenuStateTwoPlayerModeSelect, 0);
            break;
        }
    case CB3MainMenuPage::ENTRY_XBOX_LIVE:
        if (g_profile != 0)
            slot0->SetName(g_profile->name);
        else
            slot0->SetName(g_textBank->strings[TEXT_P1]);
        g_onlineMenus = true;
        g_gameMode = GAMEMODE_ONLINE;
        g_menuFlow.SetState(kMenuStateOnlineOpenConnection, 0);
        break;
    case CB3MainMenuPage::ENTRY_DRIVER_DETAILS:
        g_menuFlow.SetState(kMenuStateMyBurnout, 2);            // anything but FROM_WORLD_TOUR and 0: "back" leads here
        break;
    }
}
