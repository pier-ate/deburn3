// 0x17310 CRaceObj::IsShowingReplay (this=EAX, ret AL): stand-in for src/audio/audio_014.cpp (0x148820), as in
// harness/audio/audio_015.callees.cpp.
#include "game/raceobj.h"
CRaceObj g_race;
void *volatile harness_escape_race14[] = {&g_race};
int (*volatile g_replayModeSlot14)(void *mode);
bool CRaceObj::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CGameMode *m = cur->mode;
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
