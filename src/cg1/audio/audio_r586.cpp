// audio_r586: the game's source file of row 586 of config/xcu/header_profiles.csv. Part of audioengine.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/unitscale.h"
#include "core/consts/fifty.h"
#include "core/consts/oldnames.h"
#include "cg1/audioengine.h"
#include "core/rdataconst.h"            // g_k3A69B4
#include "core/conv.h"
#include "audio/musicplayerdata.h"
#include "audio/sfxplayer.h"
#include "audio/trackaudio.h"
#include "audio/soundmgr.h"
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
#include "camera/emitterspec.h"
#include "camera/enginedsp.h"
#include "core/random.h"
#include "cg1/spheretree.h"     // CPool

// The file's own constants, in the game's order (row 586 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krMaxDistance = 50.0f;                                      // no reader found
const float krMinDistance = 10.0f;                                      // no reader found

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants586(float r) { return r * krMaxDistance + r * krMinDistance; }

// A fade of one stream group's level towards a target pair (0x1CDBC0).
struct SGroupFade
{
    float        from[2];               // +0x00
    const float *target;                // +0x08
    float        duration;              // +0x0C
    float        time;                  // +0x10
};

static __forceinline void StepGroupFade(SGroupFade *fade, SStreamGroupLevel *out, float d)
{
    if (fade->time >= 0.0f && fade->duration > 0.0f) {
        float k = 1.0f - fade->time / fade->duration;
        const float *t = fade->target;
        float f0 = fade->from[0];
        out->master = (t[0] - f0) * k + f0;
        float f1 = fade->from[1];
        out->volume = (t[1] - f1) * k + f1;
        fade->time -= d;
    } else if (const float *t = fade->target) {
        out->master = t[0];
        out->volume = t[1];
    }
}

// FUNCTION: 0x001cdbc0
// esc201 (441 -> MATCH): a rolled 16-iteration loop with an `unsigned` counter, the element indexed in the body;
// VC unrolls it 8x itself (the game's `mov esi,2` trip counter; an int counter unrolls without it: 73, unsigned
// char does not unroll: 985). The step caches the target pointer and each `from` in locals (no reload after the
// out stores).
// Advances the 16 stream-group level fades by d seconds.
void CSoundPlayer::Func_1CDBC0(float d)
{
    for (unsigned i = 0; i < 16; i++)
        StepGroupFade((SGroupFade *)(m_pad + 0x2644) + i, &g_streamGroupLevels[i], d);
}
