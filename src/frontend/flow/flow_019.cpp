// Menu-flow helpers (config/tu_split.csv, 0x6D100-0x6E0C0: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/lobbyflow.h"
#include "core/conv.h"
#include "frontend/flowscreens.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "assets/idlist.h"
#include "camera/cartables.h"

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
