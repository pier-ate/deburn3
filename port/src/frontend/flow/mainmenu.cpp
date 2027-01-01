// PC port override of src/frontend/flow/mainmenu.cpp (docs/research/pc-port.md "MULTIPLAYER: LOCAL / ONLINE (the
// merged main menu)"): the main menu's flow state opens the menu through PortMainMenuOpen (the original PrepareMainMenuPage
// in tests with $B3_CLASSIC_MENU=1; else the merged menu, or the LOCAL / ONLINE choice when coming back from one of
// those flows) and hands each screen result to PortMainMenuResult first (the choice or PC SETTINGS opened / left, QUIT, the
// merged row mapped back to the original one). Everything else is the src/ code as it is.
//
// Menu-flow state of the main menu (CB3MainMenuState, g_menuFlow+0xC0).
#include "frontend/flow.h"
#include "frontend/online/onlinefe.h"
#include "audio/soundmgr.h"
#include "game/gameobj.h"
#include "game/twoplayerwins.h"
#include "game/savegame.h"
#include "core/textbank.h"
#include "net/netvoice.h"
#include "vehicle/snapshotbuffer.h"
#include "app/racetask.h"
#include "frontend/online/lobbypage.h"

#include <port/mpmenu.h>

void MainMenuNextPage(int pad);                              // 0x00067B40, below

// FUNCTION: 0x00067a90
// On enter, stamps the time and either goes on to the search for saved games (no profile in use yet) or
// releases the pads, enables all the entries and opens the main menu.
void CB3MainMenuState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_RESULT:
        if (PortMainMenuResult(b))      // the merged menu's LOCAL / ONLINE choice or PC SETTINGS opened or left with Back
            break;
        if (b == CFrontEndShared::RESULT_DONE_0)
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
            PortMainMenuOpen(&g_screenMgr);     // the original: PrepareMainMenuPage(&g_screenMgr)
        }
        break;

    case FLOW_MSG_INIT:
        g_screenMgr.m_mainMenu.m_entry = CB3MainMenuPage::ENTRY_WORLD_TOUR;
        break;
    }
}

// FUNCTION: 0x00067b40
// An entry of the main menu was chosen on a pad: names the player (or both players) from the profile or by the default text,
// sets the game mode and goes to the entry's flow state.
void MainMenuNextPage(int pad)
{
    CViewSlot *slot0 = (CViewSlot *)& g_racePad;
    *((bool *)& g_game + 0x7BA7) = true;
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
            g_twoPlayerWins[1] = g_twoPlayerWins[0] = 0;        // both players' totals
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
        g_menuFlow.SetState(kMenuStateMyBurnout, 2);
        break;
    }
}
