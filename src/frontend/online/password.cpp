// The password screen C_vt_003ABE8C (g_screenMgr+0x4CEC) (config/tu_split.csv tu 255,
// 0x99130-0x99510, .CRT$XCU segment 243: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/onlinescreens.h"
#include "net/netsession_min.h"
#include "cg1/unicode.h"
#include "gamemodes/modetext.h"

// FUNCTION: 0x00099130 ?ShowLobbyError@COnlineScreen3ABE8C@@
// Closes the entry widget's blocks and shows the lobby error `code` as a prompt (this EAX, code on
// the stack). Called from Slot0 (0x991F0) after the lobby client reports a failure.
void COnlineScreen3ABE8C::ShowLobbyError(int code)
{
    m_state = 2;
    g_widgetMgr.m_w4A30.m_active = false;
    g_feTexDict.Free(g_widgetMgr.m_w4A30.m_layer + 1, g_widgetMgr.m_w4A30.Raw<void *>(0x30));
    if (g_widgetMgr.m_w4A30.Raw<void *>(0x34)) {
        g_feTexDict.Free(g_widgetMgr.m_w4A30.m_layer, g_widgetMgr.m_w4A30.Raw<void *>(0x34));
        g_widgetMgr.m_w4A30.Raw<void *>(0x34) = 0;
    }
    g_widgetMgr.m_w4A30.Raw<void *>(0x30) = 0;
    FeSetPrompt(2, g_textBank->strings[g_netSession.ErrorTextId(code)], 0, false);
}

//

// Logs the buddy client in under the name entered on this screen.
static __forceinline void BuddyLoginAs(const char *name)
{
    unsigned short wideUser[100];
    char user[100];
    char password[100];
    CUtf8Text text;
    text.text = name;
    FormatWithText(text, wideUser, g_textBank->strings[0xBF2]);
    UnicodeToUtf8(wideUser, user, 100);
    UnicodeToUtf8(g_textBank->strings[0xBF3], password, 100);
    g_buddyClient.SetLogin(user, password, g_onlineLocales[g_language]);
    FeBuddyLogin(&g_buddyClient);
}

// FUNCTION: 0x000991f0 ?Slot0@COnlineScreen3ABE8C@@ (NONMATCHING: only the CUtf8Text temporary (this+0xc): the game computes its address and loads the text-bank string before storing the pointer, ours stores it first; tried: aggregate local, ctor temporary, ctor taking this, named local, switch/if shapes, forceinline login helper, fmt local first = 38; suspect: IL order of the temp store vs the fmt load / alias of the stack slot; best score 16)
void COnlineScreen3ABE8C::Slot0()
{
    if (g_feScreenPhase != 5)
        return;

    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (m_state) {
    case 0:
        switch (lobby->GetRequestStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_FAILED:
            lobby->m_failed = false;
            lobby->m_busy = false;
            lobby->m_aborted = true;
            ShowLobbyError(lobby->m_resultCount);
            return;
        case LOBBYREQ_DONE: {
            // Joins the lobby with the "password" request.
            SLobbyRequest request;
            request.slot = -1;
            request.a = g_fe_463B70;
            request.b = g_fe_463B74;
            request.c = 0;
            request.password = "password";
            request.callbackA = NetSessionLobbyCallbackA;
            request.userA = &g_netSession;
            request.callbackB = NetSessionLobbyCallbackB;
            request.userB = &g_netSession;
            lobby->Join(&request);
            m_state = 1;
            return;
        }
        }
        return;
    case 1:
        switch (lobby->GetRequestStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_FAILED:
            lobby->m_failed = false;
            lobby->m_busy = false;
            lobby->m_aborted = true;
            ShowLobbyError(lobby->m_resultCount);
            return;
        case LOBBYREQ_DONE:
            if (g_netSession.IsOnlineFlag5() && g_netSession.FindFreeSlot() > -1) {
                g_sfx.PlayGameMade();
                g_fe_557A68 = 1;
                g_feFlag_55927F = false;
                g_feScreenTimer = g_fe_557838;
                g_feScreenPhase = 3;
                g_fe_557A6C = g_race.input.m_b38;
                PlayFeStartSound();

                BuddyLoginAs((const char *)this + 0x0c);
            }
            return;
        }
        return;
    case 2:
        if (g_widgetMgr.m_w0E70.Poll(0, true) == 0)
            OnlineScreenBack(3);
        return;
    }
}
