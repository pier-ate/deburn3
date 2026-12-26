// Menu-flow state C_vt_003AC170 (g_menuFlow+0x630) (config/tu_split.csv tu 166, 0x6E0C0-0x6E730,
// .CRT$XCU segment 159: headers H1 H2 H3 H5 H4 H6 H7). The Xbox Live sign-in flow: m_88 is the
// sub-state; OnMessage (0x6E4C0, not decompiled yet) dispatches a result code to one of the
// per-sub-state handlers below (jump table at 0x6E660).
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
#include "frontend/online/screens_C_vt_003ABE34.h"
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
    int  m_7C;                          // +0x7C
    bool m_80;                          // +0x80 the gamertag was copied
    bool m_81;                          // +0x81
    bool m_82;                          // +0x82
    char pad83;
    int  m_84;                          // +0x84 index of the failure message
    int  m_88;                          // +0x88 sub-state 0..7
};
typedef char CheckLayout_SFlowState170[offsetof(SFlowState170, m_88) == 0x88 ? 1 : -1];

static inline SFlowState170 *View(C_vt_003AC170 *s)
{
    return static_cast<SFlowState170 *>(static_cast<CState *>(s));
}

// Not decompiled yet; stand-ins in the harness.
// 0xA52F0: terms screen show (screen, name, tag, flag), all on the stack, ret 0x10.
bool __stdcall OnlineTermsShow(C_vt_003AC0C0 *screen, const char *name, const char *tag, bool flag);
// 0xA4900: list screen open (screen, a, b), all on the stack, ret 0xC: COnlineScreen3AC08C::Activate,
// called as the member in every build (esc54; the stdcall OnlineListOpen view was a final-link alias).
#include "frontend/online/screens_C_vt_003AC08C.h"
#define OnlineListOpen(s, a, b) ((COnlineScreen3AC08C *)(void *)(s))->Activate((a), (b) != 0)
// 0xB4770: stats screen start (screen on the stack, ret 4).
bool __stdcall FeStatsScreenStart(void *screen);
// 0xFE760: lobby event text id (kind in EAX).
int LobbyEventTextId(int kind);

static inline COnlineScreen3ABE34 *SignInScreen()
{
    return reinterpret_cast<COnlineScreen3ABE34 *>(&g_screenMgr.m_s684C);
}

static inline COnlineScreen3ABE44 *ServerScreen()
{
    return reinterpret_cast<COnlineScreen3ABE44 *>(&g_screenMgr.m_s6840);
}
void FlowState170_ShowEventPrompt(C_vt_003AC170 *state);
void FlowState170_ShowLobbyError(C_vt_003AC170 *state);

// FUNCTION: 0x0006e0c0
// Sub-state 0.
void FlowState170_Mode0(int result, C_vt_003AC170 *state)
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
        s->m_88 = 2;
        if (s->m_80) {
            OnlineTermsShow(&g_screenMgr.m_s6C3C, s->m_name, &s->m_4A, 0);
        } else {
            const char *card = reinterpret_cast<const char *>(&g_screenMgr.m_s684C);
            OnlineTermsShow(&g_screenMgr.m_s6C3C, card + 0x4, card + 0x36,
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
            s->m_80 = true;
        }
        break;

    case 3:
        g_netSession.Func_FC9F0();
        g_menuFlow.SetState(kState_610, 0);
        break;
    }
}

// FUNCTION: 0x0006e1b0
// Sub-state 1: result=EAX, state on the stack (ret 4).
void __stdcall FlowState170_Mode1(int result, C_vt_003AC170 *state)
{
    CONV_STACK(state);
    switch (result) {
    case 1:
        if (*reinterpret_cast<const unsigned short *>(reinterpret_cast<const char *>(&g_screenMgr.m_s684C) + 0x2CC)) {
            View(state)->m_88 = 0;
            ServerScreen()->Activate();
            return;
        }
        g_menuFlow.SetState(kState_830, 0);
        break;
    case 3:
        g_menuFlow.SetState(kState_0C0, 0);
        break;
    }
}

// FUNCTION: 0x0006e220
// Sub-state 2: result=EAX, state=ECX.
void FlowState170_Mode2(int result, C_vt_003AC170 *state)
{
    SFlowState170 *s = View(state);
    switch (result) {
    case 0x17:
        g_netSession.Func_FC9F0();
        g_menuFlow.SetState(kState_0C0, 0);
        break;

    case 0x16:
        s->m_88 = 3;
        switch (s->m_84) {
        case -12:
        case -5:
            g_screenMgr.m_s0F0C.Show(0x62, 0x7E, 2);
            break;
        case -6:
            g_screenMgr.m_s0F0C.Show(0x62, 0x7F, 2);
            break;
        case 0:
            break;
        default:
            g_screenMgr.m_s0F0C.Show(0x62, 0x80, 2);
            break;
        }
        break;

    case 0x13:
        if (s->m_81) {
            s->m_88 = 4;
            FeStatsScreenStart(&g_screenMgr.m_sBCD0);
        } else if (g_fe_57BD1C) {
            g_menuFlow.SetState(kState_5B0, 1);
        } else {
            g_menuFlow.SetState(kState_5B0, 0);
        }
        break;
    }
}

// FUNCTION: 0x0006e340
// Sub-state 3: result=EAX, state=ECX.
void FlowState170_Mode3(int result, C_vt_003AC170 *state)
{
    SFlowState170 *s = View(state);
    switch (result) {
    case 1:
        if (s->m_88 == 3) {
            s->m_88 = 1;
            SignInScreen()->Activate();
        }
        break;
    case 3:
        s->m_88 = 1;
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
// ddc port (MATCH 11/11): case 1 as an if/else with both arms calling Func_FC9F0 first, volatile int* compares.
// (formerly NONMATCHING score 1: default `jne` lands on the case-3 ret copy, game's on the final ret; tried: inline bool helper with returns + switch fallthrough (63 -> 1), return/break per arm, default: break, if/else in case 1 (7), if/else-if form (79), duplicated case-3 body with return (7), goto into case 3 (1), guard return (22), switch default return (20), plain-read helper (20); suspect: which identical ret copy the default edge picks; best score 1)
// The m_18 chain is an inlined bool helper with per-test returns (esc23). The helper reads the field as volatile: with a plain read the
// game's reload per compare is lost and the score is 20 (hk1_01).
// Sub-state 4.
void FlowState170_Mode4(int result)
{
    switch (result) {
    case 1: {
        MATCH_VOLATILE int *kind = &g_xnetLink.m_18;    // ddc: a volatile read per compare is the only form that matches
        if (!(*kind == 4 || *kind == 6 || *kind == 3 || *kind == 5)) {
            g_netSession.Func_FC9F0();
            g_menuFlow.SetState(kState_610, 0);
        } else {
            g_netSession.Func_FC9F0();
            reinterpret_cast<char *>(&g_game)[0x2E1D8] = 1;                  // 0x4D5378
            reinterpret_cast<char *>(&g_netSession)[0x30DCB] = 1;            // 0x5A374B
        }
        break;
    }
    case 3:
        g_netSession.Func_FC9F0();
        g_menuFlow.SetState(kState_610, 0);
        break;
    }
}

// FUNCTION: 0x0006e3e0
// Sub-state 7 (b2x: jump table 0x6E660).
void FlowState170_Mode5(int result)
{
    switch (result) {
    case 1:
        g_menuFlow.SetState(kState_0C0, 0);
        break;
    case 3:
        g_menuFlow.SetState(kState_0C0, 0);
        break;
    }
}

// FUNCTION: 0x0006e410
// (esc158: the entry `push edi` is the aligned frame: OnlineListOpen 0xA4900 is aligned in the game, so its
// stand-in carries W4A_NEEDS_ALIGNED and Mode6 keeps the save at entry; without it, score 12.)
// Sub-state 4 (b2x: jump table 0x6E660): result=EAX, state=ECX.
void FlowState170_Mode6(int result, C_vt_003AC170 *state)
{
    SFlowState170 *s = View(state);
    switch (result) {
    case 1:
        if (g_fe_57BD1C && s->m_82 && !(g_netSession.m_lobby.m_game->m_sysFlags & 0x80000)) {
            s->m_82 = false;
            g_menuFlow.SetState(kState_590, 1);
            return;
        }
        s->m_88 = 5;
        OnlineListOpen(&g_screenMgr.m_s7D70, s->m_7C, 0);
        break;
    }
}

// FUNCTION: 0x0006e480
// Sub-state 5 (b2x: jump table 0x6E660).
void FlowState170_Mode7(int result)
{
    switch (result) {
    case 1:
        g_menuFlow.SetState(kState_928, 0);
        break;
    case 3:
        g_menuFlow.SetState(kState_5B0, 0);
        break;
    }
}

#define g_fe_55FC44 IN_OBJECT(g_screenMgr, 0x68b4, char *)  // 0x55FC44 cleared when the flow starts

// FUNCTION: 0x0006e4c0 ?OnMessage@C_vt_003AC170@@UAEXHHHH@Z
// The server byte (0x57BC68) is read through a volatile lvalue into a local before the state test:
// the game loads it into AL between `cmp [0x572980],0x17` and the jne (sv51_03).
// The game saves ECX+EBX at entry (a dead 4-byte slot plus EBX, because it calls the 0x96120
// Activate2 with this=EBX: `mov ebx,0x55fbd0`). Dispatch, jump table order
// (cases 0,1,2,3,6,7,4,5), the three case-3 arms and the msg-0 stores follow the game's order.
// The state's message handler (slot 0). msg 0 resets the flow flags, msg 3 (`a` = the state being
// left for) picks the first sub-state, msg 5 (`a` = the result code) dispatches to the handler of
// the current sub-state (jump table 0x6E660).
void C_vt_003AC170::OnMessage(int msg, int context, int a, int b)
{
    SFlowState170 *s = View(this);
    switch (msg) {
    case 0:
        s->m_82 = false;
        s->m_80 = false;
        s->m_81 = false;
        g_fe_55FC44 = 0;
        break;
    case 3: {
        const CState *next = reinterpret_cast<const CState *>(a);
        char *flow = reinterpret_cast<char *>(&g_menuFlow);
        if (next->m_id == kState_830) {
            if (flow[0x920]) {
                s->m_88 = 2;
                OnlineTermsShow(&g_screenMgr.m_s6C3C, flow + 0x854, flow + 0x874, 0);
                return;
            }
        } else if (g_netSession.m_lobby.m_loggedIn) {
            g_menuFlow.SetState(kState_5B0, 0);
            return;
        } else {
            char srv = reinterpret_cast<MATCH_VOLATILE char *>(&g_netSession)[0x92E8];   // MATCH_VOLATILE: only form found (plain loses 0x6E4C0)
            if (g_netSession.m_state0 == 0x17 && srv) {
                s->m_88 = 0;
                ServerScreen()->Activate2();
                return;
            }
        }
        s->m_88 = 1;
        SignInScreen()->Activate();
        break;
    }
    case 5:
        switch (s->m_88) {
        case 0: FlowState170_Mode0(a, this); break;
        case 1: FlowState170_Mode1(a, this); break;
        case 2: FlowState170_Mode2(a, this); break;
        case 3: FlowState170_Mode3(a, this); break;
        // BEHAVIOUR FIX (b2x): the arms called the wrong handlers (the harness masks call targets). Jump table 0x6E660:
        // 6 -> 0x6E544 calls 0x6E370, 7 -> 0x6E555 calls 0x6E3E0, 4 -> 0x6E566 calls 0x6E410, 5 -> 0x6E577 calls 0x6E480.
        // The functions keep their old names (they are numbered by address, not by sub-state).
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
void FlowState170_ShowLobbyError(C_vt_003AC170 *state)
{
    View(state)->m_88 = 7;
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_aborted = true;
    int text = g_netSession.ErrorTextId(g_netSession.m_lobby.m_resultCount);
    g_screenMgr.m_s0F0C.Show(0x62, text, 2);
}

// FUNCTION: 0x0006e6d0
// Sub-state 6: shows the lobby event prompt (a retry prompt for the link-state events 3..6).
void FlowState170_ShowEventPrompt(C_vt_003AC170 *state)
{
    View(state)->m_88 = 6;
    int kind = g_xnetLink.m_18;
    if (kind != 4 && kind != 6 && kind != 3 && kind != 5) {
        g_screenMgr.m_s0F0C.Show(0x65, LobbyEventTextId(kind), 2);
        return;
    }
    g_screenMgr.m_s0F0C.Show(0x65, LobbyEventTextId(kind), 7);
}
