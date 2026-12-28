/*
 * RenderWare Audio on the Xbox: the device's list of voices, which the sound manager gives it (RwaSoundManagerSetVoices, 0x1FBE70). The
 * attribute takes a list and stops the voices of the old one; reading it gives the first voice of the list that does not play, NULL if all
 * do.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwavoice.h"
#include "renderware/audio/rwasound.h"

// GLOBAL: 0x004205E0
static RwaObjectRef **deviceVoices = NULL;
// GLOBAL: 0x004205E4
static RwUInt32 numDeviceVoices = 0;

// FUNCTION: 0x0024D5E0
void *_rwaDeviceSetVoices(RwaObject *object, RwInt32 index, void *value)
{
    const RwaDeviceVoices *list = (const RwaDeviceVoices *)value;
    RwUInt32               i;

    if (deviceVoices) {
        for (i = 0; i < numDeviceVoices; i++) {
            RwaObjectRefSetUInt32(deviceVoices[i], rwaVOICEPLAYING, 1, 0);
        }
    }
    if (list) {
        deviceVoices = list->voices;
        numDeviceVoices = list->numVoices;
    } else {
        deviceVoices = NULL;
        numDeviceVoices = 0;
    }
    return object;
}

// FUNCTION: 0x0024D650
void *_rwaDeviceGetFreeVoice(RwaObject *object, RwInt32 index, void *value)
{
    RwUInt32 i;

    for (i = 0; i < numDeviceVoices; i++) {
        if (!RwaObjectRefGetUInt32(deviceVoices[i], rwaVOICEPLAYING, 2, NULL)) {
            *(RwaObjectRef **)value = deviceVoices[i];
            return object;
        }
    }
    *(RwaObjectRef **)value = NULL;
    return object;
}
