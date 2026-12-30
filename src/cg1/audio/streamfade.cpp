// The fades of the pitch and volume of the 16 groups of sounds, streamed or not. What goes on in the race decides how loud each group
// is to be (SelectStreamGroupLevels, audio/audiogame.cpp, which starts the fades of the first 15); the voices read the result,
// g_streamGroupLevels.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/unitscale.h"
#include "core/consts/fifty.h"
#include "cg1/audioengine.h"
#include "core/rdataconst.h"
#include "core/conv.h"
#include "audio/musicplayerdata.h"
#include "audio/sfxplayer.h"
#include "audio/trackaudio.h"
#include "audio/soundmgr.h"
#include "audio/listener.h"             // SStreamGroupSlot
#include <stdio.h>
#include <string.h>
#include <float.h>
#include <new>
#include <xtl.h>
#include "app/feloadtask.h"
#include "cg1/audiostream.h"
#include "cg1/cgsid.h"
#include "cg1/memstream.h"
#include "core/vec4.h"
#include "core/maths.h"
#include "rw/rwcore.h"
#include "cg1/spheretree.h"
#include "audio/engineemitter.h"
#include "camera/enginedsp.h"
#include "core/random.h"
#include "cg1/spheretree.h"     // CPool

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krMaxDistance = 50.0f;                                      // no reader found
const float krMinDistance = 10.0f;                                      // no reader found

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants586(float r) { return r * krMaxDistance + r * krMinDistance; }

// The fade of one group's pitch and volume from those at its start to the chosen ones; `time` is what is left of it.
static __forceinline void StepGroupFade(SStreamGroupSlot *fade, SStreamGroupLevel *out, float d)
{
    if (fade->time >= 0.0f && fade->duration > 0.0f) {
        float share = 1.0f - fade->time / fade->duration;
        const SStreamGroupOut *target = fade->out;
        float startPitch = fade->frequencyScale;
        out->frequencyScale = (target->frequencyScale - startPitch) * share + startPitch;
        float startVolume = fade->volume;
        out->volume = (target->volume - startVolume) * share + startVolume;
        fade->time -= d;
    } else if (const SStreamGroupOut *target = fade->out) {
        out->frequencyScale = target->frequencyScale;
        out->volume = target->volume;
    }
}

// FUNCTION: 0x001cdbc0
// Advances the fades of the 16 groups by d seconds. The counter must be `unsigned`, and the target pointer and each
// start volume must be read into locals.
void CSoundPlayer::UpdateGroupFades(float d)
{
    for (unsigned i = 0; i < 16; i++)
        StepGroupFade((SStreamGroupSlot *)(m_pad + 0x2644) + i, &g_streamGroupLevels[i], d);
}
