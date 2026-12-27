// 0x17310 CB3Game::IsShowingReplay (this=EAX, ret AL): stand-in for src/audio/trafficaudio.cpp (0x148820), as in
// harness/audio/trackaudio.callees.cpp.
#include "game/raceobj.h"
CB3Game g_game;
void *volatile harness_escape_race14[] = {&g_game};
int (*volatile g_replayModeSlot14)(void *mode);
bool CB3Game::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CB3StageLogic *m = cur->mode;
    if (!m)
        return false;
    if (g_replayModeSlot14(m) == 6)
        return true;
    if (g_replayModeSlot14(m) == 3)
        return true;
    if (g_replayModeSlot14(m) == 4)
        return true;
    if (g_replayModeSlot14(m) == 5)
        return true;
    return false;
}
