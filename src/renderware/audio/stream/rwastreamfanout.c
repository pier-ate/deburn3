/*
 * RenderWare Audio, streams: the node behind a stream source that has more than one substream. A buffer of the source has one
 * part for each substream, and the node gives every part to the output of that substream. The source gets its buffer back when all
 * outputs have released their parts.
 *
 * Written from the game's code; no source of this file is known. File and function names are guesses.
 */
#include <string.h>

#include "renderware/audio/rwastream.h"
#include "renderware/audio/rwauuid.h"

const RwUUID rwaUUIDStreamFanOutClass = {0x1CA0BC2F, 0xA438, 0x461E, {0xB8, 0x6F, 0xE9, 0x34, 0x8C, 0x94, 0x9E, 0x4B}};

struct RwaStreamFanOut;

/* what the release function of an output's buffers is called with */
typedef struct RwaStreamFanOutOutput {
    struct RwaStreamFanOut *fanOut;     /* +0x00 */
    RwUInt32                index;      /* +0x04 */
} RwaStreamFanOutOutput;                /* 0x08 */

/* node, one input buffer is a column of the tables, one output a row */
typedef struct RwaStreamFanOut {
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
    RwaStreamFanOutOutput    *outputs;         /* +0x84, for each output */
} RwaStreamFanOut;                             /* 0x88 */

typedef struct RwaStreamFanOutParams {
    RwaNodeParams     node;             /* +0x00, node.header is the source's RwaStreamHeader */
    RwaNodeAllocator *allocator;        /* +0x1C */
} RwaStreamFanOutParams;                       /* 0x20 */

static void *FanOutAttrSetState(RwaObject *object, RwInt32 index, void *value);
static void *FanOutAttrSetOutput(RwaObject *object, RwInt32 index, void *value);
static void *FanOutAttrGetOutput(RwaObject *object, RwInt32 index, void *value);

// GLOBAL: 0x003C3090
static RwaAttribute fanOutSetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDNodeSetState, rwaUUIDTypeUInt32, FanOutAttrSetState),
    RWAATTRIBUTEROW(rwaUUIDNodeSetOutput, rwaUUIDTypePointer, FanOutAttrSetOutput),
    RWAATTRIBUTEROW(rwaUUIDNodeReset, rwaUUIDTypeBool, RwaNop),
};

// GLOBAL: 0x003C30D8
static RwaAttribute fanOutGetTable[] = {
    RWAATTRIBUTEROW(rwaUUIDNodeGetState, rwaUUIDTypeUInt32, _rwaNodeAttrGetState),
    RWAATTRIBUTEROW(rwaUUIDNodeGetOutput, rwaUUIDTypePointer, FanOutAttrGetOutput),
};

// GLOBAL: 0x0041C870
static RwaClass fanOutClass = {0};
// GLOBAL: 0x0041C8CC
static RwLinkList fanOutPinList = {0};
// GLOBAL: 0x0041C8D4
static RwaAttributeSet fanOutAttributes = {0};

// FUNCTION: 0x002086D0
RwBool _rwaStreamFanOutClassClose(void)
{
    return RwaClassDestroy(&fanOutClass);
}

// FUNCTION: 0x002086E0
static void FanOutDestruct(RwaObject *object, void *callBack, void *data)
{
    RwaStreamFanOut *fanOut = (RwaStreamFanOut *)(object + 1);

    fanOut->allocator->freeFn(fanOut->pending, fanOut->allocator->data);
    _rwaNodeDeinitialize(object, callBack, data);
}

/* the state follows the request, and goes to starved and back as the node in front has buffers or not */
// FUNCTION: 0x00208710
static RwaObject *FanOutBeginFrame(RwaObject *object)
{
    RwaStreamFanOut *fanOut = (RwaStreamFanOut *)(object + 1);

    if (fanOut->node.frame > 0) {
        RwUInt32 request = fanOut->node.request;

        switch (fanOut->node.state) {
        case rwaNODESTATESTOPPED:
            if (request == rwaNODEREQUESTPAUSE || request == rwaNODEREQUESTPLAY) {
                fanOut->node.state = rwaNODESTATEFILLING;
            }
            break;
        case rwaNODESTATEFILLING:
        case rwaNODESTATEPAUSED:
        case rwaNODESTATEPLAYING:
            if (fanOut->starved) {
                fanOut->node.state = rwaNODESTATESTARVED;
            }
            if (request == rwaNODEREQUESTPAUSE) {
                fanOut->node.state = rwaNODESTATEFILLING;
            } else if (request == rwaNODEREQUESTSTOP) {
                fanOut->node.state = rwaNODESTATESTOPPED;
            }
            break;
        case rwaNODESTATESTARVED:
            if (!fanOut->starved && request == rwaNODEREQUESTPLAY) {
                fanOut->node.state = rwaNODESTATEPLAYING;
            }
            if (fanOut->node.request == rwaNODEREQUESTPAUSE) {
                fanOut->node.state = rwaNODESTATEFILLING;
            }
            if (request == rwaNODEREQUESTSTOP) {
                fanOut->node.state = rwaNODESTATESTOPPED;
            }
            break;
        case rwaNODESTATESTOPPING:
            fanOut->node.state = rwaNODESTATESTOPPED;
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
static void *FanOutDefaultParams(void *unused, void *params)
{
    RwaStreamFanOutParams *fanOutParams = (RwaStreamFanOutParams *)params;

    _rwaNodeDefaultParams(unused, &fanOutParams->node);
    fanOutParams->node.numInputs = 1;
    fanOutParams->node.numOutputs = 1;
    fanOutParams->allocator = &_rwaNodeAllocator;
    return unused;
}

/* the RwaNodeOutputFn: data is the number of the substream */
// FUNCTION: 0x002087F0
static void *FanOutGetBuffer(RwaObject *object, void *data)
{
    RwaStreamFanOut      *fanOut = (RwaStreamFanOut *)(object + 1);
    RwUInt32       output = (RwUInt32)data;
    RwUInt32      *index;
    RwaBufferDesc *buffer;

    if (fanOut->node.state == rwaNODESTATESTOPPED) {
        return NULL;
    }
    index = &fanOut->getIndex[output];
    if (!fanOut->inputs[*index]) {
        fanOut->inputs[*index] = (RwaBufferDesc *)_rwaNodeOutputCall(&fanOut->node.output);
        if (fanOut->inputs[*index]) {
            fanOut->pending[*index] = 0xFFFFFFFF;
            fanOut->starved = FALSE;
        } else {
            fanOut->starved = TRUE;
            return NULL;
        }
    }
    if (fanOut->pending[*index] & (1 << output)) {
        buffer = &fanOut->buffers[fanOut->numBuffers * output + *index];
        buffer->flags = fanOut->inputs[*index]->flags;
        buffer->position = fanOut->inputs[*index]->position;
        buffer->size = fanOut->header.substreams[output].bufferSize;
        buffer->data = (RwUInt8 *)fanOut->inputs[*index]->data + fanOut->header.substreams[output].bufferOffset;
        (*index)++;
        if (*index >= fanOut->numBuffers) {
            *index = 0;
        }
    } else {
        buffer = NULL;
    }
    return buffer;
}

/* the function of an RwaBufferRelease */
// FUNCTION: 0x00208910
static void FanOutReleaseBuffer(RwaBufferDesc *buffer, void *data)
{
    RwaStreamFanOutOutput *output = (RwaStreamFanOutOutput *)data;
    RwUInt32        number = output->index;
    RwaStreamFanOut       *fanOut = output->fanOut;
    RwUInt32       *index = &fanOut->releaseIndex[number];

    fanOut->pending[*index] &= ~(1 << number);
    if (!(fanOut->pending[*index] & ((1 << fanOut->header.numSubstreams) - 1))) {
        RwaBufferDescRelease(fanOut->inputs[*index]);
        fanOut->inputs[*index] = NULL;
    }
    (*index)++;
    if (*index >= fanOut->numBuffers) {
        *index = 0;
    }
}

// FUNCTION: 0x00208990
static void *FanOutAttrSetState(RwaObject *object, RwInt32 index, void *value)
{
    RwUInt32 request = *(RwUInt32 *)value;

    _rwaNodeSetState(object, 0, &request);
    return object;
}

// FUNCTION: 0x002089C0
static void *FanOutAttrSetOutput(RwaObject *object, RwInt32 index, void *value)
{
    RwaNodeConnection *connection = (RwaNodeConnection *)value;

    _rwaNodeSetOutput(object, 0, connection);
    connection->output->data = connection->data;
    connection->output->function = FanOutGetBuffer;
    return object;
}

// FUNCTION: 0x002089F0
void *_rwaNodeAttrGetState(RwaObject *object, RwInt32 index, void *value)
{
    *(RwUInt32 *)value = _rwaNodeGetStateWord(object);
    return object;
}

// FUNCTION: 0x00208A10
static void *FanOutAttrGetOutput(RwaObject *object, RwInt32 index, void *value)
{
    _rwaNodeGetOutput(object, 0, value);
    return object;
}

// FUNCTION: 0x00208A30
static RwaObject *FanOutConstruct(RwaObject *object, RwaObject *parent, void *params, RwaObjectAllocFn alloc, void *data)
{
    RwaStreamFanOut       *fanOut = (RwaStreamFanOut *)(object + 1);
    RwaStreamFanOutParams *fanOutParams = (RwaStreamFanOutParams *)params;
    RwUInt32        numSubstreams;
    RwUInt32        size;
    RwUInt32        i;
    RwUInt32        j;

    if (!_rwaNodeConstruct(object, parent, params, alloc, data)) {
        return NULL;
    }
    ((RwaStreamFanOut *)(object + 1))->implementation =
        RwaImplementationCreate(RwaInterfaceFind(&rwaUUIDNodeInterface), object->cls, NULL, 0);
    numSubstreams = fanOutParams->node.header->numSubstreams;
    fanOut->allocator = fanOutParams->allocator;
    memcpy(&fanOut->header, fanOutParams->node.header, sizeof(fanOut->header));
    fanOut->numBuffers = fanOutParams->node.numBuffers;
    /* 0x10 bytes more for each input buffer than the tables have */
    size = (fanOut->numBuffers * sizeof(RwaBufferDesc) + 2 * sizeof(RwUInt32) + sizeof(RwaBufferRelease) + sizeof(RwaStreamFanOutOutput)) *
               numSubstreams +
           fanOut->numBuffers * 0x18;
    fanOut->pending = (RwUInt32 *)fanOut->allocator->mallocFn(size, (RwUInt32)fanOut->allocator->data);
    if (!fanOut->pending) {
        return NULL;
    }
    fanOut->inputs = (RwaBufferDesc **)(fanOut->pending + fanOut->numBuffers);
    fanOut->getIndex = (RwUInt32 *)(fanOut->inputs + fanOut->numBuffers);
    fanOut->releaseIndex = fanOut->getIndex + numSubstreams;
    fanOut->buffers = (RwaBufferDesc *)(fanOut->releaseIndex + numSubstreams);
    fanOut->releases = (RwaBufferRelease *)(fanOut->buffers + fanOut->numBuffers * numSubstreams);
    fanOut->outputs = (RwaStreamFanOutOutput *)(fanOut->releases + numSubstreams);
    for (i = 0; i < fanOut->numBuffers; i++) {
        fanOut->inputs[i] = NULL;
        fanOut->pending[i] = 0;
    }
    for (i = 0; i < fanOutParams->node.header->numSubstreams; i++) {
        fanOut->getIndex[i] = 0;
        fanOut->releaseIndex[i] = 0;
        fanOut->outputs[i].fanOut = fanOut;
        fanOut->outputs[i].index = i;
        fanOut->releases[i].function = FanOutReleaseBuffer;
        fanOut->releases[i].data = &fanOut->outputs[i];
        for (j = 0; j < fanOut->numBuffers; j++) {
            fanOut->buffers[fanOut->numBuffers * i + j].release = &fanOut->releases[i];
        }
    }
    fanOut->starved = FALSE;
    _rwaNodeUpdate(object);
    return object;
}

// FUNCTION: 0x00208BF0
static void FanOutClassSetUp(RwaClass *cls)
{
    RwaClassSetID(cls, &rwaUUIDStreamFanOutClass, NULL);
    cls->size = sizeof(RwaStreamFanOut);
    RwaClassSetAlignment(cls);
    cls->construct = FanOutConstruct;
    cls->destruct = FanOutDestruct;
    cls->beginFrame = FanOutBeginFrame;
    cls->endFrame = (RwaFrameFn)RwaNop;
    cls->defaultParams = FanOutDefaultParams;
    cls->paramsSize = sizeof(RwaStreamFanOutParams);
}

// FUNCTION: 0x00208E40
RwaClass *_rwaStreamFanOutClassOpen(void)
{
    RwaClass *cls;

    cls = RwaClassCreate(_rwaRootClass, rwaCLASSFLAGHASATTRIBUTES | rwaCLASSFLAGHASPINS, &fanOutClass, &fanOutAttributes, &fanOutPinList,
                         rwMEMHINTDUR_EVENT | rwaID_STREAM);
    if (!cls) {
        return NULL;
    }
    FanOutClassSetUp(cls);
    if (!RwaClassSetAttributes(cls, fanOutSetTable, 3, fanOutGetTable, 2)) {
        RwaClassDestroy(cls);
        return NULL;
    }
    return cls;
}
