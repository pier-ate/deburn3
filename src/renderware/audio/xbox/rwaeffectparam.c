/*
 * RenderWare Audio on the Xbox: the device's list of sounds. The attribute takes a list; reading it gives the first sound of the list
 * that does not play. (The file's name was given before its two functions were understood.)
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwavoice.h"
#include "renderware/audio/rwasound.h"

// GLOBAL: 0x004205E0
static RwaObjectRef **soundListSounds = NULL;
// GLOBAL: 0x004205E4
static RwUInt32 soundListCount = 0;

// FUNCTION: 0x0024D5E0
void *_rwaSoundListSet(RwaObject *object, RwInt32 index, void *value)
{
    const RwaSoundList *list = (const RwaSoundList *)value;
    RwUInt32            i;

    if (soundListSounds) {
        for (i = 0; i < soundListCount; i++) {
            RwaObjectRefSetUInt32(soundListSounds[i], rwaVOICEPLAYING, 1, 0);
        }
    }
    if (list) {
        soundListSounds = list->sounds;
        soundListCount = list->count;
    } else {
        soundListSounds = NULL;
        soundListCount = 0;
    }
    return object;
}

// FUNCTION: 0x0024D650
void *_rwaSoundListGet(RwaObject *object, RwInt32 index, void *value)
{
    RwUInt32 i;

    for (i = 0; i < soundListCount; i++) {
        if (!RwaObjectRefGetUInt32(soundListSounds[i], rwaVOICEPLAYING, 2, NULL)) {
            *(RwaObjectRef **)value = soundListSounds[i];
            return object;
        }
    }
    *(RwaObjectRef **)value = NULL;
    return object;
}
