/*
 * RenderWare Audio, streams: the class of streams.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 *
 * The functions that change something take the semaphore _rwaStreamSemaphore, leave a command for the engine (stream/rwastreameng.c) and
 * return; the engine looks at the end of a frame. Those that only ask look into the engine themselves, some without the semaphore.
 */
#include <string.h>
#include "renderware/audio/rwathread.h"
#include "renderware/audio/rwastream.h"
#include "renderware/audio/rwavoice.h"
#include "renderware/audio/rwauuid.h"

static void *StreamAttrSetPosition(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrGetPosition(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrSetLooped(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrOpen(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrSetPlayState(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrGetState(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrGetSourceState(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrGetVoiceState(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrSetSubstreamVolume(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrGetSubstreamVolume(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrSetVolume(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrGetVolume(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrGetNumSegments(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrGetSegmentInfo(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrGetSubstreamInfo(RwaObject *object, RwInt32 index, void *value);
static void *StreamAttrGetVoice(RwaObject *object, RwInt32 index, void *value);

const RwUUID rwaUUIDStreamClass = {0xBFA372E2, 0x46FE, 0x4238, {0x8A, 0xF5, 0xF4, 0xD2, 0x4C, 0x02, 0x34, 0x1C}};

/* the stream source as far as this file looks into it: its file stands behind the node and the pointer to its implementation */
typedef struct StreamSourceNode {
    RwaNode            node;            /* +0x00 */
    RwaImplementation *implementation;  /* +0x58, of the stream source's interface */
    RwaFileStream      file;            /* +0x5C */
} StreamSourceNode;

#define SOURCEGETHEADER(source)                                                                                          \
    ((RwaStreamHeader *)_rwaImplementationGetWord(&(source)->node.object, (source)->implementation, rwaSTREAMSOURCEGETHEADER))
#define SUBSTREAMGETNUMCHANNELS(substream)                                                                               \
    (((substream)->format->flags & rwaWAVEFORMATFLAG4) ? 1 : (substream)->format->numChannels)

// GLOBAL: 0x003C1400
static RwaAttribute streamSetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDStreamSetPosition, rwaUUIDTypePointer, StreamAttrSetPosition),
    RWAATTRIBUTEROW(rwaUUIDStreamSetLooped, rwaUUIDTypeBool, StreamAttrSetLooped),
    RWAATTRIBUTEROW(rwaUUIDStreamOpen, rwaUUIDTypePointer, StreamAttrOpen),
    RWAATTRIBUTEROW(rwaUUIDStreamSetPlayState, rwaUUIDTypeUInt32, StreamAttrSetPlayState),
    RWAATTRIBUTEROW(rwaUUIDStreamSetSubstreamVolume, rwaUUIDTypePointer, StreamAttrSetSubstreamVolume),
    RWAATTRIBUTEROW(rwaUUIDStreamSetVolume, rwaUUIDTypeReal, StreamAttrSetVolume),
};

// GLOBAL: 0x003C1490
static RwaAttribute streamGetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDStreamGetPosition, rwaUUIDTypePointer, StreamAttrGetPosition),
    RWAATTRIBUTEROW(rwaUUIDStreamGetState, rwaUUIDTypeUInt32, StreamAttrGetState),
    RWAATTRIBUTEROW(rwaUUIDStreamGetSourceState, rwaUUIDTypeUInt32, StreamAttrGetSourceState),
    RWAATTRIBUTEROW(rwaUUIDStreamGetVoiceState, rwaUUIDTypeUInt32, StreamAttrGetVoiceState),
    RWAATTRIBUTEROW(rwaUUIDStreamGetSubstreamVolume, rwaUUIDTypePointer, StreamAttrGetSubstreamVolume),
    RWAATTRIBUTEROW(rwaUUIDStreamGetVolume, rwaUUIDTypeReal, StreamAttrGetVolume),
    RWAATTRIBUTEROW(rwaUUIDStreamGetNumSegments, rwaUUIDTypeUInt32, StreamAttrGetNumSegments),
    RWAATTRIBUTEROW(rwaUUIDStreamGetSegmentInfo, rwaUUIDTypePointer, StreamAttrGetSegmentInfo),
    RWAATTRIBUTEROW(rwaUUIDStreamGetSubstreamInfo, rwaUUIDTypePointer, StreamAttrGetSubstreamInfo),
    RWAATTRIBUTEROW(rwaUUIDStreamGetVoice, rwaUUIDTypePointer, StreamAttrGetVoice),
};

/* The engine's module: not static, so these stand among the common variables. */
// GLOBAL: 0x0076411C
void      *_rwaStreamSemaphore;
/* these three are made with the class and never used in the game; what they are is a guess */
// GLOBAL: 0x00764120
RwUInt32   _rwaStreamThreadCount;
// GLOBAL: 0x00764128
RwLinkList _rwaStreamList;
// GLOBAL: 0x00764130
void      *_rwaStreamThreadSemaphore;

// GLOBAL: 0x0041B6C0
static RwLinkList streamPins = {0};
// GLOBAL: 0x0041B6C8
static RwaAttributeSet streamAttributes = {0};
// GLOBAL: 0x0041B6E0
static RwaClass streamClass = {0};

/* four commands that both the public function and the attribute's have in line */
static __inline void StreamSetLooped(RwaStream *stream, RwBool looped)
{
    WaitForSingleObject(_rwaStreamSemaphore, INFINITE);
    _rwaStreamCommandSetLooped(&stream->data.engine.command, looped);
    ReleaseSemaphore(_rwaStreamSemaphore, 1, NULL);
}

static __inline void StreamSetPlayState(RwaStream *stream, RwUInt32 playState)
{
    WaitForSingleObject(_rwaStreamSemaphore, INFINITE);
    _rwaStreamCommandSetPlayState(&stream->data.engine.command, playState);
    ReleaseSemaphore(_rwaStreamSemaphore, 1, NULL);
}

static __inline void StreamSetSubstreamVolume(RwaStream *stream, const RwaStreamSubstreamVolume *volume)
{
    WaitForSingleObject(_rwaStreamSemaphore, INFINITE);
    _rwaStreamCommandSetSubstreamVolume(&stream->data.engine.command, &stream->data.engine.graph, volume->substream, volume->volume);
    ReleaseSemaphore(_rwaStreamSemaphore, 1, NULL);
}

static __inline void StreamSetVolume(RwaStream *stream, RwReal volume)
{
    WaitForSingleObject(_rwaStreamSemaphore, INFINITE);
    _rwaStreamCommandSetVolume(&stream->data.engine.command, volume, &stream->data.engine.graph);
    ReleaseSemaphore(_rwaStreamSemaphore, 1, NULL);
}

// FUNCTION: 0x001F9050
RwaStream *RwaStreamCreate(RwaObject *parent, RwaStreamParams *params, RwUInt32 flags, RwaObjectAllocFn alloc, void *data)
{
    return (RwaStream *)RwaObjectCreate(&streamClass, parent, flags, params, alloc, data);
}

// FUNCTION: 0x001F9080
RwBool _rwaStreamClassClose(void)
{
    CloseHandle(_rwaStreamSemaphore);
    CloseHandle(_rwaStreamThreadSemaphore);
    return RwaClassDestroy(&streamClass);
}

// FUNCTION: 0x001F90B0
static RwaObject *StreamConstruct(RwaObject *object, RwaObject *parent, void *params, RwaObjectAllocFn alloc, void *data)
{
    RwaStream             *stream = (RwaStream *)object;
    const RwaStreamParams *streamParams = (const RwaStreamParams *)params;

    stream->data.pad270 = 0;
    return _rwaStreamEngineInitialize(&stream->data.engine, parent, rwaSTREAMRATEUNIT, streamParams->allocFn, streamParams->freeFn,
                                      streamParams->memoryData)
               ? object
               : NULL;
}

// FUNCTION: 0x001F90F0
static void StreamDestruct(RwaObject *object, void *callBack, void *data)
{
    RwaStreamData *streamData = &((RwaStream *)object)->data;

    WaitForSingleObject(_rwaStreamSemaphore, INFINITE);
    _rwaStreamEngineClose(&streamData->engine, &streamData->engine.graph);
    ReleaseSemaphore(_rwaStreamSemaphore, 1, NULL);
}

// FUNCTION: 0x001F9130
static RwaObject *StreamEndFrame(RwaObject *object)
{
    _rwaStreamEngineUpdate(&((RwaStream *)object)->data.engine);
    return object;
}

// FUNCTION: 0x001F9150
static void *StreamDefaultParams(void *unused, void *params)
{
    RwaStreamParams *streamParams = (RwaStreamParams *)params;

    streamParams->allocFn = NULL;
    streamParams->freeFn = NULL;
    streamParams->memoryData = NULL;
    return unused;
}

/* the copy still points to the caller's name or UUID, not to segmentName and segmentUUID: an error of the original */
// FUNCTION: 0x001F9170
void RwaStreamSetPosition(RwaStream *stream, const RwaStreamSeek *seek)
{
    stream->data.seek = *seek;
    stream->data.position = *seek->position;
    stream->data.seek.position = &stream->data.position;
    if (seek->position->segmentKind == rwaPOSITIONSEGMENTNAME) {
        strncpy(stream->data.segmentName, seek->position->segment.name, sizeof(stream->data.segmentName));
    } else if (seek->position->segmentKind == rwaPOSITIONSEGMENTUUID) {
        stream->data.segmentUUID = *seek->position->segment.uuid;
    }
    WaitForSingleObject(_rwaStreamSemaphore, INFINITE);
    _rwaStreamCommandSeek(&stream->data.engine.command, &stream->data.seek);
    ReleaseSemaphore(_rwaStreamSemaphore, 1, NULL);
}

// FUNCTION: 0x001F9220
void RwaStreamGetPosition(RwaStream *stream, RwaBufferPosition *position)
{
    RwaBufferPosition *current;
    RwaBufferPosition *to = position;
    RwaFileStream     *file;

    WaitForSingleObject(_rwaStreamSemaphore, INFINITE);
    current = _rwaStreamEngineGetPosition(&stream->data.engine, &stream->data.engine.graph);
    if (!current) {
        to->offset.samples = 0;
        to->segment.index = 0;
        ReleaseSemaphore(_rwaStreamSemaphore, 1, NULL);
        return;
    }
    ReleaseSemaphore(_rwaStreamSemaphore, 1, NULL);
    file = &((StreamSourceNode *)stream->data.engine.source)->file;
    switch (to->offsetKind) {
    case rwaPOSITIONOFFSETSECONDS:
        to->offset.seconds = (RwReal)current->offset.samples / (RwReal)stream->data.engine.header->substreams->format->sampleRate;
        break;
    case rwaPOSITIONOFFSETSAMPLES:
        to->offset.samples = current->offset.samples;
        break;
    }
    switch (to->segmentKind) {
    case rwaPOSITIONSEGMENTNAME:
        to->segment.name = file->header->segments[current->segment.index].id.name;
        break;
    case rwaPOSITIONSEGMENTUUID:
        to->segment.uuid = file->header->segments[current->segment.index].id.uuid;
        break;
    case rwaPOSITIONSEGMENTINDEX:
        to->segment.index = current->segment.index;
        break;
    }
}

// FUNCTION: 0x001F9310
void RwaStreamSetLooped(RwaStream *stream, RwBool looped)
{
    StreamSetLooped(stream, looped);
}

// FUNCTION: 0x001F9350
void RwaStreamOpen(RwaStream *stream, RwaStreamFile *file)
{
    WaitForSingleObject(_rwaStreamSemaphore, INFINITE);
    if (file) {
        if (file->format) {
            stream->data.format = *file->format;
        }
        stream->data.file = *file;
        file = &stream->data.file;
        file->format = &stream->data.format;
    }
    _rwaStreamCommandOpen(&stream->data.engine.command, file);
    ReleaseSemaphore(_rwaStreamSemaphore, 1, NULL);
}

// FUNCTION: 0x001F93C0
void RwaStreamSetPlayState(RwaStream *stream, RwUInt32 playState)
{
    StreamSetPlayState(stream, playState);
}

// FUNCTION: 0x001F9400
RwUInt32 RwaStreamGetState(const RwaStream *stream)
{
    return stream->data.engine.status.state;
}

// FUNCTION: 0x001F9410
void RwaStreamSetSubstreamVolume(RwaStream *stream, const RwaStreamSubstreamVolume *volume)
{
    StreamSetSubstreamVolume(stream, volume);
}

// FUNCTION: 0x001F9460
void RwaStreamSetVolume(RwaStream *stream, RwReal volume)
{
    StreamSetVolume(stream, volume);
}

// FUNCTION: 0x001F94A0
void RwaStreamGetSegmentInfo(RwaStream *stream, RwaStreamSegmentInfo *info)
{
    StreamSourceNode *source;
    RwaStreamHeader  *header;
    RwaStreamSegment *segment;
    RwUInt32          index = 0;

    WaitForSingleObject(_rwaStreamSemaphore, INFINITE);
    source = (StreamSourceNode *)stream->data.engine.source;
    switch (info->position.segmentKind) {
    case rwaPOSITIONSEGMENTNAME:
        index = _rwaFileStreamFindSegmentByName(&source->file, info->position.segment.name);
        break;
    case rwaPOSITIONSEGMENTUUID:
        index = _rwaFileStreamFindSegmentByUUID(&source->file, info->position.segment.uuid);
        break;
    case rwaPOSITIONSEGMENTINDEX:
        index = info->position.segment.index;
        break;
    }
    header = SOURCEGETHEADER(source);
    segment = &header->segments[index];
    if (segment && header->numSubstreams) {
        RwUInt32 numChannels;

        info->position.offset.samples = segment->substreamSizes[0];
        info->numSubstreams = header->numSubstreams;
        info->position.segment.index = index;
        info->position.segmentKind = rwaPOSITIONSEGMENTINDEX;
        numChannels = SUBSTREAMGETNUMCHANNELS(header->substreams);
        info->position.offset.samples =
            header->substreams->samplesPerBlock * info->position.offset.samples / header->substreams->bytesPerBlock / numChannels;
        switch (info->position.offsetKind) {
        case rwaPOSITIONOFFSETSECONDS:
            info->position.offset.seconds = (RwReal)info->position.offset.samples / (RwReal)header->substreams->format->sampleRate;
            break;
        }
        ReleaseSemaphore(_rwaStreamSemaphore, 1, NULL);
    } else {
        info->position.segmentKind = 0;
        info->position.offsetKind = 0;
        info->numSubstreams = 0;
        ReleaseSemaphore(_rwaStreamSemaphore, 1, NULL);
    }
}

// FUNCTION: 0x001F95D0
void RwaStreamGetSubstreamInfo(RwaStream *stream, RwaStreamSubstreamInfo *info)
{
    StreamSourceNode *source;
    RwaStreamHeader  *header;
    RwaSubstream     *substream;

    WaitForSingleObject(_rwaStreamSemaphore, INFINITE);
    source = (StreamSourceNode *)stream->data.engine.source;
    header = SOURCEGETHEADER(source);
    substream = info->substream < header->numSubstreams ? &header->substreams[info->substream] : NULL;
    if (substream) {
        info->numChannels = SUBSTREAMGETNUMCHANNELS(substream);
    } else {
        info->numChannels = 0;
    }
    ReleaseSemaphore(_rwaStreamSemaphore, 1, NULL);
}

// FUNCTION: 0x001F9670
void RwaStreamGetVoice(RwaStream *stream, RwaStreamGetVoiceParams *params)
{
    _rwaStreamEngineGetVoice(&stream->data.engine, &stream->data.engine.graph, params);
}

// FUNCTION: 0x001F9690
static void *StreamAttrSetPosition(RwaObject *object, RwInt32 index, void *value)
{
    RwaStreamSetPosition((RwaStream *)object, (const RwaStreamSeek *)value);
    return object;
}

// FUNCTION: 0x001F96B0
static void *StreamAttrGetPosition(RwaObject *object, RwInt32 index, void *value)
{
    RwaStreamGetPosition((RwaStream *)object, (RwaBufferPosition *)value);
    return object;
}

// FUNCTION: 0x001F96D0
static void *StreamAttrSetLooped(RwaObject *object, RwInt32 index, void *value)
{
    StreamSetLooped((RwaStream *)object,*(const RwBool *)value);
    return object;
}

// FUNCTION: 0x001F9710
static void *StreamAttrOpen(RwaObject *object, RwInt32 index, void *value)
{
    RwaStreamOpen((RwaStream *)object, (RwaStreamFile *)value);
    return object;
}

// FUNCTION: 0x001F9730
static void *StreamAttrSetPlayState(RwaObject *object, RwInt32 index, void *value)
{
    StreamSetPlayState((RwaStream *)object,*(const RwUInt32 *)value);
    return object;
}

// FUNCTION: 0x001F9770
static void *StreamAttrGetState(RwaObject *object, RwInt32 index, void *value)
{
    *(RwUInt32 *)value = ((RwaStream *)object)->data.engine.status.state;
    return object;
}

// FUNCTION: 0x001F9790
static void *StreamAttrGetSourceState(RwaObject *object, RwInt32 index, void *value)
{
    *(RwUInt32 *)value = ((RwaStream *)object)->data.engine.status.sourceState;
    return object;
}

// FUNCTION: 0x001F97B0
static void *StreamAttrGetVoiceState(RwaObject *object, RwInt32 index, void *value)
{
    *(RwUInt32 *)value = ((RwaStream *)object)->data.engine.status.voiceState;
    return object;
}

// FUNCTION: 0x001F97D0
static void *StreamAttrSetSubstreamVolume(RwaObject *object, RwInt32 index, void *value)
{
    StreamSetSubstreamVolume((RwaStream *)object,(const RwaStreamSubstreamVolume *)value);
    return object;
}

// FUNCTION: 0x001F9820
static void *StreamAttrGetSubstreamVolume(RwaObject *object, RwInt32 index, void *value)
{
    RwaStreamSubstreamVolume *volume = (RwaStreamSubstreamVolume *)value;

    volume->volume = ((RwaStream *)object)->data.engine.command.substreamVolumes[volume->substream];
    return object;
}

// FUNCTION: 0x001F9840
static void *StreamAttrSetVolume(RwaObject *object, RwInt32 index, void *value)
{
    StreamSetVolume((RwaStream *)object,*(const RwReal *)value);
    return object;
}

// FUNCTION: 0x001F9890
static void *StreamAttrGetVolume(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = ((RwaStream *)object)->data.engine.volume;
    return object;
}

// FUNCTION: 0x001F98B0
static void *StreamAttrGetNumSegments(RwaObject *object, RwInt32 index, void *value)
{
    StreamSourceNode *source;
    RwUInt32          numSegments;

    WaitForSingleObject(_rwaStreamSemaphore, INFINITE);
    source = (StreamSourceNode *)((RwaStream *)object)->data.engine.source;
    numSegments = SOURCEGETHEADER(source)->numSegments;
    ReleaseSemaphore(_rwaStreamSemaphore, 1, NULL);
    *(RwUInt32 *)value = numSegments;
    return object;
}

// FUNCTION: 0x001F9900
static void *StreamAttrGetSegmentInfo(RwaObject *object, RwInt32 index, void *value)
{
    RwaStreamGetSegmentInfo((RwaStream *)object, (RwaStreamSegmentInfo *)value);
    return object;
}

// FUNCTION: 0x001F9920
static void *StreamAttrGetSubstreamInfo(RwaObject *object, RwInt32 index, void *value)
{
    RwaStreamGetSubstreamInfo((RwaStream *)object, (RwaStreamSubstreamInfo *)value);
    return object;
}

// FUNCTION: 0x001F9940
static void *StreamAttrGetVoice(RwaObject *object, RwInt32 index, void *value)
{
    RwaStream *stream = (RwaStream *)object;

    _rwaStreamEngineGetVoice(&stream->data.engine, &stream->data.engine.graph, (RwaStreamGetVoiceParams *)value);
    return object;
}

// FUNCTION: 0x001F9970
static void StreamClassSetUp(RwaClass *cls)
{
    RwaClassSetID(cls, &rwaUUIDStreamClass, NULL);
    cls->size = sizeof(RwaStream) - sizeof(RwaObject);
    RwaClassSetAlignment(cls);
    cls->construct = StreamConstruct;
    cls->destruct = StreamDestruct;
    cls->endFrame = StreamEndFrame;
    cls->defaultParams = StreamDefaultParams;
    cls->paramsSize = sizeof(RwaStreamParams);
    rwLinkListInitialize(&_rwaStreamList);
    if (_rwaSemaphoreCreate(&_rwaStreamSemaphore, 1, 1)) {
        if (_rwaSemaphoreCreate(&_rwaStreamThreadSemaphore, 0, 1)) {
            _rwaStreamThreadCount = 0;
        } else {
            CloseHandle(_rwaStreamSemaphore);
        }
    }
}

// FUNCTION: 0x001F9C00
RwaClass *_rwaStreamClassRegister(void)
{
    RwaClass *cls = RwaClassCreate(RwaClassFindByUUID(NULL, &rwaUUIDXboxDeviceClass, NULL), 0, &streamClass, NULL, NULL,
                                   rwMEMHINTDUR_EVENT | rwaID_STREAM);

    if (!cls) {
        return NULL;
    }
    StreamClassSetUp(cls);
    return cls;
}

// FUNCTION: 0x001F9C40
RwaClass *_rwaStreamClassOpen(void)
{
    RwaClass *cls = RwaClassCreate(RwaClassFindByUUID(NULL, &rwaUUIDXboxDeviceClass, NULL),
                                   rwaCLASSFLAGHASATTRIBUTES | rwaCLASSFLAGHASPINS, &streamClass, &streamAttributes, &streamPins,
                                   rwMEMHINTDUR_EVENT | rwaID_STREAM);

    if (!cls) {
        return NULL;
    }
    StreamClassSetUp(cls);
    if (!RwaClassSetAttributes(cls, streamSetTable, 6, streamGetTable, 10)) {
        RwaClassDestroy(cls);
        return NULL;
    }
    RwaClassSetInterface(cls, RwaInterfaceFind(&rwaUUIDStreamInterface));
    return cls;
}
