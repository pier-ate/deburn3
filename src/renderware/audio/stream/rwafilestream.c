/*
 * RenderWare Audio, streams: reading a stream file (.rws) in the background.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 *
 * The file is a chunk 0x80D with a header (chunk 0x80E, rwastream.h) and the data (0x80F). Opening goes from one request to the next in
 * _rwaFileStreamCallBack. After that the data goes into a ring of buffers, each with one piece of every substream, and from there to the
 * stream source. The ring "requests" holds what is to be read or where to go in the file next; one request is served at a time.
 *
 * With a second ring the buffers are copied into it as soon as a segment does not end or begin with a whole buffer, so that no gap is
 * heard: FileStreamCopy puts the pieces of every channel behind each other.
 */
#include <xtl.h>

#include "renderware/audio/rwastream.h"
#include "renderware/audio/rwathread.h"

#define CHUNKSTREAM 0x80D
#define CHUNKHEADER 0x80E
#define CHUNKDATA   0x80F

#define SIZEOFCHUNKHEADER 20            /* the header's own size word and what follows it, up to the pointers */

#define FILESTREAMFAILEDFILE  5
#define FILESTREAMFAILEDFOUND 6

#define FileStreamLock(stream)   WaitForSingleObject((stream)->lock, INFINITE)
#define FileStreamUnlock(stream) ReleaseSemaphore((stream)->lock, 1, NULL)

/* what one more buffer needs in the memory of the first ring: its entry, position and description */
#define SIZEOFENTRIES (sizeof(RwaFileStreamEntry) + sizeof(RwaBufferPosition) + sizeof(RwaBufferDesc))

/* the other way round than FileStreamAlloc */
static __inline void FileStreamFree(RwUInt8 **memory)
{
    RwaFreeAligned(*memory);
    *memory = NULL;
}

// FUNCTION: 0x002024A0
static void FileStreamClose(RwaFileStream *stream)
{
    if (stream->flags & rwaFILESTREAMFLAGCLOSED) {
        return;
    }
    if (stream->flags & rwaFILESTREAMFLAGFOUND) {
        _rwaFileClose(&stream->request);
    }
    if (stream->memory && !(stream->flags & rwaFILESTREAMFLAGUSERMEMORY)) {
        FileStreamFree(&stream->memory);
    }
    if (stream->memory2 && !(stream->flags & rwaFILESTREAMFLAGUSERMEMORY2)) {
        FileStreamFree(&stream->memory2);
    }
    if (stream->entries && !(stream->flags & rwaFILESTREAMFLAGUSERENTRIES)) {
        RwaFree(stream->entries);
    }
    if (stream->header) {
        stream->freeFn(stream->header, stream->memoryData);
        stream->header = NULL;
    }
    if (stream->lock) {
        CloseHandle(stream->lock);
    }
    _rwaRingDeinitialize(&stream->requests);
    stream->flags |= rwaFILESTREAMFLAGCLOSED;
}

// FUNCTION: 0x002025A0
void RwaFileStreamClose(RwaFileStream *stream)
{
    FileStreamClose(stream);
}

// FUNCTION: 0x002025B0
RwUInt32 _rwaFileStreamFindSegmentByUUID(RwaFileStream *stream, const RwUUID *uuid)
{
    RwUInt32 i;

    for (i = 0; i < stream->header->numSegments; i++) {
        if (stream->header->segments[i].id.uuid && RwaUUIDCompare(stream->header->segments[i].id.uuid, uuid) == 0) {
            return i;
        }
    }
    return 0;
}

// FUNCTION: 0x00202610
RwUInt32 _rwaFileStreamFindSegmentByName(RwaFileStream *stream, RwChar *name)
{
    RwUInt32 i;

    for (i = 0; i < stream->header->numSegments; i++) {
        if (stream->header->segments[i].id.name
            && RWSRCGLOBAL(stringFuncs).vecStrcmp(stream->header->segments[i].id.name, name) == 0) {
            return i;
        }
    }
    return 0;
}

/* begins with what stream->next asks for */
// FUNCTION: 0x00202670
static void FileStreamRequestNext(RwaFileStream *stream)
{
    if (!(stream->flags & rwaFILESTREAMFLAGSBUSY)) {
        RwUInt32 kind = stream->next.kind;

        if (kind & rwaFILESTREAMREQUESTREAD) {
            stream->next.kind = kind & ~rwaFILESTREAMREQUESTREAD;
            stream->flags |= rwaFILESTREAMFLAGREADING;
            _rwaFileRead(&stream->request, stream->next.dst, stream->next.size, _rwaFileStreamCallBack, stream);
        } else if (kind & rwaFILESTREAMREQUESTSEEK) {
            stream->next.kind = kind & ~rwaFILESTREAMREQUESTSEEK;
            stream->flags |= rwaFILESTREAMFLAGSEEKING;
            _rwaFileSeek(&stream->request, stream->next.position, _rwaFileStreamCallBack, stream);
        }
    }
}

static __inline RwUInt32 RoundUp(RwUInt32 value, RwUInt32 unit)
{
    return (value + unit - 1) / unit * unit;
}

/* Copies full buffers of the first ring into the second one until a buffer there is full. The result: that buffer, or NULL. */
// FUNCTION: 0x00202700
// NONMATCHING: 194 rows, registers and stack slots, 1548 bytes for 1508. The game keeps stream in EBX (EBP here) and blockSize in EBP for the
//   rounding of end, and with that has fewer reloads. Same steps in the same order. Tried: 400 of 4,600 combinations of declaration order,
//   operand order and the rounding helper (314 rows before); rwperm.py not yet.
static void *FileStreamCopy(RwaFileStream *stream)
{
    RwaStreamHeader *header = stream->header;
    void            *result = NULL;
    RwUInt32         bufferSize = header->bufferSize;
    RwUInt32         numSubstreams = header->numSubstreams;
    RwBool           srcDone;
    RwBool           dstDone;

    while (!result) {
        RwUInt8            *srcBuffer;
        RwUInt8            *dstBuffer;
        RwaFileStreamEntry *srcEntry;
        RwaFileStreamEntry *dstEntry;
        RwUInt32            srcPosition;
        RwUInt32            dstPosition;
        RwUInt32            i;

        if (!(stream->entries[stream->nextCopied].flags & rwaFILESTREAMENTRYFULL)) {
            return result;
        }
        srcBuffer = stream->memory + stream->nextCopied * bufferSize;
        dstBuffer = stream->memory2 + stream->nextFilled2 * bufferSize;
        srcEntry = &stream->entries[stream->nextCopied];
        dstEntry = &stream->entries2[stream->nextFilled2];
        srcPosition = srcEntry->position;
        dstPosition = dstEntry->position;

        for (i = 0; i < numSubstreams; i++) {
            RwaSubstream *substream = &header->substreams[i];
            RwUInt8       numChannels = substream->format->numChannels;
            RwUInt16      interleave = substream->interleave;
            RwUInt16      pieceSize = substream->pad18;
            RwUInt16      blockSize = substream->bytesPerBlock;
            RwUInt32      piece;
            RwUInt32      count = blockSize;
            RwUInt32      unit;
            RwUInt32      total;
            RwUInt32      low;
            RwUInt32      srcOffset;
            RwUInt32      dstOffset;
            RwUInt32      end;
            RwUInt32      size;
            RwUInt32      skip;
            RwUInt16      srcPiece;
            RwUInt16      dstPiece;
            RwUInt16      srcRest;
            RwUInt32      dstRest;
            RwUInt8      *src;
            RwUInt8      *dst;
            RwUInt8       channel;

            /* the biggest unit in which a block can be copied. The game's own mistake: the tests stand in the wrong order, so it is two bytes
               or one. */
            if (!(blockSize & 1)) {
                unit = 2;
                count >>= 1;
            } else if (!(blockSize & 3)) {
                unit = 3;
                count >>= 2;
            } else if (!(blockSize & 7)) {
                unit = 4;
                count >>= 3;
            } else if (!(blockSize & 15)) {
                unit = 5;
                count >>= 4;
            } else {
                unit = 1;
            }

            /* where to go on in both buffers, and how much fits; all for one channel */
            piece = pieceSize;
            total = interleave * piece;
            _rwaMultiply64(srcPosition, total, &srcOffset, &low);
            _rwaMultiply64(dstPosition, total, &dstOffset, &low);
            if (srcEntry->flags & rwaFILESTREAMENTRYLAST) {
                _rwaMultiply64(stream->end, total, &end, &low);
                end = RoundUp(end, blockSize);
            } else {
                end = total;
            }
            srcOffset = RoundUp(srcOffset, substream->bytesPerBlock);
            dstOffset = RoundUp(dstOffset, substream->bytesPerBlock);
            size = end - srcOffset > total - dstOffset ? total - dstOffset : end - srcOffset;
            if (numSubstreams - 1 == i) {
                srcDone = end == srcOffset + size;
                dstDone = total == dstOffset + size;
            }

            srcPiece = (RwUInt16)(srcOffset / piece);
            srcRest = (RwUInt16)(srcOffset - srcOffset / piece * pieceSize);
            dstPiece = (RwUInt16)(dstOffset / piece);
            dstRest = dstOffset - dstPiece * piece;
            skip = (numChannels - 1) * piece;
            src = srcBuffer + srcPiece * numChannels * piece + substream->bufferOffset + srcRest;
            dst = dstBuffer + numChannels * dstPiece * piece + substream->bufferOffset + dstRest;

            for (channel = 0; channel < numChannels; channel++) {
                RwUInt8 *from = src;
                RwUInt8 *to = dst;
                RwUInt16 srcLeft = (RwUInt16)(pieceSize - srcRest);
                RwUInt16 dstLeft = (RwUInt16)(pieceSize - dstRest);
                RwUInt16 left = (RwUInt16)size;
                RwUInt16 k;

                while (left) {
                    if (!srcLeft) {
                        srcLeft = pieceSize;
                        from += skip;
                    }
                    if (!dstLeft) {
                        dstLeft = pieceSize;
                        to += skip;
                    }
                    switch (unit) {
                    case 1:
                        for (k = 0; k < count; k++) {
                            *to++ = *from++;
                        }
                        break;
                    case 2:
                        for (k = 0; k < count; k++) {
                            *(RwUInt16 *)to = *(RwUInt16 *)from;
                            from += sizeof(RwUInt16);
                            to += sizeof(RwUInt16);
                        }
                        break;
                    case 3:
                        for (k = 0; k < count; k++) {
                            *(RwUInt32 *)to = *(RwUInt32 *)from;
                            from += sizeof(RwUInt32);
                            to += sizeof(RwUInt32);
                        }
                        break;
                    case 4:
                        for (k = 0; k < count; k++) {
                            *(unsigned __int64 *)to = *(unsigned __int64 *)from;
                            from += sizeof(unsigned __int64);
                            to += sizeof(unsigned __int64);
                        }
                        break;
                    case 5:
                        for (k = 0; k < count; k++) {
                            *(unsigned __int64 *)to = *(unsigned __int64 *)from;
                            from += sizeof(unsigned __int64);
                            to += sizeof(unsigned __int64);
                            *(unsigned __int64 *)to = *(unsigned __int64 *)from;
                            from += sizeof(unsigned __int64);
                            to += sizeof(unsigned __int64);
                        }
                        break;
                    }
                    dstLeft -= blockSize;
                    srcLeft -= blockSize;
                    left -= blockSize;
                }
                if (blockSize > pieceSize) {
                    src += size;
                    dst += size;
                } else {
                    src += piece;
                    dst += piece;
                }
            }

            if (numSubstreams - 1 == i) {
                dstEntry->segment = srcEntry->segment;
                dstEntry->buffer = srcEntry->buffer;
                dstEntry->pad08 = stream->lastStart;
                if (dstDone) {
                    dstEntry->position = 0;
                    dstEntry->flags = rwaFILESTREAMENTRYFULL;
                    result = dstBuffer;
                    stream->nextFilled2++;
                    if (stream->nextFilled2 == stream->numBuffers2) {
                        stream->nextFilled2 = 0;
                    }
                } else {
                    _rwaMultiply64(dstOffset + size, 0xFFFFFFFF / total, &low, &dstEntry->position);
                    dstEntry->position++;
                }
                if (srcDone) {
                    RwUInt32 copied;
                    RwUInt32 next;

                    FileStreamLock(stream);
                    srcEntry->position = 0;
                    srcEntry->flags = rwaFILESTREAMENTRYFREE;
                    copied = stream->nextCopied;
                    next = copied + 1;
                    if (next == stream->numBuffers) {
                        next = 0;
                    }
                    stream->nextCopied = next;
                    if (stream->pad168 == copied) {
                        stream->pad168 = next;
                        stream->nextGiven = next;
                    }
                    FileStreamUnlock(stream);
                } else {
                    _rwaMultiply64(srcOffset + size, 0xFFFFFFFF / total, &low, &srcEntry->position);
                    srcEntry->position++;
                }
            }
        }
    }
    return result;
}

// FUNCTION: 0x00202CF0
void *RwaFileStreamGetBuffer(RwaFileStream *stream, RwaFileStreamEntry **entry)
{
    RwUInt32 bufferSize;
    RwUInt32 flags;
    RwUInt8 *data;

    FileStreamLock(stream);
    bufferSize = stream->header->bufferSize;
    if (stream->flags & rwaFILESTREAMFLAGCOPYING) {
        RwUInt32 next;

        flags = stream->entries2[stream->current2].flags;
        if (stream->flags & rwaFILESTREAMFLAGFLUSHING) {
            if (!(flags & rwaFILESTREAMENTRYFULL)) {
                FileStreamUnlock(stream);
                return NULL;
            }
        } else if (!(flags & rwaFILESTREAMENTRYFULL) || (flags & rwaFILESTREAMENTRYUSED)) {
            FileStreamUnlock(stream);
            return NULL;
        }
        data = stream->memory2 + stream->current2 * bufferSize;
        *entry = &stream->entries2[stream->current2];
        stream->entries2[stream->current2].flags = rwaFILESTREAMENTRYUSED;
        next = stream->current2 + 1;
        if (next == stream->numBuffers2) {
            next = 0;
        }
        stream->current2 = next;
    } else {
        RwUInt32 given;
        RwUInt32 next;

        flags = stream->entries[stream->nextGiven].flags;
        if (stream->flags & rwaFILESTREAMFLAGFLUSHING) {
            if (!(flags & rwaFILESTREAMENTRYFULL)) {
                FileStreamUnlock(stream);
                return NULL;
            }
        } else if (!(flags & rwaFILESTREAMENTRYFULL) || (flags & rwaFILESTREAMENTRYUSED)) {
            FileStreamUnlock(stream);
            return NULL;
        }
        data = stream->memory + stream->nextGiven * bufferSize;
        *entry = &stream->entries[stream->nextGiven];
        stream->entries[stream->nextGiven].flags = rwaFILESTREAMENTRYUSED;
        given = stream->nextGiven;
        next = given + 1;
        if (next == stream->numBuffers) {
            next = 0;
        }
        stream->nextGiven = next;
        if (stream->nextCopied == given) {
            stream->nextCopied = next;
        }
    }
    stream->cuesLeft--;
    FileStreamUnlock(stream);
    return data;
}

// FUNCTION: 0x00202EA0
void RwaFileStreamFreeBuffer(RwaFileStream *stream, void *data)
{
    RwUInt32 bufferSize;
    RwUInt32 index;

    FileStreamLock(stream);
    bufferSize = stream->header->bufferSize;
    if ((RwUInt8 *)data >= stream->memory && (RwUInt8 *)data < stream->memory + stream->memorySize) {
        index = (RwUInt32)((RwUInt8 *)data - stream->memory) / bufferSize;
        stream->entries[index].flags = rwaFILESTREAMENTRYFREE;
        index++;
        if (index == stream->numBuffers) {
            index = 0;
        }
        if (index == stream->nextGiven) {
            /* it was the only one that somebody had */
            stream->pad168 = stream->nextCopied;
            stream->nextGiven = stream->pad168;
        } else {
            RwBool first = TRUE;

            index = stream->pad168;
            while (stream->entries[index].flags & rwaFILESTREAMENTRYFREE) {
                index++;
                if (index == stream->numBuffers) {
                    index = 0;
                    if (!first) {
                        break;
                    }
                    first = FALSE;
                }
            }
            stream->pad168 = index;
        }
    } else {
        index = (RwUInt32)((RwUInt8 *)data - stream->memory2) / bufferSize;
        stream->entries2[index].flags = rwaFILESTREAMENTRYFREE;
    }
    FileStreamUnlock(stream);
}

/* how much of the last buffer of stream->segment is data (RwaFileStream.end) */
// FUNCTION: 0x00202FC0
// NONMATCHING: 24 rows, registers. The game keeps end in EBP and segment on the stack, this code the other way round. A do-while behind
//   `if (numSubstreams >= 1)` has the game's registers and differs in that test only (3 rows: `cmp ebx,1; jb` for `test ebx,ebx; jbe`), but every
//   form of `> 0` turns the registers again. Tried: about 1,000 forms, 400 s of rwperm.py.
static RwUInt32 FileStreamGetEnd(RwaFileStream *stream)
{
    RwaStreamSegment *segment = stream->segment;
    RwaSubstream     *substream = stream->header->substreams;
    RwUInt32          end = 0;
    RwUInt32          largest = 0;
    RwUInt32          i;

    for (i = 0; i < stream->header->numSubstreams; i++) {
        if (segment->substreamSizes[i] > largest) {
            RwUInt32 high;
            RwUInt32 part;

            largest = segment->substreamSizes[i];
            part = segment->substreamSizes[i] % substream->bufferSize;
            _rwaMultiply64(part, 0xFFFFFFFF / substream->bufferSize, &high, &part);
            part++;
            if (part > end) {
                end = part;
            }
        }
        substream++;
    }
    if (end == 1) {
        return rwaFILESTREAMWHOLEBUFFER;
    }
    return end;
}

// FUNCTION: 0x00203080
RwBool RwaFileStreamSeek(RwaFileStream *stream, RwUInt32 substreamIndex, RwUInt32 offset)
{
    RwaSubstream    *substream = &stream->header->substreams[substreamIndex];
    RwUInt32         buffer = offset / stream->header->substreams[substreamIndex].bufferSize;
    RwaStreamHeader *header;
    RwUInt32         numChannels;
    RwUInt32         rest;
    RwUInt32         start;
    RwUInt32         position;
    RwUInt32         i;

    {
        RwUInt32 high;
        RwUInt32 low;

        _rwaMultiply64(buffer, substream->bufferSize, &high, &low);
        start = offset - low;
        rest = start;
    }
    numChannels = 1;
    if (!(substream->format->flags & rwaWAVEFORMATFLAG4)) {
        numChannels = substream->format->numChannels;
    }

    /* where in the buffer: to the beginning of a block, as a part of the buffer */
    if (start % (substream->bytesPerBlock * numChannels)) {
        start = (start + substream->bytesPerBlock * numChannels - 1) / (substream->bytesPerBlock * numChannels) * substream->bytesPerBlock
                * numChannels;
    }
    start /= substream->bytesPerBlock * numChannels;
    {
        RwUInt32 high;

        _rwaMultiply64(start, 0xFFFFFFFF / (substream->bufferSize / (substream->bytesPerBlock * numChannels)), &high, &start);
    }
    if (start & ~1) {
        start++;
    }

    /* the same for the other substreams; nobody uses the result */
    header = stream->header;
    for (i = 0; i < header->numSubstreams; i++) {
        RwUInt32 unit = header->substreams[i].bytesPerBlock * numChannels;

        if (rest % unit) {
            rest = (rest + unit - 1) / unit * unit;
        }
    }

    position = header->bufferSize * buffer + header->dataOffset + stream->nextSegment->offset;
    FileStreamLock(stream);
    if (_rwaRingPut(&stream->requests, 0, 0, position, 0, rwaFILESTREAMREQUESTSEEK)) {
        if (stream->segment != stream->nextSegment) {
            stream->segment = stream->nextSegment;
            stream->end = FileStreamGetEnd(stream);
        }
        stream->start = start;
        stream->numSegmentBuffers = stream->segment->size / stream->header->bufferSize;
        stream->buffersLeft = stream->numSegmentBuffers - buffer;
        stream->cuesLeft = stream->numSegmentBuffers - buffer;
        FileStreamUnlock(stream);
        return TRUE;
    }
    FileStreamUnlock(stream);
    return FALSE;
}

// FUNCTION: 0x00203290
void RwaFileStreamFlush(RwaFileStream *stream)
{
    if (stream->flags & rwaFILESTREAMFLAGOPEN) {
        RwaFileStreamEntry *entry;
        void               *data;

        _rwaRingFlush(&stream->requests);
        _rwaFileRequestCancel(&stream->request);
        stream->flags &= ~(rwaFILESTREAMFLAGREADING | rwaFILESTREAMFLAGSEEKING);

        FileStreamLock(stream);
        stream->flags |= rwaFILESTREAMFLAGFLUSHING;
        while (stream->entries[stream->current].flags & rwaFILESTREAMENTRYREADING) {
            stream->entries[stream->current].flags = rwaFILESTREAMENTRYFREE;
            stream->current++;
            if (stream->current == stream->numBuffers) {
                stream->current = 0;
            }
        }
        FileStreamUnlock(stream);

        do {
            data = RwaFileStreamGetBuffer(stream, &entry);
            if (data) {
                RwaFileStreamFreeBuffer(stream, data);
            }
        } while (data);
        if (stream->flags & rwaFILESTREAMFLAGCOPYING) {
            RwUInt32 i;

            for (i = 0; i < stream->numBuffers; i++) {
                stream->entries[i].flags = rwaFILESTREAMENTRYFREE;
            }
        }
        if (stream->entries2) {
            stream->entries2[stream->nextFilled2].position = 0;
        }
        stream->pad168 = 0;
        stream->nextGiven = 0;
        stream->current = 0;
        stream->nextCopied = 0;
        stream->pad160 = 0;
        stream->flags &= ~rwaFILESTREAMFLAGFLUSHING;
    }
}

// FUNCTION: 0x00203410
RwUInt32 RwaFileStreamGetOffset(RwaFileStream *stream, RwaFileStreamEntry *entry, RwUInt32 substream)
{
    RwaSubstream *description = &stream->header->substreams[substream];
    RwUInt32      samples = RwaWaveGetSamplesFromBytes(description->format, description->bufferSize);
    RwUInt32      offset = entry->buffer * samples;
    RwUInt32      inBuffer;
    RwUInt32      low;

    _rwaMultiply64(entry->pad08, samples, &inBuffer, &low);
    return offset + inBuffer;
}

/* memory for one of the rings; it closes the stream if there is none */
// FUNCTION: 0x00203460
static void *FileStreamAlloc(RwaFileStream *stream, RwUInt32 size, RwUInt8 **memory)
{
    *memory = (RwUInt8 *)RwaMallocAligned(size, rwaID_STREAM | 0x30000);
    if (!*memory) {
        FileStreamClose(stream);
        return NULL;
    }
    return stream->memory;
}

// FUNCTION: 0x00203490
void RwaFileStreamSetSegmentByName(RwaFileStream *stream, RwChar *name)
{
    stream->nextSegment = &stream->header->segments[_rwaFileStreamFindSegmentByUUID(stream, (const RwUUID *)name)];
}

// FUNCTION: 0x002034C0
void RwaFileStreamSetSegmentByUUID(RwaFileStream *stream, const RwUUID *uuid)
{
    stream->nextSegment = &stream->header->segments[_rwaFileStreamFindSegmentByName(stream, (RwChar *)uuid)];
}

// FUNCTION: 0x002034F0
void RwaFileStreamUpdate(RwaFileStream *stream)
{
    if (_rwaFileRequestPoll(&stream->request)) {
        if (!RwaRingIsEmpty(&stream->requests) && !(stream->flags & (rwaFILESTREAMFLAGSBUSY | rwaFILESTREAMFLAGCLOSING))
            && _rwaRingGet(&stream->requests, &stream->next)) {
            FileStreamRequestNext(stream);
        }

        /* the second ring is needed from the first buffer that is not whole up to when it is empty again */
        if (!(stream->entries[stream->nextCopied].flags & rwaFILESTREAMENTRYFREE) && stream->memory2
            && !(stream->entries2[stream->nextFilled2].flags & (rwaFILESTREAMENTRYFULL | rwaFILESTREAMENTRYUSED))) {
            if (stream->entries[stream->pad168].position == 0 && stream->entries2[stream->nextFilled2].position == 0
                && (!(stream->entries[stream->pad168].flags & rwaFILESTREAMENTRYLAST) || stream->end == rwaFILESTREAMWHOLEBUFFER)) {
                if (stream->entries2[stream->current2].flags == rwaFILESTREAMENTRYFREE) {
                    stream->flags &= ~rwaFILESTREAMFLAGCOPYING;
                }
            } else {
                stream->flags |= rwaFILESTREAMFLAGCOPYING;
                FileStreamCopy(stream);
            }
        }
    }
}

// FUNCTION: 0x00203610
// NONMATCHING: 56 rows, 732 bytes for 763. The game has the block "unlock, return WAITING" twice (0x2036FE, 0x203717), this code once; eax,
//   ecx and edx are turned round behind it. With the same tests as if / else around the reading part it is 30 rows, with a do-while the second
//   block is there and 38 rows differ. Tried: about 300 forms, 200 s of rwperm.py (45 rows).
RwUInt32 RwaFileStreamGetStatus(RwaFileStream *stream)
{
    FileStreamLock(stream);
    while (stream->entries[stream->pad160].flags == rwaFILESTREAMENTRYFREE) {
        RwUInt32 bufferSize = stream->header->bufferSize;
        RwUInt32 numFree;

        if (stream->pad160 == stream->pad168) {
            numFree = stream->numBuffers;
        } else if (stream->pad160 > stream->pad168) {
            numFree = stream->numBuffers - stream->pad160 + stream->pad168;
        } else {
            numFree = stream->pad168 - stream->pad160;
        }
        if (numFree < stream->numBuffers - stream->minFree) {
            FileStreamUnlock(stream);
            return rwaFILESTREAMSTATUSWAITING;
        }
        if (stream->buffersLeft) {
            RwUInt32 result = rwaFILESTREAMSTATUSREADING;
            RwUInt32 count = stream->maxRead;
            RwUInt32 offset;
            RwUInt32 first;
            RwUInt32 second;
            RwUInt32 bytes;

            if (count > numFree) {
                count = numFree;
            }
            if (count > stream->buffersLeft) {
                count = stream->buffersLeft;
            }
            if (count > 0x7FFFFFFF) {
                count = 0x7FFFFFFF;
            }
            /* up to the end of the memory, and from its beginning */
            count *= bufferSize;
            offset = stream->pad160 * bufferSize;
            first = stream->memorySize - offset;
            if (first > count) {
                first = count;
            }
            second = count - first;
            bytes = 0;
            if (first) {
                if (_rwaRingPut(&stream->requests, (RwUInt32)(stream->memory + offset), first, 0, 0, rwaFILESTREAMREQUESTREAD)) {
                    bytes = first;
                } else {
                    FileStreamUnlock(stream);
                    return rwaFILESTREAMSTATUSFULL;
                }
            }
            if (second) {
                if (_rwaRingPut(&stream->requests, (RwUInt32)stream->memory, second, 0, 0, rwaFILESTREAMREQUESTREAD)) {
                    bytes += second;
                } else {
                    result = rwaFILESTREAMSTATUSFULL;
                }
            }

            while (bytes) {
                RwaFileStreamEntry *entry = &stream->entries[stream->pad160];
                RwUInt32            next;

                entry->buffer = stream->numSegmentBuffers - stream->buffersLeft;
                entry->segment = stream->segment;
                entry->flags = rwaFILESTREAMENTRYREADING;
                if (stream->lastStart != stream->start) {
                    entry->position = stream->start;
                    stream->lastStart = stream->start;
                } else {
                    entry->position = 0;
                }
                entry->pad08 = stream->lastStart;
                bytes -= bufferSize;
                stream->buffersLeft--;
                next = stream->pad160 + 1;
                if (next == stream->numBuffers) {
                    next = 0;
                }
                stream->pad160 = next;
            }
            if (!stream->buffersLeft && stream->end != rwaFILESTREAMWHOLEBUFFER && (stream->flags & rwaFILESTREAMFLAGLOOPED)) {
                RwUInt32 last = stream->pad160 > 0 ? stream->pad160 - 1 : stream->numBuffers - 1;

                stream->entries[last].flags |= rwaFILESTREAMENTRYLAST;
            }
            FileStreamUnlock(stream);
            return result;
        }

        /* from the beginning again */
        FileStreamUnlock(stream);
        if (stream->flags & rwaFILESTREAMFLAGLOOPED) {
            if (!RwaFileStreamSeek(stream, 0, 0)) {
                return rwaFILESTREAMSTATUSSEEKFAILED;
            }
            FileStreamLock(stream);
        } else {
            return rwaFILESTREAMSTATUSEND;
        }
    }
    FileStreamUnlock(stream);
    return rwaFILESTREAMSTATUSWAITING;
}

// FUNCTION: 0x00203910
// NONMATCHING: 71 rows, the same size. In the part for READINGID the zero lives in EBX and found in EBP, here the other way round, and eax, ecx
//   and edx are turned round from there to the next part; `mov edx,1` at 0x2041CC stands in front of the jump, here in both ways behind it.
//   Tried: about 350 forms (order of the zeros, the tests, the subtraction, minFree), 200 s of rwperm.py: 45 rows, but with a `char headerSize`
//   that cuts the size off, so it was not taken over. The way there may still be in how READINGSIZES treats headerSize.
void _rwaFileStreamCallBack(void *handle, RwUInt32 size, RwUInt32 status, RwUInt32 event, void *data)
{
    RwaFileStream *stream = (RwaFileStream *)data;

    if (stream->flags & rwaFILESTREAMFLAGREADING) {
        RwUInt32 bufferSize = stream->header->bufferSize;

        stream->flags &= ~rwaFILESTREAMFLAGREADING;
        FileStreamLock(stream);
        if (stream->flags & rwaFILESTREAMFLAGFLUSHING) {
            FileStreamUnlock(stream);
            return;
        }
        while (size) {
            RwUInt32 next;

            if (stream->entries[stream->current].flags & rwaFILESTREAMENTRYLAST) {
                stream->entries[stream->current].flags = rwaFILESTREAMENTRYFULL | rwaFILESTREAMENTRYLAST;
                if (stream->memory2 && stream->end != rwaFILESTREAMWHOLEBUFFER) {
                    stream->entries[stream->current].flags |= rwaFILESTREAMENTRYUSED;
                }
            } else {
                stream->entries[stream->current].flags = rwaFILESTREAMENTRYFULL;
            }
            next = stream->current + 1;
            if (next == stream->numBuffers) {
                next = 0;
            }
            stream->current = next;
            size -= bufferSize;
        }
        FileStreamUnlock(stream);
    } else if (stream->flags & rwaFILESTREAMFLAGSEEKING) {
        stream->flags &= ~rwaFILESTREAMFLAGSEEKING;
    } else if (stream->flags & rwaFILESTREAMFLAGOPENING) {
        /* the file is open, or the next stream in it is wanted */
        stream->flags &= ~rwaFILESTREAMFLAGOPENING;
        if (status == rwaFILESTATUSFAILED) {
            if (stream->openCallBack) {
                stream->openCallBack(stream, FILESTREAMFAILEDFOUND, stream->openCallBackData);
            }
            FileStreamClose(stream);
            return;
        }
        stream->flags |= rwaFILESTREAMFLAGFOUND;
        stream->flags |= rwaFILESTREAMFLAGFINDINGSTREAM;
        _rwaFileFindChunk(stream->request.file, &stream->request, stream->chunk.type, &stream->chunk, _rwaFileStreamCallBack, stream);
        return;
    } else if (stream->flags & rwaFILESTREAMFLAGFINDINGSTREAM) {
        /* the stream's chunk or its header's */
        stream->flags &= ~rwaFILESTREAMFLAGFINDINGSTREAM;
        if (status == rwaFILESTATUSFAILED || (stream->chunk.type != CHUNKHEADER && stream->chunk.type != CHUNKSTREAM)) {
            if (stream->openCallBack) {
                stream->openCallBack(stream, status | 1, stream->openCallBackData);
            }
            FileStreamClose(stream);
            return;
        }
        if (stream->chunk.type == CHUNKSTREAM) {
            stream->flags |= rwaFILESTREAMFLAGFINDINGSTREAM;
            _rwaFileFindChunk(stream->request.file, &stream->request, CHUNKHEADER, &stream->chunk, _rwaFileStreamCallBack, stream);
        } else {
            stream->flags |= rwaFILESTREAMFLAGREADINGSIZES;
            _rwaFileRead(&stream->request, &stream->sizes, sizeof(RwaStreamHeaderSizes), _rwaFileStreamCallBack, stream);
        }
        return;
    } else if (stream->flags & rwaFILESTREAMFLAGREADINGSIZES) {
        RwUInt32 headerSize = 0;

        stream->flags &= ~rwaFILESTREAMFLAGREADINGSIZES;
        if (status == rwaFILESTATUSFAILED) {
            if (stream->openCallBack) {
                stream->openCallBack(stream, FILESTREAMFAILEDFILE, stream->openCallBackData);
            }
            FileStreamClose(stream);
            return;
        }
        if (!stream->wanted.name && !stream->wanted.uuid) {
            headerSize = stream->sizes.headerSize;
            stream->flags |= rwaFILESTREAMFLAGREADINGHEADER;
        } else {
            if (stream->sizes.uuidSize) {
                headerSize = sizeof(RwUUID);
            }
            if (stream->sizes.nameSize) {
                headerSize += stream->sizes.nameSize;
            }
            stream->flags |= rwaFILESTREAMFLAGREADINGID;
        }
        stream->header = (RwaStreamHeader *)stream->mallocFn(headerSize, stream->memoryData);
        if (!stream->header) {
            goto failed;
        }
        _rwaFileRead(&stream->request, stream->header, headerSize, _rwaFileStreamCallBack, stream);
        return;
    } else if (stream->flags & rwaFILESTREAMFLAGREADINGID) {
        /* is it the wanted one? */
        const RwUUID *uuid;
        const RwChar *name;
        RwBool        found;

        stream->flags &= ~rwaFILESTREAMFLAGREADINGID;
        uuid = NULL;
        name = NULL;
        found = FALSE;
        if (status == rwaFILESTATUSFAILED) {
            stream->freeFn(stream->header, stream->memoryData);
            stream->header = NULL;
            if (stream->openCallBack) {
                stream->openCallBack(stream, FILESTREAMFAILEDFILE, stream->openCallBackData);
            }
            FileStreamClose(stream);
            return;
        }
        if (stream->sizes.uuidSize) {
            uuid = (const RwUUID *)stream->header;
        }
        if (stream->sizes.nameSize) {
            name = (const RwChar *)stream->header + stream->sizes.uuidSize;
        }
        if (uuid && stream->wanted.uuid && RwaUUIDCompare(uuid, stream->wanted.uuid) == 0) {
            found = TRUE;
        }
        if (name && stream->wanted.name && RWSRCGLOBAL(stringFuncs).vecStrcmp(name, stream->wanted.name) == 0) {
            found = TRUE;
        }
        stream->freeFn(stream->header, stream->memoryData);
        stream->header = NULL;
        if (found) {
            stream->flags |= rwaFILESTREAMFLAGREADINGSIZES;
            RwaUniqueIDInitialize(&stream->wanted);
            _rwaFileSeek(&stream->request, _rwaFileGetPosition(&stream->request) - stream->sizes.uuidSize - stream->sizes.nameSize,
                         _rwaFileStreamCallBack, stream);
            return;
        }
        /* to the next stream */
        stream->flags |= rwaFILESTREAMFLAGOPENING;
        stream->chunk.type = CHUNKSTREAM;
        _rwaFileSeek(&stream->request,
                     _rwaFileGetPosition(&stream->request) + (stream->chunk.size - stream->sizes.uuidSize - stream->sizes.nameSize)
                         - SIZEOFCHUNKHEADER,
                     _rwaFileStreamCallBack, stream);
        return;
    } else if (stream->flags & rwaFILESTREAMFLAGREADINGHEADER) {
        stream->flags &= ~rwaFILESTREAMFLAGREADINGHEADER;
        if (status == rwaFILESTATUSFAILED) {
            if (stream->openCallBack) {
                stream->openCallBack(stream, FILESTREAMFAILEDFILE, stream->openCallBackData);
            }
            FileStreamClose(stream);
            return;
        }
        if (!_rwaStreamHeaderParse(stream->header)) {
            stream->freeFn(stream->header, stream->memoryData);
            stream->header = NULL;
            if (stream->openCallBack) {
                stream->openCallBack(stream, status | 1, stream->openCallBackData);
            }
            FileStreamClose(stream);
            return;
        }
        stream->flags |= rwaFILESTREAMFLAGFINDINGDATA;
        _rwaFileSeek(&stream->request,
                     _rwaFileGetPosition(&stream->request) + (stream->chunk.size - stream->sizes.headerSize) - SIZEOFCHUNKHEADER,
                     _rwaFileStreamCallBack, stream);
        return;
    } else if (stream->flags & rwaFILESTREAMFLAGFINDINGDATA) {
        stream->flags &= ~rwaFILESTREAMFLAGFINDINGDATA;
        if (status == rwaFILESTATUSFAILED) {
            stream->freeFn(stream->header, stream->memoryData);
            stream->header = NULL;
            if (stream->openCallBack) {
                stream->openCallBack(stream, FILESTREAMFAILEDFILE, stream->openCallBackData);
            }
            FileStreamClose(stream);
            return;
        }
        stream->flags |= rwaFILESTREAMFLAGREADINGDATA;
        _rwaFileReadChunkHeader(&stream->request, &stream->chunk, _rwaFileStreamCallBack, stream);
        return;
    } else if (stream->flags & rwaFILESTREAMFLAGREADINGDATA) {
        RwUInt32 bufferSize = stream->header->bufferSize;
        RwUInt32 count;
        RwUInt32 i;

        stream->flags &= ~rwaFILESTREAMFLAGREADINGDATA;
        if (status != rwaFILESTATUSFAILED && stream->chunk.type == CHUNKDATA) {
            if (!stream->memory) {
                if (!stream->memorySize) {
                    RwUInt32 number = stream->maxRead;
                    RwUInt32 extra = 0;

                    if (!number) {
                        number = 2;
                    }
                    if (!stream->entries) {
                        extra = SIZEOFENTRIES;
                    }
                    stream->memorySize = (extra + bufferSize) * number;
                }
                if (!FileStreamAlloc(stream, stream->memorySize, &stream->memory)) {
                    if (stream->openCallBack) {
                        stream->openCallBack(stream, status | 1, stream->openCallBackData);
                    }
                    return;
                }
            }
            if ((stream->memorySize2 > 0 || stream->numBuffers2 > 0) && !stream->memory2) {
                if (!stream->memorySize2 && stream->numBuffers2 > 0) {
                    stream->memorySize2 = (bufferSize + sizeof(RwaFileStreamEntry)) * stream->numBuffers2;
                }
                if (!FileStreamAlloc(stream, stream->memorySize2, &stream->memory2)) {
                    if (stream->openCallBack) {
                        stream->openCallBack(stream, status | 1, stream->openCallBackData);
                    }
                    return;
                }
            }

            /* the buffers, and behind them what describes them */
            if (stream->memoryKind == 2) {
                stream->numBuffers = stream->memorySize / bufferSize;
                stream->numBuffers2 = stream->memorySize2 / bufferSize;
            } else {
                stream->numBuffers = stream->memorySize / (bufferSize + SIZEOFENTRIES);
                stream->numBuffers2 = stream->memorySize2 / (bufferSize + sizeof(RwaFileStreamEntry));
            }
            stream->memorySize = stream->numBuffers * bufferSize;
            if (!stream->entries) {
                stream->entries = (RwaFileStreamEntry *)(stream->memory + stream->memorySize);
            }
            stream->positions = (RwaBufferPosition *)(stream->entries + stream->numBuffers);
            stream->buffers = (RwaBufferDesc *)(stream->positions + stream->numBuffers);
            stream->memorySize2 = stream->numBuffers2 * bufferSize;
            if (!stream->memorySize2) {
                if (!(stream->flags & rwaFILESTREAMFLAGUSERMEMORY2) && stream->memory2) {
                    RwaFree(stream->memory2);
                }
                stream->memory2 = NULL;
            }
            stream->entries2 = (RwaFileStreamEntry *)(stream->memory2 + stream->memorySize2);

            if (!stream->minFree) {
                stream->minFree = stream->numBuffers / 2;
                if (!stream->minFree) {
                    stream->minFree = 1;
                }
            }
            if (stream->minFree >= stream->numBuffers) {
                stream->minFree = stream->numBuffers;
            }
            if (!stream->maxRead) {
                stream->maxRead = stream->numBuffers / 2;
                if (!stream->maxRead) {
                    stream->maxRead = 1;
                }
                stream->maxRead = stream->maxRead ? stream->maxRead : 1;
            }
            if (stream->maxRead >= stream->numBuffers) {
                stream->maxRead = stream->numBuffers;
            }

            count = stream->numBuffers2;
            for (i = 0; i < count; i++) {
                stream->entries2[i].position = 0;
                stream->entries2[i].flags = rwaFILESTREAMENTRYFREE;
            }
            count = stream->numBuffers;
            for (i = 0; i < count; i++) {
                stream->buffers[i].flags = 0;
                stream->entries[i].position = 0;
                stream->entries[i].flags = rwaFILESTREAMENTRYFREE;
            }
            stream->nextSegment = stream->segment = stream->header->segments;
            stream->end = FileStreamGetEnd(stream);
            stream->flags |= rwaFILESTREAMFLAGPREPARED;
            return;
        }
        stream->freeFn(stream->header, stream->memoryData);
        stream->header = NULL;
        goto failed;
    } else if (stream->flags & rwaFILESTREAMFLAGPREPARED) {
        /* called by the stream engine */
        stream->flags &= ~rwaFILESTREAMFLAGPREPARED;
        stream->flags |= rwaFILESTREAMFLAGOPEN;
        RwaFileStreamSeek(stream, 0, 0);
        RwaFileStreamUpdate(stream);
        if (stream->openCallBack) {
            stream->openCallBack(stream, status == rwaFILESTATUSFAILED, stream->openCallBackData);
        }
        return;
    }

    if (stream->flags & rwaFILESTREAMFLAGCLOSING) {
        stream->closeResult = RwOsGetFileInterface()->rwftell(stream->request.file->handle);
        return;
    }
    if (!RwaRingIsEmpty(&stream->requests) || stream->next.kind) {
        if (stream->next.kind || _rwaRingGet(&stream->requests, &stream->next)) {
            FileStreamRequestNext(stream);
        }
    }
    return;

failed:
    if (stream->openCallBack) {
        stream->openCallBack(stream, status | 1, stream->openCallBackData);
    }
    FileStreamClose(stream);
}

// FUNCTION: 0x002043F0
RwBool RwaFileStreamOpen(RwaFileStream *stream, const RwaFileStreamParams *constParams)
{
    RwaFileStreamParams *params = (RwaFileStreamParams *)constParams;

    stream->flags = 0;
    stream->pad000 = 0;
    stream->lastStart = 0;
    stream->start = 0;
    stream->buffersLeft = 0;
    stream->cuesLeft = 0;
    stream->header = NULL;
    stream->mallocFn = params->mallocFn;
    stream->freeFn = params->freeFn;
    stream->memoryData = params->memoryData;
    stream->openCallBack = params->openCallBack;
    stream->openCallBackData = params->openCallBackData;
    stream->minFree = params->minFree;
    stream->maxRead = params->maxRead;
    RwaUniqueIDInitialize(&stream->wanted);
    RwaUniqueIDSetName(&stream->wanted, params->name);
    RwaUniqueIDSetUUID(&stream->wanted, params->uuid);
    stream->memory2 = (RwUInt8 *)params->memory2;
    stream->memorySize2 = params->memorySize2;
    stream->memory = (RwUInt8 *)params->memory;
    stream->memorySize = params->memorySize;
    stream->pad168 = 0;
    stream->nextGiven = 0;
    stream->current = 0;
    stream->nextCopied = 0;
    stream->pad160 = 0;
    stream->entries = params->entries;
    stream->current2 = 0;
    stream->nextFilled2 = 0;
    stream->end = 0;
    stream->numBuffers2 = params->numBuffers2;
    stream->entries2 = NULL;
    stream->memoryKind = params->memoryKind;

    /* too late: the stream has them already */
    if (!params->mallocFn) {
        params->mallocFn = _rwaStreamHeaderMalloc;
    }
    if (!params->freeFn) {
        params->freeFn = _rwaStreamHeaderFree;
    }
    if (!_rwaRingInitialize(&stream->requests, stream->requestEntries, 3)) {
        return FALSE;
    }
    if (stream->memory) {
        stream->flags |= rwaFILESTREAMFLAGUSERMEMORY;
    }
    if (stream->memory2) {
        stream->flags |= rwaFILESTREAMFLAGUSERMEMORY2;
    }
    if (stream->entries) {
        stream->flags |= rwaFILESTREAMFLAGUSERENTRIES;
    }
    if (!_rwaSemaphoreCreate(&stream->lock, 1, 1)) {
        FileStreamClose(stream);
        return FALSE;
    }

    switch (params->kind) {
    case rwaSTREAMFILENAME: {
        const RwChar *extension = _rwaFindExtension(params->fileName);
        RwChar       *character;

        stream->flags |= rwaFILESTREAMFLAGOPENING;
        stream->chunk.type = CHUNKSTREAM;
        for (character = params->fileName; *character; character++) {
            if (*character == '/') {
                *character = '\\';
            }
        }
        if (RWSRCGLOBAL(stringFuncs).vecStricmp(extension, "rws") == 0 || RWSRCGLOBAL(stringFuncs).vecStricmp(extension, "rws;1") == 0) {
            _rwaFileOpen(&stream->file, &stream->request, 2, 1, params->fileName, _rwaFileStreamCallBack, stream);
            return TRUE;
        }
        break;
    }
    }
    return FALSE;
}
