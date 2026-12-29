/*
 * RenderWare Audio, streams: empty descriptions, for a stream header that is made in memory (the WMA source does it).
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwastream.h"

/* substreamSizes stays as it is */
// FUNCTION: 0x00209F70
void _rwaStreamSegmentInitialize(RwaStreamSegment *segment)
{
    RwaUniqueIDInitialize(&segment->id);
    segment->cues = NULL;
    segment->numCues = 0;
    segment->size = 0;
    segment->offset = 0;
}

/* the format stays as it is */
// FUNCTION: 0x00209F90
void _rwaSubstreamInitialize(RwaSubstream *substream)
{
    RwaUniqueIDInitialize(&substream->id);
    substream->bytesPerBlock = 0;
    substream->pieceSize = 0;
    substream->bufferOffset = 0;
    substream->bufferSize = 0;
    substream->pad10 = 0;
    substream->interleave = 0;
    substream->samplesPerBlock = 0;
}

/* dataOffset stays as it is */
// FUNCTION: 0x00209FC0
void _rwaStreamHeaderInitialize(RwaStreamHeader *header)
{
    RwaUniqueIDInitialize(&header->id);
    header->numSegments = 0;
    header->segments = NULL;
    header->numSubstreams = 0;
    header->substreams = NULL;
    header->pad1C = 0;
    header->bufferSize = 0;
    header->pad28 = 0;
}
