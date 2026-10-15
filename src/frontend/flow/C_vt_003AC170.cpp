// Menu-flow state C_vt_003AC170 (g_menuFlow+0x630) (config/tu_split.csv tu 166, 0x6E0C0-0x6E730,
// .CRT$XCU segment 159: headers H1 H2 H3 H5 H4 H6 H7). The Xbox Live sign-in flow: m_88 is the
// sub-state; OnMessage (0x6E4C0, not decompiled yet) dispatches a result code to one of the
// per-sub-state handlers below (jump table at 0x6E660).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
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

// FUNCTION: 0x0006e370 (NONMATCHING block order, see below)
// Not a convention problem: block order differs (game: dec/je case1; sub 2/jne end; case-3 body falls through; then the m_18 memory-compare chain, jne back to case 3).
// Ours (volatile compares match the chain form) puts case 3 after `je` to the end. tried: switch fallthrough, if/else-if, volatile reads, nested switch, goto into case 3, regrouped ifs, case-3-first switch + goto, if(result==1) form.
// Sub-state 4.
void FlowState170_Mode4(int result)
{
    switch (result) {
    case 3:
    lbl3:
        g_netSession.Func_FC9F0();
        g_menuFlow.SetState(kState_610, 0);
        break;
    case 1:
        if (!(*(volatile int *)&g_xnetLink.m_18 == 4 || *(volatile int *)&g_xnetLink.m_18 == 6 ||
              *(volatile int *)&g_xnetLink.m_18 == 3 || *(volatile int *)&g_xnetLink.m_18 == 5))
            goto lbl3;
        g_netSession.Func_FC9F0();
        reinterpret_cast<char *>(&g_race)[0x2E1D8] = 1;                  // 0x4D5378
        reinterpret_cast<char *>(&g_netSession)[0x30DCB] = 1;            // 0x5A374B
        break;
    }
}

// FUNCTION: 0x0006e3e0
// Sub-state 5.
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

// FUNCTION: 0x0006e410 (NONMATCHING only the prologue: the game pushes EDI before the result test (no shrink-wrap), here it is pushed after; tried: early return, switch, if/else, nested ifs, else-form, empty case 3, inverted ||, goto/do-while fail paths (worse, 32), named lobby-game local, no direct HarnessEntry call; suspect: lazy-save placement, unexplained (ltcg-matching 'Lazy saves'); best score 12)
// Sub-state 6: result=EAX, state=ECX.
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
// Sub-state 7.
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

extern char g_fe_55FC44;               // 0x55FC44 cleared when the flow starts

// FUNCTION: 0x0006e4c0 ?OnMessage@C_vt_003AC170@@UAEXHHHH@Z (NONMATCHING only the case-3 server test: the game loads the byte at 0x57BC68 into AL between `cmp [0x572980],0x17` and the jne, then `cmp al,dl`; ours compares the byte in memory after the jne; p590: the frame, EBX/ECX pushes and the jump table now agree, the stand-in for Activate2 0x96120 now takes this in EBX directly (its `this + 1` wrote the register); tried: byte/bool local before the test, non-short-circuit `&` (worse))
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
            if (g_netSession.m_state0 == 0x17 && reinterpret_cast<char *>(&g_netSession)[0x92E8]) {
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
        case 6: FlowState170_Mode6(a, this); break;
        case 7: FlowState170_Mode7(a); break;
        case 4: FlowState170_Mode4(a); break;
        case 5: FlowState170_Mode5(a); break;
        }
        break;
    }
}
