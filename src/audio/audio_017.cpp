// Ambience reset (provisional; config/tu_split.csv tu 412, 0x1521C0-0x152290, .CRT$XCU segment
// 393; header blocks H1 H2).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "audio/ambientaudio.h"

// The file's own constants, in the game's order (row 406 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
extern const float g_k39D074 = 0.42f;                 // 0x0039D074 (q34x: LTCG keeps this one copy for the program; vehicleaudio.cpp reads it)
const CgsID kAmbientSoundA =0x5950B33D534E58C0ui64;  // 0x0039D158
const CgsID kAmbientSoundB = 0x5950B33D534A4B40ui64;  // 0x0039D160

// FUNCTION: 0x001521c0
bool CAmbientAudio::Reset()
{
    ReleaseVoice(voiceA);
    ReleaseVoice(voiceB);
    idA = -1;
    idB = -1;
    levelA = 0.0f;
    levelB = 0.0f;
    if (!soundA)
        soundA = FindBankSound(g_ambientBank, &kAmbientSoundA, 0);
    if (!soundB)
        soundB = FindBankSound(g_ambientBank, &kAmbientSoundB, 0);
    time = 0.0f;
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// ==== end of data ====
