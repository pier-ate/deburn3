/*
 * RenderWare Audio, core: the levels with which one voice goes to the outputs of a mix description.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwamix.h"

// FUNCTION: 0x001F5A00
RwInt32 RwaMixLevelsGetSize(const RwaMixDesc *desc)
{
    return desc->maxEntries * sizeof(RwReal) + sizeof(RwaMixLevels);
}

// FUNCTION: 0x001F5A10
void RwaMixLevelsSet(RwaMixLevels *mix, RwInt32 index, RwReal level)
{
    mix->levels[index] = level;
}

/* The game gives the address of the levels, whose first word is the description: so *mix is the description, and both are freed. */
// FUNCTION: 0x001F5A30
void RwaMixLevelsDestroy(RwaMixLevels **mix)
{
    if (*mix) {
        RwaFree(*mix);
        *mix = NULL;
    }
    RwaFree(mix);
}

// FUNCTION: 0x001F5A60
RwaMixLevels *RwaMixLevelsInitialize(RwaMixLevels *mix, const RwaMixDesc *desc)
{
    RwUInt32 i;

    mix->desc = desc;
    mix->levels = (RwReal *)(mix + 1);
    for (i = 0; i < mix->desc->numEntries; i++) {
        RwaMixLevelsSet(mix, i, 0.0f);
    }
    return mix;
}

// FUNCTION: 0x001F5AA0
RwaMixLevels *RwaMixLevelsCreate(const RwaMixDesc *desc)
{
    RwInt32       size = RwaMixLevelsGetSize(desc);
    RwaMixLevels *mix = (RwaMixLevels *)RwaMalloc(size, rwMEMHINTDUR_FUNCTION | rwaID_MIX);

    if (mix) {
        return RwaMixLevelsInitialize(mix, desc);
    }
    return NULL;
}
