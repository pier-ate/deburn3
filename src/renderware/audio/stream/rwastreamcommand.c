/*
 * RenderWare Audio, streams: the commands of a stream's object to its engine. They only note what is wanted; stream/rwastreameng.c does it
 * once a frame. A file of its own: in the engine's file CL would write every function that calls one of these behind them.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/rwcore.h"
#include "renderware/audio/rwastream.h"

// FUNCTION: 0x00201E70
void _rwaStreamCommandInitialize(RwaStreamCommand *command)
{
    command->flags = 0;
    command->playState = rwaNODEREQUESTSTOP;
    command->file = NULL;
    command->seek = NULL;
    command->pitch = 1.0f;
    command->looped = FALSE;
}

/* The engine does this when a new file is ready, so volumes that were set while it was being opened are lost. */
// FUNCTION: 0x00201E90
void _rwaStreamCommandResetVolumes(RwaStreamCommand *command, const RwaStreamGraphInfo *graph)
{
    RwUInt32 i;

    for (i = 0; i < graph->numSubstreams; i++) {
        command->substreamVolumes[i] = 1.0f;
    }
}

/* takes back a jump that has not been made yet; the pitch, "repeat" and the state begin anew */
// FUNCTION: 0x00201EC0
void _rwaStreamCommandOpen(RwaStreamCommand *command, RwaStreamFile *file)
{
    command->file = file;
    command->flags = (command->flags & ~rwaSTREAMCOMMANDSEEK) | rwaSTREAMCOMMANDOPEN;
    command->seek = NULL;
    command->pitch = 1.0f;
    command->playState = rwaNODEREQUESTSTOP;
    command->looped = FALSE;
}

// FUNCTION: 0x00201EF0
void _rwaStreamCommandSeek(RwaStreamCommand *command, RwaStreamSeek *seek)
{
    command->seek = seek;
    command->flags |= rwaSTREAMCOMMANDSEEK;
}

// FUNCTION: 0x00201F00
RwBool _rwaStreamCommandSetPitch(RwaStreamCommand *command, RwReal pitch, const RwaStreamGraphInfo *graph)
{
    if (graph->flags & rwaSTREAMGRAPHFIXEDRATE) {
        return FALSE;
    }
    command->flags |= rwaSTREAMCOMMANDPITCH;
    command->pitch = pitch;
    return TRUE;
}

// FUNCTION: 0x00201F20
void _rwaStreamCommandSetSubstreamVolume(RwaStreamCommand *command, const RwaStreamGraphInfo *graph, RwInt32 substream, RwReal volume)
{
    if (substream != -1) {
        command->substreamVolumes[substream] = volume;
    } else {
        RwInt32 i;

        for (i = 0; i < (RwInt32)graph->numSubstreams; i++) {
            command->substreamVolumes[i] = volume;
        }
    }
    command->flags |= rwaSTREAMCOMMANDSUBSTREAMVOLUMES;
}

// FUNCTION: 0x00201F80
void _rwaStreamCommandSetLooped(RwaStreamCommand *command, RwBool looped)
{
    command->looped = looped;
    command->flags |= rwaSTREAMCOMMANDLOOPED;
}

// FUNCTION: 0x00201F90
void _rwaStreamCommandSetPlayState(RwaStreamCommand *command, RwUInt32 playState)
{
    command->playState = playState;
    command->flags |= rwaSTREAMCOMMANDPLAYSTATE;
}
