// Puts the two looped scraping sounds of a car (CB3SoundScrape) back to silence.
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
#include "audio/carscrape.h"

// The file's own constants, in the game's order.
const CgsID kCarScrapeLowSound =0x5950B33D534E58C0ui64;  // 0x0039D158 "CARSCRAPLO"
const CgsID kCarScrapeHighSound = 0x5950B33D534A4B40ui64;  // 0x0039D160 "CARSCRAPHI"

// FUNCTION: 0x001521c0
bool CB3SoundScrape::Reset()
{
    ReleaseVoice(voiceA);
    ReleaseVoice(voiceB);
    idA = -1;
    idB = -1;
    m_value = 0.0f;
    m_volume = 0.0f;
    if (!soundA)
        soundA = FindBankSound(g_ambientBank, &kCarScrapeLowSound, 0);
    if (!soundB)
        soundB = FindBankSound(g_ambientBank, &kCarScrapeHighSound, 0);
    m_fade = 0.0f;
    return true;
}

// ==== data this file owns (values and order from the XBE) ====
// ==== end of data ====
