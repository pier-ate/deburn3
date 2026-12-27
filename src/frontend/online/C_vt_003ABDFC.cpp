// The main menu of the online part (COnlineScreen3ABDFC, g_screenMgr+0x4BC0).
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

static __forceinline void SetItem(CMenuItem *item, const unsigned short *text, bool enabled)
{
    item->text = text;
    item->enabled = enabled;
    item->highlight = false;
}

// FUNCTION: 0x000a6140 ?Activate@COnlineScreen3ABDFC@@
// Called by the online flow states at 0x6E90A, 0x6EA8D and 0x6EAE1. Builds the menu (the sixth entry only
// while g_fe_57C390 > 0), logs the friends' client in and leaves any lobby game still open. Every entry must
// be filled through SetItem.
bool COnlineScreen3ABDFC::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[0x8F]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x1000144, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w5D60.Show();

    SetListPos(&m_list, 0, 6);
    SetItem(&m_items[0], g_textBank->strings[0xC46], false);
    SetItem(&m_items[1], g_textBank->strings[0xC45], false);
    SetItem(&m_items[2], g_textBank->strings[0x6C], false);
    SetItem(&m_items[3], g_textBank->strings[0x6E], false);
    SetItem(&m_items[4], g_textBank->strings[0x6D], false);
    if (g_fe_57C390 > 0)
        SetItem(&m_items[5], g_textBank->strings[0x2AF], false);
    else
        SetListPos(&m_list, 0, m_list.count - 1);
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_items, false, krScreenWidth, false);

    char user[104];
    char password[104];
    UnicodeToUtf8(g_textBank->strings[0x16], user, 100);
    UnicodeToUtf8(g_textBank->strings[0xBF3], password, 100);
    FeBuddySetLogin(&g_buddyClient, user, password, g_onlineLocales[g_language]);
    FeBuddyLogin(&g_buddyClient);

    if (g_fe_57BD1C) {
        m_state = 0;
        g_netSession.Func_1B7CC0();
        g_netSession.m_lobby.LeaveGame();
    } else {
        m_state = 1;
    }
    return true;
}

// FUNCTION: 0x000a63d0 ?Slot0@COnlineScreen3ABDFC@@
// Per-frame update: 0 waits until the old game is left, 1 the menu, 2 the leave question.
void COnlineScreen3ABDFC::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;

    switch (m_state) {
    case 0:
        switch (g_netSession.m_lobby.GetRequestStatus()) {
        case LOBBYREQ_FAILED:
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            // fall through
        case LOBBYREQ_DONE:
            g_netSession.Func_1B7CC0();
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

    if (g_game.input.MenuAccept(0) && g_netSession.m_lobby.GetRequestStatus() != LOBBYREQ_PENDING) {
        g_feFade.m_result = 1;
        g_feFade.m_pad = g_game.input.m_b38;
    } else if (g_game.input.MenuBack(0) && g_netSession.m_lobby.GetRequestStatus() != LOBBYREQ_PENDING) {
        m_state = 2;
        FeSetPrompt(7, g_textBank->strings[0x83], 5, false);
        return;
    } else if (g_game.input.MenuPressed10(0) && g_netSession.m_lobby.GetRequestStatus() != LOBBYREQ_PENDING) {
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
    g_feFade.m_phase = 3;
    PlayFeStartSound();
}

// FUNCTION: 0x000a65b0 ?PollLeavePrompt@COnlineScreen3ABDFC@@
// The "leave?" prompt: 4 leaves the online session, 5 dismisses the prompt.
bool COnlineScreen3ABDFC::PollLeavePrompt()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        g_fe_5A375A = false;
        g_netSession.Func_FC9F0();
        g_menuFlow.m_state630.m_80 = false;
        g_menuFlow.m_state630.m_82 = false;
        OnlineScreenBack(3);
    } else if (result == 5) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        m_state = 1;
    }
    return true;
}
