// Online menu screen C_vt_003ABDFC (g_screenMgr+0x4BC0) (config/tu_split.csv tu 262,
// 0xA63D0-0xA6694; no .CRT$XCU segment). Its activation (0xA6140) is online_003.cpp.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/onlinescreens.h"
#include "net/netsession_min.h"

// FUNCTION: 0x000a63d0 ?Slot0@COnlineScreen3ABDFC@@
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
    g_feFade.m_timer = g_fe_557838;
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
