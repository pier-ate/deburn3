/*
 * RenderWare Audio, streams: the header of a stream file. In the file it is one block: the structures, then what they point to in the
 * order of this function; a pointer that is not 0 in the file means that something is there.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/rwcore.h"
#include "renderware/audio/rwacore.h"
#include "renderware/audio/rwastream.h"

/* the bytes of a name with its 0, and what follows it is aligned again */
#define NAMESIZE(name) \
    ((RWSRCGLOBAL(stringFuncs).vecStrlen(name) + _rwaMemoryAlignment) & ~(_rwaMemoryAlignment - 1))

// FUNCTION: 0x00209BF0
RwaStreamHeader *_rwaStreamHeaderParse(RwaStreamHeader *header)
{
    RwUInt8 *memory = (RwUInt8 *)(header + 1);
    RwUInt32 size;
    RwUInt32 i;

    if (header->id.uuid) {
        RwaUniqueIDSetUUID(&header->id, (RwUUID *)memory);
        memory += sizeof(RwUUID);
    }
    if (header->id.name) {
        RwaUniqueIDSetName(&header->id, (RwChar *)memory);
        memory += NAMESIZE((RwChar *)memory);
    }

    header->segments = (RwaStreamSegment *)memory;
    memory += header->numSegments * sizeof(RwaStreamSegment);
    size = header->numSubstreams * sizeof(RwUInt32);
    for (i = 0; i < header->numSegments; i++) {
        RwaStreamSegment *segment = &header->segments[i];

        if (segment->substreamSizes) {
            segment->substreamSizes = (RwUInt32 *)memory;
            memory += size;
        }
    }
    for (i = 0; i < header->numSegments; i++) {
        if (header->segments[i].id.uuid) {
            RwaUniqueIDSetUUID(&header->segments[i].id, (RwUUID *)memory);
            memory += sizeof(RwUUID);
        }
    }
    for (i = 0; i < header->numSegments; i++) {
        if (header->segments[i].id.name) {
            RwaUniqueIDSetName(&header->segments[i].id, (RwChar *)memory);
            memory += NAMESIZE((RwChar *)memory);
        }
    }

    for (i = 0; i < header->numSegments; i++) {
        RwaStreamSegment *segment = &header->segments[i];

        if (segment->cues) {
            segment->cues = (RwaStreamCue *)memory;
            memory += segment->numCues * sizeof(RwaStreamCue);
        }
    }
    for (i = 0; i < header->numSegments; i++) {
        RwaStreamSegment *segment = &header->segments[i];
        RwUInt32          j;

        for (j = 0; j < segment->numCues; j++) {
            if (segment->cues[j].id.uuid) {
                RwaUniqueIDSetUUID(&segment->cues[j].id, (RwUUID *)memory);
                memory += sizeof(RwUUID);
            }
        }
    }
    for (i = 0; i < header->numSegments; i++) {
        RwaStreamSegment *segment = &header->segments[i];
        RwUInt32          j;

        for (j = 0; j < segment->numCues; j++) {
            if (segment->cues[j].id.name) {
                RwaUniqueIDSetName(&segment->cues[j].id, (RwChar *)memory);
                memory += NAMESIZE((RwChar *)memory);
            }
        }
    }

    header->substreams = (RwaSubstream *)memory;
    memory += header->numSubstreams * sizeof(RwaSubstream);
    for (i = 0; i < header->numSubstreams; i++) {
        RwaWaveFormat **format = &header->substreams[i].format;

        if (*format) {
            *format = (RwaWaveFormat *)memory;
            if (!_rwaWaveFormatStream((RwaWaveFormat *)memory, memory, FALSE, FALSE)) {
                return NULL;
            }
            memory += (_rwaWaveFormatGetStreamSize((RwaWaveFormat *)memory) + _rwaMemoryAlignment - 1) & ~(_rwaMemoryAlignment - 1);
        }
    }
    /* stereo ADPCM in the first substream: these numbers are of one channel, whatever the file says */
    if ((!RwaUUIDCompare(header->substreams->format->codec, &rwaUUIDCodecXboxADPCM) ||
         !RwaUUIDCompare(header->substreams->format->codec, &rwaUUIDCodecIMAADPCM)) &&
        header->substreams->format->numChannels == 2) {
        header->substreams->samplesPerBlock = 64;
        header->substreams->bytesPerBlock = 36;
        header->substreams->pieceSize = 4;
    }
    for (i = 0; i < header->numSubstreams; i++) {
        if (header->substreams[i].id.uuid) {
            RwaUniqueIDSetUUID(&header->substreams[i].id, (RwUUID *)memory);
            memory += sizeof(RwUUID);
        }
    }
    for (i = 0; i < header->numSubstreams; i++) {
        if (header->substreams[i].id.name) {
            RwaUniqueIDSetName(&header->substreams[i].id, (RwChar *)memory);
            memory += NAMESIZE((RwChar *)memory);
        }
    }
    return header;
}
