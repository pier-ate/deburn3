/*
 * RenderWare Audio, core: mix descriptions, which outputs (speakers, reverb, effects) a voice can go to. How loud it is there is in the
 * levels that belong to a description (core/rwamixlev.c).
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwamix.h"

// FUNCTION: 0x001F6340
RwInt32 RwaMixDescGetSize(RwInt32 maxEntries)
{
    return maxEntries * sizeof(RwaMixEntry) + sizeof(RwaMixDesc);
}

// FUNCTION: 0x001F6350
RwaMixDesc *RwaMixDescInitialize(RwaMixDesc *desc, RwInt32 numChannels, RwInt32 maxEntries)
{
    desc->numChannels = numChannels;
    desc->numEntries = 0;
    desc->hasCornerSpeakers = FALSE;
    desc->maxEntries = maxEntries;
    desc->entries = (RwaMixEntry *)(desc + 1);
    return desc;
}

// FUNCTION: 0x001F6370
RwaMixDesc *RwaMixDescCreate(RwInt32 numChannels, RwInt32 maxEntries)
{
    RwaMixDesc *desc = (RwaMixDesc *)RwaMalloc(RwaMixDescGetSize(maxEntries), rwMEMHINTDUR_FUNCTION | rwaID_MIX);

    if (desc) {
        return RwaMixDescInitialize(desc, numChannels, maxEntries);
    }
    return NULL;
}

/* It does not look whether there is room for one more. */
// FUNCTION: 0x001F63B0
RwInt32 RwaMixDescAddEntry(RwaMixDesc *desc, RwInt32 channel, RwInt32 output)
{
    RwaMixEntry *entry = &desc->entries[desc->numEntries];

    entry->channel = channel;
    entry->output = output;
    if (output > 0 && output < 5) {
        desc->hasCornerSpeakers = TRUE;
    }
    return desc->numEntries++;
}
