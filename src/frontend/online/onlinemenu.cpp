// The main menu of the online part (CB3OnlineMenuPage, g_screenMgr+0x4BC0).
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants261(float r) { return r * krPopupWidth; }
#include "frontend/online/onlinescreens.h"
#include "net/netsession_min.h"
#include "cg1/unicode.h"

// Sets the list's cursor and number of rows. Must take ints.
static __forceinline void SetListPos(CFeListPos *list, int pos, int count)
{
    list->pos = pos;
    list->count = count;
}

static __forceinline void SetItem(CMenuItem *item, const unsigned short *text, bool disabled)
{
    item->text = text;
    item->disabled = disabled;
    item->isNew = false;
}

// FUNCTION: 0x000a6140 ?Activate@CB3OnlineMenuPage@@
// Called by the online flow states at 0x6E90A, 0x6EA8D and 0x6EAE1. Builds the menu (the sixth entry only
// while g_numFriends > 0), shows the player to friends as online again and leaves any lobby game still open. Every entry must
// be filled through SetItem.
bool CB3OnlineMenuPage::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_heading.SetText(0xe, g_textBank->strings[TEXT_XBOX_LIVE]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x1000144, 3);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_globe.Show();

    SetListPos(&m_list, 0, 6);
    SetItem(&m_items[0], g_textBank->strings[TEXT_QUICK_MATCH], false);
    SetItem(&m_items[1], g_textBank->strings[TEXT_OPTIMATCH], false);
    SetItem(&m_items[2], g_textBank->strings[TEXT_LOBBY_SELECT], false);
    SetItem(&m_items[3], g_textBank->strings[TEXT_ONLINE_RECORDS], false);
    SetItem(&m_items[4], g_textBank->strings[TEXT_NEWS], false);
    if (g_numFriends > 0)
        SetItem(&m_items[5], g_textBank->strings[TEXT_OPTION_PLAYERS], false);
    else
        SetListPos(&m_list, 0, m_list.count - 1);
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_items, false, krScreenWidth, false);

    char sameGame[104];
    char otherGame[104];
    UnicodeToUtf8(g_textBank->strings[TEXT_ONLINE], sameGame, 100);
    UnicodeToUtf8(g_textBank->strings[TEXT_PLAYING_BURNOUT_3], otherGame, 100);
    FeBuddySetStatusTexts(&g_buddyClient, sameGame, otherGame,g_onlineLocales[g_language]);
    FeBuddySendPresence(&g_buddyClient);

    if (g_inLobbyGame) {
        m_state = 0;
        g_netSession.ClearAllPlayers();
        g_netSession.m_lobby.LeaveGame();
    } else {
        m_state = 1;
    }
    return true;
}

// FUNCTION: 0x000a63d0 ?Update@CB3OnlineMenuPage@@
// Per-frame update: 0 waits until the old game is left (the menu's input is read meanwhile), 1 the menu, 2 the sign-out question.
void CB3OnlineMenuPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;

    switch (m_state) {
    case 0:
        switch (g_netSession.m_lobby.GetLobbyStatus()) {
        case LOBBYREQ_FAILED:
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_requestDone = true;
            // fall through
        case LOBBYREQ_DONE:
            g_netSession.ClearAllPlayers();
            m_state = 1;
            break;
        }
        break;
    case 1:
        break;
    case 2:
        PollLeavePrompt();
        return;
    default:
        return;
    }

    if (g_game.input.MenuAccept(0) && g_netSession.m_lobby.GetLobbyStatus() != LOBBYREQ_PENDING) {
        g_feFade.m_result = 1;
        g_feFade.m_pad = g_game.input.acceptPad;
    } else if (g_game.input.MenuBack(0) && g_netSession.m_lobby.GetLobbyStatus() != LOBBYREQ_PENDING) {
        m_state = 2;
        FeSetPrompt(7, g_textBank->strings[TEXT_ASK_SIGN_OUT], 5, false);
        return;
    } else if (g_game.input.MenuPressedY(0) && g_netSession.m_lobby.GetLobbyStatus() != LOBBYREQ_PENDING) {
        g_feFade.m_result = 0x24;
    } else {
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0))
            m_list.Next();
        return;
    }
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = CFeFade::PHASE_FORWARD;
    PlayFeStartSound();
}

// FUNCTION: 0x000a65b0 ?PollLeavePrompt@CB3OnlineMenuPage@@
// The "sign out?" prompt: 4 (yes) ends the online session, 5 (no) goes back to the menu.
bool CB3OnlineMenuPage::PollLeavePrompt()
{
    int result = g_widgetMgr.m_messageBox.Poll(0, true);
    if (result == 4) {
        g_onlineMenus = false;
        g_netSession.Release();
        g_menuFlow.m_onlineLoginToLobby.m_gamertagCopied = false;
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
        OnlineScreenBack(3);
    } else if (result == 5) {
        g_widgetMgr.m_messageBox.DoRelease();
        m_state = 1;
    }
    return true;
}
