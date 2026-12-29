// The random order of the DJ's pieces (ShuffleBytes); that of the songs is made in musicplayer.cpp.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include <stdio.h>
#include <string.h>
#include "cg1/cgsid.h"
#include "audio/musicplayerdata.h"
#include "camera/tracktables.h"
#include "audio/soundmgr.h"
#include "cg1/audioengine.h"
#include "game/racers.h"
#include "game/b3game.h"
#include "frontend/widgetmgr.h"
#include "core/conv.h"
#include "app/feloadtask.h"
#include "input/options.h"
#include "cg1/unicode.h"
#include "audio/musicpreset.h"
#include "vehicle/snapshotbuffer.h"
#include "render/eatrax.h"
#include "core/textbank.h"
#include "race/playerflow.h"            // g_playerFlows (0x154A70)

// The file's own constants, in the game's order.
const float krMusicFront  = 1.0f;                                       // the four levels CMusicStream::Init sets; no reader found in this file
const float krMusicRear   = 0.83f;
const float krMusicCentre = 0.0f;
const float krMusicSub    = 0.14f;

const int knMusicBlockSamples = 2048;
extern const float krStreamBlockTime = (float)knMusicBlockSamples / 44.1f; // 0x005A8A08 46.4399 milliseconds of 2048 samples (read in musicplayer.cpp)

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants411(float r) { return r * krMusicFront + r * krMusicRear + r * krMusicCentre + r * krMusicSub; }

// FUNCTION: 0x001556c0 ShuffleBytes
// Puts the bytes in a random order. Only the order of the DJ's pieces is shuffled with it (CMusicPlayer::ShuffleDjOrder); the songs
// have ShuffleShorts.
void ShuffleBytes(unsigned count, unsigned char *bytes)
{
    for (unsigned i = 0; i < count; i++) {
        unsigned j = g_soundRandom.Int() % (count - i) + i;
        unsigned char t = bytes[i];
        unsigned char u = bytes[j];
        bytes[j] = t;
        bytes[i] = u;
    }
}
