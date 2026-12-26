// audio_r587: the game's source file of row 587 of config/xcu/header_profiles.csv. Part of audioengine.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/unitscale.h"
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

// The file's own constants, in the game's order (row 587 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krHalfPower = 0.708f;                                       // the volume of -3 dB (1 / sqrt(2)): no reader found
const float krSilence   = 0.0f;
const float krSideLevel = 0.125f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants587(float r) { return r * krHalfPower + r * krSilence + r * krSideLevel; }

// FUNCTION: 0x001ce000
int CSoundFormatHolder::FormatTime()
{
    CSoundFormat f = *(CSoundFormat *)(m_src + 0x10);
    return (int)((float)f.m_size * (8.0f / f.m_bits));
}
