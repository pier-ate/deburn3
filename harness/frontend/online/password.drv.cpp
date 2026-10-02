// Harness driver for src/frontend/online/password.cpp.
#include "frontend/online/onlinescreens.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
#define ONL_WIDGETMGR
#define ONL_PROMPTTEXTS
#define ONL_POLL
#define ONL_LOBBY
#define ONL_FEFREE
#define ONL_ERRORTEXT
#define ONL_BUDDY
#define ONL_PASSWORD
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

void COnlineScreen3ABE8C::Slot1() {}
COnlineScreen3ABE8C g_screen4CEC;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen4CEC;
    s->Slot0();
    // As the Slot0 callers do: the lobby request failed, report its error code.
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_aborted = true;
    g_screen4CEC.ShowLobbyError(g_netSession.m_lobby.m_resultCount);
}
