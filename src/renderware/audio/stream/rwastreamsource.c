/*
 * RenderWare Audio, streams: the stream source, the node that reads the file.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwastream.h"
#include "renderware/audio/rwauuid.h"

const RwUUID rwaUUIDStreamSourceClass = {0xAEE9415B, 0x116E, 0x4574, {0xBC, 0xCD, 0x23, 0xE7, 0x31, 0xE0, 0x5C, 0xC6}};

typedef struct RwaStreamSource {
    RwaNodeData        node;            /* +0x000 */
    RwaImplementation *implementation;  /* +0x030, of the stream source's interface */
    RwaFileStream      file;            /* +0x034 */
    RwaBufferRing      buffers;         /* +0x1E8, those of file */
    RwaBufferRelease   release;         /* +0x1F0, of all of them */
} RwaStreamSource;                      /* 0x1F8 */

typedef struct RwaStreamSourceNode {
    RwaObject       object;             /* +0x000 */
    RwaStreamSource source;             /* +0x028 */
} RwaStreamSourceNode;                  /* 0x220 */

typedef struct RwaStreamSourceParams {
    RwaNodeParams node;                 /* +0x00 */
    RwUInt32      pad00;                /* +0x1C, this and what follows are the members of RwaFileStreamParams with the same number */
    RwUInt32      pad04;                /* +0x20 */
    RwUInt32      pad08;                /* +0x24 */
    RwUInt32      pad0C;                /* +0x28 */
    RwUInt32      pad10;                /* +0x2C */
    RwUInt32      pad14;                /* +0x30 */
    RwUInt32      pad18;                /* +0x34 */
    RwUInt32      pad1C;                /* +0x38 */
    RwUInt32      pad20;                /* +0x3C */
    RwUInt32      pad24;                /* +0x40 */
    RwUInt32      pad28;                /* +0x44 */
    RwUInt32      pad2C;                /* +0x48 */
    RwUInt32      pad30;                /* +0x4C */
    RwUInt32      pad34;                /* +0x50 */
    RwUInt32      pad38;                /* +0x54 */
    RwUInt32      pad3C;                /* +0x58 */
    RwUInt32      pad40;                /* +0x5C */
} RwaStreamSourceParams;                /* 0x60 */

static void *StreamSourceAttrSetPosition(RwaObject *object, RwInt32 index, void *value);
static void *StreamSourceAttrGetPosition(RwaObject *object, RwInt32 index, void *value);
static void *StreamSourceAttrSetLooped(RwaObject *object, RwInt32 index, void *value);
static void *StreamSourceAttrGetLooped(RwaObject *object, RwInt32 index, void *value);
static void *StreamSourceAttrGetHeader(RwaObject *object, RwInt32 index, void *value);
static void *StreamSourceAttrSetOutput(RwaObject *object, RwInt32 index, void *value);
static void *StreamSourceAttrReset(RwaObject *object, RwInt32 index, void *value);

// GLOBAL: 0x003C31D8
static RwaAttribute streamSourceSetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDStreamSourceSetPosition, rwaUUIDTypePointer, StreamSourceAttrSetPosition),
    RWAATTRIBUTEROW(rwaUUIDStreamSourceSetLooped, rwaUUIDTypeBool, StreamSourceAttrSetLooped),
    RWAATTRIBUTEROW(rwaUUIDNodeSetState, rwaUUIDTypeUInt32, _rwaNodeSetState),
    RWAATTRIBUTEROW(rwaUUIDNodeSetOutput, rwaUUIDTypePointer, StreamSourceAttrSetOutput),
    RWAATTRIBUTEROW(rwaUUIDNodeReset, rwaUUIDTypeBool, StreamSourceAttrReset),
};

// GLOBAL: 0x003C3250
static RwaAttribute streamSourceGetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDStreamSourceGetPosition, rwaUUIDTypePointer, StreamSourceAttrGetPosition),
    RWAATTRIBUTEROW(rwaUUIDStreamSourceGetLooped, rwaUUIDTypeBool, StreamSourceAttrGetLooped),
    RWAATTRIBUTEROW(rwaUUIDStreamSourceGetHeader, rwaUUIDTypePointer, StreamSourceAttrGetHeader),
    RWAATTRIBUTEROW(rwaUUIDNodeGetState, rwaUUIDTypeUInt32, _rwaNodeGetState),
    RWAATTRIBUTEROW(rwaUUIDNodeGetOutput, rwaUUIDTypePointer, _rwaNodeGetOutput),
};

// GLOBAL: 0x003C32C8
static RwChar *streamSourceFileTypes[] = {"rws"};
// GLOBAL: 0x003C32CC
static RwaNodePins streamSourcePins = {3, {(struct RwaWaveFormatRange **)streamSourceFileTypes}, 1, 0, 0};

// GLOBAL: 0x0041C918
static RwaClass streamSourceClass = {0};
// GLOBAL: 0x0041C974
static RwaAttributeSet streamSourceAttributes = {0};
// GLOBAL: 0x0041C98C
static RwLinkList streamSourcePinList = {0};

// FUNCTION: 0x00208F00
RwBool _rwaStreamSourceClassClose(void)
{
    if (!_rwaStreamSourceInterfaceClose()) {
        return FALSE;
    }
    return RwaClassDestroy(&streamSourceClass);
}

/* Once a frame: asks the file for more buffers and lets it read on. Starved when nothing has been asked for in the first ring, or nothing
   new is in the second (rwaFILESTREAMENTRYUSED: given on already). It stops by itself at the end of the segment if the stream is not looped. */
// FUNCTION: 0x00208F20
static RwaObject *StreamSourceBeginFrame(RwaObject *object)
{
    RwaStreamSource *source = (RwaStreamSource *)(object + 1);
    RwaFileStream   *file = &source->file;
    RwUInt32         status;

    switch (source->node.request) {
    case rwaNODEREQUESTSTOP:
        if (source->node.state != rwaNODESTATESTOPPED) {
            _rwaNodeReset(object);
        }
        break;
    case rwaNODEREQUESTPLAY:
        if (source->node.state != rwaNODESTATEPLAYING && source->node.state != rwaNODESTATESTARVED) {
            _rwaNodeReset(object);
        }
        if (file->flags & rwaFILESTREAMFLAGCOPYING) {
            source->node.state = (file->entries2[file->current2].flags & rwaFILESTREAMENTRYFREE) ||
                                         (file->entries2[file->current2].flags & rwaFILESTREAMENTRYUSED)
                                     ? rwaNODESTATESTARVED
                                     : rwaNODESTATEPLAYING;
        } else {
            source->node.state = file->oldestUsed == file->nextAsked && file->entries[file->nextAsked].flags == rwaFILESTREAMENTRYFREE
                                     ? rwaNODESTATESTARVED
                                     : rwaNODESTATEPLAYING;
        }
        /* no break */
    case rwaNODEREQUESTPAUSE:
        status = RwaFileStreamGetStatus(file);
        if (status == rwaFILESTREAMSTATUSWAITING || status == rwaFILESTREAMSTATUSEND) {
            if (source->node.state == rwaNODESTATEFILLING) {
                _rwaNodeReset(object);
            }
            if (status == rwaFILESTREAMSTATUSEND && source->node.request == rwaNODEREQUESTPLAY) {
                source->node.request = rwaNODEREQUESTSTOP;
                _rwaNodeReset(object);
            }
        }
        RwaFileStreamUpdate(file);
        break;
    }
    return object;
}

// FUNCTION: 0x00209030
static void *StreamSourceDefaultParams(void *unused, void *params)
{
    RwaStreamSourceParams *sourceParams = (RwaStreamSourceParams *)params;
    RwaFileStreamParams    fileParams;

    _rwaNodeDefaultParams(unused, &sourceParams->node);
    sourceParams->node.numInputs = 0;
    RwaFileStreamDefaultParams(&fileParams);
    sourceParams->pad00 = fileParams.pad00;
    sourceParams->pad18 = fileParams.pad18;
    sourceParams->pad1C = fileParams.pad1C;
    sourceParams->pad08 = fileParams.pad08;
    sourceParams->pad10 = fileParams.pad10;
    sourceParams->pad14 = fileParams.pad14;
    sourceParams->pad0C = fileParams.pad0C;
    sourceParams->pad04 = fileParams.pad04;
    sourceParams->pad3C = fileParams.pad3C;
    sourceParams->pad38 = fileParams.pad38;
    sourceParams->pad20 = fileParams.pad20;
    sourceParams->pad24 = fileParams.pad24;
    sourceParams->pad2C = fileParams.pad2C;
    sourceParams->pad28 = fileParams.pad28;
    return unused;
}

/* the function of an RwaBufferRelease */
// FUNCTION: 0x002090D0
static void StreamSourceReleaseBuffer(RwaBufferDesc *buffer, void *data)
{
    RwaStreamSourceNode *node = (RwaStreamSourceNode *)data;
    void                *memory;

    if (buffer->flags & rwaBUFFERFLAGLAST) {
        RwUInt32 request;

        buffer->flags &= ~rwaBUFFERFLAGLAST;
        request = rwaNODEREQUESTSTOP;
        _rwaNodeSetState(&node->object, 0, &request);
    }
    memory = buffer->data;
    RwaFileStreamFreeBuffer(&node->source.file, memory);
    _rwaBufferRingRemove(&node->source.buffers, buffer);
}

/* the RwaNodeOutputFn */
// FUNCTION: 0x00209120
static void *StreamSourceGetBuffer(RwaObject *object, void *data)
{
    RwaStreamSource    *source = (RwaStreamSource *)(object + 1);
    RwaFileStream      *file = &source->file;
    RwaFileStreamEntry *entry;
    RwaBufferDesc      *buffer;
    void               *memory;

    if (source->buffers.count != source->buffers.size) {
        memory = RwaFileStreamGetBuffer(file, &entry);
        if (memory) {
            buffer = _rwaBufferRingAdd(&source->buffers);
            buffer->data = memory;
            buffer->position->offsetKind = rwaPOSITIONOFFSETSAMPLES;
            buffer->position->segment.index =
                ((RwUInt32)entry->segment - (RwUInt32)file->header->segments) / sizeof(RwaStreamSegment);
            buffer->position->offset.samples = RwaFileStreamGetOffset(file, entry, 0);
            if (!file->segmentBuffersLeft && !(file->flags & rwaFILESTREAMFLAGLOOPED)) {
                /* The last one, and it need not be full. Its size is worked out from the length in the format, not from that of the
                   segment. The wave source and the fan-out do not look at it: they take whole buffers. */
                RwaSubstream *substream = file->header->substreams;
                RwUInt32      numSamples = RwaWaveGetSamplesFromBytes(substream->format, substream->format->dataSize);
                RwUInt32      bufferSamples = RwaWaveGetSamplesFromBytes(substream->format, substream->bufferSize);

                buffer->size = numSamples - entry->buffer * bufferSamples;
                buffer->size = buffer->size * (substream->format->numChannels * substream->bytesPerBlock) / substream->samplesPerBlock;
                if (buffer->size > substream->bufferSize) {
                    buffer->size = substream->bufferSize;
                }
                buffer->flags |= rwaBUFFERFLAGLAST;
            }
            return buffer;
        }
    }
    return NULL;
}

// FUNCTION: 0x00209220
void _rwaStreamSourceSetPosition(RwaObject *object, const RwaStreamSourceSeek *seek)
{
    RwaStreamSource   *source = (RwaStreamSource *)(object + 1);
    RwaFileStream     *file = &source->file;
    RwaBufferPosition *position;
    RwaSubstream      *substream;
    RwUInt32           samples;
    RwUInt32           offset;

    if (seek->flush) {
        RwaFileStreamFlush(file);
    }
    substream = file->header->substreams;
    position = seek->position;
    if (position->offsetKind == rwaPOSITIONOFFSETSECONDS) {
        samples = (RwUInt32)((RwReal)substream->format->sampleRate * position->offset.seconds);
        samples = (samples + substream->samplesPerBlock - 1) & ~(substream->samplesPerBlock - 1);
    } else {
        samples = position->offset.samples;
    }
    offset = samples / substream->samplesPerBlock * substream->format->numChannels * substream->bytesPerBlock;
    switch (position->segmentKind) {
    case rwaPOSITIONSEGMENTNAME:
        RwaFileStreamSetSegmentByName(file, position->segment.name);
        break;
    case rwaPOSITIONSEGMENTUUID:
        RwaFileStreamSetSegmentByUUID(file, position->segment.uuid);
        break;
    case rwaPOSITIONSEGMENTINDEX:
        file->nextSegment = &file->header->segments[position->segment.index];
        break;
    }
    RwaFileStreamSeek(file, 0, offset);
}

/* the place of the buffer that the file fills next, which is not what is heard now */
// FUNCTION: 0x00209300
void _rwaStreamSourceGetPosition(RwaObject *object, RwaBufferPosition *position)
{
    RwaStreamSource    *source = (RwaStreamSource *)(object + 1);
    RwaFileStream      *file = &source->file;
    RwaFileStreamEntry *entry = &file->entries[file->current];

    switch (position->segmentKind) {
    case rwaPOSITIONSEGMENTNAME:
        position->segment.name = entry->segment->id.name;
        break;
    case rwaPOSITIONSEGMENTUUID:
        position->segment.uuid = entry->segment->id.uuid;
        break;
    default:
        position->segmentKind = rwaPOSITIONSEGMENTINDEX;
        position->segment.index = ((RwUInt32)entry->segment - (RwUInt32)file->header->segments) / sizeof(RwaStreamSegment);
        break;
    }
    position->offsetKind = rwaPOSITIONOFFSETSAMPLES;
    position->offset.samples = RwaFileStreamGetOffset(file, entry, 0);
}

// FUNCTION: 0x00209370
static void *StreamSourceAttrSetPosition(RwaObject *object, RwInt32 index, void *value)
{
    _rwaStreamSourceSetPosition(object, (const RwaStreamSourceSeek *)value);
    return object;
}

// FUNCTION: 0x00209390
static void *StreamSourceAttrGetPosition(RwaObject *object, RwInt32 index, void *value)
{
    _rwaStreamSourceGetPosition(object, (RwaBufferPosition *)value);
    return object;
}

// FUNCTION: 0x002093B0
static void *StreamSourceAttrSetLooped(RwaObject *object, RwInt32 index, void *value)
{
    RwaStreamSourceNode *node = (RwaStreamSourceNode *)object;

    if (*(RwBool *)value) {
        node->source.file.flags |= rwaFILESTREAMFLAGLOOPED;
    } else {
        node->source.file.flags &= ~rwaFILESTREAMFLAGLOOPED;
    }
    return object;
}

// FUNCTION: 0x002093F0
static void *StreamSourceAttrGetLooped(RwaObject *object, RwInt32 index, void *value)
{
    RwaStreamSource *source = (RwaStreamSource *)(object + 1);

    *(RwBool *)value = source->file.flags & rwaFILESTREAMFLAGLOOPED;
    return object;
}

// FUNCTION: 0x00209410
static void *StreamSourceAttrGetHeader(RwaObject *object, RwInt32 index, void *value)
{
    RwaStreamSource *source = (RwaStreamSource *)(object + 1);

    *(RwaStreamHeader **)value = source->file.header;
    return object;
}

// FUNCTION: 0x00209430
static void *StreamSourceAttrSetOutput(RwaObject *object, RwInt32 index, void *value)
{
    RwaNodeConnection *connection = (RwaNodeConnection *)value;

    _rwaNodeSetOutput(object, 0, connection);
    connection->output->function = StreamSourceGetBuffer;
    connection->output->data = object;
    return object;
}

// FUNCTION: 0x00209460
static void *StreamSourceAttrReset(RwaObject *object, RwInt32 index, void *value)
{
    if (*(RwBool *)value) {
        RwaFileStreamFlush(&((RwaStreamSource *)(object + 1))->file);
    }
    return object;
}

// FUNCTION: 0x00209490
static void StreamSourceDestruct(RwaObject *object, void *callBack, void *data)
{
    RwaStreamSource *source = (RwaStreamSource *)(object + 1);
    RwaFileStream   *file = &source->file;

    RwaFileStreamFlush(file);
    RwaImplementationRelease(source->implementation);
    RwaFileStreamClose(file);
    _rwaNodeDeinitialize(object, callBack, data);
}

/* the openCallBack of the file */
// FUNCTION: 0x002094D0
static void StreamSourceOpened(RwaFileStream *stream, RwUInt32 failed, void *data)
{
    RwaObject       *object = (RwaObject *)data;
    RwaStreamSource *source = (RwaStreamSource *)(object + 1);

    if (failed) {
        source->node.state = rwaNODESTATEDEAD;
    } else {
        RwUInt32           numBuffers = source->file.numBuffers;
        RwaBufferDesc     *buffer = source->file.buffers;
        RwaBufferPosition *position = source->file.positions;
        RwaBufferRelease  *release = &source->release;
        RwUInt32           i;

        release->function = StreamSourceReleaseBuffer;
        release->data = object;
        for (i = 0; i < numBuffers; i++) {
            buffer[i].flags = 0;
            buffer[i].data = object;
            buffer[i].release = release;
            buffer[i].size = stream->header->substreams->bufferSize;
            buffer[i].position = &position[i];
            position[i].segmentKind = rwaPOSITIONSEGMENTINDEX;
            position[i].offsetKind = rwaPOSITIONOFFSETSAMPLES;
        }
        _rwaBufferRingInitialize(&source->buffers, buffer, (RwUInt8)numBuffers);
    }
    _rwaNodeUpdate(object);
}

// FUNCTION: 0x00209590
static RwaObject *StreamSourceConstruct(RwaObject *object, RwaObject *parent, void *params, RwaObjectAllocFn alloc, void *data)
{
    RwaStreamSource       *source = (RwaStreamSource *)(object + 1);
    RwaStreamSourceParams *sourceParams = (RwaStreamSourceParams *)params;
    RwaFileStreamParams    fileParams;

    fileParams.openCallBackData = object;
    fileParams.openCallBack = StreamSourceOpened;
    fileParams.pad00 = sourceParams->pad00;
    fileParams.pad18 = sourceParams->pad18;
    fileParams.pad1C = sourceParams->pad1C;
    fileParams.pad08 = sourceParams->pad08;
    fileParams.pad10 = sourceParams->pad10;
    fileParams.pad14 = sourceParams->pad14;
    fileParams.pad0C = sourceParams->pad0C;
    fileParams.pad04 = sourceParams->pad04;
    fileParams.pad3C = sourceParams->pad3C;
    fileParams.pad38 = sourceParams->pad38;
    fileParams.pad34 = sourceParams->pad34;
    fileParams.pad20 = sourceParams->pad20;
    fileParams.pad24 = sourceParams->pad24;
    fileParams.pad2C = sourceParams->pad2C;
    fileParams.pad28 = sourceParams->pad28;
    fileParams.pad30 = sourceParams->pad30;
    fileParams.pad40 = sourceParams->pad40;
    _rwaBufferRingInitialize(&source->buffers, NULL, 0);
    if (rwLLLinkAttached(&object->sibling)) {
        rwLinkListRemoveLLLink(&object->sibling);
        rwLLLinkInitialize(&object->sibling);
    }
    if (!_rwaNodeConstruct(object, parent, params, alloc, data)) {
        return NULL;
    }
    if (!RwaFileStreamOpen(&source->file, &fileParams)) {
        return NULL;
    }
    source->implementation = RwaImplementationCreate(RwaInterfaceFind(&rwaUUIDStreamSourceInterface), object->cls,
                                                     sourceParams->node.mallocFn, sourceParams->node.hint);
    return object;
}

// FUNCTION: 0x002096C0
static void StreamSourceClassSetUp(RwaClass *cls)
{
    RwaClassSetID(cls, &rwaUUIDStreamSourceClass, NULL);
    cls->size = sizeof(RwaStreamSource);
    RwaClassSetAlignment(cls);
    cls->construct = StreamSourceConstruct;
    cls->destruct = StreamSourceDestruct;
    cls->beginFrame = StreamSourceBeginFrame;
    cls->defaultParams = StreamSourceDefaultParams;
    cls->paramsSize = sizeof(RwaStreamSourceParams);
    cls->pinTable = &streamSourcePins;
    cls->objectsPerBlock = 2;
}

// FUNCTION: 0x00209910
RwaClass *_rwaStreamSourceClassOpen(void)
{
    RwaClass     *cls;
    RwaInterface *streamInterface;

    cls = RwaClassCreate(_rwaRootClass, rwaCLASSFLAGHASATTRIBUTES | rwaCLASSFLAGHASPINS, &streamSourceClass, &streamSourceAttributes,
                         &streamSourcePinList, rwMEMHINTDUR_EVENT | rwaID_STREAM);
    if (!cls) {
        return NULL;
    }
    StreamSourceClassSetUp(cls);
    if (!RwaClassSetAttributes(cls, streamSourceSetTable, 5, streamSourceGetTable, 5)) {
        RwaClassDestroy(cls);
        return NULL;
    }
    streamInterface = _rwaStreamSourceInterfaceOpen();
    if (!streamInterface) {
        RwaClassDestroy(cls);
        return NULL;
    }
    RwaClassSetInterface(cls, streamInterface);
    return cls;
}
