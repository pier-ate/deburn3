/*
 * RenderWare Audio, streams: the node behind a stream source that has more than one substream. It is no mixer, whatever the file is called
 * here: a buffer of the source has one part for each substream, and the node gives every part to the output of that substream. The
 * source gets its buffer back when all outputs have released their parts.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include "renderware/audio/rwastream.h"
#include "renderware/audio/rwauuid.h"

const RwUUID rwaUUIDMixerClass = {0x1CA0BC2F, 0xA438, 0x461E, {0xB8, 0x6F, 0xE9, 0x34, 0x8C, 0x94, 0x9E, 0x4B}};

struct RwaMixer;

/* what the release function of an output's buffers is called with */
typedef struct RwaMixerOutput {
    struct RwaMixer *mixer;             /* +0x00 */
    RwUInt32         index;             /* +0x04 */
} RwaMixerOutput;                       /* 0x08 */

/* node, one input buffer is a column of the tables, one output a row */
typedef struct RwaMixer {
    RwaNodeData        node;            /* +0x00 */
    RwaImplementation *implementation;  /* +0x30, of the node interface, like the one in node */
    RwaNodeAllocator  *allocator;       /* +0x34 */
    RwaStreamHeader    header;          /* +0x38, a copy; the pointers go into the source's */
    RwUInt32           numBuffers;      /* +0x64 */
    RwBool             starved;         /* +0x68, the node in front has no buffer */
    RwUInt32          *pending;         /* +0x6C, for each input buffer the outputs that have not released it; all tables are behind it */
    RwaBufferDesc    **inputs;          /* +0x70 */
    RwUInt32          *getIndex;        /* +0x74, for each output */
    RwUInt32          *releaseIndex;    /* +0x78, for each output */
    RwaBufferDesc     *buffers;         /* +0x7C, numBuffers for each output */
    RwaBufferRelease  *releases;        /* +0x80, for each output */
    RwaMixerOutput    *outputs;         /* +0x84, for each output */
} RwaMixer;                             /* 0x88 */

typedef struct RwaMixerParams {
    RwaNodeParams     node;             /* +0x00, param08 is the source's RwaStreamHeader */
    RwaNodeAllocator *allocator;        /* +0x1C */
} RwaMixerParams;                       /* 0x20 */

static void *MixerAttrSetState(RwaObject *object, RwInt32 index, void *value);
static void *MixerAttrSetOutput(RwaObject *object, RwInt32 index, void *value);
static void *MixerAttrGetOutput(RwaObject *object, RwInt32 index, void *value);

// GLOBAL: 0x003C3090
static RwaAttribute mixerSetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDNodeSetState, rwaUUIDTypeUInt32, MixerAttrSetState),
    RWAATTRIBUTEROW(rwaUUIDNodeSetOutput, rwaUUIDTypePointer, MixerAttrSetOutput),
    RWAATTRIBUTEROW(rwaUUIDNodeReset, rwaUUIDTypeBool, RwaNop),
};

// GLOBAL: 0x003C30D8
static RwaAttribute mixerGetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDNodeGetState, rwaUUIDTypeUInt32, _rwaNodeAttrGetState),
    RWAATTRIBUTEROW(rwaUUIDNodeGetOutput, rwaUUIDTypePointer, MixerAttrGetOutput),
};

// GLOBAL: 0x0041C870
static RwaClass mixerClass = {0};
// GLOBAL: 0x0041C8CC
static RwLinkList mixerPinList = {0};
// GLOBAL: 0x0041C8D4
static RwaAttributeSet mixerAttributes = {0};

// FUNCTION: 0x002086D0
RwBool _rwaMixerClassClose(void)
{
    return RwaClassDestroy(&mixerClass);
}

// FUNCTION: 0x002086E0
static void MixerDestruct(RwaObject *object, void *callBack, void *data)
{
    RwaMixer *mixer = (RwaMixer *)(object + 1);

    mixer->allocator->freeFn(mixer->pending, mixer->allocator->data);
    _rwaNodeDeinitialize(object, callBack, data);
}

// FUNCTION: 0x00208710
static RwaObject *MixerBeginFrame(RwaObject *object)
{
    RwaMixer *mixer = (RwaMixer *)(object + 1);

    if (mixer->node.frame > 0) {
        RwUInt32 request = mixer->node.request;

        switch (mixer->node.state) {
        case rwaNODESTATESTOPPED:
            if (request == rwaNODEREQUESTPAUSE || request == rwaNODEREQUESTPLAY) {
                mixer->node.state = rwaNODESTATEFILLING;
            }
            break;
        case rwaNODESTATEFILLING:
        case rwaNODESTATEPAUSED:
        case rwaNODESTATEPLAYING:
            if (mixer->starved) {
                mixer->node.state = rwaNODESTATESTARVED;
            }
            if (request == rwaNODEREQUESTPAUSE) {
                mixer->node.state = rwaNODESTATEFILLING;
            } else if (request == rwaNODEREQUESTSTOP) {
                mixer->node.state = rwaNODESTATESTOPPED;
            }
            break;
        case rwaNODESTATESTARVED:
            if (!mixer->starved && request == rwaNODEREQUESTPLAY) {
                mixer->node.state = rwaNODESTATEPLAYING;
            }
            if (mixer->node.request == rwaNODEREQUESTPAUSE) {
                mixer->node.state = rwaNODESTATEFILLING;
            }
            if (request == rwaNODEREQUESTSTOP) {
                mixer->node.state = rwaNODESTATESTOPPED;
            }
            break;
        case rwaNODESTATESTOPPING:
            mixer->node.state = rwaNODESTATESTOPPED;
            break;
        }
    }
    return object;
}

// FUNCTION: 0x002087B0
void *RwaNop(RwaObject *object, RwInt32 index, void *value)
{
    return object;
}

// FUNCTION: 0x002087C0
static void *MixerDefaultParams(void *unused, void *params)
{
    RwaMixerParams *mixerParams = (RwaMixerParams *)params;

    _rwaNodeDefaultParams(unused, &mixerParams->node);
    mixerParams->node.numInputs = 1;
    mixerParams->node.numOutputs = 1;
    mixerParams->allocator = &_rwaNodeAllocator;
    return unused;
}

/* the RwaNodeOutputFn: data is the number of the substream */
// FUNCTION: 0x002087F0
static void *MixerGetBuffer(RwaObject *object, void *data)
{
    RwaMixer      *mixer = (RwaMixer *)(object + 1);
    RwUInt32       output = (RwUInt32)data;
    RwUInt32      *index;
    RwaBufferDesc *buffer;

    if (mixer->node.state == rwaNODESTATESTOPPED) {
        return NULL;
    }
    index = &mixer->getIndex[output];
    if (!mixer->inputs[*index]) {
        mixer->inputs[*index] = (RwaBufferDesc *)_rwaNodeOutputCall(&mixer->node.output);
        if (mixer->inputs[*index]) {
            mixer->pending[*index] = 0xFFFFFFFF;
            mixer->starved = FALSE;
        } else {
            mixer->starved = TRUE;
            return NULL;
        }
    }
    if (mixer->pending[*index] & (1 << output)) {
        buffer = &mixer->buffers[mixer->numBuffers * output + *index];
        buffer->flags = mixer->inputs[*index]->flags;
        buffer->position = mixer->inputs[*index]->position;
        buffer->size = mixer->header.substreams[output].bufferSize;
        buffer->data = (RwUInt8 *)mixer->inputs[*index]->data + mixer->header.substreams[output].bufferOffset;
        (*index)++;
        if (*index >= mixer->numBuffers) {
            *index = 0;
        }
    } else {
        buffer = NULL;
    }
    return buffer;
}

/* the function of an RwaBufferRelease */
// FUNCTION: 0x00208910
static void MixerReleaseBuffer(RwaBufferDesc *buffer, void *data)
{
    RwaMixerOutput *output = (RwaMixerOutput *)data;
    RwUInt32        number = output->index;
    RwaMixer       *mixer = output->mixer;
    RwUInt32       *index = &mixer->releaseIndex[number];

    mixer->pending[*index] &= ~(1 << number);
    if (!(mixer->pending[*index] & ((1 << mixer->header.numSubstreams) - 1))) {
        RwaBufferDescRelease(mixer->inputs[*index]);
        mixer->inputs[*index] = NULL;
    }
    (*index)++;
    if (*index >= mixer->numBuffers) {
        *index = 0;
    }
}

// FUNCTION: 0x00208990
static void *MixerAttrSetState(RwaObject *object, RwInt32 index, void *value)
{
    RwUInt32 request = *(RwUInt32 *)value;

    _rwaNodeSetState(object, 0, &request);
    return object;
}

// FUNCTION: 0x002089C0
static void *MixerAttrSetOutput(RwaObject *object, RwInt32 index, void *value)
{
    RwaNodeConnection *connection = (RwaNodeConnection *)value;

    _rwaNodeSetOutput(object, 0, connection);
    connection->output->data = connection->data;
    connection->output->function = MixerGetBuffer;
    return object;
}

// FUNCTION: 0x002089F0
void *_rwaNodeAttrGetState(RwaObject *object, RwInt32 index, void *value)
{
    *(RwUInt32 *)value = _rwaNodeGetStateWord(object);
    return object;
}

// FUNCTION: 0x00208A10
static void *MixerAttrGetOutput(RwaObject *object, RwInt32 index, void *value)
{
    _rwaNodeGetOutput(object, 0, value);
    return object;
}

// FUNCTION: 0x00208A30
// NONMATCHING: one row, the order of base and index in the store of outputs[i].index (0x208B6A: the game [eax+ecx+4], here [ecx+eax+4]). Tried:
// about 35 spellings of the store, inline setters, types of the member, order and scope of the locals, rwperm (dp, 3 minutes)
static RwaObject *MixerConstruct(RwaObject *object, RwaObject *parent, void *params, RwaObjectAllocFn alloc, void *data)
{
    RwaMixer       *mixer = (RwaMixer *)(object + 1);
    RwaMixerParams *mixerParams = (RwaMixerParams *)params;
    RwUInt32        numSubstreams;
    RwUInt32        size;
    RwUInt32        i;
    RwUInt32        j;

    if (!_rwaNodeConstruct(object, parent, params, alloc, data)) {
        return NULL;
    }
    ((RwaMixer *)(object + 1))->implementation =
        RwaImplementationCreate(RwaInterfaceFind(&rwaUUIDNodeInterface), object->cls, NULL, 0);
    numSubstreams = mixerParams->node.header->numSubstreams;
    mixer->allocator = mixerParams->allocator;
    mixer->header = *mixerParams->node.header;
    mixer->numBuffers = mixerParams->node.numBuffers;
    /* 0x10 bytes more for each input buffer than the tables have */
    size = (mixer->numBuffers * sizeof(RwaBufferDesc) + 2 * sizeof(RwUInt32) + sizeof(RwaBufferRelease) + sizeof(RwaMixerOutput)) *
               numSubstreams +
           mixer->numBuffers * 0x18;
    mixer->pending = (RwUInt32 *)mixer->allocator->mallocFn(size, (RwUInt32)mixer->allocator->data);
    if (!mixer->pending) {
        return NULL;
    }
    mixer->inputs = (RwaBufferDesc **)(mixer->pending + mixer->numBuffers);
    mixer->getIndex = (RwUInt32 *)(mixer->inputs + mixer->numBuffers);
    mixer->releaseIndex = mixer->getIndex + numSubstreams;
    mixer->buffers = (RwaBufferDesc *)(mixer->releaseIndex + numSubstreams);
    mixer->releases = (RwaBufferRelease *)(mixer->buffers + mixer->numBuffers * numSubstreams);
    mixer->outputs = (RwaMixerOutput *)(mixer->releases + numSubstreams);
    for (i = 0; i < mixer->numBuffers; i++) {
        mixer->inputs[i] = NULL;
        mixer->pending[i] = 0;
    }
    for (i = 0; i < mixerParams->node.header->numSubstreams; i++) {
        mixer->getIndex[i] = 0;
        mixer->releaseIndex[i] = 0;
        mixer->outputs[i].mixer = mixer;
        mixer->outputs[i].index = i;
        mixer->releases[i].function = MixerReleaseBuffer;
        mixer->releases[i].data = &mixer->outputs[i];
        for (j = 0; j < mixer->numBuffers; j++) {
            mixer->buffers[mixer->numBuffers * i + j].release = &mixer->releases[i];
        }
    }
    mixer->starved = FALSE;
    _rwaNodeUpdate(object);
    return object;
}

// FUNCTION: 0x00208BF0
static void MixerClassSetUp(RwaClass *cls)
{
    RwaClassSetID(cls, &rwaUUIDMixerClass, NULL);
    cls->size = sizeof(RwaMixer);
    RwaClassSetAlignment(cls);
    cls->construct = MixerConstruct;
    cls->destruct = MixerDestruct;
    cls->beginFrame = MixerBeginFrame;
    cls->endFrame = (RwaFrameFn)RwaNop;
    cls->defaultParams = MixerDefaultParams;
    cls->paramsSize = sizeof(RwaMixerParams);
}

// FUNCTION: 0x00208E40
RwaClass *_rwaMixerClassOpen(void)
{
    RwaClass *cls;

    cls = RwaClassCreate(_rwaRootClass, rwaCLASSFLAGHASATTRIBUTES | rwaCLASSFLAGHASPINS, &mixerClass, &mixerAttributes, &mixerPinList,
                         rwMEMHINTDUR_EVENT | rwaID_STREAM);
    if (!cls) {
        return NULL;
    }
    MixerClassSetUp(cls);
    if (!RwaClassSetAttributes(cls, mixerSetTable, 3, mixerGetTable, 2)) {
        RwaClassDestroy(cls);
        return NULL;
    }
    return cls;
}
