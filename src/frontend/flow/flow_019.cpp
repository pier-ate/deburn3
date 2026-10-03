// Menu-flow helpers (config/tu_split.csv, 0x6D100-0x6E0C0: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/lobbyflow.h"
#include "core/conv.h"

static inline COnlineScreen3ABF34 *LobbyScreen() { return (COnlineScreen3ABF34 *)&g_screenMgr.m_s3810; }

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
