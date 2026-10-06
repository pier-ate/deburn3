// Menu-flow helpers (config/tu_split.csv, 0x6D100-0x6E0C0: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/lobbyflow.h"
#include "core/conv.h"
#include <string.h>
#include "frontend/flowscreens.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "frontend/online/screens_C_vt_003ABE54.h"
#include "cg1/xnetlink.h"               // SetTitleKey
#include "game/eventrequest.h"
#include "frontend/flow_p15.h"             // OnlineListOpenOn
#include "frontend/online/screens_C_vt_003ABE04.h"

static inline COnlineScreen3ABF34 *LobbyScreen() { return (COnlineScreen3ABF34 *)&g_screenMgr.m_s3810; }

template <class T> static inline T &FieldAt(void *p, int off) { return *(T *)((char *)p + off); }

struct SFlowState144 : CState
{
    int m_mode;                         // +0x18
};
static inline SFlowState144 *View144(C_vt_003AC144 *s)
{
    return static_cast<SFlowState144 *>(static_cast<CState *>(s));
}

extern int g_tourRaceArgs[];            // 0x00463BB0 (src/track/C_vt_003AA0F8.cpp)

struct SFlowState1A8 : CState
{
    int m_mode;                         // +0x18
};
static inline SFlowState1A8 *View1A8(C_vt_003AC1A8 *s)
{
    return static_cast<SFlowState1A8 *>(static_cast<CState *>(s));
}

extern unsigned char g_fe_564900[];     // 0x00564900 the game-setup screen (g_screenMgr.m_sB570, C_vt_003ABECC)

// FUNCTION: 0x0006d100 ?OnMessage@C_vt_003AC1A8@@ (NONMATCHING frame, dispatch, jump table and every call match; only the state-1 arm's four tour stores schedule differently: game loads 9C/B0, stores track.lo, loads B4, stores track.hi, loads B8, pushes the two screen constants, then stores event.lo/hi; ours loads three values first and stores before the pushes; tried: CgsID 64-bit compose, lo/hi locals per pair, escaping g_tourTrack/g_tourEvent/g_fe_463B00)
// Message handler of the keyboard-result state: msg 0 clears the request block (g_screenMgr.m_s4BFC+4),
// msg 3 resets the lobby session and reopens the keyboard, msg 5 acts on a screen result (a) by the
// sub-state (m_mode): 0..2 go through the lobby list set-up, 3 returns to the previous screen.
void C_vt_003AC1A8::OnMessage(int msg, int context, int a, int b)
{
    CONV_ALIGN_NEED();      // the original holds an 8-aligned temporary here (deleted)
    COnlineScreen3ABE54 *kbd = (COnlineScreen3ABE54 *)&g_screenMgr.m_s4BFC;
    char *req = (char *)&g_screenMgr.m_s4BFC + 4;
    switch (msg) {
    case 5:
        switch (a) {
        case 0:
        case 1:
        case 2:
            switch (View1A8(this)->m_mode) {
            case 2:
                g_netSession.Func_1B7AB0(g_netSession.m_lobby.m_userId);
                g_netSession.Func_1B81B0();
                {
                    const char *info = (const char *)LobbyApiGetInfo(g_netSession.m_lobby.m_lobby, 'self');
                    SetTitleKey(info == 0 ? 0 : info + 0x198);
                }
                g_menuFlow.SetState(kState_590, 0);
                break;
            case 1:
                g_fe_463B00 = FieldAt<int>(req, 0x14);
                View1A8(this)->m_mode = 2;
                {
                    unsigned lo = FieldAt<unsigned>(req, 0xC);
                    unsigned hi = FieldAt<unsigned>(req, 0x20);
                    ((unsigned *)&g_tourTrack)[0] = lo;
                    ((unsigned *)&g_tourTrack)[1] = hi;
                }
                {
                    unsigned lo = FieldAt<unsigned>(req, 0x24);
                    unsigned hi = FieldAt<unsigned>(req, 0x28);
                    ((unsigned *)&g_tourEvent)[0] = lo;
                    ((unsigned *)&g_tourEvent)[1] = hi;
                }
                OpenOnlineScreen98E80(&g_screenMgr.m_s4CEC, req);
                break;
            case 0:
                View1A8(this)->m_mode = 1;
                g_fe_564900[0x701] = 0;
                g_fe_564900[0x702] = 0;
                OpenOnlineScreen995F0(req, g_fe_564900, true);
                break;
            }
            break;
        case 3:
            switch (View1A8(this)->m_mode) {
            case 0:
            case 2:
                g_menuFlow.SetState(kState_928, 0);
                break;
            case 1:
                View1A8(this)->m_mode = 0;
                kbd->Activate();
                break;
            }
            break;
        case 0x1B:
            if (View1A8(this)->m_mode == 0)
                kbd->Func_989F0();
            break;
        case 0x1A:
            if (View1A8(this)->m_mode == 0)
                kbd->ClearResult();
            break;
        case 0x19:
            return;
        }
        break;
    case 3:
        View1A8(this)->m_mode = 0;
        g_netSession.Func_1B7CC0();
        g_netSession.Func_FDAC0();
        kbd->Activate();
        break;
    case 0:
        memset(req, 0, 0x3C);
        FieldAt<int>(req, 8) = 6;
        FieldAt<unsigned char>(req, 0x1F) = 3;
        FieldAt<unsigned>(req, 0x18) = (FieldAt<unsigned>(req, 0x18) & 0xFF01FFFF) | 0x10000;
        break;
    }
}

// FUNCTION: 0x0006d360 ?OnMessage@C_vt_003AC144@@
// Message handler of the lobby-result state: msg 3 resets the sub-state and the lobby screen's dialog,
// msg 5 maps a result code (a) to the next state or a dialog action.
void C_vt_003AC144::OnMessage(int msg, int context, int a, int b)
{
    CONV_ALIGN_NEED();      // the original holds an 8-aligned temporary here (deleted)
    COnlineScreen3ABE7C *scr = (COnlineScreen3ABE7C *)&g_screenMgr.m_s4D20;
    switch (msg) {
    case 3:
        View144(this)->m_mode = 0;
        g_fe_463B70 = 0;
        g_fe_463B74 = 0;
        ((COnlineScreen3ABE7C *)&g_screenMgr.m_s4D20)->Func_9C360(0, 0, 0, -1);
        break;
    case 5:
        switch (a) {
        case 1:
            if (View144(this)->m_mode == 0) {
                ((unsigned *)&g_tourTrack)[0] = FieldAt<unsigned>(scr, 8);
                ((unsigned *)&g_tourTrack)[1] = FieldAt<unsigned>(scr, 0xC);
                g_fe_463B00 = FieldAt<int>(scr, 0x34);
                g_menuFlow.SetState(kState_590, 0);
            }
            break;
        case 3:
            if (View144(this)->m_mode != 0)
                break;
            // fall through
        case 0x18:
            g_menuFlow.SetState(kState_928, 0);
            break;
        case 0x1B:
            scr->Func_9E880();
            break;
        case 0x1A:
            scr->HideDialog();
            break;
        case 0x24:
            g_menuFlow.SetState(kState_6F8, 1);
            break;
        case 0x19:
            return;
        }
        break;
    }
}

// FUNCTION: 0x0006d9c0 (NONMATCHING only: the game pushes ebx at entry before the jl; ours shrink-wraps the push past it (Lazy saves); all else matches; tried: early return)
// Applies a hosted-lobby request's result: 0..2 takes the staged settings, 3 reads the game parameters;
// both then open the lobby screen.
void CLobbyFlowState::ApplyHostResult(int result)
{
    COnlineScreen3ABF34 *scr = LobbyScreen();
    if (result >= 0) {
        if (result > 2) {
            if (result == 3) {
                g_netSession.m_lobby.GetGameParams((SLobbyGameParams *)&scr->At<char>(0x131C));
                scr->At<unsigned>(0x1330) |= 1;
                scr->At<char>(0x13A8) = 1;
                struct { int pad; SLobbyGameInfo info; } w;
                SLobbyGameInfo &info = w.info;
                g_netSession.m_lobby.GetGameInfo(&info);
                scr->Open((int)info.m_name);
                m_done = 1;
            }
        } else {
            m_done = 1;
            void *staged = &g_screenMgr.m_s02B8;
            g_tourRaceArgs[0] = FieldAt<int>(staged, 0x28);
            g_fe_463B70 = FieldAt<int>(staged, 8);
            g_fe_463B74 = FieldAt<int>(staged, 0xC);
            SLobbyGameParams *p = (SLobbyGameParams *)&scr->At<char>(0x131C);
            g_netSession.m_lobby.GetGameParams(p);
            p->m_params[0] = g_fe_463B70;
            p->m_params[1] = g_fe_463B74;
            ((char *)&p->m_params[2])[3] = 0;
            p->m_params[2] |= (g_tourRaceArgs[0] << 24) | 1;
            scr->At<char>(0x13A8) = 1;
            struct { int pad; SLobbyGameInfo info; } w;
            SLobbyGameInfo &info = w.info;
            g_netSession.m_lobby.GetGameInfo(&info);
            scr->Open((int)info.m_name);
        }
    }
}

extern bool g_fe_463C67;                // 0x00463C67
extern int  g_fe_463AF0;                // 0x00463AF0 (frontend/flow.h)

// FUNCTION: 0x0006dac0 ?HandleResult@CLobbyFlowState@@ (NONMATCHING the game saves EBX/EBP/ESI/EDI at entry (sub esp,0x44; one epilogue per case) where ours pushes EBX/EBP lazily inside the case-0..2 arm (sub esp,0x40; Lazy saves, unsolved); every case body, call set-up and the loop's address arithmetic read the same in the diff; tried: local flag in the info struct pad, non-LTCG Lobby stand-ins)
// Acts on a result code of the lobby screen (this=EAX, result=ECX): 0..2 collects the lobby's players
// into the tour tables and leaves the lobby, the rest open the next screen or state.
void CLobbyFlowState::HandleResult(int result)
{
    switch (result) {
    case 29:
        g_fe_463B70 = 0;
        g_fe_463B74 = 0;
        g_netSession.Func_1B7CC0();
        g_menuFlow.SetState(kState_928, 0);
        break;
    case 0:
    case 1:
    case 2: {
        struct { char pad[3]; bool found; SLobbyGameInfo info; } w;
        w.found = false;
        g_netSession.m_lobby.GetGameInfo(&w.info);
        int mode = w.info.m_mode;
        g_fe_463B0C = g_netSession.m_numPlayers;
        for (int i = 0; i < g_fe_463B0C; i++) {
            CNetPlayer *player = g_netSession.m_players[i];
            if (player == 0) {
                w.found = true;
                g_fe_463B70 = *(int *)((char *)&g_netSession + 0x9A38);
                g_fe_463B74 = *(int *)((char *)&g_netSession + 0x9A3C);
                if (mode == 1)
                    g_tourRaceArgs[0] = g_fe_57C3CA ? 6 : 7;
                else
                    g_tourRaceArgs[0] = *(int *)((char *)&g_netSession + 0x9A40);
            } else {
                int slot = w.found ? i : i + 1;
                (&g_fe_463B70)[slot * 2] = PlayerAt<int>(player, 0x4D8);
                (&g_fe_463B70)[slot * 2 + 1] = PlayerAt<int>(player, 0x4DC);
                if (mode == 1)
                    g_tourRaceArgs[slot] = PlayerAt<char>(player, 0x4EA) ? 6 : 7;
                else
                    g_tourRaceArgs[slot] = PlayerAt<int>(player, 0x4E0);
            }
        }
        LobbyApiDestroySession(g_netSession.m_lobby.m_session);
        g_netSession.m_lobby.m_session = 0;
        LobbyApiLogout(g_netSession.m_lobby.m_lobby, 0);
        CLobbyClient *lobby = &g_netSession.m_lobby;
        lobby->m_loggedIn = false;
        lobby->GetRequestStatus();
        g_fe_463C67 = true;
        g_netSession.Func_FE4D0(true);
        ((CEventRequest *)&g_fe_463AF0)->Start();
        break;
    }
    case 30:
        m_done = 0;
        ShowLobbyCar();
        break;
    case 27:
        LobbyScreen()->Func_A2DC0();
        break;
    case 25:
        LobbyScreen()->ShowDetail();
        break;
    case 26:
        LobbyScreen()->ClosePopup();
        break;
    case 35:
        m_done = 2;
        OpenOnlineScreen995F0(&LobbyScreen()->At<char>(0x1270), g_fe_564900, false);
        break;
    case 36:
        g_menuFlow.SetState(kState_6F8, 0);
        break;
    case 42:
        m_done = 4;
        ((COnlineScreen3ABE04 *)&g_screenMgr.m_s6BE0)->Activate((const unsigned short *)&LobbyScreen()->At<char>(0x50), 0);
        break;
    case 44:
        m_done = 4;
        OnlineListOpenOn(&g_screenMgr.m_sBDA0, &LobbyScreen()->At<char>(0x50));
        break;
    }
}

// FUNCTION: 0x0006dd70 (NONMATCHING state arrives in ECX not EDX and the m_done store stays after the call setup; orig hoists it above GetGameParams (real callee body not aliasing); tried: swapped params, dummy param, member, store order, asm clobber stand-in, > 2 / == 3 order)
// Applies a lobby request's result: 0..2 copies the tour settings, 3 reads the game parameters.
void CLobbyFlowState::ApplyResult(int result)
{
    CLobbyFlowState *state = this;
    COnlineScreen3ABF34 *scr = LobbyScreen();
    if (result >= 0) {
        if (result > 2) {
            if (result == 3) {
                state->m_done = 1;
                g_netSession.m_lobby.GetGameParams((SLobbyGameParams *)&scr->At<char>(0x131C));
                scr->At<unsigned>(0x1330) |= 1;
                scr->At<char>(0x13A8) = 1;
                scr->Open(scr->At<int>(0x12E0));
            }
        } else {
            g_fe_463B00 = scr->At<int>(0x12F4);
            ((unsigned *)&g_tourTrack)[0] = scr->At<unsigned>(0x12EC);
            ((unsigned *)&g_tourTrack)[1] = scr->At<unsigned>(0x1300);
            ((unsigned *)&g_tourEvent)[0] = scr->At<unsigned>(0x1304);
            ((unsigned *)&g_tourEvent)[1] = scr->At<unsigned>(0x1308);
            state->m_done = 1;
            scr->Open(scr->At<int>(0x12E0));
            scr->At<char>(8) = 1;
        }
    }
}

// FUNCTION: 0x0006de20
// Starts the hosted game when the result is 0..2.
void LobbyFlowStartGame(int result)
{
    if (result >= 0 && result <= 2) {
        g_fe_463B70 = 0;
        g_fe_463B74 = 0;
        g_menuFlow.SetState(kState_928, 0);
    }
}

extern const int g_fe_38DF64[];         // 0x0038DF64 vehicle class -> list class
extern int g_fe_463B20;                 // 0x00463B20
extern int g_fe_463B2C[];               // 0x00463B2C (indexed by g_fe_463B20)
extern bool g_fe_5A3759;                // 0x005A3759
extern bool g_fe_57C3CA;                // 0x0057C3CA

// FUNCTION: 0x0006de50 ?ShowLobbyCar@CLobbyFlowState@@ (NONMATCHING logic and block order follow the game (3 attempts); differs in the register plan: the game holds a zero constant in EBX from 0x6DF37 (cmp byte [..],bl; push ebx x3; mov [0x559660],ebx) and info.m_mode in EDI (reloaded after FindPlayer), ours keeps zero as immediates and mode in EBP/EDI differently, so every later block shifts; bool isTeam is spilled to the dead arg slot in the game; tried: mode local vs info.m_mode, ternary vs if/else sel, goto vs flag form for the none/owner path, if/else bools)
// Picks the vehicle class the lobby game uses (the host's, or ours) and opens the car-show screen on it.
void CLobbyFlowState::ShowLobbyCar()
{
    SLobbyGameInfo info;
    int cls = 7;
    g_netSession.m_lobby.GetGameInfo(&info);
    int mode = info.m_mode;
    int sel;
    if (mode == 1 && g_fe_57C3CA)
        sel = ((unsigned char *)&info)[0x19];
    else
        sel = ((unsigned char *)&info)[0x1D];
    if (sel == 0) {
        cls = 7;
    } else if (sel == 1) {
        if (!g_netSession.IsGameOwner()) {
            CLobbyClient *lobby = &g_netSession.m_lobby;
            int id = g_fe_5A3759 ? g_netSession.m_hostPlayerId : lobby->GetHostPlayerId();
            CgsID car;
            if (id < 0) {
                car = *(CgsID *)((char *)lobby + 0x6BC);
            } else {
                CNetPlayer *player = g_netSession.FindPlayer(g_netSession.GetHostId());
                car = *(CgsID *)((char *)player + 0x4D8);
            }
            if (car)
                cls = g_vehicleCategory[FindCarIndex(car)];
        } else if (g_netSession.IsGameOwner()) {
            m_done = 0;
            cls = 7;
        }
    } else {
        cls = sel - 2;
    }
    m_done = 0;
    g_fe_463B2C[g_fe_463B20] = g_fe_38DF64[cls];
    CLobbyClient *lobby = &g_netSession.m_lobby;
    CgsID owner;
    bool isTeam;
    bool one;
    if (lobby->IsConnected() || g_fe_5A3759) {
        if (!g_fe_5A375A) {
            if (g_netSession.m_hostPlayerId == g_netSession.m_localPlayerId)
                goto none;
        } else if (lobby->IsGameOwner()) {
            goto none;
        }
    }
    if (cls != 7) {
        for (int i = 0; i < ONL_NUM_VEHICLE_CLASSES; i++)
            if (g_vehicleCategory[i] == cls && g_vehicleUnlocked[i])
                goto none;
        owner = g_vehicleList.GetNthOfClass(g_fe_38DF64[cls], 0);
        goto show;
    }
none:
    owner = 0;
show:
    if (mode == 2 || mode == 3 || mode == 4)
        isTeam = true;
    else
        isTeam = false;
    CarShow().m_phase = 0;
    if (g_fe_463B70 | g_fe_463B74)
        one = true;
    else
        one = false;
    ::OpenCarShow(&CarShow(), g_fe_38DF64[cls], owner, isTeam, 1, one, 0, 0);
}

// FUNCTION: 0x0006e060
// Joins the lobby game: reads its info and parameters, then opens the lobby screen.
void CLobbyFlowState::JoinResult(int result)
{
    CONV_STACK_THIS();
    switch (result) {
    case 1:
    case 3: {
        struct { int pad; SLobbyGameInfo info; } w;
        SLobbyGameInfo &info = w.info;
        COnlineScreen3ABF34 *scr = LobbyScreen();
        g_netSession.m_lobby.GetGameInfo(&info);
        g_netSession.m_lobby.GetGameParams((SLobbyGameParams *)&scr->At<char>(0x131C));
        scr->At<unsigned>(0x1330) |= 1;
        scr->At<char>(0x13A8) = 1;
        m_done = 1;
        scr->Open((int)info.m_name);
        break;
    }
    }
}
