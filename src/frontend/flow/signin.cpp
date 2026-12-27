// The menu flow's Xbox Live sign-in state (CB3OnlineLoginToLobbyState, g_menuFlow+0x630): m_sub is the sub-state; OnMessage hands a
// screen's result code to one of the handlers below (jump table at 0x6E660). The handlers' numbers follow their
// addresses, not the sub-states.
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
#include "frontend/screenmgr.h"
#include "frontend/online/signin.h"
#include "frontend/online/screens_xblserver.h"
#include "net/netsession_min.h"
#include "game/raceobj.h"
#include "core/conv.h"

// The fields of the state (the class declares only m_data[0x78] after the CState header).
struct SFlowState170 : CState
{
    char m_name[0x32];                  // +0x18 gamertag shown on the terms screen
    char m_4A;                          // +0x4A
    char pad4B[0x7C - 0x4B];
    int  m_message;                          // +0x7C
    bool m_gamertagCopied;                          // +0x80 the gamertag was copied
    bool m_uploadResults;                          // +0x81
    bool m_returnToLobby;                          // +0x82
    char pad83;
    int  m_failure;                          // +0x84 index of the failure message
    int  m_sub;                          // +0x88 sub-state 0..7
};
typedef char CheckLayout_SFlowState170[offsetof(SFlowState170, m_sub) == 0x88 ? 1 : -1];

static inline SFlowState170 *View(CB3OnlineLoginToLobbyState *s)
{
    return static_cast<SFlowState170 *>(static_cast<CState *>(s));
}

// 0xA52F0: terms screen show (screen, name, tag, flag).
bool __stdcall OnlineTermsShow(CB3OnlineLoginToLobbyPageStorage *screen, const char *name, const char *tag, bool flag);
// 0xA4900: list screen open (screen, a, b).
#include "frontend/online/lobbylist.h"
#define OnlineListOpen(s, a, b) ((CB3OnlineLobbySelectPage *)(void *)(s))->Activate((a), (b) != 0)
// 0xB4770: stats screen start.
bool __stdcall FeStatsScreenStart(void *screen);
// 0xFE760: lobby event text id.
int LobbyEventTextId(int kind);

static inline CB3OnlineSignInPage *SignInScreen()
{
    return reinterpret_cast<CB3OnlineSignInPage *>(&g_screenMgr.m_onlineSignIn);
}

static inline CB3OnlineConnectingPage *ServerScreen()
{
    return reinterpret_cast<CB3OnlineConnectingPage *>(&g_screenMgr.m_onlineConnecting);
}
void FlowState170_ShowEventPrompt(CB3OnlineLoginToLobbyState *state);
void FlowState170_ShowLobbyError(CB3OnlineLoginToLobbyState *state);

// FUNCTION: 0x0006e0c0
// Sub-state 0, connecting: on to the terms screen, an error, or back.
void FlowState170_Mode0(int result, CB3OnlineLoginToLobbyState *state)
{
    SFlowState170 *s = View(state);
    switch (result) {
    case 0x14:
        FlowState170_ShowEventPrompt(state);
        break;

    case 0x15:
        FlowState170_ShowLobbyError(state);
        break;

    case 1:
        s->m_sub = 2;
        if (s->m_gamertagCopied) {
            OnlineTermsShow(&g_screenMgr.m_onlineLoginToLobby, s->m_name, &s->m_4A, 0);
        } else {
            const char *card = reinterpret_cast<const char *>(&g_screenMgr.m_onlineSignIn);
            OnlineTermsShow(&g_screenMgr.m_onlineLoginToLobby, card + 0x4, card + 0x36,
                            reinterpret_cast<const bool *>(card)[0x68]);
            const char *p = g_xnetLink.m_gamertag;
            char *d = s->m_name;
            char ch;
            do {
                ch = *p;
                d[p - g_xnetLink.m_gamertag] = ch;
                p++;
            } while (ch);
            s->m_4A = ch;
            s->m_gamertagCopied = true;
        }
        break;

    case 3:
        g_netSession.Release();
        g_menuFlow.SetState(kMenuStateOnlineOpenConnection, 0);
        break;
    }
}

// FUNCTION: 0x0006e1b0
// Sub-state 1, the sign-in screen: connect (or go to the state that asks for a name first), or back.
void __stdcall FlowState170_Mode1(int result, CB3OnlineLoginToLobbyState *state)
{
    CONV_STACK(state);
    switch (result) {
    case 1:
        if (*reinterpret_cast<const unsigned short *>(reinterpret_cast<const char *>(&g_screenMgr.m_onlineSignIn) + 0x2CC)) {
            View(state)->m_sub = 0;
            ServerScreen()->Activate();
            return;
        }
        g_menuFlow.SetState(kMenuStateOnlineCreateAccount, 0);
        break;
    case 3:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        break;
    }
}

// FUNCTION: 0x0006e220
// Sub-state 2, the terms screen: 0x17 back to the main menu, 0x16 show why the login failed, 0x13 logged in.
void FlowState170_Mode2(int result, CB3OnlineLoginToLobbyState *state)
{
    SFlowState170 *s = View(state);
    switch (result) {
    case 0x17:
        g_netSession.Release();
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        break;

    case 0x16:
        s->m_sub = 3;
        switch (s->m_failure) {
        case -12:
        case -5:
            g_screenMgr.m_error.Show(0x62, 0x7E, 2);
            break;
        case -6:
            g_screenMgr.m_error.Show(0x62, 0x7F, 2);
            break;
        case 0:
            break;
        default:
            g_screenMgr.m_error.Show(0x62, 0x80, 2);
            break;
        }
        break;

    case 0x13:
        if (s->m_uploadResults) {
            s->m_sub = 4;
            FeStatsScreenStart(&g_screenMgr.m_onlineUploadResults);
        } else if (g_inLobbyGame) {
            g_menuFlow.SetState(kMenuStateOnlineMenu, 1);
        } else {
            g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
        }
        break;
    }
}

// FUNCTION: 0x0006e340
// Sub-state 3, the message about a failed login: back to the sign-in screen.
void FlowState170_Mode3(int result, CB3OnlineLoginToLobbyState *state)
{
    SFlowState170 *s = View(state);
    switch (result) {
    case 1:
        if (s->m_sub == 3) {
            s->m_sub = 1;
            SignInScreen()->Activate();
        }
        break;
    case 3:
        s->m_sub = 1;
        SignInScreen()->Activate();
        break;
    }
}

static inline bool FlowState170_LinkDown()
{
    volatile int &state = g_xnetLink.m_18;
    if (state == 4) return true;
    if (state == 6) return true;
    if (state == 3) return true;
    if (state == 5) return true;
    return false;
}

// FUNCTION: 0x0006e370
// Sub-state 6, the link error prompt. For the link states 3 to 6 accept leaves the game (probably for the dashboard),
// otherwise it goes back. Both arms of case 1 must call Release themselves.
void FlowState170_Mode4(int result)
{
    switch (result) {
    case 1: {
        MATCH_VOLATILE int *kind = &g_xnetLink.m_18;    // ONLY-MATCHING: read again for each compare
        if (!(*kind == 4 || *kind == 6 || *kind == 3 || *kind == 5)) {
            g_netSession.Release();
            g_menuFlow.SetState(kMenuStateOnlineOpenConnection, 0);
        } else {
            g_netSession.Release();
            reinterpret_cast<char *>(&g_game)[0x2E1D8] = 1;                  // 0x4D5378
            reinterpret_cast<char *>(&g_netSession)[0x30DCB] = 1;            // 0x5A374B
        }
        break;
    }
    case 3:
        g_netSession.Release();
        g_menuFlow.SetState(kMenuStateOnlineOpenConnection, 0);
        break;
    }
}

// FUNCTION: 0x0006e3e0
// Sub-state 7, the lobby error message.
void FlowState170_Mode5(int result)
{
    switch (result) {
    case 1:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        break;
    case 3:
        g_menuFlow.SetState(kMenuStateMainMenu, 0);
        break;
    }
}

// FUNCTION: 0x0006e410
// Sub-state 4, the screen started by FeStatsScreenStart: on to a waiting game or to the list screen.
void FlowState170_Mode6(int result, CB3OnlineLoginToLobbyState *state)
{
    SFlowState170 *s = View(state);
    switch (result) {
    case 1:
        if (g_inLobbyGame && s->m_returnToLobby && !(g_netSession.m_lobby.m_game->m_sysFlags & 0x80000)) {
            s->m_returnToLobby = false;
            g_menuFlow.SetState(kMenuStateOnlineLobby, 1);
            return;
        }
        s->m_sub = 5;
        OnlineListOpen(&g_screenMgr.m_onlineLobbySelect, s->m_message, 0);
        break;
    }
}

// FUNCTION: 0x0006e480
// Sub-state 5, the list screen.
void FlowState170_Mode7(int result)
{
    switch (result) {
    case 1:
        g_menuFlow.SetState(kMenuStateOnlineOpenLobby, 0);
        break;
    case 3:
        g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
        break;
    }
}

#define g_fe_55FC44 IN_OBJECT(g_screenMgr, 0x68b4, char *)  // 0x55FC44 cleared when the flow starts

// FUNCTION: 0x0006e4c0 ?OnMessage@CB3OnlineLoginToLobbyState@@UAEXHHHH@Z
// The state's message handler (slot 0). msg 0 resets the flow flags, msg 3 (`a` = the state being
// left for) picks the first sub-state, msg 5 (`a` = the result code) dispatches to the handler of
// the current sub-state (jump table 0x6E660).
void CB3OnlineLoginToLobbyState::OnMessage(int msg, int context, int a, int b)
{
    SFlowState170 *s = View(this);
    switch (msg) {
    case 0:
        s->m_returnToLobby = false;
        s->m_gamertagCopied = false;
        s->m_uploadResults = false;
        g_fe_55FC44 = 0;
        break;
    case 3: {
        const CState *next = reinterpret_cast<const CState *>(a);
        char *flow = reinterpret_cast<char *>(&g_menuFlow);
        if (next->m_id == kMenuStateOnlineCreateAccount) {
            if (flow[0x920]) {
                s->m_sub = 2;
                OnlineTermsShow(&g_screenMgr.m_onlineLoginToLobby, flow + 0x854, flow + 0x874, 0);
                return;
            }
        } else if (g_netSession.m_lobby.m_loggedIn) {
            g_menuFlow.SetState(kMenuStateOnlineMenu, 0);
            return;
        } else {
            char srv = reinterpret_cast<MATCH_VOLATILE char *>(&g_netSession)[0x92E8];   // 0x57BC68; ONLY-MATCHING: volatile
            if (g_netSession.m_state0 == 0x17 && srv) {
                s->m_sub = 0;
                ServerScreen()->Activate2();
                return;
            }
        }
        s->m_sub = 1;
        SignInScreen()->Activate();
        break;
    }
    case 5:
        switch (s->m_sub) {
        case 0: FlowState170_Mode0(a, this); break;
        case 1: FlowState170_Mode1(a, this); break;
        case 2: FlowState170_Mode2(a, this); break;
        case 3: FlowState170_Mode3(a, this); break;
        // 6, 7, 4, 5 call 0x6E370, 0x6E3E0, 0x6E410, 0x6E480; this order must stay.
        case 6: FlowState170_Mode4(a); break;
        case 7: FlowState170_Mode5(a); break;
        case 4: FlowState170_Mode6(a, this); break;
        case 5: FlowState170_Mode7(a); break;
        }
        break;
    }
}

// FUNCTION: 0x0006e680
// Sub-state 7: clears the lobby request flags and shows the lobby error text.
void FlowState170_ShowLobbyError(CB3OnlineLoginToLobbyState *state)
{
    View(state)->m_sub = 7;
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_aborted = true;
    int text = g_netSession.ErrorTextId(g_netSession.m_lobby.m_resultCount);
    g_screenMgr.m_error.Show(0x62, text, 2);
}

// FUNCTION: 0x0006e6d0
// Sub-state 6: shows the lobby event prompt (a retry prompt for the link-state events 3..6).
void FlowState170_ShowEventPrompt(CB3OnlineLoginToLobbyState *state)
{
    View(state)->m_sub = 6;
    int kind = g_xnetLink.m_18;
    if (kind != 4 && kind != 6 && kind != 3 && kind != 5) {
        g_screenMgr.m_error.Show(0x65, LobbyEventTextId(kind), 2);
        return;
    }
    g_screenMgr.m_error.Show(0x65, LobbyEventTextId(kind), 7);
}
