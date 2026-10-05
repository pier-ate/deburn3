// 0x17310 CRaceObj::IsShowingReplay (this=EAX, ret AL) for GenerateProfile 0x172870, which ignores the result.
// Same shape as harness/audio/audio_014.replay.cpp.
#include "game/raceobj.h"
#include "ai/aituning.h"
CRaceObj g_race;
void *volatile harness_escape_race16[] = {&g_race};
void *volatile harness_escape_tuning16[] = {&g_aiTuning};
int (*volatile g_replayModeSlot16)(void *mode);
bool CRaceObj::IsShowingReplay()
{
    CLink *cur = current;
    if (!cur)
        return false;
    CGameMode *m = cur->mode;
    if (!m)
        return false;
    if (g_replayModeSlot16(m) == 6)
        return true;
    if (g_replayModeSlot16(m) == 3)
        return true;
    return false;
}
