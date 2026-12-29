// The menu flow's Xbox Live sign-in state (CB3OnlineLoginToLobbyState, g_menuFlow+0x630): m_sub is the screen that is up;
// OnMessage hands its result to one of the handlers below, whose numbers follow their addresses, not m_sub.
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
#include "core/loadsteps.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/online/signin.h"
#include "frontend/online/connecting.h"
#include "net/netsession.h"
#include "game/b3game.h"
#include "core/conv.h"

// 0xA52F0: terms screen show (screen, name, password, flag).
bool __stdcall OnlineTermsShow(CB3OnlineLoginToLobbyPageStorage *screen, const char *name, const char *password, bool flag);
// 0xA4900: list screen open (screen, a, b).
#include "frontend/online/lobbylist.h"
#define OnlineListOpen(s, a, b) ((CB3OnlineLobbySelectPage *)(void *)(s))->Activate((a), (b) != 0)
// 0xB4770: stats screen start.
bool __stdcall FeUploadResultsStart(void *screen);
// 0xFE760: lobby event text id.
int LobbyLoginErrorTextId(int kind);

static inline CB3OnlineSignInPage *SignInScreen()
{
    return reinterpret_cast<CB3OnlineSignInPage *>(&g_screenMgr.m_onlineSignIn);
}

static inline CB3OnlineConnectingPage *ServerScreen()
{
    return reinterpret_cast<CB3OnlineConnectingPage *>(&g_screenMgr.m_onlineConnecting);
}
void ShowSignInLinkError(CB3OnlineLoginToLobbyState *state);
void ShowSignInLobbyError(CB3OnlineLoginToLobbyState *state);

// FUNCTION: 0x0006e0c0
// The connecting screen: on to the terms screen, an error, or back.
void SignInConnectingResult(int result, CB3OnlineLoginToLobbyState *state)
{
    CB3OnlineLoginToLobbyState *s = state;
    switch (result) {
    case CFrontEndShared::RESULT_LINK_FAILED:
        ShowSignInLinkError(state);
        break;

    case CFrontEndShared::RESULT_CONNECT_FAILED:
        ShowSignInLobbyError(state);
        break;

    case CFrontEndShared::RESULT_DONE:
        s->m_sub = CB3OnlineLoginToLobbyState::SUB_TERMS;
        if (s->m_gamertagCopied) {
            OnlineTermsShow(&g_screenMgr.m_onlineLoginToLobby, s->m_name, s->m_password, 0);
        } else {
            const char *card = reinterpret_cast<const char *>(&g_screenMgr.m_onlineSignIn);
            OnlineTermsShow(&g_screenMgr.m_onlineLoginToLobby, card + 0x4, card + 0x36,
                            reinterpret_cast<const bool *>(card)[0x68]);
            const char *src = g_xnetLink.m_gamertag;
            char *dst = s->m_name;
            char ch;
            do {
                ch = *src;
                dst[src - g_xnetLink.m_gamertag] = ch;
                src++;
            } while (ch);
            s->m_password[0] = ch;
            s->m_gamertagCopied = true;
        }
        break;

    case CFrontEndShared::RESULT_BACK:
        g_netSession.Release();
        g_menuFlow.SetState(kMenuStateOnlineOpenConnection, 0);
        break;
    }
}

// FUNCTION: 0x0006e1b0
// The sign-in screen: connect with the chosen account, or back. The test is of the entry chosen in its list (m_list.pos): entry 0
// "create new account" would lead to the game's own form. It never does: that entry leaves for the Dashboard and ends with "back".
void __stdcall SignInAccountResult(int result, CB3OnlineLoginToLobbyState *state)
{
    CONV_STACK(state);
    switch (result) {
    case CFrontEndShared::RESULT_DONE:
        if (SignInScreen()->m_list.pos) {
            state->m_sub = CB3OnlineLoginToLobbyState::SUB_CONNECTING;
            ServerScreen()->Activate();
            return;
        }
        g_menuFlow.SetState(kMenuStateOnlineCreateAccount, 0);
        break;
    case CFrontEndShared::RESULT_BACK:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        break;
    }
}

// FUNCTION: 0x0006e220
// The terms screen, which also logs the player in: shows why that failed, or goes on to the online menu (first sends the results
// that are waiting).
void SignInTermsResult(int result, CB3OnlineLoginToLobbyState *state)
{
    CB3OnlineLoginToLobbyState *s = state;
    switch (result) {
    case CFrontEndShared::RESULT_NOT_SIGNED_IN:
        g_netSession.Release();
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        break;

    case CFrontEndShared::RESULT_SIGN_IN_FAILED:
        s->m_sub = CB3OnlineLoginToLobbyState::SUB_LOGIN_FAILED;
        switch (s->m_failure) {
        case -12:
        case -5:
            g_screenMgr.m_error.Show(TEXT_SIGNING_IN_TITLE, TEXT_EA_SIGN_IN_FAILED, MSGBOX_OK);
            break;
        case -6:
            g_screenMgr.m_error.Show(TEXT_SIGNING_IN_TITLE, TEXT_ALREADY_SIGNED_IN_TO_EA, MSGBOX_OK);
            break;
        case 0:
            break;
        default:
            g_screenMgr.m_error.Show(TEXT_SIGNING_IN_TITLE, TEXT_EA_SIGN_IN_ODD_ERROR, MSGBOX_OK);
            break;
        }
        break;

    case CFrontEndShared::RESULT_SIGNED_IN:
        if (s->m_uploadResults) {
            s->m_sub = CB3OnlineLoginToLobbyState::SUB_UPLOADING;
            FeUploadResultsStart(&g_screenMgr.m_onlineUploadResults);
        } else if (g_inLobbyGame) {
            g_menuFlow.SetState(kMenuStateOnlineMenu, 1);
        } else {
            g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
        }
        break;
    }
}

// FUNCTION: 0x0006e340
// The message about a failed login: back to the sign-in screen.
void SignInLoginFailedResult(int result, CB3OnlineLoginToLobbyState *state)
{
    CB3OnlineLoginToLobbyState *s = state;
    switch (result) {
    case CFrontEndShared::RESULT_DONE:
        if (s->m_sub == CB3OnlineLoginToLobbyState::SUB_LOGIN_FAILED) {
            s->m_sub = CB3OnlineLoginToLobbyState::SUB_SIGN_IN;
            SignInScreen()->Activate();
        }
        break;
    case CFrontEndShared::RESULT_BACK:
        s->m_sub = CB3OnlineLoginToLobbyState::SUB_SIGN_IN;
        SignInScreen()->Activate();
        break;
    }
}

// The test for a broken link that SignInLinkErrorResult has written out. Nothing calls it.
static inline bool FlowState170_LinkDown()
{
    volatile int &state = g_xnetLink.m_errorKind;
    if (state == 4) return true;
    if (state == 6) return true;
    if (state == 3) return true;
    if (state == 5) return true;
    return false;
}

// FUNCTION: 0x0006e370
// The link error prompt. For the link's errors 3 to 6 accept leaves the game (probably for the dashboard), otherwise it goes
// back. Both arms of the first case must call Release themselves.
void SignInLinkErrorResult(int result)
{
    switch (result) {
    case CFrontEndShared::RESULT_DONE: {
        MATCH_VOLATILE int *kind = &g_xnetLink.m_errorKind;    // ONLY-MATCHING: read again for each compare
        if (!(*kind == 4 || *kind == 6 || *kind == 3 || *kind == 5)) {
            g_netSession.Release();
            g_menuFlow.SetState(kMenuStateOnlineOpenConnection, 0);
        } else {
            g_netSession.Release();
            g_game.quit = true;
            g_netSession.m_quitting = true;
        }
        break;
    }
    case CFrontEndShared::RESULT_BACK:
        g_netSession.Release();
        g_menuFlow.SetState(kMenuStateOnlineOpenConnection, 0);
        break;
    }
}

// FUNCTION: 0x0006e3e0
// The lobby error message.
void SignInLobbyErrorResult(int result)
{
    switch (result) {
    case CFrontEndShared::RESULT_DONE:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        break;
    case CFrontEndShared::RESULT_BACK:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        break;
    }
}

// FUNCTION: 0x0006e410
// The results were sent to the rankings (FeUploadResultsStart): on to a waiting game or to the list of lobbies.
void SignInUploadResult(int result, CB3OnlineLoginToLobbyState *state)
{
    CB3OnlineLoginToLobbyState *s = state;
    switch (result) {
    case CFrontEndShared::RESULT_DONE:
        if (g_inLobbyGame && s->m_returnToLobby && !(g_netSession.m_lobby.m_game->m_sysFlags & LOBBYGAME_SYSFLAG_STARTED)) {
            s->m_returnToLobby = false;
            g_menuFlow.SetState(kMenuStateOnlineLobby, 1);
            return;
        }
        s->m_sub = CB3OnlineLoginToLobbyState::SUB_LOBBIES;
        OnlineListOpen(&g_screenMgr.m_onlineLobbySelect, s->m_lobbyId, 0);
        break;
    }
}

// FUNCTION: 0x0006e480
// The list of lobbies.
void SignInLobbiesResult(int result)
{
    switch (result) {
    case CFrontEndShared::RESULT_DONE:
        g_menuFlow.SetState(kMenuStateOnlineOpenLobby, 0);
        break;
    case CFrontEndShared::RESULT_BACK:
        g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
        break;
    }
}

// A byte in the sign-in page, behind its m_password. It is only cleared, here, and handed to OnlineTermsShow as `flag`, which keeps
// it in a member that nothing reads: it has no effect.
#define g_signInTermsFlag IN_OBJECT(g_screenMgr, 0x68b4, char *)  // 0x55FC44 cleared when the flow starts

// FUNCTION: 0x0006e4c0 ?OnMessage@CB3OnlineLoginToLobbyState@@UAEXHHHH@Z
// Entering picks the first screen: the terms after an account was made, the online menu for a player who is already logged in,
// else the connection or the sign-in. A result goes to the handler of the screen that is up.
void CB3OnlineLoginToLobbyState::OnMessage(int msg, int context, int a, int b)
{
    CB3OnlineLoginToLobbyState *s = this;
    switch (msg) {
    case STATEMSG_INIT:
        s->m_returnToLobby = false;
        s->m_gamertagCopied = false;
        s->m_uploadResults = false;
        g_signInTermsFlag = 0;
        break;
    case STATEMSG_ENTER: {
        const CState *left = reinterpret_cast<const CState *>(a);
        if (left->m_id == kMenuStateOnlineCreateAccount) {
            if (g_menuFlow.m_onlineCreateAccount.m_created) {
                s->m_sub = SUB_TERMS;
                OnlineTermsShow(&g_screenMgr.m_onlineLoginToLobby, g_menuFlow.m_onlineCreateAccount.m_name,
                                g_menuFlow.m_onlineCreateAccount.m_password, 0);
                return;
            }
        } else if (g_netSession.m_lobby.m_loggedIn) {
            g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
            return;
        } else {
            // The link and the session are up already: only the log-in to the lobby is left. ONLY-MATCHING: volatile
            char srv = reinterpret_cast<MATCH_VOLATILE char *>(&g_netSession)[0x92E8];   // 0x57BC68 m_link.m_connected
            if (g_netSession.m_managerStep == LOADSTEP_READY && srv) {
                s->m_sub = SUB_CONNECTING;
                ServerScreen()->ActivateConnecting();
                return;
            }
        }
        s->m_sub = SUB_SIGN_IN;
        SignInScreen()->Activate();
        break;
    }
    case STATEMSG_NOTIFY:
        switch (s->m_sub) {             // the order of the cases must stay
        case SUB_CONNECTING:   SignInConnectingResult(a, this); break;
        case SUB_SIGN_IN:      SignInAccountResult(a, this); break;
        case SUB_TERMS:        SignInTermsResult(a, this); break;
        case SUB_LOGIN_FAILED: SignInLoginFailedResult(a, this); break;
        case SUB_LINK_ERROR:   SignInLinkErrorResult(a); break;
        case SUB_LOBBY_ERROR:  SignInLobbyErrorResult(a); break;
        case SUB_UPLOADING:    SignInUploadResult(a, this); break;
        case SUB_LOBBIES:      SignInLobbiesResult(a); break;
        }
        break;
    }
}

// FUNCTION: 0x0006e680
// Clears the lobby request flags and shows the lobby error text.
void ShowSignInLobbyError(CB3OnlineLoginToLobbyState *state)
{
    state->m_sub = CB3OnlineLoginToLobbyState::SUB_LOBBY_ERROR;
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_requestDone = true;
    int text = g_netSession.ErrorTextId(g_netSession.m_lobby.m_lastError);
    g_screenMgr.m_error.Show(TEXT_SIGNING_IN_TITLE, text, MSGBOX_OK);
}

// FUNCTION: 0x0006e6d0
// Shows what is wrong with the link (for the errors 3 to 6 as a question with YES and NO, else with OK).
void ShowSignInLinkError(CB3OnlineLoginToLobbyState *state)
{
    state->m_sub = CB3OnlineLoginToLobbyState::SUB_LINK_ERROR;
    int kind = g_xnetLink.m_errorKind;
    if (kind != 4 && kind != 6 && kind != 3 && kind != 5) {
        g_screenMgr.m_error.Show(TEXT_CONNECTING_TO_EA, LobbyLoginErrorTextId(kind), MSGBOX_OK);
        return;
    }
    g_screenMgr.m_error.Show(TEXT_CONNECTING_TO_EA, LobbyLoginErrorTextId(kind), MSGBOX_YES_NO);
}
