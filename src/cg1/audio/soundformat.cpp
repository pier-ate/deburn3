// The length of a sound in samples, from its size and format (CSoundFormatHolder).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/unitscale.h"
#include "cg1/audioengine.h"
#include "core/rdataconst.h"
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
#include "audio/engineemitter.h"
#include "camera/enginedsp.h"
#include "core/random.h"
#include "cg1/spheretree.h"     // CPool

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krHalfPower = 0.708f;                                       // the volume of -3 dB (1 / sqrt(2)): no reader found
const float krSilence   = 0.0f;
const float krSideLevel = 0.125f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants587(float r) { return r * krHalfPower + r * krSilence + r * krSideLevel; }

// FUNCTION: 0x001ce000
// The number of samples of the recording, from its size in bytes; those of all channels together.
int CSoundFormatHolder::NumSamples()
{
    CSoundFormat f = m_src->m_format;
    return (int)((float)f.m_size * (8.0f / f.m_bits));
}
