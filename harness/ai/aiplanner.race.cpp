// 0x17310 CB3Game::IsCrashMode (this=EAX, ret AL) for GenerateProfile 0x172870, which ignores the result.
// Same shape as harness/audio/trafficaudio.replay.cpp.
#define OWN_g_trackDataTables            // (b6x) config/inobject_keep.txt
#include "game/raceobj.h"
#include "ai/aituning.h"
CB3Game g_game;
void *volatile harness_escape_race16[] = {&g_game};
void *volatile harness_escape_tuning16[] = {&g_aiTuning};
int (*volatile g_replayModeSlot16)(void *mode);
bool CB3Game::IsCrashMode()
{
    CStageBase *cur = current;
    if (!cur)
        return false;
    CB3StageLogic *m = cur->mode;
    if (!m)
        return false;
    if (g_replayModeSlot16(m) == 6)
        return true;
    if (g_replayModeSlot16(m) == 3)
        return true;
    return false;
}
