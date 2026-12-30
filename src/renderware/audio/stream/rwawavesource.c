/*
 * RenderWare Audio, streams: the wave source, the node that plays the buffers it gets. The voices and buffers are in
 * stream/rwawavequeue.c.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwawavesource.h"
#include "renderware/audio/rwauuid.h"

/* does nothing: what is left of a function whose body this build does not have. The linker folded it with the game's NullFunction. */
// EXTERN: 0x00020CD0
void _rwaWaveQueueNothing(RwaWaveSource *source);

const RwUUID rwaUUIDWaveSourceClass = {0x6710D50D, 0x0948, 0x4FA6, {0xA1, 0xAE, 0x80, 0x89, 0x60, 0xCB, 0x32, 0x84}};

static void *WaveSourceAttrSetFrequency(RwaObject *object, RwInt32 index, void *value);
static void *WaveSourceAttrGetFrequency(RwaObject *object, RwInt32 index, void *value);
static void *WaveSourceAttrSetVolume(RwaObject *object, RwInt32 index, void *value);
static void *WaveSourceAttrGetVolume(RwaObject *object, RwInt32 index, void *value);
static void *WaveSourceAttrGetVoice(RwaObject *object, RwInt32 index, void *value);
static void *WaveSourceAttrGetPosition(RwaObject *object, RwInt32 index, void *value);
static void *WaveSourceAttrSetOutput(RwaObject *object, RwInt32 index, void *value);
static void *WaveSourceAttrReset(RwaObject *object, RwInt32 index, void *value);

// GLOBAL: 0x003C2F88
static RwaAttribute waveSourceSetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDWaveSourceSetFrequency, rwaUUIDTypeUInt32, WaveSourceAttrSetFrequency),
    RWAATTRIBUTEROW(rwaUUIDWaveSourceSetVolume, rwaUUIDTypeReal, WaveSourceAttrSetVolume),
    RWAATTRIBUTEROW(rwaUUIDNodeSetState, rwaUUIDTypeUInt32, _rwaNodeSetState),
    RWAATTRIBUTEROW(rwaUUIDNodeSetOutput, rwaUUIDTypePointer, WaveSourceAttrSetOutput),
    RWAATTRIBUTEROW(rwaUUIDNodeReset, rwaUUIDTypeBool, WaveSourceAttrReset),
};

// GLOBAL: 0x003C3000
static RwaAttribute waveSourceGetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDWaveSourceGetFrequency, rwaUUIDTypeUInt32, WaveSourceAttrGetFrequency),
    RWAATTRIBUTEROW(rwaUUIDWaveSourceGetVolume, rwaUUIDTypeReal, WaveSourceAttrGetVolume),
    RWAATTRIBUTEROW(rwaUUIDWaveSourceGetVoice, rwaUUIDTypePointer, WaveSourceAttrGetVoice),
    RWAATTRIBUTEROW(rwaUUIDWaveSourceGetPosition, rwaUUIDTypePointer, WaveSourceAttrGetPosition),
    RWAATTRIBUTEROW(rwaUUIDNodeGetState, rwaUUIDTypeUInt32, _rwaNodeAttrGetState),
    RWAATTRIBUTEROW(rwaUUIDNodeGetOutput, rwaUUIDTypePointer, _rwaNodeGetOutput),
};

// GLOBAL: 0x0041C7F0
static RwLinkList waveSourcePinList = {0};
// GLOBAL: 0x0041C7F8
static RwaClass waveSourceClass = {0};
// GLOBAL: 0x0041C854
static RwaAttributeSet waveSourceAttributes = {0};

// FUNCTION: 0x00207E50
RwBool _rwaWaveSourceClassClose(void)
{
    return RwaClassDestroy(&waveSourceClass);
}

// FUNCTION: 0x00207E60
static RwaObject *WaveSourceConstruct(RwaObject *object, RwaObject *parent, void *params, RwaObjectAllocFn alloc, void *data)
{
    RwaWaveSource       *source = RwaObjectGetData(object, RwaWaveSource);
    RwaWaveSourceParams *sourceParams = (RwaWaveSourceParams *)params;

    if (!_rwaNodeConstruct(object, parent, &sourceParams->node, alloc, data)) {
        return NULL;
    }
    source->implementation = RwaImplementationCreate(RwaInterfaceFind(&rwaUUIDWaveSourceInterface), object->cls,
                                                     sourceParams->node.mallocFn, sourceParams->node.hint);
    source->bufferSize = sourceParams->substream->bufferSize;
    source->input = NULL;
    source->numBuffers = sourceParams->node.numBuffers;
    _rwaWaveQueueCreate(source);
    _rwaWaveQueueReset(source);
    rwLinkListAddLLLink(sourceParams->group, &source->link);
    source->group = sourceParams->group;
    if (!_rwaWaveQueueCreateVoices((RwaNode *)object, parent, sourceParams, alloc, data)) {
        _rwaWaveQueueDestroy(source);
        _rwaWaveQueueNothing(source);
        _rwaNodeDeinitialize(object, NULL, NULL);
        return NULL;
    }
    _rwaWaveQueueInitSilence(source, sourceParams->waveFlag40);
    _rwaImplementationSetWord(object, ((RwaNode *)object)->node.implementation, rwaNODESETSTATE, rwaNODEREQUESTSTOP);
    _rwaNodeUpdate(object);
    return object;
}

/* Once a frame: takes the next buffer of the node in front, plays, pauses or stops as it was told, marks the buffers that have been played as
   free, fills one of them, and works out its state. After the stream's last buffer it asks itself to stop. */
// FUNCTION: 0x00207F70
static RwaObject *WaveSourceEndFrame(RwaObject *object)
{
    RwaNode       *node = (RwaNode *)object;
    RwaWaveSource *source = RwaObjectGetData(object, RwaWaveSource);
    RwUInt32       numFree;
    RwBool         copying;
    RwBool         full;

    if (node->node.state == rwaNODESTATEIDLE) {
        _rwaNodeUpdate(object);
    }
    _rwaWaveQueueGetInput(source);
    switch (node->node.request) {
    case rwaNODEREQUESTPAUSE:
        if (node->node.state != rwaNODESTATEPAUSED) {
            _rwaWaveQueuePause(node);
        }
        break;
    case rwaNODEREQUESTPLAY:
        if (node->node.state != rwaNODESTATEPLAYING && node->node.state != rwaNODESTATEENDING) {
            _rwaWaveQueuePlay(node);
        }
        break;
    case rwaNODEREQUESTSTOP:
        if (node->node.state != rwaNODESTATESTOPPED) {
            _rwaWaveQueueStop(node);
        }
        break;
    }
    _rwaWaveQueueUpdatePlayed(source);
    switch (node->node.state) {
    case rwaNODESTATESTOPPED:
        break;
    case rwaNODESTATESTOPPING:
        if (!RwaVoiceIsPlaying(&source->voices->voice)) {
            node->node.state = rwaNODESTATESTOPPED;
        }
        break;
    default:
        numFree = _rwaWaveQueueGetNumFree(source);
        copying = _rwaWaveQueueIsCopying(source);
        if (numFree && !copying) {
            full = _rwaWaveQueueFill(source);
            numFree -= full;
        } else {
            full = FALSE;
        }
        switch (node->node.state) {
        case rwaNODESTATEFILLING:
            if (numFree == 0) {
                node->node.state = rwaNODESTATEPAUSED;
            }
            break;
        case rwaNODESTATEPLAYING:
            if (_rwaWaveQueueIsStarved(source)) {
                node->node.state = rwaNODESTATESTARVED;
            } else if (numFree == 0 || full) {
                break;
            }
            /* fall through */
        case rwaNODESTATESTARVED:
            if (_rwaWaveQueueLastSeen(source)) {
                node->node.state = rwaNODESTATEENDING;
            }
            break;
        case rwaNODESTATEENDING:
            if (_rwaWaveQueueLastPlayed(source)) {
                node->node.request = rwaNODEREQUESTSTOP;
            }
            break;
        }
        return object;
    }
    if (rwLLLinkAttached(&object->sibling)) {
        rwLinkListRemoveLLLink(&object->sibling);
        rwLLLinkInitialize(&object->sibling);
    }
    return object;
}

// FUNCTION: 0x002080F0
static void *WaveSourceDefaultParams(void *unused, void *params)
{
    RwaWaveSourceParams *sourceParams = (RwaWaveSourceParams *)params;

    _rwaNodeDefaultParams(unused, &sourceParams->node);
    sourceParams->substream = NULL;
    sourceParams->node.numBuffers = 2;
    sourceParams->allocator = &_rwaNodeAllocator;
    sourceParams->node.numInputs = 1;
    sourceParams->node.numOutputs = 0;
    sourceParams->positional = FALSE;
    return unused;
}

/* the place in the stream that is heard now */
// FUNCTION: 0x00208130
RwaBufferPosition *_rwaWaveSourceGetPosition(RwaObject *object)
{
    RwaWaveSource *source = RwaObjectGetData(object, RwaWaveSource);
    RwUInt32       buffer = _rwaWaveQueueGetPlayingBuffer(source);

    source->position = source->buffers[buffer].position;
    source->position.offset.samples += RwaWaveSourceGetPlayPosition(source) - source->voiceSamples * buffer;
    return &source->position;
}

// FUNCTION: 0x002081B0
static void *WaveSourceAttrSetFrequency(RwaObject *object, RwInt32 index, void *value)
{
    RwReal frequency = (RwReal)*(const RwUInt32 *)value;

    _rwaWaveQueueForAllVoices(RwaObjectGetData(object, RwaWaveSource), _rwaWaveQueueVoiceSetFrequency, &frequency);
    return object;
}

// FUNCTION: 0x002081F0
static void *WaveSourceAttrGetFrequency(RwaObject *object, RwInt32 index, void *value)
{
    RwaWaveSource *source = RwaObjectGetData(object, RwaWaveSource);

    *(RwUInt32 *)value = (RwUInt32)RwaVoiceGetFrequency(&source->voices->voice);
    return object;
}

// FUNCTION: 0x00208220
static void *WaveSourceAttrSetVolume(RwaObject *object, RwInt32 index, void *value)
{
    RwaWaveSource *source = RwaObjectGetData(object, RwaWaveSource);
    RwReal         volume = *(const RwReal *)value;

    _rwaWaveQueueForAllVoices(source, _rwaWaveQueueVoiceSetVolume, &volume);
    source->volume = volume;
    return object;
}

// FUNCTION: 0x00208260
static void *WaveSourceAttrGetVolume(RwaObject *object, RwInt32 index, void *value)
{
    *(RwReal *)value = RwaObjectGetData(object, RwaWaveSource)->volume;
    return object;
}

// FUNCTION: 0x00208280
static void *WaveSourceAttrGetVoice(RwaObject *object, RwInt32 index, void *value)
{
    RwaWaveSource           *source = RwaObjectGetData(object, RwaWaveSource);
    RwaStreamGetVoiceParams *params = (RwaStreamGetVoiceParams *)value;
    RwUInt32                 channel;

    /* one voice has all channels */
    channel = source->numVoices == 1 ? 0 : params->channel;
    if (channel < source->numVoices) {
        params->voice = &source->voices[channel].voice;
    } else {
        params->voice = NULL;
    }
    return object;
}

// FUNCTION: 0x002082D0
static void *WaveSourceAttrGetPosition(RwaObject *object, RwInt32 index, void *value)
{
    *(RwaBufferPosition **)value = _rwaWaveSourceGetPosition(object);
    return object;
}

// FUNCTION: 0x002082F0
static void *WaveSourceAttrSetOutput(RwaObject *object, RwInt32 index, void *value)
{
    _rwaNodeSetOutput(object, 0, value);
    return object;
}

// FUNCTION: 0x00208310
static void *WaveSourceAttrReset(RwaObject *object, RwInt32 index, void *value)
{
    RwaWaveSource *source = RwaObjectGetData(object, RwaWaveSource);

    if (*(const RwBool *)value) {
        if (source->input) {
            RwaBufferDescRelease(source->input);
            source->input = NULL;
        }
        _rwaWaveQueueReset(source);
        _rwaWaveQueueStop((RwaNode *)object);
    }
    return object;
}

// FUNCTION: 0x00208360
static void WaveSourceDestruct(RwaObject *object, void *callBack, void *data)
{
    RwaWaveSource *source = RwaObjectGetData(object, RwaWaveSource);
    RwBool         canBeSilent = (source->flags & rwaWAVESOURCEFLAGCANBESILENT) >> 5;

    if (source->input) {
        RwaBufferDescRelease(source->input);
        source->input = NULL;
    }
    _rwaWaveQueueReset(source);
    _rwaWaveQueueStop((RwaNode *)object);
    _rwaWaveQueueDestroyVoices((RwaNode *)object, (RwaObjectFreeFn)callBack, data);
    _rwaWaveQueueDestroy(source);
    if (canBeSilent) {
        source->flags |= rwaWAVESOURCEFLAGCANBESILENT;
    }
    _rwaWaveQueueNothing(source);
    source->flags &= ~rwaWAVESOURCEFLAGCANBESILENT;
    RwaImplementationRelease(source->implementation);
    _rwaNodeDeinitialize(object, callBack, data);
}

// FUNCTION: 0x00208400
static void WaveSourceClassSetUp(RwaClass *cls)
{
    RwaClassSetID(cls, &rwaUUIDWaveSourceClass, NULL);
    cls->size = sizeof(RwaWaveSource);
    RwaClassSetAlignment(cls);
    cls->construct = WaveSourceConstruct;
    cls->destruct = WaveSourceDestruct;
    cls->beginFrame = (RwaFrameFn)RwaNop;
    cls->endFrame = WaveSourceEndFrame;
    cls->defaultParams = WaveSourceDefaultParams;
    cls->paramsSize = sizeof(RwaWaveSourceParams);
    cls->pinTable = &_rwaWaveSourcePins;
    cls->objectsPerBlock = 2;
}

// FUNCTION: 0x00208660
RwaClass *_rwaWaveSourceClassOpen(void)
{
    RwaClass *cls;

    cls = RwaClassCreate(RwaClassFindByUUID(NULL, &rwaUUIDXboxDeviceClass, NULL), rwaCLASSFLAGHASATTRIBUTES | rwaCLASSFLAGHASPINS,
                         &waveSourceClass, &waveSourceAttributes, &waveSourcePinList, rwMEMHINTDUR_EVENT | rwaID_STREAM);
    if (!cls) {
        return NULL;
    }
    WaveSourceClassSetUp(cls);
    if (!RwaClassSetAttributes(cls, waveSourceSetTable, 5, waveSourceGetTable, 6)) {
        RwaClassDestroy(cls);
        return NULL;
    }
    return cls;
}
