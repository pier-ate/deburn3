// Limits how fast an engine-sound parameter may change; and turns the offsets in the loaded career data (Data/PrgData.bin,
// assets/progressiondata.h) into pointers.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/defs.h"
#include "audio/engineaudio.h"
#include "assets/progressiondata.h"

// FUNCTION: 0x001595a0
// The inline function of include/audio/engineaudio.h, which no caller expands. It must stay in the header: the callers then
// assume that it changes every register.
HEADER_INLINE(void LimitParamChange(const CEngineAudioParams *prev, CEngineAudioParams *cur, const CParamRange *limits))

// FUNCTION: 0x001596b0
void CChallengeSet::Relocate(char *base)
{
    groups = (CChallengeGroup *)(base + (int)groups);
    for (int i = 0; i < numGroups; i++) {
        CChallengeGroup *group = &groups[i];
        group->challenges = (CChallengeInfo *)(base + (int)group->challenges);
        for (int j = 0; j < group->numChallenges; j++) {
            CChallengeInfo &challenge = group->challenges[j];
            challenge.stages = (CChallengeStage *)((char *)challenge.stages + (int)base);
        }
    }
}

// FUNCTION: 0x00159710
void CB3ProgressionDataStruct::Relocate(char *base)
{
    sets = (CChallengeSet *)(base + (int)sets);
    for (int i = 0; i < numSets; i++)
        sets[i].Relocate(base);
    extra += (int)base;
}
