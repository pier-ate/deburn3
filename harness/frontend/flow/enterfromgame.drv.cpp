// Harness driver for src/frontend/flow/enterfromgame.cpp.
#include "flowscreen_standins.h"

CB3Game  g_game;

// 0x17310 CB3Game::IsShowingReplay (this=EAX, ret AL): the mode is kept in ESI across its
// virtual calls (as in harness/hud/hud_standins.h).
int (*volatile g_replayModeSlot)(void *mode);
bool CB3Game::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CB3StageLogic *m = cur->mode;
    if (!m)
        return false;
    if (g_replayModeSlot(m) == 6)
        return true;
    if (g_replayModeSlot(m) == 3)
        return true;
    return false;
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_menuFlow.EnterFromGame();
    g_fsClob();
}
