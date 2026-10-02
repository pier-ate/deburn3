// Harness driver for src/frontend/flow/flow_002.cpp.
#include "flowscreen_standins.h"

CRaceObj  g_race;
CFeLoader g_feLoader;
bool      g_752D33;
int       g_fe_463AF0;

// 0x17310 CRaceObj::IsShowingReplay (this=EAX, ret AL): the mode is kept in ESI across its
// virtual calls (as in harness/hud/hud_standins.h).
int (*volatile g_replayModeSlot)(void *mode);
bool CRaceObj::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CGameMode *m = cur->mode;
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
