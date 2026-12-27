/*
 * RenderWare Audio, core: volumes for DirectSound.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include <math.h>
#include "renderware/audio/rwabase.h"

#define rwaMILLIBELMIN (-10000)

// FUNCTION: 0x001FFD40
RwInt32 _rwaVolumeToMillibel(RwReal volume)
{
    RwInt32 millibel;

    if (volume < 0.00001f) {
        return rwaMILLIBELMIN;
    }
    millibel = (RwInt32)((RwReal)log10(volume) * 2000.0f);
    return millibel > 0 ? 0 : millibel;
}
